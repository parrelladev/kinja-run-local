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

}  // namespace first_hero
