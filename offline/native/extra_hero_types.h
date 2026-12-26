#pragma once
// Shapes shared by the generated data of the heroes this project adds (robin_*.h, mage_*.h).
#include <cstdint>

namespace kinja {

struct HeroRow {
    const char* cls;   // original configuration class
    int32_t key;       // key of its static dictionary; 0 for Language
    const char* json;
};
struct HeroIcon { const char* name; int x, y, width, height; };  // place in the hero's icon sheet

}  // namespace kinja
