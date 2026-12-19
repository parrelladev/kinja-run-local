#include <cassert>
#include <cstdio>
#include "../offline/native/activity_modes.h"

int main() {
    // 1. Rollover and buff exclusion pairs
    for (int32_t d = 20261201; d <= 20261231; ++d) {
        auto b = kinja::roll_daily_challenge_buffs(d);
        assert(b[0] >= 661001 && b[0] <= 661011);
        assert(b[1] == 651006 || b[1] == 651007);
        assert(b[2] >= 651002 && b[2] <= 651005);
        assert(b[3] == 651001 || b[3] == 651009 || b[3] == 651010 || b[3] == 651012);
        // Never emit mutually exclusive pairs
        if (b[0] == 661001) assert(b[1] != 651006);
        if (b[0] == 661002) assert(b[2] != 651002);
        if (b[0] == 661003) assert(b[2] != 651003);
        if (b[0] == 661004) assert(b[2] != 651004);
        if (b[0] == 661005) assert(b[2] != 651005);
    }

    // 2. Daily limits & gem cost
    kinja::ActivityState s;
    assert(kinja::ensure_activity_day(s, 20261219, 20));
    assert(!kinja::ensure_activity_day(s, 20261219, 20));
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdFugu) == 0);
    s.fugu_times = 2;
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdFugu) == -1);
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdEndlessBoss) == 0);
    s.boss_times = 2;
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdEndlessBoss) == -1);
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdDailyChallenge) == 0);
    s.daily_times = 2;
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdDailyChallenge) == 100);
    s.daily_times = 3;
    assert(kinja::activity_entry_gem_cost(s, kinja::kActivityIdDailyChallenge) == -1);

    // 3. Progress boxes
    s.daily_select_hard = 2;
    s.daily_stage = 5;
    assert(kinja::can_claim_daily_box(s, 0));
    assert(kinja::can_claim_daily_box(s, 1));
    assert(!kinja::can_claim_daily_box(s, 2));
    assert(kinja::daily_challenge_box_gems(2, 0) == 40);
    assert(kinja::daily_challenge_box_gems(3, 2) == 75);
    s.daily_chest_status[0] = 1;
    assert(!kinja::can_claim_daily_box(s, 0));

    // 4. Persistence round-trip & invalid rejection
    const std::string json = kinja::serialize_activity_state(s);
    kinja::ActivityState back;
    assert(kinja::parse_activity_state(json, back));
    assert(back.day == s.day && back.fugu_times == 2 && back.boss_times == 2 && back.daily_times == 3);
    assert(back.daily_select_hard == 2 && back.daily_stage == 5 && back.daily_chest_status[0] == 1);
    assert(!kinja::parse_activity_state("{}", back));
    assert(!kinja::parse_activity_state(json + "x", back));

    // 5. Rollover resets daily counters
    assert(kinja::ensure_activity_day(back, 20261220, 20));
    assert(back.fugu_times == 0 && back.boss_times == 0 && back.daily_times == 0);
    assert(back.daily_select_hard == 0 && back.daily_stage == 0 && back.daily_chest_status[0] == 0);

    // 6. G2C_FightActivityInfo JSON contains all 3 activities
    const std::string info = kinja::serialize_fight_activity_info_json(back, 1700000000);
    assert(info.find("\"ActivityId\":1002") != std::string::npos);
    assert(info.find("\"ActivityId\":2001") != std::string::npos);
    assert(info.find("\"ActivityId\":3001") != std::string::npos);

    // 7. Fugu per-run gold & scroll caps prevent 500-kill economy inflation
    int32_t fugu_gold = 0, fugu_scrolls = 0;
    for (int i = 0; i < 600; ++i) {
        const auto r = kinja::fugu_kill_reward(i, 10, fugu_gold);
        fugu_gold += r.gold;
        fugu_scrolls += r.item_count;
    }
    assert(fugu_gold == kinja::fugu_run_gold_cap(10));
    assert(fugu_scrolls == kinja::kFuguRunScrollCap);

    std::printf("PASS activity_modes_test\n");
    return 0;
}
