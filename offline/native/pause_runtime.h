#pragma once
// HTML pause menu (assets/ui/pause.html) over the frozen fight, v2.5.0.
//
// UIFightPanel.OnClickPauseFight (0x27B0BB0) is replaced: the original UIFightPause is
// never opened (on device it flashed over the HTML page: it loads asynchronously and
// animates its own alpha). The bridge does what that panel does underneath, as the
// 1.9.1 disassembly shows:
//   - freeze: UIFightPause.<DoOpen>b__11_1 -> GameSceneManager.Instance.ReqPauseFight(this, true).
//     ReqPauseFight keeps a List<Object> of requesters: the first one saves and zeroes
//     Time.timeScale, the last release restores it. The HTML pause requests with the
//     UIFightPanel instance (no UIFightPanel code calls ReqPauseFight itself).
//   - resume: UIFightPause.DoClose -> ReqPauseFight(this, false), then
//     EventManager.Instance.Raise(GameEventName.OnUserUnPauseGame). (DoClose also drops
//     its own OnClickAddTimeMask listener, which only exists on the panel.)
//   - end run: UIFightPause.<OnClickFinish>b__5_0 -> close (the DoClose above),
//     FightRecordManager.Instance.QuitMidway(), GameSceneManager.Instance.PlayerCtrl.TriggerFakeDie().
// UIFightPanel.OnApplicationFocus also ends in OnClickPauseFight, so focus loss opens
// the HTML pause too. If the freeze cannot be requested, the original runs (native pause).
// The run skills are HalidomManager.SelectHalidomIds, the list UIFightPause.DoOpen reads.
// Only UIFightPanel is covered (activity/endless/bounty fight panels keep the native pause).

namespace pause_rt {

using PauseClickOriginal = void (*)(Obj, Obj, Method);
PauseClickOriginal original_pause_click = nullptr;
PauseClickOriginal original_activity1_pause_click = nullptr;
PauseClickOriginal original_activity_fight_pause_click = nullptr;
using ClickBackOriginal = void (*)(Obj, uint8_t, uint8_t, Method);
ClickBackOriginal original_click_back = nullptr;
uint32_t req_handle = 0;     // GC handle of the UIFightPanel used as pause requester
bool page_open = false;

inline Method req_pause_method(Obj& gsm, Roots& roots) {
    Klass gsm_cls = find_class("", "GameSceneManager");
    gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
    return gsm_cls ? find_method(gsm_cls, "ReqPauseFight", {"UnityEngine.Object", "System.Boolean"}) : nullptr;
}

inline bool req_pause(Obj req, bool pause, Roots& roots) {
    Obj gsm = nullptr;
    Method m = req_pause_method(gsm, roots);
    if (!gsm || !m || !req) return false;
    uint8_t flag = pause ? 1 : 0;
    void* args[] = {req, &flag};
    return invoke(m, gsm, args, pause ? "GameSceneManager.ReqPauseFight(true) HTML pause"
                                      : "GameSceneManager.ReqPauseFight(false) HTML pause");
}

inline void raise_unpause_event(Roots& roots) {
    Klass names = find_class("", "GameEventName");
    Field f = names ? api.class_get_field_from_name(names, "OnUserUnPauseGame") : nullptr;
    Klass em_cls = find_class("", "EventManager");
    Obj em = em_cls ? singleton(em_cls, roots) : nullptr;
    Method raise = em_cls ? find_method(em_cls, "Raise", {"System.String"}) : nullptr;
    if (!f || !api.field_static_get_value || !em || !raise) {
        LOGE("HTML pause: OnUserUnPauseGame not raised (event API unavailable)");
        return;
    }
    Obj name = nullptr;
    api.field_static_get_value(f, &name);
    if (!name) return;
    roots.retain(name);
    void* args[] = {name};
    invoke(raise, em, args, "EventManager.Raise OnUserUnPauseGame");
}

// Releases the HTML pause request (idempotent).
inline void release_request(Roots& roots) {
    Obj req = req_handle ? api.gchandle_get_target(req_handle) : nullptr;
    if (req) {
        roots.retain(req);
        if (!req_pause(req, false, roots)) LOGE("HTML pause release failed: %s", last_error.c_str());
        raise_unpause_event(roots);
    }
    if (req_handle) { api.gchandle_free(req_handle); req_handle = 0; }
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

inline std::vector<int32_t> bonus_buff_ids;
inline bool quit_requested = false;
bool run_was_quit() { return quit_requested; }  // used by EndGame, compiled before this file

inline std::string build_pause_json() {
    const std::string saved_error = last_error;
    Roots roots;
    kinja::PauseState s;
    s.lang = current_game_language();
    const int32_t region = active_region.load();
    s.chapter = challenges_rt::in_activity_or_secret_run ? 0 : (region >= 2 ? region - 1 : 1);
    Klass data_cls = find_class("", "FightDataManager");
    Obj data = data_cls ? singleton(data_cls, roots) : nullptr;
    int32_t current = 0, count = 0;
    if (read_int_getter(data, data_cls, "get_CurrentRegion", current)) s.stage = current > 0 ? current : 1;
    if (read_int_getter(data, data_cls, "get_RegionCount", count)) s.max_stage = count > 0 ? count : 0;
    if (s.max_stage > 0 && s.stage > s.max_stage) s.stage = s.max_stage;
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
    const int32_t worn_weapon = challenges_rt::read_equipped_weapon_id();
    for (size_t i = 0; i < unique.size(); ++i) {
        Obj cfg = challenges_rt::config_row("HalidomCfg", unique[i], roots);
        if (!cfg) continue;
        kinja::PauseSkill k;
        k.id = unique[i];
        k.stacks = counts[i];
        int32_t qulity = 0, level = 0, max_level = 0, buff_id = 0, equip_id = 0;
        challenges_rt::read_cfg_int(cfg, "qulity", qulity);
        challenges_rt::read_cfg_int(cfg, "equip_id", equip_id);
        challenges_rt::read_cfg_int(cfg, "level", level);
        challenges_rt::read_cfg_int(cfg, "maxlevel", max_level);
        challenges_rt::read_cfg_int(cfg, "buff_id", buff_id);
        k.level = level;
        k.max_level = max_level;
        k.rarity = kinja::halidom_rarity_key(qulity);
        k.frame = kinja::halidom_frame(level, max_level, equip_id, worn_weapon, qulity);
        k.sprite = kinja::halidom_sprite(challenges_rt::read_cfg_string(cfg, "icon"));
        Obj buff = buff_id > 0 ? challenges_rt::config_row("BuffCfg", buff_id, roots) : nullptr;
        if (buff) {
            const std::string name_key = challenges_rt::read_cfg_string(buff, "buff_name_key");
            const std::string desc_key = challenges_rt::read_cfg_string(buff, "buff_desc_key");
            const std::string name = challenges_rt::page_text(name_key, roots);
            const std::string desc = challenges_rt::page_text(desc_key, roots);
            if (!name.empty() && name != name_key) k.name = name;
            if (!desc.empty() && desc != desc_key) k.desc = desc;
        }
        s.skills.push_back(k);
    }
    if (!bonus_buff_ids.empty()) {
        std::vector<int> bcounts;
        const std::vector<int> buniq = kinja::unique_in_order(bonus_buff_ids, bcounts);
        for (size_t i = 0; i < buniq.size(); ++i) {
            Obj buff = challenges_rt::config_row("BuffCfg", buniq[i], roots);
            if (!buff) continue;
            kinja::PauseSkill k;
            k.id = buniq[i];
            k.stacks = bcounts[i];
            int32_t lv = 1, qual = 1;
            challenges_rt::read_cfg_int(buff, "level", lv);
            challenges_rt::read_cfg_int(buff, "quality", qual);
            k.level = lv > 0 ? lv : 1;
            k.max_level = k.level;
            k.rarity = kinja::halidom_rarity_key(qual);
            k.frame = "dikuang";
            std::string bicon = challenges_rt::read_cfg_string(buff, "buff_icon");
            if (bicon == "gongjili_1" || bicon == "gongjili_2") bicon = "gongjili_3";
            else if (bicon == "gongsu_1" || bicon == "gongsu_2") bicon = "gongsu_3";
            else if (bicon == "baoji_1" || bicon == "baoji_2") bicon = "baoji_3";
            else if (bicon == "huifuxueliang_1") bicon = "huifuxueliang_2";
            k.sprite = kinja::halidom_sprite(bicon);
            const std::string name_key = challenges_rt::read_cfg_string(buff, "buff_name_key");
            const std::string desc_key = challenges_rt::read_cfg_string(buff, "buff_desc_key");
            const std::string name = challenges_rt::page_text(name_key, roots);
            const std::string desc = challenges_rt::page_text(desc_key, roots);
            if (!name.empty() && name != name_key && name != "#ERROR!") k.name = name;
            else k.name = challenges_rt::read_cfg_string(buff, "buff_name");
            if (!desc.empty() && desc != desc_key && desc != "#ERROR!") k.desc = desc;
            else k.desc = challenges_rt::read_cfg_string(buff, "buff_desc");
            s.skills.push_back(k);
        }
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

inline bool open_html_pause(Obj fight_panel, Roots& roots, const char* source) {
    if (!fight_panel || !req_pause(fight_panel, true, roots)) {
        LOGE("HTML pause (%s): freeze request failed (%s); native pause instead", source, last_error.c_str());
        return false;
    }
    if (req_handle) api.gchandle_free(req_handle);
    req_handle = api.gchandle_new(fight_panel, false);
    const std::string json = build_pause_json();
    page_open = true;
    challenges_rt::open_overlay_jni("pause", json, 0, 0, 0, 0, 0, 0, 0);
    LOGI("HTML pause (%s) opened without UIFightPause (%zu bytes)", source, json.size());
    return true;
}

inline void pause_click_hook(Obj self, Obj go, Method method) {
    const std::string saved_error = last_error;
    if (primordial::on_click(go)) { last_error = saved_error; return; }
    if (page_open || death_rt::is_open()) { last_error = saved_error; return; }
    Roots roots;
    if (!open_html_pause(self, roots, "button")) {
        last_error = saved_error;
        if (original_pause_click) original_pause_click(self, go, method);
        return;
    }
    last_error = saved_error;
}

inline void activity1_pause_click_hook(Obj self, Obj go, Method method) {
    const std::string saved_error = last_error;
    if (primordial::on_click(go)) { last_error = saved_error; return; }
    if (page_open || death_rt::is_open()) { last_error = saved_error; return; }
    Roots roots;
    if (!open_html_pause(self, roots, "activity1-button")) {
        last_error = saved_error;
        if (original_activity1_pause_click) original_activity1_pause_click(self, go, method);
        return;
    }
    last_error = saved_error;
}

inline void activity_fight_pause_click_hook(Obj self, Obj go, Method method) {
    const std::string saved_error = last_error;
    if (primordial::on_click(go)) { last_error = saved_error; return; }
    if (page_open || death_rt::is_open()) { last_error = saved_error; return; }
    Roots roots;
    if (!open_html_pause(self, roots, "secret-button")) {
        last_error = saved_error;
        if (original_activity_fight_pause_click) original_activity_fight_pause_click(self, go, method);
        return;
    }
    last_error = saved_error;
}

inline bool ui_is_open(Obj ui_mgr, Method check_m, const char* ui_name, Roots& roots) {
    if (!ui_mgr || !check_m || !api.string_new) return false;
    Obj s = roots.retain(api.string_new(ui_name));
    if (!s) return false;
    void* args[] = {s};
    Obj box = nullptr;
    if (!invoke(check_m, ui_mgr, args, "UIManager.CheckUiIsOpen", &box) || !box) return false;
    roots.retain(box);
    void* raw = api.object_unbox(box);
    return raw && (*static_cast<uint8_t*>(raw) != 0);
}

// Mirrors UIManager.ClickBack (0x125F780) fight branch so Android Back opens HTML pause
// instead of calling UIManager.Open<UIFightPause>() directly in normal chapter runs.
inline void click_back_hook(Obj ui_mgr, uint8_t is_double, uint8_t is_showing_tip, Method method) {
    const std::string saved_error = last_error;
    if (page_open || death_rt::is_open()) { last_error = saved_error; return; }
    Roots roots;
    bool handle_in_html = false;
    Obj fight_panel = nullptr;
    do {
        if (!ui_mgr) break;
        // 1. Tutorial (SceneDataManager.CurRegion == 1): original returns immediately.
        Klass sdm_cls = find_class("", "SceneDataManager");
        Obj sdm = sdm_cls ? singleton(sdm_cls, roots) : nullptr;
        Field cur_region_f = sdm_cls ? api.class_get_field_from_name(sdm_cls, "CurRegion") : nullptr;
        if (sdm && cur_region_f) {
            int32_t cur_region = 0;
            api.field_get_value(sdm, cur_region_f, &cur_region);
            if (cur_region == 1) break;
        }
        // 2. GameSceneManager.InFight (ObscuredBool): only intercept during active fight.
        Klass gsm_cls = find_class("", "GameSceneManager");
        Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
        Field in_fight_f = gsm_cls ? api.class_get_field_from_name(gsm_cls, "InFight") : nullptr;
        if (!gsm || !in_fight_f) break;
        alignas(16) unsigned char ob_val[64] = {};
        api.field_get_value(gsm, in_fight_f, ob_val);
        Klass ob_cls = find_class("CodeStage.AntiCheat.ObscuredTypes", "ObscuredBool");
        Method decrypt = ob_cls ? find_method(ob_cls, "GetDecrypted", {}) : nullptr;
        Obj plain = nullptr;
        const bool in_fight = decrypt && invoke(decrypt, ob_val, nullptr, "ObscuredBool.GetDecrypted InFight", &plain) &&
                              plain && api.object_unbox(plain) && (*static_cast<uint8_t*>(api.object_unbox(plain)) != 0);
        if (!in_fight) break;
        // 3. Preserve original ClickBack checks for other fight popups / non-standard fight panels.
        Klass ui_cls = api.object_get_class(ui_mgr);
        Method check_m = ui_cls ? find_method(ui_cls, "CheckUiIsOpen", {"System.String"}) : nullptr;
        Method get_base_m = ui_cls ? find_method(ui_cls, "GetUiBase", {"System.String"}) : nullptr;
        if (!check_m || !get_base_m) break;
        if (ui_is_open(ui_mgr, check_m, "UIActivity7FightPanel", roots)) break;
        if (ui_is_open(ui_mgr, check_m, "UIQuickBuyDiamond", roots)) break;
        if (ui_is_open(ui_mgr, check_m, "UIFightFail", roots)) break;
        if (ui_is_open(ui_mgr, check_m, "UIFightPause", roots)) break;
        const char* active_panel_name = nullptr;
        if (ui_is_open(ui_mgr, check_m, "UIFightPanel", roots)) active_panel_name = "UIFightPanel";
        else if (ui_is_open(ui_mgr, check_m, "UIActivity1FightPanel", roots)) active_panel_name = "UIActivity1FightPanel";
        else if (ui_is_open(ui_mgr, check_m, "UIActivityFightPanel", roots)) active_panel_name = "UIActivityFightPanel";
        else if (ui_is_open(ui_mgr, check_m, "UIActivityBossFightPanel", roots)) active_panel_name = "UIActivityBossFightPanel";
        if (!active_panel_name) break;
        Obj fp_name = api.string_new ? roots.retain(api.string_new(active_panel_name)) : nullptr;
        if (!fp_name) break;
        void* args[] = {fp_name};
        Obj panel = nullptr;
        if (!invoke(get_base_m, ui_mgr, args, "UIManager.GetUiBase(fightPanel)", &panel) || !panel) break;
        roots.retain(panel);
        fight_panel = panel;
        handle_in_html = true;
    } while (false);

    if (handle_in_html && open_html_pause(fight_panel, roots, "back")) {
        last_error = saved_error;
        return;
    }
    last_error = saved_error;
    if (original_click_back) original_click_back(ui_mgr, is_double, is_showing_tip, method);
}

// Replaces UIActivityBossFightPanel.<>c.<DoAwake>b__30_0 (0x100dc8c) so Endless Boss's pause
// button opens pause.html instead of the legacy native UIFightPause. The Celestial special button
// shares this callback.
inline void activity_boss_pause_click_hook(Obj /*closure*/, Obj go, Method) {
    const std::string saved_error = last_error;
    if (primordial::on_click(go)) { last_error = saved_error; return; }
    Roots roots;
    Klass ui_cls = find_class("", "UIManager");
    Obj ui_mgr = ui_cls ? singleton(ui_cls, roots) : nullptr;
    Method get_base_m = ui_cls ? find_method(ui_cls, "GetUiBase", {"System.String"}) : nullptr;
    Obj panel = nullptr;
    if (ui_mgr && get_base_m && api.string_new) {
        Obj name = roots.retain(api.string_new("UIActivityBossFightPanel"));
        if (name) {
            void* args[] = {name};
            if (invoke(get_base_m, ui_mgr, args, "UIManager.GetUiBase(UIActivityBossFightPanel)", &panel) && panel) {
                roots.retain(panel);
            }
        }
    }
    if (panel) open_html_pause(panel, roots, "boss_btn");
    last_error = saved_error;
}

// GameSceneManager.OnNetworkStateChange (0x2694170) only exists to schedule UIFightPause
// when the device loses network during a fight. Offline mode ignores network transitions.
inline void network_state_change_hook(Obj, uint8_t, Method) {}

// 501 resume, 502 end run. The WebView stays up (eating taps) until this ran.
inline std::string handle_action(int32_t action) {
    const std::string saved_error = last_error;
    Roots roots;
    page_open = false;
    release_request(roots);
    if (action == 502) {
        quit_requested = true;
        Klass frm_cls = find_class("", "FightRecordManager");
        Obj frm = frm_cls ? singleton(frm_cls, roots) : nullptr;
        Method quit = frm_cls ? find_method(frm_cls, "QuitMidway", {}) : nullptr;
        if (!frm || !quit || !invoke(quit, frm, nullptr, "FightRecordManager.QuitMidway HTML pause"))
            LOGE("HTML pause end: QuitMidway failed: %s", last_error.c_str());
        Klass gsm_cls = find_class("", "GameSceneManager");
        Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
        Field pf = gsm_cls ? api.class_get_field_from_name(gsm_cls, "PlayerCtrl") : nullptr;
        Obj player = nullptr;
        if (gsm && pf) api.field_get_value(gsm, pf, &player);
        Klass pc_cls = player ? api.object_get_class(player) : nullptr;
        Method die = pc_cls ? find_method(pc_cls, "TriggerFakeDie", {}, true) : nullptr;
        if (player) roots.retain(player);
        if (!player || !die || !invoke(die, player, nullptr, "PlayerCtrl.TriggerFakeDie HTML pause"))
            LOGE("HTML pause end: TriggerFakeDie failed: %s", last_error.c_str());
        else
            LOGI("HTML pause: run ended (QuitMidway + TriggerFakeDie)");
    } else {
        LOGI("HTML pause: resumed");
    }
    challenges_rt::close_overlay_jni(false);
    last_error = saved_error;
    return "";
}

// New fight: drop a request left by a pause that never got resume/end.
void on_enter_fight() {
    bonus_buff_ids.clear();
    quit_requested = false;
    challenges_rt::in_activity_or_secret_run = false;
    challenges_rt::returning_from_activity_run = false;
    if (!page_open && !req_handle) return;
    Roots roots;
    LOGE("HTML pause: stale pause request at EnterFight; released");
    page_open = false;
    release_request(roots);
}

}  // namespace pause_rt
