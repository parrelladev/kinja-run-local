#include "../offline/native/ui_payloads.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
bool contains(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
}

int main() {
    using namespace kinja;

    // Rarity tiers (EquipQualityCfg 1..15; Divine overrides).
    assert(std::strcmp(quality_rarity_key(0), "common") == 0);
    assert(std::strcmp(quality_rarity_key(1), "common") == 0);
    assert(std::strcmp(quality_rarity_key(2), "superior") == 0);
    assert(std::strcmp(quality_rarity_key(3), "rare") == 0);
    assert(std::strcmp(quality_rarity_key(4), "epic") == 0 && std::strcmp(quality_rarity_key(6), "epic") == 0);
    assert(std::strcmp(quality_rarity_key(7), "legendary") == 0 && std::strcmp(quality_rarity_key(10), "legendary") == 0);
    assert(std::strcmp(quality_rarity_key(11), "mythic") == 0 && std::strcmp(quality_rarity_key(15), "mythic") == 0);
    assert(std::strcmp(chest_rarity_key(4, 1), "divine") == 0);
    assert(std::strcmp(chest_rarity_key(3, 2), "rare") == 0);  // Sanguis keeps its quality tier
    assert(std::strcmp(halidom_rarity_key(0), "common") == 0 && std::strcmp(halidom_rarity_key(5), "legendary") == 0);

    // Skill card frames (UIFightPause.UpdateSkillBg).
    assert(std::strcmp(halidom_frame(0, 0, 0, 1001, 1), "dikuang") == 0);          // plain skill
    assert(std::strcmp(halidom_frame(2, 5, 0, 1001, 3), "dikuang") == 0);          // not weapon-tied
    assert(std::strcmp(halidom_frame(5, 5, 0, 1001, 1), "dikuang_s") == 0);        // maxed
    assert(std::strcmp(halidom_frame(5, 5, 1001, 1001, 1), "dikuang_ss") == 0);    // maxed, weapon-tied
    assert(std::strcmp(halidom_frame(1, 2, 1001, 1001, 1), "dikuang") == 0);       // weapon-tied by qulity
    assert(std::strcmp(halidom_frame(1, 2, 1001, 1001, 2), "dikuang_s") == 0);
    assert(std::strcmp(halidom_frame(1, 2, 1001, 1001, 3), "dikuang_sss") == 0);
    assert(std::strcmp(halidom_frame(1, 2, 1002, 1001, 3), "dikuang") == 0);       // other weapon
    assert(std::strcmp(halidom_frame(0, 0, 1001, 1001, 0), "dikuang") == 0);

    // Sprite names match tools/assets/extract_ui_sprites.py.
    assert(equip_sprite("1001") == "eq_1001.webp");
    assert(item_sprite("hero_exp") == "it_hero_exp.webp");
    assert(halidom_sprite("fu_huoqiu") == "hal_fu_huoqiu.webp");
    assert(halidom_sprite("a b/..") == "hal_a_b___.webp");
    assert(equip_sprite("").empty());

    // Chest types.
    assert(std::strcmp(chest_type_key(101), "bronze") == 0 && std::strcmp(chest_type_key(1010), "bronze") == 0);
    assert(std::strcmp(chest_type_key(115), "diamond") == 0 && std::strcmp(chest_type_key(108), "diamond") == 0);
    assert(std::strcmp(chest_type_key(102), "weapon") == 0 && std::strcmp(chest_type_key(116), "weapon") == 0);

    // Prices: keys first, then currency (same routes as the purchase).
    ChestPrice p = chest_price(101, 999, 0, 0, 0, 0);
    assert(p.known && !p.affordable && p.cost == 1000 && std::strcmp(p.icon, "icon_coin.png") == 0);
    p = chest_price(101, 0, 0, 1, 0, 0);
    assert(p.affordable && p.cost == 1 && std::strcmp(p.icon, "icon_key_bronze.png") == 0);
    p = chest_price(1010, 9000, 0, 9, 0, 0);
    assert(p.affordable && p.cost == 9000);
    p = chest_price(108, 0, 2199, 0, 9, 50);
    assert(!p.affordable && p.cost == 2200 && std::strcmp(p.icon, "icon_diamond.png") == 0);
    p = chest_price(116, 0, 0, 0, 9, 10);
    assert(p.affordable && p.cost == 10 && std::strcmp(p.icon, "it_1004.webp") == 0);
    p = chest_price(102, 0, 0, 0, 0, 5);  // weapon x1 does not take the Uncommon Key
    assert(!p.affordable && p.cost == 250);
    p = chest_price(115, 0, 0, 0, 1, 0);
    assert(p.affordable && std::strcmp(p.icon, "icon_key.png") == 0);
    assert(!chest_price(999, 1 << 30, 1 << 30, 99, 99, 99).known);

    // JSON escape and JNI-safe UTF-8.
    assert(json_escape("a\"b\\c\n\x01") == "a\\\"b\\\\c\\n\\u0001");
    const uint16_t pt[] = {u'B', 0x00E1, u'u'};  // Báu
    assert(utf16_to_utf8(pt, 3) == "B\xC3\xA1" "u");
    const uint16_t zh[] = {0x94C1};               // 铁
    assert(utf16_to_utf8(zh, 1) == "\xE9\x93\x81");
    const uint16_t emoji[] = {0xD83D, 0xDE00, 0};  // surrogates as two 3-byte units, NUL dropped
    const std::string e = utf16_to_utf8(emoji, 3);
    assert(e.size() == 6 && static_cast<unsigned char>(e[0]) == 0xED);

    // Reveal payload.
    std::vector<RevealReward> rewards(2);
    rewards[0].id = 1229; rewards[0].item_id = 1004; rewards[0].name = "Martelo \"Thor\"";
    rewards[0].sprite = "eq_1004.webp"; rewards[0].rarity = "divine";
    rewards[1].id = 4311; rewards[1].item_id = 4001; rewards[1].name = "Pedra"; rewards[1].sprite = "it_60001.webp";
    rewards[1].rarity = "epic"; rewards[1].qty = 5;
    rewards[0].frame = equip_frame(4, 1); rewards[0].part = 1;
    const std::string rj = reveal_json(108, 7, rewards, chest_price(108, 0, 3000, 0, 0, 0));
    assert(contains(rj, "\"serial\":7,\"chestId\":108,\"chestType\":\"diamond\""));
    assert(contains(rj, "\"name\":\"Martelo \\\"Thor\\\"\""));
    assert(contains(rj, "\"qty\":5"));
    assert(contains(rj, "\"rarity\":\"divine\",\"frame\":\"q4\",\"part\":1,"));
    assert(contains(rj, "\"rarity\":\"epic\",\"frame\":\"item\",\"part\":0,"));
    assert(equip_frame(1, 0) == "q1" && equip_frame(2, 0) == "q2" && equip_frame(6, 0) == "q4");
    assert(equip_frame(7, 0) == "q5" && equip_frame(15, 0) == "q6" && equip_frame(3, 2) == "s3");  // Sanguis has its own
    assert(contains(rj, "\"again\":{\"enabled\":true,\"icon\":\"icon_diamond.png\",\"cost\":2200}"));

    // Sound whitelist.
    assert(std::strcmp(ui_sound_for_event("open"), "audio_open_chest") == 0);
    assert(std::strcmp(ui_sound_for_event("collect"), "audio_qianbi") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_tab"), "audio_button") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_death_open"), "audio_e_stamp") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_last_chance"), "audio_e_stamp") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_countdown_tick"), "audio_resurgence_countdown") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_countdown_tick_low"), "audio_resurgence_countdown") == 0);
    assert(std::strcmp(ui_sound_for_event("ui_error"), "audio_button") == 0);
    assert(ui_sound_for_event("reveal_common") == nullptr);
    assert(ui_sound_for_event("audio_button") == nullptr);  // raw game names are not accepted
    assert(ui_sound_for_event("") == nullptr);

    // Pause payload and repeated skill picks.
    std::vector<int> counts;
    const std::vector<int> uniq = unique_in_order({30012, 1137, 30012, 30012}, counts);
    assert(uniq.size() == 2 && uniq[0] == 30012 && counts[0] == 3 && counts[1] == 1);
    PauseState s;
    s.lang = 8; s.chapter = 12; s.stage = 5; s.max_stage = 10;
    PausePact fury; fury.index = 4; fury.key = "fury"; fury.name = "Fúria"; fury.bonus_pct = 25; fury.stacks = 3; fury.max_stacks = 5;
    s.pacts.push_back(fury);
    PauseSkill k; k.id = 30012; k.name = "Arma"; k.desc = "Projéteis +1"; k.sprite = "hal_feibiao.webp";
    k.rarity = "superior"; k.stacks = 3; k.level = 2; k.max_level = 4; k.frame = "dikuang_s";
    s.skills.push_back(k);
    const std::string pj = pause_json(s);
    assert(contains(pj, "\"chapter\":12,\"stage\":5,\"maxStage\":10,\"pacts\":["));
    assert(!contains(pj, "gold"));  // the pause menu shows no run gold (user decision)
    assert(contains(pj, "\"id\":\"fury\",\"index\":4"));
    assert(contains(pj, "\"stacks\":3,\"maxStacks\":5"));
    assert(contains(pj, "\"frame\":\"hal_dikuang_s.webp\",\"level\":2,\"maxLevel\":4,\"stacks\":3"));
    assert(contains(pj, "\"audio\":{\"sound\":100,\"music\":100,\"sensitivity\":33}"));

    // Death payload (normal and Hardcore).
    DeathState ds;
    ds.lang = 8; ds.chapter = 7; ds.stage = 4; ds.max_stage = 10;
    ds.revives_max = 2; ds.revives_used = 1; ds.can_revive = true; ds.hardcore = false; ds.countdown = 10;
    const std::string dj = death_json(ds);
    assert(contains(dj, "\"langIdx\":8,\"chapter\":7,\"stage\":4,\"maxStage\":10"));
    assert(contains(dj, "\"revivesMax\":2,\"revivesUsed\":1,\"canRevive\":true,\"hardcore\":false,\"countdown\":10"));
    DeathState hc;
    hc.lang = 2; hc.chapter = 3; hc.stage = 9; hc.max_stage = 10;
    hc.revives_max = 0; hc.revives_used = 0; hc.can_revive = false; hc.hardcore = true; hc.countdown = 10;
    const std::string hcj = death_json(hc);
    assert(contains(hcj, "\"revivesMax\":0,\"revivesUsed\":0,\"canRevive\":false,\"hardcore\":true"));

    std::puts("ui_payloads_test: OK");
    return 0;
}
