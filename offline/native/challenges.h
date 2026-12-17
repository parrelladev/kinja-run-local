#pragma once
// Offline Challenges & Achievements engine (offline_save/challenges_state.json,
// exported in .kinjabak by BackupStore). Pure C++17: no IL2CPP or Android dependency.
//
// Phase 1 covers Combat & Progression dailies and tiered achievements (no Pacts yet).
// All claim operations mutate state idempotently and return a ChallengeRewardBundle
// for the bridge to grant on the Unity thread after persisting the state.
#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace kinja {

constexpr int kChallengesStateVersion = 1;
constexpr int kDailySlotCount = 3;
constexpr int kDailyPoolSize = 6;
constexpr int kAchievementCount = 6;
constexpr int kLowHitThreshold = 5;

enum class DailyKind : int32_t {
    Kills = 0,
    Bosses = 1,
    NoReviveClear = 2,
    LowHitClear = 3,
    OpenChest = 4,
    EquipUpgrade = 5,
};

enum class AchievementKind : int32_t {
    TotalKills = 0,
    TotalBosses = 1,
    NoReviveClears = 2,
    LowHitClears = 3,
    MaxChapter = 4,
    EquipUpgrades = 5,
};

struct ChallengeRewardEntry {
    int32_t item_id = 0; // 101=Gold, 102=Gems, 40001=BlueCrystal, 1002=DivineKey, 20001..20006=Books
    int32_t amount = 0;
};

struct ChallengeRewardBundle {
    int64_t gold = 0;
    int64_t gems = 0;
    std::vector<std::pair<int32_t, int32_t>> items; // (item_id, count)

    bool empty() const { return gold == 0 && gems == 0 && items.empty(); }

    void add(int32_t item_id, int32_t amount) {
        if (amount <= 0) return;
        if (item_id == 101) {
            gold += amount;
            return;
        }
        if (item_id == 102) {
            gems += amount;
            return;
        }
        for (auto& kv : items) {
            if (kv.first == item_id) {
                kv.second += amount;
                return;
            }
        }
        items.emplace_back(item_id, amount);
    }

    void merge(const ChallengeRewardBundle& other) {
        gold += other.gold;
        gems += other.gems;
        for (const auto& kv : other.items) add(kv.first, kv.second);
    }
};

struct ChallengesStats {
    int64_t total_kills = 0;
    int64_t total_bosses = 0;
    int64_t total_clears = 0;
    int64_t no_revive_clears = 0;
    int64_t low_hit_clears = 0;
    int32_t max_chapter = 1;
    int64_t chests_opened = 0;
    int64_t equip_upgrades = 0;
};

struct ChallengesState {
    int32_t daily_day = 0; // YYYYMMDD local date, 0 if uninitialized
    bool daily_bonus_claimed = false;
    std::array<int32_t, kDailySlotCount> daily_progress = {0, 0, 0};
    std::array<bool, kDailySlotCount> daily_claimed = {false, false, false};
    ChallengesStats stats;
    std::array<int32_t, kAchievementCount> ach_claimed = {0, 0, 0, 0, 0, 0};
};

struct CombatChallengeEvent {
    bool won = false;
    bool reached_boss = false;
    int32_t kills = 0;
    int32_t bosses_killed = 0;
    int32_t revives_used = 0;
    int32_t hits_taken = 0;
    int32_t chapter = 1;
};

struct DailyDefinition {
    DailyKind kind;
    const char* id;
    const char* icon;
    const char* title_pt;
    const char* title_en;
    const char* desc_pt;
    const char* desc_en;
    int32_t target;
};

struct AchievementTier {
    int64_t target;
    ChallengeRewardEntry r1;
    ChallengeRewardEntry r2; // item_id == 0 means unused
};

struct AchievementDefinition {
    AchievementKind kind;
    const char* id;
    const char* category; // "combat" or "progress"
    const char* icon;
    const char* title_pt;
    const char* title_en;
    const char* desc_pt;
    const char* desc_en;
    int32_t tier_count;
    AchievementTier tiers[4];
};

inline const std::array<DailyDefinition, kDailyPoolSize>& daily_pool() {
    static const std::array<DailyDefinition, kDailyPoolSize> kPool = {{
        {DailyKind::Kills, "d_kills", "sword",
         "Caçador do Dia", "Daily Hunter",
         "Abata 150 inimigos em partidas válidas", "Defeat 150 enemies in valid runs", 150},
        {DailyKind::Bosses, "d_boss", "boss",
         "Exterminador de Chefes", "Boss Slayer",
         "Derrote 2 chefes de capítulo", "Defeat 2 chapter bosses", 2},
        {DailyKind::NoReviveClear, "d_norevive", "shield",
         "Sem Queda", "No Fall",
         "Vença 1 capítulo sem usar renascimento", "Clear 1 chapter without reviving", 1},
        {DailyKind::LowHitClear, "d_lowhit", "shield",
         "Reflexos Afiados", "Sharp Reflexes",
         "Vença 1 capítulo levando até 5 golpes", "Clear 1 chapter taking at most 5 hits", 1},
        {DailyKind::OpenChest, "d_chest", "star",
         "Caçador de Tesouros", "Treasure Seeker",
         "Abra 1 baú na Loja", "Open 1 chest in the Shop", 1},
        {DailyKind::EquipUpgrade, "d_upgrade", "star",
         "Ferreiro", "Blacksmith",
         "Melhore ou funda 1 equipamento", "Upgrade or fuse 1 equipment piece", 1},
    }};
    return kPool;
}

inline const std::array<AchievementDefinition, kAchievementCount>& achievement_catalog() {
    static const std::array<AchievementDefinition, kAchievementCount> kCatalog = {{
        {AchievementKind::TotalKills, "a_kills", "combat", "sword",
         "Lenda da Lâmina", "Blade Legend",
         "Inimigos abatidos no total", "Total enemies defeated",
         4, {
             {500,   {102, 100},   {0, 0}},
             {2500,  {40001, 3},   {102, 200}},
             {10000, {1002, 2},    {40001, 5}},
             {25000, {1002, 5},    {40001, 10}},
         }},
        {AchievementKind::TotalBosses, "a_bosses", "combat", "boss",
         "Algoz de Chefes", "Boss Executioner",
         "Chefes derrotados no total", "Total bosses defeated",
         3, {
             {10,  {102, 150},  {0, 0}},
             {50,  {40001, 5},  {1002, 1}},
             {150, {40001, 12}, {1002, 3}},
             {0,   {0, 0},      {0, 0}},
         }},
        {AchievementKind::NoReviveClears, "a_norevive", "combat", "shield",
         "Intocável", "Untouchable",
         "Vitórias sem usar renascimento", "Chapter clears without reviving",
         3, {
             {1,  {40001, 2}, {0, 0}},
             {5,  {40001, 4}, {1002, 1}},
             {20, {40001, 8}, {1002, 3}},
             {0,  {0, 0},     {0, 0}},
         }},
        {AchievementKind::LowHitClears, "a_lowhit", "combat", "shield",
         "Sombra Ágil", "Agile Shadow",
         "Vitórias levando até 5 golpes", "Clears taking at most 5 hits",
         3, {
             {1,  {102, 120},  {40001, 1}},
             {5,  {40001, 4},  {1002, 1}},
             {15, {40001, 8},  {1002, 3}},
             {0,  {0, 0},      {0, 0}},
         }},
        {AchievementKind::MaxChapter, "a_chapters", "progress", "star",
         "Conquistador", "Conqueror",
         "Alcance capítulos mais altos", "Reach higher chapters",
         4, {
             {5,  {102, 150}, {40001, 2}},
             {15, {102, 250}, {1002, 1}},
             {30, {1002, 2},  {40001, 5}},
             {60, {1002, 4},  {40001, 10}},
         }},
        {AchievementKind::EquipUpgrades, "a_forger", "progress", "star",
         "Mestre Ferreiro", "Master Smith",
         "Melhorias ou fusões de equipamento", "Equipment upgrades or fusions",
         3, {
             {10,  {20001, 10}, {102, 80}},
             {50,  {40001, 3},  {1002, 1}},
             {150, {40001, 6},  {1002, 2}},
             {0,   {0, 0},      {0, 0}},
         }},
    }};
    return kCatalog;
}

// Deterministic daily selection for a given YYYYMMDD date:
// Slot 0: Kills or Bosses (combat volume)
// Slot 1: NoReviveClear or LowHitClear (combat skill)
// Slot 2: OpenChest or EquipUpgrade (progression)
inline std::array<DailyKind, kDailySlotCount> select_dailies_for_day(int32_t yyyymmdd) {
    uint32_t h = static_cast<uint32_t>(yyyymmdd) * 2654435761u;
    h ^= (h >> 16);
    const DailyKind s0 = (h & 1u) ? DailyKind::Bosses : DailyKind::Kills;
    const DailyKind s1 = ((h >> 1) & 1u) ? DailyKind::LowHitClear : DailyKind::NoReviveClear;
    const DailyKind s2 = ((h >> 2) & 1u) ? DailyKind::EquipUpgrade : DailyKind::OpenChest;
    return {s0, s1, s2};
}

inline int32_t scaled_daily_gold(int32_t max_chapter) {
    const int32_t ch = std::max<int32_t>(1, std::min<int32_t>(max_chapter, 150));
    return 15000 + (ch - 1) * 3000;
}

inline std::vector<ChallengeRewardEntry> daily_rewards_for(DailyKind kind, int32_t max_chapter) {
    const int32_t gold = scaled_daily_gold(max_chapter);
    switch (kind) {
        case DailyKind::Kills:         return {{101, gold}, {20001, 4}};
        case DailyKind::Bosses:        return {{101, gold}, {102, 60}};
        case DailyKind::NoReviveClear: return {{102, 80},   {40001, 1}};
        case DailyKind::LowHitClear:   return {{102, 80},   {40001, 1}};
        case DailyKind::OpenChest:     return {{101, gold}, {102, 40}};
        case DailyKind::EquipUpgrade:  return {{101, gold}, {20002, 4}};
    }
    return {};
}

inline std::vector<ChallengeRewardEntry> daily_bonus_rewards() {
    return {{1002, 1}, {40001, 2}};
}

inline int64_t achievement_stat_value(const ChallengesState& state, AchievementKind kind) {
    switch (kind) {
        case AchievementKind::TotalKills:     return state.stats.total_kills;
        case AchievementKind::TotalBosses:    return state.stats.total_bosses;
        case AchievementKind::NoReviveClears: return state.stats.no_revive_clears;
        case AchievementKind::LowHitClears:   return state.stats.low_hit_clears;
        case AchievementKind::MaxChapter:     return state.stats.max_chapter;
        case AchievementKind::EquipUpgrades:  return state.stats.equip_upgrades;
    }
    return 0;
}

inline bool valid_daily_day(int32_t yyyymmdd) {
    return yyyymmdd >= 20000101 && yyyymmdd <= 99991231;
}

inline void ensure_daily_day(ChallengesState& state, int32_t yyyymmdd) {
    if (!valid_daily_day(yyyymmdd)) return;
    if (state.daily_day != yyyymmdd) {
        state.daily_day = yyyymmdd;
        state.daily_bonus_claimed = false;
        state.daily_progress = {0, 0, 0};
        state.daily_claimed = {false, false, false};
    }
}

inline void add_daily_progress(ChallengesState& state, DailyKind kind, int32_t delta) {
    if (delta <= 0 || !valid_daily_day(state.daily_day)) return;
    const auto active = select_dailies_for_day(state.daily_day);
    const auto& pool = daily_pool();
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (active[i] == kind) {
            const int32_t target = pool[static_cast<size_t>(kind)].target;
            const int64_t next = static_cast<int64_t>(state.daily_progress[i]) + delta;
            state.daily_progress[i] = static_cast<int32_t>(std::min<int64_t>(next, target));
        }
    }
}

inline void sync_max_chapter(ChallengesState& state, int32_t chapter) {
    if (chapter > state.stats.max_chapter && chapter <= 1000) {
        state.stats.max_chapter = chapter;
    }
}

inline void record_combat_result(ChallengesState& state, int32_t yyyymmdd, const CombatChallengeEvent& ev) {
    ensure_daily_day(state, yyyymmdd);
    const bool valid_run = ev.won || ev.reached_boss;
    if (valid_run) {
        if (ev.kills > 0) {
            state.stats.total_kills += ev.kills;
            add_daily_progress(state, DailyKind::Kills, ev.kills);
        }
        if (ev.bosses_killed > 0) {
            state.stats.total_bosses += ev.bosses_killed;
            add_daily_progress(state, DailyKind::Bosses, ev.bosses_killed);
        }
    }
    if (ev.won) {
        state.stats.total_clears += 1;
        sync_max_chapter(state, ev.chapter);
        if (ev.revives_used == 0) {
            state.stats.no_revive_clears += 1;
            add_daily_progress(state, DailyKind::NoReviveClear, 1);
        }
        if (ev.hits_taken >= 0 && ev.hits_taken <= kLowHitThreshold) {
            state.stats.low_hit_clears += 1;
            add_daily_progress(state, DailyKind::LowHitClear, 1);
        }
    }
}

inline void record_chest_opened(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stats.chests_opened += count;
    add_daily_progress(state, DailyKind::OpenChest, count);
}

inline void record_equip_upgrade_or_fusion(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stats.equip_upgrades += count;
    add_daily_progress(state, DailyKind::EquipUpgrade, count);
}

inline int32_t completed_daily_count(const ChallengesState& state) {
    if (!valid_daily_day(state.daily_day)) return 0;
    const auto active = select_dailies_for_day(state.daily_day);
    const auto& pool = daily_pool();
    int32_t count = 0;
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (state.daily_progress[i] >= pool[static_cast<size_t>(active[i])].target) ++count;
    }
    return count;
}

inline bool claim_daily(ChallengesState& state, int32_t slot, ChallengeRewardBundle& out) {
    if (slot < 0 || slot >= kDailySlotCount || !valid_daily_day(state.daily_day)) return false;
    if (state.daily_claimed[slot]) return false;
    const auto active = select_dailies_for_day(state.daily_day);
    const DailyKind kind = active[slot];
    const int32_t target = daily_pool()[static_cast<size_t>(kind)].target;
    if (state.daily_progress[slot] < target) return false;
    state.daily_claimed[slot] = true;
    for (const auto& r : daily_rewards_for(kind, state.stats.max_chapter)) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_daily_bonus(ChallengesState& state, ChallengeRewardBundle& out) {
    if (state.daily_bonus_claimed || completed_daily_count(state) < kDailySlotCount) return false;
    state.daily_bonus_claimed = true;
    for (const auto& r : daily_bonus_rewards()) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_achievement(ChallengesState& state, int32_t index, ChallengeRewardBundle& out) {
    if (index < 0 || index >= kAchievementCount) return false;
    const auto& def = achievement_catalog()[static_cast<size_t>(index)];
    const int32_t claimed = state.ach_claimed[index];
    if (claimed < 0 || claimed >= def.tier_count) return false;
    const auto& tier = def.tiers[claimed];
    if (achievement_stat_value(state, def.kind) < tier.target) return false;
    state.ach_claimed[index] = claimed + 1;
    out.add(tier.r1.item_id, tier.r1.amount);
    out.add(tier.r2.item_id, tier.r2.amount);
    return true;
}

inline bool claim_all_daily(ChallengesState& state, ChallengeRewardBundle& out) {
    bool any = false;
    for (int i = 0; i < kDailySlotCount; ++i) any |= claim_daily(state, i, out);
    any |= claim_daily_bonus(state, out);
    return any;
}

inline bool claim_all_achievements(ChallengesState& state, ChallengeRewardBundle& out) {
    bool any = false;
    for (int i = 0; i < kAchievementCount; ++i) {
        while (claim_achievement(state, i, out)) any = true;
    }
    return any;
}

inline int32_t claimable_daily_count(const ChallengesState& state) {
    if (!valid_daily_day(state.daily_day)) return 0;
    const auto active = select_dailies_for_day(state.daily_day);
    const auto& pool = daily_pool();
    int32_t n = 0;
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (!state.daily_claimed[i] && state.daily_progress[i] >= pool[static_cast<size_t>(active[i])].target) ++n;
    }
    if (!state.daily_bonus_claimed && completed_daily_count(state) >= kDailySlotCount) ++n;
    return n;
}

inline int32_t claimable_achievement_count(const ChallengesState& state) {
    const auto& cat = achievement_catalog();
    int32_t n = 0;
    for (int i = 0; i < kAchievementCount; ++i) {
        const auto& def = cat[static_cast<size_t>(i)];
        const int32_t claimed = state.ach_claimed[i];
        if (claimed >= 0 && claimed < def.tier_count &&
            achievement_stat_value(state, def.kind) >= def.tiers[claimed].target) {
            ++n;
        }
    }
    return n;
}

// ---- Strict persistence JSON (matches BackupStore.java schema) ------------------
inline std::string serialize_challenges_state(const ChallengesState& s) {
    auto bstr = [](bool b) -> const char* { return b ? "true" : "false"; };
    std::string out = "{\"Version\":" + std::to_string(kChallengesStateVersion) +
                      ",\"DailyDay\":" + std::to_string(s.daily_day) +
                      ",\"DailyBonusClaimed\":" + bstr(s.daily_bonus_claimed) +
                      ",\"DailyProgress\":[" + std::to_string(s.daily_progress[0]) + "," +
                      std::to_string(s.daily_progress[1]) + "," + std::to_string(s.daily_progress[2]) +
                      "],\"DailyClaimed\":[" + bstr(s.daily_claimed[0]) + "," +
                      bstr(s.daily_claimed[1]) + "," + bstr(s.daily_claimed[2]) +
                      "],\"Stats\":{\"TotalKills\":" + std::to_string(s.stats.total_kills) +
                      ",\"TotalBosses\":" + std::to_string(s.stats.total_bosses) +
                      ",\"TotalClears\":" + std::to_string(s.stats.total_clears) +
                      ",\"NoReviveClears\":" + std::to_string(s.stats.no_revive_clears) +
                      ",\"LowHitClears\":" + std::to_string(s.stats.low_hit_clears) +
                      ",\"MaxChapter\":" + std::to_string(s.stats.max_chapter) +
                      ",\"ChestsOpened\":" + std::to_string(s.stats.chests_opened) +
                      ",\"EquipUpgrades\":" + std::to_string(s.stats.equip_upgrades) +
                      "},\"AchClaimed\":[";
    for (int i = 0; i < kAchievementCount; ++i) {
        if (i > 0) out += ",";
        out += std::to_string(s.ach_claimed[i]);
    }
    out += "]}\n";
    return out;
}

inline bool parse_challenges_state(const std::string& json, ChallengesState& out) {
    size_t i = 0;
    auto ws = [&]() { while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) ++i; };
    auto take = [&](char c) { ws(); if (i < json.size() && json[i] == c) { ++i; return true; } return false; };
    auto key = [&](const char* name) {
        ws();
        const std::string quoted = std::string("\"") + name + "\"";
        if (json.compare(i, quoted.size(), quoted) != 0) return false;
        i += quoted.size();
        return take(':');
    };
    auto number = [&](int64_t min, int64_t max, int64_t& value) {
        ws();
        const size_t start = i;
        while (i < json.size() && std::isdigit(static_cast<unsigned char>(json[i]))) ++i;
        if (i == start || i - start > 18 || (json[start] == '0' && i - start > 1)) return false;
        value = 0;
        for (size_t k = start; k < i; ++k) value = value * 10 + (json[k] - '0');
        return value >= min && value <= max;
    };
    auto boolean = [&](bool& value) {
        ws();
        if (json.compare(i, 4, "true") == 0) { i += 4; value = true; return true; }
        if (json.compare(i, 5, "false") == 0) { i += 5; value = false; return true; }
        return false;
    };

    ChallengesState parsed;
    int64_t version = 0, day = 0;
    if (!take('{') || !key("Version") || !number(1, 1, version) ||
        !take(',') || !key("DailyDay") || !number(0, 99991231, day) ||
        (day != 0 && !valid_daily_day(static_cast<int32_t>(day))) ||
        !take(',') || !key("DailyBonusClaimed") || !boolean(parsed.daily_bonus_claimed) ||
        !take(',') || !key("DailyProgress") || !take('[')) return false;
    parsed.daily_day = static_cast<int32_t>(day);

    for (int k = 0; k < kDailySlotCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, INT32_MAX, v)) return false;
        parsed.daily_progress[k] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take(',') || !key("DailyClaimed") || !take('[')) return false;
    for (int k = 0; k < kDailySlotCount; ++k) {
        bool b = false;
        if ((k > 0 && !take(',')) || !boolean(b)) return false;
        parsed.daily_claimed[k] = b;
    }
    int64_t max_ch = 0;
    if (!take(']') || !take(',') || !key("Stats") || !take('{') ||
        !key("TotalKills") || !number(0, INT64_MAX / 10, parsed.stats.total_kills) ||
        !take(',') || !key("TotalBosses") || !number(0, INT64_MAX / 10, parsed.stats.total_bosses) ||
        !take(',') || !key("TotalClears") || !number(0, INT64_MAX / 10, parsed.stats.total_clears) ||
        !take(',') || !key("NoReviveClears") || !number(0, INT64_MAX / 10, parsed.stats.no_revive_clears) ||
        !take(',') || !key("LowHitClears") || !number(0, INT64_MAX / 10, parsed.stats.low_hit_clears) ||
        !take(',') || !key("MaxChapter") || !number(1, 1000, max_ch) ||
        !take(',') || !key("ChestsOpened") || !number(0, INT64_MAX / 10, parsed.stats.chests_opened) ||
        !take(',') || !key("EquipUpgrades") || !number(0, INT64_MAX / 10, parsed.stats.equip_upgrades) ||
        !take('}') || !take(',') || !key("AchClaimed") || !take('[')) return false;
    parsed.stats.max_chapter = static_cast<int32_t>(max_ch);

    const auto& cat = achievement_catalog();
    for (int k = 0; k < kAchievementCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, cat[static_cast<size_t>(k)].tier_count, v)) return false;
        parsed.ach_claimed[k] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take('}')) return false;
    ws();
    if (i != json.size()) return false;
    out = parsed;
    return true;
}

// ---- UI payload builder for window.KinjaUI.setState(...) ------------------------
struct ChallengeUiContext {
    const char* lang = "pt";
    std::string reset_in = "00h 00m";
    int64_t gold = 0;
    int64_t gems = 0;
    int64_t crystals = 0;
    int64_t keys = 0;
};

inline const char* reward_ui_type(int32_t item_id) {
    switch (item_id) {
        case 101: return "gold";
        case 102: return "gem";
        case 40001: return "crystal";
        case 1002: return "key";
        case 20001:
        case 20002:
        case 20003:
        case 20004:
        case 20005:
        case 20006: return "book";
        default: return "item";
    }
}

inline std::string serialize_ui_rewards(const std::vector<ChallengeRewardEntry>& list) {
    std::string out = "[";
    bool first = true;
    for (const auto& r : list) {
        if (r.item_id == 0 || r.amount <= 0) continue;
        if (!first) out += ",";
        out += "{\"type\":\"" + std::string(reward_ui_type(r.item_id)) + "\",\"amount\":" + std::to_string(r.amount) + "}";
        first = false;
    }
    return out + "]";
}

inline std::string build_challenges_ui_json(const ChallengesState& state, const ChallengeUiContext& ctx) {
    auto bstr = [](bool b) -> const char* { return b ? "true" : "false"; };
    const char* lang = (ctx.lang && ctx.lang[0]) ? ctx.lang : "pt";
    const auto active = valid_daily_day(state.daily_day)
        ? select_dailies_for_day(state.daily_day)
        : std::array<DailyKind, kDailySlotCount>{DailyKind::Kills, DailyKind::NoReviveClear, DailyKind::OpenChest};
    const auto& pool = daily_pool();
    const auto& cat = achievement_catalog();

    std::string out = "{\"lang\":\"" + std::string(lang) + "\",\"resetIn\":\"" + ctx.reset_in +
        "\",\"wallet\":{\"gold\":" + std::to_string(ctx.gold) +
        ",\"gem\":" + std::to_string(ctx.gems) +
        ",\"crystal\":" + std::to_string(ctx.crystals) +
        ",\"key\":" + std::to_string(ctx.keys) +
        "},\"dailyBonus\":{\"claimed\":" + bstr(state.daily_bonus_claimed) +
        ",\"rewards\":" + serialize_ui_rewards(daily_bonus_rewards()) +
        "},\"dailies\":[";
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (i > 0) out += ",";
        const auto& def = pool[static_cast<size_t>(active[i])];
        out += "{\"slot\":" + std::to_string(i) +
               ",\"id\":\"" + def.id + "\",\"icon\":\"" + def.icon +
               "\",\"title\":{\"pt\":\"" + def.title_pt + "\",\"en\":\"" + def.title_en +
               "\"},\"desc\":{\"pt\":\"" + def.desc_pt + "\",\"en\":\"" + def.desc_en +
               "\"},\"progress\":" + std::to_string(state.daily_progress[i]) +
               ",\"target\":" + std::to_string(def.target) +
               ",\"claimed\":" + bstr(state.daily_claimed[i]) +
               ",\"rewards\":" + serialize_ui_rewards(daily_rewards_for(def.kind, state.stats.max_chapter)) + "}";
    }
    out += "],\"achievements\":[";
    for (int i = 0; i < kAchievementCount; ++i) {
        if (i > 0) out += ",";
        const auto& def = cat[static_cast<size_t>(i)];
        out += "{\"index\":" + std::to_string(i) +
               ",\"id\":\"" + def.id + "\",\"category\":\"" + def.category +
               "\",\"icon\":\"" + def.icon +
               "\",\"title\":{\"pt\":\"" + def.title_pt + "\",\"en\":\"" + def.title_en +
               "\"},\"desc\":{\"pt\":\"" + def.desc_pt + "\",\"en\":\"" + def.desc_en +
               "\"},\"value\":" + std::to_string(achievement_stat_value(state, def.kind)) +
               ",\"claimedTier\":" + std::to_string(state.ach_claimed[i]) + ",\"tiers\":[";
        for (int t = 0; t < def.tier_count; ++t) {
            if (t > 0) out += ",";
            std::vector<ChallengeRewardEntry> rlist;
            if (def.tiers[t].r1.item_id != 0) rlist.push_back(def.tiers[t].r1);
            if (def.tiers[t].r2.item_id != 0) rlist.push_back(def.tiers[t].r2);
            out += "{\"target\":" + std::to_string(def.tiers[t].target) +
                   ",\"rewards\":" + serialize_ui_rewards(rlist) + "}";
        }
        out += "]}";
    }
    out += "]}";
    return out;
}

} // namespace kinja
