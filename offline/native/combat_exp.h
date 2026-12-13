#pragma once
#include <cstdint>
#include <climits>

namespace kinja {
// Explicit offline approximation; the original 1.9.1 server formula is unknown.
constexpr int combat_exp_for_kill(bool boss, bool elite) {
    return boss ? 50 : (elite ? 25 : 5);
}

// ---- Build 3: P3a + P4 (always together) ---------------------------------------
// P3a: gems per kill are fixed and never scaled by the chapter (0/10/20).
constexpr int64_t kKillGemCommon = 0;
constexpr int64_t kKillGemElite = 10;
constexpr int64_t kKillGemBoss = 20;
constexpr int64_t kill_gems(bool boss, bool elite) {
    return boss ? kKillGemBoss : (elite ? kKillGemElite : kKillGemCommon);
}
constexpr int kKillGoldCommon = 5, kKillGoldElite = 25, kKillGoldBoss = 50;
constexpr int combat_gold_for_kill(bool boss, bool elite) {
    return boss ? kKillGoldBoss : (elite ? kKillGoldElite : kKillGoldCommon);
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

inline bool combat_exp_to_credit(int64_t total, int64_t credited, int& delta) {
    if (total < 0 || credited < 0 || credited > total || total - credited > INT32_MAX)
        return false;
    delta = static_cast<int>(total - credited);
    return true;
}
}
