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
        if (is_scroll_item(row.first) && row.second > 0) {
            merge_reward_item(out_rewards, row.first, row.second);
        }
    }
    apply_scroll_floor(out_rewards, boss_defeat_scroll_floor(chapter));
}

}  // namespace kinja
