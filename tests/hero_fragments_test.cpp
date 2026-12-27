#include "../offline/native/hero_fragments.h"
#include "../offline/native/robin_data.h"
#include "../offline/native/robin_icons.h"
#include "../offline/native/mage_data.h"
#include "../offline/native/mage_icons.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

using namespace kinja;

// Generated rows of a new hero: complete, and with every picture they ask for.
template <size_t R, size_t I>
void check_rows(const kinja::HeroRow (&all)[R], const kinja::HeroIcon (&icons)[I], int volleys, int sheet) {
    std::map<std::string, int> rows;
    for (const auto& row : all) {
        ++rows[row.cls];
        assert(row.json[0] == '{' && row.json[std::strlen(row.json) - 1] == '}');
        assert((row.key == 0) == (std::string(row.cls) == "Language"));
    }
    assert(rows["Item"] == 1 && rows["HeroCfg"] == 1 && rows["HeroStarCfg"] == 8 && rows["HeroTalentCfg"] == 8);
    assert(rows["SkillEditorCfg"] == volleys);
    std::string everything;
    for (const auto& row : all) everything += row.json;
    int pictures = 0;
    for (const auto& icon : icons) {
        assert(std::strlen(icon.name) < 63);  // extra_heroes_runtime.h filters names by length in 64 bits
        assert(icon.x >= 0 && icon.y >= 0 && icon.x + icon.width <= sheet && icon.y + icon.height <= sheet);
        if (everything.find("\"icon\":\"" + std::string(icon.name) + "\"") != std::string::npos) ++pictures;
    }
    assert(pictures == 9);  // shard and eight stars
}

int main() {
    assert(kVictoryHeroFragments == 5);
    // User's save: only 1001 owned/selected, menu closed before Chapter 5.
    std::vector<FragmentHeroCandidate> h{
        {1001, true, true, false, 701001}, {4002, false, true, false, 704002}, {4003, false, true, false, 704003}};
    assert(choose_fragment_hero(h, 1001, false) == 0);
    // Menu open (Chapter 5 cleared): unlock 4002 first, then 4003.
    assert(choose_fragment_hero(h, 1001, true) == 1);
    h[1].owned = true;
    assert(choose_fragment_hero(h, 1001, true) == 2);
    h[2].owned = true;
    // All owned: selected hero gets them.
    assert(choose_fragment_hero(h, 4002, true) == 1);
    // Selected at star cap: first other hero that can still grow.
    h[1].star_capped = true;
    assert(choose_fragment_hero(h, 4002, true) == 0);
    h[0].star_capped = h[2].star_capped = true;
    assert(choose_fragment_hero(h, 4002, true) == -1);
    // A hero that cannot be received is never targeted for unlocking.
    std::vector<FragmentHeroCandidate> locked{{1001, true, true, false, 701001}, {4002, false, false, false, 704002}};
    assert(choose_fragment_hero(locked, 1001, true) == 0);
    // Missing fragment id is unusable.
    // Started with the Shadow Mage: hero 1001 is the first to be unlocked, once the hero menu opens.
    std::vector<FragmentHeroCandidate> mage_first{{1001, false, true, false, 701001}, {4002, false, true, false, 704002}, {4005, true, true, false, 704005}};
    assert(choose_fragment_hero(mage_first, 4005, false) == 2);
    assert(choose_fragment_hero(mage_first, 4005, true) == 0);

    std::vector<FragmentHeroCandidate> broken{{1001, true, true, false, 0}};
    assert(choose_fragment_hero(broken, 1001, true) == -1);
    // Robin (4004) comes after the original heroes: they are unlocked first, then him.
    std::vector<FragmentHeroCandidate> four{{1001, true, true, false, 701001}, {4002, true, true, false, 704002},
        {4003, false, true, false, 704003}, {kRobinHeroId, false, true, false, kRobinFragmentId}};
    assert(choose_fragment_hero(four, 1001, true) == 2);
    four[2].owned = true;
    assert(choose_fragment_hero(four, 1001, true) == 3);
    assert(choose_fragment_hero(four, 1001, false) == 0);
    four[3].owned = true;
    assert(choose_fragment_hero(four, kRobinHeroId, true) == 3);

    // The Shadow Mage (4005) comes after Robin.
    four.push_back({kMageHeroId, false, true, false, kMageFragmentId});
    assert(choose_fragment_hero(four, 1001, true) == 4);

    // The choice of the player: any hero that can use shards, only with the hero menu open.
    assert(choose_fragment_hero(four, 1001, true, 4002) == 1);   // owned: his stars, before a locked hero
    four[1].star_capped = true;
    assert(choose_fragment_hero(four, 1001, true, 4002) == 4);   // nothing left for him: back to the order
    std::vector<FragmentHeroCandidate> blade{{1001, true, true, false, 701001}, {4002, false, true, false, 704002},
        {kMageHeroId, false, true, false, kMageFragmentId}};
    assert(choose_fragment_hero(blade, 1001, true, kMageHeroId) == 2);
    assert(choose_fragment_hero(blade, 1001, false, kMageHeroId) == 0);
    assert(choose_fragment_hero(blade, 1001, true, 4999) == 1);
    blade[2].receivable = false;
    assert(choose_fragment_hero(blade, 1001, true, kMageHeroId) == 1);

    check_rows(kRobinRows, kRobinIcons, kRobinVolleys, kRobinSheetSize);
    check_rows(kMageRows, kMageIcons, kMageVolleys, kMageSheetSize);
    std::puts("PASS: victory hero fragment target selection");
}
