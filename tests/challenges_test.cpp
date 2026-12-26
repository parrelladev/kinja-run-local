#include <cassert>
#include <cstdio>
#include <set>
#include <string>

#include "../offline/native/challenges.h"

static int find_item(const kinja::ChallengeRewardBundle& b, int32_t item_id) {
    for (const auto& kv : b.items) {
        if (kv.first == item_id) return kv.second;
    }
    return 0;
}

static void test_catalog_integrity() {
    assert(kinja::daily_pool().size() == 42);
    assert(kinja::achievement_catalog().size() == 54);
    assert(kinja::total_achievement_tiers() == 237);

    std::set<std::string> daily_ids;
    for (size_t i = 0; i < kinja::daily_pool().size(); ++i) {
        const auto& d = kinja::daily_pool()[i];
        assert(d.id_num == static_cast<int32_t>(i));
        assert(d.target > 0);
        assert(daily_ids.insert(d.id).second);
    }

    std::set<std::string> ach_ids;
    for (const auto& a : kinja::achievement_catalog()) {
        assert(a.tier_count >= 3 && a.tier_count <= 5);
        assert(ach_ids.insert(a.id).second);
        int64_t prev = 0;
        for (int t = 0; t < a.tier_count; ++t) {
            assert(a.tiers[t].target > prev);
            assert(a.tiers[t].r1.item_id > 0 && a.tiers[t].r1.amount > 0);
            prev = a.tiers[t].target;
        }
    }
}

static void test_daily_selection_and_rollover() {
    const auto d1 = kinja::select_dailies_for_day(20261216);
    const auto d1_again = kinja::select_dailies_for_day(20261216);
    assert(d1 == d1_again);
    assert((d1[0] >= 0 && d1[0] < 13) || d1[0] == 39);
    assert((d1[1] >= 13 && d1[1] < 26) || d1[1] == 40);
    assert((d1[2] >= 26 && d1[2] < 39) || d1[2] == 41);

    kinja::ChallengesState s;
    kinja::ensure_daily_day(s, 20261216);
    s.daily_progress = {10, 1, 1};
    s.daily_claimed = {false, true, false};
    s.daily_bonus_claimed = true;
    s.stat(kinja::ChallengeStat::TotalKills) = 420;
    s.ach_claimed[0] = 1;

    kinja::ensure_daily_day(s, 20261216);
    assert(s.daily_progress[0] == 10 && s.daily_claimed[1] && s.daily_bonus_claimed);

    kinja::ensure_daily_day(s, 20261217);
    assert(s.daily_day == 20261217);
    assert(!s.daily_bonus_claimed);
    assert(s.daily_progress[0] == 0 && s.daily_progress[1] == 0 && s.daily_progress[2] == 0);
    assert(!s.daily_claimed[0] && !s.daily_claimed[1] && !s.daily_claimed[2]);
    assert(s.stat(kinja::ChallengeStat::TotalKills) == 420);
    assert(s.ach_claimed[0] == 1);
}

// Locked Pacts (before Chapter 5) never appear among the challenges of the day.
static void test_dailies_before_pacts() {
    const auto is_pact = [](int32_t i) { return i >= 39; };
    std::array<int, 3> swapped{};
    for (int month = 1; month <= 12; ++month)
        for (int d = 1; d <= 28; ++d) {
            const int32_t day = 20270000 + month * 100 + d;
            const auto open = kinja::select_dailies_for_day(day);
            const auto closed = kinja::select_dailies_for_day(day, false);
            for (int i = 0; i < 3; ++i) {
                assert(closed[i] >= i * 13 && closed[i] < (i + 1) * 13);
                assert(is_pact(open[i]) || open[i] == closed[i]);
                if (!is_pact(open[i])) continue;
                ++swapped[i];
                // Reaching Chapter 5 that day: progress is not carried over, a finished one stays finished.
                for (const bool done : {false, true}) {
                    kinja::ChallengesState s;
                    kinja::ensure_daily_day(s, day);
                    kinja::sync_profile_snapshots(s, 4, 1, 0, 0, 1, 1, 1, 1);
                    assert(kinja::active_dailies(s) == closed);
                    const int32_t target = kinja::daily_pool()[static_cast<size_t>(closed[i])].target;
                    s.daily_progress[i] = done ? target : target - 1;
                    kinja::sync_profile_snapshots(s, 5, 1, 0, 0, 1, 1, 1, 1);
                    assert(kinja::active_dailies(s) == open);
                    assert(s.daily_progress[i] == (done ? kinja::daily_pool()[static_cast<size_t>(open[i])].target : 0));
                }
            }
        }
    assert(swapped[0] > 0 && swapped[1] > 0 && swapped[2] > 0);
}

static void test_combat_mastery_and_streaks() {
    kinja::ChallengesState s;
    const int32_t day = 20261216;
    kinja::ensure_daily_day(s, day);

    // Abandon counts nothing
    kinja::CombatChallengeEvent abandon;
    abandon.kills = 40;
    kinja::record_combat_result(s, day, abandon);
    assert(s.stat(kinja::ChallengeStat::TotalKills) == 0);

    // Flawless speedrun victory with Frost Wand (1002) and Hero 4002
    kinja::CombatChallengeEvent win1;
    win1.won = true;
    win1.reached_boss = true;
    win1.kills = 120;
    win1.elites_killed = 4;
    win1.bosses_killed = 1;
    win1.revives_used = 0;
    win1.hits_taken = 0;
    win1.chapter = 8;
    win1.score = 25000;
    win1.best_single_hit = 12000;
    win1.ground_coins = 400;
    win1.duration_seconds = 145;
    win1.weapon_equip_id = 1002;
    win1.hero_id = 4002;
    kinja::record_combat_result(s, day, win1);

    assert(s.stat(kinja::ChallengeStat::TotalKills) == 120);
    assert(s.stat(kinja::ChallengeStat::TotalElites) == 4);
    assert(s.stat(kinja::ChallengeStat::TotalBosses) == 1);
    assert(s.stat(kinja::ChallengeStat::TotalClears) == 1);
    assert(s.stat(kinja::ChallengeStat::BestWinStreak) == 1);
    assert(s.stat(kinja::ChallengeStat::NoReviveClears) == 1);
    assert(s.stat(kinja::ChallengeStat::NoHitClears) == 1);
    assert(s.stat(kinja::ChallengeStat::LowHit3Clears) == 1);
    assert(s.stat(kinja::ChallengeStat::LowHit5Clears) == 1);
    assert(s.stat(kinja::ChallengeStat::SpeedrunClears) == 1);
    assert(s.stat(kinja::ChallengeStat::BestSingleHit) == 12000);
    assert(s.stat(kinja::ChallengeStat::MaxChapter) == 8);
    assert(s.weapon_clears[1] == 1);
    assert(s.hero_clears[1] == 1);

    // Comeback victory (1 revive) breaks no-revive streak, keeps win streak
    kinja::CombatChallengeEvent win2 = win1;
    win2.revives_used = 1;
    win2.hits_taken = 7;
    kinja::record_combat_result(s, day, win2);
    assert(s.stat(kinja::ChallengeStat::CurrentWinStreak) == 2);
    assert(s.stat(kinja::ChallengeStat::BestWinStreak) == 2);
    assert(s.stat(kinja::ChallengeStat::CurrentNoReviveStreak) == 0);
    assert(s.stat(kinja::ChallengeStat::ComebackClears) == 1);

    // Boss defeat resets win streak
    kinja::CombatChallengeEvent loss;
    loss.reached_boss = true;
    loss.kills = 50;
    kinja::record_combat_result(s, day, loss);
    assert(s.stat(kinja::ChallengeStat::CurrentWinStreak) == 0);
    assert(s.stat(kinja::ChallengeStat::BestWinStreak) == 2);
    assert(s.stat(kinja::ChallengeStat::BossesReached) == 3);
}

static void test_forge_shop_and_claims() {
    kinja::ChallengesState s;
    const int32_t day = 20261216;
    kinja::ensure_daily_day(s, day);

    kinja::record_chest_opened(s, day, 101, 5, 0);
    kinja::record_chest_opened(s, day, 108, 10, 1);
    kinja::record_chest_opened(s, day, 116, 10, 1);
    kinja::record_equip_upgrade(s, day, 6);
    kinja::record_equip_fusion(s, day, 2, 5);
    kinja::record_equip_recycle(s, day, 1);
    kinja::record_talent_upgrade(s, day, false, 12);
    kinja::record_talent_upgrade(s, day, true, 2);
    kinja::record_hangup_claim(s, day);
    kinja::record_shop_daily_claim(s, day);
    kinja::record_hero_growth(s, day, 2, 15, 2);

    assert(s.stat(kinja::ChallengeStat::BronzeChestsOpened) == 5);
    assert(s.stat(kinja::ChallengeStat::DiamondChestsOpened) == 10);
    assert(s.stat(kinja::ChallengeStat::WeaponChestsOpened) == 10);
    assert(s.stat(kinja::ChallengeStat::TenDrawsOpened) == 2);
    assert(s.stat(kinja::ChallengeStat::DivineGearObtained) == 2);

    kinja::ChallengeRewardBundle all;
    assert(kinja::claim_all_achievements(s, all));
    assert(!all.empty());
    assert(kinja::completed_achievement_tiers(s) > 0);
    assert(kinja::claimable_achievement_count(s) == 0);

    // Complete all 3 dailies directly and claim idempotently
    const auto active = kinja::select_dailies_for_day(day);
    for (int i = 0; i < 3; ++i) {
        s.daily_progress[i] = kinja::daily_pool()[static_cast<size_t>(active[i])].target;
    }
    kinja::ChallengeRewardBundle daily_bundle;
    assert(kinja::claim_all_daily(s, daily_bundle));
    assert(find_item(daily_bundle, 1002) == 1);
    assert(find_item(daily_bundle, 40001) >= 2);
    assert(s.stat(kinja::ChallengeStat::DailiesCompleted) == 3);
    assert(s.stat(kinja::ChallengeStat::DailyBonusesClaimed) == 1);
    assert(!kinja::claim_all_daily(s, daily_bundle));
}

static void test_persistence_roundtrip_and_rejection() {
    kinja::ChallengesState orig;
    orig.daily_day = 20261216;
    orig.daily_bonus_claimed = true;
    orig.daily_progress = {100, 1, 1};
    orig.daily_claimed = {true, false, true};
    orig.stat(kinja::ChallengeStat::TotalKills) = 12345;
    orig.stat(kinja::ChallengeStat::MaxChapter) = 22;
    orig.stat(kinja::ChallengeStat::AccountLevel) = 30;
    orig.weapon_clears = {5, 1, 0, 2, 0, 0, 0, 1};
    orig.hero_clears = {10, 3, 0};
    orig.ach_claimed[0] = 3;
    orig.ach_claimed[49] = 2;

    const std::string json = kinja::serialize_challenges_state(orig);
    assert(json.size() < 1024);

    kinja::ChallengesState parsed;
    assert(kinja::parse_challenges_state(json, parsed));
    assert(kinja::serialize_challenges_state(parsed) == json);

    kinja::ChallengesState bad;
    assert(!kinja::parse_challenges_state("{}", bad));
    assert(!kinja::parse_challenges_state(json + "x", bad));
    std::string bad_ver = json;
    bad_ver.replace(bad_ver.find("\"Version\":1"), 11, "\"Version\":2");
    assert(!kinja::parse_challenges_state(bad_ver, bad));

    std::string bad_tier = json;
    bad_tier.replace(bad_tier.find("\"AchClaimed\":[3,"), 16, "\"AchClaimed\":[9,");
    assert(!kinja::parse_challenges_state(bad_tier, bad));

    kinja::ChallengeUiContext ctx;
    ctx.lang = "pt";
    ctx.reset_in = "04h 15m";
    ctx.gold = 90000;
    ctx.gems = 500;
    ctx.crystals = 7;
    ctx.keys = 3;
    const std::string ui = kinja::build_challenges_ui_json(orig, ctx);
    assert(ui.find("\"totalTiers\":237") != std::string::npos);
    assert(ui.find("\"dailies\":[") != std::string::npos);
    assert(ui.find("\"achievements\":[") != std::string::npos);
}

static void test_daily_scrolls_pacts_and_legacy_parse() {
    // Every daily reward kind and the 3/3 daily bonus now include balanced scrolls (20001..20006).
    for (int idx : {0, 2, 4, 35}) {
        const auto rewards = kinja::daily_rewards_for(idx, 12);
        kinja::ChallengeRewardBundle b;
        for (const auto& r : rewards) b.add(r.item_id, r.amount);
        for (int id = 20001; id <= 20006; ++id) assert(find_item(b, id) >= 1);
        const std::string ui_r = kinja::serialize_ui_rewards(rewards);
        assert(ui_r.find("\"type\":\"book\"") != std::string::npos);
    }
    const auto bonus = kinja::daily_bonus_rewards();
    kinja::ChallengeRewardBundle bb;
    for (const auto& r : bonus) bb.add(r.item_id, r.amount);
    assert(find_item(bb, 1002) == 1 && find_item(bb, 40001) == 2);
    for (int id = 20001; id <= 20006; ++id) assert(find_item(bb, id) == 2);
    assert(kinja::serialize_ui_rewards(bonus).find("{\"type\":\"book\",\"amount\":12}") != std::string::npos);

    // Pacts combat tracking (all 5 pacts = mask 31 -> increments all 4 Pact stats).
    kinja::ChallengesState ps;
    kinja::CombatChallengeEvent ev;
    ev.won = true; ev.reached_boss = true; ev.chapter = 10; ev.pacts_mask = 0x1Fu;
    kinja::record_combat_result(ps, 20261219, ev);
    assert(ps.stat(kinja::ChallengeStat::PactClears) == 1);
    assert(ps.stat(kinja::ChallengeStat::PactMultiClears) == 1);
    assert(ps.stat(kinja::ChallengeStat::PactHardcoreClears) == 1);
    assert(ps.stat(kinja::ChallengeStat::PactAllClears) == 1);

    // Claim tier 1 of a_pact_clears (index 50) and a_pact_all (index 53).
    kinja::ChallengeRewardBundle pact_claim;
    assert(kinja::claim_achievement(ps, 50, pact_claim));
    assert(pact_claim.gems == 100 && find_item(pact_claim, 20001) == 6);
    kinja::ChallengeRewardBundle all_claim;
    assert(kinja::claim_achievement(ps, 53, all_claim));
    assert(all_claim.gems == 200 && find_item(all_claim, 1002) == 1);

    // Legacy 39-stat / 50-achievement JSON remains valid and zero-fills the 4 new Pact fields.
    std::string legacy = "{\"Version\":1,\"DailyDay\":20261219,\"DailyBonusClaimed\":false,"
                         "\"DailyProgress\":[0,0,0],\"DailyClaimed\":[false,false,false],\"Stats\":[";
    for (int k = 0; k < 39; ++k) {
        if (k) legacy += ",";
        legacy += (k == 18 || k == 19 || k == 32 || k == 33 || k == 34) ? "1" : "0";
    }
    legacy += "],\"WeaponClears\":[0,0,0,0,0,0,0,0],\"HeroClears\":[0,0,0],\"AchClaimed\":[";
    for (int k = 0; k < 50; ++k) { if (k) legacy += ","; legacy += "0"; }
    legacy += "]}\n";
    kinja::ChallengesState migrated;
    assert(kinja::parse_challenges_state(legacy, migrated));
    assert(migrated.stat(kinja::ChallengeStat::PactClears) == 0);
    assert(migrated.ach_claimed[53] == 0);
    assert(migrated.play_time_sec == 0);

    // PlayTimeSec round-trips cleanly.
    ps.play_time_sec = 7384;
    kinja::ChallengesState ps_back;
    assert(kinja::parse_challenges_state(kinja::serialize_challenges_state(ps), ps_back));
    assert(ps_back.play_time_sec == 7384);
}

int main() {
    test_catalog_integrity();
    test_daily_selection_and_rollover();
    test_dailies_before_pacts();
    test_combat_mastery_and_streaks();
    test_forge_shop_and_claims();
    test_persistence_roundtrip_and_rejection();
    test_daily_scrolls_pacts_and_legacy_parse();
    std::printf("PASS challenges_test (237 achievement tiers, 42 dailies)\n");
    return 0;
}
