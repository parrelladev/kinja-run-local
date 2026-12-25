#pragma once
// Effects of the eight Primordial specials (included by primordial_runtime.h; Unity thread only).
// Two kinds, both following the enemy they belong to:
//  - Part: a drawing of ui/prim_fx.png on a pooled UITexture (start, mood and end of the special);
//  - Vfx: an effect prefab of the game itself, fetched and released with the original calls (impacts).
// Damage is queued with a delay so that it lands together with the drawing that causes it.
#include "primordial_atlas.h"

namespace primordial {

// ---- Setters called every frame, with the methods resolved once ----
inline void set_vector(uint32_t transform, const char* name, float x, float y, float z) {
    static std::map<std::string, Method> cache;
    Method& m = cache[name];
    if (!m) m = find_method(find_class("UnityEngine", "Transform"), name, {"UnityEngine.Vector3"});
    UnityVector3 v{x, y, z};
    void* args[] = {&v};
    if (Obj t = target(transform)) invoke(m, t, args, name);
}
inline void set_color(uint32_t widget, float r, float g, float b, float a) {
    static Method m = find_method(find_class("", "UIWidget"), "set_color", {"UnityEngine.Color"});
    backup_ui::Color c{r, g, b, a};
    void* args[] = {&c};
    if (Obj w = target(widget)) invoke(m, w, args, "Primordial widget color");
}
inline void set_active(uint32_t go, bool value) {
    static Method m = find_method(find_class("UnityEngine", "GameObject"), "SetActive", {"System.Boolean"});
    uint8_t v = value ? 1 : 0;
    void* args[] = {&v};
    if (Obj o = target(go)) invoke(m, o, args, "Primordial visibility");
}
inline float random01() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }
inline float spread(float range) { return (random01() * 2 - 1) * range; }

// ---- Where the hero and the enemies are, refreshed every frame while something is showing ----
constexpr int32_t kNobody = 0, kHero = -1;
struct Track {
    UnityVector3 world{}, from_hero{};
    float x = 0, y = 0, unit = 0, size = 120;  // UI centre of the body and its approximate height
    bool alive = false, visible = false;
};
std::unordered_map<int32_t, Track> tracks;

inline void refresh_tracks(backup_ui::Ui& ui) {
    static Klass cam_cls = find_class("UnityEngine", "Camera"), ent_cls = find_class("", "EntitysManager");
    static Method main_m = find_method(cam_cls, "get_main", {});
    static Method viewport = find_method(cam_cls, "WorldToViewportPoint", {"UnityEngine.Vector3"});
    static Method point_m = find_method(ent_cls, "GetEnemyDamagePoint", {"System.Int32"});
    Obj camera = ui.call(main_m, nullptr, nullptr, "Primordial main camera");
    if (!camera) return;
    sample_hero(ui, camera, viewport);
    for (auto& t : tracks) t.second.alive = false;
    Obj ents = singleton(ent_cls, ui.roots);
    for (const auto& e : enemies) {
        Track& t = tracks[e.id];
        int32_t id = e.id;
        void* args[] = {&id};
        UnityVector3 w{};
        if (!ents || !unbox(ui.call(point_m, ents, args, "Primordial enemy point"), w) || (w.x == 0 && w.y == 0 && w.z == 0)) continue;
        float top_x = 0, top_y = 0;
        bool top_visible = false;
        if (!viewport_to_ui(ui, camera, viewport, w, t.x, t.y, t.visible)) continue;
        t.alive = true;
        t.world = w;
        t.from_hero = {w.x - hero_world.x, w.y - hero_world.y, w.z - hero_world.z};
        if (viewport_to_ui(ui, camera, viewport, {w.x, w.y + 1.0f, w.z}, top_x, top_y, top_visible)) {
            t.unit = top_y - t.y;
            t.size = std::clamp(t.unit * (e.boss ? 30.0f : 14.0f), 70.0f, e.boss ? 420.0f : 220.0f);
        }
    }
}
// A dead enemy keeps its place relative to the hero, so its last effects do not fly past the camera.
inline UnityVector3 world_of(int32_t id) {
    if (id == kHero || !tracks.count(id)) return hero_world;
    const Track& t = tracks[id];
    if (t.alive) return t.world;
    return {hero_world.x + t.from_hero.x, hero_world.y + t.from_hero.y, hero_world.z + t.from_hero.z};
}

// ---- Drawings ----
struct Rgb { float r, g, b; };
constexpr Rgb kWhite{1, 1, 1};
enum class Move { Free, Fly, Sweep, Orbit };
constexpr int kBackParts = 14, kPartCount = 64;
constexpr float kForever = 1000;

struct Part {
    uint32_t go = 0, transform = 0, widget = 0;
    bool on = false, shown = false, flap = false;
    Art art = Art::Glow;
    Move move = Move::Free;
    int32_t follow = kNobody, n = 0, k = 0;
    float age = 0, life = 1, fade_in = 0, fade_out = 0.15f;
    float x = 0, y = 0, vx = 0, vy = 0, ay = 0, rotation = 0, spin = 0;
    float s0 = 1, s1 = 1, wide = 1, tall = 1, bow = 0, head = 0;  // head: angle the drawing points to
    Rgb color = kWhite;
    float alpha = 1;
};
Part parts[kPartCount];

inline void place(Part& p) {
    static Method uv_m = find_method(find_class("", "UITexture"), "set_uvRect", {"UnityEngine.Rect"});
    static Method size_m = find_method(find_class("", "UIWidget"), "SetDimensions", {"System.Int32", "System.Int32"}, true);
    const ArtCell& c = kArt[static_cast<int>(p.art)];
    UnityVector4 uv{c.x / kSheetSize, 1.0f - (c.y + c.h) / kSheetSize, c.w / kSheetSize, c.h / kSheetSize};
    int32_t w = c.w, h = c.h;
    void* uv_args[] = {&uv};
    void* size_args[] = {&w, &h};
    if (Obj widget = target(p.widget)) {
        invoke(uv_m, widget, uv_args, "Primordial drawing");
        invoke(size_m, widget, size_args, "Primordial drawing size");
    }
}
inline Part& emit(Art art, float x, float y, float life, float s0, float s1, Rgb color = kWhite, float alpha = 1, bool back = false) {
    static Part spare;  // pool exhausted: the drawing is skipped
    Part* free = &spare;
    for (int i = back ? 0 : kBackParts; i < (back ? kBackParts : kPartCount); ++i) if (!parts[i].on) { free = &parts[i]; break; }
    Part fresh;
    fresh.go = free->go; fresh.transform = free->transform; fresh.widget = free->widget;
    fresh.on = true;
    fresh.art = art; fresh.x = x; fresh.y = y; fresh.life = life; fresh.s0 = s0; fresh.s1 = s1; fresh.color = color; fresh.alpha = alpha;
    *free = fresh;
    return *free;
}
// A drawing over an enemy (or the hero), moving with it.
inline Part& emit_on(int32_t id, Art art, float life, float s0, float s1, Rgb color = kWhite, float alpha = 1) {
    Part& p = emit(art, 0, 0, life, s0, s1, color, alpha);
    p.follow = id;
    return p;
}
inline void hide_parts() {
    for (auto& p : parts) { if (p.shown) set_active(p.go, false); p.on = p.shown = false; }
}
inline void place_of(int32_t id, float& x, float& y) {
    if (id == kHero) { x = hero_x; y = hero_y + 42; return; }
    const auto it = tracks.find(id);
    if (it != tracks.end()) { x = it->second.x; y = it->second.y; }
}
inline float size_of(int32_t id) { const auto it = tracks.find(id); return it == tracks.end() ? 120.0f : it->second.size; }

// ---- Iron Cyclone orbit: five blades, each with two trailing copies ----
constexpr int kBlades = 5;
struct Dive { int32_t id = 0; float left = 0; };
Dive dives[kBlades];
float fx_time = 0;

inline void orbit(const Part& p, float& x, float& y, float& scale, float& shade, float& alpha) {
    const float open = std::min(1.0f, fx_time / 0.35f), leaving = std::clamp(1.0f - (p.life - p.age) / 0.45f, 0.0f, 1.0f);
    const float radius = (1.0f - (1.0f - open) * (1.0f - open)) * (1.0f + 1.9f * leaving);
    const float a = -(fx_time - 0.045f * static_cast<float>(p.k)) * 6.4f + static_cast<float>(p.n) * 6.2832f / kBlades;
    const float front = 0.5f - 0.5f * std::sin(a);  // 0 behind the hero, 1 in front
    const Dive& d = dives[p.n];
    const float reach = d.left > 0 ? std::sin(3.1416f * (1.0f - d.left / 0.32f)) * (1.0f - 0.18f * static_cast<float>(p.k)) : 0.0f;
    x = hero_x + 205.0f * radius * std::cos(a);
    y = hero_y + 42.0f + 82.0f * radius * std::sin(a);
    float tx = x, ty = y;
    if (reach > 0) place_of(d.id, tx, ty);
    x += (tx - x) * reach;
    y += (ty - y) * reach;
    scale = (0.62f + 0.5f * front) * (1.0f - 0.12f * static_cast<float>(p.k)) * (1.0f - 0.15f * reach);
    shade = 0.72f + 0.28f * front;
    alpha = open * (1.0f - leaving) * (p.k == 0 ? 1.0f : p.k == 1 ? 0.38f : 0.16f);
}

inline void move_parts(float delta) {
    for (auto& d : dives) d.left = std::max(0.0f, d.left - delta);
    for (auto& p : parts) {
        if (!p.on) continue;
        p.age += delta;
        if (p.age < 0) continue;  // delayed
        if (p.age >= p.life) { p.on = p.shown = false; set_active(p.go, false); continue; }
        const float t = p.age / p.life, ease = 1.0f - (1.0f - t) * (1.0f - t);
        float x = p.x, y = p.y, shade = 1, scale = p.s0 + (p.s1 - p.s0) * ease;
        float alpha = p.alpha * (p.fade_in > 0 ? std::min(1.0f, p.age / p.fade_in) : 1.0f) *
                      (p.fade_out > 0 ? std::min(1.0f, (p.life - p.age) / p.fade_out) : 1.0f);
        p.rotation += p.spin * delta;
        float bx = 0, by = 0;
        if (p.follow != kNobody) place_of(p.follow, bx, by);
        if (p.move == Move::Free) {
            p.vy += p.ay * delta;
            p.x += p.vx * delta;
            p.y += p.vy * delta;
            x = p.x + bx;
            y = p.y + by;
        } else if (p.move == Move::Fly) {  // from x, y to the followed body
            const float u = t * t * (1.6f - 0.6f * t), dx = bx - p.x, dy = by - p.y, len = std::max(1.0f, std::hypot(dx, dy));
            const float side = p.bow * std::sin(3.1416f * u);
            x = p.x + dx * u - dy / len * side;
            y = p.y + dy * u + dx / len * side;
            const float slope = p.bow * 3.1416f * std::cos(3.1416f * u) / len;
            p.rotation = std::atan2(dy + dx * slope, dx - dy * slope) * 57.2958f - p.head;
        } else if (p.move == Move::Sweep) {  // around the hero, from vx to vy degrees
            const float a = (p.vx + (p.vy - p.vx) * ease) / 57.2958f;
            x = bx + p.x * std::cos(a);
            y = by + p.y * std::sin(a);
            p.rotation = a * 57.2958f - 90.0f;
        } else {
            orbit(p, x, y, scale, shade, alpha);
        }
        if (p.flap) {
            const Art now = std::fmod(p.age + 0.05f * static_cast<float>(p.n), 0.2f) < 0.1f ? Art::BatUp : Art::BatDown;
            if (now != p.art) { p.art = now; place(p); }
        }
        if (!p.shown) { p.shown = true; place(p); set_active(p.go, true); }
        set_vector(p.transform, "set_localPosition", x, y, 0);
        set_vector(p.transform, "set_localScale", scale * p.wide, scale * p.tall, 1);
        set_vector(p.transform, "set_localEulerAngles", 0, 0, p.rotation);
        set_color(p.widget, p.color.r * shade, p.color.g * shade, p.color.b, alpha);
    }
}

// ---- Screen colour, flash and camera shake ----
uint32_t tint_widget = 0;
backup_ui::Color tint_now{0, 0, 0, 0}, tint_goal{0, 0, 0, 0};
inline void tint(float r, float g, float b, float a) {
    if (tint_now.a < 0.02f) tint_now = {r, g, b, 0};
    tint_goal = {r, g, b, a};
}
inline void flash(float r, float g, float b, float a) { tint_now = {r, g, b, a}; }
inline void tint_out() { tint_goal.a = 0; }
inline void move_tint(float delta) {
    const float k = std::min(1.0f, delta * 9.0f);
    const backup_ui::Color before = tint_now;
    for (auto [now, goal] : {std::pair{&tint_now.r, tint_goal.r}, {&tint_now.g, tint_goal.g}, {&tint_now.b, tint_goal.b}, {&tint_now.a, tint_goal.a}})
        *now += (goal - *now) * k;
    if (tint_goal.a == 0 && tint_now.a < 0.01f) tint_now.a = 0;
    if (before.a != 0 || tint_now.a != 0) set_color(tint_widget, tint_now.r, tint_now.g, tint_now.b, tint_now.a);
}
enum class Shake { Small, Normal, Big };
// The game's own shakes, so its limits and settings apply.
inline void shake(backup_ui::Ui& ui, Shake size) {
    Klass cls = find_class("", "CameraFollow");
    Field f = cls ? api.class_get_field_from_name(cls, "Main") : nullptr;
    if (!f || type_name(api.field_get_type(f)) != "CameraFollow" || !api.field_static_get_value) return;
    Obj camera = nullptr;
    api.field_static_get_value(f, &camera);
    if (!camera) return;
    const char* name = size == Shake::Small ? "DoSmallCameraShake" : size == Shake::Normal ? "DoNormalCameraShake" : "DoSuperBigCameraShake";
    ui.run(find_method(cls, name, {}), ui.keep(camera), nullptr, "Primordial camera shake");
}

// ---- The game's own effects ----
struct Vfx {
    const char* path = nullptr;
    int32_t id = kNobody;
    float delay = 0, left = 0, scale = 1;
    UnityVector3 offset{}, base_scale{1, 1, 1};
    uint32_t go = 0, transform = 0;
};
std::vector<Vfx> vfx;
constexpr size_t kMaxVfx = 28;

inline void play(const char* path, int32_t id, float seconds, float delay = 0, float scale = 1, UnityVector3 offset = {}) {
    if (vfx.size() >= kMaxVfx) return;
    Vfx v;
    v.path = path; v.id = id; v.left = seconds; v.delay = delay;
    v.offset = offset;
    v.scale = scale * (size_of(id) > 260 ? 1.6f : 1.0f);  // bosses
    vfx.push_back(v);
}
inline bool unity_alive(backup_ui::Ui& ui, Obj obj) {
    static Method m = find_method(find_class("UnityEngine", "Object"), "op_Implicit", {"UnityEngine.Object"});
    uint8_t alive = 0;
    void* args[] = {obj};
    return obj && unbox(ui.call(m, nullptr, args, "Primordial effect state"), alive) && alive;
}
inline void vfx_end(backup_ui::Ui& ui, Vfx& v) {
    static Klass cls = find_class("", "ResourceManager");
    static Method active_m = find_method(find_class("UnityEngine", "GameObject"), "get_activeSelf", {});
    static Method destroy = find_method(cls, "Destroy", {"UnityEngine.GameObject", "System.Boolean"});
    Obj go = target(v.go);
    uint8_t active = 0, no = 0;
    // Inactive: the prefab already gave itself back to the pool of the game.
    if (go && unity_alive(ui, ui.keep(go)) && unbox(ui.call(active_m, go, nullptr, "Primordial effect active"), active) && active) {
        set_vector(v.transform, "set_localScale", v.base_scale.x, v.base_scale.y, v.base_scale.z);
        Obj manager = ui.call(find_method(cls, "get_Instance", {}), nullptr, nullptr, "ResourceManager");
        void* args[] = {go, &no};
        if (!manager || !ui.run(destroy, manager, args, "Primordial effect release")) LOGE("Primordial effect release: %s", last_error.c_str());
    }
    drop(v.go);
    drop(v.transform);
}
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
// Lab check: what else the prefab carries (colliders could hurt, audio sources could sound).
inline void inspect(backup_ui::Ui& ui, const char* path, Obj go) {
    static std::unordered_set<std::string> seen;
    if (!seen.insert(path).second) return;
    Method m = find_method(find_class("UnityEngine", "GameObject"), "GetComponentInChildren", {"System.Type", "System.Boolean"});
    std::string report;
    for (auto [ns, name] : {std::pair{"UnityEngine", "Collider"}, {"UnityEngine", "AudioSource"}, {"UnityEngine", "MonoBehaviour"}}) {
        Klass cls = find_class(ns, name);
        uint8_t yes = 1;
        void* args[] = {cls ? ui.keep(api.type_get_object(api.class_get_type(cls))) : nullptr, &yes};
        Obj found = args[0] ? ui.call(m, go, args, "inspect") : nullptr;
        report += std::string(" ") + name + "=" + (!m ? "?" : found && unity_alive(ui, found) ? class_name(api.object_get_class(found)) : "none");
    }
    LOGI("Primordial prefab %s%s", path, report.c_str());
}
#endif
inline bool vfx_begin(backup_ui::Ui& ui, Vfx& v) {
    static Klass cls = find_class("", "SceneWidgetCreator");
    static Method find_m = find_method(find_class("UnityEngine", "Object"), "FindObjectOfType", {"System.Type"});
    static Method fetch = method_by_count(cls, "FetchPrefab", 3);
    static Method scale_m = find_method(find_class("UnityEngine", "Transform"), "get_localScale", {});
    static uint32_t creator_handle = 0;
    Obj creator = target(creator_handle);
    if (!creator || !unity_alive(ui, ui.keep(creator))) {
        drop(creator_handle);
        void* type[] = {ui.keep(api.type_get_object(api.class_get_type(cls)))};
        creator = ui.call(find_m, nullptr, type, "Primordial scene creator");
        if (!creator) return false;
        creator_handle = hold(creator);
    }
    uint8_t yes = 1, no = 0;
    void* args[] = {ui.string(v.path), &yes, &no};
    Obj go = fetch ? ui.call(fetch, creator, args, "Primordial effect") : nullptr;
    if (!go) { LOGE("Primordial effect %s: %s", v.path, last_error.c_str()); return false; }
    for (auto& other : vfx) if (other.go && target(other.go) == go) { drop(other.go); drop(other.transform); other.left = 0; }  // reused by the pool
    v.go = hold(go);
    v.transform = hold(ui.trans(go));
    unbox(ui.call(scale_m, target(v.transform), nullptr, "Primordial effect scale"), v.base_scale);
    if (v.scale != 1) set_vector(v.transform, "set_localScale", v.base_scale.x * v.scale, v.base_scale.y * v.scale, v.base_scale.z * v.scale);
    ui.active(go, true);
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    inspect(ui, v.path, go);
#endif
    return true;
}
inline void move_vfx(backup_ui::Ui& ui, float delta) {
    for (size_t i = 0; i < vfx.size(); ++i) {
        Vfx& v = vfx[i];
        if (!v.go) {
            if ((v.delay -= delta) > 0) continue;
            if (v.left <= 0 || !vfx_begin(ui, v)) { v.left = -1; continue; }
        } else if ((v.left -= delta) <= 0) { vfx_end(ui, v); v.left = -1; continue; }
        const UnityVector3 w = world_of(v.id);
        set_vector(v.transform, "set_position", w.x + v.offset.x, w.y + v.offset.y, w.z + v.offset.z);
    }
    vfx.erase(std::remove_if(vfx.begin(), vfx.end(), [](const Vfx& v) { return v.left < 0 || (v.left <= 0 && !v.go); }), vfx.end());
}

// ---- The game's bats, alive around the hero during Eternal Night ----
constexpr const char* kBatPrefab = "Prefabs/Character/guaiwu/bianfu/skill_bianfu";
constexpr int kBats = 7;
struct Bat { UnityVector3 pos{}; int32_t prey = 0; float dive = 0; bool born = false; Vfx body; };
Bat bats[kBats];
float bats_left = 0;

// Restored before the prefab goes back to the pool, where the game's own bat skills take it.
inline void bat_collider(backup_ui::Ui& ui, const Vfx& v, bool on) {
    static Klass cls = find_class("UnityEngine", "Collider");
    static Method get = find_method(find_class("UnityEngine", "GameObject"), "GetComponentInChildren", {"System.Type", "System.Boolean"});
    static Method enable = find_method(cls, "set_enabled", {"System.Boolean"});
    Obj go = target(v.go);
    uint8_t yes = 1, value = on ? 1 : 0;
    void* args[] = {ui.keep(api.type_get_object(api.class_get_type(cls))), &yes};
    void* value_args[] = {&value};
    if (!go || !unity_alive(ui, ui.keep(go))) return;
    if (Obj collider = ui.call(get, go, args, "Primordial bat collider"); collider && unity_alive(ui, collider))
        if (!ui.run(enable, collider, value_args, "Primordial bat collision")) LOGE("Primordial bat collision: %s", last_error.c_str());
}
inline void bats_end(backup_ui::Ui& ui) {
    for (auto& b : bats) { if (b.body.go) { bat_collider(ui, b.body, true); vfx_end(ui, b.body); } b = Bat{}; }
    bats_left = 0;
}
inline void move_bats(backup_ui::Ui& ui, float delta) {
    if (bats_left <= 0) return;
    if ((bats_left -= delta) <= 0) { bats_end(ui); return; }
    static Method look = find_method(find_class("UnityEngine", "Transform"), "LookAt", {"UnityEngine.Vector3"});
    const float leaving = std::clamp(1.0f - bats_left / 0.7f, 0.0f, 1.0f);
    for (int n = 0; n < kBats; ++n) {
        Bat& b = bats[n];
        if (!b.born) {
            b.born = true;
            b.body.path = kBatPrefab;
            b.body.scale = 1.8f;
            b.pos = hero_world;
            if (!vfx_begin(ui, b.body)) b.body.left = -1;
            else bat_collider(ui, b.body, false);  // only a drawing: it must not touch anybody
        }
        if (!b.body.go) continue;
        b.dive -= delta;
        const float a = fx_time * (2.1f + 0.17f * static_cast<float>(n)) + static_cast<float>(n) * 6.2832f / kBats;
        const float r = 1.0f + 0.15f * std::sin(fx_time * 1.7f + static_cast<float>(n));
        // The path runs along +X and Z is sideways; one unit is 6 to 8 pixels. The flock circles ahead of the hero.
        UnityVector3 goal{hero_world.x + 26.0f + 18.0f * r * std::sin(a) + 90.0f * leaving,
                          hero_world.y + 14.0f + 5.0f * std::sin(fx_time * 3 + static_cast<float>(n) * 1.9f) + 40.0f * leaving,
                          hero_world.z + (27.0f + 40.0f * leaving) * r * std::cos(a)};
        float speed = 6;
        if (b.dive > 0 && !leaving) { goal = world_of(b.prey); speed = 15; }
        const float k = std::min(1.0f, delta * speed);
        // The models of the game face +X when unrotated: looking along +Z opens the wings to the camera.
        UnityVector3 ahead{b.pos.x + (b.pos.z - goal.z) * 0.6f, b.pos.y, b.pos.z + 30.0f};
        void* args[] = {&ahead};
        if (Obj t = target(b.body.transform)) invoke(look, t, args, "Primordial bat direction");
        b.pos = {b.pos.x + (goal.x - b.pos.x) * k, b.pos.y + (goal.y - b.pos.y) * k, b.pos.z + (goal.z - b.pos.z) * k};
        set_vector(b.body.transform, "set_position", b.pos.x, b.pos.y, b.pos.z);
    }
}

// ---- Circle on the ground, under the hero ----
// The interface is always drawn over the scene. This one is a quad of the scene itself, lying at
// the feet of the hero, so the body covers it.
uint32_t ground_go = 0, ground_transform = 0, ground_material = 0, ground_tex = 0;
float ground_left = 0, ground_age = 0, ground_y = 0;

inline void ground_end(backup_ui::Ui& ui) {
    if (Obj go = target(ground_go); go && unity_alive(ui, ui.keep(go))) {
        void* args[] = {go};
        ui.run(find_method(find_class("UnityEngine", "Object"), "Destroy", {"UnityEngine.Object"}), nullptr, args, "Primordial ground circle end");
    }
    drop(ground_go); drop(ground_transform); drop(ground_material);
    ground_left = ground_age = 0;
}
inline bool ground_begin(backup_ui::Ui& ui) {
    Klass game = find_class("UnityEngine", "GameObject"), renderer_cls = find_class("UnityEngine", "Renderer"),
          collider_cls = find_class("UnityEngine", "Collider"), material_cls = find_class("UnityEngine", "Material");
    int32_t quad = 5;
    void* quad_args[] = {&quad};
    Obj tex = pacts_rt::load_ui_texture("ui/prim_rune.png", ground_tex, ui.roots);
    Obj go = tex ? ui.call(find_method(game, "CreatePrimitive", {"UnityEngine.PrimitiveType"}), nullptr, quad_args, "Primordial ground circle") : nullptr;
    if (!go) return false;
    ground_go = hold(go);
    ground_transform = hold(ui.trans(go));
    uint8_t off = 0;
    void* off_args[] = {&off};
    if (Obj collider = ui.comp(go, collider_cls)) ui.run(find_method(collider_cls, "set_enabled", {"System.Boolean"}), collider, off_args, "Primordial circle collider");
    void* shader_args[] = {ui.string("Sprites/Default")};
    Obj shader = ui.call(find_method(find_class("UnityEngine", "Shader"), "Find", {"System.String"}), nullptr, shader_args, "Primordial circle shader");
    Obj renderer = ui.comp(go, renderer_cls);
    Obj material = renderer ? ui.call(find_method(renderer_cls, "get_material", {}), renderer, nullptr, "Primordial circle material") : nullptr;
    if (!shader || !material) return fail("Primordial ground circle has no material");
    ground_material = hold(material);
    void* set_shader[] = {shader};
    void* set_tex[] = {tex};
    Obj hero = target(hero_handle);
    Obj hero_go = hero ? ui.go(ui.keep(hero)) : nullptr;
    int32_t layer = 0;
    if (hero_go) unbox(ui.call(find_method(game, "get_layer", {}), hero_go, nullptr, "Primordial hero layer"), layer);
    void* layer_args[] = {&layer};
    ground_y = hero_world.y;
    return ui.run(find_method(material_cls, "set_shader", {"UnityEngine.Shader"}), material, set_shader, "Primordial circle shader") &&
           ui.run(find_method(material_cls, "set_mainTexture", {"UnityEngine.Texture"}), material, set_tex, "Primordial circle texture") &&
           ui.run(find_method(game, "set_layer", {"System.Int32"}), go, layer_args, "Primordial circle layer");
}
inline void move_ground(backup_ui::Ui& ui, float delta) {
    if (ground_left <= 0) return;
    if (!ground_go && !ground_begin(ui)) {
        LOGE("Primordial ground circle: %s", last_error.c_str());
        ground_end(ui);
        return;
    }
    ground_age += delta;
    if ((ground_left -= delta) <= 0) { ground_end(ui); return; }
    static Method color_m = find_method(find_class("UnityEngine", "Material"), "set_color", {"UnityEngine.Color"});
    // A jump leaves the circle on the ground; a higher path brings it up again.
    ground_y = std::min(hero_world.y, ground_y + 25.0f * delta);
    const float open = std::min(1.0f, ground_age / 0.3f), alpha = std::min(open, ground_left / 0.4f);
    const float size = 29.0f * (0.4f + 0.6f * open) * (1.0f + 0.03f * std::sin(ground_age * 5.0f));
    set_vector(ground_transform, "set_position", hero_world.x, ground_y + 0.6f, hero_world.z);
    set_vector(ground_transform, "set_eulerAngles", 90, ground_age * 40.0f, 0);
    set_vector(ground_transform, "set_localScale", size, size, 1);
    backup_ui::Color c{1, 1, 1, 0.95f * alpha};
    void* args[] = {&c};
    if (Obj material = target(ground_material)) invoke(color_m, material, args, "Primordial circle color");
}

// ---- Drawings shared by the specials ----
inline void sparks(int32_t id, int count, Rgb color, float speed, float size = 1) {
    for (int i = 0; i < count; ++i) {
        const float a = random01() * 6.2832f, v = speed * (0.5f + 0.5f * random01());
        Part& p = emit_on(id, Art::Streak, 0.26f + 0.12f * random01(), 0.32f * size, 0.08f * size, color);
        p.vx = v * std::cos(a); p.vy = v * std::sin(a); p.rotation = a * 57.2958f; p.tall = 1.5f;
    }
}
inline void chips(int32_t id, Art a, Art b, int count, float speed, float gravity, Rgb color = kWhite, float size = 1) {
    for (int i = 0; i < count; ++i) {
        const float dir = random01() * 6.2832f, v = speed * (0.4f + 0.6f * random01());
        Part& p = emit_on(id, i % 2 ? a : b, 0.5f + 0.35f * random01(), size, 0.5f * size, color);
        p.vx = v * std::cos(dir); p.vy = v * std::sin(dir) + speed * 0.4f; p.ay = -gravity;
        p.rotation = random01() * 360; p.spin = spread(500); p.fade_out = 0.25f;
    }
}
inline void wave(int32_t id, float from, float to, float life, Rgb color, float flat = 1, float alpha = 1) {
    Part& p = emit_on(id, Art::Ring, life, from, to, color, alpha);
    p.tall = flat; p.fade_out = life * 0.7f;
}
inline void glow(int32_t id, float from, float to, float life, Rgb color, float alpha = 1) {
    emit_on(id, Art::Glow, life, from, to, color, alpha).fade_out = life * 0.8f;
}
// Every special begins the same way: the light closes on the hero and bursts.
inline void gather(Rgb color) {
    wave(kHero, 2.2f, 0.3f, 0.22f, color, 0.6f);
    glow(kHero, 0.6f, 3.0f, 0.4f, color, 0.9f);
    for (int i = 0; i < 6; ++i) {
        const float a = static_cast<float>(i) * 1.0472f + spread(0.3f);
        Part& p = emit_on(kHero, Art::Streak, 0.35f, 0.3f, 0.7f, color);
        p.vx = 420 * std::cos(a); p.vy = 420 * std::sin(a); p.rotation = a * 57.2958f;
    }
}

// ---- Queue of blows ----
enum class Hit { Main, Chain, Heal };
struct Blow { float delay = 0; int32_t id = 0; Hit kind = Hit::Main; int32_t buff = 0; int number = 0, heal = 0; };
std::vector<Blow> blows;
std::unordered_set<int32_t> frozen;    // enemies with an ice block
int pulses = 0;
float pulse_left = 0, clear_left = 0, spawn_left = 0, blizzard_wait = 0;
bool ended = true;

inline const Enemy* enemy(int32_t id) {
    for (const auto& e : enemies) if (e.id == id) return &e;
    return nullptr;
}
inline void fx_reset(backup_ui::Ui& ui) {
    hide_parts();
    for (auto& v : vfx) if (v.go) vfx_end(ui, v);
    vfx.clear();
    bats_end(ui);
    ground_end(ui);
    blows.clear();
    frozen.clear();
    blizzard_hits.clear();
    tracks.clear();
    for (auto& d : dives) d = Dive{};
    tint_now = tint_goal = {0, 0, 0, 0};
    pulses = 0;
    fx_time = pulse_left = clear_left = spawn_left = blizzard_wait = 0;
    ended = true;
}
inline bool fx_busy() {
    return !blows.empty() || !vfx.empty() || bats_left > 0 || ground_left > 0 || tint_now.a != 0 ||
           std::any_of(parts, parts + kPartCount, [](const Part& p) { return p.on; });
}

#define FX "Prefabs/Effects/"
constexpr Rgb kSteel{0.75f, 0.9f, 1}, kIce{0.6f, 0.92f, 1}, kFire{1, 0.55f, 0.12f}, kBolt{0.6f, 0.82f, 1}, kSoul{0.35f, 1, 0.65f}, kBlood{1, 0.15f, 0.2f};

// What an enemy shows at the moment a blow lands.
inline void land(backup_ui::Ui& ui, const Blow& b) {
    const float s = size_of(b.id) / 120.0f;
    switch (def().weapon) {
        case 1001: {
            const float tilt = 35 + spread(12);
            for (float a : {tilt, -tilt}) {
                Part& cut = emit_on(b.id, Art::Cut, 0.2f, 0.5f * s, 1.25f * s, kSteel);
                cut.rotation = a; cut.fade_out = 0.12f;
            }
            sparks(b.id, 3, {1, 0.85f, 0.45f}, 420, s);
            if (b.number == 0) shake(ui, Shake::Small);
            break;
        }
        case 1003:
            if (b.number < 4) play(b.number % 2 ? FX "boss_skill/zjj_yunshi_behit" : FX "explosion_effect/huo_bao_2", b.id, 0.9f);
            emit_on(b.id, Art::Burst, 0.24f, 0.35f * s, 1.0f * s).rotation = random01() * 360;
            wave(b.id, 0.2f * s, 0.95f * s, 0.3f, kFire, 0.55f, 0.8f);
            chips(b.id, Art::AshA, Art::Flame, 2, 300, 500, kFire, 0.55f * s);
            if (b.number == 0) shake(ui, Shake::Small);
            break;
        case 1004: {
            const bool last = b.number == 10;
            play(FX "skill/shandian_atk", b.id, 0.5f, 0, last ? 1.6f : 1.0f);
            if (last) {
                play(FX "attack_effect/skill/BodyDian", b.id, 0.8f, 0, 1.6f);
                play(FX "equip/qiang_luolei", b.id, 0.9f);
                wave(b.id, 0.4f, 4.5f, 0.5f, kBolt, 0.5f);
                sparks(b.id, 7, kBolt, 800, 1.6f * s);
            }
            glow(b.id, 1.2f * s, (last ? 4.0f : 2.0f) * s, 0.18f, kBolt, 0.8f);
            sparks(b.id, 2, kBolt, 520, s);
            flash(0.75f, 0.85f, 1, last ? 0.7f : 0.14f);
            shake(ui, last ? Shake::Big : Shake::Small);
            break;
        }
        case 1005: {
            play(FX "skill/liandao_daoguang_effect", b.id, 0.6f);
            play(FX "equip/liandao_hit", b.id, 0.7f, 0.04f);
            Part& cut = emit_on(b.id, Art::Cut, 0.26f, 0.6f * s, 1.7f * s, kSoul);
            cut.rotation = -18; cut.fade_out = 0.16f;
            float x = 0, y = 0;
            place_of(b.id, x, y);
            for (int i = 0; i < 2; ++i) {  // the soul leaves the body and flies to the hero
                Part& soul = emit(i ? Art::Glow : Art::Soul, x, y, 0.75f, i ? 0.7f : 0.9f, i ? 0.4f : 0.6f, i ? kSoul : kWhite, i ? 0.6f : 1);
                soul.age = -0.18f; soul.move = Move::Fly; soul.follow = kHero; soul.head = 90; soul.bow = b.number % 2 ? 120.0f : -120.0f;
                soul.fade_in = 0.12f; soul.fade_out = 0.08f;
            }
            if (b.number == 0) shake(ui, Shake::Normal);
            break;
        }
        case 1006: {
            Part& claw = emit_on(b.id, Art::Claw, 0.3f, 0.7f * s, 1.25f * s);
            claw.rotation = spread(30); claw.wide = b.number % 2 ? 1.0f : -1.0f; claw.fade_out = 0.18f;
            if (b.number % 6 == 0) play(FX "equip/huanfu_hit2", b.id, 0.9f);
            else if (b.number % 2 == 0) play(FX "skill/blood_behit_boom", b.id, 0.8f, 0, 0.75f);
            if (b.number % 6 == 0) shake(ui, Shake::Small);
            break;
        }
        case 1008: {
            play(FX "skill/blood_behit_boom", b.id, 0.9f);
            emit_on(b.id, Art::Smoke, 0.9f, 0.7f * s, 1.7f * s, {0.13f, 0.1f, 0.11f}, 0.85f).fade_out = 0.6f;
            for (int i = 0; i < 6; ++i) {  // the body comes apart and rises
                Part& ash = emit_on(b.id, i % 2 ? Art::AshA : Art::AshB, 0.9f + 0.5f * random01(), (0.7f + 0.8f * random01()) * s, 0.2f);
                ash.x = spread(45) * s; ash.y = spread(55) * s; ash.vx = 60 + spread(90); ash.vy = 60 + 200 * random01(); ash.ay = 120;
                ash.spin = spread(300); ash.fade_out = 0.5f;
            }
            break;
        }
        default: break;
    }
}

int32_t chain_from = 0;
// Arc of Thor from the struck enemy to another one.
inline void land_chain(const Blow& b) {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    place_of(chain_from, x0, y0);
    place_of(b.id, x1, y1);
    const float dx = x1 - x0, dy = y1 - y0, length = std::hypot(dx, dy);
    if (length > 1) {
        Part& arc = emit(b.number % 3 == 0 ? Art::BoltA : b.number % 3 == 1 ? Art::BoltB : Art::BoltC, (x0 + x1) / 2, (y0 + y1) / 2, 0.15f, 1, 1);
        arc.tall = length / 384.0f; arc.wide = b.number % 2 ? 0.7f : -0.7f; arc.fade_out = 0.1f;
        arc.rotation = std::atan2(dy, dx) * 57.2958f - 90.0f;
    }
    const float s = size_of(b.id) / 120.0f;
    glow(b.id, 0.6f * s, 1.5f * s, 0.16f, kBolt, 0.8f);
    sparks(b.id, 1, kBolt, 420, s);
}

inline void land_blows(backup_ui::Ui& ui, float delta) {
    std::vector<Blow> now;
    for (auto& b : blows) if ((b.delay -= delta) <= 0) now.push_back(b);
    blows.erase(std::remove_if(blows.begin(), blows.end(), [](const Blow& b) { return b.delay <= 0; }), blows.end());
    for (const auto& b : now) {
        if (b.kind == Hit::Heal) {  // the souls arrive
            heal(ui, b.heal);
            glow(kHero, 0.8f, 3.2f, 0.45f, kSoul, 0.9f);
            wave(kHero, 0.3f, 1.8f, 0.4f, kSoul, 0.55f);
            continue;
        }
        const Enemy* e = enemy(b.id);
        if (!e) continue;  // died before the blow
        const Enemy hit = *e;
        if (b.kind == Hit::Chain) {
            if (hit.visible) land_chain(b);
            strike(ui, hit, kinja::kPrimordialChain);
            continue;
        }
        if (hit.visible) land(ui, b);
        if (b.buff) add_buff(ui, hit, b.buff);
        if (def().weapon == 1008 && !hit.boss) damage(ui, hit, hit.hp * 2 + 1);
        else strike(ui, hit, kinja::kPrimordialBlow[charge.index]);
    }
}

inline void freeze_one(backup_ui::Ui& ui, const Enemy& e) {
    add_buff(ui, e, 3002);
    freeze(ui, e, charge.active_left);
    if (!frozen.insert(e.id).second) return;
    const float s = size_of(e.id) / 150.0f;
    Part& ice = emit_on(e.id, Art::Ice, charge.active_left, 1.3f * s, 1.3f * s, kWhite, 0.82f);
    ice.fade_in = 0.12f; ice.fade_out = 0.05f; ice.y = -0.12f * size_of(e.id);
    wave(e.id, 0.2f * s, 1.3f * s, 0.35f, kIce, 0.6f);
    chips(e.id, Art::Flake, Art::Flake, 2, 200, 200, kWhite, 0.5f);
}

// ---- Start, rhythm, ambience and end of each special ----
inline void start_fx(backup_ui::Ui& ui) {
    ended = false;
    refresh_tracks(ui);
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    for (const auto& [id, t] : tracks) if (t.visible)
        LOGI("Primordial lab enemy=%d from hero=%.1f,%.1f,%.1f ui=%.0f,%.0f unit=%.1f size=%.0f hero ui=%.0f,%.0f", id, t.from_hero.x,
             t.from_hero.y, t.from_hero.z, t.x, t.y, t.unit, t.size, hero_x, hero_y);
#endif
    std::vector<const Enemy*> seen;
    for (const auto& e : enemies) if (e.visible) seen.push_back(&e);
    const Enemy* best = nullptr;
    for (const Enemy* e : seen) if (!best || e->hp > best->hp) best = e;
    const float middle = -ui_height / 2;
    switch (def().weapon) {
        case 1001:
            gather(kSteel);
            for (int i = 0; i < kBlades * 3; ++i) {
                Part& blade = emit(Art::Blade, 0, 0, def().seconds + 0.3f, 1, 1);
                blade.move = Move::Orbit; blade.n = i / 3; blade.k = i % 3; blade.spin = 1500; blade.rotation = static_cast<float>(i / 3 * 70);
            }
            for (int i = 0; i < 2; ++i) {
                Part& wind = emit(Art::Wind, 0, i ? 26.0f : -6.0f, def().seconds, 0.4f, i ? 0.95f : 1.25f, kWhite, i ? 0.35f : 0.6f, true);
                wind.follow = kHero; wind.fade_in = 0.3f; wind.fade_out = 0.4f; wind.k = 1 + i;
            }
            break;
        case 1002:
            gather(kIce);
            flash(0.85f, 0.97f, 1, 0.6f);
            tint(0.45f, 0.8f, 1.0f, 0.2f);
            wave(kHero, 0.3f, 6.5f, 0.6f, kIce, 0.7f);
            for (int i = 0; i < 4; ++i) {  // frost on the four corners
                const float sx = i % 2 ? -1.0f : 1.0f, sy = i < 2 ? 1.0f : -1.0f;
                Part& frost = emit(Art::Frost, -sx * 246, i < 2 ? -108.0f : -ui_height + 108, def().seconds + 0.2f, 1.15f, 1.15f, kWhite, 0.95f, true);
                frost.wide = sx; frost.tall = sy; frost.fade_in = 0.35f; frost.fade_out = 0.4f;
            }
            shake(ui, Shake::Normal);
            break;
        case 1003:
            gather(kFire);
            tint(0.9f, 0.25f, 0.02f, 0.18f);
            break;
        case 1004:
            gather(kBolt);
            tint(0.02f, 0.03f, 0.16f, 0.5f);
            if (best) play(FX "equip/qiang_luolei", best->id, 0.9f);
            for (const Enemy* e : seen) if (!e->boss) { add_buff(ui, *e, 2000); freeze(ui, *e, 2.0f); }
            pulse_left = 0.35f;
            break;
        case 1005: {
            gather(kSoul);
            tint(0.0f, 0.16f, 0.09f, 0.45f);
            for (int i = 0; i < 3; ++i) {  // the scythe crosses the whole path, with two trailing copies
                Part& scythe = emit(Art::Scythe, 330, -hero_y - 330, 0.42f, 1.5f, 1.9f, kWhite, i == 0 ? 1.0f : i == 1 ? 0.4f : 0.18f);
                scythe.move = Move::Sweep; scythe.follow = kHero; scythe.vx = 178; scythe.vy = 2; scythe.age = -0.05f - 0.035f * static_cast<float>(i);
                scythe.fade_in = 0.05f;
            }
            int n = 0;
            for (const Enemy* e : seen) blows.push_back({0.14f + 0.22f * std::clamp((e->x + 360) / 720.0f, 0.0f, 1.0f), e->id, Hit::Main, 0, n++});
            clear_bullets(ui);
            if (n) blows.push_back({1.15f, kHero, Hit::Heal, 0, 0, std::min(30, n * 3)});
            break;
        }
        case 1006: {
            gather(kBlood);
            tint(0.1f, 0.0f, 0.08f, 0.45f);
            Part& moon = emit(Art::Moon, 0, -100, def().seconds, 0.55f, 0.8f, kWhite, 0.95f, true);
            moon.fade_in = 0.6f; moon.fade_out = 0.6f;
            bats_left = def().seconds + 0.5f;
            break;
        }
        case 1007:
            gather(kIce);
            tint(0.75f, 0.92f, 1.0f, 0.14f);
            ground_left = def().seconds;
            break;
        case 1008: {
            tint_now = {0.02f, 0, 0, 0.3f};
            tint(0.02f, 0.0f, 0.01f, 0.58f);
            if (best) play(FX "equip/Taidao_dazhao2", best->id, 1.1f);
            for (int i = 0; i < 3; ++i) {  // one thin cut across the screen, then a silence
                Part& cut = emit(Art::Streak, 0, middle + 250, i ? 0.4f : 0.62f, 0.4f, 4.2f, i == 2 ? kBlood : kWhite, i ? 0.6f : 1);
                cut.age = -0.22f; cut.rotation = -16; cut.tall = i == 0 ? 0.35f : i == 1 ? 0.7f : 1.4f;
            }
            int n = 0;  // every living loaded enemy, on screen or not; the boss only loses a share of its life
            for (const auto& e : enemies) if (!e.boss || e.visible) blows.push_back({0.68f, e.id, Hit::Main, 0, n++});
            break;
        }
        default: break;
    }
}

inline void pulse(backup_ui::Ui& ui) {
    ++pulses;
    std::vector<const Enemy*> seen;
    for (const auto& e : enemies) if (e.visible) seen.push_back(&e);
    pulse_left = 0.5f;
    switch (def().weapon) {
        case 1001: {  // the five closest enemies: 300% per second
            std::sort(seen.begin(), seen.end(), [](const Enemy* a, const Enemy* b) {
                return std::hypot(a->x - hero_x, a->y - hero_y) < std::hypot(b->x - hero_x, b->y - hero_y);
            });
            if (seen.size() > kBlades) seen.resize(kBlades);
            for (size_t i = 0; i < seen.size(); ++i) {
                dives[(i + static_cast<size_t>(pulses) * 2) % kBlades] = {seen[i]->id, 0.32f};
                blows.push_back({0.15f, seen[i]->id, Hit::Main, 0, static_cast<int>(i)});
            }
            break;
        }
        case 1002:  // keeps freezing the enemies that arrive
            for (const Enemy* e : seen) if (!e->boss) freeze_one(ui, *e);
            break;
        case 1003: {  // 8 volleys of 375% = 3000% on each enemy
            if (pulses > 8) break;
            int n = 0;
            for (const Enemy* e : seen) {
                const float late = 0.06f * static_cast<float>(n % 5);
                const Track& t = tracks[e->id];
                Part& comet = emit(Art::Comet, t.x + 260 + spread(90), 60, 0.3f, 0.9f, 1.25f);
                comet.age = -late; comet.move = Move::Fly; comet.follow = e->id; comet.head = -90; comet.fade_out = 0.03f;
                blows.push_back({0.29f + late, e->id, Hit::Main, 1000, n++});
            }
            break;
        }
        case 1004: {  // ten bolts on the enemy with the most life
            const Enemy* best = nullptr;
            for (const Enemy* e : seen) if (!best || e->hp > best->hp) best = e;
            pulse_left = 0.17f;
            if (!best || pulses > 10) break;
            blows.push_back({0, best->id, Hit::Main, 0, pulses});
            chain_from = best->id;
            for (const Enemy* e : seen) if (e != best) blows.push_back({0.07f, e->id, Hit::Chain, 0, pulses});
            const float x = spread(320);
            Part& sky = emit(pulses % 3 == 0 ? Art::BoltA : pulses % 3 == 1 ? Art::BoltB : Art::BoltC, x, -190, 0.14f, 1.1f, 1.1f, kWhite, 0.75f, true);
            sky.wide = pulses % 2 ? 1.0f : -1.0f; sky.fade_out = 0.1f;
            break;
        }
        case 1006:  // 24 dives
            pulse_left = 0.33f;
            if (!seen.empty() && pulses <= 24) {
                // Three bats bite up to three enemies; the rest of the flock waits for the next dive.
                const size_t first = static_cast<size_t>(std::rand()) % seen.size();
                for (size_t k = 0; k < std::min<size_t>(3, seen.size()); ++k) {
                    const Enemy& e = *seen[(first + k) % seen.size()];
                    Bat& bat = bats[(static_cast<size_t>(pulses) * 3 + k) % kBats];
                    bat.prey = e.id;
                    bat.dive = 0.36f;
                    blows.push_back({0.2f + 0.04f * static_cast<float>(k), e.id, Hit::Main, 0, pulses + static_cast<int>(k)});
                }
            }
            break;
        case 1007:  // arrows, on top of the tripled main attack
            pulse_left = 0.13f;
            if (!seen.empty()) {
                const Enemy& e = *seen[static_cast<size_t>(std::rand()) % seen.size()];
                Part& arrow = emit(Art::IceArrow, hero_x + spread(110), hero_y + 60, 0.24f, 1.15f, 0.8f);
                arrow.move = Move::Fly; arrow.follow = e.id; arrow.head = 90; arrow.bow = spread(70); arrow.fade_out = 0.03f;
                Part& star = emit_on(e.id, Art::Spark, 0.2f, 1.0f, 2.2f, kIce);
                star.age = -0.23f; star.rotation = random01() * 90;
                blows.push_back({0.24f, e.id, Hit::Main, 0, pulses});
            }
            break;
        default: break;
    }
}

// Main attack hits during Endless Blizzard: ice spikes grow under the enemy.
inline void blizzard(float delta) {
    blizzard_wait -= delta;
    if (blizzard_hits.empty() || blizzard_wait > 0) return;
    blizzard_wait = 0.16f;
    const int32_t id = blizzard_hits.back();
    blizzard_hits.clear();
    const float s = size_of(id) / 130.0f;
    Part& spikes = emit_on(id, Art::Spikes, 0.38f, 0.5f * s, 1.25f * s);
    spikes.y = -0.42f * size_of(id); spikes.fade_out = 0.2f;
    play(FX "equip/Sanshegong_hit", id, 0.6f);
    chips(id, Art::ShardA, Art::ShardB, 2, 330, 700, kWhite, 0.55f);
}

inline void ambience(float delta) {
    if ((spawn_left -= delta) > 0) return;
    const float x = spread(350);
    spawn_left = 0.12f;
    switch (def().weapon) {
        case 1002: {
            Part& f = emit(Art::Flake, x, 30, 2.6f, 0.35f + 0.4f * random01(), 0.5f, kWhite, 0.75f, true);
            f.vy = -330; f.vx = spread(50); f.spin = spread(150);
            spawn_left = 0.32f;
            break;
        }
        case 1003: {  // stray meteors on the path and embers rising
            Part& c = emit(Art::Comet, x + 240, 60, 0.45f, 0.45f, 0.6f, kWhite, 0.7f, true);
            c.vx = -420; c.vy = -1500; c.rotation = -15.6f;
            Part& e = emit(Art::AshA, spread(350), -ui_height * (0.4f + 0.5f * random01()), 0.8f, 0.5f, 0.15f, kFire, 0.9f, true);
            e.vy = 220; e.vx = spread(60); e.spin = 200; e.fade_out = 0.4f;
            spawn_left = 0.2f;
            break;
        }
        case 1006: {
            Part& b = emit(Art::BatUp, x > 0 ? 430.0f : -430.0f, -230 - 260 * random01(), 1.5f, 0.32f, 0.5f, kWhite, 0.85f, true);
            b.flap = true; b.n = std::rand() % 4; b.vx = x > 0 ? -560.0f : 560.0f; b.vy = spread(90);
            spawn_left = 0.4f;
            break;
        }
        case 1007: {
            const bool line = std::rand() % 3 == 0;
            Part& s = emit(line ? Art::Streak : Art::Flake, 420, -ui_height * random01(), 0.75f, line ? 0.7f : 0.35f + 0.3f * random01(), 0.6f, kWhite,
                           line ? 0.35f : 0.8f, true);
            s.vx = -1150; s.vy = -190; s.rotation = line ? 9.4f : 0.0f; s.spin = line ? 0.0f : 200.0f;
            break;
        }
        default: break;
    }
}

inline void end_fx(backup_ui::Ui& ui) {
    ended = true;
    tint_out();
    std::vector<int32_t> seen;
    for (const auto& e : enemies) if (e.visible) seen.push_back(e.id);
    switch (def().weapon) {
        case 1001:
            wave(kHero, 0.6f, 5.5f, 0.5f, kSteel, 0.45f);
            shake(ui, Shake::Normal);
            break;
        case 1002: {
            flash(0.9f, 0.98f, 1, 0.45f);
            int n = 0;
            for (int32_t id : seen) if (frozen.count(id)) {
                chips(id, Art::ShardA, Art::ShardB, 6, 560, 1100, kWhite, size_of(id) / 130.0f);
                wave(id, 0.3f, 1.4f * size_of(id) / 120.0f, 0.35f, kIce);
                if (n++ < 3) play(FX "boss_skill/bingqiu_skill", id, 0.4f, 0, 0.8f);
            }
            for (int32_t id : seen) blows.push_back({0.04f, id, Hit::Main, 0, 0});  // the shattering hurts, the boss too
            frozen.clear();
            shake(ui, Shake::Big);
            break;
        }
        case 1003:
            if (!seen.empty()) {
                const Enemy* best = nullptr;
                for (const auto& e : enemies) if (e.visible && (!best || e.hp > best->hp)) best = &e;
                play(FX "boss_skill/zjj_Huolongjuan", best->id, 1.1f);
            }
            wave(kHero, 0.6f, 6.0f, 0.55f, kFire, 0.6f);
            shake(ui, Shake::Big);
            break;
        case 1006:
            for (size_t i = 0; i < std::min<size_t>(seen.size(), 4); ++i) play(FX "equip/huanfu_hit2", seen[i], 1.0f, 0, 1.3f);
            for (int i = 0; i < 9; ++i) {  // the swarm leaves in every direction
                const float a = static_cast<float>(i) * 0.698f;
                Part& b = emit(Art::BatUp, hero_x, hero_y + 80, 0.8f, 0.4f, 1.1f);
                b.flap = true; b.n = i; b.vx = 720 * std::cos(a); b.vy = 900 * std::sin(a);
            }
            shake(ui, Shake::Normal);
            break;
        case 1007:
            for (int32_t id : seen) chips(id, Art::ShardA, Art::Flake, 4, 420, 700, kWhite, 0.7f);
            wave(kHero, 0.4f, 6.0f, 0.55f, kIce, 0.6f);
            shake(ui, Shake::Normal);
            break;
        default: break;
    }
}

inline void update_fx(float delta) {
    const bool active = charge.active_left > 0;
    if (!active && ended && !fx_busy()) return;
    backup_ui::Ui ui;
    refresh_tracks(ui);
    if (active) {
        const float before = fx_time;
        fx_time += delta;
        if ((pulse_left -= delta) <= 0) pulse(ui);
        if (def().weapon == 1001 && (clear_left -= delta) <= 0) { clear_left = 0.25f; clear_bullets(ui); }
        if (def().weapon == 1007) blizzard(delta);
        if (def().weapon == 1008 && before < 0.68f && fx_time >= 0.68f) { flash(0.95f, 0.1f, 0.05f, 0.8f); shake(ui, Shake::Big); }
        ambience(delta);
    } else {
        fx_time += delta;
        if (!ended) end_fx(ui);
    }
    land_blows(ui, delta);
    move_vfx(ui, delta);
    move_bats(ui, delta);
    move_ground(ui, delta);
    move_parts(delta);
    move_tint(delta);
}
#undef FX

}  // namespace primordial
