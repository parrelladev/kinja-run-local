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
    k.index = 0;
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
    c.index = 1;
    for (int i = 0; i < 100; ++i) charge_add(c, ChargeKind::Combo);
    charge_tick(c, 60.0f, false);
    assert(c.progress == 100);
    charge_tick(c, 1.5f, true);
    assert(c.progress == 100);
    charge_tick(c, 0.6f, true);
    assert(c.progress == 0);
    for (int i = 0; i < 150; ++i) charge_add(c, ChargeKind::Combo);
    charge_tick(c, 30.0f, true);
    assert(c.ready);

    // Equal attack: 7916, 8550 and 10917 reach 11416 within 0.1%.
    PrimordialCharge d;
    d.index = 0;
    assert(primordial_outgoing(d, 7916, true, false) == 11414);
    d.index = 1;
    assert(primordial_outgoing(d, 8550, true, false) == 11414);
    d.index = 3;
    assert(primordial_outgoing(d, 10917, true, false) == 11419);
    d.index = 1;
    d.active_left = 1;
    assert(primordial_outgoing(d, 1000, false, false) == 2670 && primordial_outgoing(d, 1000, false, true) == 2002);
    d.index = 6;
    assert(primordial_outgoing(d, 1000, true, false) == 3138 && primordial_outgoing(d, 1000, false, false) == 1046);
    assert(primordial_outgoing(PrimordialCharge{}, 1000, true, false) == 1000);
    d.index = 5;
    assert(primordial_incoming(d, 100, false) == 50 && primordial_incoming(d, 100, true) == 100);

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
