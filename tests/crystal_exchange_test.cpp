// Which blue crystals the Shop may trade: never the ones the next talents need.
#include "../offline/native/crystal_exchange.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace kinja;
    int64_t all = 0;
    for (const auto& t : kBlueTalents) all += t.cost;
    assert(all == 501);
    for (size_t i = 1; i < kBlueTalents.size(); ++i) assert(kBlueTalents[i].level > kBlueTalents[i - 1].level);
    assert(spare_crystals(100, 26, 100) == 100);   // the tree is complete: all spare
    assert(spare_crystals(100, 0, 100) == 0);
    assert(spare_crystals(501, 0, 100) == 0 && spare_crystals(502, 0, 100) == 1);
    assert(spare_crystals(36, 0, 1) == 10);        // level 1 keeps the talents up to level 11: 1 + 3 + 5 + 7 + 10
    assert(crystals_to_trade(5, 10) == 5 && crystals_to_trade(50, 10) == 10 && crystals_to_trade(50, 0) == 50);
    assert(crystals_to_trade(0, 0) == 0 && crystals_to_trade(50, -1) == 0);
    std::puts("crystal_exchange_test: ok");
    return 0;
}
