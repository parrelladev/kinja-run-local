#include "../offline/native/chest_rules.h"
#include "../offline/native/weapon_chest.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace kinja;

// Rate after the last '$' of a probability_desc row, without the '%'.
static double rate_of(const char* row) {
    const char* last = std::strrchr(row, '$');
    assert(last);
    return std::atof(last + 1);
}

int main() {
    // Diamond 108/115: same order of rolls as offline_bridge.cpp (divine, Sanguis, items, pool).
    const double rest = 98.0, after_sanguis = rest * (100 - kSanguisPercent) / 100.0;
    const double pool = after_sanguis * (10000 - kChestItemPermyriad) / 10000.0;
    const double sanguis = rest * kSanguisPercent / 100.0;
    const double total_pool = kDiamondGoodWeight + kDiamondRareWeight + kDiamondEpicWeight;
    int extra[5] = {};
    for (const auto& e : extra_piece_table()) extra[e.quality] += e.weight;
    assert(kDiamondGoodWeight == 4058 + extra[2] && kDiamondRareWeight == 1231 + extra[3] && kDiamondEpicWeight == 272 + extra[4]);
    assert(extra_piece_weight(1183, 3003, 2) == 350 && extra_piece_weight(1183, 3003, 3) == 0 && extra_piece_weight(1176, 1002, 2) == 0);
    int64_t sanguis_q[5] = {};
    for (const auto& e : sanguis_table()) sanguis_q[e.quality] += e.weight;
    const double sanguis_total = static_cast<double>(sanguis_total_weight());
    const double epic = pool * kDiamondEpicWeight / total_pool + sanguis * sanguis_q[4] / sanguis_total;
    const double rare = pool * kDiamondRareWeight / total_pool + sanguis * sanguis_q[3] / sanguis_total;
    const double good = pool * kDiamondGoodWeight / total_pool + sanguis * sanguis_q[2] / sanguis_total;
    const double items = after_sanguis * kChestItemPermyriad / 10000.0;
    const auto& d = diamond_chest_rates();
    assert(rate_of(d[0]) == 2.0);
    assert(std::fabs(rate_of(d[1]) - epic) < 0.01);
    assert(std::fabs(rate_of(d[2]) - rare) < 0.01);
    assert(std::fabs(rate_of(d[3]) - good) < 0.01);
    assert(std::fabs(kDiamondItemRate - items) < 0.01);
    assert(std::fabs(rate_of(d[0]) + rate_of(d[1]) + rate_of(d[2]) + rate_of(d[3]) + kDiamondItemRate - 100.0) < 1e-6);

    // Weapon 102/116: weights from weapon_chest_table().
    double w[5] = {};
    for (const auto& e : weapon_chest_table()) if (!e.divine) w[e.quality] += e.weight;
    const double base_total = static_cast<double>(weapon_chest_total_weight(false));
    const auto& a = weapon_chest_rates();
    assert(rate_of(a[0]) == kWeaponDivinePercent);
    for (int q = 4, row = 1; q >= 2; --q, ++row)
        assert(std::fabs(rate_of(a[row]) - (100 - kWeaponDivinePercent) * w[q] / base_total) < 0.01);
    assert(std::fabs(rate_of(a[0]) + rate_of(a[1]) + rate_of(a[2]) + rate_of(a[3]) - 100.0) < 1e-6);

    // Row format kept: icon$quality$language key$rate%.
    for (const auto* rows : {&d, &a})
        for (const char* row : *rows) {
            const std::string s(row);
            assert(s.rfind("unknown_equip$", 0) == 0 && s.back() == '%');
        }

    // Every language has its texts; unknown indices fall back to English.
    for (int l = 0; l < kChestRulesLanguageCount; ++l) {
        assert(std::strlen(diamond_chest_rule_text(l)) > 0);
        assert(std::strlen(weapon_chest_rule_text(l)) > 0);
        assert(std::strlen(chest_guarantee_text(l)) > 0);
    }
    assert(std::strcmp(chest_guarantee_text(-1), chest_guarantee_text(kChestRulesEnglish)) == 0);
    assert(std::strcmp(weapon_chest_rule_text(99), weapon_chest_rule_text(kChestRulesEnglish)) == 0);
    std::puts("chest_rules_test: ok");
    return 0;
}
