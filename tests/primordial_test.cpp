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

    // Kills: charge, stay ready, use, no charge while active, charge again.
    PrimordialCharge k;
    k.start(0);
    for (int i = 0; i < 24; ++i) charge_add(k, ChargeKind::Kills);
    charge_add(k, ChargeKind::Combo);
    assert(!k.ready && !charge_use(k));
    charge_add(k, ChargeKind::Kills);
    assert(k.ready && charge_use(k) && k.active_left == 8.0f && k.progress == 0);
    charge_add(k, ChargeKind::Kills);
    assert(k.progress == 0 && !charge_use(k));
    charge_tick(k, 9.0f, true);
    charge_add(k, ChargeKind::Kills);
    assert(k.active_left == 0 && k.progress == 1);

    // Combo: an empty screen never breaks it; an enemy on screen for 2 s without a hit does.
    PrimordialCharge c;
    c.start(1);
    for (int i = 0; i < 50; ++i) charge_add(c, ChargeKind::Combo);
    charge_tick(c, 60.0f, false);
    assert(c.progress == 50);
    charge_tick(c, 1.5f, true);
    assert(c.progress == 50);
    charge_tick(c, 0.6f, true);
    assert(c.progress == 0);
    for (int i = 0; i < kPrimordial[1].need; ++i) charge_add(c, ChargeKind::Combo);
    charge_tick(c, 30.0f, true);
    assert(c.ready);

    // Combo weapons recharge for 15 s after the effect, with or without enemies; kill weapons do not.
    for (int i = 0; i < kPrimordialCount; ++i) {
        const ChargeKind kind = kPrimordial[i].kind;
        PrimordialCharge r;
        r.start(i);
        for (int n = 0; n < r.need; ++n) charge_add(r, kind);
        assert(charge_use(r));
        charge_tick(r, kPrimordial[i].seconds + 0.1f, true);
        assert(r.active_left == 0 && r.rest_left == (kind == ChargeKind::Combo ? 15.0f : 0.0f));
        if (kind == ChargeKind::Combo) {
            charge_add(r, kind);
            charge_tick(r, 14.9f, false);
            charge_add(r, kind);
            assert(r.progress == 0 && r.rest_left > 0);
            charge_tick(r, 0.2f, false);
        }
        charge_add(r, kind);
        assert(r.progress == 1);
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
