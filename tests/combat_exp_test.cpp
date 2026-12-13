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

    // Build 3 oracle: TimeGainCfg row of the PLAYED chapter (key = region = chapter + 1).
    struct Row { int hour_exp, common, elite, boss, victory; };
    const Row oracle[] = {
        {150, 5, 25, 50, 620},       // Cap. 1 (key 2)
        {180, 6, 30, 60, 744},       // Cap. 2 (key 3)
        {450, 15, 75, 150, 1860},    // Cap. 11 (key 12)
        {690, 23, 115, 230, 2852},   // Cap. 20 (key 21)
        {1560, 52, 260, 520, 6448},  // Cap. 50 (key 51)
        {4500, 150, 750, 1500, 18600},  // Cap. 150 (key 151)
        {0, 5, 25, 50, 620},         // unknown row -> 1.0x
        {-1, 5, 25, 50, 620},
    };
    for (const Row& row : oracle) {
        const int64_t c = kinja::scale_kill_reward(kinja::combat_gold_for_kill(false, false), row.hour_exp);
        const int64_t e = kinja::scale_kill_reward(kinja::combat_gold_for_kill(false, true), row.hour_exp);
        const int64_t b = kinja::scale_kill_reward(kinja::combat_gold_for_kill(true, false), row.hour_exp);
        assert(c == row.common && e == row.elite && b == row.boss);
        assert(104 * c + 2 * e + b == row.victory);  // Cap. 1 composition 104/2/1
        // Gold and EXP use the same function and the same base.
        assert(kinja::scale_kill_reward(kinja::combat_exp_for_kill(true, false), row.hour_exp) == b);
    }
    // P3a: fixed gems, never scaled by the chapter.
    assert(kinja::kill_gems(false, false) == 0 && kinja::kill_gems(false, true) == 10 &&
           kinja::kill_gems(true, false) == 20 && kinja::kill_gems(true, true) == 20);
    assert(104 * kinja::kill_gems(false, false) + 2 * kinja::kill_gems(false, true) + kinja::kill_gems(true, false) == 40);
    assert(3 * kinja::kill_gems(false, true) + kinja::kill_gems(true, false) == 50);  // Cap. 2: 3 elites + boss

    kinja::AccountProgress progress{};
    const std::vector<int> costs{1250, 2000, 3000};
    assert(kinja::advance_account(2, 1990 + 5 + 25 + 50, costs, progress));
    assert(progress.level == 3 && progress.exp == 70);
    std::puts("PASS: offline kill EXP, one-time and late deltas, level boundary, P3a gems and P4 chapter scale");
}
