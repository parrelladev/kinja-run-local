#pragma once
// Pure offline state, daily rollover, buff selection, and reward rules for Phase 1
// Activity modes (Endless Boss 2001, Fugu/Globefish 1002, Daily Challenge 3001).
// Zero Android/IL2CPP dependencies; host-testable in tests/activity_modes_test.cpp.

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace kinja {

constexpr int32_t kActivityStateVersion = 1;
constexpr int32_t kActivityIdFugu = 1002;
constexpr int32_t kActivityIdEndlessBoss = 2001;
constexpr int32_t kActivityIdDailyChallenge = 3001;

constexpr int32_t kFuguMaxDailyTimes = 2;
constexpr int32_t kEndlessBossMaxDailyTimes = 2;
constexpr int32_t kDailyChallengeFreeTimes = 2;
constexpr int32_t kDailyChallengeMaxTimes = 3;
constexpr int32_t kDailyChallengeBuyGemCost = 100;

constexpr std::array<int32_t, 3> kDailyChallengeProgressThresholds = {2, 5, 11};

struct ActivityState {
    int32_t day = 0;               // YYYYMMDD local date
    int32_t fugu_times = 0;        // 1002 attempts used today
    int32_t fugu_level = 1;
    int32_t boss_times = 0;        // 2001 attempts used today
    int32_t boss_level = 1;
    int32_t daily_times = 0;       // 3001 attempts used today (0..3)
    int32_t daily_select_hard = 0; // 0=unselected, 1=Normal, 2=Hard, 3=Nightmare
    int32_t daily_region_id = 2;   // RegionId for today's Daily Challenge
    int32_t daily_stage = 0;       // Highest stage cleared today
    std::array<int32_t, 4> daily_buffs = {661007, 651006, 651002, 651001};
    std::array<int32_t, 3> daily_chest_status = {0, 0, 0}; // 0=unclaimed, 1=claimed
};

inline bool valid_activity_day(int32_t day) {
    if (day < 20000101 || day > 20991231) return false;
    const int32_t m = (day / 100) % 100;
    const int32_t d = day % 100;
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

// DailyChallengeBuffCfg (1.9.1, 19 rows across 4 groups, respecting exclude pairs).
inline std::array<int32_t, 4> roll_daily_challenge_buffs(int32_t day) {
    struct Group1Entry { int32_t buff; int32_t exclude; };
    static constexpr Group1Entry kGroup1[] = {
        {661002, 651002}, {661003, 651003}, {661004, 651004}, {661005, 651005},
        {661007, 0},      {661008, 0},      {661009, 0},      {661011, 0},
        {661001, 651006}
    };
    static constexpr int32_t kGroup2[] = {651006, 651007};
    static constexpr int32_t kGroup3[] = {651002, 651003, 651004, 651005};
    static constexpr int32_t kGroup4[] = {651001, 651009, 651010, 651012};

    auto mix = [](uint64_t x) -> uint64_t {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    };
    const uint64_t seed = static_cast<uint64_t>(day > 0 ? day : 20260101);
    const auto& g1 = kGroup1[mix(seed + 1) % (sizeof(kGroup1) / sizeof(kGroup1[0]))];

    auto pick_excluding = [&](const int32_t* arr, size_t n, uint64_t h, int32_t excl) -> int32_t {
        std::vector<int32_t> pool;
        pool.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            if (arr[i] != excl) pool.push_back(arr[i]);
        }
        if (pool.empty()) return arr[0];
        return pool[h % pool.size()];
    };

    return {
        g1.buff,
        pick_excluding(kGroup2, sizeof(kGroup2) / sizeof(kGroup2[0]), mix(seed + 2), g1.exclude),
        pick_excluding(kGroup3, sizeof(kGroup3) / sizeof(kGroup3[0]), mix(seed + 3), g1.exclude),
        pick_excluding(kGroup4, sizeof(kGroup4) / sizeof(kGroup4[0]), mix(seed + 4), g1.exclude)
    };
}

inline int32_t pick_daily_challenge_region(int32_t day, int32_t max_region) {
    // DailyChallengeRewardCfg covers chapters 1..120 (RegionId = chapter + 1 -> 2..121).
    const int32_t hi = std::max<int32_t>(2, std::min<int32_t>(max_region, 121));
    const int32_t lo = std::max<int32_t>(2, hi - 5);
    const uint64_t h = static_cast<uint64_t>(day > 0 ? day : 20260101) * 2654435761ULL;
    return lo + static_cast<int32_t>(h % static_cast<uint64_t>(hi - lo + 1));
}

inline bool ensure_activity_day(ActivityState& s, int32_t today, int32_t max_region) {
    if (!valid_activity_day(today)) return false;
    if (s.day == today) return false;
    s.day = today;
    s.fugu_times = 0;
    s.boss_times = 0;
    s.daily_times = 0;
    s.daily_select_hard = 0;
    s.daily_stage = 0;
    s.daily_chest_status = {0, 0, 0};
    s.daily_buffs = roll_daily_challenge_buffs(today);
    s.daily_region_id = pick_daily_challenge_region(today, max_region);
    return true;
}

// Returns gem cost required to enter activityId (0 = free, 100 = 3rd Daily Challenge attempt,
// -1 = daily limit reached or unknown activity).
inline int32_t activity_entry_gem_cost(const ActivityState& s, int32_t activity_id) {
    if (activity_id == kActivityIdFugu) {
        return s.fugu_times < kFuguMaxDailyTimes ? 0 : -1;
    }
    if (activity_id == kActivityIdEndlessBoss) {
        return s.boss_times < kEndlessBossMaxDailyTimes ? 0 : -1;
    }
    if (activity_id == kActivityIdDailyChallenge) {
        if (s.daily_times < kDailyChallengeFreeTimes) return 0;
        if (s.daily_times < kDailyChallengeMaxTimes) return kDailyChallengeBuyGemCost;
        return -1;
    }
    return -1;
}

inline bool can_claim_daily_box(const ActivityState& s, int32_t box_index) {
    if (box_index < 0 || box_index >= 3) return false;
    if (s.daily_select_hard < 1 || s.daily_select_hard > 3) return false;
    if (s.daily_chest_status[static_cast<size_t>(box_index)] != 0) return false;
    return s.daily_stage >= kDailyChallengeProgressThresholds[static_cast<size_t>(box_index)];
}

// DailyChallengeRewardCfg box rewards (jewel: 30/30/45, 40/40/60, 50/50/75 by difficulty).
inline int32_t daily_challenge_box_gems(int32_t difficulty, int32_t box_index) {
    if (box_index < 0 || box_index >= 3) return 0;
    const int32_t d = std::max<int32_t>(1, std::min<int32_t>(3, difficulty));
    static constexpr int32_t kTable[3][3] = {
        {30, 30, 45},
        {40, 40, 60},
        {50, 50, 75}
    };
    return kTable[d - 1][box_index];
}

struct ActivityKillReward {
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    int32_t item_id = 0;
    int32_t item_count = 0;
};

// Endless Boss (2001): each boss chest drops gold + 1 scroll type (cycles 20001..20006).
inline ActivityKillReward endless_boss_kill_reward(int32_t boss_kill_index, int32_t chapter) {
    const int32_t ch = std::max<int32_t>(1, chapter);
    const int32_t idx = std::max<int32_t>(0, boss_kill_index);
    ActivityKillReward r;
    r.gold = 1500 + ch * 250 + idx * 300;
    r.exp = 80 + ch * 20;
    r.item_id = 20001 + (idx % 6);
    r.item_count = 1 + (ch >= 15 ? 1 : 0) + (idx >= 5 ? 1 : 0);
    return r;
}

// Fugu / Sushi Catch (1002): 30s arcade run where players reach 150-500+ kills.
// Tuned with per-run gold & scroll caps so high-DPS saves don't inflate the economy.
inline int32_t fugu_run_gold_cap(int32_t chapter) {
    const int32_t ch = std::max<int32_t>(1, chapter);
    return 15000 + ch * 1500;
}

inline constexpr int32_t kFuguRunScrollCap = 18;  // Up to 3 of each of the 6 scroll types per run.

inline ActivityKillReward fugu_kill_reward(int32_t kill_index, int32_t chapter, int32_t gold_so_far = 0) {
    const int32_t ch = std::max<int32_t>(1, chapter);
    const int32_t idx = std::max<int32_t>(0, kill_index);
    const int32_t cap = fugu_run_gold_cap(ch);
    const int32_t base_gold = 60 + ch * 4;
    ActivityKillReward r;
    if (gold_so_far < cap) {
        r.gold = std::min<int32_t>(base_gold, cap - gold_so_far);
    }
    const int32_t n = idx + 1;
    if (n % 25 == 0) {
        const int32_t drop_idx = n / 25 - 1;
        if (drop_idx < kFuguRunScrollCap) {
            r.item_id = 20001 + (drop_idx % 6);
            r.item_count = 1;
        }
    }
    return r;
}

// Daily Challenge (3001): per-enemy combat payout scaled by difficulty (1..3) and chapter.
inline ActivityKillReward daily_challenge_kill_reward(int32_t difficulty, int32_t chapter, bool is_boss, bool is_elite) {
    const int32_t d = std::max<int32_t>(1, std::min<int32_t>(3, difficulty));
    const int32_t ch = std::max<int32_t>(1, chapter);
    const int32_t mult = is_boss ? 10 : (is_elite ? 3 : 1);
    ActivityKillReward r;
    r.gold = (60 + ch * 18) * d * mult;
    r.gems = is_boss ? (5 * d) : (is_elite ? d : 0);
    r.exp = (15 + ch * 6) * d * mult;
    return r;
}

// Builds JSON for ET.G2C_FightActivityInfo (fed to ActivityManager.OnGetActivityData).
inline std::string serialize_fight_activity_info_json(const ActivityState& s, int64_t last_refresh_time) {
    std::ostringstream o;
    o << "{\"Info\":["
      << "{\"ActivityId\":" << kActivityIdFugu
      << ",\"ChallengeTimes\":" << s.fugu_times
      << ",\"Level\":" << s.fugu_level
      << ",\"SelectHard\":0,\"Buffs\":[],\"ChestStatus\":[],\"Stage\":0,\"RegionId\":1005},"
      << "{\"ActivityId\":" << kActivityIdEndlessBoss
      << ",\"ChallengeTimes\":" << s.boss_times
      << ",\"Level\":" << s.boss_level
      << ",\"SelectHard\":0,\"Buffs\":[],\"ChestStatus\":[],\"Stage\":0,\"RegionId\":3001},"
      << "{\"ActivityId\":" << kActivityIdDailyChallenge
      << ",\"ChallengeTimes\":" << s.daily_times
      << ",\"Level\":1"
      << ",\"SelectHard\":" << s.daily_select_hard
      << ",\"Buffs\":[" << s.daily_buffs[0] << "," << s.daily_buffs[1] << "," << s.daily_buffs[2] << "," << s.daily_buffs[3] << "]"
      << ",\"ChestStatus\":[" << s.daily_chest_status[0] << "," << s.daily_chest_status[1] << "," << s.daily_chest_status[2] << "]"
      << ",\"Stage\":" << s.daily_stage
      << ",\"RegionId\":" << s.daily_region_id << "}"
      << "],\"LastRefreshTime\":" << last_refresh_time << "}";
    return o.str();
}

// Strict persistence JSON for offline_save/activity_state.json (matches BackupStore.java).
inline std::string serialize_activity_state(const ActivityState& s) {
    std::ostringstream o;
    o << "{\"Version\":" << kActivityStateVersion
      << ",\"Day\":" << s.day
      << ",\"FuguTimes\":" << s.fugu_times
      << ",\"FuguLevel\":" << s.fugu_level
      << ",\"BossTimes\":" << s.boss_times
      << ",\"BossLevel\":" << s.boss_level
      << ",\"DailyTimes\":" << s.daily_times
      << ",\"DailySelectHard\":" << s.daily_select_hard
      << ",\"DailyRegionId\":" << s.daily_region_id
      << ",\"DailyStage\":" << s.daily_stage
      << ",\"DailyBuffs\":[" << s.daily_buffs[0] << "," << s.daily_buffs[1] << "," << s.daily_buffs[2] << "," << s.daily_buffs[3] << "]"
      << ",\"DailyChestStatus\":[" << s.daily_chest_status[0] << "," << s.daily_chest_status[1] << "," << s.daily_chest_status[2] << "]}\n";
    return o.str();
}

inline bool parse_activity_state(const std::string& json, ActivityState& out) {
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

    ActivityState p;
    int64_t ver = 0, day = 0, ft = 0, fl = 0, bt = 0, bl = 0, dt = 0, dsh = 0, dr = 0, ds = 0;
    if (!take('{') || !key("Version") || !number(1, 1, ver) ||
        !take(',') || !key("Day") || !number(0, 20991231, day) || (day != 0 && !valid_activity_day(static_cast<int32_t>(day))) ||
        !take(',') || !key("FuguTimes") || !number(0, 100, ft) ||
        !take(',') || !key("FuguLevel") || !number(1, 1000, fl) ||
        !take(',') || !key("BossTimes") || !number(0, 100, bt) ||
        !take(',') || !key("BossLevel") || !number(1, 1000, bl) ||
        !take(',') || !key("DailyTimes") || !number(0, 100, dt) ||
        !take(',') || !key("DailySelectHard") || !number(0, 3, dsh) ||
        !take(',') || !key("DailyRegionId") || !number(2, 1000, dr) ||
        !take(',') || !key("DailyStage") || !number(0, 1000, ds) ||
        !take(',') || !key("DailyBuffs") || !take('[')) return false;

    for (int k = 0; k < 4; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, 99999999, v)) return false;
        p.daily_buffs[static_cast<size_t>(k)] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take(',') || !key("DailyChestStatus") || !take('[')) return false;
    for (int k = 0; k < 3; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, 1, v)) return false;
        p.daily_chest_status[static_cast<size_t>(k)] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take('}')) return false;
    ws();
    if (i != json.size()) return false;

    p.day = static_cast<int32_t>(day);
    p.fugu_times = static_cast<int32_t>(ft);
    p.fugu_level = static_cast<int32_t>(fl);
    p.boss_times = static_cast<int32_t>(bt);
    p.boss_level = static_cast<int32_t>(bl);
    p.daily_times = static_cast<int32_t>(dt);
    p.daily_select_hard = static_cast<int32_t>(dsh);
    p.daily_region_id = static_cast<int32_t>(dr);
    p.daily_stage = static_cast<int32_t>(ds);
    out = p;
    return true;
}

}  // namespace kinja
