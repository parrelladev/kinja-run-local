#include "../offline/native/combat_exp.h"
#include "../offline/native/account_progression.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main() {
    assert(kinja::combat_exp_for_kill(false, false) == 5);
    assert(kinja::combat_exp_for_kill(false, true) == 25);
    assert(kinja::combat_exp_for_kill(true, false) == 50);
    assert(kinja::combat_exp_for_kill(true, true) == 50);

    int delta = -1;
    // The win gate is in the bridge; no settlement call occurs on a loss.
    assert(kinja::combat_exp_to_credit(80, 0, delta) && delta == 80);
    assert(kinja::combat_exp_to_credit(80, 80, delta) && delta == 0);
    assert(kinja::combat_exp_to_credit(85, 80, delta) && delta == 5);
    assert(!kinja::combat_exp_to_credit(80, 85, delta));
    assert(!kinja::combat_exp_to_credit(-1, 0, delta));
    assert(!kinja::combat_exp_to_credit(int64_t(INT32_MAX) + 1, 0, delta));

    // Build 3 + 3x gold oracle: TimeGainCfg row of the PLAYED chapter (key = region = chapter + 1).
    struct Row { int hour_exp, common, elite, boss, exp_boss, victory, gems; };
    const Row oracle[] = {
        {150, 15, 75, 150, 50, 1860, 877},          // Cap. 1 (key 2)
        {180, 18, 90, 180, 60, 2232, 1116},         // Cap. 2 (key 3)
        {450, 45, 225, 450, 150, 5580, 2737},       // Cap. 11 (key 12)
        {690, 69, 345, 690, 230, 8556, 4225},       // Cap. 20 (key 21)
        {1560, 156, 780, 1560, 520, 19344, 9672},   // Cap. 50 (key 51)
        {4500, 450, 2250, 4500, 1500, 55800, 27900},// Cap. 150 (key 151)
        {0, 15, 75, 150, 50, 1860, 877},            // unknown row -> 1.0x
        {-1, 15, 75, 150, 50, 1860, 877},
    };
    for (const Row& row : oracle) {
        const int64_t c = kinja::scale_kill_reward(kinja::combat_gold_for_kill(false, false), row.hour_exp);
        const int64_t e = kinja::scale_kill_reward(kinja::combat_gold_for_kill(false, true), row.hour_exp);
        const int64_t b = kinja::scale_kill_reward(kinja::combat_gold_for_kill(true, false), row.hour_exp);
        assert(c == row.common && e == row.elite && b == row.boss);
        assert(104 * c + 2 * e + b == row.victory);  // Cap. 1 composition 104/2/1
        // EXP keeps the original 5/25/50 base (not multiplied by 3x gold).
        assert(kinja::scale_kill_reward(kinja::combat_exp_for_kill(true, false), row.hour_exp) == row.exp_boss);
        // Gems: half of each kill's scaled gold, floored per kill.
        assert(104 * kinja::kill_gems_from_gold(c) + 2 * kinja::kill_gems_from_gold(e) +
               kinja::kill_gems_from_gold(b) == row.gems);
    }
    assert(kinja::kill_gems_from_gold(15) == 7 && kinja::kill_gems_from_gold(0) == 0 && kinja::kill_gems_from_gold(-3) == 0);
    assert(kinja::scale_hangup_gold(0) == 0 && kinja::scale_hangup_gold(-5) == 0);
    assert(kinja::scale_hangup_gold(1500) == 9000);
    assert(kinja::scale_hangup_gold(INT32_MAX) == INT32_MAX / 12);
    assert(kinja::boss_fail_payout(0) == 0 && kinja::boss_fail_payout(-10) == 0);
    assert(kinja::early_defeat_payout(1110) == 555 && kinja::early_defeat_payout(265) == 132);
    assert(kinja::early_defeat_payout(0) == 0 && kinja::early_defeat_payout(-10) == 0);
    assert(kinja::boss_fail_payout(1860) == 1860 && kinja::boss_fail_payout(877) == 877);

    kinja::AccountProgress progress{};
    const std::vector<int> costs{1250, 2000, 3000};
    assert(kinja::advance_account(2, 1990 + 5 + 25 + 50, costs, progress));
    assert(progress.level == 3 && progress.exp == 70);
    std::puts("PASS: offline kill EXP, one-time and late deltas, level boundary, gems = gold/2 and P4 chapter scale");
}
