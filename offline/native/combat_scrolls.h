#pragma once
// Offline combat scroll (20001-20006) drop pity and guaranteed floor rules (v2.5).
// Pure logic, testable on host without IL2CPP/Android dependencies.
//
// Phase 1 progression balance:
// 1. Pity fix for Chapters 10+: Hero Manual (6001) occupies 50% of common monster pools
//    from Chapter 10 onward, so counting 6001 alongside empty rolls (0) restores the
//    10-roll scroll pity without suppressing the rolled 6001 drop.
// 2. Guaranteed victory floor (+K of each scroll 20001-20006) scaled by chapter tier:
//      Ch 1-4: +1 | Ch 5-9: +2 | Ch 10-19: +3 | Ch 20-29: +4 | Ch 30-39: +5 | Ch 40+: +6
// 3. Boss-reached defeat consolation (boss_partial_payout):
//      Keeps 100% of scroll drops (20001-20006) rolled during the run + max(1, floor(K/2))
//      of each scroll type (+1 for Ch 1-19, +2 for Ch 20-39, +3 for Ch 40+).

#include "combat_exp.h"  // kHangUpSpeed, kHangUpMaxHours

#include <algorithm>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace kinja {

constexpr int kScrollItemMin = 20001;
constexpr int kScrollItemMax = 20006;
constexpr int kScrollTypeCount = 6;
constexpr int kHeroManualItemId = 6001;
constexpr int kScrollPityThreshold = 10;
// Hero Manuals of the enemies, against the table (user decision, 31/12/2026): they were the slowest resource by far.
constexpr int kHeroManualDropMultiplier = 2;
constexpr int64_t scaled_drop_count(int item_id, int count) {
    return item_id == kHeroManualItemId && count > 0 ? int64_t{count} * kHeroManualDropMultiplier : count;
}

inline bool is_scroll_item(int item_id) {
    return item_id >= kScrollItemMin && item_id <= kScrollItemMax;
}

inline bool is_scroll_pity_reward_table(int reward_id) {
    return reward_id >= 100020 && reward_id <= 100990 && (reward_id % 10) == 0;
}

// Advances the per-run scroll pity counter for one monster drop roll.
// Returns true and sets pity_scroll_id (20001-20006) when pity triggers.
// Note: when rolled_item_id == 6001 triggers pity, callers must keep the 6001 drop
// AND also queue pity_scroll_id so the Hero Manual is never lost.
inline bool scroll_pity_step(int reward_id, int rolled_item_id, int rolled_item_num,
                             int enemy_instance_id, int& counter, int& pity_scroll_id) {
    pity_scroll_id = 0;
    if (is_scroll_item(rolled_item_id)) {
        counter = 0;
        return false;
    }
    const bool counts_toward_pity = (rolled_item_id == 0 || rolled_item_id == kHeroManualItemId);
    if (!counts_toward_pity || rolled_item_num <= 0 || !is_scroll_pity_reward_table(reward_id)) {
        return false;
    }
    ++counter;
    if (counter >= kScrollPityThreshold) {
        counter = 0;
        pity_scroll_id = kScrollItemMin + ((enemy_instance_id % kScrollTypeCount + kScrollTypeCount) % kScrollTypeCount);
        return true;
    }
    return false;
}

// Guaranteed victory floor per scroll type (20001-20006) for displayed chapter (1-based).
inline int victory_scroll_floor(int chapter) {
    if (chapter <= 4) return 1;
    if (chapter <= 9) return 2;
    if (chapter <= 19) return 3;
    if (chapter <= 29) return 4;
    if (chapter <= 39) return 5;
    return 6;
}

// Guaranteed boss-defeat floor per scroll type (20001-20006): max(1, floor(K / 2)).
inline int boss_defeat_scroll_floor(int chapter) {
    const int k = victory_scroll_floor(chapter);
    return std::max(1, k / 2);
}

inline void merge_reward_item(std::vector<std::pair<int, int>>& rewards, int item_id, int count) {
    if (item_id <= 0 || count <= 0) return;
    for (auto& row : rewards) {
        if (row.first == item_id) {
            const int64_t sum = static_cast<int64_t>(row.second) + static_cast<int64_t>(count);
            row.second = static_cast<int>(std::min<int64_t>(sum, std::numeric_limits<int>::max()));
            return;
        }
    }
    rewards.emplace_back(item_id, count);
}

inline void apply_scroll_floor(std::vector<std::pair<int, int>>& rewards, int per_type_count) {
    if (per_type_count <= 0) return;
    for (int id = kScrollItemMin; id <= kScrollItemMax; ++id) {
        merge_reward_item(rewards, id, per_type_count);
    }
}

inline void collect_boss_defeat_scrolls(const std::vector<std::pair<int, int>>& pending_items,
                                        int chapter,
                                        std::vector<std::pair<int, int>>& out_rewards) {
    for (const auto& row : pending_items) {
        if ((is_scroll_item(row.first) || row.first == kHeroManualItemId) && row.second > 0) {
            merge_reward_item(out_rewards, row.first, row.second);
        }
    }
    apply_scroll_floor(out_rewards, boss_defeat_scroll_floor(chapter));
}

// Dying before the boss: the scrolls dropped in the run, with no floor.
inline void collect_early_defeat_scrolls(const std::vector<std::pair<int, int>>& pending_items,
                                         std::vector<std::pair<int, int>>& out_rewards) {
    for (const auto& row : pending_items)
        if (is_scroll_item(row.first) && row.second > 0) merge_reward_item(out_rewards, row.first, row.second);
}

// Phase 2 (HangUp conservative passive scrolls, ~25%-33% of original online rate):
// Scrolls of EACH type (20001-20006) granted per full 6-hour block (or Quick Return):
//   Ch 1-9: 1/type (6/6h = 1/h) | Ch 10-19: 2/type (12/6h = 2/h) | Ch 20-29: 3/type (18/6h = 3/h)
//   Ch 30-39: 4/type (24/6h = 4/h) | Ch 40+: 5/type (30/6h = 5/h)
constexpr int64_t kHangUpMaxSeconds = kHangUpMaxHours * 3600;

inline int hangup_scrolls_per_6h_per_type(int chapter) {
    if (chapter <= 9) return 1;
    if (chapter <= 19) return 2;
    if (chapter <= 29) return 3;
    if (chapter <= 39) return 4;
    return 5;
}

// Deterministic accrual for both GetHangUpData preview and RewardHangUp claim.
// elapsed_seconds is clamped to 12 h, and everything comes at twice the rate of the table above (kHangUpSpeed,
// the old Quick Return). For partial blocks, the remainder
// rotates across 20001-20006 using (seed_timestamp / 3600) % 6 so preview == claim
// for a given claim window without always favoring 20001.
inline std::vector<std::pair<int, int>> hangup_scrolls(int chapter, int64_t elapsed_seconds,
                                                       int64_t seed_timestamp) {
    std::vector<std::pair<int, int>> out;
    const int64_t clamped = std::max<int64_t>(0, std::min<int64_t>(elapsed_seconds, kHangUpMaxSeconds));
    const int per_6h_type = hangup_scrolls_per_6h_per_type(chapter);
    // total = (speed * per_6h_type * 6 * clamped) / 21600 == (speed * per_6h_type * clamped) / 3600
    const int total = static_cast<int>((static_cast<int64_t>(kHangUpSpeed * per_6h_type) * clamped) / 3600);
    if (total <= 0) return out;
    const int base = total / kScrollTypeCount;
    const int rem = total % kScrollTypeCount;
    const int64_t hour_bucket = seed_timestamp >= 0 ? (seed_timestamp / 3600) : 0;
    const int offset = static_cast<int>(hour_bucket % kScrollTypeCount);
    for (int i = 0; i < kScrollTypeCount; ++i) {
        int count = base;
        // Distribute the remainder across types starting at `offset` (wrapping around 0..5).
        const int dist = (i - offset + kScrollTypeCount) % kScrollTypeCount;
        if (dist < rem) ++count;
        if (count > 0) out.emplace_back(kScrollItemMin + i, count);
    }
    return out;
}

}  // namespace kinja
