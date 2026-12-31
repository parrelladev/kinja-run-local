#pragma once
#include <cstdint>
#include <climits>

namespace kinja {
// Explicit offline approximation; the original 1.9.1 server formula is unknown.
constexpr int combat_exp_for_kill(bool boss, bool elite) {
    return boss ? 50 : (elite ? 25 : 5);
}

// ---- Build 3: P3a + P4 (always together) ---------------------------------------
// Gems per kill: half of the gold this kill pays, after the chapter scale
// (user decision 13/12/2026, replacing the fixed P3a 0/10/20). Floors per kill.
constexpr int64_t kill_gems_from_gold(int64_t kill_gold) {
    return kill_gold > 0 ? kill_gold / 2 : 0;
}
// User-requested 3x combat gold multiplier (15/12/2026): base 15/75/150 (was 5/25/50);
// kill EXP stays 5/25/50 and kill gems remain floor(kill_gold / 2).
constexpr int kKillGoldMultiplier = 3;
constexpr int kKillGoldCommon = 5 * kKillGoldMultiplier;
constexpr int kKillGoldElite = 25 * kKillGoldMultiplier;
constexpr int kKillGoldBoss = 50 * kKillGoldMultiplier;
constexpr int combat_gold_for_kill(bool boss, bool elite) {
    return boss ? kKillGoldBoss : (elite ? kKillGoldElite : kKillGoldCommon);
}

// Idle gains. Gold is 3x the table (user request, 15/12/2026). The Quick Return, three free taps a day worth 6 h each,
// became part of them (user request, 27/12/2026): everything comes twice as fast and piles up for 12 h instead of 6, so
// one visit a day pays what it paid with the three taps. Clamped so that a full claim never overflows int32_t.
constexpr int kHangUpSpeed = 2;
constexpr int kHangUpMaxHours = 12;
constexpr int kHangUpGoldMultiplier = 3 * kHangUpSpeed;
constexpr int scale_hangup_gold(int hour_gold) {
    if (hour_gold <= 0) return 0;
    const int64_t scaled = static_cast<int64_t>(hour_gold) * kHangUpGoldMultiplier;
    const int64_t max_safe = INT32_MAX / kHangUpMaxHours;
    return static_cast<int>(scaled > max_safe ? max_safe : scaled);
}

// P4: gold and EXP per kill scale with TimeGainCfg.hour_exp of the PLAYED
// chapter's own row (key = region id = chapter + 1). 150 is Chapter 1, the
// 1.0x base; an unknown or lower value falls back to 1.0x, never to the
// highest unlocked chapter. Integer rounding to nearest.
constexpr int64_t kKillScaleBaseHourExp = 150;
inline int64_t scale_kill_reward(int64_t base, int64_t hour_exp_active_chapter) {
    const int64_t clamped = hour_exp_active_chapter > kKillScaleBaseHourExp ? hour_exp_active_chapter
                                                                            : kKillScaleBaseHourExp;
    return (base * clamped + kKillScaleBaseHourExp / 2) / kKillScaleBaseHourExp;
}

// Full payout (100%) of accumulated gold/gems/EXP when the player reaches the
// chapter boss without defeating it (chapter unlock and victory-only rewards still require a win).
constexpr int64_t boss_fail_payout(int64_t total) {
    return total > 0 ? total : 0;
}

// Dying before the boss keeps half of the gold and EXP of the run (user decision, 31/12/2026: a defeat paid nothing).
// No gems, which would speed up the first days; quitting from the pause still pays nothing.
constexpr int64_t early_defeat_payout(int64_t total) {
    return total > 0 ? total / 2 : 0;
}

inline bool combat_exp_to_credit(int64_t total, int64_t credited, int& delta) {
    if (total < 0 || credited < 0 || credited > total || total - credited > INT32_MAX)
        return false;
    delta = static_cast<int>(total - credited);
    return true;
}
}
