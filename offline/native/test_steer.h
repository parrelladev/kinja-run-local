#pragma once
// Test copies only (KINJA_OFFLINE_QA_CHANNEL): keeps the hero on the platforms between two fights, as a player does.
// In the game the finger only chooses the lane (PlayerCtrl._rigZ); the hero runs alone and jumps only by touching a
// flower (teleport_port). A blind test run misses most of them, falls, and loses 10% of the life each time.
// Ground comes from the game's own SceneWidgetCreator.GetLimitY; flowers are
// widgets of sub type 6, seen some 500 units ahead; the next one also shows where to land. In a fight the
// lane belongs to the finger again. Manual: docs/development/QA_CHANNEL.md.

namespace test_steer {

constexpr int kLanes = 13, kSteps = 48;
constexpr float kLaneWidth = 4, kStep = 10;
struct Pad { float x, y, z; };

bool enabled = false, trace = false, steering = false, falling = false;
float target = 0, floor_y = 0, last_vy = 0, fall_rate = 0, last_time = 0;
int32_t falls = 0, pads_used = 0, last_state = 0;
int64_t next_plan = 0, between_ms = 0, last_plan = 0, worst_ms = 0;
float ground[kLanes][kSteps];
std::vector<Pad> pads;

inline float lane_z(int i) { return (static_cast<float>(i) - (kLanes - 1) / 2) * kLaneWidth; }
inline int lane_of(float z) { return std::max(0, std::min(kLanes - 1, static_cast<int>(std::lround(z / kLaneWidth)) + (kLanes - 1) / 2)); }

inline void look(backup_ui::Ui& ui, Klass creator_class, Obj creator, Klass scene_class, Obj scene, float y) {
    static const Method limit = primordial::method_by_count(creator_class, "GetLimitY", 5);
    static const Method list_m = primordial::method_by_count(scene_class, "GetWidgetGosByWidgetSubType", 4);
    static const Method place = find_method(ui.transform, "get_position", {});
    UnityVector3 down{0, -1, 0};
    int32_t kind = 8, without = 16;
    float reach = 800;
    for (int i = 0; i < kLanes; ++i)
        for (int d = 0; d < kSteps; ++d) {
            UnityVector3 from{static_cast<float>(d) * kStep, y + 150, lane_z(i)};
            void* args[] = {&from, &down, &kind, &without, &reach};
            Obj boxed = nullptr;
            float h = 0;
            ground[i][d] = invoke(limit, creator, args, "Steer ground", &boxed) && primordial::unbox(boxed, h) ? h : 0;
        }
    pads.clear();
    int32_t type = 6, count = 0;
    uint8_t enemy = 0, force = 0;
    void* args[] = {&type, &enemy, nullptr, &force};
    Obj list = ui.call(list_m, scene, args, "Steer pads");
    Method count_m = list ? find_method(api.object_get_class(list), "get_Count", {}, true) : nullptr;
    Method item_m = list ? primordial::method_by_count(api.object_get_class(list), "get_Item", 1) : nullptr;
    if (!count_m || !item_m || !primordial::unbox(ui.call(count_m, list, nullptr, "Steer pads"), count)) return;
    qa_channel::Game names;
    for (int32_t i = 0; i < std::min(count, 64); ++i) {
        void* index[] = {&i};
        Obj go = ui.call(item_m, list, index, "Steer pad"), t = go ? ui.trans(go) : nullptr;
        UnityVector3 p{};
        if (t && primordial::unbox(ui.call(place, t, nullptr, "Steer pad"), p) && p.x > -5 && names.name(go).find("teleport") != std::string::npos) pads.push_back({p.x, p.y, p.z});
    }
}

inline float run_from(int lane, int first) {  // length of ground without a gap
    int d = first;
    while (d < kSteps && ground[lane][d] != 0) ++d;
    return static_cast<float>(d - first) * kStep;
}

inline float choose(float y, float z, float vx, float vy, bool on_ground) {
    float best = -1e9f, out = z;
    const float speed = std::max(vx, 20.0f);
    if (on_ground) {
        const float lead = std::max(kStep, speed * 0.15f * std::max(1.0f, test_arena::run_speed));  // sideways moves follow the real clock
        const int first = std::min(kSteps - 1, static_cast<int>(std::ceil(lead / kStep)));
        for (int i = 0; i < kLanes; ++i) {
            const float run = run_from(i, first), score = run - std::fabs(lane_z(i) - z) * 0.5f;
            if (score > best) { best = score; out = lane_z(i); }
        }
        for (const Pad& p : pads) {
            if (p.x < -2 || p.x > kStep * (kSteps - 1) || p.y > y + 40 || p.y < y - 60) continue;
            const float reach = static_cast<float>(first) * kStep + run_from(lane_of(p.z), first);
            if (p.x > lead * 2 && reach < p.x - 2 * kStep) continue;  // the way to the flower is not there yet
            const float score = 600 - p.x - std::fabs(p.z - z) * 0.2f;
            if (score > best) { best = score; out = p.z; }
        }
        return out;
    }
    for (int i = 0; i < kLanes; ++i) {
        int land = -1;
        float before = y;
        for (int d = 0; d < kSteps; ++d) {
            const float t = static_cast<float>(d) * kStep / speed, h = y + vy * t + 0.5f * fall_rate * t * t, g = ground[i][d];
            if (d > 0 && g != 0 && h <= g + 2 && before >= g - 6) { land = d; break; }
            before = h;
        }
        float score = 0;
        if (land < 0) {  // nothing under the curve: the lane with more ground near its end
            for (int d = 1; d < kSteps; ++d) if (ground[i][d] != 0 && ground[i][d] < y + 20) score += 2;
        } else {
            score = 400 + std::min(120.0f, run_from(i, land));
            if (i > 0 && ground[i - 1][land] != 0) score += 25;
            if (i + 1 < kLanes && ground[i + 1][land] != 0) score += 25;
            if (land > 1 && ground[i][land - 1] != 0) score += 25;  // not on the very edge
            const float at = static_cast<float>(land) * kStep;
            for (const Pad& p : pads) if (p.x > at - 10 && lane_of(p.z) == i && at + run_from(i, land) > p.x - 2 * kStep) { score += 150; break; }
        }
        score -= std::fabs(lane_z(i) - z) * 0.5f;
        if (score > best) { best = score; out = lane_z(i); }
    }
    for (const Pad& p : pads) {  // straight onto a flower, or at least towards it
        if (p.x < 0) continue;
        if (const float score = 250 - p.x * 0.2f; score > best) { best = score; out = p.z; }
        const float t = p.x / speed, h = y + vy * t + 0.5f * fall_rate * t * t;
        if (std::fabs(h - p.y) < 15) { const float score = 700 - std::fabs(p.z - z) * 0.5f; if (score > best) { best = score; out = p.z; } }
    }
    return out;
}

inline void plan() {
    backup_ui::Ui ui;
    Klass scene_class = find_class("", "GameSceneManager"), creator_class = find_class("", "SceneWidgetCreator");
    Klass rigid = find_class("UnityEngine", "Rigidbody");
    Obj scene = scene_class ? singleton(scene_class, ui.roots) : nullptr, player = nullptr, body = nullptr, creator = nullptr;
    test_probe::read(scene, "PlayerCtrl", player);
    Field instance = creator_class ? api.class_get_field_from_name(creator_class, "Instance") : nullptr;
    if (!player || !instance || !api.field_static_get_value) { steering = false; return; }
    ui.keep(player);
    api.field_static_get_value(instance, &creator);
    test_probe::read(player, "PlayerRigid", body);
    if (!creator || !body) { steering = false; return; }
    ui.keep(creator);
    ui.keep(body);
    uint8_t fight = 1;
    int32_t state = 0;
    float now = 0;
    UnityVector3 p{}, v{};
    primordial::unbox(ui.call(find_method(creator_class, "get_InFightLevel", {}), creator, nullptr, "Steer fight"), fight);
    test_probe::read(player, "_curState", state);
    test_arena::clock_now(ui, now);
    if (!primordial::unbox(ui.call(find_method(rigid, "get_position", {}), body, nullptr, "Steer"), p) ||
        !primordial::unbox(ui.call(find_method(rigid, "get_velocity", {}), body, nullptr, "Steer"), v)) { steering = false; return; }
    const float dt = now - last_time;
    if (state == 3 && last_state != 3) ++pads_used;
    if (state == 1) { floor_y = p.y; falling = false; }
    else if (!falling && v.y < -200 && p.y < floor_y - 150) { falling = true; ++falls; }
    if (state != 1 && state == last_state && dt > 0.01f && dt < 0.2f) {
        const float a = (v.y - last_vy) / dt;
        if (a < -20 && a > -2000) fall_rate = fall_rate == 0 ? a : fall_rate * 0.6f + a * 0.4f;
    }
    last_time = now; last_vy = v.y; last_state = state;
    const int64_t ms = telemetry_now_ms();
    if (!fight && last_plan && ms - last_plan < 500) between_ms += ms - last_plan;
    last_plan = ms;
    if (fight && state == 1) { steering = false; return; }  // the last jump into a fight still needs the lane
    look(ui, creator_class, creator, scene_class, scene, p.y);
    target = choose(p.y, p.z, v.x, v.y, state == 1 || state == 13);
    steering = true;
    worst_ms = std::max(worst_ms, telemetry_now_ms() - ms);
    if (trace) {
        std::string near;
        for (const Pad& q : pads) if (q.x > -10 && q.x < 300) near += " " + std::to_string(static_cast<int>(q.x)) + "/" + std::to_string(static_cast<int>(q.y)) + "/" + std::to_string(static_cast<int>(q.z));
        std::string map;
        for (int i = 0; i < kLanes; ++i) { map += i ? "|" : ""; for (int d = 0; d < kSteps; ++d) map += ground[i][d] == 0 ? '.' : ground[i][d] > p.y + 8 ? '^' : ground[i][d] < p.y - 25 ? 'v' : '#'; }
        LOGI("STEER t=%.2f st=%d y=%.1f z=%.1f vx=%.1f vy=%.1f a=%.0f to=%.1f falls=%d pads=%s map=%s", now, state, p.y, p.z, v.x, v.y, fall_rate, target, falls, near.c_str(), map.c_str());
    }
}

inline void tick() {
    const int64_t now = telemetry_now_ms();
    if (!enabled || now < next_plan) return;
    next_plan = now + static_cast<int64_t>(50 / std::max(1.0f, test_arena::run_speed));
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    plan();
    quiet_invokes = quiet;
    last_error = saved;
}

// steer on | off | trace | read. "on" clears the counters.
inline std::string command(const std::vector<std::string>& r) {
    if (r[1] == "on" || r[1] == "off") { enabled = r[1] == "on"; steering = trace = false; if (enabled) { falls = pads_used = 0; between_ms = last_plan = worst_ms = 0; } }
    else if (r[1] == "trace") trace = true;
    else if (r[1] != "read") return qa_channel::error("steer on|off|trace|read");
    return "{\"ok\":true,\"on\":" + std::string(enabled ? "true" : "false") + ",\"falls\":" + std::to_string(falls) + ",\"jumps\":" + std::to_string(pads_used) +
           ",\"between_ms\":" + std::to_string(between_ms) + ",\"worst_ms\":" + std::to_string(worst_ms) + "}";
}

const bool linked = (qa_channel::steer_tick = &tick, qa_channel::steer = &command, true);

}  // namespace test_steer

namespace physics_guard {
void steer_lane(Obj player) {  // right before the physics step that moves the hero sideways
    if (!test_steer::enabled || !test_steer::steering) return;
    if (Field lane = api.class_get_field_from_name(api.object_get_class(player), "_rigZ")) api.field_set_value(player, lane, &test_steer::target);
}
}  // namespace physics_guard
