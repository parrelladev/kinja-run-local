#pragma once
// Runtime glue for the Punishment Pacts (offline/native/pacts.h): saved state and
// the per-run snapshot used by the combat hooks. Included early in
// offline_bridge.cpp (before the combat hooks); the Home entry and the HTML modal
// live in pacts_home.h, included after backup_ui.h/challenges_runtime.h.

namespace pacts_rt {

inline std::string state_path() { return files_dir + "/offline_save/pacts_state.json"; }

// Missing file = no pact (new profile or save older than v2.4.0).
inline bool load_mask(uint32_t& mask) {
    mask = 0;
    std::ifstream saved(state_path(), std::ios::binary);
    if (!saved) return true;
    const std::string json((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    if (!kinja::pacts_state_from_json(json, mask)) {
        mask = 0;
        return fail("Malformed pacts_state.json; pacts disabled until it is fixed");
    }
    return true;
}

inline bool save_mask(uint32_t mask) {
    const std::string json = kinja::pacts_state_to_json(mask);
    uint32_t readback = 0;
    if (!write_file(state_path(), json) || !load_mask(readback) || readback != mask)
        return fail("Cannot persist pacts_state.json");
    return true;
}

// Chapter space: chapter = region - 1. Frontier = highest unlocked chapter.
inline int32_t frontier_chapter() {
    const std::string regions = load_seed("seed_regions.json");
    int64_t max_region = 0;
    if (!json_read_int(regions, "MaxRegion", max_region) || max_region < 2 || max_region > INT32_MAX) return 0;
    return static_cast<int32_t>(max_region - 1);
}

inline int32_t selected_chapter() {
    Roots roots;
    Klass scene_class = find_class("", "SceneDataManager");
    Obj scene = scene_class ? singleton(scene_class, roots) : nullptr;
    Field field = scene_class ? api.class_get_field_from_name(scene_class, "CurSelectRegion") : nullptr;
    if (!scene || !field) return 0;
    int32_t region = 0;
    api.field_get_value(scene, field, &region);
    return region >= 2 ? region - 1 : 0;
}

// ---- Per-run snapshot (set at EnterFight, read by the combat hooks) ----------
std::atomic<uint32_t> run_mask{0};
// The in-run HUD (pacts_home.h) redraws when this is set: new run, Fury stacks changed,
// Hardcore lost to a revive.
std::atomic<bool> hud_dirty{false};
std::mutex fury_mutex;
kinja::FuryState fury_state;

inline void begin_run(int32_t region_id) {
    const std::string saved_error = last_error;
    uint32_t mask = 0;
    if (!load_mask(mask)) LOGE("Pacts at EnterFight: %s", last_error.c_str());
    const int32_t chapter = region_id >= 2 ? region_id - 1 : 0;
    const int32_t frontier = frontier_chapter();
    last_error = saved_error;
    if (mask != 0 && !kinja::pacts_unlocked(frontier)) {
        LOGI("Pacts still locked: mask=%u ignored, frontier=%d", mask, frontier);
        mask = 0;
    }
    if (mask != 0 && !kinja::pact_chapter_allowed(chapter, frontier)) {
        LOGI("Pacts suspended for this run: mask=%u chapter=%d window=%d..%d", mask, chapter,
             kinja::pact_window_low(frontier), frontier);
        mask = 0;
    }
    run_mask.store(mask);
    {
        std::lock_guard<std::mutex> lock(fury_mutex);
        fury_state = kinja::FuryState{};
    }
    hud_dirty.store(true);
    if (mask != 0)
        LOGI("Pacts active for this run: mask=%u count=%d bonus=%d%% chapter=%d", mask,
             kinja::pact_count(mask), kinja::pact_bonus_percent(mask), chapter);
}

inline int64_t outgoing_damage(int64_t damage) {
    const uint32_t mask = run_mask.load();
    if (mask == 0 || damage <= 0) return damage;
    int32_t stacks = 0;
    if (kinja::pact_active(mask, kinja::kPactFury)) {
        std::lock_guard<std::mutex> lock(fury_mutex);
        stacks = fury_state.stacks;
    }
    return kinja::pact_outgoing_damage(damage, mask, stacks);
}

// force_kill (falls, scripted deaths) is never touched.
inline int32_t incoming_damage(int32_t damage, bool force_kill) {
    const uint32_t mask = run_mask.load();
    if (mask == 0 || damage <= 0 || force_kill) return damage;
    bool broken = false;
    if (kinja::pact_active(mask, kinja::kPactFury)) {
        std::lock_guard<std::mutex> lock(fury_mutex);
        broken = kinja::fury_on_hit(fury_state);
    }
    if (broken) hud_dirty.store(true);
    return kinja::pact_incoming_damage(damage, mask, broken);
}

inline void on_kill() {
    if (!kinja::pact_active(run_mask.load(), kinja::kPactFury)) return;
    std::lock_guard<std::mutex> lock(fury_mutex);
    const int32_t before = fury_state.stacks;
    kinja::fury_on_kill(fury_state);
    if (fury_state.stacks != before) {
        hud_dirty.store(true);
        LOGI("Pact Fury stacks=%d kills=%d", fury_state.stacks, fury_state.kills_since_hit);
    }
}

inline bool hardcore_active() { return kinja::pact_active(run_mask.load(), kinja::kPactHardcore); }

}  // namespace pacts_rt
