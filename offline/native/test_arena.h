#pragma once
// Test arena: measures how hard the hero hits, the same way every time and faster than real time.
// Part of the test channel (KINJA_OFFLINE_QA_CHANNEL): no normal build has it. Manual: docs/development/QA_CHANNEL.md.
// While it is on: enemies hit by the hero get a huge life that refills, so the first group of the chapter never
// ends; the hero takes no damage; the game clock runs at the chosen speed. Damage is the life the enemy really
// lost, after criticals and every bonus. Included after primordial_runtime.h.

namespace test_arena {

struct Meter { int64_t damage = 0; int32_t hits = 0; };

constexpr int64_t kLife = 20000000000LL;
bool enabled = false;
float speed = 1, started_at = 0, first_hit = 0, last_hit = 0;
std::map<int32_t, Meter> sources;                 // HarmSourceType of the game
std::unordered_map<int32_t, Meter> targets;
Meter main_attack_hits;
int64_t next_tick = 0;
int32_t seed = 0;  // not 0: the same random numbers in every frame, so that the track comes out the same

inline bool same_numbers() {
    Klass k = find_class("UnityEngine", "Random");
    Method m = k ? find_method(k, "InitState", {"System.Int32"}) : nullptr;
    void* args[] = {&seed};
    backup_ui::Ui ui;
    return m && ui.run(m, nullptr, args, "Arena seed");
}
// The Home builds the track of the next run as soon as it opens: build it again, now with the seed.
inline bool rebuild_track(backup_ui::Ui& ui) {
    qa_channel::Game g;
    Obj home = g.screen("UIMainPanel");
    Klass k = find_class("", "UIMainPanel");
    Obj panel = home && k ? ui.comp(home, k) : nullptr;
    return panel && ui.run(find_method(k, "UpdateScenePlatform", {}), panel, nullptr, "Arena track");
}
inline bool full_life(backup_ui::Ui& ui) {
    Klass k = find_class("", "FightDataManager");
    Obj data = k ? singleton(k, ui.roots) : nullptr;
    int32_t much = 1000000000;
    uint8_t no = 0;
    void* args[] = {&much, &no, &no};
    return data && ui.run(primordial::method_by_count(k, "RecoverPlayerHp", 3), data, args, "Arena hero life");
}

inline bool clock_now(backup_ui::Ui& ui, float& now) {
    Klass k = find_class("UnityEngine", "Time");
    return k && primordial::unbox(ui.call(find_method(k, "get_time", {}), nullptr, nullptr, "Arena clock"), now);
}
float run_speed = 1;  // real runs, without the arena: kept until changed; pauses and slow motion of the game are left alone
inline bool set_speed(backup_ui::Ui& ui, float value, bool only_from_normal = false) {
    Klass k = find_class("UnityEngine", "Time");
    float current = 0;
    if (!k || !primordial::unbox(ui.call(find_method(k, "get_timeScale", {}), nullptr, nullptr, "Arena speed"), current)) return false;
    if (current <= 0 || current == value) return true;  // 0 = the game is paused: leave it
    if (only_from_normal && current != 1) return true;
    void* args[] = {&value};
    return ui.run(find_method(k, "set_timeScale", {"System.Single"}), nullptr, args, "Arena speed set");
}

// SWInstanceDataBase is a struct: the getter returns a copy, stored back by the original setter.
inline bool enemy_life(backup_ui::Ui& ui, int32_t id, bool refill, int64_t& hp) {
    Klass cls = find_class("", "GameSceneManager");
    Obj manager = cls ? singleton(cls, ui.roots) : nullptr;
    void* get_args[] = {&id};
    Obj data = manager ? ui.call(primordial::method_by_count(cls, "GetInstanceDataByInstanceId", 1), manager, get_args, "Arena enemy") : nullptr;
    if (!data || !primordial::read_field(data, "HP", "System.Int64", hp)) return false;
    if (!refill || hp <= 0 || hp > kLife / 2) return true;
    hp = kLife;
    for (const char* name : {"MaxHp", "HP"}) api.field_set_value(data, api.class_get_field_from_name(api.object_get_class(data), name), &hp);
    void* set_args[] = {&id, api.object_unbox(data)};
    return ui.run(primordial::method_by_count(cls, "SetInstanceData", 2), manager, set_args, "Arena enemy life");
}

int64_t before_hit(int32_t id) {
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    int64_t hp = 0;
    { backup_ui::Ui ui; if (!enemy_life(ui, id, true, hp)) hp = 0; }
    quiet_invokes = quiet;
    last_error = saved;
    return hp;
}
void after_hit(int32_t id, int64_t before, int32_t source, bool main_attack) {
    if (before <= 0) return;
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    {
        backup_ui::Ui ui;
        int64_t hp = 0;
        float now = 0;
        if (enemy_life(ui, id, false, hp) && hp < before && clock_now(ui, now)) {
            const auto add = [&](Meter& m) { m.damage += before - hp; ++m.hits; };
            add(sources[source]);
            add(targets[id]);
            if (main_attack) add(main_attack_hits);
            if (first_hit == 0) first_hit = now;
            last_hit = now;
        }
    }
    quiet_invokes = quiet;
    last_error = saved;
}
bool on() { return enabled; }

// Enemy attack in percent, outside the arena: what the hero takes from enemies, falls and traps apart.
int32_t enemy_attack = 100;
Meter taken, trap_taken;  // after the percentage
int32_t incoming(int32_t damage, bool force_kill, bool trap) {
    if (force_kill || damage <= 0) return damage;
    if (!trap && enemy_attack != 100) damage = static_cast<int32_t>(std::min<int64_t>(INT32_MAX, int64_t{damage} * enemy_attack / 100));
    Meter& m = trap ? trap_taken : taken;
    m.damage += damage;
    ++m.hits;
    return damage;
}

// Life taken from enemies in a real run, outside the arena, in lives of the target: what the weapon, the rest (hero
// and cards) and the Celestial special each did. Never counts more than the life that was left.
bool split = false;
struct Share { double lives = 0; int32_t hits = 0; };
Share dealt[2][3];  // [boss][weapon, rest, special]
bool share_on() { return split && !enabled; }
inline bool life_of(int32_t id, int64_t& hp, int64_t& max_hp, bool& boss) {
    backup_ui::Ui ui;
    uint8_t flag = 0;
    Klass cls = find_class("", "GameSceneManager");
    Obj manager = cls ? singleton(cls, ui.roots) : nullptr;
    void* args[] = {&id};
    Obj data = manager ? ui.call(primordial::method_by_count(cls, "GetInstanceDataByInstanceId", 1), manager, args, "Arena share") : nullptr;
    if (!data || !primordial::read_field(data, "HP", "System.Int64", hp) || !primordial::read_field(data, "MaxHp", "System.Int64", max_hp)) return false;
    boss = primordial::read_field(data, "IsBoss", "System.Boolean", flag) && flag;
    return true;
}
int64_t share_before(int32_t id) {
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    int64_t hp = 0, max_hp = 0;
    bool boss = false;
    if (!life_of(id, hp, max_hp, boss)) hp = 0;
    quiet_invokes = quiet;
    last_error = saved;
    return hp;
}
void share_after(int32_t id, int64_t before, bool main_attack, bool special) {
    if (before <= 0) return;
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    int64_t hp = 0, max_hp = 0;
    bool boss = false;
    if (life_of(id, hp, max_hp, boss) && max_hp > 0 && hp < before) {
        Share& s = dealt[boss ? 1 : 0][special ? 2 : main_attack ? 0 : 1];
        s.lives += static_cast<double>(before - std::max<int64_t>(hp, 0)) / static_cast<double>(max_hp);
        ++s.hits;
    }
    quiet_invokes = quiet;
    last_error = saved;
}
inline std::string shares() {
    std::ostringstream out;
    out << "{\"ok\":true";
    for (int b = 0; b < 2; ++b) {
        out << (b ? ",\"boss\":{" : ",\"common\":{");
        for (int k = 0; k < 3; ++k)
            out << (k ? "," : "") << (k == 0 ? "\"weapon\"" : k == 1 ? "\"rest\"" : "\"special\"") << ":{\"lives\":" << dealt[b][k].lives << ",\"hits\":" << dealt[b][k].hits << "}";
        out << "}";
    }
    return out.str() + "}";
}

inline void reset(backup_ui::Ui& ui) {
    sources.clear();
    targets.clear();
    main_attack_hits = {};
    first_hit = last_hit = 0;
    clock_now(ui, started_at);
}

inline std::string meter(const Meter& m) { return "{\"damage\":" + std::to_string(m.damage) + ",\"hits\":" + std::to_string(m.hits) + "}"; }

// arena on <speed> | off | seed <number> (on the Home, before Play; until "measure") | reset | measure | read | attack [percent] | dealt [start|stop]
inline std::string command(const std::vector<std::string>& r) {
    backup_ui::Ui ui;
    if (r[1] == "on" || r[1] == "off") {
        enabled = r[1] == "on";
        speed = enabled && r.size() > 2 ? std::min(20.0f, std::max(0.1f, static_cast<float>(std::atof(r[2].c_str())))) : 1.0f;
        set_speed(ui, speed);
        reset(ui);
        return "{\"ok\":true}";
    }
    const auto done = [](bool ok) { return ok ? std::string("{\"ok\":true}") : qa_channel::error(last_error); };
    if (r[1] == "seed" && r.size() > 2) {
        seed = std::atoi(r[2].c_str());
        return done(seed != 0 && same_numbers() && rebuild_track(ui));
    }
    if (r[1] == "measure") {  // chance is free again, and every hero starts with full life
        seed = 0;
        const bool ok = full_life(ui);
        reset(ui);
        return done(ok);
    }
    if (r[1] == "speed" && r.size() > 2) {  // without the arena
        run_speed = std::min(20.0f, std::max(0.1f, static_cast<float>(std::atof(r[2].c_str()))));
        return done(set_speed(ui, run_speed));
    }
    if (r[1] == "attack") {  // without the arena; a number also clears the meters
        if (r.size() > 2) { enemy_attack = std::min(1000, std::max(1, std::atoi(r[2].c_str()))); taken = trap_taken = {}; }
        return "{\"ok\":true,\"percent\":" + std::to_string(enemy_attack) + ",\"enemies\":" + meter(taken) + ",\"traps\":" + meter(trap_taken) + "}";
    }
    if (r[1] == "dealt") {  // without the arena; "start" clears the numbers and begins to count
        if (r.size() > 2) { split = r[2] == "start"; if (split) for (auto& b : dealt) for (auto& k : b) k = {}; }
        return shares();
    }
    if (r[1] == "reset") { reset(ui); return done(true); }
    if (r[1] != "read") return qa_channel::error("arena on|off|seed|reset|measure|read|attack|dealt");
    float now = 0;
    clock_now(ui, now);
    std::string by, each;
    int64_t total = 0;
    for (const auto& s : sources) { by += (by.empty() ? "\"" : ",\"") + std::to_string(s.first) + "\":" + meter(s.second); total += s.second.damage; }
    for (const auto& t : targets) each += (each.empty() ? "" : ",") + meter(t.second);
    std::ostringstream out;
    out << "{\"ok\":true,\"on\":" << (enabled ? "true" : "false") << ",\"seconds\":" << now - started_at << ",\"active\":" << last_hit - first_hit
        << ",\"attack\":" << primordial::hero_attack(ui) << ",\"total\":" << total << ",\"main\":" << meter(main_attack_hits)
        << ",\"sources\":{" << by << "},\"targets\":[" << each << "]}";
    return out.str();
}

inline void tick() {  // the game puts its own speed back after a pause or a new scene
    const int64_t now = telemetry_now_ms();
    if (!seed && ((!enabled && run_speed == 1) || now < next_tick)) return;
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    if (seed) same_numbers();
    if ((enabled || run_speed != 1) && now >= next_tick) {
        next_tick = now + (enabled ? 200 : 50);
        backup_ui::Ui ui;
        set_speed(ui, enabled ? speed : run_speed, !enabled);
    }
    quiet_invokes = quiet;
    last_error = saved;
}

const bool linked = (qa_channel::arena = &command, qa_channel::arena_tick = &tick, true);

}  // namespace test_arena
