#pragma once
// Pure C++ offline state, 3-star condition evaluator, rewards, and JSON codecs for
// Phase 2 Activity modes (v2.6.0):
//   - Small Secret / Reino Secreto (SecretType == 1, SecretId 101..130, 30 stages, 3-star chests)
//   - Big Secret / Grande Reino Secreto (SecretType == 2, SecretId 201..220, 20 tiers, daily buffs)
// No Android / IL2CPP dependencies so host tests can verify every invariant directly.

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <sstream>
#include <string>

namespace kinja {

inline constexpr int32_t kSecretStateVersion = 1;
inline constexpr int32_t kSmallSecretFirstId = 101;
inline constexpr int32_t kSmallSecretCount = 30;
inline constexpr int32_t kBigSecretFirstId = 201;
inline constexpr int32_t kBigSecretCount = 20;

// Big Secret daily player & monster buff pools from SecretCfgCfgData.json (1.9.1).
inline constexpr std::array<int32_t, 13> kBigSecretPlayerBuffPool = {
    661001, 661002, 661003, 661004, 661005, 661006, 661007,
    661008, 661009, 661010, 661011, 651006, 651007
};
inline constexpr std::array<int32_t, 12> kBigSecretMonsterBuffPool = {
    651001, 651002, 651003, 651004, 651005, 651006,
    651007, 651008, 651009, 651010, 651011, 651012
};

struct SecretStageProgress {
    uint8_t stars_mask = 0;    // Bits 0..2: Receivable (earned stars 0..2)
    uint8_t claimed_mask = 0;  // Bits 0..2: Received (claimed chests 0..2)
};

struct SecretState {
    int32_t version = kSecretStateVersion;
    int32_t day = 0;
    std::array<SecretStageProgress, kSmallSecretCount> small{};
    int32_t big_secret_id = kBigSecretFirstId;
    int32_t big_max_stage = 0;
    int32_t big_daily_buff = 661001;
    int32_t big_daily_monster_buff = 651001;
};

inline bool valid_secret_day(int32_t yyyymmdd) {
    const int32_t y = yyyymmdd / 10000;
    const int32_t m = (yyyymmdd / 100) % 100;
    const int32_t d = yyyymmdd % 100;
    return y >= 2020 && y <= 2099 && m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

inline int32_t small_secret_index(int32_t secret_id) {
    const int32_t idx = secret_id - kSmallSecretFirstId;
    return (idx >= 0 && idx < kSmallSecretCount) ? idx : -1;
}

// Big Secret tier unlock ChapterRegionId in SecretCfgCfgData.json: 201->6, 202->11, ..., 220->101.
inline int32_t big_secret_unlock_region(int32_t big_secret_id) {
    const int32_t idx = std::max<int32_t>(0, std::min<int32_t>(kBigSecretCount - 1, big_secret_id - kBigSecretFirstId));
    return 6 + idx * 5;
}

inline int32_t highest_unlocked_big_secret_id(int32_t max_region) {
    int32_t best = kBigSecretFirstId;
    for (int32_t i = 0; i < kBigSecretCount; ++i) {
        const int32_t id = kBigSecretFirstId + i;
        if (max_region >= big_secret_unlock_region(id)) best = id;
    }
    return best;
}

inline bool ensure_secret_day(SecretState& s, int32_t today, int32_t max_region) {
    bool changed = false;
    const int32_t unlocked_big = highest_unlocked_big_secret_id(max_region);
    if (s.big_secret_id < kBigSecretFirstId || s.big_secret_id >= kBigSecretFirstId + kBigSecretCount) {
        s.big_secret_id = unlocked_big;
        changed = true;
    } else if (unlocked_big > s.big_secret_id) {
        s.big_secret_id = unlocked_big;
        s.big_max_stage = 0;
        changed = true;
    }
    if (valid_secret_day(today) && s.day != today) {
        s.day = today;
        uint32_t h = static_cast<uint32_t>(today) * 2654435761u;
        h ^= h >> 16;
        s.big_daily_buff = kBigSecretPlayerBuffPool[h % kBigSecretPlayerBuffPool.size()];
        h = (h * 2246822519u) ^ (h >> 13);
        s.big_daily_monster_buff = kBigSecretMonsterBuffPool[h % kBigSecretMonsterBuffPool.size()];
        changed = true;
    }
    return changed;
}

// Evaluates one SecretConditionCfg condition (1.9.1 table: 19 rows across 7 ConditionTypes).
// Parameters match ET.FightHelper.EndSecret(stage, damageCount, killBossTime, damageCountInBossTime,
// runHarmTimes, dropCount) plus elapsed cost_time_sec and stage pass flag.
inline bool evaluate_secret_condition(int32_t cond_type, int32_t cond_param, bool passed,
                                      int32_t damage_count, int64_t kill_boss_time_sec,
                                      int32_t boss_damage_count, int32_t run_harm_times,
                                      int32_t drop_count, int64_t cost_time_sec) {
    if (!passed) return false;
    switch (cond_type) {
        case 1: return true;                                             // Clear stage
        case 2: return cost_time_sec <= static_cast<int64_t>(cond_param) * 60;  // Clear in N min
        case 3: return damage_count <= cond_param;                       // Total damage hits <= N
        case 4: return kill_boss_time_sec <= static_cast<int64_t>(cond_param);  // Kill boss in N sec
        case 5: return boss_damage_count <= cond_param;                  // Boss fight hits <= N
        case 6: return run_harm_times <= cond_param;                     // Run/parkour hits <= N
        case 7: return drop_count <= cond_param;                         // Fall off <= N times
        default: return false;
    }
}

inline bool can_claim_secret_chest(const SecretState& s, int32_t secret_id, int32_t chest_number) {
    const int32_t idx = small_secret_index(secret_id);
    if (idx < 0 || chest_number < 0 || chest_number > 2) return false;
    const uint8_t bit = static_cast<uint8_t>(1u << chest_number);
    const auto& prog = s.small[static_cast<size_t>(idx)];
    return (prog.stars_mask & bit) != 0 && (prog.claimed_mask & bit) == 0;
}

struct SecretKillReward {
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    int32_t item_id = 0;
    int32_t item_count = 0;
};

inline SecretKillReward small_secret_kill_reward(int32_t secret_id, int32_t kill_index, bool is_boss, bool is_elite) {
    const int32_t tier = std::max<int32_t>(1, secret_id - kSmallSecretFirstId + 1);
    const int32_t mult = is_boss ? 12 : (is_elite ? 3 : 1);
    SecretKillReward r;
    r.gold = (70 + tier * 20) * mult;
    r.exp = (18 + tier * 6) * mult;
    if (is_boss) {
        r.item_id = 20001 + (tier % 6);
        r.item_count = 2 + (tier >= 15 ? 1 : 0);
    } else if (is_elite || ((kill_index + 1) % 15 == 0)) {
        r.item_id = 20001 + ((kill_index + tier) % 6);
        r.item_count = 1;
    }
    return r;
}

inline SecretKillReward big_secret_kill_reward(int32_t big_secret_id, int32_t kill_index, bool is_boss, bool is_elite) {
    const int32_t tier = std::max<int32_t>(1, big_secret_id - kBigSecretFirstId + 1);
    const int32_t mult = is_boss ? 15 : (is_elite ? 4 : 1);
    SecretKillReward r;
    r.gold = (90 + tier * 30) * mult;
    r.exp = (22 + tier * 8) * mult;
    r.gems = is_boss ? (5 + tier / 4) : 0;
    if (is_boss) {
        r.item_id = 20001 + ((kill_index + tier) % 6);
        r.item_count = 2 + (tier >= 10 ? 1 : 0);
    } else if (is_elite || ((kill_index + 1) % 12 == 0)) {
        r.item_id = 20001 + ((kill_index + tier) % 6);
        r.item_count = 1;
    }
    return r;
}

inline std::string serialize_single_secret_info_json(const SecretState& s, int32_t secret_id) {
    const int32_t idx = small_secret_index(secret_id);
    const SecretStageProgress prog = idx >= 0 ? s.small[static_cast<size_t>(idx)] : SecretStageProgress{};
    std::ostringstream o;
    o << "{\"SecretId\":" << secret_id << ",\"SecretChest\":[";
    for (int c = 0; c < 3; ++c) {
        if (c) o << ",";
        const uint8_t bit = static_cast<uint8_t>(1u << c);
        const bool rec = (prog.stars_mask & bit) != 0;
        const bool rcv = (prog.claimed_mask & bit) != 0;
        o << "{\"ChestNumber\":" << c
          << ",\"Receivable\":" << (rec ? "true" : "false")
          << ",\"Received\":" << (rcv ? "true" : "false") << "}";
    }
    o << "]}";
    return o.str();
}

// ET.G2C_SecretData JSON (fed to ET.G2C_SecretDataHandler.Run).
inline std::string serialize_secret_data_json(const SecretState& s) {
    std::ostringstream o;
    o << "{\"Secrets\":[";
    for (int32_t i = 0; i < kSmallSecretCount; ++i) {
        if (i) o << ",";
        o << serialize_single_secret_info_json(s, kSmallSecretFirstId + i);
    }
    o << "]}";
    return o.str();
}

// ET.G2C_SecretUpdate JSON (fed to ET.G2C_SecretUpdateHandler.Run).
inline std::string serialize_secret_update_json(const SecretState& s, int32_t secret_id) {
    return std::string("{\"Secret\":") + serialize_single_secret_info_json(s, secret_id) + "}";
}

// ET.G2C_BigSecretData JSON (fed to ET.G2C_BigSecretDataHandler.Run).
inline std::string serialize_big_secret_data_json(const SecretState& s) {
    std::ostringstream o;
    o << "{\"CurrentBigSecretId\":" << s.big_secret_id
      << ",\"CurrentBigSecretStage\":" << s.big_max_stage
      << ",\"CurrentBigSecretRank\":1,\"BigSecretBuffData\":[";
    for (int32_t i = 0; i < kBigSecretCount; ++i) {
        if (i) o << ",";
        o << "{\"BigSecretId\":" << (kBigSecretFirstId + i)
          << ",\"DailyBuff\":" << s.big_daily_buff
          << ",\"DailyMonsterBuff\":" << s.big_daily_monster_buff << "}";
    }
    o << "]}";
    return o.str();
}

// Strict persistence JSON for offline_save/secret_state.json (matches BackupStore.java).
inline std::string serialize_secret_state(const SecretState& s) {
    std::ostringstream o;
    o << "{\"Version\":" << kSecretStateVersion
      << ",\"Day\":" << s.day
      << ",\"BigSecretId\":" << s.big_secret_id
      << ",\"BigMaxStage\":" << s.big_max_stage
      << ",\"BigDailyBuff\":" << s.big_daily_buff
      << ",\"BigDailyMonsterBuff\":" << s.big_daily_monster_buff
      << ",\"SmallStars\":[";
    for (int i = 0; i < kSmallSecretCount; ++i) {
        if (i) o << ",";
        o << static_cast<int>(s.small[static_cast<size_t>(i)].stars_mask & 0x7u);
    }
    o << "],\"SmallClaimed\":[";
    for (int i = 0; i < kSmallSecretCount; ++i) {
        if (i) o << ",";
        o << static_cast<int>(s.small[static_cast<size_t>(i)].claimed_mask & 0x7u);
    }
    o << "]}\n";
    return o.str();
}

inline bool parse_secret_state(const std::string& json, SecretState& out) {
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

    SecretState p;
    int64_t ver = 0, day = 0, bid = 0, bms = 0, bdb = 0, bdmb = 0;
    if (!take('{') || !key("Version") || !number(1, 1, ver) ||
        !take(',') || !key("Day") || !number(0, 20991231, day) || (day != 0 && !valid_secret_day(static_cast<int32_t>(day))) ||
        !take(',') || !key("BigSecretId") || !number(kBigSecretFirstId, kBigSecretFirstId + kBigSecretCount - 1, bid) ||
        !take(',') || !key("BigMaxStage") || !number(0, 1000, bms) ||
        !take(',') || !key("BigDailyBuff") || !number(0, 9999999, bdb) ||
        !take(',') || !key("BigDailyMonsterBuff") || !number(0, 9999999, bdmb) ||
        !take(',') || !key("SmallStars") || !take('[')) return false;
    for (int k = 0; k < kSmallSecretCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, 7, v)) return false;
        p.small[static_cast<size_t>(k)].stars_mask = static_cast<uint8_t>(v);
    }
    if (!take(']') || !take(',') || !key("SmallClaimed") || !take('[')) return false;
    for (int k = 0; k < kSmallSecretCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, 7, v)) return false;
        p.small[static_cast<size_t>(k)].claimed_mask = static_cast<uint8_t>(v);
    }
    if (!take(']') || !take('}')) return false;
    ws();
    if (i != json.size()) return false;

    p.version = static_cast<int32_t>(ver);
    p.day = static_cast<int32_t>(day);
    p.big_secret_id = static_cast<int32_t>(bid);
    p.big_max_stage = static_cast<int32_t>(bms);
    p.big_daily_buff = static_cast<int32_t>(bdb);
    p.big_daily_monster_buff = static_cast<int32_t>(bdmb);
    out = p;
    return true;
}

}  // namespace kinja
