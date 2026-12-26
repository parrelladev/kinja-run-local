#include "../offline/native/hero_fragments.h"
#include "../offline/native/robin_data.h"
#include "../offline/native/robin_icons.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

using namespace kinja;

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

    // Generated rows: complete, grouped by class (robin_runtime.h builds one table per run of rows) and with
    // every picture his texts ask for.
    std::map<std::string, int> rows;
    std::string previous;
    for (const auto& row : kRobinRows) {
        if (previous != row.cls) assert(rows.count(row.cls) == 0);
        previous = row.cls;
        ++rows[row.cls];
        assert(row.json[0] == '{' && row.json[std::strlen(row.json) - 1] == '}');
        assert((row.key == 0) == (previous == "Language"));
    }
    assert(rows["Item"] == 1 && rows["HeroCfg"] == 1 && rows["HeroStarCfg"] == 8 && rows["HeroTalentCfg"] == 8);
    assert(rows["SkillEditorCfg"] == kRobinVolleys);
    for (const auto& icon : kRobinIcons) {
        const std::string wanted = "\"icon\":\"" + std::string(icon.name) + "\"";
        bool used = false;
        for (const auto& row : kRobinRows) used = used || std::strstr(row.json, wanted.c_str());
        assert(used);
        // robin_runtime.h only compares names of these two lengths.
        assert(std::strlen(icon.name) == 6 || std::strlen(icon.name) == 20);
        assert(icon.x >= 0 && icon.y >= 0 && icon.x + icon.width <= kRobinSheetSize && icon.y + icon.height <= kRobinSheetSize);
    }
    std::puts("PASS: victory hero fragment target selection");
}
