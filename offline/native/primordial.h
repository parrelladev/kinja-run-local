#pragma once
// Primordial tier: pure rules (no IL2CPP or Android dependency). Design and numbers:
// docs/development/DLC_NIVEL_PRETO.md. A red +4 weapon (quality 15) awakens to Primordial;
// the state is per weapon id, saved in offline_save/primordial_state.json as
// {"Version":1,"WeaponMask":N} (bit = id - 1001). Quality stays 15, so every original
// screen, the batch fusion and the equipment save are untouched.
#include <algorithm>
#include <cstdint>
#include <string>

namespace kinja {

constexpr int32_t kPrimordialFirstId = 1001, kPrimordialCount = 8, kPrimordialQuality = 15;
constexpr int32_t kPrimordialCopyQuality = 11, kPrimordialCopies = 3;
constexpr uint32_t kPrimordialMaskAll = (1u << kPrimordialCount) - 1;

enum class ChargeKind { Kills, Combo };

struct PrimordialDef {
    int32_t weapon;
    ChargeKind kind;
    int32_t need;
    float seconds;           // duration of the special; 0 = instant
    int32_t attack_permille; // makes the eight weapons equal (11416 attack at level 300)
};

// Total attack read in the game with the complete red +4, level 300 set: 47070 with 1001,
// 49161 with 1002 and 1003, 54331 with 1004. The weapon is about 40-50% of the total, so the weapon-only target of the
// proposal (11416, from 7916, 8550 or 10917) becomes these factors on the damage: every weapon
// ends near 55500. A run has about 100 enemies, which sets the charge numbers.
constexpr PrimordialDef kPrimordial[kPrimordialCount] = {
    {1001, ChargeKind::Kills, 25, 8.0f, 1180},
    {1002, ChargeKind::Combo, 100, 5.0f, 1130},
    {1003, ChargeKind::Kills, 30, 4.0f, 1130},
    {1004, ChargeKind::Combo, 80, 2.0f, 1022},
    {1005, ChargeKind::Kills, 40, 0.6f, 1022},
    {1006, ChargeKind::Kills, 50, 8.0f, 1022},
    {1007, ChargeKind::Combo, 120, 6.0f, 1022},
    {1008, ChargeKind::Combo, 150, 1.2f, 1022},
};

// Damage of one blow of a special: the larger of a share of the attack and a share of the target's
// maximum life. Enemy life grows about 180 times from chapter 10 to 60 and the attack stops at the
// red set, so the attack alone would be worth nothing late in the game; the life share keeps every
// special equally strong in every chapter. Bosses take their own, much smaller share.
struct PrimordialBlow {
    int32_t attack_percent;
    int32_t life_permille;
    int32_t boss_permille;
    int32_t count;           // blows of a whole special on a target hit by all of them
};

// Same order as kPrimordial. Ashes kills everything else outright, so its blow only reaches the boss. Reasons and
// measurements: docs/development/PRIMORDIAL_BALANCE.md.
constexpr PrimordialBlow kPrimordialBlow[kPrimordialCount] = {
    {150, 125, 20, 16},   // 1001: cuts on the five closest enemies
    {2000, 800, 250, 1},  // 1002: the ice shatters, after 5 s of doubled damage
    {375, 125, 35, 8},    // 1003: volleys on the whole screen
    {250, 200, 35, 10},   // 1004: bolts on the healthiest enemy
    {1500, 850, 250, 1},  // 1005: the scythe
    {150, 120, 9, 24},    // 1006: each dive bites up to three enemies
    {150, 80, 4, 45},     // 1007: arrows, on top of the tripled main attack
    {1500, 1000, 350, 1}, // 1008: the slash, on the boss
};
constexpr PrimordialBlow kPrimordialChain{125, 60, 20, 10};  // 1004: arc of each bolt on every other enemy

// repeat: how many earlier specials already hit this boss. Each one halves the share of the next,
// so quick combo weapons cannot melt a boss with specials alone (the sum stays under twice the first).
// The life share grows with the level of the weapon (user decision, 31/12/2026): 60% of it at level 1, all of it from
// level 200 on. A fresh Celestial weapon is a big step without carrying weak gear alone, and upgrading it pays off.
constexpr int32_t kPrimordialFullLevel = 200, kPrimordialFirstPermille = 600;
constexpr int64_t primordial_life_permille(int32_t weapon_level) {
    const int32_t level = std::max(1, std::min(weapon_level, kPrimordialFullLevel));
    return kPrimordialFirstPermille + int64_t{1000 - kPrimordialFirstPermille} * (level - 1) / (kPrimordialFullLevel - 1);
}
constexpr int64_t primordial_blow(const PrimordialBlow& b, int32_t weapon_index, int64_t attack, int64_t max_life, bool boss,
                                  int32_t weapon_level, int32_t repeat = 0) {
    const int64_t by_attack = attack * b.attack_percent / 100 * kPrimordial[weapon_index].attack_permille / 1000;
    const int64_t share = boss ? (max_life * b.boss_permille / 1000) >> std::min(repeat, 16) : max_life * b.life_permille / 1000;
    return std::max(by_attack, share * primordial_life_permille(weapon_level) / 1000);
}

constexpr int32_t primordial_index(int64_t weapon) {
    return weapon >= kPrimordialFirstId && weapon < kPrimordialFirstId + kPrimordialCount
        ? static_cast<int32_t>(weapon - kPrimordialFirstId) : -1;
}

constexpr bool primordial_active(uint32_t mask, int64_t weapon, int64_t quality) {
    const int32_t i = primordial_index(weapon);
    return i >= 0 && quality == kPrimordialQuality && (mask & (1u << i)) != 0;
}

// ---- Charge of the equipped weapon during a run ----
struct PrimordialCharge {
    int32_t index = -1;      // -1: no Primordial weapon in this run
    int32_t need = 0;
    int32_t progress = 0;    // kills, or hits of the unbroken combo
    float combo_left = 0;
    float active_left = 0;
    float rest_left = 0;     // combo weapons: recharge after the effect
    bool ready = false;
    constexpr void start(int32_t i, int32_t divisor = 1) { index = i; need = std::max(1, kPrimordial[i].need / divisor); }
};

// Recharge of the combo weapons, from the end of the effect (user decision): hits do not count until
// it ends. It always runs, with or without enemies. Kill weapons have none: the enemies of a run
// already limit them.
constexpr float kComboRestSeconds = 15.0f;

// Seconds without a hit that break the combo, like the original (shorter as it grows).
constexpr float combo_window(int32_t combo) { return combo >= 20 ? 2.0f : combo >= 10 ? 3.0f : 5.0f; }

constexpr void charge_add(PrimordialCharge& c, ChargeKind kind) {
    if (c.index < 0 || c.ready || c.active_left > 0 || c.rest_left > 0 || kPrimordial[c.index].kind != kind) return;
    ++c.progress;
    if (kind == ChargeKind::Combo) c.combo_left = combo_window(c.progress);
    if (c.progress >= c.need) c.ready = true;
}

// The combo clock runs only with an enemy on screen: an empty stretch never breaks it.
// Breaking it loses the progress, but not a special that is already available.
constexpr void charge_tick(PrimordialCharge& c, float delta, bool enemy_on_screen) {
    if (c.index < 0) return;
    if (c.active_left > 0) {
        c.active_left = std::max(0.0f, c.active_left - delta);
        if (c.active_left <= 0 && kPrimordial[c.index].kind == ChargeKind::Combo) c.rest_left = kComboRestSeconds;
        return;
    }
    if (c.rest_left > 0) { c.rest_left = std::max(0.0f, c.rest_left - delta); return; }
    if (c.ready || c.progress == 0 || kPrimordial[c.index].kind != ChargeKind::Combo || !enemy_on_screen) return;
    c.combo_left -= delta;
    if (c.combo_left <= 0) c.progress = 0;
}

constexpr bool charge_use(PrimordialCharge& c) {
    if (c.index < 0 || !c.ready || c.active_left > 0) return false;
    c.ready = false;
    c.progress = 0;
    c.active_left = kPrimordial[c.index].seconds;
    return true;
}

// ---- Damage of normal hits with a Primordial weapon ----
constexpr int64_t primordial_outgoing(const PrimordialCharge& c, int64_t damage, bool main_attack, bool boss) {
    if (c.index < 0 || damage <= 0) return damage;
    int64_t out = damage * kPrimordial[c.index].attack_permille / 1000;
    if (c.active_left > 0) {
        const int32_t weapon = kPrimordial[c.index].weapon;
        if (weapon == 1002) out = boss ? out * 3 / 2 : out * 2;
        if (weapon == 1007 && main_attack) out *= 3;
    }
    return std::max<int64_t>(out, 1);
}

constexpr int32_t primordial_incoming(const PrimordialCharge& c, int32_t damage, bool force_kill) {
    if (force_kill || damage <= 1 || c.index < 0 || c.active_left <= 0 || kPrimordial[c.index].weapon != 1006) return damage;
    return damage / 2;
}

// ---- Save ----
inline std::string primordial_to_json(uint32_t mask) {
    return "{\"Version\":1,\"WeaponMask\":" + std::to_string(mask & kPrimordialMaskAll) + "}";
}

// Written only by the bridge, always in the exact form above.
inline bool primordial_from_json(std::string json, uint32_t& mask) {
    json.erase(std::remove_if(json.begin(), json.end(),
        [](char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }), json.end());
    for (uint32_t m = 0; m <= kPrimordialMaskAll; ++m)
        if (json == primordial_to_json(m) || json == "{\"WeaponMask\":" + std::to_string(m) + ",\"Version\":1}") {
            mask = m;
            return true;
        }
    return false;
}

}  // namespace kinja
