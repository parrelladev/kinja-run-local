#pragma once
// Offline Challenges & Achievements engine (offline_save/challenges_state.json,
// exported in .kinjabak by BackupStore). Pure C++17: no IL2CPP or Android dependency.
//
// Catalog:
// - 39 Daily Challenges (13 combat / 13 skill / 13 progression), 3 picked
//   deterministically per local date (YYYYMMDD), plus a 3/3 Daily Bonus chest.
// - 50 Permanent Achievement families totaling 220 individual tiered milestones
//   across 6 categories: combat, skill, mastery, progress, forge, career.
//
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

#include "pacts.h"  // chapter that opens the Pacts

namespace kinja {

constexpr int kChallengesStateVersion = 1;
constexpr int kDailySlotCount = 3;
constexpr int kDailyPerCategory = 14;
constexpr int kDailyPoolSize = 42;
constexpr int kLegacyChallengeStatCount = 39;
constexpr int kLegacyAchievementCount = 50;
constexpr int kAchievementCount = 54;
constexpr int kWeaponMasteryCount = 8; // EquipIds 1001..1008
constexpr int kHeroMasteryCount = 3;   // HeroIds 1001, 4002, 4003
constexpr int kLowHit3Threshold = 3;
constexpr int kLowHit5Threshold = 5;
constexpr int kSpeedrunSeconds = 180;  // 3 minutes

enum class ChallengeStat : int32_t {
    TotalKills = 0,
    TotalElites = 1,
    TotalBosses = 2,
    TotalClears = 3,
    CurrentWinStreak = 4,
    BestWinStreak = 5,
    BestKillsInRun = 6,
    BestScore = 7,
    BestSingleHit = 8,
    NoReviveClears = 9,
    CurrentNoReviveStreak = 10,
    BestNoReviveStreak = 11,
    NoHitClears = 12,
    LowHit3Clears = 13,
    LowHit5Clears = 14,
    ComebackClears = 15,
    SpeedrunClears = 16,
    BossesReached = 17,
    MaxChapter = 18,
    AccountLevel = 19,
    CommonTalents = 20,
    BlueTalents = 21,
    GroundCoins = 22,
    EquipUpgrades = 23,
    EquipFusions = 24,
    EquipRecycles = 25,
    MaxEquipQuality = 26,
    DivineGearObtained = 27,
    BronzeChestsOpened = 28,
    DiamondChestsOpened = 29,
    WeaponChestsOpened = 30,
    TenDrawsOpened = 31,
    HeroesOwned = 32,
    MaxHeroLevel = 33,
    MaxHeroStar = 34,
    DailiesCompleted = 35,
    DailyBonusesClaimed = 36,
    HangUpClaims = 37,
    ShopDailyClaims = 38,
    PactClears = 39,
    PactMultiClears = 40,
    PactHardcoreClears = 41,
    PactAllClears = 42,
    Count = 43,
};

constexpr int kChallengeStatCount = static_cast<int>(ChallengeStat::Count);

struct ChallengeRewardEntry {
    int32_t item_id = 0; // 101=Gold, 102=Gems, 40001=BlueCrystal, 1002=DivineKey, 20001..20006=Books, 6001=HeroManual
    int32_t amount = 0;
};

struct ChallengeRewardBundle {
    int64_t gold = 0;
    int64_t gems = 0;
    std::vector<std::pair<int32_t, int32_t>> items;

    bool empty() const { return gold == 0 && gems == 0 && items.empty(); }

    void add(int32_t item_id, int32_t amount) {
        if (amount <= 0) return;
        if (item_id == 101) { gold += amount; return; }
        if (item_id == 102) { gems += amount; return; }
        for (auto& kv : items) {
            if (kv.first == item_id) { kv.second += amount; return; }
        }
        items.emplace_back(item_id, amount);
    }
};

struct ChallengesState {
    int32_t daily_day = 0; // YYYYMMDD local date, 0 if uninitialized
    bool daily_bonus_claimed = false;
    std::array<int32_t, kDailySlotCount> daily_progress = {0, 0, 0};
    std::array<bool, kDailySlotCount> daily_claimed = {false, false, false};
    std::array<int64_t, kChallengeStatCount> stats = {};
    std::array<int32_t, kWeaponMasteryCount> weapon_clears = {};
    std::array<int32_t, kHeroMasteryCount> hero_clears = {};
    std::array<int32_t, kAchievementCount> ach_claimed = {};
    int64_t play_time_sec = 0;

    ChallengesState() {
        stats[static_cast<size_t>(ChallengeStat::MaxChapter)] = 1;
        stats[static_cast<size_t>(ChallengeStat::AccountLevel)] = 1;
        stats[static_cast<size_t>(ChallengeStat::HeroesOwned)] = 1;
        stats[static_cast<size_t>(ChallengeStat::MaxHeroLevel)] = 1;
        stats[static_cast<size_t>(ChallengeStat::MaxHeroStar)] = 1;
    }

    int64_t& stat(ChallengeStat s) { return stats[static_cast<size_t>(s)]; }
    int64_t stat(ChallengeStat s) const { return stats[static_cast<size_t>(s)]; }
};

struct CombatChallengeEvent {
    bool won = false;
    bool reached_boss = false;
    int32_t kills = 0;
    int32_t elites_killed = 0;
    int32_t bosses_killed = 0;
    int32_t revives_used = 0;
    int32_t hits_taken = 0;
    int32_t chapter = 1;
    int64_t score = 0;
    int64_t best_single_hit = 0;
    int32_t ground_coins = 0;
    int32_t duration_seconds = 0; // <= 0 means unmeasured
    int32_t weapon_equip_id = 0;  // 1001..1008 if equipped
    int32_t hero_id = 0;          // 1001, 4002, 4003
    uint32_t pacts_mask = 0;      // active Punishment Pacts bitmask (bits 0..4; bit 0 = Hardcore)
};

struct DailyDefinition {
    int32_t id_num;
    const char* id;
    const char* icon;
    const char* title_pt;
    const char* title_en;
    const char* desc_pt;
    const char* desc_en;
    int32_t target;
    int32_t reward_kind; // 0=gold+books, 1=gold+gems, 2=gems+crystal, 3=gold+manual
};

struct AchievementTier {
    int64_t target;
    ChallengeRewardEntry r1;
    ChallengeRewardEntry r2;
};

enum class AchievementSource : int32_t {
    Stat = 0,
    Weapon = 1,
    Hero = 2,
};

struct AchievementDefinition {
    const char* id;
    const char* category; // combat, skill, mastery, progress, forge, career
    const char* icon;
    const char* title_pt;
    const char* title_en;
    const char* desc_pt;
    const char* desc_en;
    AchievementSource source;
    int32_t source_index; // ChallengeStat index, or weapon 0..7, or hero 0..2
    int32_t tier_count;
    AchievementTier tiers[5];
};

inline int32_t weapon_mastery_index(int32_t equip_id) {
    if (equip_id >= 1001 && equip_id <= 1008) return equip_id - 1001;
    return -1;
}

inline int32_t hero_mastery_index(int32_t hero_id) {
    if (hero_id == 1001) return 0;
    if (hero_id == 4002) return 1;
    if (hero_id == 4003) return 2;
    return -1;
}

inline const std::array<DailyDefinition, kDailyPoolSize>& daily_pool() {
    static const std::array<DailyDefinition, kDailyPoolSize> kPool = {{
        // Slot 0: Combat (0..12)
        {0,  "d_kills_100",    "sword",  "Caçador Rápido",      "Quick Hunter",       "Abata 100 inimigos em partidas válidas",    "Defeat 100 enemies in valid runs",            100, 0},
        {1,  "d_kills_200",    "sword",  "Caçador do Dia",      "Daily Hunter",       "Abata 200 inimigos em partidas válidas",    "Defeat 200 enemies in valid runs",            200, 0},
        {2,  "d_kills_350",    "sword",  "Fúria Ninja",         "Ninja Fury",         "Abata 350 inimigos em partidas válidas",    "Defeat 350 enemies in valid runs",            350, 1},
        {3,  "d_elites_5",     "sword",  "Caça-Elites",         "Elite Hunter",       "Abata 5 inimigos de elite",                 "Defeat 5 elite enemies",                      5,   1},
        {4,  "d_elites_12",    "sword",  "Expurgo de Elites",   "Elite Purge",        "Abata 12 inimigos de elite",                "Defeat 12 elite enemies",                     12,  2},
        {5,  "d_boss_1",       "boss",   "Desafio do Chefe",    "Boss Challenge",     "Derrote 1 chefe de capítulo",               "Defeat 1 chapter boss",                       1,   1},
        {6,  "d_boss_2",       "boss",   "Exterminador",        "Boss Slayer",        "Derrote 2 chefes de capítulo",              "Defeat 2 chapter bosses",                     2,   1},
        {7,  "d_boss_3",       "boss",   "Terror dos Chefes",   "Boss Bane",          "Derrote 3 chefes de capítulo",              "Defeat 3 chapter bosses",                     3,   2},
        {8,  "d_clear_1",      "star",   "Vitória Diária",      "Daily Clear",        "Vença 1 capítulo",                          "Clear 1 chapter",                             1,   0},
        {9,  "d_clear_2",      "star",   "Avanço Firme",        "Steady Advance",     "Vença 2 capítulos",                         "Clear 2 chapters",                            2,   1},
        {10, "d_clear_3",      "star",   "Maratona Ninja",      "Ninja Marathon",     "Vença 3 capítulos",                         "Clear 3 chapters",                            3,   2},
        {11, "d_reach_boss_2", "boss",   "Até o Fim",           "All the Way",        "Chegue ao chefe em 2 partidas",             "Reach the boss in 2 runs",                    2,   0},
        {12, "d_score_10k",    "star",   "Alta Pontuação",      "High Score",         "Vença 1 partida com 10.000+ pontos",        "Clear 1 run with 10,000+ score",              1,   1},

        // Slot 1: Skill & Mastery (13..25)
        {13, "d_norevive_1",   "shield", "Sem Queda",           "No Fall",            "Vença 1 capítulo sem usar renascimento",    "Clear 1 chapter without reviving",            1,   2},
        {14, "d_norevive_2",   "shield", "Inabalável",          "Unshakable",         "Vença 2 capítulos sem usar renascimento",   "Clear 2 chapters without reviving",           2,   2},
        {15, "d_lowhit5_1",    "shield", "Reflexos Afiados",    "Sharp Reflexes",     "Vença 1 capítulo levando até 5 golpes",     "Clear 1 chapter taking at most 5 hits",       1,   2},
        {16, "d_lowhit3_1",    "shield", "Esquiva Ninja",       "Ninja Dodge",        "Vença 1 capítulo levando até 3 golpes",     "Clear 1 chapter taking at most 3 hits",       1,   2},
        {17, "d_nohit_1",      "shield", "Corrida Perfeita",    "Flawless Run",       "Vença 1 capítulo sem levar nenhum golpe",   "Clear 1 chapter taking zero hits",            1,   2},
        {18, "d_speed_240",    "sword",  "Passo Veloz",         "Swift Step",         "Vença 1 capítulo em menos de 4 minutos",    "Clear 1 chapter in under 4 minutes",          1,   1},
        {19, "d_speed_180",    "sword",  "Relâmpago",           "Lightning Run",      "Vença 1 capítulo em menos de 3 minutos",    "Clear 1 chapter in under 3 minutes",          1,   2},
        {20, "d_comeback_1",   "shield", "Volta por Cima",      "Comeback",           "Vença 1 capítulo após renascer",            "Clear 1 chapter after reviving",              1,   1},
        {21, "d_streak_2",     "star",   "Embalado",            "On a Roll",          "Vença 2 capítulos seguidos",                "Win 2 chapters in a row",                     1,   2},
        {22, "d_kills_run_80", "sword",  "Limpeza Geral",       "Clean Sweep",        "Abata 80+ inimigos em uma única partida",   "Defeat 80+ enemies in a single run",          1,   1},
        {23, "d_ground_coins", "star",   "Catador de Ouro",     "Coin Collector",     "Colete moedas do chão em 1 vitória",        "Collect ground coins in 1 victory",           1,   0},
        {24, "d_big_hit",      "sword",  "Golpe Certeiro",      "Heavy Strike",       "Acerte um golpe de 5.000+ de dano",         "Land a 5,000+ damage hit",                    1,   1},
        {25, "d_weapon_win",   "sword",  "Treino de Arma",      "Weapon Practice",    "Vença 1 capítulo com arma equipada",        "Clear 1 chapter with a weapon equipped",      1,   0},

        // Slot 2: Progression, Forge & Shop (26..38)
        {26, "d_chest_1",      "star",   "Caçador de Tesouros", "Treasure Seeker",    "Abra 1 baú na Loja",                        "Open 1 chest in the Shop",                    1,   1},
        {27, "d_chest_3",      "star",   "Saques do Dia",       "Daily Loot",         "Abra 3 baús na Loja",                       "Open 3 chests in the Shop",                   3,   1},
        {28, "d_chest_bronze", "star",   "Baú Simples",         "Simple Chest",       "Abra 1 Baú Simples na Loja",                "Open 1 Simple Chest in the Shop",             1,   0},
        {29, "d_chest_rare",   "star",   "Baú Precioso",        "Precious Chest",     "Abra 1 baú de Equipamentos ou de Armas",    "Open 1 Equipment or Weapon chest",              1,   2},
        {30, "d_upgrade_1",    "star",   "Ferreiro",            "Blacksmith",         "Melhore 1 equipamento",                     "Upgrade 1 equipment piece",                   1,   0},
        {31, "d_upgrade_3",    "star",   "Forja Quente",        "Hot Forge",          "Melhore 3 equipamentos",                    "Upgrade 3 equipment pieces",                  3,   0},
        {32, "d_fuse_1",       "star",   "Alquimia de Forja",   "Forge Fusion",       "Faça 1 fusão de equipamento",               "Fuse 1 equipment piece",                      1,   1},
        {33, "d_recycle_1",    "star",   "Reciclador",          "Recycler",           "Recicle 1 equipamento",                     "Recycle 1 equipment piece",                   1,   0},
        {34, "d_talent_1",     "star",   "Treinamento",         "Training",           "Compre 1 talento",                          "Upgrade 1 talent",                            1,   1},
        {35, "d_hangup_1",     "star",   "Colheita",            "Idle Harvest",       "Colete a recompensa de Inatividade",        "Claim HangUp idle rewards",                   1,   3},
        {36, "d_shop_daily",   "star",   "Ouro do Dia",         "Daily Gold",         "Resgate o ouro diário na Loja",             "Claim daily gold in the Shop",                1,   3},
        {37, "d_hero_up",      "star",   "Evolução de Herói",   "Hero Growth",        "Suba nível ou estrela de um herói",         "Level up or star up a hero",                  1,   3},
        {38, "d_forge_any",    "star",   "Oficina Ativa",       "Busy Workshop",      "Melhore, funda ou recicle 2 equipamentos",  "Upgrade, fuse, or recycle 2 pieces",          2,   0},

        // Pacts daily challenges (appended to keep legacy indices 0..38 intact):
        // Slot 0 (39), Slot 1 (40), Slot 2 (41)
        {39, "d_pact_win_1",      "pact", "Pacto Selado",        "Sealed Pact",        "Vença 1 capítulo com pelo menos 1 Pacto ativo", "Clear 1 chapter with at least 1 Pact active",     1, 1},
        {40, "d_pact_multi_1",    "pact", "Aposta Alta",         "High Stakes",        "Vença 1 capítulo com 2+ Pactos ativos",         "Clear 1 chapter with 2+ Pacts active",            1, 2},
        {41, "d_pact_hardcore_1", "pact", "Sem Segunda Chance",  "No Second Chance",   "Vença 1 capítulo com o Pacto Hardcore ativo",   "Clear 1 chapter with the Hardcore Pact active",   1, 2},
    }};
    return kPool;
}

#define KINJA_ACH_STAT(id, cat, icon, tpt, ten, dpt, den, st, cnt, ...) \
    {id, cat, icon, tpt, ten, dpt, den, AchievementSource::Stat, static_cast<int32_t>(ChallengeStat::st), cnt, {__VA_ARGS__}}
#define KINJA_ACH_WPN(id, tpt, ten, dpt, den, idx) \
    {id, "mastery", "sword", tpt, ten, dpt, den, AchievementSource::Weapon, idx, 4, { \
        {1,  {102, 80},   {20001, 5}}, \
        {5,  {102, 160},  {40001, 2}}, \
        {15, {40001, 4},  {1002, 1}},  \
        {30, {40001, 8},  {1002, 2}},  \
        {0,  {0, 0},      {0, 0}}}}
#define KINJA_ACH_HERO(id, tpt, ten, dpt, den, idx) \
    {id, "mastery", "star", tpt, ten, dpt, den, AchievementSource::Hero, idx, 4, { \
        {1,  {6001, 500},  {102, 80}},  \
        {5,  {6001, 1500}, {40001, 2}}, \
        {15, {40001, 4},   {1002, 1}},  \
        {40, {40001, 8},   {1002, 2}},  \
        {0,  {0, 0},       {0, 0}}}}

inline const std::array<AchievementDefinition, kAchievementCount>& achievement_catalog() {
    static const std::array<AchievementDefinition, kAchievementCount> kCatalog = {{
        // ---- 1. Combat (8 families, 40 tiers) ----
        KINJA_ACH_STAT("a_kills", "combat", "sword", "Lenda da Lâmina", "Blade Legend",
            "Inimigos abatidos no total", "Total enemies defeated", TotalKills, 5,
            {250, {102, 80}, {0, 0}}, {1500, {102, 160}, {40001, 2}}, {5000, {40001, 4}, {1002, 1}},
            {15000, {40001, 7}, {1002, 2}}, {50000, {40001, 12}, {1002, 5}}),
        KINJA_ACH_STAT("a_elites", "combat", "sword", "Caçador de Elites", "Elite Slayer",
            "Inimigos de elite abatidos", "Elite enemies defeated", TotalElites, 5,
            {25, {102, 80}, {0, 0}}, {120, {102, 160}, {40001, 1}}, {400, {40001, 3}, {1002, 1}},
            {1000, {40001, 6}, {1002, 2}}, {2500, {40001, 10}, {1002, 4}}),
        KINJA_ACH_STAT("a_bosses", "combat", "boss", "Algoz de Chefes", "Boss Executioner",
            "Chefes derrotados no total", "Total bosses defeated", TotalBosses, 5,
            {5, {102, 100}, {0, 0}}, {20, {102, 200}, {40001, 2}}, {60, {40001, 4}, {1002, 1}},
            {150, {40001, 8}, {1002, 2}}, {300, {40001, 14}, {1002, 4}}),
        KINJA_ACH_STAT("a_clears", "combat", "star", "Veterano de Guerra", "War Veteran",
            "Capítulos vencidos no total", "Total chapters cleared", TotalClears, 5,
            {1, {102, 60}, {0, 0}}, {10, {102, 140}, {40001, 1}}, {35, {40001, 3}, {1002, 1}},
            {100, {40001, 6}, {1002, 2}}, {250, {40001, 12}, {1002, 4}}),
        KINJA_ACH_STAT("a_streak", "combat", "sword", "Imparável", "Unstoppable",
            "Maior sequência de vitórias seguidas", "Best consecutive win streak", BestWinStreak, 5,
            {3, {102, 80}, {0, 0}}, {5, {102, 150}, {40001, 1}}, {10, {40001, 3}, {1002, 1}},
            {20, {40001, 6}, {1002, 2}}, {35, {40001, 10}, {1002, 3}}),
        KINJA_ACH_STAT("a_kills_run", "combat", "sword", "Fúria em Campo", "Battlefield Fury",
            "Mais inimigos abatidos em uma única partida", "Most enemies defeated in a single run", BestKillsInRun, 5,
            {50, {102, 60}, {0, 0}}, {100, {102, 120}, {0, 0}}, {150, {102, 180}, {40001, 1}},
            {220, {40001, 3}, {1002, 1}}, {300, {40001, 6}, {1002, 2}}),
        KINJA_ACH_STAT("a_score", "combat", "star", "Recordista", "Record Breaker",
            "Maior pontuação alcançada em uma partida", "Highest score in a single run", BestScore, 5,
            {10000, {102, 60}, {0, 0}}, {35000, {102, 120}, {0, 0}}, {100000, {102, 200}, {40001, 2}},
            {250000, {40001, 4}, {1002, 1}}, {500000, {40001, 8}, {1002, 2}}),
        KINJA_ACH_STAT("a_max_hit", "combat", "sword", "Golpe Devastador", "Devastating Blow",
            "Maior dano causado em um único golpe", "Highest single-hit damage", BestSingleHit, 5,
            {1000, {102, 60}, {0, 0}}, {10000, {102, 120}, {0, 0}}, {50000, {102, 200}, {40001, 2}},
            {250000, {40001, 4}, {1002, 1}}, {1000000, {40001, 8}, {1002, 2}}),

        // ---- 2. Skill (8 families, 35 tiers) ----
        KINJA_ACH_STAT("a_norevive", "skill", "shield", "Intocável", "Untouchable",
            "Vitórias sem usar renascimento", "Chapter clears without reviving", NoReviveClears, 5,
            {1, {40001, 1}, {102, 80}}, {5, {40001, 3}, {1002, 1}}, {15, {40001, 5}, {1002, 2}},
            {30, {40001, 8}, {1002, 3}}, {50, {40001, 12}, {1002, 4}}),
        KINJA_ACH_STAT("a_norevive_streak", "skill", "shield", "Alma Inquebrável", "Unbroken Soul",
            "Vitórias seguidas sem usar renascimento", "Consecutive clears without reviving", BestNoReviveStreak, 4,
            {2, {102, 100}, {40001, 1}}, {5, {40001, 3}, {1002, 1}}, {10, {40001, 6}, {1002, 2}},
            {20, {40001, 10}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_nohit", "skill", "shield", "Fantasma Ninja", "Phantom Ninja",
            "Vitórias perfeitas sem levar nenhum golpe", "Flawless clears taking zero hits", NoHitClears, 4,
            {1, {40001, 2}, {1002, 1}}, {3, {40001, 4}, {1002, 2}}, {10, {40001, 8}, {1002, 3}},
            {25, {40001, 15}, {1002, 5}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_lowhit3", "skill", "shield", "Passos de Seda", "Silk Steps",
            "Vitórias levando no máximo 3 golpes", "Clears taking at most 3 hits", LowHit3Clears, 4,
            {1, {102, 120}, {40001, 1}}, {5, {40001, 3}, {1002, 1}}, {15, {40001, 6}, {1002, 2}},
            {35, {40001, 10}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_lowhit5", "skill", "shield", "Sombra Ágil", "Agile Shadow",
            "Vitórias levando no máximo 5 golpes", "Clears taking at most 5 hits", LowHit5Clears, 4,
            {1, {102, 100}, {40001, 1}}, {5, {40001, 2}, {1002, 1}}, {15, {40001, 5}, {1002, 2}},
            {40, {40001, 9}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_comeback", "skill", "shield", "Segunda Chance", "Second Wind",
            "Vitórias após usar renascimento", "Clears after using revive", ComebackClears, 4,
            {1, {102, 80}, {0, 0}}, {5, {102, 150}, {40001, 1}}, {15, {40001, 3}, {1002, 1}},
            {30, {40001, 6}, {1002, 2}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_speedrun", "skill", "sword", "Velocista", "Speedrunner",
            "Vitórias concluídas em menos de 3 minutos", "Clears completed in under 3 minutes", SpeedrunClears, 5,
            {1, {102, 100}, {0, 0}}, {5, {102, 180}, {40001, 1}}, {15, {40001, 3}, {1002, 1}},
            {35, {40001, 6}, {1002, 2}}, {75, {40001, 10}, {1002, 3}}),
        KINJA_ACH_STAT("a_reach_boss", "skill", "boss", "Persistência", "Persistence",
            "Partidas em que chegou ao chefe", "Runs reaching the chapter boss", BossesReached, 5,
            {5, {101, 25000}, {0, 0}}, {20, {102, 120}, {0, 0}}, {60, {102, 220}, {40001, 2}},
            {150, {40001, 5}, {1002, 1}}, {300, {40001, 9}, {1002, 3}}),

        // ---- 3. Weapon & Hero Mastery (14 families, 53 tiers) ----
        KINJA_ACH_WPN("a_wpn_1001", "Mestre do Bumerangue", "Boomerang Master", "Vitórias com Bumerangue de Ferro", "Clears with Iron Boomerang", 0),
        KINJA_ACH_WPN("a_wpn_1002", "Mestre do Gelo",       "Frost Master",     "Vitórias com Varinha Gelada",     "Clears with Frost Wand",     1),
        KINJA_ACH_WPN("a_wpn_1003", "Mestre das Chamas",    "Flame Master",     "Vitórias com Arco de Chamas",     "Clears with Flame Longbow",  2),
        KINJA_ACH_WPN("a_wpn_1004", "Mestre do Trovão",     "Thunder Master",   "Vitórias com Lança de Thor",      "Clears with Thor's Spear",   3),
        KINJA_ACH_WPN("a_wpn_1005", "Mestre da Foice",      "Scythe Master",    "Vitórias com Foice de Hades",     "Clears with Hades' Scythe",  4),
        KINJA_ACH_WPN("a_wpn_1006", "Mestre dos Morcegos",  "Batcaller Master", "Vitórias com Varinha Chamorcego", "Clears with Batcaller Wand", 5),
        KINJA_ACH_WPN("a_wpn_1007", "Mestre do Inverno",    "Winter Master",    "Vitórias com Inverno Rigoroso",   "Clears with Harsh Winter",   6),
        KINJA_ACH_WPN("a_wpn_1008", "Mestre das Cinzas",    "Cinder Master",    "Vitórias com Abate Cinzento",     "Clears with Cinder Slay",    7),

        KINJA_ACH_HERO("a_hero_1", "Caminho do Herói I",   "Hero Path I",   "Vitórias com o Herói Inicial", "Clears with Starter Hero", 0),
        KINJA_ACH_HERO("a_hero_2", "Caminho do Herói II",  "Hero Path II",  "Vitórias com o 2º Herói",      "Clears with 2nd Hero",     1),
        KINJA_ACH_HERO("a_hero_3", "Caminho do Herói III", "Hero Path III", "Vitórias com o 3º Herói",      "Clears with 3rd Hero",     2),

        KINJA_ACH_STAT("a_heroes_owned", "mastery", "star", "Esquadrão Completo", "Full Squad",
            "Heróis desbloqueados", "Heroes unlocked", HeroesOwned, 3,
            {1, {6001, 400}, {0, 0}}, {2, {102, 250}, {40001, 3}}, {3, {1002, 3}, {40001, 6}},
            {0, {0, 0}, {0, 0}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_hero_level", "mastery", "star", "Treino de Elite", "Elite Training",
            "Maior nível alcançado por um herói", "Highest hero level reached", MaxHeroLevel, 3,
            {10, {6001, 800}, {102, 100}}, {30, {40001, 3}, {1002, 1}}, {60, {40001, 8}, {1002, 3}},
            {0, {0, 0}, {0, 0}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_hero_star", "mastery", "star", "Ascensão Estelar", "Star Ascension",
            "Maior estrela alcançada por um herói", "Highest hero star reached", MaxHeroStar, 3,
            {2, {102, 150}, {40001, 2}}, {4, {40001, 5}, {1002, 2}}, {6, {40001, 10}, {1002, 4}},
            {0, {0, 0}, {0, 0}}, {0, {0, 0}, {0, 0}}),

        // ---- 4. Chapters & Progression (7 families, 30 tiers) ----
        KINJA_ACH_STAT("a_ch_early", "progress", "star", "Desbravador", "Pathfinder",
            "Avance nos capítulos iniciais", "Advance through early chapters", MaxChapter, 5,
            {1, {102, 60}, {0, 0}}, {3, {102, 100}, {40001, 1}}, {5, {102, 150}, {40001, 2}},
            {10, {102, 200}, {1002, 1}}, {15, {40001, 3}, {1002, 1}}),
        KINJA_ACH_STAT("a_ch_mid", "progress", "star", "Conquistador", "Conqueror",
            "Avance nos capítulos intermediários", "Advance through mid chapters", MaxChapter, 5,
            {20, {102, 250}, {40001, 3}}, {30, {40001, 4}, {1002, 2}}, {40, {40001, 6}, {1002, 2}},
            {50, {40001, 8}, {1002, 3}}, {75, {40001, 10}, {1002, 4}}),
        KINJA_ACH_STAT("a_ch_late", "progress", "star", "Lenda Suprema", "Supreme Legend",
            "Alcance os capítulos finais", "Reach endgame chapters", MaxChapter, 3,
            {100, {40001, 12}, {1002, 4}}, {125, {40001, 15}, {1002, 5}}, {150, {40001, 25}, {1002, 10}},
            {0, {0, 0}, {0, 0}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_account_lv", "progress", "star", "Experiência", "Experience",
            "Suba o nível da conta", "Raise your account level", AccountLevel, 5,
            {5, {102, 80}, {0, 0}}, {15, {102, 150}, {40001, 2}}, {35, {40001, 4}, {1002, 1}},
            {75, {40001, 8}, {1002, 3}}, {150, {40001, 15}, {1002, 5}}),
        KINJA_ACH_STAT("a_talents_common", "progress", "star", "Talento Nato", "Natural Talent",
            "Talentos comuns comprados", "Common talents upgraded", CommonTalents, 5,
            {10, {101, 25000}, {102, 60}}, {35, {102, 140}, {40001, 1}}, {80, {40001, 3}, {1002, 1}},
            {140, {40001, 6}, {1002, 2}}, {210, {40001, 12}, {1002, 4}}),
        KINJA_ACH_STAT("a_talents_blue", "progress", "star", "Poder Arcano", "Arcane Power",
            "Talentos azuis comprados", "Blue talents upgraded", BlueTalents, 4,
            {1, {102, 100}, {0, 0}}, {5, {102, 200}, {40001, 2}}, {15, {40001, 5}, {1002, 2}},
            {26, {40001, 10}, {1002, 5}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_ground_coins", "progress", "star", "Midas das Sombras", "Shadow Midas",
            "Moedas coletadas do chão em combate", "Ground coins collected in combat", GroundCoins, 3,
            {1000, {101, 20000}, {0, 0}}, {15000, {102, 150}, {40001, 1}}, {100000, {40001, 4}, {1002, 1}},
            {0, {0, 0}, {0, 0}}, {0, {0, 0}, {0, 0}}),

        // ---- 5. Forge & Shop (9 families, 42 tiers) ----
        KINJA_ACH_STAT("a_upgrades", "forge", "star", "Mestre Ferreiro", "Master Smith",
            "Melhorias de equipamento realizadas", "Equipment upgrades performed", EquipUpgrades, 5,
            {5, {20001, 6}, {102, 60}}, {25, {20002, 12}, {102, 120}}, {100, {40001, 3}, {1002, 1}},
            {250, {40001, 6}, {1002, 2}}, {500, {40001, 10}, {1002, 4}}),
        KINJA_ACH_STAT("a_fusions", "forge", "star", "Mestre da Fusão", "Fusion Master",
            "Fusões de equipamento realizadas", "Equipment fusions performed", EquipFusions, 5,
            {1, {102, 60}, {0, 0}}, {10, {102, 140}, {40001, 1}}, {35, {40001, 3}, {1002, 1}},
            {100, {40001, 6}, {1002, 2}}, {200, {40001, 10}, {1002, 4}}),
        KINJA_ACH_STAT("a_recycles", "forge", "star", "Reaproveitamento", "Salvager",
            "Equipamentos reciclados", "Equipment pieces recycled", EquipRecycles, 4,
            {1, {101, 15000}, {0, 0}}, {10, {102, 100}, {0, 0}}, {40, {102, 200}, {40001, 2}},
            {100, {40001, 5}, {1002, 2}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_max_quality", "forge", "star", "Arsenal Reluzente", "Gleaming Arsenal",
            "Maior qualidade de equipamento alcançada", "Highest equipment quality reached", MaxEquipQuality, 5,
            {3, {102, 80}, {0, 0}}, {5, {102, 150}, {40001, 1}}, {8, {40001, 3}, {1002, 1}},
            {11, {40001, 6}, {1002, 2}}, {15, {40001, 12}, {1002, 5}}),
        KINJA_ACH_STAT("a_divine_gear", "forge", "star", "Toque Divino", "Divine Touch",
            "Peças Divinas ou Sanguis obtidas", "Divine or Sanguis pieces obtained", DivineGearObtained, 5,
            {1, {102, 120}, {40001, 1}}, {3, {40001, 3}, {1002, 1}}, {8, {40001, 5}, {1002, 2}},
            {20, {40001, 8}, {1002, 3}}, {40, {40001, 14}, {1002, 5}}),
        KINJA_ACH_STAT("a_chest_bronze", "forge", "star", "Colecionador de Baús", "Chest Collector",
            "Baús Simples abertos", "Simple Chests opened", BronzeChestsOpened, 5,
            {5, {101, 15000}, {0, 0}}, {25, {102, 100}, {0, 0}}, {75, {102, 180}, {40001, 1}},
            {200, {40001, 4}, {1002, 1}}, {500, {40001, 8}, {1002, 2}}),
        KINJA_ACH_STAT("a_chest_diamond", "forge", "star", "Mestre do Equipamento", "Gear Master",
            "Baús de Equipamentos abertos", "Equipment Chests opened", DiamondChestsOpened, 5,
            {1, {102, 80}, {0, 0}}, {10, {102, 180}, {40001, 1}}, {35, {40001, 3}, {1002, 1}},
            {100, {40001, 6}, {1002, 2}}, {250, {40001, 12}, {1002, 4}}),
        KINJA_ACH_STAT("a_chest_weapon", "forge", "star", "Armeiro Real", "Royal Armorer",
            "Baús de Armas abertos", "Weapon chests opened", WeaponChestsOpened, 4,
            {1, {20001, 8}, {0, 0}}, {10, {102, 180}, {40001, 2}}, {35, {40001, 4}, {1002, 1}},
            {100, {40001, 9}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_chest_ten", "forge", "star", "Chuva de Tesouros", "Treasure Rain",
            "Aberturas x10 realizadas", "10x chest draws performed", TenDrawsOpened, 4,
            {1, {102, 120}, {0, 0}}, {5, {40001, 2}, {1002, 1}}, {15, {40001, 5}, {1002, 2}},
            {40, {40001, 10}, {1002, 4}}, {0, {0, 0}, {0, 0}}),

        // ---- 6. Career & Routine (4 families, 20 tiers) ----
        KINJA_ACH_STAT("a_dailies", "career", "star", "Disciplina Diária", "Daily Discipline",
            "Desafios diários resgatados", "Daily challenges claimed", DailiesCompleted, 5,
            {3, {102, 80}, {0, 0}}, {15, {102, 160}, {40001, 2}}, {45, {40001, 4}, {1002, 1}},
            {120, {40001, 8}, {1002, 3}}, {300, {40001, 15}, {1002, 5}}),
        KINJA_ACH_STAT("a_daily_bonus", "career", "star", "Constância", "Consistency",
            "Bônus diários 3/3 resgatados", "3/3 Daily bonuses claimed", DailyBonusesClaimed, 5,
            {1, {102, 100}, {0, 0}}, {5, {40001, 2}, {1002, 1}}, {15, {40001, 5}, {1002, 2}},
            {30, {40001, 8}, {1002, 3}}, {60, {40001, 15}, {1002, 6}}),
        KINJA_ACH_STAT("a_hangup", "career", "star", "Paciência Ninja", "Ninja Patience",
            "Coletas de Inatividade (HangUp)", "HangUp idle collections", HangUpClaims, 5,
            {1, {101, 20000}, {0, 0}}, {10, {102, 100}, {0, 0}}, {35, {102, 200}, {40001, 2}},
            {100, {40001, 5}, {1002, 1}}, {250, {40001, 10}, {1002, 3}}),
        KINJA_ACH_STAT("a_shop_daily", "career", "star", "Cliente Fiel", "Loyal Visitor",
            "Resgates diários de ouro na Loja", "Daily Shop gold claims", ShopDailyClaims, 5,
            {1, {101, 20000}, {0, 0}}, {7, {102, 120}, {40001, 1}}, {21, {40001, 3}, {1002, 1}},
            {50, {40001, 6}, {1002, 2}}, {100, {40001, 12}, {1002, 4}}),

        // ---- 7. Pacts Mastery (4 families, 17 tiers; appended after index 49 for save compatibility) ----
        KINJA_ACH_STAT("a_pact_clears", "combat", "pact", "Portador dos Pactos", "Pact Bearer",
            "Vitórias com pelo menos 1 Pacto ativo", "Victories with at least 1 Pact active", PactClears, 5,
            {1, {102, 100}, {20001, 6}}, {5, {102, 200}, {40001, 2}}, {15, {40001, 4}, {1002, 1}},
            {35, {102, 400}, {1002, 2}}, {75, {40001, 8}, {1002, 3}}),
        KINJA_ACH_STAT("a_pact_multi", "skill", "pact", "Fardo Pesado", "Heavy Burden",
            "Vitórias com 3 ou mais Pactos ativos", "Victories with 3 or more Pacts active", PactMultiClears, 4,
            {1, {102, 120}, {40001, 2}}, {5, {102, 240}, {1002, 1}}, {15, {40001, 5}, {1002, 2}},
            {30, {40001, 10}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_pact_hardcore", "skill", "pact", "Voto Hardcore", "Hardcore Vow",
            "Vitórias com o Pacto Hardcore ativo", "Victories with the Hardcore Pact active", PactHardcoreClears, 4,
            {1, {102, 150}, {40001, 2}}, {5, {102, 300}, {1002, 1}}, {15, {40001, 6}, {1002, 2}},
            {30, {40001, 10}, {1002, 3}}, {0, {0, 0}, {0, 0}}),
        KINJA_ACH_STAT("a_pact_all", "skill", "pact", "Mestre da Punição", "Master of Punishment",
            "Vitórias com todos os 5 Pactos ativos", "Victories with all 5 Pacts active", PactAllClears, 4,
            {1, {102, 200}, {1002, 1}}, {3, {40001, 4}, {1002, 2}}, {10, {40001, 8}, {1002, 3}},
            {20, {102, 600}, {1002, 5}}, {0, {0, 0}, {0, 0}}),
    }};
    return kCatalog;
}

#undef KINJA_ACH_STAT
#undef KINJA_ACH_WPN
#undef KINJA_ACH_HERO

inline int32_t total_achievement_tiers() {
    int32_t total = 0;
    for (const auto& a : achievement_catalog()) total += a.tier_count;
    return total;
}

inline int32_t completed_achievement_tiers(const ChallengesState& state) {
    int32_t total = 0;
    for (int i = 0; i < kAchievementCount; ++i) total += state.ach_claimed[i];
    return total;
}

// Deterministic daily selection for a given YYYYMMDD date:
// Slot 0: {0..12, 39} (Combat + Pacts), Slot 1: {13..25, 40} (Skill + Pacts),
// Slot 2: {26..38, 41} (Progression + Pacts).
// While the Pacts are locked, a slot that would ask for one gives another challenge of its category.
inline std::array<int32_t, kDailySlotCount> select_dailies_for_day(int32_t yyyymmdd, bool pacts_open = true) {
    uint32_t h = static_cast<uint32_t>(yyyymmdd) * 2654435761u;
    h ^= (h >> 13);
    h *= 1597334677u;
    const int32_t r0 = static_cast<int32_t>(h % kDailyPerCategory);
    const int32_t r1 = static_cast<int32_t>((h / kDailyPerCategory) % kDailyPerCategory);
    const int32_t r2 = static_cast<int32_t>((h / (kDailyPerCategory * kDailyPerCategory)) % kDailyPerCategory);
    const int32_t other = static_cast<int32_t>(static_cast<uint32_t>(yyyymmdd) % 13u);
    const int32_t s0 = (r0 < 13) ? r0 : pacts_open ? 39 : other;
    const int32_t s1 = (r1 < 13) ? (13 + r1) : pacts_open ? 40 : 13 + other;
    const int32_t s2 = (r2 < 13) ? (26 + r2) : pacts_open ? 41 : 26 + other;
    return {s0, s1, s2};
}

// The challenges of the current day of this profile.
inline std::array<int32_t, kDailySlotCount> active_dailies(const ChallengesState& state) {
    return select_dailies_for_day(state.daily_day,
        pacts_unlocked(static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter))));
}

inline int32_t scaled_daily_gold(int32_t max_chapter) {
    const int32_t ch = std::max<int32_t>(1, std::min<int32_t>(max_chapter, 150));
    return 15000 + (ch - 1) * 3000;
}

inline void append_scroll_pack(std::vector<ChallengeRewardEntry>& out, int32_t per_type) {
    if (per_type <= 0) return;
    for (int32_t id = 20001; id <= 20006; ++id) {
        out.push_back({id, per_type});
    }
}

inline std::vector<ChallengeRewardEntry> daily_rewards_for(int32_t daily_index, int32_t max_chapter) {
    if (daily_index < 0 || daily_index >= kDailyPoolSize) return {};
    const int32_t gold = scaled_daily_gold(max_chapter);
    const int32_t kind = daily_pool()[static_cast<size_t>(daily_index)].reward_kind;
    std::vector<ChallengeRewardEntry> out;
    switch (kind) {
        case 0:
            out.push_back({101, gold});
            append_scroll_pack(out, 2);  // +2 of each scroll type (12 total)
            return out;
        case 1:
            out.push_back({101, gold});
            out.push_back({102, 60});
            append_scroll_pack(out, 1);  // +1 of each scroll type (6 total)
            return out;
        case 2:
            out.push_back({102, 80});
            out.push_back({40001, 1});
            append_scroll_pack(out, 1);  // +1 of each scroll type (6 total)
            return out;
        case 3:
            out.push_back({101, gold});
            out.push_back({6001, 300});
            append_scroll_pack(out, 1);  // +1 of each scroll type (6 total)
            return out;
        default:
            out.push_back({101, gold});
            return out;
    }
}

inline std::vector<ChallengeRewardEntry> daily_bonus_rewards() {
    std::vector<ChallengeRewardEntry> out = {{1002, 1}, {40001, 2}};
    append_scroll_pack(out, 2);  // +2 of each scroll type (12 total)
    return out;
}

inline int64_t achievement_value(const ChallengesState& state, const AchievementDefinition& def) {
    switch (def.source) {
        case AchievementSource::Stat:
            return (def.source_index >= 0 && def.source_index < kChallengeStatCount)
                ? state.stats[static_cast<size_t>(def.source_index)] : 0;
        case AchievementSource::Weapon:
            return (def.source_index >= 0 && def.source_index < kWeaponMasteryCount)
                ? state.weapon_clears[static_cast<size_t>(def.source_index)] : 0;
        case AchievementSource::Hero:
            return (def.source_index >= 0 && def.source_index < kHeroMasteryCount)
                ? state.hero_clears[static_cast<size_t>(def.source_index)] : 0;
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

inline void add_daily_progress_by_id(ChallengesState& state, int32_t daily_index, int32_t delta) {
    if (delta <= 0 || !valid_daily_day(state.daily_day)) return;
    const auto active = active_dailies(state);
    const auto& pool = daily_pool();
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (active[i] == daily_index) {
            const int32_t target = pool[static_cast<size_t>(daily_index)].target;
            const int64_t next = static_cast<int64_t>(state.daily_progress[i]) + delta;
            state.daily_progress[i] = static_cast<int32_t>(std::min<int64_t>(next, target));
        }
    }
}

inline void raise_stat_max(ChallengesState& state, ChallengeStat s, int64_t value, int64_t cap) {
    if (value > state.stat(s) && value <= cap) state.stat(s) = value;
}

inline void sync_profile_snapshots(ChallengesState& state, int32_t max_chapter, int32_t account_level,
                                   int32_t common_talents, int32_t blue_talents,
                                   int32_t heroes_owned, int32_t max_hero_level, int32_t max_hero_star,
                                   int32_t max_equip_quality) {
    const auto before = active_dailies(state);
    raise_stat_max(state, ChallengeStat::MaxChapter, max_chapter, 1000);
    // Reaching the Pacts may change a challenge of the day: a finished one stays finished, and the
    // progress of the old one does not count for the new one.
    const auto after = active_dailies(state);
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (before[i] == after[i]) continue;
        const bool done = state.daily_progress[i] >= daily_pool()[static_cast<size_t>(before[i])].target;
        state.daily_progress[i] = done ? daily_pool()[static_cast<size_t>(after[i])].target : 0;
    }
    raise_stat_max(state, ChallengeStat::AccountLevel, account_level, 200);
    raise_stat_max(state, ChallengeStat::CommonTalents, common_talents, 500);
    raise_stat_max(state, ChallengeStat::BlueTalents, blue_talents, 100);
    raise_stat_max(state, ChallengeStat::HeroesOwned, heroes_owned, 50);
    raise_stat_max(state, ChallengeStat::MaxHeroLevel, max_hero_level, 200);
    raise_stat_max(state, ChallengeStat::MaxHeroStar, max_hero_star, 20);
    raise_stat_max(state, ChallengeStat::MaxEquipQuality, max_equip_quality, 20);
}

inline void record_combat_result(ChallengesState& state, int32_t yyyymmdd, const CombatChallengeEvent& ev) {
    ensure_daily_day(state, yyyymmdd);
    const bool valid_run = ev.won || ev.reached_boss;
    if (valid_run) {
        if (ev.reached_boss) {
            state.stat(ChallengeStat::BossesReached) += 1;
            add_daily_progress_by_id(state, 11, 1);
        }
        if (ev.kills > 0) {
            state.stat(ChallengeStat::TotalKills) += ev.kills;
            raise_stat_max(state, ChallengeStat::BestKillsInRun, ev.kills, INT32_MAX);
            add_daily_progress_by_id(state, 0, ev.kills);
            add_daily_progress_by_id(state, 1, ev.kills);
            add_daily_progress_by_id(state, 2, ev.kills);
            if (ev.kills >= 80) add_daily_progress_by_id(state, 22, 1);
        }
        if (ev.elites_killed > 0) {
            state.stat(ChallengeStat::TotalElites) += ev.elites_killed;
            add_daily_progress_by_id(state, 3, ev.elites_killed);
            add_daily_progress_by_id(state, 4, ev.elites_killed);
        }
        if (ev.bosses_killed > 0) {
            state.stat(ChallengeStat::TotalBosses) += ev.bosses_killed;
            add_daily_progress_by_id(state, 5, ev.bosses_killed);
            add_daily_progress_by_id(state, 6, ev.bosses_killed);
            add_daily_progress_by_id(state, 7, ev.bosses_killed);
        }
        if (ev.best_single_hit > 0) {
            raise_stat_max(state, ChallengeStat::BestSingleHit, ev.best_single_hit, INT64_MAX / 10);
            if (ev.best_single_hit >= 5000) add_daily_progress_by_id(state, 24, 1);
        }
    }
    if (ev.won) {
        state.stat(ChallengeStat::TotalClears) += 1;
        state.stat(ChallengeStat::CurrentWinStreak) += 1;
        raise_stat_max(state, ChallengeStat::BestWinStreak, state.stat(ChallengeStat::CurrentWinStreak), INT32_MAX);
        raise_stat_max(state, ChallengeStat::MaxChapter, ev.chapter, 1000);
        if (ev.score > 0) {
            raise_stat_max(state, ChallengeStat::BestScore, ev.score, INT64_MAX / 10);
            if (ev.score >= 10000) add_daily_progress_by_id(state, 12, 1);
        }
        if (ev.ground_coins > 0) {
            state.stat(ChallengeStat::GroundCoins) += ev.ground_coins;
            add_daily_progress_by_id(state, 23, 1);
        }
        add_daily_progress_by_id(state, 8, 1);
        add_daily_progress_by_id(state, 9, 1);
        add_daily_progress_by_id(state, 10, 1);
        if (state.stat(ChallengeStat::CurrentWinStreak) >= 2) add_daily_progress_by_id(state, 21, 1);

        if (ev.revives_used == 0) {
            state.stat(ChallengeStat::NoReviveClears) += 1;
            state.stat(ChallengeStat::CurrentNoReviveStreak) += 1;
            raise_stat_max(state, ChallengeStat::BestNoReviveStreak,
                           state.stat(ChallengeStat::CurrentNoReviveStreak), INT32_MAX);
            add_daily_progress_by_id(state, 13, 1);
            add_daily_progress_by_id(state, 14, 1);
        } else {
            state.stat(ChallengeStat::CurrentNoReviveStreak) = 0;
            state.stat(ChallengeStat::ComebackClears) += 1;
            add_daily_progress_by_id(state, 20, 1);
        }

        if (ev.hits_taken == 0) {
            state.stat(ChallengeStat::NoHitClears) += 1;
            add_daily_progress_by_id(state, 17, 1);
        }
        if (ev.hits_taken >= 0 && ev.hits_taken <= kLowHit3Threshold) {
            state.stat(ChallengeStat::LowHit3Clears) += 1;
            add_daily_progress_by_id(state, 16, 1);
        }
        if (ev.hits_taken >= 0 && ev.hits_taken <= kLowHit5Threshold) {
            state.stat(ChallengeStat::LowHit5Clears) += 1;
            add_daily_progress_by_id(state, 15, 1);
        }
        if (ev.duration_seconds > 0 && ev.duration_seconds <= 240) {
            add_daily_progress_by_id(state, 18, 1);
        }
        if (ev.duration_seconds > 0 && ev.duration_seconds <= kSpeedrunSeconds) {
            state.stat(ChallengeStat::SpeedrunClears) += 1;
            add_daily_progress_by_id(state, 19, 1);
        }

        const int32_t widx = weapon_mastery_index(ev.weapon_equip_id);
        if (widx >= 0) {
            state.weapon_clears[static_cast<size_t>(widx)] += 1;
            add_daily_progress_by_id(state, 25, 1);
        }
        const int32_t hidx = hero_mastery_index(ev.hero_id);
        if (hidx >= 0) {
            state.hero_clears[static_cast<size_t>(hidx)] += 1;
        }
        int32_t pacts_active = 0;
        for (int b = 0; b < 5; ++b) {
            if ((ev.pacts_mask & (1u << b)) != 0) ++pacts_active;
        }
        const bool hardcore_win = (ev.pacts_mask & 1u) != 0;
        if (pacts_active >= 1) {
            state.stat(ChallengeStat::PactClears) += 1;
            add_daily_progress_by_id(state, 39, 1);
        }
        if (pacts_active >= 2) {
            add_daily_progress_by_id(state, 40, 1);
        }
        if (pacts_active >= 3) {
            state.stat(ChallengeStat::PactMultiClears) += 1;
        }
        if (hardcore_win) {
            state.stat(ChallengeStat::PactHardcoreClears) += 1;
            add_daily_progress_by_id(state, 41, 1);
        }
        if (pacts_active >= 5) {
            state.stat(ChallengeStat::PactAllClears) += 1;
        }
    } else if (ev.reached_boss) {
        state.stat(ChallengeStat::CurrentWinStreak) = 0;
        state.stat(ChallengeStat::CurrentNoReviveStreak) = 0;
    }
}

inline void record_chest_opened(ChallengesState& state, int32_t yyyymmdd, int32_t chest_id, int32_t draw_count, int32_t divine_count = 0) {
    if (draw_count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    if (chest_id == 101 || chest_id == 1010) {
        state.stat(ChallengeStat::BronzeChestsOpened) += draw_count;
        add_daily_progress_by_id(state, 28, draw_count);
    } else if (chest_id == 115 || chest_id == 108) {
        state.stat(ChallengeStat::DiamondChestsOpened) += draw_count;
        add_daily_progress_by_id(state, 29, draw_count);
    } else if (chest_id == 102 || chest_id == 116) {
        state.stat(ChallengeStat::WeaponChestsOpened) += draw_count;
        add_daily_progress_by_id(state, 29, draw_count);
    }
    if (draw_count >= 10) state.stat(ChallengeStat::TenDrawsOpened) += 1;
    if (divine_count > 0) state.stat(ChallengeStat::DivineGearObtained) += divine_count;
    add_daily_progress_by_id(state, 26, draw_count);
    add_daily_progress_by_id(state, 27, draw_count);
}

inline void record_equip_upgrade(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipUpgrades) += count;
    add_daily_progress_by_id(state, 30, count);
    add_daily_progress_by_id(state, 31, count);
    add_daily_progress_by_id(state, 38, count);
}

inline void record_equip_fusion(ChallengesState& state, int32_t yyyymmdd, int32_t count, int32_t new_quality = 0) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipFusions) += count;
    raise_stat_max(state, ChallengeStat::MaxEquipQuality, new_quality, 20);
    add_daily_progress_by_id(state, 32, count);
    add_daily_progress_by_id(state, 38, count);
}

inline void record_equip_recycle(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipRecycles) += count;
    add_daily_progress_by_id(state, 33, count);
    add_daily_progress_by_id(state, 38, count);
}

inline void record_talent_upgrade(ChallengesState& state, int32_t yyyymmdd, bool is_blue, int32_t new_level) {
    ensure_daily_day(state, yyyymmdd);
    raise_stat_max(state, is_blue ? ChallengeStat::BlueTalents : ChallengeStat::CommonTalents, new_level, 500);
    add_daily_progress_by_id(state, 34, 1);
}

inline void record_hangup_claim(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::HangUpClaims) += 1;
    add_daily_progress_by_id(state, 35, 1);
}

inline void record_shop_daily_claim(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::ShopDailyClaims) += 1;
    add_daily_progress_by_id(state, 36, 1);
}

inline void record_hero_growth(ChallengesState& state, int32_t yyyymmdd, int32_t owned, int32_t max_level, int32_t max_star) {
    ensure_daily_day(state, yyyymmdd);
    raise_stat_max(state, ChallengeStat::HeroesOwned, owned, 50);
    raise_stat_max(state, ChallengeStat::MaxHeroLevel, max_level, 200);
    raise_stat_max(state, ChallengeStat::MaxHeroStar, max_star, 20);
    add_daily_progress_by_id(state, 37, 1);
}

inline int32_t completed_daily_count(const ChallengesState& state) {
    if (!valid_daily_day(state.daily_day)) return 0;
    const auto active = active_dailies(state);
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
    const auto active = active_dailies(state);
    const int32_t idx = active[slot];
    const int32_t target = daily_pool()[static_cast<size_t>(idx)].target;
    if (state.daily_progress[slot] < target) return false;
    state.daily_claimed[slot] = true;
    state.stat(ChallengeStat::DailiesCompleted) += 1;
    const int32_t max_ch = static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter));
    for (const auto& r : daily_rewards_for(idx, max_ch)) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_daily_bonus(ChallengesState& state, ChallengeRewardBundle& out) {
    if (state.daily_bonus_claimed || completed_daily_count(state) < kDailySlotCount) return false;
    state.daily_bonus_claimed = true;
    state.stat(ChallengeStat::DailyBonusesClaimed) += 1;
    for (const auto& r : daily_bonus_rewards()) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_achievement(ChallengesState& state, int32_t index, ChallengeRewardBundle& out) {
    if (index < 0 || index >= kAchievementCount) return false;
    const auto& def = achievement_catalog()[static_cast<size_t>(index)];
    const int32_t claimed = state.ach_claimed[index];
    if (claimed < 0 || claimed >= def.tier_count) return false;
    const auto& tier = def.tiers[claimed];
    if (achievement_value(state, def) < tier.target) return false;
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
    const auto active = active_dailies(state);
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
        if (claimed >= 0 && claimed < def.tier_count && achievement_value(state, def) >= def.tiers[claimed].target) ++n;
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
                      bstr(s.daily_claimed[1]) + "," + bstr(s.daily_claimed[2]) + "],\"Stats\":[";
    for (int i = 0; i < kChallengeStatCount; ++i) {
        if (i > 0) out += ",";
        out += std::to_string(s.stats[static_cast<size_t>(i)]);
    }
    out += "],\"WeaponClears\":[";
    for (int i = 0; i < kWeaponMasteryCount; ++i) {
        if (i > 0) out += ",";
        out += std::to_string(s.weapon_clears[static_cast<size_t>(i)]);
    }
    out += "],\"HeroClears\":[";
    for (int i = 0; i < kHeroMasteryCount; ++i) {
        if (i > 0) out += ",";
        out += std::to_string(s.hero_clears[static_cast<size_t>(i)]);
    }
    out += "],\"AchClaimed\":[";
    for (int i = 0; i < kAchievementCount; ++i) {
        if (i > 0) out += ",";
        out += std::to_string(s.ach_claimed[static_cast<size_t>(i)]);
    }
    out += "],\"PlayTimeSec\":" + std::to_string(s.play_time_sec < 0 ? 0 : s.play_time_sec) + "}\n";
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
    if (!take(']') || !take(',') || !key("Stats") || !take('[')) return false;
    int stat_count = 0;
    while (stat_count < kChallengeStatCount) {
        int64_t v = 0;
        if ((stat_count > 0 && !take(',')) || !number(0, INT64_MAX / 10, v)) return false;
        parsed.stats[static_cast<size_t>(stat_count)] = v;
        ++stat_count;
        ws();
        if (i < json.size() && json[i] == ']') break;
    }
    if (stat_count != kLegacyChallengeStatCount && stat_count != kChallengeStatCount) return false;
    if (parsed.stat(ChallengeStat::MaxChapter) < 1 || parsed.stat(ChallengeStat::MaxChapter) > 1000) return false;
    if (parsed.stat(ChallengeStat::AccountLevel) < 1 || parsed.stat(ChallengeStat::AccountLevel) > 200) return false;
    if (!take(']') || !take(',') || !key("WeaponClears") || !take('[')) return false;
    for (int k = 0; k < kWeaponMasteryCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, INT32_MAX, v)) return false;
        parsed.weapon_clears[static_cast<size_t>(k)] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take(',') || !key("HeroClears") || !take('[')) return false;
    for (int k = 0; k < kHeroMasteryCount; ++k) {
        int64_t v = 0;
        if ((k > 0 && !take(',')) || !number(0, INT32_MAX, v)) return false;
        parsed.hero_clears[static_cast<size_t>(k)] = static_cast<int32_t>(v);
    }
    if (!take(']') || !take(',') || !key("AchClaimed") || !take('[')) return false;
    const auto& cat = achievement_catalog();
    int ach_count = 0;
    while (ach_count < kAchievementCount) {
        int64_t v = 0;
        if ((ach_count > 0 && !take(',')) || !number(0, cat[static_cast<size_t>(ach_count)].tier_count, v)) return false;
        parsed.ach_claimed[static_cast<size_t>(ach_count)] = static_cast<int32_t>(v);
        ++ach_count;
        ws();
        if (i < json.size() && json[i] == ']') break;
    }
    if (ach_count != kLegacyAchievementCount && ach_count != kAchievementCount) return false;
    if (!take(']')) return false;
    if (take(',')) {
        int64_t pt = 0;
        if (!key("PlayTimeSec") || !number(0, INT64_MAX / 10, pt)) return false;
        parsed.play_time_sec = pt;
    }
    if (!take('}')) return false;
    ws();
    if (i != json.size()) return false;
    out = parsed;
    return true;
}

// ---- UI payload builder for window.KinjaUI.setState(...) ------------------------
struct ChallengeUiContext {
    const char* lang = "pt";
    int32_t lang_idx = 2;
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
        case 6001: return "manual";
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
    // Group identical UI reward types (e.g. balanced 6-scroll packs 20001..20006 -> single "book" tile).
    std::vector<std::pair<std::string, int64_t>> grouped;
    for (const auto& r : list) {
        if (r.item_id == 0 || r.amount <= 0) continue;
        const std::string t = reward_ui_type(r.item_id);
        bool merged = false;
        for (auto& g : grouped) {
            if (g.first == t) { g.second += r.amount; merged = true; break; }
        }
        if (!merged) grouped.emplace_back(t, r.amount);
    }
    std::string out = "[";
    for (size_t i = 0; i < grouped.size(); ++i) {
        if (i > 0) out += ",";
        out += "{\"type\":\"" + grouped[i].first + "\",\"amount\":" + std::to_string(grouped[i].second) + "}";
    }
    return out + "]";
}

inline std::string build_challenges_ui_json(const ChallengesState& state, const ChallengeUiContext& ctx) {
    auto bstr = [](bool b) -> const char* { return b ? "true" : "false"; };
    const char* lang = (ctx.lang && ctx.lang[0]) ? ctx.lang : "pt";
    const auto active = valid_daily_day(state.daily_day)
        ? active_dailies(state)
        : std::array<int32_t, kDailySlotCount>{0, 13, 26};
    const auto& pool = daily_pool();
    const auto& cat = achievement_catalog();
    const int32_t max_ch = static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter));

    std::string out = "{\"lang\":\"" + std::string(lang) + "\",\"langIdx\":" + std::to_string(ctx.lang_idx) +
        ",\"resetIn\":\"" + ctx.reset_in +
        "\",\"summary\":{\"completedTiers\":" + std::to_string(completed_achievement_tiers(state)) +
        ",\"totalTiers\":" + std::to_string(total_achievement_tiers()) +
        "},\"wallet\":{\"gold\":" + std::to_string(ctx.gold) +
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
               ",\"rewards\":" + serialize_ui_rewards(daily_rewards_for(active[i], max_ch)) + "}";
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
               "\"},\"value\":" + std::to_string(achievement_value(state, def)) +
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
