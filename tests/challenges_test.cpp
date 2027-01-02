#include <algorithm>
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
    assert(kinja::daily_pool().size() == 57);
    assert(kinja::achievement_catalog().size() == 59);
    assert(kinja::total_achievement_tiers() == 259);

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
            prev = a.tiers[t].target;
        }
    }
}

static bool gives_training(const std::vector<kinja::ChallengeRewardEntry>& list) {
    kinja::ChallengeRewardBundle b;
    for (const auto& r : list) b.add(r.item_id, r.amount);
    for (int id = 20001; id <= 20006; ++id) if (find_item(b, id) < 1 || find_item(b, id) != find_item(b, 20001)) return false;
    return b.gold > 0 && b.exp > 0 && b.gems == 0;
}

static void test_calendar() {
    assert(kinja::week_monday(20261227) == 20261221);  // a Sunday
    assert(kinja::week_monday(20261228) == 20261228);
    assert(kinja::week_monday(20270101) == 20261228);
    assert(kinja::week_monday(20280301) == 20280228);  // over a leap day
    assert(kinja::week_days_left(20261227) == 1 && kinja::week_days_left(20261228) == 7);
}

// Every reward trains: gold, the six scrolls and EXP, and never less in a later chapter.
static void test_rewards() {
    for (int i = 0; i < kinja::kDailyPoolSize; ++i)
        for (int ch : {1, 12, 50, 150}) assert(gives_training(kinja::daily_rewards_for(i, ch)));
    for (int i = 0; i < kinja::kWeeklyPoolSize; ++i) assert(gives_training(kinja::weekly_rewards_for(i, 20)));
    assert(gives_training(kinja::daily_bonus_rewards(9)));
    for (const auto& a : kinja::achievement_catalog())
        for (int k = 0; k < a.tier_count; ++k) assert(gives_training(kinja::achievement_rewards(a.tiers[k])));
    // The start is slow and the middle of the game keeps its pay.
    assert(kinja::scaled_daily_gold(1) == 2500 && kinja::scaled_daily_gold(11) == 45000 && kinja::scaled_daily_gold(13) == 51000);
    assert(kinja::training_pack(0, 1).back().amount == 310 && kinja::training_pack(0, 13).back().amount == 2108);
    // Scrolls: as before up to Chapter 50, half as fast after it.
    const auto scrolls = [](int ch) { return kinja::training_pack(0, ch)[1].amount; };
    assert(scrolls(1) == 2 && scrolls(20) == 4 && scrolls(50) == 7 && scrolls(69) == 7 && scrolls(70) == 8);
    assert(scrolls(100) == 9 && scrolls(150) == 12);
    for (int e = 0; e < 3; ++e)
        for (int ch = 2; ch <= 150; ++ch) {
            const auto before = kinja::training_pack(e, ch - 1), now = kinja::training_pack(e, ch);
            for (size_t k = 0; k < now.size(); ++k) assert(now[k].amount >= before[k].amount);
        }
}

// A year at several points of the game: five that fit, all different, and little repetition from one day to the next.
static void test_picks() {
    for (int chapter : {1, 2, 3, 4, 5, 6, 7, 12, 15, 60}) {
        kinja::ChallengesState s;
        s.stat(kinja::ChallengeStat::MaxChapter) = chapter;
        std::set<int32_t> seen, weekly;
        int repeated = 0;
        for (int month = 1; month <= 12; ++month)
            for (int d = 1; d <= 28; ++d) {
                const auto last = s.daily_ids;
                kinja::ensure_daily_day(s, 20270000 + month * 100 + d);
                for (int i = 0; i < kinja::kDailySlotCount; ++i) {
                    const auto& def = kinja::daily_pool()[static_cast<size_t>(s.daily_ids[i])];
                    assert(kinja::challenge_fits(def, s));
                    // The game shows the button only from these chapters on (set_local_opening_functions).
                    if (chapter < 7) assert(def.goal != kinja::Goal::Event && def.goal != kinja::Goal::Secret);
                    if (chapter < 6) assert(def.goal != kinja::Goal::HeroUp);
                    if (chapter < 3) assert(def.goal != kinja::Goal::HangUp);
                    if (chapter < 2) assert(def.group != kinja::ChallengeGroup::Forge);
                    seen.insert(s.daily_ids[i]);
                    if (std::find(last.begin(), last.end(), s.daily_ids[i]) != last.end()) ++repeated;
                    for (int k = 0; k < i; ++k) assert(kinja::daily_pool()[static_cast<size_t>(s.daily_ids[k])].goal != def.goal);
                }
                for (int32_t w : s.weekly_ids) { assert(kinja::challenge_fits(kinja::weekly_pool()[static_cast<size_t>(w)], s)); weekly.insert(w); }
                assert(s.weekly_ids[0] != s.weekly_ids[1] && s.weekly_ids[1] != s.weekly_ids[2] && s.weekly_ids[0] != s.weekly_ids[2]);
            }
        std::printf("chapter %d: %zu different dailies, %zu weeklies, %d repeated from the day before in 336 days\n",
                    chapter, seen.size(), weekly.size(), repeated);
        if (chapter >= 3) assert(repeated == 0);
        if (chapter >= 15) assert(seen.size() == 57 - 5 && weekly.size() == 12);
    }
    // Maxed talents: no challenge asks for one.
    kinja::ChallengesState s;
    s.stat(kinja::ChallengeStat::MaxChapter) = 60;
    s.stat(kinja::ChallengeStat::CommonTalents) = 210;
    s.stat(kinja::ChallengeStat::BlueTalents) = 26;
    assert(!kinja::challenge_fits(kinja::daily_pool()[34], s));
}

static void test_rollover_and_progress() {
    kinja::ChallengesState s;
    kinja::sync_profile_snapshots(s, 12, 20, 0, 0, 1, 1, 1, 1);
    kinja::ensure_daily_day(s, 20261228);
    const auto ids = s.daily_ids;
    const auto weekly = s.weekly_ids;
    // What the player opens meanwhile does not change the challenges of the day.
    kinja::sync_profile_snapshots(s, 40, 30, 0, 0, 1, 1, 1, 1);
    kinja::ensure_daily_day(s, 20261228);
    assert(s.daily_ids == ids && s.weekly_ids == weekly);
    s.daily_progress = {1, 1, 1, 1, 1};
    s.daily_claimed[1] = s.daily_bonus_claimed = s.weekly_claimed[2] = true;
    s.weekly_progress[0] = 9;
    kinja::ensure_daily_day(s, 20261229);  // next day, same week
    assert(!s.daily_bonus_claimed && s.daily_progress[0] == 0 && !s.daily_claimed[1]);
    assert(s.weekly_ids == weekly && s.weekly_progress[0] == 9 && s.weekly_claimed[2]);
    kinja::ensure_daily_day(s, 20270104);  // next Monday
    assert(s.weekly_progress[0] == 0 && !s.weekly_claimed[2]);

    // Every challenge can be finished by the event it names.
    using kinja::Goal;
    for (int i = 0; i < kinja::kDailyPoolSize; ++i) {
        s.daily_ids = {i, (i + 1) % 57, (i + 2) % 57, (i + 3) % 57, (i + 4) % 57};
        s.daily_progress.fill(0);
        s.stat(kinja::ChallengeStat::MaxChapter) = 20;
        const int32_t day = s.daily_day;
        for (int n = 0; n < 12; ++n) {
            kinja::CombatChallengeEvent ev;
            ev.won = ev.reached_boss = true;
            ev.kills = 130; ev.elites_killed = 6; ev.bosses_killed = 1; ev.chapter = 19; ev.score = 20000;
            ev.best_single_hit = 9000; ev.ground_coins = 5; ev.duration_seconds = 100; ev.weapon_equip_id = 1001;
            ev.hero_id = 4005; ev.pacts_mask = 3; ev.revives_used = n == 11 ? 1 : 0;
            kinja::record_combat_result(s, day, ev);
        }
        kinja::record_chest_opened(s, day, 101, 5); kinja::record_chest_opened(s, day, 115, 1);
        kinja::record_equip_upgrade(s, day, 20); kinja::record_equip_fusion(s, day, 1); kinja::record_equip_recycle(s, day, 1);
        kinja::record_talent_upgrade(s, day, false, 3); kinja::record_hangup_claim(s, day); kinja::record_shop_daily_claim(s, day);
        kinja::record_hero_growth(s, day, 1, 1, 1);
        for (int n = 0; n < 3; ++n) { kinja::record_event_run(s, day); kinja::record_secret_clear(s, day); }
        assert(s.daily_progress[0] == kinja::daily_pool()[static_cast<size_t>(i)].target);
    }
    assert(s.hero_clears[4] == 12 * 57);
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

    // Four of the five give the bonus; each is paid once.
    const auto& pool = kinja::daily_pool();
    s.daily_progress.fill(0);
    s.weekly_progress.fill(0);
    for (size_t i = 0; i < 3; ++i) s.daily_progress[i] = pool[static_cast<size_t>(s.daily_ids[i])].target;
    kinja::ChallengeRewardBundle none, daily;
    assert(!kinja::claim_daily_bonus(s, none) && none.empty());
    s.daily_progress[3] = pool[static_cast<size_t>(s.daily_ids[3])].target;
    assert(kinja::claimable_daily_count(s) == 5);
    assert(kinja::claim_all_daily(s, daily));
    assert(find_item(daily, 1002) == 1 && find_item(daily, 40001) >= 2 && daily.exp > 0 && daily.gems == 0);
    assert(s.stat(kinja::ChallengeStat::DailiesCompleted) == 4 && s.stat(kinja::ChallengeStat::DailyBonusesClaimed) == 1);
    assert(!kinja::claim_all_daily(s, daily) && kinja::claimable_daily_count(s) == 0);

    kinja::ChallengeRewardBundle week;
    assert(!kinja::claim_weekly(s, 0, week) && !kinja::claim_weekly(s, 3, week) && !kinja::claim_weekly(s, -1, week));
    s.weekly_progress[1] = kinja::weekly_pool()[static_cast<size_t>(s.weekly_ids[1])].target;
    assert(kinja::claimable_daily_count(s) == 0 && kinja::claimable_weekly_count(s) == 1);
    // Each tab pays only what it shows: claiming every daily leaves the weekly there.
    kinja::ChallengesState by_tab = s;
    kinja::ChallengeRewardBundle nothing, by_tab_week;
    assert(!kinja::claim_all_daily(by_tab, nothing) && nothing.empty() && kinja::claim_all_weekly(by_tab, by_tab_week));
    assert(!kinja::claim_all_weekly(by_tab, nothing) && kinja::claimable_weekly_count(by_tab) == 0);
    assert(kinja::claim_weekly(s, 1, week) && !kinja::claim_weekly(s, 1, week) && by_tab_week.gold == week.gold);
    assert(week.gold > 0 && find_item(week, 1002) == 1 && s.stat(kinja::ChallengeStat::WeekliesCompleted) == 1);
}

static void test_persistence_roundtrip_and_rejection() {
    kinja::ChallengesState orig;
    orig.stat(kinja::ChallengeStat::MaxChapter) = 22;
    kinja::ensure_daily_day(orig, 20261216);
    orig.daily_bonus_claimed = true;
    orig.daily_progress = {100, 1, 1, 0, 2};
    orig.daily_claimed = {true, false, true, false, false};
    orig.weekly_progress = {7, 0, 3};
    orig.weekly_claimed = {false, true, false};
    orig.stat(kinja::ChallengeStat::TotalKills) = 12345;
    orig.stat(kinja::ChallengeStat::AccountLevel) = 30;
    orig.weapon_clears = {5, 1, 0, 2, 0, 0, 0, 1};
    orig.hero_clears = {10, 3, 0, 1, 2};
    orig.ach_claimed[0] = 3;
    orig.ach_claimed[58] = 4;

    const std::string json = kinja::serialize_challenges_state(orig);
    assert(json.size() < 1400);

    kinja::ChallengesState parsed;
    assert(kinja::parse_challenges_state(json, parsed));
    assert(kinja::serialize_challenges_state(parsed) == json);

    kinja::ChallengesState bad;
    assert(!kinja::parse_challenges_state("{}", bad));
    assert(!kinja::parse_challenges_state(json + "x", bad));
    const auto swapped = [&](const std::string& from, const std::string& to) {
        std::string s = json;
        assert(s.find(from) != std::string::npos);
        return s.replace(s.find(from), from.size(), to);
    };
    assert(!kinja::parse_challenges_state(swapped("\"Version\":2", "\"Version\":1"), bad));
    assert(!kinja::parse_challenges_state(swapped("\"Version\":2", "\"Version\":3"), bad));
    assert(!kinja::parse_challenges_state(swapped("\"DailyIds\":[", "\"DailyIds\":[57,"), bad));
    assert(!kinja::parse_challenges_state(swapped("\"DailyProgress\":[100,", "\"DailyProgress\":["), bad));
    assert(!kinja::parse_challenges_state(swapped("\"WeeklyClaimed\":[false,", "\"WeeklyClaimed\":["), bad));
    assert(!kinja::parse_challenges_state(swapped("\"HeroClears\":[10,", "\"HeroClears\":["), bad));
    assert(!kinja::parse_challenges_state(swapped("\"WeekDay\":2026", "\"WeekDay\":1026"), bad));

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
    assert(ui.find("\"totalTiers\":259") != std::string::npos);
    assert(ui.find("\"dailies\":[") != std::string::npos);
    assert(ui.find("\"weeklies\":[") != std::string::npos);
    assert(ui.find("\"type\":\"xp\"") != std::string::npos);
    assert(ui.find("\"type\":\"gem\"") == std::string::npos);
    assert(ui.find("\"achievements\":[") != std::string::npos);
}

static void test_pacts_and_legacy_parse() {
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
    assert(pact_claim.gold == 1000 && pact_claim.exp == 50 && find_item(pact_claim, 20001) == 1);
    kinja::ChallengeRewardBundle all_claim;
    assert(kinja::claim_achievement(ps, 53, all_claim));
    assert(all_claim.gold == 20000 && find_item(all_claim, 20006) == 4 && find_item(all_claim, 1002) == 1);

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
    // The day keeps the three challenges it had and gets two more; the week starts at the next event.
    const auto kept = kinja::v1_dailies(20261219, false);
    for (size_t k = 0; k < kept.size(); ++k) assert(migrated.daily_ids[k] == kept[k]);
    assert(migrated.week_day == 0);
    kinja::ensure_daily_day(migrated, 20261219);
    assert(migrated.week_day == 20261214 && migrated.daily_ids[0] == kept[0]);
    kinja::ChallengesState again;
    assert(kinja::parse_challenges_state(kinja::serialize_challenges_state(migrated), again));

    // PlayTimeSec round-trips cleanly.
    ps.play_time_sec = 7384;
    kinja::ChallengesState ps_back;
    assert(kinja::parse_challenges_state(kinja::serialize_challenges_state(ps), ps_back));
    assert(ps_back.play_time_sec == 7384);
}

int main() {
    test_catalog_integrity();
    test_calendar();
    test_rewards();
    test_picks();
    test_rollover_and_progress();
    test_combat_mastery_and_streaks();
    test_forge_shop_and_claims();
    test_persistence_roundtrip_and_rejection();
    test_pacts_and_legacy_parse();
    std::printf("PASS challenges_test (259 achievement tiers, 57 dailies, 12 weeklies)\n");
    return 0;
}
