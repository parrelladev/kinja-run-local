#pragma once
// Offline weapon chest (user-requested Shop card). Pure logic, testable on host.
//
// Shop cards: clones of the original diamond cards, bound to the otherwise unused
// 1.9.1 TreasureBoxCfg rows 102 (250 gems, 1 draw) and 116 (2200 gems, 10 draws).
// Reward rule approved by the user: every weapon that can be delivered may drop.
// - 2% per draw: one divine weapon, uniform among the five (1004 Thor, 1005 Hades,
//   1006 bat staff, 1007 winter, 1008 Cinder Slay). 1008 has no TBContentCfg row in
//   1.9.1: the bridge registers row 991008 in memory as an original Clone() of row
//   3804 (1007, quality 4) with item_id 1008, because the chest result UI identifies
//   each prize by its row (user request: every equipment can drop from a chest).
// - 98%: one of the three base weapons (1001, 1002, 1003), uniform per quality, with
//   the diamond chest's weapon quality odds (pool 1021 weapon weights 491/149/34 for
//   qualities 2/3/4).
// Content IDs are the original TBContentCfg rows; the bridge validates each one's
// item_id/quality and EquipCfg part/special at runtime before using the table.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace kinja {

constexpr int kWeaponChestSingle = 102;
constexpr int kWeaponChestTen = 116;
constexpr int kWeaponDivinePercent = 2;

inline bool is_weapon_chest(int chest_id) {
    return chest_id == kWeaponChestSingle || chest_id == kWeaponChestTen;
}

struct WeaponContent {
    int content_id;
    int item_id;
    int quality;
    bool divine;
    int weight;
};

constexpr int kWeapon1008ContentId = 991008;   // in-memory row, not in the 1.9.1 table
constexpr int kWeapon1008TemplateId = 3804;    // original row of 1007, divine, quality 4

inline const std::array<WeaponContent, 14>& weapon_chest_table() {
    static const std::array<WeaponContent, 14> table = {{
        {1175, 1001, 2, false, 491}, {1176, 1002, 2, false, 491}, {1177, 1003, 2, false, 491},
        {1193, 1001, 3, false, 149}, {1194, 1002, 3, false, 149}, {1195, 1003, 3, false, 149},
        {1211, 1001, 4, false, 34},  {1212, 1002, 4, false, 34},  {1213, 1003, 4, false, 34},
        {1229, 1004, 4, true, 1},    {1235, 1005, 4, true, 1},
        {3803, 1006, 4, true, 1},    {3804, 1007, 4, true, 1},
        {kWeapon1008ContentId, 1008, 4, true, 1},
    }};
    return table;
}

inline int64_t weapon_chest_total_weight(bool divine) {
    int64_t total = 0;
    for (const auto& entry : weapon_chest_table())
        if (entry.divine == divine) total += entry.weight;
    return total;
}

// percent_roll in [0, 99]; weight_roll in [0, total_weight(divine) - 1] for the
// branch chosen by percent_roll. Returns the TBContentCfg id, or 0 if out of range.
inline int pick_weapon_content(int percent_roll, int64_t weight_roll) {
    if (percent_roll < 0 || percent_roll > 99) return 0;
    const bool divine = percent_roll < kWeaponDivinePercent;
    if (weight_roll < 0 || weight_roll >= weapon_chest_total_weight(divine)) return 0;
    for (const auto& entry : weapon_chest_table()) {
        if (entry.divine != divine) continue;
        if (weight_roll < entry.weight) return entry.content_id;
        weight_roll -= entry.weight;
    }
    return 0;
}

// ---- Sanguis set (2008/3008/4008/5008/6008) in the diamond chests 115/108 ----
// Original 1.9.1 rows of the online-only boxes 510102/510103 (EquipCfg special 2).
// User request: every equipment can drop from a chest. After the 2% divine roll,
// 3% of the remaining diamond draws give one Sanguis piece; its quality follows the
// diamond chest's displayed odds (q2 72, q3 23, q4 5), uniform among the 5 parts.
constexpr int kSanguisPercent = 3;
struct SetContent { int content_id; int item_id; int quality; int weight; };
inline const std::array<SetContent, 15>& sanguis_table() {
    static const std::array<SetContent, 15> table = {{
        {5111, 2008, 2, 72}, {5112, 3008, 2, 72}, {5113, 4008, 2, 72}, {5114, 5008, 2, 72}, {5115, 6008, 2, 72},
        {5121, 2008, 3, 23}, {5122, 3008, 3, 23}, {5123, 4008, 3, 23}, {5124, 5008, 3, 23}, {5125, 6008, 3, 23},
        {5126, 2008, 4, 5},  {5127, 3008, 4, 5},  {5128, 4008, 4, 5},  {5129, 5008, 4, 5},  {5130, 6008, 4, 5},
    }};
    return table;
}
inline int64_t sanguis_total_weight() {
    int64_t total = 0;
    for (const auto& entry : sanguis_table()) total += entry.weight;
    return total;
}
// roll in [0, sanguis_total_weight() - 1]; returns the TBContentCfg id or 0.
inline int pick_sanguis_content(int64_t roll) {
    if (roll < 0) return 0;
    for (const auto& entry : sanguis_table()) {
        if (roll < entry.weight) return entry.content_id;
        roll -= entry.weight;
    }
    return 0;
}

// ---- Common pieces that 1.9.1 leaves at weight 0 in pool 1021 (chests 115/108) ----
// User decision: every piece can drop. Each one gets the weights of the second piece of its slot
// (2002 for the armour, 3002 to 6002 for the others). The Frost Wand (1002) stays at 0 here: it
// comes from the weapon chest.
struct PieceContent { int content_id; int item_id; int quality; int weight; };
inline const std::array<PieceContent, 15>& extra_piece_table() {
    static const std::array<PieceContent, 15> table = {{
        {1180, 2003, 2, 291}, {1183, 3003, 2, 350}, {1186, 4003, 2, 350}, {1189, 5003, 2, 350}, {1192, 6003, 2, 350},
        {1198, 2003, 3, 88},  {1201, 3003, 3, 106}, {1204, 4003, 3, 106}, {1207, 5003, 3, 106}, {1210, 6003, 3, 106},
        {1216, 2003, 4, 20},  {1219, 3003, 4, 23},  {1222, 4003, 4, 23},  {1225, 5003, 4, 23},  {1228, 6003, 4, 23},
    }};
    return table;
}
// Weight of a zero-weight row of pool 1021, or 0 if it stays out of the draw.
inline int extra_piece_weight(int content_id, int item_id, int quality) {
    for (const auto& e : extra_piece_table())
        if (e.content_id == content_id) return e.item_id == item_id && e.quality == quality ? e.weight : 0;
    return 0;
}

// ---- Non-equipment items in the diamond chests 115/108 ----
// After the divine and Sanguis rolls, 2.45% of the draws give one entry, by weight. It was 5% with
// 14 items; the user removed the ten without an offline use (elemental stones, boss ticket, endless
// badge, Soulstone, Hero Upgrade Crystal, Talent Stone, Revive coin) and gave their share to the
// equipment, so each remaining item keeps its own chance.
// template_id 0: original 1.9.1 TBContentCfg row (type 2), used as is.
// template_id > 0: row registered in memory as an original Clone() of the template
// row with id/item_id/count replaced (same mechanism as weapon 1008).
constexpr int kChestItemPermyriad = 245;
constexpr int kChestItemTemplateId = 4311;   // original row: Soulstone 4001 x5, type 2
struct ItemContent { int content_id; int item_id; int count; int weight; int template_id; };
inline const std::array<ItemContent, 4>& chest_item_table() {
    static const std::array<ItemContent, 4> table = {{
        {4308, 1001, 2, 15, 0},      // Common Key x2 (opens bronze 101)
        {4307, 1004, 1, 15, 0},      // Uncommon Key x1 (opens diamond 115/116)
        {3566, 1002, 2, 15, 0},      // Divine Key x2 (opens 102/108)
        {992003, 6001, 100, 4, kChestItemTemplateId},  // Hero Manual (level 1 to 2 costs 50)
    }};
    return table;
}

// Adds in-memory G2C_ShopChestState records for the weapon chests so the original
// ShopManager.GetShopChestState never returns null for them (the v31-v34 crash).
// Never written back to the save. Returns false if the "List" array is not found.
inline bool add_weapon_chest_states(const std::string& json, std::string& out) {
    const size_t key = json.find("\"List\"");
    if (key == std::string::npos) return false;
    const size_t open = json.find('[', key);
    if (open == std::string::npos) return false;
    int depth = 0;
    size_t close = std::string::npos;
    for (size_t i = open; i < json.size(); ++i) {
        if (json[i] == '[') ++depth;
        else if (json[i] == ']' && --depth == 0) { close = i; break; }
    }
    if (close == std::string::npos) return false;
    std::vector<long> existing;
    for (size_t at = json.find("\"ChestId\"", open); at != std::string::npos && at < close;
         at = json.find("\"ChestId\"", at + 9)) {
        size_t p = json.find(':', at);
        if (p == std::string::npos || p > close) return false;
        ++p;
        while (p < close && (json[p] == ' ' || json[p] == '\t' || json[p] == '\r' || json[p] == '\n')) ++p;
        long value = 0;
        bool digits = false;
        while (p < close && json[p] >= '0' && json[p] <= '9') { value = value * 10 + (json[p] - '0'); ++p; digits = true; }
        if (!digits) return false;
        existing.push_back(value);
    }
    bool has_entries = false;
    for (size_t i = open + 1; i < close; ++i)
        if (json[i] != ' ' && json[i] != '\t' && json[i] != '\r' && json[i] != '\n') { has_entries = true; break; }
    std::string insert;
    for (int id : {kWeaponChestSingle, kWeaponChestTen}) {
        bool present = false;
        for (long value : existing) if (value == id) present = true;
        if (present) continue;
        if (has_entries || !insert.empty()) insert += ",";
        insert += "{\"ChestId\":" + std::to_string(id) +
                  ",\"DayRemainNum\":0,\"NextTime\":0,\"TotalOpenTimes\":0,\"GroupIds\":[],\"GroupNums\":[]}";
    }
    out = json.substr(0, close) + insert + json.substr(close);
    return true;
}

// Card titles per ConfigTool.CurrentLanguageIndex (LanguageType 0..15, the same
// column order as LanguageCfg). 1.9.1 has no "weapon chest" text: rows 102/116 are
// named after the diamond chest. These titles join the game's own words for
// "chest" (c_chest) and "weapon(s)" (goods_20001, box_3110x) in each language.
// Translations other than Portuguese were written for this project and need a
// native-speaker review. Unknown indices fall back to English.
constexpr int kLanguageEnglish = 2;
constexpr int kLanguageCount = 16;

inline const char* weapon_chest_title(int language) {
    static const char* const kTitles[kLanguageCount] = {
        "武器宝箱",            // 0 SimplifiedChinese
        "武器寶箱",            // 1 ChineseTraditional
        "Weapon Chest",        // 2 English
        "무기 보물상자",        // 3 Korean
        "武器宝箱",            // 4 Japanese
        "Waffentruhe",         // 5 German
        "Coffre d'armes",      // 6 French
        "Cofre de armas",      // 7 Spanish
        "Baú de Armas",        // 8 Portuguese (approved title)
        "Сундук с оружием",    // 9 Russian
        "Cassa di armi",       // 10 Italian
        "Peti Senjata",        // 11 Indonesia
        "หีบอาวุธ",            // 12 Thai
        "Rương Vũ Khí",        // 13 Vietnamese
        "صندوق الأسلحة",       // 14 Arab
        "Silah Sandığı",       // 15 Turkish
    };
    return kTitles[(language >= 0 && language < kLanguageCount) ? language : kLanguageEnglish];
}

// The ten-draw card keeps the approved "<name> x10" form.
inline std::string weapon_chest_card_title(int chest_id, int language) {
    const std::string name = weapon_chest_title(language);
    return chest_id == kWeaponChestTen ? name + " x10" : name;
}

}  // namespace kinja
