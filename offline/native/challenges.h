#pragma once
// Offline Challenges & Achievements engine (offline_save/challenges_state.json,
// exported in .kinjabak by BackupStore). Pure C++17: no IL2CPP or Android dependency.
//
// Catalog:
// - Daily challenges: 5 a day (combat, skill, forge, events, and one more of combat or skill), picked when the day
//   starts among the ones this profile can do, and kept in the state. A bonus for 4 of the 5.
// - Weekly challenges: 3 a week, from Monday.
// - Permanent achievements in families of 3 to 5 tiers.
// Every reward is gold, scrolls of the six kinds and account EXP; the rarer ones add blue crystals and divine keys.
//
// All claim operations mutate state idempotently and return a ChallengeRewardBundle
// for the bridge to grant on the Unity thread after persisting the state.
#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "pacts.h"  // chapter that opens the Pacts

namespace kinja {

constexpr int kChallengesStateVersion = 2;  // 1: three dailies, no weeklies; still read
constexpr int kDailySlotCount = 5;
constexpr int kDailyBonusNeed = 4;
constexpr int kDailyPoolSize = 57;
constexpr int kWeeklySlotCount = 3;
constexpr int kWeeklyPoolSize = 12;
constexpr int kV1DailySlotCount = 3;
constexpr int kV1DailyPerCategory = 14;
constexpr int kV1ChallengeStatCount = 43;
constexpr int kV1AchievementCount = 54;
constexpr int kV1HeroMasteryCount = 3;
constexpr int kLegacyChallengeStatCount = 39;
constexpr int kLegacyAchievementCount = 50;
constexpr int kAchievementCount = 59;
constexpr int kWeaponMasteryCount = 8; // EquipIds 1001..1008
constexpr int kHeroMasteryCount = 5;   // HeroIds 1001, 4002..4005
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
    EventRuns = 43,
    SecretClears = 44,
    WeekliesCompleted = 45,
    Count = 46,
};

constexpr int kChallengeStatCount = static_cast<int>(ChallengeStat::Count);

struct ChallengeRewardEntry {
    int32_t item_id = 0; // 101=Gold, 102=Gems, 104=account EXP, 40001=BlueCrystal, 1002=DivineKey, 20001..20006=Books, 6001=HeroManual
    int32_t amount = 0;
};

struct ChallengeRewardBundle {
    int64_t gold = 0;
    int64_t gems = 0;
    int64_t exp = 0;
    std::vector<std::pair<int32_t, int32_t>> items;

    bool empty() const { return gold == 0 && gems == 0 && exp == 0 && items.empty(); }

    void add(int32_t item_id, int32_t amount) {
        if (amount <= 0) return;
        if (item_id == 101) { gold += amount; return; }
        if (item_id == 102) { gems += amount; return; }
        if (item_id == 104) { exp += amount; return; }
        for (auto& kv : items) {
            if (kv.first == item_id) { kv.second += amount; return; }
        }
        items.emplace_back(item_id, amount);
    }
};

struct ChallengesState {
    int32_t daily_day = 0; // YYYYMMDD local date, 0 if uninitialized
    bool daily_bonus_claimed = false;
    std::array<int32_t, kDailySlotCount> daily_ids = {};  // positions in daily_pool(), chosen when the day starts
    std::array<int32_t, kDailySlotCount> daily_progress = {};
    std::array<bool, kDailySlotCount> daily_claimed = {};
    int32_t week_day = 0;  // Monday of the week, YYYYMMDD
    std::array<int32_t, kWeeklySlotCount> weekly_ids = {};
    std::array<int32_t, kWeeklySlotCount> weekly_progress = {};
    std::array<bool, kWeeklySlotCount> weekly_claimed = {};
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
    int32_t hero_id = 0;          // 1001, 4002..4005
    uint32_t pacts_mask = 0;      // active Punishment Pacts bitmask (bits 0..4; bit 0 = Hardcore)
};

// What a challenge counts. One event of the game may move several.
enum class Goal : int32_t {
    Kills, Elites, Bosses, ReachBoss, Clears, Score, RunKills80, RunKills120, BigHit, GroundCoins, WeaponWin, Front,
    NoRevive, LowHit5, LowHit3, NoHit, Under4Min, Under3Min, Comeback, Streak2, Streak3, Pact, PactTwo, PactHardcore,
    Chest, ChestSimple, ChestRare, Upgrade, Fuse, Recycle, Forge, Talent, HangUp, ShopDaily, HeroUp,
    Event, Secret, DailyDone,
};
enum class ChallengeGroup : int32_t { Combat, Skill, Forge, Event };
constexpr int32_t kRetired = 100000;

struct DailyDefinition {
    int32_t id_num;
    const char* id;
    const char* icon;
    const char* title_pt;
    const char* title_en;
    const char* desc_pt;
    const char* desc_en;
    int32_t target;
    int32_t effort;       // 0 = quick, 1 = medium, 2 = hard: how much it pays
    Goal goal;            // what moves it
    ChallengeGroup group;
    // From which chapter the game lets it be done: shop and equipment after Chapter 1, idle rewards after Chapter 2, heroes
    // after Chapter 5,
    // Activities (events and realms) in Chapter 7, the third event of a day in Chapter 15.
    int32_t min_chapter;  // kRetired: no longer picked, kept for a day that already had it
};
using WeeklyDefinition = DailyDefinition;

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
    if (hero_id == 4004) return 3;
    if (hero_id == 4005) return 4;
    return -1;
}

inline const std::array<DailyDefinition, kDailyPoolSize>& daily_pool() {
    static const std::array<DailyDefinition, kDailyPoolSize> kPool = {{
        // Positions 0..41 keep the order of the version 1 state.
        {0, "d_kills_100", "sword", "Caçador Rápido", "Quick Hunter", "Abata 100 inimigos em partidas válidas", "Defeat 100 enemies in valid runs", 100, 0, Goal::Kills, ChallengeGroup::Combat, kRetired},
        {1, "d_kills_200", "sword", "Caçador do Dia", "Daily Hunter", "Abata 200 inimigos em partidas válidas", "Defeat 200 enemies in valid runs", 200, 0, Goal::Kills, ChallengeGroup::Combat, 1},
        {2, "d_kills_350", "sword", "Fúria Ninja", "Ninja Fury", "Abata 350 inimigos em partidas válidas", "Defeat 350 enemies in valid runs", 350, 1, Goal::Kills, ChallengeGroup::Combat, 3},
        {3, "d_elites_5", "sword", "Caça-Elites", "Elite Hunter", "Abata 5 inimigos de elite", "Defeat 5 elite enemies", 5, 0, Goal::Elites, ChallengeGroup::Combat, 1},
        {4, "d_elites_12", "sword", "Expurgo de Elites", "Elite Purge", "Abata 12 inimigos de elite", "Defeat 12 elite enemies", 12, 1, Goal::Elites, ChallengeGroup::Combat, 4},
        {5, "d_boss_1", "boss", "Desafio do Chefe", "Boss Challenge", "Derrote 1 chefe de capítulo", "Defeat 1 chapter boss", 1, 0, Goal::Bosses, ChallengeGroup::Combat, 1},
        {6, "d_boss_2", "boss", "Exterminador", "Boss Slayer", "Derrote 2 chefes de capítulo", "Defeat 2 chapter bosses", 2, 1, Goal::Bosses, ChallengeGroup::Combat, 1},
        {7, "d_boss_3", "boss", "Terror dos Chefes", "Boss Bane", "Derrote 3 chefes de capítulo", "Defeat 3 chapter bosses", 3, 2, Goal::Bosses, ChallengeGroup::Combat, 4},
        {8, "d_clear_1", "star", "Vitória Diária", "Daily Clear", "Vença 1 capítulo", "Clear 1 chapter", 1, 0, Goal::Clears, ChallengeGroup::Combat, kRetired},
        {9, "d_clear_2", "star", "Avanço Firme", "Steady Advance", "Vença 2 capítulos", "Clear 2 chapters", 2, 1, Goal::Clears, ChallengeGroup::Combat, 1},
        {10, "d_clear_3", "star", "Maratona Ninja", "Ninja Marathon", "Vença 3 capítulos", "Clear 3 chapters", 3, 2, Goal::Clears, ChallengeGroup::Combat, 3},
        {11, "d_reach_boss_2", "boss", "Até o Fim", "All the Way", "Chegue ao chefe em 2 partidas", "Reach the boss in 2 runs", 2, 0, Goal::ReachBoss, ChallengeGroup::Combat, 1},
        {12, "d_score_10k", "star", "Alta Pontuação", "High Score", "Vença 1 partida com 10.000+ pontos", "Clear 1 run with 10,000+ score", 1, 1, Goal::Score, ChallengeGroup::Combat, 3},
        {13, "d_norevive_1", "shield", "Sem Queda", "No Fall", "Vença 1 capítulo sem usar renascimento", "Clear 1 chapter without reviving", 1, 0, Goal::NoRevive, ChallengeGroup::Skill, 1},
        {14, "d_norevive_2", "shield", "Inabalável", "Unshakable", "Vença 2 capítulos sem usar renascimento", "Clear 2 chapters without reviving", 2, 1, Goal::NoRevive, ChallengeGroup::Skill, 3},
        {15, "d_lowhit5_1", "shield", "Reflexos Afiados", "Sharp Reflexes", "Vença 1 capítulo levando até 5 golpes", "Clear 1 chapter taking at most 5 hits", 1, 1, Goal::LowHit5, ChallengeGroup::Skill, 3},
        {16, "d_lowhit3_1", "shield", "Esquiva Ninja", "Ninja Dodge", "Vença 1 capítulo levando até 3 golpes", "Clear 1 chapter taking at most 3 hits", 1, 2, Goal::LowHit3, ChallengeGroup::Skill, 6},
        {17, "d_nohit_1", "shield", "Corrida Perfeita", "Flawless Run", "Vença 1 capítulo sem levar nenhum golpe", "Clear 1 chapter taking zero hits", 1, 2, Goal::NoHit, ChallengeGroup::Skill, 10},
        {18, "d_speed_240", "sword", "Passo Veloz", "Swift Step", "Vença 1 capítulo em menos de 4 minutos", "Clear 1 chapter in under 4 minutes", 1, 1, Goal::Under4Min, ChallengeGroup::Skill, 2},
        {19, "d_speed_180", "sword", "Relâmpago", "Lightning Run", "Vença 1 capítulo em menos de 3 minutos", "Clear 1 chapter in under 3 minutes", 1, 2, Goal::Under3Min, ChallengeGroup::Skill, 3},
        {20, "d_comeback_1", "shield", "Volta por Cima", "Comeback", "Vença 1 capítulo após renascer", "Clear 1 chapter after reviving", 1, 0, Goal::Comeback, ChallengeGroup::Skill, kRetired},
        {21, "d_streak_2", "star", "Embalado", "On a Roll", "Vença 2 capítulos seguidos", "Win 2 chapters in a row", 1, 1, Goal::Streak2, ChallengeGroup::Skill, 1},
        {22, "d_kills_run_80", "sword", "Limpeza Geral", "Clean Sweep", "Abata 80+ inimigos em uma única partida", "Defeat 80+ enemies in a single run", 1, 0, Goal::RunKills80, ChallengeGroup::Skill, 2},
        {23, "d_ground_coins", "star", "Catador de Ouro", "Coin Collector", "Colete moedas do chão em 1 vitória", "Collect ground coins in 1 victory", 1, 0, Goal::GroundCoins, ChallengeGroup::Skill, kRetired},
        {24, "d_big_hit", "sword", "Golpe Certeiro", "Heavy Strike", "Acerte um golpe de 5.000+ de dano", "Land a 5,000+ damage hit", 1, 0, Goal::BigHit, ChallengeGroup::Skill, 5},
        {25, "d_weapon_win", "sword", "Treino de Arma", "Weapon Practice", "Vença 1 capítulo com arma equipada", "Clear 1 chapter with a weapon equipped", 1, 0, Goal::WeaponWin, ChallengeGroup::Skill, 2},
        {26, "d_chest_1", "star", "Caçador de Tesouros", "Treasure Seeker", "Abra 1 baú na Loja", "Open 1 chest in the Shop", 1, 0, Goal::Chest, ChallengeGroup::Forge, 2},
        {27, "d_chest_3", "star", "Saques do Dia", "Daily Loot", "Abra 3 baús na Loja", "Open 3 chests in the Shop", 3, 1, Goal::Chest, ChallengeGroup::Forge, 3},
        {28, "d_chest_bronze", "star", "Baú Simples", "Simple Chest", "Abra 1 Baú Simples na Loja", "Open 1 Simple Chest in the Shop", 1, 0, Goal::ChestSimple, ChallengeGroup::Forge, 2},
        {29, "d_chest_rare", "star", "Baú Precioso", "Precious Chest", "Abra 1 baú de Equipamentos ou de Armas", "Open 1 Equipment or Weapon chest", 1, 1, Goal::ChestRare, ChallengeGroup::Forge, 5},
        {30, "d_upgrade_1", "star", "Ferreiro", "Blacksmith", "Melhore 1 equipamento", "Upgrade 1 equipment piece", 1, 0, Goal::Upgrade, ChallengeGroup::Forge, kRetired},
        {31, "d_upgrade_3", "star", "Forja Quente", "Hot Forge", "Suba 3 níveis de armas ou equipamentos", "Raise weapons or equipment by 3 levels", 3, 0, Goal::Upgrade, ChallengeGroup::Forge, 2},
        {32, "d_fuse_1", "star", "Alquimia de Forja", "Forge Fusion", "Faça 1 fusão de equipamento", "Fuse 1 equipment piece", 1, 1, Goal::Fuse, ChallengeGroup::Forge, 4},
        {33, "d_recycle_1", "star", "Reciclador", "Recycler", "Recicle 1 equipamento", "Recycle 1 equipment piece", 1, 0, Goal::Recycle, ChallengeGroup::Forge, 3},
        {34, "d_talent_1", "star", "Treinamento", "Training", "Compre 1 talento", "Upgrade 1 talent", 1, 0, Goal::Talent, ChallengeGroup::Forge, 2},
        {35, "d_hangup_1", "star", "Colheita", "Idle Harvest", "Colete a recompensa de Inatividade", "Claim HangUp idle rewards", 1, 0, Goal::HangUp, ChallengeGroup::Forge, 3},
        {36, "d_shop_daily", "star", "Ouro do Dia", "Daily Gold", "Resgate o ouro diário na Loja", "Claim daily gold in the Shop", 1, 0, Goal::ShopDaily, ChallengeGroup::Forge, 2},
        {37, "d_hero_up", "star", "Evolução de Herói", "Hero Growth", "Suba nível ou estrela de um herói", "Level up or star up a hero", 1, 0, Goal::HeroUp, ChallengeGroup::Forge, 6},
        {38, "d_forge_any", "star", "Oficina Ativa", "Busy Workshop", "Melhore, funda ou recicle 2 equipamentos", "Upgrade, fuse, or recycle 2 pieces", 2, 0, Goal::Forge, ChallengeGroup::Forge, 3},
        {39, "d_pact_win_1", "pact", "Pacto Selado", "Sealed Pact", "Vença 1 capítulo com pelo menos 1 Pacto ativo", "Clear 1 chapter with at least 1 Pact active", 1, 1, Goal::Pact, ChallengeGroup::Combat, kPactUnlockChapter},
        {40, "d_pact_multi_1", "pact", "Aposta Alta", "High Stakes", "Vença 1 capítulo com 2+ Pactos ativos", "Clear 1 chapter with 2+ Pacts active", 1, 2, Goal::PactTwo, ChallengeGroup::Skill, kPactUnlockChapter},
        {41, "d_pact_hardcore_1", "pact", "Sem Segunda Chance", "No Second Chance", "Vença 1 capítulo com o Pacto Hardcore ativo", "Clear 1 chapter with the Hardcore Pact active", 1, 2, Goal::PactHardcore, ChallengeGroup::Forge, kPactUnlockChapter},
        {42, "d_kills_600", "sword", "Exército de Um", "Army of One", "Abata 600 inimigos em partidas válidas", "Defeat 600 enemies in valid runs", 600, 2, Goal::Kills, ChallengeGroup::Combat, 8},
        {43, "d_kills_run_120", "sword", "Tempestade de Lâminas", "Blade Storm", "Abata 120+ inimigos em uma única partida", "Defeat 120+ enemies in a single run", 1, 1, Goal::RunKills120, ChallengeGroup::Combat, 5},
        {44, "d_front_1", "star", "Linha de Frente", "Front Line", "Vença 1 vez nos 2 capítulos mais avançados que você abriu", "Win 1 time in the 2 furthest chapters you have opened", 1, 1, Goal::Front, ChallengeGroup::Combat, 3},
        {45, "d_front_2", "star", "Sem Recuar", "No Retreat", "Vença 2 vezes nos 2 capítulos mais avançados que você abriu", "Win 2 times in the 2 furthest chapters you have opened", 2, 2, Goal::Front, ChallengeGroup::Combat, 5},
        {46, "d_norevive_3", "shield", "Fôlego de Aço", "Iron Lungs", "Vença 3 capítulos sem usar renascimento", "Clear 3 chapters without reviving", 3, 2, Goal::NoRevive, ChallengeGroup::Skill, 5},
        {47, "d_lowhit5_2", "shield", "Olho no Perigo", "Eyes on Danger", "Vença 2 capítulos levando até 5 golpes em cada", "Clear 2 chapters taking at most 5 hits in each", 2, 2, Goal::LowHit5, ChallengeGroup::Skill, 6},
        {48, "d_streak_3", "star", "Trinca de Vitórias", "Hat Trick", "Vença 3 capítulos seguidos", "Win 3 chapters in a row", 1, 2, Goal::Streak3, ChallengeGroup::Skill, 4},
        {49, "d_speed_240_2", "sword", "Contra o Relógio", "Against the Clock", "Vença 2 capítulos em menos de 4 minutos cada", "Clear 2 chapters in under 4 minutes each", 2, 2, Goal::Under4Min, ChallengeGroup::Skill, 4},
        {50, "d_upgrade_10", "star", "Dia de Oficina", "Workshop Day", "Suba 10 níveis de armas ou equipamentos", "Raise weapons or equipment by 10 levels", 10, 1, Goal::Upgrade, ChallengeGroup::Forge, 3},
        {51, "d_upgrade_20", "star", "Forja sem Descanso", "Restless Forge", "Suba 20 níveis de armas ou equipamentos", "Raise weapons or equipment by 20 levels", 20, 2, Goal::Upgrade, ChallengeGroup::Forge, 8},
        {52, "d_forge_5", "star", "Mãos à Obra", "Hands On", "Melhore, funda ou recicle 5 vezes", "Upgrade, fuse, or recycle 5 times", 5, 0, Goal::Forge, ChallengeGroup::Forge, 4},
        {53, "d_event_1", "star", "Hora do Evento", "Event Time", "Jogue 1 vez em Atividades › Eventos", "Play 1 time in Activities › Events", 1, 0, Goal::Event, ChallengeGroup::Event, 7},
        {54, "d_event_3", "star", "Agenda Cheia", "Full Schedule", "Jogue 3 vezes em Atividades › Eventos", "Play 3 times in Activities › Events", 3, 1, Goal::Event, ChallengeGroup::Event, 15},
        {55, "d_secret_1", "star", "Porta Secreta", "Secret Door", "Vença 1 fase em Atividades › Reino Secreto", "Clear 1 stage in Activities › Secret Realm", 1, 1, Goal::Secret, ChallengeGroup::Event, 7},
        {56, "d_secret_2", "star", "Explorador de Reinos", "Realm Explorer", "Vença 2 fases em Atividades › Reino Secreto", "Clear 2 stages in Activities › Secret Realm", 2, 2, Goal::Secret, ChallengeGroup::Event, 8},
    }};
    return kPool;
}

inline const std::array<WeeklyDefinition, kWeeklyPoolSize>& weekly_pool() {
    static const std::array<WeeklyDefinition, kWeeklyPoolSize> kPool = {{
        {0, "w_kills_2500", "sword", "Semana de Caça", "Hunting Week", "Abata 2.500 inimigos", "Defeat 2,500 enemies", 2500, 1, Goal::Kills, ChallengeGroup::Combat, 1},
        {1, "w_clears_12", "star", "Doze Vitórias", "Twelve Wins", "Vença 12 capítulos", "Clear 12 chapters", 12, 1, Goal::Clears, ChallengeGroup::Combat, 1},
        {2, "w_elites_40", "sword", "Lista de Procurados", "Wanted List", "Abata 40 inimigos de elite", "Defeat 40 elite enemies", 40, 1, Goal::Elites, ChallengeGroup::Combat, 3},
        {3, "w_front_5", "star", "Abrindo Caminho", "Breaking Through", "Vença 5 vezes nos 2 capítulos mais avançados que você abriu", "Win 5 times in the 2 furthest chapters you have opened", 5, 2, Goal::Front, ChallengeGroup::Combat, 3},
        {4, "w_norevive_8", "shield", "Coração Firme", "Steady Heart", "Vença 8 capítulos sem usar renascimento", "Clear 8 chapters without reviving", 8, 1, Goal::NoRevive, ChallengeGroup::Skill, 1},
        {5, "w_lowhit5_5", "shield", "Dança das Lâminas", "Dance of Blades", "Vença 5 capítulos levando até 5 golpes em cada", "Clear 5 chapters taking at most 5 hits in each", 5, 2, Goal::LowHit5, ChallengeGroup::Skill, 5},
        {6, "w_speed_6", "sword", "Semana Relâmpago", "Lightning Week", "Vença 6 capítulos em menos de 4 minutos cada", "Clear 6 chapters in under 4 minutes each", 6, 1, Goal::Under4Min, ChallengeGroup::Skill, 3},
        {7, "w_pact_4", "pact", "Palavra Cumprida", "Word Kept", "Vença 4 capítulos com pelo menos 1 Pacto ativo", "Clear 4 chapters with at least 1 Pact active", 4, 2, Goal::Pact, ChallengeGroup::Skill, kPactUnlockChapter},
        {8, "w_dailies_18", "star", "Rotina de Mestre", "Master's Routine", "Resgate 18 desafios diários", "Claim 18 daily challenges", 18, 1, Goal::DailyDone, ChallengeGroup::Forge, 1},
        {9, "w_upgrade_40", "star", "Arsenal em Dia", "Arsenal in Shape", "Suba 40 níveis de armas ou equipamentos", "Raise weapons or equipment by 40 levels", 40, 1, Goal::Upgrade, ChallengeGroup::Forge, 3},
        {10, "w_event_8", "star", "Temporada de Eventos", "Event Season", "Jogue 8 vezes em Atividades › Eventos", "Play 8 times in Activities › Events", 8, 1, Goal::Event, ChallengeGroup::Event, 7},
        {11, "w_secret_5", "star", "Senhor dos Reinos", "Lord of the Realms", "Vença 5 fases em Atividades › Reino Secreto", "Clear 5 stages in Activities › Secret Realm", 5, 2, Goal::Secret, ChallengeGroup::Event, 8},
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

        // ---- 8. Version 2 of the state (5 families), appended after index 53 ----
        KINJA_ACH_HERO("a_hero_4", "Caminho do Herói IV", "Hero Path IV", "Vitórias com o 4º Herói", "Clears with 4th Hero", 3),
        KINJA_ACH_HERO("a_hero_5", "Caminho do Herói V",  "Hero Path V",  "Vitórias com o 5º Herói", "Clears with 5th Hero", 4),
        KINJA_ACH_STAT("a_events", "career", "star", "Alma da Festa", "Life of the Party", "Partidas jogadas em Atividades › Eventos", "Runs played in Activities › Events", EventRuns, 5,
            {1, {0, 0}, {0, 0}}, {10, {40001, 1}, {0, 0}}, {35, {40001, 3}, {1002, 1}},
            {100, {40001, 6}, {1002, 2}}, {250, {40001, 12}, {1002, 4}}),
        KINJA_ACH_STAT("a_secrets", "progress", "star", "Desvendador de Reinos", "Realm Unraveler", "Fases vencidas em Atividades › Reino Secreto", "Stages cleared in Activities › Secret Realm", SecretClears, 5,
            {1, {0, 0}, {0, 0}}, {10, {40001, 2}, {0, 0}}, {30, {40001, 4}, {1002, 1}},
            {80, {40001, 8}, {1002, 2}}, {200, {40001, 14}, {1002, 4}}),
        KINJA_ACH_STAT("a_weeklies", "career", "star", "Compromisso Semanal", "Weekly Commitment", "Desafios semanais resgatados", "Weekly challenges claimed", WeekliesCompleted, 4,
            {1, {40001, 1}, {0, 0}}, {10, {40001, 4}, {1002, 1}}, {30, {40001, 8}, {1002, 3}},
            {75, {40001, 15}, {1002, 5}}, {0, {0, 0}, {0, 0}}),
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

// The three challenges a version 1 state had on that day.
inline std::array<int32_t, kV1DailySlotCount> v1_dailies(int32_t yyyymmdd, bool pacts_open) {
    uint32_t h = static_cast<uint32_t>(yyyymmdd) * 2654435761u;
    h ^= (h >> 13);
    h *= 1597334677u;
    const int32_t other = static_cast<int32_t>(static_cast<uint32_t>(yyyymmdd) % 13u);
    std::array<int32_t, kV1DailySlotCount> out{};
    for (int32_t i = 0; i < kV1DailySlotCount; ++i, h /= kV1DailyPerCategory) {
        const int32_t r = static_cast<int32_t>(h % kV1DailyPerCategory);
        out[static_cast<size_t>(i)] = r < 13 ? 13 * i + r : pacts_open ? 39 + i : 13 * i + other;
    }
    return out;
}

constexpr int32_t kCommonTalentCap = 210, kBlueTalentCap = 26;

// Can this profile do it today?
inline bool challenge_fits(const DailyDefinition& d, const ChallengesState& s) {
    if (s.stat(ChallengeStat::MaxChapter) < d.min_chapter) return false;
    if (d.goal == Goal::Talent && s.stat(ChallengeStat::CommonTalents) >= kCommonTalentCap &&
        s.stat(ChallengeStat::BlueTalents) >= kBlueTalentCap) return false;
    return true;
}

// Fills the slots from `from` on: one challenge of each group in `groups` (a mask), never two with the same goal, and
// none of the previous day or week while there is another.
template <size_t Slots, size_t Pool>
void pick_challenges(const std::array<DailyDefinition, Pool>& pool, const ChallengesState& s, uint32_t seed,
                     const std::array<uint32_t, Slots>& groups, const std::array<int32_t, Slots>& previous,
                     size_t from, std::array<int32_t, Slots>& out) {
    for (size_t slot = from; slot < Slots; ++slot) {
        std::vector<int32_t> found;
        for (int round = 0; round < 4 && found.empty(); ++round) {  // 1: any group; 2: also the previous ones; 3: both
            for (size_t i = 0; i < Pool; ++i) {
                const DailyDefinition& d = pool[i];
                bool ok = challenge_fits(d, s) && (round % 2 || (groups[slot] >> static_cast<int>(d.group) & 1u));
                for (size_t k = 0; ok && k < slot; ++k) ok = pool[static_cast<size_t>(out[k])].goal != d.goal;
                for (size_t k = 0; ok && round < 2 && k < Slots; ++k) ok = previous[k] != static_cast<int32_t>(i);
                if (ok) found.push_back(static_cast<int32_t>(i));
            }
        }
        seed = (seed ^ (seed >> 15)) * 2246822519u + 2654435761u;
        out[slot] = found.empty() ? 0 : found[(seed ^ (seed >> 16)) % found.size()];
    }
}

constexpr uint32_t group_bit(ChallengeGroup g) { return 1u << static_cast<int>(g); }

inline void pick_dailies(ChallengesState& s, const std::array<int32_t, kDailySlotCount>& previous, size_t from = 0) {
    const uint32_t c = group_bit(ChallengeGroup::Combat), k = group_bit(ChallengeGroup::Skill);
    pick_challenges<kDailySlotCount>(daily_pool(), s, static_cast<uint32_t>(s.daily_day) * 2654435761u,
        {c, k, group_bit(ChallengeGroup::Forge), group_bit(ChallengeGroup::Event), c | k}, previous, from, s.daily_ids);
}

inline void pick_weeklies(ChallengesState& s, const std::array<int32_t, kWeeklySlotCount>& previous) {
    pick_challenges<kWeeklySlotCount>(weekly_pool(), s, static_cast<uint32_t>(s.week_day) * 1597334677u,
        {group_bit(ChallengeGroup::Combat), group_bit(ChallengeGroup::Skill),
         group_bit(ChallengeGroup::Forge) | group_bit(ChallengeGroup::Event)}, previous, 0, s.weekly_ids);
}

inline int32_t scaled_daily_gold(int32_t max_chapter) {
    const int32_t ch = std::max<int32_t>(1, std::min<int32_t>(max_chapter, 150));
    // A sixth of it in Chapter 1, all of it from Chapter 11: the first upgrades cost a few hundred.
    return (15000 + (ch - 1) * 3000) / 100 * (std::min<int32_t>(ch, 11) + 1) / 12 * 100;
}

// Gold, scrolls of each kind and account EXP for a challenge. The five of a day pay about one level of each of the six
// pieces a player of that chapter wears; quick / medium / hard pay 1 / 1.5 / 2 (gold 1 / 1.25 / 1.5). EXP: one to two wins.
inline std::vector<ChallengeRewardEntry> training_pack(int32_t effort, int32_t max_chapter, int32_t times = 1) {
    const int32_t ch = std::max<int32_t>(1, std::min<int32_t>(max_chapter, 150));
    const int32_t e = std::max<int32_t>(0, std::min<int32_t>(effort, 2));
    std::vector<ChallengeRewardEntry> out;
    out.push_back({101, scaled_daily_gold(ch) / 4 * (4 + e) * times});
    // The scrolls set how fast the gear grows, and the gear how far the player gets. After Chapter 50 they grow half as
    // fast (user decision, 31/12/2026), so that a good player does not finish the game too early.
    const int32_t base = 2 + std::min<int32_t>(ch, 50) / 10 + (std::max<int32_t>(ch, 50) - 50) / 20;
    const int32_t scrolls = (base * (2 + e) + 1) / 2 * times;
    for (int32_t id = 20001; id <= 20006; ++id) out.push_back({id, scrolls});
    const int32_t exp = (620 + 124 * (ch - 1)) * (std::min<int32_t>(ch, 11) + 9) / 20;  // half in Chapter 1
    out.push_back({104, exp / 2 * (2 + e) * times});
    return out;
}

inline std::vector<ChallengeRewardEntry> daily_rewards_for(int32_t daily_index, int32_t max_chapter) {
    if (daily_index < 0 || daily_index >= kDailyPoolSize) return {};
    const DailyDefinition& d = daily_pool()[static_cast<size_t>(daily_index)];
    auto out = training_pack(d.effort, max_chapter);
    if (d.goal == Goal::HangUp || d.goal == Goal::ShopDaily || d.goal == Goal::HeroUp) out.push_back({6001, 300});
    if (d.effort == 2) out.push_back({40001, 1});
    return out;
}

inline std::vector<ChallengeRewardEntry> daily_bonus_rewards(int32_t max_chapter) {
    auto out = training_pack(1, max_chapter);
    out.push_back({40001, 2});
    out.push_back({1002, 1});
    return out;
}

inline std::vector<ChallengeRewardEntry> weekly_rewards_for(int32_t weekly_index, int32_t max_chapter) {
    if (weekly_index < 0 || weekly_index >= kWeeklyPoolSize) return {};
    const int32_t effort = weekly_pool()[static_cast<size_t>(weekly_index)].effort;
    auto out = training_pack(effort, max_chapter, 4);
    out.push_back({40001, effort + 1});
    out.push_back({1002, 1});
    return out;
}

// The crystals and keys of the tier tell how hard it is; gold, scrolls and EXP follow them. One win of Chapter 1 meets
// some ten easy tiers at once, so the first two ranks pay little.
inline std::vector<ChallengeRewardEntry> achievement_rewards(const AchievementTier& tier) {
    int32_t crystals = 0, keys = 0;
    for (const auto& r : {tier.r1, tier.r2}) {
        if (r.item_id == 40001) crystals += r.amount;
        if (r.item_id == 1002) keys += r.amount;
    }
    const int32_t by_crystal = crystals >= 10 ? 4 : crystals >= 6 ? 3 : crystals >= 3 ? 2 : crystals >= 1 ? 1 : 0;
    const int32_t by_key = keys >= 4 ? 4 : keys >= 2 ? 3 : keys >= 1 ? 2 : 0;
    const size_t rank = static_cast<size_t>(std::max(by_crystal, by_key));
    static constexpr std::array<int32_t, 5> kGold = {1000, 3000, 20000, 150000, 400000}, kScrolls = {1, 1, 4, 15, 30},
                                            kExp = {50, 150, 1000, 12000, 30000};
    std::vector<ChallengeRewardEntry> out = {{101, kGold[rank]}};
    for (int32_t id = 20001; id <= 20006; ++id) out.push_back({id, kScrolls[rank]});
    out.push_back({104, kExp[rank]});
    for (const auto& r : {tier.r1, tier.r2})
        if (r.item_id == 40001 || r.item_id == 1002 || r.item_id == 6001) out.push_back(r);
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

// Days from 1970-01-01, a Thursday.
inline int64_t calendar_days(int32_t yyyymmdd) {
    const int64_t m = yyyymmdd / 100 % 100, d = yyyymmdd % 100, y = yyyymmdd / 10000 - (m <= 2);
    const int64_t era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

inline int32_t week_days_left(int32_t yyyymmdd) { return static_cast<int32_t>(7 - (calendar_days(yyyymmdd) + 3) % 7); }

// Monday of the week of a date, both YYYYMMDD.
inline int32_t week_monday(int32_t yyyymmdd) {
    int64_t n = calendar_days(yyyymmdd);
    n -= (n + 3) % 7;
    n += 719468;
    const int64_t era = n / 146097, doe = n - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    const int64_t d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9, y = yoe + era * 400 + (m <= 2);
    return static_cast<int32_t>(y * 10000 + m * 100 + d);
}

// A new day or week picks its challenges; the ones of the current one stay, whatever the player opens meanwhile.
inline void ensure_daily_day(ChallengesState& state, int32_t yyyymmdd) {
    if (!valid_daily_day(yyyymmdd)) return;
    if (state.daily_day != yyyymmdd) {
        auto previous = state.daily_ids;
        if (state.daily_day == 0) previous.fill(-1);
        state.daily_day = yyyymmdd;
        state.daily_bonus_claimed = false;
        state.daily_progress.fill(0);
        state.daily_claimed.fill(false);
        pick_dailies(state, previous);
    }
    const int32_t monday = week_monday(yyyymmdd);
    if (state.week_day != monday) {
        auto previous = state.weekly_ids;
        if (state.week_day == 0) previous.fill(-1);
        state.week_day = monday;
        state.weekly_progress.fill(0);
        state.weekly_claimed.fill(false);
        pick_weeklies(state, previous);
    }
}

inline void advance(ChallengesState& state, Goal goal, int64_t amount) {
    if (amount <= 0 || !valid_daily_day(state.daily_day)) return;
    const auto move = [&](const auto& pool, const auto& ids, auto& progress) {
        for (size_t i = 0; i < ids.size(); ++i) {
            const auto& d = pool[static_cast<size_t>(ids[i])];
            if (d.goal == goal) progress[i] = static_cast<int32_t>(std::min<int64_t>(progress[i] + amount, d.target));
        }
    };
    move(daily_pool(), state.daily_ids, state.daily_progress);
    move(weekly_pool(), state.weekly_ids, state.weekly_progress);
}

inline void raise_stat_max(ChallengesState& state, ChallengeStat s, int64_t value, int64_t cap) {
    if (value > state.stat(s) && value <= cap) state.stat(s) = value;
}

inline void sync_profile_snapshots(ChallengesState& state, int32_t max_chapter, int32_t account_level,
                                   int32_t common_talents, int32_t blue_talents,
                                   int32_t heroes_owned, int32_t max_hero_level, int32_t max_hero_star,
                                   int32_t max_equip_quality) {
    raise_stat_max(state, ChallengeStat::MaxChapter, max_chapter, 1000);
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
            advance(state, Goal::ReachBoss, 1);
        }
        if (ev.kills > 0) {
            state.stat(ChallengeStat::TotalKills) += ev.kills;
            raise_stat_max(state, ChallengeStat::BestKillsInRun, ev.kills, INT32_MAX);
            advance(state, Goal::Kills, ev.kills);
            if (ev.kills >= 80) advance(state, Goal::RunKills80, 1);
            if (ev.kills >= 120) advance(state, Goal::RunKills120, 1);
        }
        if (ev.elites_killed > 0) {
            state.stat(ChallengeStat::TotalElites) += ev.elites_killed;
            advance(state, Goal::Elites, ev.elites_killed);
        }
        if (ev.bosses_killed > 0) {
            state.stat(ChallengeStat::TotalBosses) += ev.bosses_killed;
            advance(state, Goal::Bosses, ev.bosses_killed);
        }
        if (ev.best_single_hit > 0) {
            raise_stat_max(state, ChallengeStat::BestSingleHit, ev.best_single_hit, INT64_MAX / 10);
            if (ev.best_single_hit >= 5000) advance(state, Goal::BigHit, 1);
        }
    }
    if (ev.won) {
        state.stat(ChallengeStat::TotalClears) += 1;
        state.stat(ChallengeStat::CurrentWinStreak) += 1;
        raise_stat_max(state, ChallengeStat::BestWinStreak, state.stat(ChallengeStat::CurrentWinStreak), INT32_MAX);
        if (ev.chapter >= state.stat(ChallengeStat::MaxChapter) - 1) advance(state, Goal::Front, 1);
        raise_stat_max(state, ChallengeStat::MaxChapter, ev.chapter, 1000);
        if (ev.score > 0) {
            raise_stat_max(state, ChallengeStat::BestScore, ev.score, INT64_MAX / 10);
            if (ev.score >= 10000) advance(state, Goal::Score, 1);
        }
        if (ev.ground_coins > 0) {
            state.stat(ChallengeStat::GroundCoins) += ev.ground_coins;
            advance(state, Goal::GroundCoins, 1);
        }
        advance(state, Goal::Clears, 1);
        if (state.stat(ChallengeStat::CurrentWinStreak) >= 2) advance(state, Goal::Streak2, 1);
        if (state.stat(ChallengeStat::CurrentWinStreak) >= 3) advance(state, Goal::Streak3, 1);

        if (ev.revives_used == 0) {
            state.stat(ChallengeStat::NoReviveClears) += 1;
            state.stat(ChallengeStat::CurrentNoReviveStreak) += 1;
            raise_stat_max(state, ChallengeStat::BestNoReviveStreak,
                           state.stat(ChallengeStat::CurrentNoReviveStreak), INT32_MAX);
            advance(state, Goal::NoRevive, 1);
        } else {
            state.stat(ChallengeStat::CurrentNoReviveStreak) = 0;
            state.stat(ChallengeStat::ComebackClears) += 1;
            advance(state, Goal::Comeback, 1);
        }

        if (ev.hits_taken == 0) {
            state.stat(ChallengeStat::NoHitClears) += 1;
            advance(state, Goal::NoHit, 1);
        }
        if (ev.hits_taken >= 0 && ev.hits_taken <= kLowHit3Threshold) {
            state.stat(ChallengeStat::LowHit3Clears) += 1;
            advance(state, Goal::LowHit3, 1);
        }
        if (ev.hits_taken >= 0 && ev.hits_taken <= kLowHit5Threshold) {
            state.stat(ChallengeStat::LowHit5Clears) += 1;
            advance(state, Goal::LowHit5, 1);
        }
        if (ev.duration_seconds > 0 && ev.duration_seconds <= 240) {
            advance(state, Goal::Under4Min, 1);
        }
        if (ev.duration_seconds > 0 && ev.duration_seconds <= kSpeedrunSeconds) {
            state.stat(ChallengeStat::SpeedrunClears) += 1;
            advance(state, Goal::Under3Min, 1);
        }

        const int32_t widx = weapon_mastery_index(ev.weapon_equip_id);
        if (widx >= 0) {
            state.weapon_clears[static_cast<size_t>(widx)] += 1;
            advance(state, Goal::WeaponWin, 1);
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
            advance(state, Goal::Pact, 1);
        }
        if (pacts_active >= 2) {
            advance(state, Goal::PactTwo, 1);
        }
        if (pacts_active >= 3) {
            state.stat(ChallengeStat::PactMultiClears) += 1;
        }
        if (hardcore_win) {
            state.stat(ChallengeStat::PactHardcoreClears) += 1;
            advance(state, Goal::PactHardcore, 1);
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
        advance(state, Goal::ChestSimple, draw_count);
    } else if (chest_id == 115 || chest_id == 108) {
        state.stat(ChallengeStat::DiamondChestsOpened) += draw_count;
        advance(state, Goal::ChestRare, draw_count);
    } else if (chest_id == 102 || chest_id == 116) {
        state.stat(ChallengeStat::WeaponChestsOpened) += draw_count;
        advance(state, Goal::ChestRare, draw_count);
    }
    if (draw_count >= 10) state.stat(ChallengeStat::TenDrawsOpened) += 1;
    if (divine_count > 0) state.stat(ChallengeStat::DivineGearObtained) += divine_count;
    advance(state, Goal::Chest, draw_count);
}

inline void record_equip_upgrade(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipUpgrades) += count;
    advance(state, Goal::Upgrade, count);
    advance(state, Goal::Forge, count);
}

inline void record_equip_fusion(ChallengesState& state, int32_t yyyymmdd, int32_t count, int32_t new_quality = 0) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipFusions) += count;
    raise_stat_max(state, ChallengeStat::MaxEquipQuality, new_quality, 20);
    advance(state, Goal::Fuse, count);
    advance(state, Goal::Forge, count);
}

inline void record_equip_recycle(ChallengesState& state, int32_t yyyymmdd, int32_t count) {
    if (count <= 0) return;
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EquipRecycles) += count;
    advance(state, Goal::Recycle, count);
    advance(state, Goal::Forge, count);
}

inline void record_talent_upgrade(ChallengesState& state, int32_t yyyymmdd, bool is_blue, int32_t new_level) {
    ensure_daily_day(state, yyyymmdd);
    raise_stat_max(state, is_blue ? ChallengeStat::BlueTalents : ChallengeStat::CommonTalents, new_level, 500);
    advance(state, Goal::Talent, 1);
}

inline void record_hangup_claim(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::HangUpClaims) += 1;
    advance(state, Goal::HangUp, 1);
}

inline void record_shop_daily_claim(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::ShopDailyClaims) += 1;
    advance(state, Goal::ShopDaily, 1);
}

inline void record_hero_growth(ChallengesState& state, int32_t yyyymmdd, int32_t owned, int32_t max_level, int32_t max_star) {
    ensure_daily_day(state, yyyymmdd);
    raise_stat_max(state, ChallengeStat::HeroesOwned, owned, 50);
    raise_stat_max(state, ChallengeStat::MaxHeroLevel, max_level, 200);
    raise_stat_max(state, ChallengeStat::MaxHeroStar, max_star, 20);
    advance(state, Goal::HeroUp, 1);
}

// One of the Daily Events (Fugu, Endless Boss, Daily Challenge) played to its end.
inline void record_event_run(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::EventRuns) += 1;
    advance(state, Goal::Event, 1);
}

inline void record_secret_clear(ChallengesState& state, int32_t yyyymmdd) {
    ensure_daily_day(state, yyyymmdd);
    state.stat(ChallengeStat::SecretClears) += 1;
    advance(state, Goal::Secret, 1);
}

inline int32_t completed_daily_count(const ChallengesState& state) {
    if (!valid_daily_day(state.daily_day)) return 0;
    const auto& active = state.daily_ids;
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
    const auto& active = state.daily_ids;
    const int32_t idx = active[slot];
    const int32_t target = daily_pool()[static_cast<size_t>(idx)].target;
    if (state.daily_progress[slot] < target) return false;
    state.daily_claimed[slot] = true;
    state.stat(ChallengeStat::DailiesCompleted) += 1;
    advance(state, Goal::DailyDone, 1);
    const int32_t max_ch = static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter));
    for (const auto& r : daily_rewards_for(idx, max_ch)) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_daily_bonus(ChallengesState& state, ChallengeRewardBundle& out) {
    if (state.daily_bonus_claimed || completed_daily_count(state) < kDailyBonusNeed) return false;
    state.daily_bonus_claimed = true;
    state.stat(ChallengeStat::DailyBonusesClaimed) += 1;
    const int32_t max_ch = static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter));
    for (const auto& r : daily_bonus_rewards(max_ch)) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_weekly(ChallengesState& state, int32_t slot, ChallengeRewardBundle& out) {
    if (slot < 0 || slot >= kWeeklySlotCount || !valid_daily_day(state.week_day)) return false;
    const size_t i = static_cast<size_t>(slot);
    const int32_t idx = state.weekly_ids[i];
    if (state.weekly_claimed[i] || state.weekly_progress[i] < weekly_pool()[static_cast<size_t>(idx)].target) return false;
    state.weekly_claimed[i] = true;
    state.stat(ChallengeStat::WeekliesCompleted) += 1;
    const int32_t max_ch = static_cast<int32_t>(state.stat(ChallengeStat::MaxChapter));
    for (const auto& r : weekly_rewards_for(idx, max_ch)) out.add(r.item_id, r.amount);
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
    for (const auto& r : achievement_rewards(tier)) out.add(r.item_id, r.amount);
    return true;
}

inline bool claim_all_daily(ChallengesState& state, ChallengeRewardBundle& out) {
    bool any = false;
    for (int i = 0; i < kDailySlotCount; ++i) any |= claim_daily(state, i, out);
    any |= claim_daily_bonus(state, out);
    return any;
}

inline bool claim_all_weekly(ChallengesState& state, ChallengeRewardBundle& out) {
    bool any = false;
    for (int i = 0; i < kWeeklySlotCount; ++i) any |= claim_weekly(state, i, out);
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
    const auto& active = state.daily_ids;
    const auto& pool = daily_pool();
    int32_t n = 0;
    for (int i = 0; i < kDailySlotCount; ++i) {
        if (!state.daily_claimed[i] && state.daily_progress[i] >= pool[static_cast<size_t>(active[i])].target) ++n;
    }
    if (!state.daily_bonus_claimed && completed_daily_count(state) >= kDailyBonusNeed) ++n;
    return n;
}

inline int32_t claimable_weekly_count(const ChallengesState& state) {
    if (!valid_daily_day(state.week_day)) return 0;
    int32_t n = 0;
    for (size_t i = 0; i < state.weekly_ids.size(); ++i)
        if (!state.weekly_claimed[i] && state.weekly_progress[i] >= weekly_pool()[static_cast<size_t>(state.weekly_ids[i])].target) ++n;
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
    std::string out = "{\"Version\":" + std::to_string(kChallengesStateVersion);
    const auto add = [&](const char* name) -> std::string& { return out += std::string(",\"") + name + "\":"; };
    const auto flag = [](bool b) { return b ? "true" : "false"; };
    const auto numbers = [&](const char* name, const auto& list) {
        add(name) += "[";
        for (size_t i = 0; i < list.size(); ++i) out += (i ? "," : "") + std::to_string(list[i]);
        out += "]";
    };
    const auto flags = [&](const char* name, const auto& list) {
        add(name) += "[";
        for (size_t i = 0; i < list.size(); ++i) out += std::string(i ? "," : "") + flag(list[i]);
        out += "]";
    };
    add("DailyDay") += std::to_string(s.daily_day);
    add("DailyBonusClaimed") += flag(s.daily_bonus_claimed);
    numbers("DailyIds", s.daily_ids);
    numbers("DailyProgress", s.daily_progress);
    flags("DailyClaimed", s.daily_claimed);
    add("WeekDay") += std::to_string(s.week_day);
    numbers("WeeklyIds", s.weekly_ids);
    numbers("WeeklyProgress", s.weekly_progress);
    flags("WeeklyClaimed", s.weekly_claimed);
    numbers("Stats", s.stats);
    numbers("WeaponClears", s.weapon_clears);
    numbers("HeroClears", s.hero_clears);
    numbers("AchClaimed", s.ach_claimed);
    add("PlayTimeSec") += std::to_string(s.play_time_sec < 0 ? 0 : s.play_time_sec);
    return out + "}\n";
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
    int64_t version = 0, day = 0, week = 0;
    // `count` values of `[...]`, each in 0..max(i); more than the list or fewer is an error, unless a count is in `also`.
    const auto numbers = [&](const char* name, auto& list, size_t count, auto max, std::initializer_list<size_t> also = {}) {
        if (!take(',') || !key(name) || !take('[')) return false;
        size_t n = 0;
        do {
            int64_t v = 0;
            if (n >= count || !number(0, max(n), v)) return false;
            list[n++] = static_cast<typename std::decay_t<decltype(list)>::value_type>(v);
        } while (take(','));
        if (!take(']')) return false;
        return n == count || std::find(also.begin(), also.end(), n) != also.end();
    };
    const auto flags = [&](const char* name, auto& list, size_t count) {
        if (!take(',') || !key(name) || !take('[')) return false;
        for (size_t n = 0; n < count; ++n) {
            bool b = false;
            if ((n > 0 && !take(',')) || !boolean(b)) return false;
            list[n] = b;
        }
        return take(']');
    };
    const auto up_to = [](int64_t v) { return [v](size_t) { return v; }; };
    const auto distinct = [](const auto& list) {
        for (size_t i = 0; i < list.size(); ++i)
            for (size_t k = 0; k < i; ++k) if (list[i] == list[k]) return false;
        return true;
    };
    if (!take('{') || !key("Version") || !number(1, kChallengesStateVersion, version) ||
        !take(',') || !key("DailyDay") || !number(0, 99991231, day) ||
        (day != 0 && !valid_daily_day(static_cast<int32_t>(day))) ||
        !take(',') || !key("DailyBonusClaimed") || !boolean(parsed.daily_bonus_claimed)) return false;
    parsed.daily_day = static_cast<int32_t>(day);
    const bool v1 = version == 1;
    const size_t slots = static_cast<size_t>(v1 ? kV1DailySlotCount : kDailySlotCount);
    if (!v1 && !numbers("DailyIds", parsed.daily_ids, slots, up_to(kDailyPoolSize - 1))) return false;
    if (!numbers("DailyProgress", parsed.daily_progress, slots, up_to(INT32_MAX)) ||
        !flags("DailyClaimed", parsed.daily_claimed, slots)) return false;
    if (!v1) {
        if (!take(',') || !key("WeekDay") || !number(0, 99991231, week) ||
            (week != 0 && !valid_daily_day(static_cast<int32_t>(week))) ||
            !numbers("WeeklyIds", parsed.weekly_ids, kWeeklySlotCount, up_to(kWeeklyPoolSize - 1)) ||
            !numbers("WeeklyProgress", parsed.weekly_progress, kWeeklySlotCount, up_to(INT32_MAX)) ||
            !flags("WeeklyClaimed", parsed.weekly_claimed, kWeeklySlotCount)) return false;
        parsed.week_day = static_cast<int32_t>(week);
        if ((day != 0 && !distinct(parsed.daily_ids)) || (week != 0 && !distinct(parsed.weekly_ids))) return false;
    }
    const auto& cat = achievement_catalog();
    const auto stats_max = up_to(INT64_MAX / 10), count_max = up_to(INT32_MAX);
    const auto tiers = [&](size_t i) { return static_cast<int64_t>(cat[i].tier_count); };
    const bool lists = v1
        ? numbers("Stats", parsed.stats, kV1ChallengeStatCount, stats_max, {kLegacyChallengeStatCount}) &&
          numbers("WeaponClears", parsed.weapon_clears, kWeaponMasteryCount, count_max) &&
          numbers("HeroClears", parsed.hero_clears, kV1HeroMasteryCount, count_max) &&
          numbers("AchClaimed", parsed.ach_claimed, kV1AchievementCount, tiers, {kLegacyAchievementCount})
        : numbers("Stats", parsed.stats, kChallengeStatCount, stats_max) &&
          numbers("WeaponClears", parsed.weapon_clears, kWeaponMasteryCount, count_max) &&
          numbers("HeroClears", parsed.hero_clears, kHeroMasteryCount, count_max) &&
          numbers("AchClaimed", parsed.ach_claimed, kAchievementCount, tiers);
    if (!lists) return false;
    if (parsed.stat(ChallengeStat::MaxChapter) < 1 || parsed.stat(ChallengeStat::MaxChapter) > 1000) return false;
    if (parsed.stat(ChallengeStat::AccountLevel) < 1 || parsed.stat(ChallengeStat::AccountLevel) > 200) return false;
    if (take(',')) {
        int64_t pt = 0;
        if (!key("PlayTimeSec") || !number(0, INT64_MAX / 10, pt)) return false;
        parsed.play_time_sec = pt;
    }
    if (!take('}')) return false;
    ws();
    if (i != json.size()) return false;
    if (v1 && day != 0) {  // the day goes on with its three challenges, and gets two more
        const auto kept = v1_dailies(parsed.daily_day, pacts_unlocked(static_cast<int32_t>(parsed.stat(ChallengeStat::MaxChapter))));
        std::copy(kept.begin(), kept.end(), parsed.daily_ids.begin());
        std::array<int32_t, kDailySlotCount> none;
        none.fill(-1);
        pick_dailies(parsed, none, kept.size());
    }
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
    int32_t week_days_left = 7;
};

inline const char* reward_ui_type(int32_t item_id) {
    switch (item_id) {
        case 101: return "gold";
        case 102: return "gem";
        case 104: return "xp";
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
        "},\"dailyBonus\":{\"need\":" + std::to_string(kDailyBonusNeed) + ",\"claimed\":" + bstr(state.daily_bonus_claimed) +
        ",\"rewards\":" + serialize_ui_rewards(daily_bonus_rewards(max_ch)) +
        "},\"dailies\":[";
    const auto list = [&](const auto& defs, const auto& ids, const auto& progress, const auto& claimed, auto rewards) {
        for (size_t i = 0; i < ids.size(); ++i) {
            if (i > 0) out += ",";
            const auto& def = defs[static_cast<size_t>(ids[i])];
            out += "{\"slot\":" + std::to_string(i) +
                   ",\"id\":\"" + def.id + "\",\"icon\":\"" + def.icon +
                   "\",\"title\":{\"pt\":\"" + def.title_pt + "\",\"en\":\"" + def.title_en +
                   "\"},\"desc\":{\"pt\":\"" + def.desc_pt + "\",\"en\":\"" + def.desc_en +
                   "\"},\"progress\":" + std::to_string(progress[i]) +
                   ",\"target\":" + std::to_string(def.target) +
                   ",\"claimed\":" + bstr(claimed[i]) +
                   ",\"rewards\":" + serialize_ui_rewards(rewards(ids[i], max_ch)) + "}";
        }
    };
    list(pool, state.daily_ids, state.daily_progress, state.daily_claimed, daily_rewards_for);
    out += "],\"weekDays\":" + std::to_string(ctx.week_days_left) + ",\"weeklies\":[";
    list(weekly_pool(), state.weekly_ids, state.weekly_progress, state.weekly_claimed, weekly_rewards_for);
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
            out += "{\"target\":" + std::to_string(def.tiers[t].target) +
                   ",\"rewards\":" + serialize_ui_rewards(achievement_rewards(def.tiers[t])) + "}";
        }
        out += "]}";
    }
    out += "]}";
    return out;
}

} // namespace kinja
