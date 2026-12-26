#include "../offline/native/weapon_chest.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>

using namespace kinja;

int main() {
    // Table shape: 9 base rows (3 weapons x qualities 2..4) and 5 divine rows (1008 in-memory row).
    const auto& table = weapon_chest_table();
    std::set<int> content_ids, base_items, divine_items;
    for (const auto& e : table) {
        assert(content_ids.insert(e.content_id).second);  // unique content rows
        assert(e.weight > 0 && e.quality >= 2 && e.quality <= 4);
        (e.divine ? divine_items : base_items).insert(e.item_id);
    }
    assert((base_items == std::set<int>{1001, 1002, 1003}));
    assert((divine_items == std::set<int>{1004, 1005, 1006, 1007, 1008}));
    assert(weapon_chest_total_weight(false) == 3 * (491 + 149 + 34));
    assert(weapon_chest_total_weight(true) == 5);

    // Every weapon has the same chance inside its quality.
    std::map<int, std::map<int, int>> per_quality;
    for (const auto& e : table) if (!e.divine) per_quality[e.quality][e.item_id] = e.weight;
    for (const auto& q : per_quality) {
        assert(q.second.size() == 3);
        const int w = q.second.begin()->second;
        for (const auto& item : q.second) assert(item.second == w);
    }

    // Branch selection and boundaries.
    assert(pick_weapon_content(0, 0) == 1229);
    assert(pick_weapon_content(1, 3) == 3804);
    assert(pick_weapon_content(1, 5) == 0);
    assert(pick_weapon_content(1, 4) == kWeapon1008ContentId);           // out of divine range
    assert(pick_weapon_content(2, 0) == 1175);        // first non-divine percent
    assert(pick_weapon_content(99, 490) == 1175);
    assert(pick_weapon_content(99, 491) == 1176);     // ice staff can drop
    assert(pick_weapon_content(99, weapon_chest_total_weight(false) - 1) == 1213);
    assert(pick_weapon_content(99, weapon_chest_total_weight(false)) == 0);
    assert(pick_weapon_content(100, 0) == 0 && pick_weapon_content(-1, 0) == 0);

    // Exhaustive distribution over the base branch equals the weights.
    std::map<int, int64_t> hits;
    for (int64_t roll = 0; roll < weapon_chest_total_weight(false); ++roll) ++hits[pick_weapon_content(50, roll)];
    for (const auto& e : table) if (!e.divine) assert(hits[e.content_id] == e.weight);

    // Chest state injection: original seed gets both records appended once.
    const std::string seed =
        "{\n  \"LastRefreshTime\": 0,\n  \"List\": [\n"
        "    {\"ChestId\": 101, \"DayRemainNum\": 0, \"NextTime\": 0, \"TotalOpenTimes\": 0, \"GroupIds\": [], \"GroupNums\": []},\n"
        "    {\"ChestId\": 115, \"DayRemainNum\": 0, \"NextTime\": 0, \"TotalOpenTimes\": 0, \"GroupIds\": [1], \"GroupNums\": [2]}\n"
        "  ]\n}\n";
    std::string out;
    assert(add_weapon_chest_states(seed, out));
    assert(out.find("\"ChestId\":102") != std::string::npos && out.find("\"ChestId\":116") != std::string::npos);
    assert(out.find("\"GroupIds\": [1]") != std::string::npos);  // nested arrays preserved
    assert(out.rfind("]\n}") != std::string::npos);
    std::string again;
    assert(add_weapon_chest_states(out, again) && again == out);  // idempotent
    std::string empty_out;
    assert(add_weapon_chest_states("{\"List\":[]}", empty_out));
    assert(empty_out == "{\"List\":[{\"ChestId\":102,\"DayRemainNum\":0,\"NextTime\":0,\"TotalOpenTimes\":0,\"GroupIds\":[],\"GroupNums\":[]},"
                        "{\"ChestId\":116,\"DayRemainNum\":0,\"NextTime\":0,\"TotalOpenTimes\":0,\"GroupIds\":[],\"GroupNums\":[]}]}");
    std::string bad;
    assert(!add_weapon_chest_states("{\"Other\":[]}", bad));
    assert(!add_weapon_chest_states("{\"List\":[{\"ChestId\":\"x\"}]}", bad));
    assert(!add_weapon_chest_states("{\"List\":[", bad));

    // Card titles follow the game language; unknown indices fall back to English.
    assert(weapon_chest_card_title(kWeaponChestSingle, 8) == "Baú de Armas");
    assert(weapon_chest_card_title(kWeaponChestTen, 8) == "Baú de Armas x10");
    assert(weapon_chest_card_title(kWeaponChestSingle, 2) == "Weapon Chest");
    assert(weapon_chest_card_title(kWeaponChestTen, 2) == "Weapon Chest x10");
    assert(weapon_chest_card_title(kWeaponChestSingle, 7) == "Cofre de armas");
    assert(weapon_chest_card_title(kWeaponChestSingle, -1) == "Weapon Chest");
    assert(weapon_chest_card_title(kWeaponChestSingle, 16) == "Weapon Chest");
    for (int language = 0; language < kLanguageCount; ++language)
        assert(std::string(weapon_chest_title(language)).size() > 0);

    // Sanguis: 15 original rows, all five parts, qualities 2..4 with 72/23/5 per part.
    assert(sanguis_total_weight() == 5 * (72 + 23 + 5));
    std::set<int> sanguis_items;
    for (const auto& e : sanguis_table()) sanguis_items.insert(e.item_id);
    assert((sanguis_items == std::set<int>{2008, 3008, 4008, 5008, 6008}));
    assert(pick_sanguis_content(0) == 5111 && pick_sanguis_content(499) == 5130 && pick_sanguis_content(500) == 0 &&
           pick_sanguis_content(-1) == 0);
    // Items: unique content/item ids, weights, originals vs in-memory clones.
    std::set<int> item_contents, item_ids;
    int item_weight = 0;
    for (const auto& e : chest_item_table()) {
        item_contents.insert(e.content_id);
        item_ids.insert(e.item_id);
        item_weight += e.weight;
        assert(e.count > 0 && e.weight > 0);
        assert((e.template_id == 0) == (e.content_id < 900000));
    }
    assert(item_contents.size() == chest_item_table().size() && item_ids.size() == chest_item_table().size());
    assert(item_weight == 49 && kChestItemPermyriad * 100 == item_weight * 500);  // same chance each as with 14 items
    assert(!item_ids.count(103) && !item_ids.count(10001) && !item_ids.count(21001));
    std::puts("weapon_chest_test: PASS");
    return 0;
}
