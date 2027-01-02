#include "../offline/native/reward_ledger.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

// AccountLevelCfg 1.9.1 -> Reward rows: 1..5 gold 2000/3500/5000/6500/8000,
// 6..30 power only, 31..200 jewel 100 (power is not paid offline).
static std::vector<kinja::LevelReward> table(int up_to) {
    std::vector<kinja::LevelReward> rows;
    const int gold[] = {2000, 3500, 5000, 6500, 8000};
    for (int level = 1; level <= up_to; ++level)
        rows.push_back({level, level <= 5 ? gold[level - 1] : 0, level >= 31 ? 100 : 0});
    return rows;
}

static void pay(kinja::RewardLedger& ledger, const kinja::LevelRewardPlan& plan) {
    for (const auto& key : plan.keys) ledger.paid.insert(key);
}

int main() {
    // Format: empty, round trip, strict rejection.
    kinja::RewardLedger ledger;
    const std::string empty = kinja::serialize_reward_ledger(ledger);
    assert(empty == "{\"Version\":1,\"Paid\":[],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}\n");
    kinja::RewardLedger parsed;
    assert(kinja::parse_reward_ledger(empty, parsed) && parsed.paid.empty());
    ledger.paid = {"level_up:1", "level_up:2"};
    ledger.victory_crystal_counter = 2;
    const std::string json = kinja::serialize_reward_ledger(ledger);
    assert(kinja::parse_reward_ledger(json, parsed) && kinja::serialize_reward_ledger(parsed) == json);
    for (const char* bad : {
             "{\"Version\":2,\"Paid\":[],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}",
             "{\"Version\":1,\"Paid\":[\"level_up:1\",\"level_up:1\"],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}",
             "{\"Version\":1,\"Paid\":[\"level_up:0\"],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}",
             "{\"Version\":1,\"Paid\":[\"bonus:1\"],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}",
             "{\"Version\":1,\"Paid\":[],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0}",
             "{\"Version\":1,\"Paid\":[],\"VictoryCrystalCounter\":-1,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0}",
             "{\"Version\":1,\"Paid\":[],\"VictoryCrystalCounter\":0,\"DefeatPaidCount\":0,\"DefeatPaidDay\":0} x"})
        assert(!kinja::parse_reward_ledger(bad, parsed));

    // P1 backfill: row L is paid when level L is completed (level L+1 reached).
    kinja::LevelRewardPlan plan;
    kinja::RewardLedger fresh;
    assert(kinja::plan_level_rewards(1, table(0), fresh, plan) && plan.keys.empty());      // new profile
    assert(kinja::plan_level_rewards(3, table(2), fresh, plan) && plan.gold == 5500 && plan.gems == 0);
    assert(kinja::plan_level_rewards(15, table(14), fresh, plan) && plan.gold == 25000 && plan.gems == 0 &&
           plan.keys.size() == 14);
    assert(kinja::plan_level_rewards(50, table(49), fresh, plan) && plan.gold == 25000 && plan.gems == 1900);
    assert(kinja::plan_level_rewards(101, table(100), fresh, plan) && plan.manuals == 0);
    assert(kinja::plan_level_rewards(102, table(101), fresh, plan) && plan.manuals == 5000);
    assert(kinja::plan_level_rewards(200, table(199), fresh, plan) && plan.gold == 25000 && plan.gems == 16900 && plan.manuals == 99 * 5000);
    // Idempotent: a second load pays nothing; one more level pays exactly its row.
    pay(fresh, plan);
    assert(kinja::plan_level_rewards(200, table(199), fresh, plan) && plan.keys.empty() && plan.gold == 0 && plan.gems == 0);
    kinja::RewardLedger forty;
    assert(kinja::plan_level_rewards(40, table(39), forty, plan));
    pay(forty, plan);
    assert(kinja::plan_level_rewards(41, table(40), forty, plan) && plan.keys.size() == 1 &&
           plan.keys[0] == "level_up:40" && plan.gems == 100 && plan.gold == 0);
    // Missing table row refuses the whole plan (never a partial guess).
    assert(!kinja::plan_level_rewards(10, table(5), kinja::RewardLedger{}, plan));
    // The ledger survives serialization (backup round trip).
    assert(kinja::parse_reward_ledger(kinja::serialize_reward_ledger(fresh), parsed) && parsed.paid == fresh.paid);

    // P5a: N = 3, K = 5, chapter space.
    int32_t counter = 0;
    assert(!kinja::crystal_victory_step(11, 11, counter) && counter == 1);
    assert(!kinja::crystal_victory_step(11, 11, counter) && counter == 2);
    assert(kinja::crystal_victory_step(11, 11, counter) && counter == 0);
    assert(!kinja::crystal_victory_step(1, 11, counter) && counter == 0);   // outside window
    assert(!kinja::crystal_victory_step(5, 11, counter) && counter == 0);   // min_eligible = 6
    assert(!kinja::crystal_victory_step(6, 11, counter) && counter == 1);   // exact boundary
    assert(!kinja::crystal_victory_step(1, 1, counter) && counter == 2);    // first chapter, window floor 1
    assert(kinja::crystal_victory_step(1, 3, counter) && counter == 0);
    assert(!kinja::crystal_victory_step(0, 3, counter) && counter == 0);    // region-space misuse refused
    std::puts("PASS: reward ledger format, P1 level backfill and idempotency, P5a crystal window");
}
