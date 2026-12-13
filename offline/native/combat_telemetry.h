#pragma once
// Read-only combat telemetry (Build 0 / P9). Pure: no IL2CPP or Android
// dependency, so the accumulators, reset rules and the log line run in host
// tests. The bridge feeds it values it already computed; nothing here changes
// a payout, a save or a hook return value.
#include <cstdint>
#include <string>

namespace kinja {

// Compile-time switch for the diagnostic build. false removes every telemetry
// read and log line; payouts are identical either way.
constexpr bool kEnableCombatTelemetry = true;
constexpr int kCombatTelemetryVersion = 1;

enum class KillKind { kCommon, kElite, kBoss };

// Same precedence as the kill payout: boss wins over elite.
constexpr KillKind classify_kill(bool boss, bool elite) {
    return boss ? KillKind::kBoss : (elite ? KillKind::kElite : KillKind::kCommon);
}

// One run, from EnterFight to the next EnterFight. Kill sums are kill-only:
// chapter milestones and ground coins are never added here.
struct RunTelemetry {
    bool active = false;        // EnterFight seen
    bool ended = false;         // EndGame seen
    int32_t region = 0;         // FightHelper.EnterFight regionId (Chapter = region - 1)
    int32_t enemy_count = 0;    // FightHelper.EnterFight enemyCount
    int64_t start_ms = 0;
    int64_t end_ms = 0;
    int32_t kills_common = 0, kills_elite = 0, kills_boss = 0;
    int64_t kill_gold = 0, kill_exp = 0, kill_diamonds = 0;
    int32_t revives = 0;        // FightHelper.Resurgence calls
    int32_t player_hits = 0;    // DeductPlayerHp calls with damage > 0
    int32_t force_kills = 0;    // DeductPlayerHp calls with forceKill
    // KillEnemy replies that arrive after EndGame (already part of the sums).
    int32_t late_kills = 0;
    int64_t late_gold = 0;
};

inline void telemetry_begin(RunTelemetry& run, int32_t region, int32_t enemy_count, int64_t now_ms) {
    run = RunTelemetry{};
    run.active = true;
    run.region = region;
    run.enemy_count = enemy_count;
    run.start_ms = now_ms;
}

inline void telemetry_kill(RunTelemetry& run, bool boss, bool elite, int64_t gold, int64_t exp, int64_t diamonds) {
    switch (classify_kill(boss, elite)) {
        case KillKind::kBoss: ++run.kills_boss; break;
        case KillKind::kElite: ++run.kills_elite; break;
        case KillKind::kCommon: ++run.kills_common; break;
    }
    run.kill_gold += gold;
    run.kill_exp += exp;
    run.kill_diamonds += diamonds;
    if (run.ended) { ++run.late_kills; run.late_gold += gold; }
}

inline void telemetry_player_hit(RunTelemetry& run, int32_t damage, bool force_kill) {
    if (force_kill) ++run.force_kills;
    else if (damage > 0) ++run.player_hits;
}

inline int32_t telemetry_total_kills(const RunTelemetry& run) {
    return run.kills_common + run.kills_elite + run.kills_boss;
}

// Raw end-of-run signals read by the bridge from the original managers.
// -1 means "not readable". No defeat/abort inference is made here: the
// in-game test decides which signal separates them.
struct EndSignals {
    int32_t stage = -1;
    int32_t passed = -1;               // the bridge's existing victory inference
    int32_t current_region = -1;       // FightDataManager.CurrentRegion
    int32_t region_count = -1;         // FightDataManager.RegionCount
    int32_t fdm_kill_count = -1;       // FightDataManager.KillEnemyCount
    int32_t player_hp = -1;            // FightDataManager.GetCurPlayerHp()
    int32_t fight_over = -1;           // GameSceneManager.FightOver
    int32_t drop_die = -1;             // GameSceneManager.DropDie
    int32_t kill_boss = -1;            // GameSceneManager.KillBoss
    int32_t fighting_boss = -1;        // GameSceneManager.FightingBoss
    int32_t resurgence_flag = -1;      // GameSceneManager._resurgence
    int64_t coin_start = -1;           // FightDataManager.CoinCount at EnterFight
    int64_t coin_end = -1;             // FightDataManager.CoinCount at EndGame
    int32_t max_region_before = -1;    // seed_regions.json MaxRegion before the clear
    int32_t max_region_after = -1;
    int32_t select_region = -1;        // SceneDataManager.CurSelectRegion
    int32_t hangup_key = -1;           // TimeGainCfg key get_hangup_rates resolves
    int32_t hangup_exp = -1;           // hour_exp at that key
    int32_t timegain_exp_region = -1;  // TimeGainCfg.hour_exp with key = active region
    int32_t timegain_exp_region_m1 = -1; // TimeGainCfg.hour_exp with key = active region - 1
    int64_t gold_awarded = -1, diamonds_awarded = -1, exp_awarded = -1;  // EndGame response
    int64_t chapter_gold = -1, chapter_diamonds = -1, chapter_exp = -1;  // milestone currency added
    int64_t floor_gold = -1;           // ground coins added to the victory
    int32_t fragments = 0;             // hero fragments appended this run
    std::string drops;                 // "item:count,..." from the run before chapter/fragment items
    std::string items;                 // "item:count,..." of the whole EndGame item list
    int32_t settled = -1;              // end_game_hook reached the settlement without error
};

inline std::string telemetry_field(const char* key, int64_t value) {
    return std::string(" ") + key + "=" + std::to_string(value);
}

inline int64_t floor_coin_delta(const EndSignals& end) {
    if (end.coin_end < 0) return -1;
    return (end.coin_start >= 0 && end.coin_end >= end.coin_start) ? end.coin_end - end.coin_start : end.coin_end;
}

inline std::string telemetry_counts(const RunTelemetry& run, int64_t now_ms) {
    const int64_t duration = (run.start_ms > 0 && now_ms >= run.start_ms) ? (now_ms - run.start_ms) / 1000 : -1;
    return telemetry_field("region", run.region) + telemetry_field("chapter", run.region - 1) +
           telemetry_field("enemy_count", run.enemy_count) + telemetry_field("run_duration_sec", duration) +
           telemetry_field("revives", run.revives) + telemetry_field("player_hits", run.player_hits) +
           telemetry_field("force_kills", run.force_kills) +
           telemetry_field("kills_common", run.kills_common) + telemetry_field("kills_elite", run.kills_elite) +
           telemetry_field("kills_boss", run.kills_boss) + telemetry_field("kills_total", telemetry_total_kills(run)) +
           telemetry_field("kill_gold_sum", run.kill_gold) + telemetry_field("kill_exp_sum", run.kill_exp) +
           telemetry_field("kill_gem_sum", run.kill_diamonds);
}

inline std::string telemetry_prefix(const char* event) {
    return std::string("KINJA_TELEMETRY v=") + std::to_string(kCombatTelemetryVersion) + " event=" + event;
}

// One line per finished run (EndGame). end_reason is "victory" or
// "not_passed"; the raw signals decide defeat versus abort.
inline std::string format_run_end(const RunTelemetry& run, const EndSignals& end, int64_t now_ms) {
    const char* reason = end.passed == 1 ? "victory" : (end.passed == 0 ? "not_passed" : "unknown");
    return telemetry_prefix("run_end") + " end_reason=" + reason + telemetry_counts(run, now_ms) +
           telemetry_field("stage", end.stage) + telemetry_field("passed", end.passed) +
           telemetry_field("settled", end.settled) +
           telemetry_field("fdm_current_region", end.current_region) + telemetry_field("fdm_region_count", end.region_count) +
           telemetry_field("fdm_kill_enemy_count", end.fdm_kill_count) + telemetry_field("player_hp", end.player_hp) +
           telemetry_field("gsm_fight_over", end.fight_over) + telemetry_field("gsm_drop_die", end.drop_die) +
           telemetry_field("gsm_kill_boss", end.kill_boss) + telemetry_field("gsm_fighting_boss", end.fighting_boss) +
           telemetry_field("gsm_resurgence", end.resurgence_flag) +
           telemetry_field("max_region_before", end.max_region_before) + telemetry_field("max_region_after", end.max_region_after) +
           telemetry_field("cur_select_region", end.select_region) + telemetry_field("hangup_key", end.hangup_key) +
           telemetry_field("hangup_rate_resolved", end.hangup_exp) +
           telemetry_field("timegain_exp_key_region", end.timegain_exp_region) +
           telemetry_field("timegain_exp_key_region_minus_1", end.timegain_exp_region_m1) +
           telemetry_field("coin_count_start", end.coin_start) + telemetry_field("coin_count_end", end.coin_end) +
           telemetry_field("floor_coin_delta", floor_coin_delta(end)) +
           telemetry_field("floor_gold_credited", end.floor_gold) +
           telemetry_field("chapter_milestone_gold", end.chapter_gold) +
           telemetry_field("chapter_milestone_gems", end.chapter_diamonds) +
           telemetry_field("chapter_milestone_exp", end.chapter_exp) +
           telemetry_field("total_gold_awarded", end.gold_awarded) + telemetry_field("gems_awarded", end.diamonds_awarded) +
           telemetry_field("exp_awarded", end.exp_awarded) + telemetry_field("fragments_awarded", end.fragments) +
           " drops=" + (end.drops.empty() ? "none" : end.drops) +
           " items=" + (end.items.empty() ? "none" : end.items);
}

// Emitted at the next EnterFight for a run that never reached EndGame
// (quit without an EndGame call, crash, app closed).
inline std::string format_unterminated(const RunTelemetry& run, int64_t now_ms) {
    return telemetry_prefix("run_unterminated") + " end_reason=unterminated" + telemetry_counts(run, now_ms);
}

// Emitted at the next EnterFight when KillEnemy replies came after EndGame.
inline std::string format_late_tail(const RunTelemetry& run) {
    return telemetry_prefix("run_late_kills") + telemetry_field("region", run.region) +
           telemetry_field("late_kills", run.late_kills) + telemetry_field("late_gold", run.late_gold) +
           telemetry_field("kills_total_final", telemetry_total_kills(run)) +
           telemetry_field("kill_gold_sum_final", run.kill_gold);
}

// Lines owed for the previous run when a new EnterFight arrives.
inline bool telemetry_needs_unterminated(const RunTelemetry& run) { return run.active && !run.ended; }
inline bool telemetry_needs_late_tail(const RunTelemetry& run) { return run.active && run.ended && run.late_kills > 0; }

}  // namespace kinja
