#include "../offline/native/combat_scrolls.h"
#include <cassert>
#include <cstdio>
#include <utility>
#include <vector>

namespace {
int count_of(const std::vector<std::pair<int, int>>& items, int id) {
    for (const auto& row : items) {
        if (row.first == id) return row.second;
    }
    return 0;
}
}  // namespace

int main() {
    using namespace kinja;

    // 1. Victory scroll floor tiers (Ch 1-4: 1, 5-9: 2, 10-19: 3, 20-29: 4, 30-39: 5, 40+: 6).
    assert(victory_scroll_floor(0) == 1);
    assert(victory_scroll_floor(1) == 1);
    assert(victory_scroll_floor(4) == 1);
    assert(victory_scroll_floor(5) == 2);
    assert(victory_scroll_floor(9) == 2);
    assert(victory_scroll_floor(10) == 3);
    assert(victory_scroll_floor(19) == 3);
    assert(victory_scroll_floor(20) == 4);
    assert(victory_scroll_floor(29) == 4);
    assert(victory_scroll_floor(30) == 5);
    assert(victory_scroll_floor(39) == 5);
    assert(victory_scroll_floor(40) == 6);
    assert(victory_scroll_floor(65) == 6);

    // 2. Boss-defeat consolation floor: max(1, floor(K / 2)).
    assert(boss_defeat_scroll_floor(1) == 1);
    assert(boss_defeat_scroll_floor(5) == 1);
    assert(boss_defeat_scroll_floor(10) == 1);
    assert(boss_defeat_scroll_floor(19) == 1);
    assert(boss_defeat_scroll_floor(20) == 2);
    assert(boss_defeat_scroll_floor(39) == 2);
    assert(boss_defeat_scroll_floor(40) == 3);

    // 3. Pity fix: both empty (0) and Hero Manual (6001) advance counter on eligible tables.
    int counter = 0;
    int pity_id = 0;
    for (int i = 0; i < 5; ++i) {
        assert(!scroll_pity_step(100110, 0, 1, i, counter, pity_id));
    }
    assert(counter == 5);
    for (int i = 5; i < 9; ++i) {
        assert(!scroll_pity_step(100110, kHeroManualItemId, 1, i, counter, pity_id));
    }
    assert(counter == 9);
    // 10th roll (Hero Manual) triggers pity and resets counter.
    assert(scroll_pity_step(100110, kHeroManualItemId, 1, 12, counter, pity_id));
    assert(counter == 0);
    assert(pity_id == 20001);

    // Natural scroll drop resets counter.
    assert(!scroll_pity_step(100110, 0, 1, 1, counter, pity_id));
    assert(counter == 1);
    assert(!scroll_pity_step(100110, 20004, 1, 2, counter, pity_id));
    assert(counter == 0);

    // Ineligible reward table does not advance counter.
    assert(!scroll_pity_step(100115, 0, 1, 3, counter, pity_id));
    assert(counter == 0);

    // Negative enemy_instance_id still maps cleanly into 20001..20006.
    counter = 9;
    assert(scroll_pity_step(100020, 0, 1, -1, counter, pity_id));
    assert(is_scroll_item(pity_id));

    // 4. Victory floor merges with existing drops.
    std::vector<std::pair<int, int>> win_rewards = {{20001, 2}, {6001, 5}};
    apply_scroll_floor(win_rewards, victory_scroll_floor(15));  // +3 each
    assert(count_of(win_rewards, 20001) == 5);
    assert(count_of(win_rewards, 20002) == 3);
    assert(count_of(win_rewards, 20006) == 3);
    assert(count_of(win_rewards, 6001) == 5);

    // 5. Boss defeat keeps only scroll drops (20001-20006) + boss floor, excludes non-scrolls.
    std::vector<std::pair<int, int>> pending = {{20001, 2}, {20003, 1}, {6001, 4}, {40001, 1}};
    std::vector<std::pair<int, int>> boss_rewards;
    collect_boss_defeat_scrolls(pending, 25, boss_rewards);  // Ch 25 -> +2 each
    assert(count_of(boss_rewards, 20001) == 4);
    assert(count_of(boss_rewards, 20002) == 2);
    assert(count_of(boss_rewards, 20003) == 3);
    assert(count_of(boss_rewards, 20006) == 2);
    assert(count_of(boss_rewards, 6001) == 4);  // manuals stay with who falls to the boss
    std::vector<std::pair<int, int>> early;      // before the boss: only the scrolls dropped, no floor
    collect_early_defeat_scrolls(pending, early);
    assert(early.size() == 2 && count_of(early, 20001) == 2 && count_of(early, 20003) == 1);
    assert(scaled_drop_count(6001, 6) == 12 && scaled_drop_count(20001, 1) == 1 && scaled_drop_count(6001, 0) == 0);
    assert(count_of(boss_rewards, 40001) == 0);

    // 6. Phase 2: HangUp conservative scroll rates (~25%-33% of original).
    assert(hangup_scrolls_per_6h_per_type(1) == 1);
    assert(hangup_scrolls_per_6h_per_type(9) == 1);
    assert(hangup_scrolls_per_6h_per_type(10) == 2);
    assert(hangup_scrolls_per_6h_per_type(19) == 2);
    assert(hangup_scrolls_per_6h_per_type(20) == 3);
    assert(hangup_scrolls_per_6h_per_type(29) == 3);
    assert(hangup_scrolls_per_6h_per_type(30) == 4);
    assert(hangup_scrolls_per_6h_per_type(39) == 4);
    assert(hangup_scrolls_per_6h_per_type(40) == 5);

    // Full 12h in Ch 15: what 6h and the three Quick Returns of 6h gave, +2 of every scroll type each.
    auto full = hangup_scrolls(15, kHangUpMaxSeconds, 7200);
    assert(full.size() == 6);
    for (int id = kScrollItemMin; id <= kScrollItemMax; ++id) assert(count_of(full, id) == 4 * 2);
    // Half of the time, half of it; more than 12h, no more.
    for (const auto& row : hangup_scrolls(15, 6 * 3600, 7200)) assert(row.second == 4);
    assert(hangup_scrolls(15, 30 * 3600, 7200) == full);

    // Short elapsed (10 min in Ch 15) -> 0 scrolls.
    assert(hangup_scrolls(15, 600, 7200).empty());

    // Partial elapsed (half an hour in Ch 15 -> 2 scrolls) rotates deterministically by last_claim hour.
    auto h1_a = hangup_scrolls(15, 1800, 0);      // offset 0 -> 20001, 20002
    assert(h1_a.size() == 2 && count_of(h1_a, 20001) == 1 && count_of(h1_a, 20002) == 1);
    auto h1_b = hangup_scrolls(15, 1800, 2 * 3600);  // offset 2 -> 20003, 20004
    assert(h1_b.size() == 2 && count_of(h1_b, 20003) == 1 && count_of(h1_b, 20004) == 1);
    // Preview == claim for the same seed_timestamp.
    assert(h1_b == hangup_scrolls(15, 1800, 2 * 3600));

    std::puts("combat_scrolls_test: OK");
    return 0;
}
