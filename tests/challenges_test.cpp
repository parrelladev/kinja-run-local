#include <cassert>
#include <cstdio>
#include <string>

#include "../offline/native/challenges.h"

static int find_item(const kinja::ChallengeRewardBundle& b, int32_t item_id) {
    for (const auto& kv : b.items) {
        if (kv.first == item_id) return kv.second;
    }
    return 0;
}

static void test_daily_selection_and_rollover() {
    const auto d1 = kinja::select_dailies_for_day(20261216);
    const auto d1_again = kinja::select_dailies_for_day(20261216);
    assert(d1 == d1_again);
    assert(d1[0] == kinja::DailyKind::Kills || d1[0] == kinja::DailyKind::Bosses);
    assert(d1[1] == kinja::DailyKind::NoReviveClear || d1[1] == kinja::DailyKind::LowHitClear);
    assert(d1[2] == kinja::DailyKind::OpenChest || d1[2] == kinja::DailyKind::EquipUpgrade);

    kinja::ChallengesState s;
    kinja::ensure_daily_day(s, 20261216);
    assert(s.daily_day == 20261216);
    s.daily_progress = {10, 1, 1};
    s.daily_claimed = {false, true, false};
    s.daily_bonus_claimed = true;
    s.stats.total_kills = 420;
    s.ach_claimed[0] = 1;

    // Same day does not reset
    kinja::ensure_daily_day(s, 20261216);
    assert(s.daily_progress[0] == 10 && s.daily_claimed[1] && s.daily_bonus_claimed);

    // Next day resets dailies, preserves cumulative stats and achievements
    kinja::ensure_daily_day(s, 20261217);
    assert(s.daily_day == 20261217);
    assert(!s.daily_bonus_claimed);
    assert(s.daily_progress[0] == 0 && s.daily_progress[1] == 0 && s.daily_progress[2] == 0);
    assert(!s.daily_claimed[0] && !s.daily_claimed[1] && !s.daily_claimed[2]);
    assert(s.stats.total_kills == 420);
    assert(s.ach_claimed[0] == 1);
}

static void test_combat_and_progression_events() {
    kinja::ChallengesState s;
    const int32_t day = 20261216;
    kinja::ensure_daily_day(s, day);

    // Early abandon (not won, didn't reach boss): counts nothing
    kinja::CombatChallengeEvent abandon{false, false, 40, 0, 0, 2, 3};
    kinja::record_combat_result(s, day, abandon);
    assert(s.stats.total_kills == 0);
    assert(s.stats.total_clears == 0);

    // Defeat at boss: counts kills, does NOT count clear/no-revive/low-hit/max_chapter
    kinja::CombatChallengeEvent boss_loss{false, true, 60, 0, 0, 3, 4};
    kinja::record_combat_result(s, day, boss_loss);
    assert(s.stats.total_kills == 60);
    assert(s.stats.total_clears == 0);
    assert(s.stats.no_revive_clears == 0);
    assert(s.stats.low_hit_clears == 0);
    assert(s.stats.max_chapter == 1);

    // Victory with 0 revives and 3 hits (<= 5)
    kinja::CombatChallengeEvent win{true, true, 120, 1, 0, 3, 6};
    kinja::record_combat_result(s, day, win);
    assert(s.stats.total_kills == 180);
    assert(s.stats.total_bosses == 1);
    assert(s.stats.total_clears == 1);
    assert(s.stats.no_revive_clears == 1);
    assert(s.stats.low_hit_clears == 1);
    assert(s.stats.max_chapter == 6);

    // Victory with 1 revive and 9 hits: counts clear & kills, not no-revive or low-hit
    kinja::CombatChallengeEvent win2{true, true, 90, 1, 1, 9, 4};
    kinja::record_combat_result(s, day, win2);
    assert(s.stats.total_kills == 270);
    assert(s.stats.total_bosses == 2);
    assert(s.stats.total_clears == 2);
    assert(s.stats.no_revive_clears == 1);
    assert(s.stats.low_hit_clears == 1);
    assert(s.stats.max_chapter == 6); // monotonic

    kinja::record_chest_opened(s, day, 1);
    kinja::record_equip_upgrade_or_fusion(s, day, 2);
    assert(s.stats.chests_opened == 1);
    assert(s.stats.equip_upgrades == 2);

    // All 3 dailies for the day should now be complete
    assert(kinja::completed_daily_count(s) == 3);
    assert(kinja::claimable_daily_count(s) == 4); // 3 dailies + 1 bonus

    // Claim slot 0 idempotently
    kinja::ChallengeRewardBundle b0;
    assert(kinja::claim_daily(s, 0, b0));
    assert(!b0.empty());
    kinja::ChallengeRewardBundle b0_dup;
    assert(!kinja::claim_daily(s, 0, b0_dup));
    assert(b0_dup.empty());

    // Claim all remaining dailies + 3/3 bonus
    kinja::ChallengeRewardBundle rest;
    assert(kinja::claim_all_daily(s, rest));
    assert(find_item(rest, 1002) == 1);   // Divine Key from 3/3 bonus
    assert(find_item(rest, 40001) >= 2);  // Blue crystals from bonus (+ skill daily)
    assert(kinja::claimable_daily_count(s) == 0);
    assert(!kinja::claim_all_daily(s, rest));
}

static void test_achievement_tiers_and_claim_all() {
    kinja::ChallengesState s;
    s.stats.total_kills = 3000; // satisfies tier 0 (500) and tier 1 (2500), not tier 2 (10000)
    assert(kinja::claimable_achievement_count(s) == 1);

    kinja::ChallengeRewardBundle b1;
    assert(kinja::claim_achievement(s, 0, b1));
    assert(b1.gems == 100);
    assert(s.ach_claimed[0] == 1);

    kinja::ChallengeRewardBundle b2;
    assert(kinja::claim_achievement(s, 0, b2));
    assert(b2.gems == 200 && find_item(b2, 40001) == 3);
    assert(s.ach_claimed[0] == 2);

    kinja::ChallengeRewardBundle b3;
    assert(!kinja::claim_achievement(s, 0, b3)); // 3000 < 10000
    assert(b3.empty());

    // Claim all across multiple achievements
    s.stats.no_revive_clears = 6; // tiers 0 (1) and 1 (5)
    kinja::ChallengeRewardBundle all;
    assert(kinja::claim_all_achievements(s, all));
    assert(s.ach_claimed[2] == 2);
    assert(find_item(all, 40001) == 6); // 2 + 4
    assert(find_item(all, 1002) == 1);
    assert(kinja::claimable_achievement_count(s) == 0);
}

static void test_persistence_roundtrip_and_rejection() {
    kinja::ChallengesState orig;
    orig.daily_day = 20261216;
    orig.daily_bonus_claimed = true;
    orig.daily_progress = {150, 1, 1};
    orig.daily_claimed = {true, false, true};
    orig.stats.total_kills = 12345;
    orig.stats.total_bosses = 77;
    orig.stats.total_clears = 88;
    orig.stats.no_revive_clears = 12;
    orig.stats.low_hit_clears = 5;
    orig.stats.max_chapter = 22;
    orig.stats.chests_opened = 40;
    orig.stats.equip_upgrades = 61;
    orig.ach_claimed = {3, 2, 2, 2, 2, 2};

    const std::string json = kinja::serialize_challenges_state(orig);
    kinja::ChallengesState parsed;
    assert(kinja::parse_challenges_state(json, parsed));
    assert(kinja::serialize_challenges_state(parsed) == json);

    // Reject bad versions, bad dates, out-of-range achievement tiers, trailing garbage
    kinja::ChallengesState bad;
    assert(!kinja::parse_challenges_state("{}", bad));
    assert(!kinja::parse_challenges_state(json + "x", bad));
    std::string bad_ver = json;
    bad_ver.replace(bad_ver.find("\"Version\":1"), 11, "\"Version\":2");
    assert(!kinja::parse_challenges_state(bad_ver, bad));

    std::string bad_tier = json;
    bad_tier.replace(bad_tier.find("[3,2,2,2,2,2]"), 13, "[9,2,2,2,2,2]");
    assert(!kinja::parse_challenges_state(bad_tier, bad));

    // UI JSON builder smoke check
    kinja::ChallengeUiContext ctx;
    ctx.lang = "pt";
    ctx.reset_in = "04h 15m";
    ctx.gold = 90000;
    ctx.gems = 500;
    ctx.crystals = 7;
    ctx.keys = 3;
    const std::string ui = kinja::build_challenges_ui_json(orig, ctx);
    assert(ui.find("\"lang\":\"pt\"") != std::string::npos);
    assert(ui.find("\"dailies\":[") != std::string::npos);
    assert(ui.find("\"achievements\":[") != std::string::npos);
}

int main() {
    test_daily_selection_and_rollover();
    test_combat_and_progression_events();
    test_achievement_tiers_and_claim_all();
    test_persistence_roundtrip_and_rejection();
    std::printf("PASS challenges_test\n");
    return 0;
}
