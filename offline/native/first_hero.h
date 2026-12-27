#pragma once
// A new player picks the first hero (assets/ui/first_hero.html) before the login ends.
// The game waits for our local login: with no save at all, account_init_hook leaves it waiting, shows the page and
// finishes the login after the choice, so the save is born with that hero. The others are unlocked with shards,
// hero 1001 included. Included after extra_heroes_runtime.h.

namespace first_hero {

constexpr int32_t kHeroes[] = {1001, 4002, 4003, kinja::kRobinHeroId, kinja::kMageHeroId};
uint32_t waiting = 0;  // GC handle of the PlayerDataManager whose login waits for the choice
bool chosen = false;   // one login per choice

// No save file yet: a first run. An imported backup writes its files before the bridge starts.
inline bool new_profile() {
    DIR* folder = opendir((files_dir + "/offline_save").c_str());
    if (!folder) return errno == ENOENT;
    bool empty = true;
    while (dirent* entry = readdir(folder))
        if (std::strncmp(entry->d_name, "seed_", 5) == 0) { empty = false; break; }
    closedir(folder);
    return empty;
}

inline bool offered(int32_t id) {
    if (std::find(std::begin(kHeroes), std::end(kHeroes), id) == std::end(kHeroes)) return false;
    return extra_heroes::data_ready || (id != kinja::kRobinHeroId && id != kinja::kMageHeroId);
}

inline std::string state(bool failed) {
    std::string ids;
    for (int32_t id : kHeroes) if (offered(id)) ids += (ids.empty() ? "" : ",") + std::to_string(id);
    return "{\"langIdx\":" + std::to_string(current_game_language()) + ",\"heroes\":[" + ids + "]" + (failed ? ",\"failed\":true" : "") + "}";
}

// True: the login waits. Any doubt lets it go on with hero 1001, as before.
inline bool hold_login(Obj pdm) {
    if (!pdm || chosen || !new_profile()) return false;
    {
        Roots roots;
        extra_heroes::prepare(roots);
    }
    if (waiting) api.gchandle_free(waiting);
    waiting = api.gchandle_new(pdm, false);
    if (!waiting) return false;
    challenges_rt::open_overlay_jni("first_hero", state(false), 0, 0, 0, 0, 0, 0, 0);
    LOGI("New profile: the login waits for the first hero");
    return true;
}

// Action 901 of the page, on the Unity thread. The answer goes to the page.
inline std::string choose(int32_t id) {
    Obj pdm = waiting && !chosen ? api.gchandle_get_target(waiting) : nullptr;
    if (!pdm) return "";
    const std::string hero = std::to_string(id), directory = files_dir + "/offline_save";
    // The talents of the first star are filled in at login (repair_legacy_hero_stars).
    const std::string save = "{\"EquipHeroId\":" + hero + ",\"HerosInfo\":[{\"HeroId\":" + hero + ",\"Level\":1,\"Star\":1,\"HeroTalent\":[]}]}";
    if (!offered(id) || (mkdir(directory.c_str(), 0700) != 0 && errno != EEXIST) || !write_file(directory + "/seed_heroes.json", save)) {
        LOGE("First hero %d not saved", id);
        return state(true);
    }
    chosen = true;
    LOGI("First hero: %d", id);
    finish_login(pdm);
    api.gchandle_free(waiting);
    waiting = 0;
    challenges_rt::close_overlay_jni(true);
    return "";
}

// The ability of the hero from the first run (majority vote of 2026-12-27, see FIRST_HERO.md). The game turns the whole
// hero off until function 107 opens, after Chapter 5: the menu, and also the ability and the bonuses in a run. Only
// the four calculations of HeroManager see it open, told apart by where they call from; every screen still sees it closed.
constexpr int32_t kHeroFunction = 107;
using FuncIsOpenOriginal = bool (*)(Obj, int32_t, Method);
FuncIsOpenOriginal original_func_is_open = nullptr;
std::vector<uintptr_t> ability_callers;  // return addresses: CalcGlobalBuff, GetHeroBuffList, CalcHeroPropertyValueWithBuff(FromUI)

[[gnu::noinline]] bool func_is_open_hook(Obj self, int32_t function, Method method) {
    if (function == kHeroFunction) {
        const auto from = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
        for (uintptr_t caller : ability_callers) if (from == caller) return true;
    }
    [[clang::musttail]] return original_func_is_open(self, function, method);
}

}  // namespace first_hero
