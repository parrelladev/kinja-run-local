#pragma once
// HTML death / resurgence screen (assets/ui/death.html) over the frozen fight, v2.5.0.
//
// GameSceneManager.OnHeroDie (0x26957DC) is the sole caller of UIManager.Open<UIResurgenceTips>()
// in 1.9.1 (confirmed by GOT/xref scan). Instead of opening UIResurgenceTips and hiding it
// (which flashes over the WebView due to async prefab load + scale/alpha tweens), this hook
// reproduces the exact decision tree of OnHeroDie:
//   - IsDryRun / unfinished new-player guide / FreeResurgence / FightRecordManager.CanRelay ->
//     delegates untouched to the original OnHeroDie.
//   - Checks the 3 revive slots in order:
//       1) !this._resurgence && SceneDataManager.IsChallengedRegion(3)
//       2) TalentManager.CheckTalentActActive(109) && !FightDataManager.GetBool("talent_reborn")
//       3) PlayerDataManager.CheckPlayerStatusValue("10") >= 1 && !FightDataManager.GetBool("fail_gift_reborn")
//     If none is available -> delegates to original OnHeroDie (1.0s delayed QuitMidway()).
//   - If a slot is available -> freezes via GameSceneManager.ReqPauseFight(self, true), marks the
//     exact same fields/flags (FightOver=true, _resurgence or talent_reborn/fail_gift_reborn, and
//     FeaturesManager.UpdateProgressLevel for slot 1), and opens assets/ui/death.html.
//     If ReqPauseFight fails -> falls back to original OnHeroDie (which opens UIResurgenceTips,
//     still guarded by resurgence_tips_do_open_hook).
//
// Actions (UnityMain, via OfflineActivity.handleChallengesAction):
//   - 601 (Reviver): releases ReqPauseFight, runs execute_local_resurgence(true) ->
//     GameSceneManager.OnResurgenceSucceed (starts DoResurgence + native 3-2-1 UIResurgenceCountdown),
//     and closes the overlay. Refused under Hardcore Pact.
//   - 602 (Desistir / Ver Resultado / Timeout): releases ReqPauseFight, calls
//     FightRecordManager.QuitMidway() (exact route of UIResurgenceTips.<OnClickClose>b__10_1 ->
//     ReqFightResult -> EndGame -> end_game_hook, preserving v164 100% boss defeat payout),
//     and closes the overlay.

namespace death_rt {

using OnHeroDieOriginal = void (*)(Obj, Method);
OnHeroDieOriginal original_on_hero_die = nullptr;
uint32_t req_handle = 0;   // GC handle of the GameSceneManager used as pause requester
bool page_open = false;

inline bool is_open() { return page_open; }

inline bool read_static_bool(Klass cls, const char* field_name, bool& out) {
    if (!cls || !api.field_static_get_value) return false;
    Field f = api.class_get_field_from_name(cls, field_name);
    if (!f) return false;
    uint8_t val = 0;
    api.field_static_get_value(f, &val);
    out = val != 0;
    return true;
}

inline bool read_instance_bool(Obj obj, Klass cls, const char* field_name, bool& out) {
    if (!obj || !cls) return false;
    Field f = api.class_get_field_from_name(cls, field_name);
    if (!f) return false;
    uint8_t val = 0;
    api.field_get_value(obj, f, &val);
    out = val != 0;
    return true;
}

inline bool write_instance_bool(Obj obj, Klass cls, const char* field_name, bool val) {
    if (!obj || !cls) return false;
    Field f = api.class_get_field_from_name(cls, field_name);
    if (!f) return false;
    uint8_t b = val ? 1 : 0;
    api.field_set_value(obj, f, &b);
    return true;
}

inline bool invoke_bool(Method m, Obj target, void** args, const char* label, bool& out, Roots& roots) {
    if (!m || !target) return false;
    Obj box = nullptr;
    if (!invoke(m, target, args, label, &box) || !box) return false;
    roots.retain(box);
    void* raw = api.object_unbox(box);
    if (!raw) return false;
    out = (*static_cast<uint8_t*>(raw)) != 0;
    return true;
}

inline bool invoke_int(Method m, Obj target, void** args, const char* label, int32_t& out, Roots& roots) {
    if (!m || !target) return false;
    Obj box = nullptr;
    if (!invoke(m, target, args, label, &box) || !box) return false;
    roots.retain(box);
    void* raw = api.object_unbox(box);
    if (!raw) return false;
    out = *static_cast<int32_t*>(raw);
    return true;
}

inline bool fight_data_get_bool(Obj fdm, Klass fdm_cls, const char* key, Roots& roots) {
    if (!fdm || !fdm_cls) return false;
    Method m = find_method(fdm_cls, "GetBool", {"System.String"});
    Obj k = api.string_new ? roots.retain(api.string_new(key)) : nullptr;
    if (!m || !k) return false;
    void* args[] = {k};
    bool val = false;
    return invoke_bool(m, fdm, args, "FightDataManager.GetBool HTML death", val, roots) && val;
}

inline void fight_data_set_bool(Obj fdm, Klass fdm_cls, const char* key, bool val, Roots& roots) {
    if (!fdm || !fdm_cls) return;
    Method m = find_method(fdm_cls, "SetBool", {"System.String", "System.Boolean"});
    Obj k = api.string_new ? roots.retain(api.string_new(key)) : nullptr;
    if (!m || !k) return;
    uint8_t b = val ? 1 : 0;
    void* args[] = {k, &b};
    invoke(m, fdm, args, "FightDataManager.SetBool HTML death");
}

inline void release_request(Roots& roots) {
    Obj req = req_handle ? api.gchandle_get_target(req_handle) : nullptr;
    if (req) {
        roots.retain(req);
        if (!pause_rt::req_pause(req, false, roots))
            LOGE("HTML death release failed: %s", last_error.c_str());
    }
    if (req_handle) { api.gchandle_free(req_handle); req_handle = 0; }
}

inline void on_hero_die_hook(Obj self, Method method) {
    const std::string saved_error = last_error;
    if (page_open) {
        last_error = saved_error;
        return;
    }
    Roots roots;
    Klass gsm_cls = self ? api.object_get_class(self) : find_class("", "GameSceneManager");
    if (!self || !gsm_cls) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 1. IsDryRun -> original
    bool dry_run = false;
    if (read_static_bool(gsm_cls, "IsDryRun", dry_run) && dry_run) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 2. Unfinished new player guide -> original (free tutorial revive)
    Klass pgm_cls = find_class("", "PlayerGuideManager");
    Obj pgm = pgm_cls ? singleton(pgm_cls, roots) : nullptr;
    Method check_guide = pgm_cls ? find_method(pgm_cls, "CheckIsFinishNewPlayerGuide", {}) : nullptr;
    bool finished_guide = false;
    if (!invoke_bool(check_guide, pgm, nullptr, "CheckIsFinishNewPlayerGuide", finished_guide, roots) || !finished_guide) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 3. FreeResurgence buff/talent -> original (auto free revive)
    bool free_resurgence = false;
    if (read_instance_bool(self, gsm_cls, "FreeResurgence", free_resurgence) && free_resurgence) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 4. FightRecordManager.CanRelay (endless pvp relay) or Activity run -> original
    if (activity_rt::is_in_activity_fight(roots)) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }
    Klass frm_cls = find_class("", "FightRecordManager");
    Obj frm = frm_cls ? singleton(frm_cls, roots) : nullptr;
    bool can_relay = false;
    if (frm && read_instance_bool(frm, frm_cls, "CanRelay", can_relay) && can_relay) {
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 5. Evaluate the 3 revive slots of GameSceneManager.OnHeroDie (1.9.1).
    Klass sdm_cls = find_class("", "SceneDataManager");
    Obj sdm = sdm_cls ? singleton(sdm_cls, roots) : nullptr;
    Method is_challenged = sdm_cls ? find_method(sdm_cls, "IsChallengedRegion", {"System.Int32"}) : nullptr;
    int32_t region3 = 3;
    void* r3_args[] = {&region3};
    bool primary_eligible = false;
    invoke_bool(is_challenged, sdm, r3_args, "SceneDataManager.IsChallengedRegion(3)", primary_eligible, roots);
    bool primary_used = false;
    read_instance_bool(self, gsm_cls, "_resurgence", primary_used);

    Klass tm_cls = find_class("", "TalentManager");
    Obj tm = tm_cls ? singleton(tm_cls, roots) : nullptr;
    Method check_talent = tm_cls ? find_method(tm_cls, "CheckTalentActActive", {"TalentAct"}) : nullptr;
    int32_t talent109 = 109;
    void* t109_args[] = {&talent109};
    bool talent_eligible = false;
    if (!check_talent) LOGE("HTML death: TalentManager.CheckTalentActActive(TalentAct) not found");
    invoke_bool(check_talent, tm, t109_args, "TalentManager.CheckTalentActActive(109)", talent_eligible, roots);

    Klass fdm_cls = find_class("", "FightDataManager");
    Obj fdm = fdm_cls ? singleton(fdm_cls, roots) : nullptr;
    const bool talent_used = fight_data_get_bool(fdm, fdm_cls, "talent_reborn", roots);

    Klass pdm_cls = find_class("", "PlayerDataManager");
    Obj pdm = pdm_cls ? singleton(pdm_cls, roots) : nullptr;
    Method check_status = pdm_cls ? find_method(pdm_cls, "CheckPlayerStatusValue", {"System.String"}) : nullptr;
    Obj key10 = api.string_new ? roots.retain(api.string_new("10")) : nullptr;
    void* k10_args[] = {key10};
    int32_t status10 = 0;
    const bool gift_eligible = key10 && invoke_int(check_status, pdm, k10_args, "CheckPlayerStatusValue(10)", status10, roots) && status10 >= 1;
    const bool gift_used = fight_data_get_bool(fdm, fdm_cls, "fail_gift_reborn", roots);

    int slot = 0;
    if (primary_eligible && !primary_used) slot = 1;
    else if (talent_eligible && !talent_used) slot = 2;
    else if (gift_eligible && !gift_used) slot = 3;

    if (slot == 0) {
        // No revive prompt in the original game: runs the 1.0s delayed QuitMidway().
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 6. Freeze the fight before mutating state; fallback to original UIResurgenceTips on failure.
    if (!pause_rt::req_pause(self, true, roots)) {
        LOGE("HTML death: freeze request failed (%s); native UIResurgenceTips instead", last_error.c_str());
        last_error = saved_error;
        if (original_on_hero_die) original_on_hero_die(self, method);
        return;
    }

    // 7. Reproduce the exact state updates OnHeroDie performs before opening UIResurgenceTips.
    if (slot == 1) {
        write_instance_bool(self, gsm_cls, "_resurgence", true);
        write_instance_bool(self, gsm_cls, "FightOver", true);
        Klass fm_cls = find_class("", "FeaturesManager");
        Obj fm = fm_cls ? singleton(fm_cls, roots) : nullptr;
        Method upd = fm_cls ? find_method(fm_cls, "UpdateProgressLevel", {}) : nullptr;
        if (fm && upd) invoke(upd, fm, nullptr, "FeaturesManager.UpdateProgressLevel HTML death");
    } else if (slot == 2) {
        fight_data_set_bool(fdm, fdm_cls, "talent_reborn", true, roots);
        write_instance_bool(self, gsm_cls, "FightOver", true);
    } else if (slot == 3) {
        fight_data_set_bool(fdm, fdm_cls, "fail_gift_reborn", true, roots);
        write_instance_bool(self, gsm_cls, "FightOver", true);
    }

    if (req_handle) api.gchandle_free(req_handle);
    req_handle = api.gchandle_new(self, false);
    page_open = true;

    const int revives_max = (primary_eligible ? 1 : 0) + (talent_eligible ? 1 : 0) + (gift_eligible ? 1 : 0);
    const int revives_used = (primary_eligible && primary_used ? 1 : 0)
                           + (talent_eligible && talent_used ? 1 : 0)
                           + (gift_eligible && gift_used ? 1 : 0);
    const bool hardcore = pacts_rt::hardcore_active();

    kinja::DeathState s;
    s.lang = current_game_language();
    const int32_t region = active_region.load();
    s.chapter = region >= 2 ? region - 1 : 1;
    int32_t current = 0, count = 0;
    if (pause_rt::read_int_getter(fdm, fdm_cls, "get_CurrentRegion", current)) s.stage = current > 0 ? current : 1;
    if (pause_rt::read_int_getter(fdm, fdm_cls, "get_RegionCount", count)) s.max_stage = count > 0 ? count : 0;
    if (s.max_stage > 0 && s.stage > s.max_stage) s.stage = s.max_stage;
    s.hardcore = hardcore;
    s.revives_max = hardcore ? 0 : revives_max;
    s.revives_used = hardcore ? 0 : revives_used;
    s.can_revive = !hardcore && (revives_max - revives_used) > 0;
    s.countdown = 10;

    const std::string json = kinja::death_json(s);
    challenges_rt::open_overlay_jni("death", json, 0, 0, 0, 0, 0, 0, 0);
    LOGI("HTML death opened without UIResurgenceTips (slot=%d revives=%d/%d hardcore=%d %zu bytes)",
         slot, revives_used, revives_max, hardcore ? 1 : 0, json.size());
    last_error = saved_error;
}

// 601 revive, 602 give up (button / timeout / no_revive). Runs on UnityMain.
inline std::string handle_action(int32_t action) {
    const std::string saved_error = last_error;
    Roots roots;
    if (action == 601) {
        if (pacts_rt::hardcore_active()) {
            LOGE("HTML death: revive rejected under Hardcore Pact");
            last_error = saved_error;
            return "{\"reviveFailed\":\"hardcore\"}";
        }
        release_request(roots);
        Obj response = execute_local_resurgence(true, roots);
        if (!response) {
            const std::string err = last_error.empty() ? "Revive failed" : last_error;
            LOGE("HTML death: revive failed: %s", err.c_str());
            // Re-freeze so the scene does not stay running behind the still-open death modal.
            Klass gsm_cls = find_class("", "GameSceneManager");
            Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
            if (gsm && pause_rt::req_pause(gsm, true, roots)) {
                if (req_handle) api.gchandle_free(req_handle);
                req_handle = api.gchandle_new(gsm, false);
            }
            last_error = saved_error;
            return std::string("{\"reviveFailed\":\"") + kinja::json_escape(err) + "\"}";
        }
        page_open = false;
        LOGI("HTML death: revived via OnResurgenceSucceed");
        challenges_rt::close_overlay_jni(false);
        last_error = saved_error;
        return "{\"closed\":true}";
    }

    // 602 give up / view result / timeout -> exact route of UIResurgenceTips.<OnClickClose>b__10_1.
    page_open = false;
    release_request(roots);
    Klass frm_cls = find_class("", "FightRecordManager");
    Obj frm = frm_cls ? singleton(frm_cls, roots) : nullptr;
    Method quit = frm_cls ? find_method(frm_cls, "QuitMidway", {}) : nullptr;
    if (!frm || !quit || !invoke(quit, frm, nullptr, "FightRecordManager.QuitMidway HTML death"))
        LOGE("HTML death give up: QuitMidway failed: %s", last_error.c_str());
    else
        LOGI("HTML death: gave up (QuitMidway)");
    challenges_rt::close_overlay_jni(false);
    last_error = saved_error;
    return "{\"closed\":true}";
}

// New fight: drop any stale freeze left by a death screen that never completed.
void on_enter_fight() {
    if (!page_open && !req_handle) return;
    Roots roots;
    LOGE("HTML death: stale death pause request at EnterFight; released");
    page_open = false;
    release_request(roots);
}

}  // namespace death_rt
