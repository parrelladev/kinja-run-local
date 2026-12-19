#pragma once
// HTML pause menu (assets/ui/pause.html) over the frozen fight, v2.5.0.
//
// UIFightPanel.OnClickPauseFight (0x27B0BB0) is trampolined: the original still opens
// the original UIFightPause (UIManager.Open, which freezes the fight), then the native
// panel is made invisible (alpha 0 on its UIPanels) and the HTML page is shown on top.
// The page opens at once; the panel may load asynchronously (FetchPrefabAsync), so it
// is hidden as soon as it exists (action 503 retries from the page).
// Disassembly (1.9.1):
//   - resume  = UIFightPause.<OnClickClose>b__10_0 -> UIManager.Close(this);
//               UIFightPause.DoClose -> GameSceneManager.ReqPauseFight(this, false).
//   - end run = UIFightPause.<OnClickFinish>b__5_0 -> UIManager.Close(this),
//               FightRecordManager.QuitMidway(), PlayerCtrl.TriggerFakeDie().
// Both are invoked on the same instance, so the original freeze/unfreeze and quit stay
// exactly as in the game. UIFightPause.DoOpen/DoClose are NOT hooked (v141 crash rule).
// The run skills are HalidomManager.SelectHalidomIds, the list UIFightPause.DoOpen reads.
// Fail-safe: if the panel cannot be hidden, the page closes and the native pause stays;
// resume/end close the WebView only after the original callback ran (no tap reaches
// the invisible native buttons in between). Only UIFightPanel is covered (activity/endless/bounty
// fight panels keep the native pause).

namespace pause_rt {

using PauseClickOriginal = void (*)(Obj, Obj, Method);
PauseClickOriginal original_pause_click = nullptr;
uint32_t pause_handle = 0;   // GC handle of the hidden UIFightPause
bool page_open = false;

inline void release_handle() {
    if (pause_handle) { api.gchandle_free(pause_handle); pause_handle = 0; }
}

inline Obj find_fight_pause(Roots& roots) {
    Klass obj_cls = find_class("UnityEngine", "Object");
    Klass pause_cls = find_class("", "UIFightPause");
    Method find_obj = obj_cls ? find_method(obj_cls, "FindObjectOfType", {"System.Type"}, true) : nullptr;
    if (!find_obj || !pause_cls) return nullptr;
    Obj type = roots.retain(api.type_get_object(api.class_get_type(pause_cls)));
    if (!type) return nullptr;
    void* args[] = {type};
    Obj found = nullptr;
    if (!invoke(find_obj, nullptr, args, "Object.FindObjectOfType UIFightPause", &found) || !found) return nullptr;
    return roots.retain(found);
}

// Sets alpha on every UIPanel under the pause root (including inactive children).
inline bool set_pause_alpha(Obj pause, float alpha, Roots& roots) {
    backup_ui::Ui ui;
    Klass panel_cls = find_class("", "UIPanel");
    Klass arr_cls = find_class("System", "Array");
    Obj go = pause ? ui.go(pause) : nullptr;
    Method get_children = ui.game ? find_method(ui.game, "GetComponentsInChildren", {"System.Type", "System.Boolean"}) : nullptr;
    Method set_alpha = panel_cls ? find_method(panel_cls, "set_alpha", {"System.Single"}, true) : nullptr;
    Method arr_len = arr_cls ? find_method(arr_cls, "get_Length", {}) : nullptr;
    Method arr_get = arr_cls ? find_method(arr_cls, "GetValue", {"System.Int32"}) : nullptr;
    if (!go || !get_children || !set_alpha || !arr_len || !arr_get) return false;
    Obj type = roots.retain(api.type_get_object(api.class_get_type(panel_cls)));
    bool include_inactive = true;
    void* args[] = {type, &include_inactive};
    Obj panels = nullptr;
    if (!type || !invoke(get_children, go, args, "UIFightPause GetComponentsInChildren UIPanel", &panels) || !panels) return false;
    roots.retain(panels);
    Obj len_box = nullptr;
    if (!invoke(arr_len, panels, nullptr, "UIPanel[].get_Length", &len_box) || !len_box) return false;
    roots.retain(len_box);
    const int32_t count = *static_cast<int32_t*>(api.object_unbox(len_box));
    int32_t changed = 0;
    for (int32_t i = 0; i < count; ++i) {
        void* idx[] = {&i};
        Obj panel = nullptr;
        if (!invoke(arr_get, panels, idx, "UIPanel[].GetValue", &panel) || !panel) continue;
        roots.retain(panel);
        void* a[] = {&alpha};
        if (invoke(set_alpha, panel, a, "UIPanel.set_alpha pause")) ++changed;
    }
    LOGI("UIFightPause alpha=%.0f on %d/%d panels", alpha, changed, count);
    return changed > 0;
}

// UIFightPause.DoOpen -> UIBase.PopupObjTween -> AlphaUpTween (0x141E0F0): sets the
// root panel alpha and starts DOTween.To(alpha -> 1).SetTarget(this).SetUpdate(true),
// which would undo alpha 0 a frame later (seen on device: old pause over the new one).
// Kill the tweens targeting the instance first (the open callback is an empty lambda,
// <>c.<DoOpen>b__11_0), then hide.
inline void kill_pause_tweens(Obj pause, Roots& roots) {
    Klass dotween = find_class("DG.Tweening", "DOTween");
    Method kill = dotween ? find_method(dotween, "Kill", {"System.Object", "System.Boolean"}) : nullptr;
    if (!kill || !pause) return;
    bool complete = false;
    void* args[] = {pause, &complete};
    Obj killed = nullptr;
    if (invoke(kill, nullptr, args, "DOTween.Kill UIFightPause", &killed) && killed) {
        roots.retain(killed);
        if (void* raw = api.object_unbox(killed)) {
            const int32_t n = *static_cast<int32_t*>(raw);
            if (n > 0) LOGI("HTML pause killed %d UIFightPause tween(s)", n);
        }
    }
}

inline bool hide_pause(Obj pause, Roots& roots) {
    kill_pause_tweens(pause, roots);
    return set_pause_alpha(pause, 0.0f, roots);
}

inline bool read_int_getter(Obj target, Klass cls, const char* method, int32_t& out) {
    Method m = cls ? find_method(cls, method, {}) : nullptr;
    Obj box = nullptr;
    if (!target || !m || !invoke(m, target, nullptr, method, &box) || !box) return false;
    void* raw = api.object_unbox(box);
    if (!raw) return false;
    out = *static_cast<int32_t*>(raw);
    return true;
}

inline std::vector<int> read_run_skill_ids(Roots& roots) {
    std::vector<int> ids;
    Klass mgr_cls = find_class("", "HalidomManager");
    Obj mgr = mgr_cls ? singleton(mgr_cls, roots) : nullptr;
    Field f = mgr_cls ? api.class_get_field_from_name(mgr_cls, "SelectHalidomIds") : nullptr;
    if (!mgr || !f) return ids;
    Obj list = nullptr;
    api.field_get_value(mgr, f, &list);
    if (!list) return ids;
    roots.retain(list);
    Klass list_cls = api.object_get_class(list);
    int32_t count = 0;
    if (!read_int_getter(list, list_cls, "get_Count", count) || count <= 0) return ids;
    Method get_item = find_method(list_cls, "get_Item", {"System.Int32"});
    if (!get_item) return ids;
    for (int32_t i = 0; i < count && i < 200; ++i) {
        void* a[] = {&i};
        Obj box = nullptr;
        if (!invoke(get_item, list, a, "SelectHalidomIds.get_Item", &box) || !box) continue;
        roots.retain(box);
        if (void* raw = api.object_unbox(box)) ids.push_back(*static_cast<int32_t*>(raw));
    }
    return ids;
}

inline std::string build_pause_json() {
    const std::string saved_error = last_error;
    Roots roots;
    kinja::PauseState s;
    s.lang = current_game_language();
    const int32_t region = active_region.load();
    s.chapter = region >= 2 ? region - 1 : 1;
    Klass data_cls = find_class("", "FightDataManager");
    Obj data = data_cls ? singleton(data_cls, roots) : nullptr;
    int32_t current = 0, count = 0;
    if (read_int_getter(data, data_cls, "get_CurrentRegion", current)) s.stage = current > 0 ? current : 1;
    if (read_int_getter(data, data_cls, "get_RegionCount", count)) s.max_stage = count > 0 ? count : 0;
    if (s.max_stage > 0 && s.stage > s.max_stage) s.stage = s.max_stage;
    // Gold of this run as the offline settlement counts it: kill gold so far plus
    // ground coins since EnterFight (Pact bonus excluded: it is paid only on victory).
    int64_t gold = run_gold_payout.load();
    int64_t coins = 0;
    if (read_fight_coin_count(coins)) {
        const int64_t baseline = run_pickup_coin_baseline.load();
        gold += (baseline >= 0 && coins >= baseline) ? coins - baseline : coins;
    }
    s.gold = gold;
    const uint32_t mask = pacts_rt::run_mask.load();
    int32_t fury = 0;
    {
        std::lock_guard<std::mutex> lock(pacts_rt::fury_mutex);
        fury = pacts_rt::fury_state.stacks;
    }
    for (int i = 0; i < kinja::kPactCount; ++i) {
        if (!kinja::pact_active(mask, i)) continue;
        kinja::PausePact p;
        p.index = i;
        p.key = kinja::pact_def(i).id;
        p.bonus_pct = kinja::pact_def(i).bonus_pct;
        if (i == kinja::kPactFury) { p.stacks = fury; p.max_stacks = kinja::kFuryMaxStacks; }
        s.pacts.push_back(p);
    }
    std::vector<int> counts;
    const std::vector<int> unique = kinja::unique_in_order(read_run_skill_ids(roots), counts);
    for (size_t i = 0; i < unique.size(); ++i) {
        Obj cfg = challenges_rt::config_row("HalidomCfg", unique[i], roots);
        if (!cfg) continue;
        kinja::PauseSkill k;
        k.id = unique[i];
        k.stacks = counts[i];
        int32_t qulity = 0, level = 0, max_level = 0, buff_id = 0;
        challenges_rt::read_cfg_int(cfg, "qulity", qulity);
        challenges_rt::read_cfg_int(cfg, "level", level);
        challenges_rt::read_cfg_int(cfg, "maxlevel", max_level);
        challenges_rt::read_cfg_int(cfg, "buff_id", buff_id);
        k.level = level;
        k.max_level = max_level;
        k.rarity = kinja::halidom_rarity_key(qulity);
        k.sprite = kinja::halidom_sprite(challenges_rt::read_cfg_string(cfg, "icon"));
        Obj buff = buff_id > 0 ? challenges_rt::config_row("BuffCfg", buff_id, roots) : nullptr;
        if (buff) {
            const std::string name_key = challenges_rt::read_cfg_string(buff, "buff_name_key");
            const std::string desc_key = challenges_rt::read_cfg_string(buff, "buff_desc_key");
            const std::string name = challenges_rt::translate_key(name_key, roots);
            const std::string desc = challenges_rt::translate_key(desc_key, roots);
            if (!name.empty() && name != name_key) k.name = name;
            if (!desc.empty() && desc != desc_key) k.desc = desc;
        }
        s.skills.push_back(k);
    }
    // Same audio/sensitivity values the Settings modal shows (actions 301/302/303 persist them).
    const std::string settings = challenges_rt::build_settings_ui_json();
    int64_t v = 0;
    if (json_read_int(settings, "sound", v)) s.sound = static_cast<int>(v);
    if (json_read_int(settings, "music", v)) s.music = static_cast<int>(v);
    if (json_read_int(settings, "sensitivity", v)) s.sensitivity = static_cast<int>(v);
    last_error = saved_error;
    return kinja::pause_json(s);
}

// Finds the UIFightPause and hides it. UIManager.Open<T> -> DoLoadUI<T> uses
// ResourceManager.FetchPrefabAsync when the panel is not cached, so on the first pause
// of a session the instance may appear a few frames after OnClickPauseFight returns:
// the page retries through action 503. Each call also re-applies the hiding, which
// covers anything the open flow animates later (DoOpen also schedules a delayed call).
inline bool try_attach(Roots& roots) {
    Obj pause = pause_handle ? api.gchandle_get_target(pause_handle) : nullptr;
    if (pause) {
        roots.retain(pause);
        hide_pause(pause, roots);
        return true;
    }
    release_handle();
    pause = find_fight_pause(roots);
    if (!pause) return false;
    if (!hide_pause(pause, roots)) {
        // Cannot hide it: give the player the native pause instead of two stacked menus.
        LOGE("HTML pause: could not hide UIFightPause; closing the page, native pause kept");
        set_pause_alpha(pause, 1.0f, roots);
        page_open = false;
        challenges_rt::close_overlay_jni(false);
        return false;
    }
    pause_handle = api.gchandle_new(pause, false);
    return true;
}

inline void pause_click_hook(Obj self, Obj go, Method method) {
    if (original_pause_click) original_pause_click(self, go, method);
    const std::string saved_error = last_error;
    if (page_open) { last_error = saved_error; return; }
    release_handle();
    const std::string json = build_pause_json();
    page_open = true;
    challenges_rt::open_overlay_jni("pause", json, 0, 0, 0, 0, 0, 0, 0);
    Roots roots;
    const bool attached = try_attach(roots);
    LOGI("HTML pause opened (%zu bytes, attached=%d)", json.size(), attached ? 1 : 0);
    last_error = saved_error;
}

// 501 resume, 502 end run, 503 attach retry from the page.
inline std::string handle_action(int32_t action) {
    const std::string saved_error = last_error;
    Roots roots;
    if (action == 503) {
        const bool attached = page_open && try_attach(roots);
        last_error = saved_error;
        return attached ? "{\"attached\":true}" : "";
    }
    Obj pause = pause_handle ? api.gchandle_get_target(pause_handle) : nullptr;
    if (pause) roots.retain(pause);
    else pause = find_fight_pause(roots);
    page_open = false;
    if (!pause) {
        LOGE("HTML pause action %d: UIFightPause not found; closing the page only", action);
    } else {
        Klass pause_cls = find_class("", "UIFightPause");
        const char* name = action == 502 ? "<OnClickFinish>b__5_0" : "<OnClickClose>b__10_0";
        Method m = pause_cls ? find_method(pause_cls, name, {}) : nullptr;
        if (!m || !invoke(m, pause, nullptr, std::string("UIFightPause.") + name + " from HTML pause"))
            LOGE("HTML pause action %d failed: %s", action, last_error.c_str());
        else
            LOGI("HTML pause action %d -> UIFightPause.%s", action, name);
        // Alpha is not restored here: a pooled UIFightPause gets it back from AlphaUpTween on
        // its next open, and restoring now could flash the old menu during a close tween.
    }
    release_handle();
    // The WebView stayed up (eating taps) until the original callback ran.
    challenges_rt::close_overlay_jni(false);
    last_error = saved_error;
    return "";
}

}  // namespace pause_rt
