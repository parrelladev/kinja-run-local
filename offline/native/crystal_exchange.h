#pragma once
// Shop: blue crystals (40001) the player no longer needs become Hero Manuals (6001). User decision, 31/12/2026: the 26
// blue talents take 501 crystals and a year of play gives over 3,000. Pure rules; the transaction is in the bridge.
#include <array>
#include <cstdint>

namespace kinja {

constexpr int32_t kManualsPerCrystal = 300;
constexpr int32_t kCrystalLevelsAhead = 10;

struct BlueTalent { int32_t level; int32_t cost; };
// TalentCfg rows paid with 40001, in the order they are bought.
inline constexpr std::array<BlueTalent, 26> kBlueTalents = {{
    {1, 1}, {3, 3}, {5, 5}, {7, 7}, {10, 10}, {12, 10}, {14, 10}, {16, 15}, {18, 15}, {20, 15}, {25, 20}, {30, 20}, {35, 20},
    {40, 20}, {45, 20}, {50, 25}, {55, 25}, {60, 25}, {65, 25}, {70, 30}, {75, 30}, {80, 30}, {85, 30}, {90, 30}, {95, 30}, {100, 30},
}};

// Crystals that no blue talent open now, or in the next ten account levels, will ask for.
constexpr int64_t spare_crystals(int64_t owned, int32_t blue_talents, int32_t account_level) {
    int64_t kept = 0;
    for (int32_t i = blue_talents < 0 ? 0 : blue_talents; i < static_cast<int32_t>(kBlueTalents.size()); ++i)
        if (kBlueTalents[static_cast<size_t>(i)].level <= account_level + kCrystalLevelsAhead) kept += kBlueTalents[static_cast<size_t>(i)].cost;
    return owned > kept ? owned - kept : 0;
}

// wanted = 0: everything spare. Never more than the spare ones.
constexpr int64_t crystals_to_trade(int64_t spare, int32_t wanted) {
    if (spare <= 0 || wanted < 0) return 0;
    return wanted == 0 || wanted > spare ? spare : wanted;
}

}  // namespace kinja
