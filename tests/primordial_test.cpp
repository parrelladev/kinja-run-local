#include "../offline/native/primordial.h"
#include <cassert>
#include <cstdio>

using namespace kinja;

// Evaluated by the compiler: the build of this test fails if a rule breaks, even on a
// machine that cannot run the binary.
constexpr bool rules() {
    for (int i = 0; i < kPrimordialCount; ++i) assert(primordial_index(kPrimordial[i].weapon) == i);
    assert(primordial_index(1000) == -1 && primordial_index(1009) == -1);
    assert(primordial_active(1u, 1001, 15) && !primordial_active(1u, 1001, 14) && !primordial_active(1u, 1002, 15));

    // One bar for all: starts at half, runs only with an enemy on screen, never goes back, each kill adds 1.5 s.
    for (int i = 0; i < kPrimordialCount; ++i) {
        PrimordialCharge c;
        c.start(i);
        const float need = static_cast<float>(kPrimordial[i].need);
        assert(c.share() == 0.5f && !c.ready && !charge_use(c));
        charge_tick(c, 600.0f, false);
        assert(c.share() == 0.5f);
        charge_tick(c, need / 2 - 2, true);
        charge_kill(c);
        assert(!c.ready);
        charge_kill(c);
        assert(c.ready && c.share() == 1.0f);
        charge_tick(c, 600.0f, true);
        assert(c.ready && charge_use(c) && !c.ready && c.progress == 0 && c.active_left == kPrimordial[i].seconds);
        charge_kill(c);
        charge_tick(c, kPrimordial[i].seconds / 2, true);
        assert(c.progress == 0 && !charge_use(c));  // nothing charges during the special
        charge_tick(c, kPrimordial[i].seconds, true);
        assert(c.active_left == 0);
        charge_tick(c, need - 1, true);
        assert(!c.ready);
        charge_tick(c, 1.0f, true);
        assert(c.ready);
    }

    // Equal attack: the totals read in the game end within 0.1% of each other.
    PrimordialCharge d;
    d.index = 0;
    assert(primordial_outgoing(d, 47070, true, false) == 55542);
    d.index = 3;
    assert(primordial_outgoing(d, 54331, true, false) == 55526);
    d.index = 1;
    assert(primordial_outgoing(d, 49161, true, false) == 55551);
    d.active_left = 1;
    assert(primordial_outgoing(d, 1000, false, false) == 2260 && primordial_outgoing(d, 1000, false, true) == 1695);
    d.index = 6;
    assert(primordial_outgoing(d, 1000, true, false) == 3066 && primordial_outgoing(d, 1000, false, false) == 1022);
    assert(primordial_outgoing(PrimordialCharge{}, 1000, true, false) == 1000);
    d.index = 5;
    assert(primordial_incoming(d, 100, false) == 50 && primordial_incoming(d, 100, true) == 100);

    // Blows: the attack rules early, the share of life rules late, and the boss takes its own share.
    for (int i = 0; i < kPrimordialCount; ++i) {
        const PrimordialBlow& b = kPrimordialBlow[i];
        assert(b.life_permille * b.count >= 600 && b.boss_permille * b.count >= 100 && b.boss_permille * b.count <= 400);
        assert(primordial_blow(b, i, 55000, 1000, false, 300) == int64_t{55000} * b.attack_percent / 100 * kPrimordial[i].attack_permille / 1000);
        assert(primordial_blow(b, i, 55000, 1000000000, false, 300) == int64_t{1000000} * b.life_permille);
        assert(primordial_blow(b, i, 55000, 3000000000, true, 200) == int64_t{3000000} * b.boss_permille);
        assert(primordial_blow(b, i, 55000, 3000000000, true, 300, 1) == int64_t{1500000} * b.boss_permille);
        assert(primordial_blow(b, i, 1, 1000000000, false, 1) == int64_t{600000} * b.life_permille);
    }

    // The share of life grows with the weapon, up to level 200, and never shrinks.
    assert(primordial_life_permille(1) == 600 && primordial_life_permille(200) == 1000 && primordial_life_permille(300) == 1000);
    assert(primordial_life_permille(0) == 600 && primordial_life_permille(45) == 688);
    for (int32_t level = 2; level <= 300; ++level) assert(primordial_life_permille(level) >= primordial_life_permille(level - 1));

    return true;
}
static_assert(rules());

int main() {
    uint32_t mask = 99;
    assert(primordial_from_json(primordial_to_json(129), mask) && mask == 129);
    assert(primordial_from_json("{ \"WeaponMask\" : 3, \"Version\" : 1 }\n", mask) && mask == 3);
    for (const char* bad : {"", "{}", "{\"Version\":2,\"WeaponMask\":1}", "{\"Version\":1,\"WeaponMask\":256}",
                            "{\"Version\":1,\"WeaponMask\":1,\"X\":1}"}) assert(!primordial_from_json(bad, mask));
    std::puts("primordial_test ok");
    return 0;
}
