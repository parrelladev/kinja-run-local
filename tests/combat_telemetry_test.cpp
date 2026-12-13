#include "../offline/native/combat_telemetry.h"
#include "../offline/native/combat_exp.h"
#include <cassert>
#include <cstdio>
#include <string>

namespace {
bool has(const std::string& line, const std::string& field) { return line.find(" " + field + " ") != std::string::npos ||
    line.compare(line.size() - field.size() - 1, std::string::npos, " " + field) == 0; }

// The kill payout as the bridge computes it today (5/25/50, gems = gold/2).
int gold_for(bool boss, bool elite) { return boss ? 50 : (elite ? 25 : 5); }
}

int main() {
    static_assert(kinja::kEnableCombatTelemetry, "diagnostic build expects telemetry on");
    assert(kinja::classify_kill(true, true) == kinja::KillKind::kBoss);
    assert(kinja::classify_kill(false, true) == kinja::KillKind::kElite);
    assert(kinja::classify_kill(false, false) == kinja::KillKind::kCommon);

    // Cap. 1 composition observed in QA (104 common, 2 elite, 1 boss) = 620 gold/EXP, 257 gems.
    kinja::RunTelemetry run;
    kinja::telemetry_begin(run, 2, 107, 1000);
    int64_t payout_gold = 0, payout_gems = 0, payout_exp = 0;
    auto kill = [&](bool boss, bool elite) {
        const int gold = gold_for(boss, elite);
        const int exp = kinja::combat_exp_for_kill(boss, elite);
        const int gems = gold / 2;
        payout_gold += gold; payout_gems += gems; payout_exp += exp;  // what the hook pays
        kinja::telemetry_kill(run, boss, elite, gold, exp, gems);     // telemetry only observes
    };
    for (int i = 0; i < 104; ++i) kill(false, false);
    kill(false, true); kill(false, true); kill(true, false);
    assert(run.kills_common == 104 && run.kills_elite == 2 && run.kills_boss == 1);
    assert(kinja::telemetry_total_kills(run) == 107);
    assert(run.kill_gold == 620 && run.kill_exp == 620 && run.kill_diamonds == 257);
    // Observation never changes the amounts the hook computed.
    assert(payout_gold == 620 && payout_exp == 620 && payout_gems == 257);

    kinja::telemetry_player_hit(run, 30, false);
    kinja::telemetry_player_hit(run, 0, false);
    kinja::telemetry_player_hit(run, 999, true);
    assert(run.player_hits == 1 && run.force_kills == 1);

    kinja::EndSignals end;
    end.stage = 4; end.passed = 1; end.coin_start = 10; end.coin_end = 630;
    end.gold_awarded = 1240; end.floor_gold = 620;
    std::string line = kinja::format_run_end(run, end, 61000);
    assert(line.rfind("KINJA_TELEMETRY v=1 event=run_end end_reason=victory", 0) == 0);
    assert(has(line, "region=2") && has(line, "chapter=1") && has(line, "enemy_count=107"));
    assert(has(line, "run_duration_sec=60") && has(line, "kills_total=107"));
    assert(has(line, "kill_gold_sum=620") && has(line, "floor_coin_delta=620") && has(line, "total_gold_awarded=1240"));
    assert(has(line, "drops=none") && has(line, "player_hp=-1"));

    // Counter reset when the baseline is missing or the counter restarted.
    end.coin_start = -1; assert(kinja::floor_coin_delta(end) == 630);
    end.coin_start = 900; assert(kinja::floor_coin_delta(end) == 630);
    end.coin_end = -1; assert(kinja::floor_coin_delta(end) == -1);

    // Late kill after EndGame is tagged and reported at the next EnterFight.
    run.ended = true;
    kill(false, false);
    assert(run.late_kills == 1 && run.late_gold == 5 && run.kill_gold == 625);
    assert(!kinja::telemetry_needs_unterminated(run) && kinja::telemetry_needs_late_tail(run));
    line = kinja::format_late_tail(run);
    assert(line.find("event=run_late_kills") != std::string::npos && has(line, "late_gold=5"));

    // A new run zeroes every accumulator.
    kinja::telemetry_begin(run, 12, 80, 5000);
    assert(run.active && !run.ended && run.region == 12 && run.enemy_count == 80);
    assert(kinja::telemetry_total_kills(run) == 0 && run.kill_gold == 0 && run.kill_exp == 0 && run.kill_diamonds == 0);
    assert(run.revives == 0 && run.player_hits == 0 && run.force_kills == 0 && run.late_kills == 0 && run.late_gold == 0);

    // A run that never reached EndGame is reported as unterminated, not settled.
    kill(false, true);
    assert(kinja::telemetry_needs_unterminated(run) && !kinja::telemetry_needs_late_tail(run));
    line = kinja::format_unterminated(run, 7000);
    assert(line.find("end_reason=unterminated") != std::string::npos && has(line, "kills_elite=1") &&
           has(line, "run_duration_sec=2"));

    // Not passed: reason stays neutral; defeat/abort is read from raw signals in game.
    kinja::EndSignals lost; lost.passed = 0;
    assert(kinja::format_run_end(run, lost, 7000).find("end_reason=not_passed") != std::string::npos);
    kinja::RunTelemetry idle;
    assert(!kinja::telemetry_needs_unterminated(idle) && !kinja::telemetry_needs_late_tail(idle));

    std::puts("PASS: combat telemetry counters, reset between runs, late and unterminated lines, payouts untouched");
}
