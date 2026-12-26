#include "../offline/native/pacts.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>

namespace {

constexpr uint32_t kHardcore = 1u << 0;
constexpr uint32_t kGlass = 1u << 1;
constexpr uint32_t kArmored = 1u << 2;
constexpr uint32_t kBrutal = 1u << 3;
constexpr uint32_t kFury = 1u << 4;

bool contains(const std::string& text, const char* part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

int main() {
    using namespace kinja;

    // Definitions and bonus sums (contract values).
    assert(kPactCount == 5 && kPactMaskAll == 31);
    assert(std::strcmp(pact_def(kPactHardcore).id, "hardcore") == 0 && pact_def(kPactHardcore).bonus_pct == 30 &&
           pact_def(kPactHardcore).extra_fragments == 2);
    assert(std::strcmp(pact_def(kPactGlassCannon).id, "glass_cannon") == 0 && pact_def(kPactGlassCannon).bonus_pct == 25);
    assert(std::strcmp(pact_def(kPactArmored).id, "armored") == 0 && pact_def(kPactArmored).bonus_pct == 35);
    assert(std::strcmp(pact_def(kPactBrutal).id, "brutal") == 0 && pact_def(kPactBrutal).bonus_pct == 30);
    assert(std::strcmp(pact_def(kPactFury).id, "fury") == 0 && pact_def(kPactFury).bonus_pct == 25);
    assert(std::strcmp(pact_def(7).id, "") == 0 && pact_def(-1).bonus_pct == 0);

    assert(pact_bonus_percent(31) == 145);
    assert(pact_bonus_percent(kHardcore | kGlass) == 55);
    assert(pact_bonus_percent(0) == 0 && pact_bonus_percent(32) == 0);
    assert(pact_extra_fragments(31) == 2 && pact_extra_fragments(kGlass) == 0);
    assert(pact_count(31) == 5 && pact_count(kFury) == 1 && pact_count(0) == 0 && pact_count(64) == 0);
    assert(pact_active(kArmored, kPactArmored) && !pact_active(kArmored, kPactBrutal) && !pact_active(kArmored, 5));
    assert(pact_mask_valid(0) && pact_mask_valid(31) && !pact_mask_valid(32) && !pact_mask_valid(-1));

    // apply_pact_bonus: floor and saturation.
    assert(apply_pact_bonus(1000, 31) == 2450);
    assert(apply_pact_bonus(1000, kHardcore | kGlass) == 1550);
    assert(apply_pact_bonus(999, 31) == 2447);   // floor(999 * 1.45) = 1448
    assert(apply_pact_bonus(1, 31) == 2);        // floor(1.45) = 1
    assert(apply_pact_bonus(1000, 0) == 1000);
    assert(apply_pact_bonus(0, 31) == 0 && apply_pact_bonus(-5, 31) == -5);
    assert(apply_pact_bonus(INT64_MAX, 31) == INT64_MAX);
    assert(apply_pact_bonus(INT64_MAX / 2, 31) == INT64_MAX);

    // Fury state: 10 kills per stack, max 5, hit breaks the combo.
    FuryState fury;
    for (int i = 0; i < 9; ++i) fury_on_kill(fury);
    assert(fury.stacks == 0 && fury.kills_since_hit == 9);
    assert(!fury_on_hit(fury) && fury.kills_since_hit == 0 && fury.stacks == 0);  // no stacks: no break
    fury = FuryState{};
    for (int i = 0; i < 10; ++i) fury_on_kill(fury);
    assert(fury.stacks == 1);
    for (int i = 0; i < 9; ++i) fury_on_kill(fury);
    assert(fury.stacks == 1);                     // 19 kills
    fury_on_kill(fury);
    assert(fury.stacks == 2);                     // 20 kills
    for (int i = 0; i < 30; ++i) fury_on_kill(fury);
    assert(fury.stacks == 5);                     // 50 kills
    for (int i = 0; i < 10; ++i) fury_on_kill(fury);
    assert(fury.stacks == 5 && fury.kills_since_hit == 60);   // capped at 5
    assert(fury_on_hit(fury) && fury.kills_since_hit == 0 && fury.stacks == 0);  // breaks the combo
    assert(!fury_on_hit(fury));

    // Outgoing damage: Glass x1.75, Armored x0.70, Fury x(1 + 0.10 * stacks).
    assert(pact_outgoing_damage(100, 0, 0) == 100);
    assert(pact_outgoing_damage(100, kGlass, 0) == 175);
    assert(pact_outgoing_damage(100, kArmored, 0) == 70);
    assert(pact_outgoing_damage(100, kFury, 1) == 110);
    assert(pact_outgoing_damage(100, kFury, 5) == 150);
    assert(pact_outgoing_damage(100, kFury, 9) == 150);    // clamped to 5
    assert(pact_outgoing_damage(100, kFury, 0) == 100);
    assert(pact_outgoing_damage(100, kFury | kHardcore, 2) == 120);  // hardcore has no damage factor
    assert(pact_outgoing_damage(100, kGlass | kArmored, 0) == 123);  // 122.5 rounds half up
    assert(pact_outgoing_damage(1, kArmored, 0) == 1);     // 0.7 -> minimum 1
    assert(pact_outgoing_damage(0, 31, 5) == 0 && pact_outgoing_damage(-4, 31, 5) == -4);
    assert(pact_outgoing_damage(INT64_MAX, kGlass, 0) == INT64_MAX);
    assert(pact_outgoing_damage(INT64_MAX / 3 * 2, kGlass | kArmored | kFury, 5) == INT64_MAX);
    assert(pact_outgoing_damage(INT64_MAX, 0, 0) == INT64_MAX);

    // Incoming damage: Glass x2, Brutal x1.6, Fury x1.25 when the combo breaks.
    assert(pact_incoming_damage(10, 0, false) == 10);
    assert(pact_incoming_damage(10, kGlass, false) == 20);
    assert(pact_incoming_damage(10, kBrutal, false) == 16);
    assert(pact_incoming_damage(10, kGlass | kBrutal, false) == 32);
    assert(pact_incoming_damage(10, kFury, true) == 13);      // 12.5 rounds half up to 13
    assert(pact_incoming_damage(10, kFury, false) == 10);
    assert(pact_incoming_damage(10, kArmored, true) == 10);   // armored is outgoing only
    assert(pact_incoming_damage(10, 31, true) == 40);
    assert(pact_incoming_damage(1, kBrutal, false) == 2);     // 1.6 rounds to 2
    assert(pact_incoming_damage(-3, 31, true) == -3 && pact_incoming_damage(0, 31, true) == 0);
    assert(pact_incoming_damage(INT32_MAX, 31, true) == INT32_MAX);

    // Chapter window: [max(1, frontier-1), frontier].
    assert(pact_window_low(1) == 1 && pact_window_low(2) == 1 && pact_window_low(7) == 6);
    assert(pact_window_low(INT32_MIN) == 1);
    assert(pact_chapter_allowed(1, 1) && !pact_chapter_allowed(0, 1) && !pact_chapter_allowed(2, 1));
    assert(pact_chapter_allowed(1, 2) && pact_chapter_allowed(2, 2) && !pact_chapter_allowed(3, 2));
    assert(!pact_chapter_allowed(5, 7) && pact_chapter_allowed(6, 7) && pact_chapter_allowed(7, 7) &&
           !pact_chapter_allowed(8, 7));
    assert(!pact_chapter_allowed(1, 0) && !pact_chapter_allowed(0, 0));

    // Save JSON: exact form, round trip for every valid mask, tolerant reader, strict rejections.
    assert(!pacts_unlocked(0) && !pacts_unlocked(4) && pacts_unlocked(5) && pacts_unlocked(150));
    assert(pacts_state_to_json(31) == "{\"Version\":1,\"ActiveMask\":31}");
    assert(pacts_state_to_json(0) == "{\"Version\":1,\"ActiveMask\":0}");
    for (uint32_t mask = 0; mask <= 31; ++mask) {
        uint32_t parsed = 99;
        assert(pacts_state_from_json(pacts_state_to_json(mask), parsed) && parsed == mask);
    }
    uint32_t mask = 0;
    assert(pacts_state_from_json("{ \"ActiveMask\" : 5 ,\r\n\t\"Version\":1 }", mask) && mask == 5);
    assert(pacts_state_from_json("  {\"Version\":1,\"ActiveMask\":0}  \n", mask) && mask == 0);
    for (const char* bad : {
             "",
             "{}",
             "{\"Version\":2,\"ActiveMask\":1}",
             "{\"Version\":0,\"ActiveMask\":1}",
             "{\"Version\":1,\"ActiveMask\":32}",
             "{\"Version\":1,\"ActiveMask\":-1}",
             "{\"Version\":1,\"ActiveMask\":\"5\"}",
             "{\"Version\":1,\"ActiveMask\":1.5}",
             "{\"Version\":1,\"ActiveMask\":01}",
             "{\"Version\":1,\"ActiveMask\":}",
             "{\"Version\":1}",
             "{\"ActiveMask\":1}",
             "{\"Version\":1,\"ActiveMask\":1,\"ActiveMask\":2}",
             "{\"Version\":1,\"ActiveMask\":1,\"Extra\":1}",
             "{\"Version\":1,\"ActiveMask\":1} x",
             "{\"Version\":1,\"ActiveMask\":99999999999}",
             "[1]"}) {
        assert(!pacts_state_from_json(bad, mask));
    }

    // UI JSON.
    const std::string ui = pacts_ui_json(3, 8, 7, 6);
    assert(contains(ui, "\"lang\":8") && contains(ui, "\"activeMask\":3") && contains(ui, "\"bonusPct\":55"));
    assert(contains(ui, "\"extraFragments\":2") && contains(ui, "\"windowLow\":6") && contains(ui, "\"windowHigh\":7"));
    assert(contains(ui, "\"selectedChapter\":6") && contains(ui, "\"selectedAllowed\":true"));
    assert(contains(ui, "{\"id\":\"hardcore\",\"bonusPct\":30,\"extraFragments\":2,\"active\":true}"));
    assert(contains(ui, "{\"id\":\"fury\",\"bonusPct\":25,\"extraFragments\":0,\"active\":false}"));
    assert(contains(pacts_ui_json(0, 2, 7, 5), "\"selectedAllowed\":false"));

    // Native texts: 16 languages, non-empty; invalid index falls back to English.
    for (int lang = 0; lang < 16; ++lang) {
        assert(std::strlen(pact_home_label(lang)) > 0);
        assert(std::strlen(pact_inactive_badge(lang)) > 0);
        assert(pact_badge_text(lang, 1) != "" && contains(pact_badge_text(lang, 1), "30"));
        assert(contains(pact_badge_text(lang, 31), "145"));
        assert(pact_badge_text(lang, 0).empty());
        const std::string block = pact_block_message(lang, 6, 7);
        assert(!block.empty() && contains(block, "6") && contains(block, "7") && !contains(block, "{"));
        const std::string single = pact_block_message(lang, 6, 6);
        assert(!single.empty() && contains(single, "6") && !contains(single, "7") && !contains(single, "{"));
        assert(block.size() > single.size());
    }
    assert(std::strcmp(pact_home_label(-1), pact_home_label(2)) == 0);
    assert(std::strcmp(pact_home_label(16), pact_home_label(2)) == 0);
    assert(std::strcmp(pact_home_label(2), "Pacts") == 0);
    assert(std::strcmp(pact_home_label(8), "Pactos") == 0);
    assert(std::strcmp(pact_inactive_badge(99), pact_inactive_badge(2)) == 0);
    assert(pact_block_message(-1, 1, 2) == pact_block_message(2, 1, 2));

    // Exact badges and messages.
    assert(pact_badge_text(2, 1) == "1 Pact +30%");
    assert(pact_badge_text(2, 3) == "2 Pacts +55%");
    assert(pact_badge_text(8, 3) == "2 Pactos +55%");
    assert(pact_badge_text(9, 3) == "2 Пакта +55%");
    assert(pact_badge_text(9, 31) == "5 Пактов +145%");
    assert(pact_badge_text(14, 3) == "2 عقدان +55%");
    assert(pact_block_message(2, 6, 7) ==
           "You can't start this chapter with Pacts active. Go to Chapter 6 or 7, or turn the Pacts off.");
    assert(pact_block_message(2, 6, 6) ==
           "You can't start this chapter with Pacts active. Go to Chapter 6, or turn the Pacts off.");
    assert(pact_block_message(8, 1, 2) ==
           "Você não pode iniciar este capítulo com Pactos ativos. Vá para o Capítulo 1 ou 2, ou desative os Pactos.");

    // In-run badge: only characters of the supercell_num bitmap font.
    assert(pact_hud_percent(0).empty());
    assert(pact_hud_percent(1) == "+30%");
    assert(pact_hud_percent(31) == "+145%");
    for (uint32_t m = 1; m <= kPactMaskAll; ++m)
        for (char c : pact_hud_percent(m)) assert(std::string(" %+-.0123456789KSks").find(c) != std::string::npos);
    // Pact names (16 languages, same as the modal).
    for (int lang = 0; lang < kPactLanguageCount; ++lang)
        for (int id = 0; id < kPactCount; ++id) assert(pact_name(lang, id)[0] != '\0');
    assert(std::string(pact_name(2, 99)).empty());

    std::puts("PASS: pacts rules (bonus sums, fury, damage multipliers, chapter window, save JSON, UI JSON, 16-language texts, pact names)");
    return 0;
}
