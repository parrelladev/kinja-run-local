#pragma once
// Idempotent reward ledger (offline_save/reward_ledger.json, exported in the
// .kinjabak by BackupStore). Pure: no IL2CPP or Android dependency.
//
// Format (strict, fixed key order, written only by serialize_reward_ledger):
//   {"Version":1,"Paid":["level_up:1",...],"VictoryCrystalCounter":0,
//    "DefeatPaidCount":0,"DefeatPaidDay":0}
// A missing file is a save from before the ledger (v155 and earlier): it starts
// empty. The bridge writes the ledger BEFORE the reward, so an interruption can
// lose a reward but never pay it twice.
//
// Rules kept here so they run in host tests:
// - P1 (Build 4): AccountLevelCfg row L is paid when the account COMPLETES level L
//   (moves from L to L+1), decided by the user. Row 200 (the cap) is never paid.
// - P5a (Build 5): one blue crystal 40001 every 3 eligible victories; a victory is
//   eligible when the played chapter >= max(1, max unlocked chapter - 5).
// DefeatPaidCount/DefeatPaidDay are reserved for P6, which stays blocked.
#include <cctype>
#include <climits>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace kinja {

constexpr int kRewardLedgerVersion = 1;
constexpr int kRewardLedgerMaxKeys = 4096;

struct RewardLedger {
    std::set<std::string> paid;
    int32_t victory_crystal_counter = 0;
    int32_t defeat_paid_count = 0;
    int64_t defeat_paid_day = 0;
};

inline std::string level_up_key(int level) { return "level_up:" + std::to_string(level); }

// Accepted keys: "level_up:<n>" and "first_clear:<n>", n in 1..2147483647.
inline bool valid_reward_key(const std::string& key) {
    size_t colon = key.find(':');
    if (colon == std::string::npos) return false;
    const std::string kind = key.substr(0, colon), number = key.substr(colon + 1);
    if (kind != "level_up" && kind != "first_clear") return false;
    if (number.empty() || number.size() > 10 || number[0] == '0') return false;
    int64_t value = 0;
    for (char c : number) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        value = value * 10 + (c - '0');
    }
    return value >= 1 && value <= INT32_MAX;
}

inline bool parse_reward_ledger(const std::string& json, RewardLedger& out) {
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
    auto number = [&](int64_t max, int64_t& value) {
        ws();
        const size_t start = i;
        while (i < json.size() && std::isdigit(static_cast<unsigned char>(json[i]))) ++i;
        if (i == start || i - start > 18 || (json[start] == '0' && i - start > 1)) return false;
        value = 0;
        for (size_t k = start; k < i; ++k) value = value * 10 + (json[k] - '0');
        return value <= max;
    };
    auto text = [&](std::string& value) {
        ws();
        if (i >= json.size() || json[i] != '"') return false;
        const size_t end = json.find('"', i + 1);
        if (end == std::string::npos) return false;
        value = json.substr(i + 1, end - i - 1);
        i = end + 1;
        return true;
    };
    RewardLedger parsed;
    int64_t version = 0, counter = 0, defeats = 0, day = 0;
    if (!take('{') || !key("Version") || !number(1000, version) || version != kRewardLedgerVersion ||
        !take(',') || !key("Paid") || !take('[')) return false;
    if (!take(']')) {
        do {
            std::string entry;
            if (!text(entry) || !valid_reward_key(entry) || !parsed.paid.insert(entry).second ||
                parsed.paid.size() > static_cast<size_t>(kRewardLedgerMaxKeys)) return false;
        } while (take(','));
        if (!take(']')) return false;
    }
    if (!take(',') || !key("VictoryCrystalCounter") || !number(1000, counter) ||
        !take(',') || !key("DefeatPaidCount") || !number(1000, defeats) ||
        !take(',') || !key("DefeatPaidDay") || !number(INT64_MAX / 10, day) || !take('}')) return false;
    ws();
    if (i != json.size()) return false;
    parsed.victory_crystal_counter = static_cast<int32_t>(counter);
    parsed.defeat_paid_count = static_cast<int32_t>(defeats);
    parsed.defeat_paid_day = day;
    out = parsed;
    return true;
}

inline std::string serialize_reward_ledger(const RewardLedger& ledger) {
    std::string out = "{\"Version\":" + std::to_string(kRewardLedgerVersion) + ",\"Paid\":[";
    bool first = true;
    for (const auto& key : ledger.paid) {
        out += (first ? "\"" : ",\"") + key + "\"";
        first = false;
    }
    return out + "],\"VictoryCrystalCounter\":" + std::to_string(ledger.victory_crystal_counter) +
           ",\"DefeatPaidCount\":" + std::to_string(ledger.defeat_paid_count) +
           ",\"DefeatPaidDay\":" + std::to_string(ledger.defeat_paid_day) + "}\n";
}

// ---- P1: AccountLevelCfg rewards ------------------------------------------------
// Every talent opens by account level 100, and the original rows give only gems after it: levels 101 to 200 also give
// Hero Manuals (user decision, 31/12/2026).
constexpr int kLevelManuals = 5000;
constexpr int level_manuals(int completed_level) { return completed_level > 100 ? kLevelManuals : 0; }

struct LevelReward { int level = 0; int gold = 0; int gems = 0; };

struct LevelRewardPlan {
    int gold = 0;
    int gems = 0;
    int manuals = 0;
    std::vector<std::string> keys;  // every completed, unpaid row (also rows with nothing to pay)
};

// Rows of every level the account has completed (level < current_level) that are
// not in the ledger. `rows` must hold one entry per level 1..current_level-1.
inline bool plan_level_rewards(int current_level, const std::vector<LevelReward>& rows,
                               const RewardLedger& ledger, LevelRewardPlan& out) {
    LevelRewardPlan plan;
    if (current_level < 1) return false;
    for (int level = 1; level < current_level; ++level) {
        const LevelReward* row = nullptr;
        for (const auto& candidate : rows) if (candidate.level == level) row = &candidate;
        if (!row || row->gold < 0 || row->gems < 0) return false;
        const std::string key = level_up_key(level);
        if (ledger.paid.count(key)) continue;
        if (plan.gold > INT32_MAX - row->gold || plan.gems > INT32_MAX - row->gems) return false;
        plan.gold += row->gold;
        plan.gems += row->gems;
        plan.manuals += level_manuals(level);
        plan.keys.push_back(key);
    }
    out = plan;
    return true;
}

// ---- P5a: blue crystals ----------------------------------------------------------
constexpr int32_t kCrystalEveryNVictories = 3;
constexpr int32_t kCrystalWindowK = 5;
constexpr int32_t kBlueCrystalItemId = 40001;

// Both arguments in CHAPTER space (Chapter = region - 1). max_chapter is the
// highest unlocked chapter BEFORE this victory advances it. Returns true when
// this victory completes a group of N and earns one crystal; counter is updated
// only for an eligible victory.
inline bool crystal_victory_step(int32_t active_chapter, int32_t max_chapter, int32_t& counter) {
    if (active_chapter < 1 || max_chapter < 1) return false;
    const int32_t min_eligible = max_chapter - kCrystalWindowK > 1 ? max_chapter - kCrystalWindowK : 1;
    if (active_chapter < min_eligible) return false;
    if (counter < 0) counter = 0;
    counter += 1;
    if (counter < kCrystalEveryNVictories) return false;
    counter -= kCrystalEveryNVictories;
    return true;
}

}  // namespace kinja
