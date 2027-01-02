#pragma once
// Defect of the original 1.9.1: when the hero is hurt, GameSceneManager.OnHeroBruise stops the clock (timeScale = 0) for
// the impact. If the frame is slow and still has a physics step to run, PlayerCtrl.FixedUpdate divides the next jump by
// that zero, the position becomes NaN and the hero leaves the screen for good. With the clock stopped no time passes, so
// the step is skipped; the jump stays in the queue for the next one.

namespace physics_guard {

void (*original_fixed_update)(Obj, Method) = nullptr;
int32_t skipped = 0;
#ifdef KINJA_OFFLINE_QA_CHANNEL
bool guard = true, force_stop = false;  // tools/qa: reproduce the defect on demand (test_probe.h)
bool stop_clock_with_jump(Obj player);
void steer_lane(Obj player);  // test_steer.h
#endif

inline float clock_speed() {
    static const Method get = [] {
        Klass time = find_class("UnityEngine", "Time");
        return time ? find_method(time, "get_timeScale", {}) : nullptr;
    }();
    Obj boxed = nullptr;
    float speed = 1;
    if (get && invoke(get, nullptr, nullptr, "Physics clock", &boxed) && boxed)
        if (const void* raw = api.object_unbox(boxed)) std::memcpy(&speed, raw, sizeof(speed));
    return speed;
}

[[gnu::noinline]] inline bool clock_stopped(Obj self) {
    const std::string saved = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    bool stopped = false;
#ifdef KINJA_OFFLINE_QA_CHANNEL
    steer_lane(self);
    if (force_stop) stop_clock_with_jump(self);
    stopped = guard && clock_speed() <= 0;
#else
    (void)self;
    stopped = clock_speed() <= 0;
#endif
    quiet_invokes = quiet;
    last_error = saved;
    if (stopped && ++skipped <= 5) LOGI("Physics step skipped with the clock stopped (%d)", skipped);
    return stopped;
}

// No frame may stay in the way of an exception of the original (see UIBase.Update in primordial_runtime.h).
inline void fixed_update_hook(Obj self, Method method) {
    if (clock_stopped(self)) return;
    [[clang::musttail]] return original_fixed_update(self, method);
}

inline void install_hooks(uintptr_t base) {
    const std::array<uint8_t, 16> prologue = {
        0xff,0xc3,0x01,0xd1, 0xec,0x13,0x00,0xfd, 0xeb,0x2b,0x03,0x6d, 0xe9,0x23,0x04,0x6d
    };
    void* trampoline = make_entry_trampoline(base, 0x272040c, prologue);
    if (!trampoline) { LOGE("Could not allocate PlayerCtrl.FixedUpdate trampoline"); return; }
    original_fixed_update = reinterpret_cast<void (*)(Obj, Method)>(trampoline);
    if (!patch_entry(base, 0x272040c, prologue, "PlayerCtrl.FixedUpdate", reinterpret_cast<uintptr_t>(&fixed_update_hook)))
        LOGE("Could not install PlayerCtrl.FixedUpdate hook: %s", last_error.c_str());
}

}  // namespace physics_guard
