#pragma once
// Test copies only (KINJA_OFFLINE_QA_CHANNEL): what the hero was doing in the last frames before its position became
// invalid. Keeps a ring of frames and writes it to the log, once per run, at the first NaN. Look for "PROBE".

namespace test_probe {

struct Frame {
    float time = 0, scale = 0, dt = 0, x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    float speed_add = 0, velocity_x = 0, addition_x = 0, rig_z = 0, down = 0, mouse = 0;
    int32_t state = 0, last_state = 0, forces = 0, screen = 0, hp = 0;
    UnityVector3 force{};
    float level_speed = 0;
};
constexpr size_t kFrames = 150;
std::array<Frame, kFrames> ring;
size_t used = 0;
void* seen_player = nullptr;
bool dumped = false;

template <typename T> inline void read(Obj o, const char* name, T& out) {
    Field f = o ? api.class_get_field_from_name(api.object_get_class(o), name) : nullptr;
    if (f) api.field_get_value(o, f, &out);
}
inline bool bad(float v) { return !(v > -1e8f && v < 1e8f); }

inline void line(size_t i) {
    const Frame& f = ring[i % kFrames];
    LOGI("PROBE t=%.3f scale=%.4f dt=%.4f pos=%.2f,%.2f,%.2f vel=%.2f,%.2f,%.2f state=%d<-%d velX=%.2f add=%.3f addX=%.2f rigZ=%.2f down=%.1f forces=%d head=%.1f,%.1f,%.1f mouse=%.1f screen=%d",
         f.time, f.scale, f.dt, f.x, f.y, f.z, f.vx, f.vy, f.vz, f.state, f.last_state, f.velocity_x, f.speed_add, f.addition_x,
         f.rig_z, f.down, f.forces, f.force.x, f.force.y, f.force.z, f.mouse, f.screen);
}

inline bool set_clock(float value) {
    Klass time = find_class("UnityEngine", "Time");
    void* args[] = {&value};
    return time && invoke(find_method(time, "set_timeScale", {"System.Single"}), nullptr, args, "Probe clock");
}
bool clock_held = false;

inline void tick() {
    if (clock_held) {  // the forced stop lasts until the end of its frame
        clock_held = false;
        const std::string error = last_error;
        set_clock(1);
        last_error = error;
    }
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    {
        backup_ui::Ui ui;
        Klass scene_class = find_class("", "GameSceneManager"), time = find_class("UnityEngine", "Time");
        Obj scene = scene_class ? singleton(scene_class, ui.roots) : nullptr, player = nullptr, body = nullptr;
        read(scene, "PlayerCtrl", player);
        if (player) { ui.roots.retain(player); read(player, "PlayerRigid", body); }
        if (player != seen_player) { seen_player = player; used = 0; dumped = false; }
        if (body && !dumped) {
            ui.roots.retain(body);
            Frame f;
            Klass rigid = find_class("UnityEngine", "Rigidbody");
            UnityVector3 v{};
            primordial::unbox(ui.call(find_method(time, "get_time", {}), nullptr, nullptr, "Probe"), f.time);
            primordial::unbox(ui.call(find_method(time, "get_timeScale", {}), nullptr, nullptr, "Probe"), f.scale);
            primordial::unbox(ui.call(find_method(time, "get_deltaTime", {}), nullptr, nullptr, "Probe"), f.dt);
            if (primordial::unbox(ui.call(find_method(rigid, "get_position", {}), body, nullptr, "Probe"), v)) { f.x = v.x; f.y = v.y; f.z = v.z; }
            if (primordial::unbox(ui.call(find_method(rigid, "get_velocity", {}), body, nullptr, "Probe"), v)) { f.vx = v.x; f.vy = v.y; f.vz = v.z; }
            read(player, "_speedAdd", f.speed_add); read(player, "_velocityX", f.velocity_x); read(player, "AdditionVelocityX", f.addition_x);
            read(player, "_rigZ", f.rig_z); read(player, "_curState", f.state); read(player, "_lastState", f.last_state);
            read(player, "_setMouseX", f.mouse); read(player, "_screenWidth", f.screen);
            UnityVector3 down{};
            read(player, "_downForce", down);
            f.down = down.y;
            Obj queue = nullptr;
            read(player, "_forceQueue", queue);
            if (queue) {
                ui.roots.retain(queue);
                primordial::unbox(ui.call(find_method(api.object_get_class(queue), "get_Count", {}, true), queue, nullptr, "Probe"), f.forces);
                if (f.forces > 0 && primordial::unbox(ui.call(find_method(api.object_get_class(queue), "Peek", {}, true), queue, nullptr, "Probe"), v))
                    f.force = {v.x, v.y, v.z};
            }
            const bool broken = bad(f.x) || bad(f.y) || bad(f.z) || bad(f.vx) || bad(f.vy) || bad(f.vz) || bad(f.rig_z);
            // Every open screen ticks once per frame: one line is enough, unless something changed inside the frame.
            const bool same = used > 0 && ring[(used - 1) % kFrames].time == f.time && ring[(used - 1) % kFrames].scale == f.scale;
            if (!same || broken) ring[used++ % kFrames] = f;
            if (broken) {
                dumped = true;
                LOGI("PROBE hero position became invalid; last %zu frames", std::min(used, kFrames));
                for (size_t i = used > kFrames ? used - kFrames : 0; i < used; ++i) line(i);
            }
        }
    }
    quiet_invokes = quiet;
    last_error = saved;
}

// probe stop: the next jump meets a stopped clock with the guard on; probe break: the same with the guard off, which
// shows the defect of the original. probe read: steps skipped so far and whether the position is still valid.
inline std::string command(const std::vector<std::string>& r) {
    if (r[1] == "stop" || r[1] == "break") {
        physics_guard::guard = r[1] == "stop";
        physics_guard::force_stop = true;
        return "{\"ok\":true}";
    }
    if (r[1] != "read") return qa_channel::error("probe stop|break|read");
    return "{\"ok\":true,\"skipped\":" + std::to_string(physics_guard::skipped) + ",\"waiting\":" + (physics_guard::force_stop ? "true" : "false") +
           ",\"broken\":" + (dumped ? "true" : "false") + "}";
}

const bool linked = (qa_channel::probe_tick = &tick, qa_channel::probe = &command, true);

}  // namespace test_probe

namespace physics_guard {
bool stop_clock_with_jump(Obj player) {
    Obj queue = nullptr, boxed = nullptr;
    test_probe::read(player, "_forceQueue", queue);
    int32_t forces = 0;
    if (!queue || !invoke(find_method(api.object_get_class(queue), "get_Count", {}, true), queue, nullptr, "Probe queue", &boxed) ||
        !primordial::unbox(boxed, forces) || forces <= 0 || !test_probe::set_clock(0)) return false;
    force_stop = false;
    test_probe::clock_held = true;
    LOGI("PROBE clock stopped with %d jump(s) waiting, guard=%d", forces, guard ? 1 : 0);
    return true;
}
}  // namespace physics_guard
