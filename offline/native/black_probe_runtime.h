#pragma once
// Runtime glue of the black tier lab probe (black_probe.h). Compiled only with
// KINJA_OFFLINE_BLACK_PROBE (build-native.ps1 -BlackProbe); normal builds have none of it.
// Everything runs on the Unity thread. A provisional button on the right side of
// UIFightPanel toggles the touch lock (drags that start on a button do not reach the hero);
// the counters are drawn under it, because the save and logs cannot be read without ADB.
#if KINJA_OFFLINE_BLACK_PROBE
bool patch_entry(uintptr_t base, uintptr_t rva, const std::array<uint8_t, 16>& expected,
                 const char* name, uintptr_t replacement);
void* make_entry_trampoline(uintptr_t base, uintptr_t method_va,
                            const std::array<uint8_t, 16>& expected);

namespace black_probe {

using DoUpdateOriginal = void (*)(Obj, float, Method);
using ProcessRequestOriginal = bool (*)(Obj, const int32_t*, Method);
DoUpdateOriginal original_do_update = nullptr;
ProcessRequestOriginal original_process_request = nullptr;

constexpr const char* kButtonName = "OfflineBlack.Probe";
constexpr const char* kTextName = "OfflineBlack.ProbeText";
constexpr const char* kLabelTemplatePath = "Centent/DynamicPanel2/Top/txtWaveLevel/txtWaveLevelTips";
// Units from the top anchor (720 wide). The shortest screen is 1280 units high.
constexpr float kButtonX = 285.0f, kButtonY = -760.0f, kTextX = 345.0f, kTextY = -330.0f;
constexpr int kButtonWidth = 96, kButtonHeight = 108, kTextSize = 20;
constexpr int64_t kSampleMs = 500;

kinja::ProbeStats stats;
kinja::TouchGate gate;
int32_t taps = 0;
bool lock_enabled = false;
std::string last_run;
int64_t next_sample_ms = 0;
int bullet_failures = 0;
double fight_seconds = 0;

template <typename T>
bool unbox(Obj boxed, T& value) {
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    if (!raw) return false;
    std::memcpy(&value, raw, sizeof(T));
    return true;
}

inline void on_enter_fight() {
    if (stats.main_hits > 0) {
        last_run = kinja::probe_last_text(stats);
        LOGI("KINJA_BLACK_PROBE previous run: %s", last_run.c_str());
    }
    stats = kinja::ProbeStats{};
    fight_seconds = 0;
    bullet_failures = 0;
    next_sample_ms = 0;
}

inline void on_hit(int32_t enemy_id, bool main_attack) { kinja::probe_hit(stats, enemy_id, main_attack, telemetry_now_ms()); }
inline void on_kill(int32_t instance_id, bool boss) { kinja::probe_kill(stats, instance_id, boss, telemetry_now_ms()); }

// UIFightPanel.OnClickPauseFight also receives the probe button (same delegate type).
inline bool on_click(Obj go) {
    if (!go) return false;
    backup_ui::Ui ui;
    Obj name = ui.call(find_method(find_class("UnityEngine", "Object"), "get_name", {}), go, nullptr, "Probe clicked object");
    if (!name) return false;
    std::string text;
    const uint16_t* chars = api.string_chars(name);
    for (int i = 0; i < api.string_length(name); ++i) if (chars[i] < 128) text += static_cast<char>(chars[i]);
    if (text != kButtonName) return false;
    ++taps;
    lock_enabled = !lock_enabled;
    next_sample_ms = 0;
    LOGI("KINJA_BLACK_PROBE button tap=%d lock=%d", taps, lock_enabled ? 1 : 0);
    return true;
}

// InputInfo is larger than 16 bytes, so AAPCS64 passes a pointer to the caller's copy;
// its first field is ButtonState.
inline bool process_request_hook(Obj self, const int32_t* info, Method method) {
    const bool leaked = info && kinja::touch_event(gate, *info);
    if (leaked && lock_enabled) return true;
    return original_process_request(self, info, method);
}

inline void sample_combo() {
    Roots roots;
    Klass cls = find_class("", "MultiKillManager");
    Obj manager = cls ? singleton(cls, roots) : nullptr;
    Method get = cls ? find_method(cls, "get_ComboCount", {}) : nullptr;
    Obj boxed = nullptr;
    int32_t combo = 0;
    if (manager && get && invoke(get, manager, nullptr, "MultiKillManager.get_ComboCount probe", &boxed) && unbox(boxed, combo))
        kinja::probe_combo(stats, combo);
}

inline void sample_weapon() {
    Roots roots;
    Klass cls = find_class("", "EquipManager");
    Obj manager = cls ? singleton(cls, roots) : nullptr;
    Field field = cls ? api.class_get_field_from_name(cls, "EquipWeaponId") : nullptr;
    if (manager && field && type_name(api.field_get_type(field)) == "System.Int32") api.field_get_value(manager, field, &stats.weapon);
}

inline void sample_enemies(backup_ui::Ui& ui) {
    Klass gsm_cls = find_class("", "GameSceneManager"), cam_cls = find_class("UnityEngine", "Camera");
    Obj gsm = gsm_cls ? singleton(gsm_cls, ui.roots) : nullptr;
    Method list_m = nullptr, data_m = nullptr;
    if (gsm_cls) {
        void* it = nullptr;
        while (Method m = api.class_get_methods(gsm_cls, &it)) {
            const char* name = api.method_get_name(m);
            if (std::strcmp(name, "GetWidgetGosByWidgetSubType") == 0 && api.method_get_param_count(m) == 4) list_m = m;
            if (std::strcmp(name, "GetInstanceDataByInstanceId") == 0 && api.method_get_param_count(m) == 1) data_m = m;
        }
    }
    if (!gsm || !list_m || !data_m) return;
    // 25 = BeAtkTrap: the type every attackable enemy has. With a null cache the original
    // returns the list it rebuilds each frame; it is only read here.
    int32_t type = 25;
    uint8_t enemy = 1, force = 0;
    void* list_args[] = {&type, &enemy, nullptr, &force};
    Obj list = ui.call(list_m, gsm, list_args, "Probe attackable enemies");
    Method count_m = list ? find_method(api.object_get_class(list), "get_Count", {}, true) : nullptr;
    int32_t count = 0;
    if (!count_m || !unbox(ui.call(count_m, list, nullptr, "Probe enemy count"), count) || count < 0 || count > 512) return;
    Obj camera = cam_cls ? ui.call(find_method(cam_cls, "get_main", {}), nullptr, nullptr, "Probe main camera") : nullptr;
    Method viewport = cam_cls ? find_method(cam_cls, "WorldToViewportPoint", {"UnityEngine.Vector3"}) : nullptr;
    Method item_m = nullptr;
    void* it = nullptr;
    while (Method m = api.class_get_methods(api.object_get_class(list), &it))
        if (std::strcmp(api.method_get_name(m), "get_Item") == 0 && api.method_get_param_count(m) == 1) item_m = m;
    Method id_m = find_method(find_class("UnityEngine", "Object"), "GetInstanceID", {});
    Method position_m = find_method(ui.transform, "get_position", {});
    if (!item_m || !id_m || !position_m) return;
    int32_t alive = 0, visible = camera && viewport ? 0 : -1;
    bool boss = false;
    UnityVector3 hero{};
    Obj hero_t = ui.call(find_method(gsm_cls, "get_PlayerPoint", {}), gsm, nullptr, "Probe hero point");
    const bool has_hero = hero_t && unbox(ui.call(position_m, hero_t, nullptr, "Probe hero position"), hero);
    float distance = has_hero ? 0.0f : -1.0f;
    for (int32_t i = 0; i < count; ++i) {
        void* index[] = {&i};
        Obj go = ui.call(item_m, list, index, "Probe enemy item");
        int32_t id = 0;
        if (!go || !unbox(ui.call(id_m, go, nullptr, "Probe enemy id"), id)) continue;
        void* id_args[] = {&id};
        Obj data = ui.call(data_m, gsm, id_args, "Probe enemy data");
        const auto flag = [&](const char* name) {
            Field f = data ? api.class_get_field_from_name(api.object_get_class(data), name) : nullptr;
            uint8_t value = 0;
            if (f && type_name(api.field_get_type(f)) == "System.Boolean") api.field_get_value(data, f, &value);
            return value != 0;
        };
        if (!data || flag("Die") || flag("Ignore")) continue;
        ++alive;
        boss = boss || flag("IsBoss");
        UnityVector3 pos{}, view{};
        Obj t = ui.trans(go);
        if (!t || !unbox(ui.call(position_m, t, nullptr, "Probe enemy position"), pos)) continue;
        if (has_hero) distance = std::max(distance, std::hypot(pos.x - hero.x, pos.z - hero.z));
        if (visible < 0) continue;
        void* pos_args[] = {&pos};
        if (unbox(ui.call(viewport, camera, pos_args, "Probe enemy viewport"), view) &&
            view.z > 0 && view.x >= 0 && view.x <= 1 && view.y >= 0 && view.y <= 1) ++visible;
    }
    kinja::probe_enemies(stats, alive, visible, boss, static_cast<int32_t>(distance));
}

inline void sample_bullets(backup_ui::Ui& ui) {
    if (bullet_failures >= 3) return;
    Klass cls = find_class("", "BulletShooter");
    Method all = cls ? find_method(cls, "GetAllEnemyBullet", {}) : nullptr;
    Obj list = all ? ui.call(all, nullptr, nullptr, "Probe enemy bullets") : nullptr;
    Method count_m = list ? find_method(api.object_get_class(list), "get_Count", {}, true) : nullptr;
    int32_t count = 0;
    if (count_m && unbox(ui.call(count_m, list, nullptr, "Probe bullet count"), count)) {
        stats.bullets_max = std::max(stats.bullets_max, count);
        stats.bullets_read = true;
        bullet_failures = 0;
    } else ++bullet_failures;
}

inline Obj create(backup_ui::Ui& ui, Obj top_t, Obj root, Obj panel) {
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Obj template_t = ui.find(root, kLabelTemplatePath);
    Obj tex = pacts_rt::load_icon_texture(ui.roots);
    if (!uitex_cls || !set_tex || !template_t || !tex) return nullptr;
    Obj button = pacts_rt::add_texture(ui, ui.go(top_t), kButtonName, uitex_cls, set_tex, tex,
                                       kButtonWidth, kButtonHeight, 120, kButtonX, kButtonY);
    if (!button) return nullptr;
    if (!ui.collider(button) || !ui.bind(button, panel, "OnClickPauseFight")) {
        LOGE("KINJA_BLACK_PROBE button has no click: %s", last_error.c_str());
        ui.active(button, false);
    }
    Obj text = ui.add_label(ui.go(top_t), ui.go(template_t), kTextName, "", 420, 30, kTextSize, 121, kTextX, kTextY);
    Obj lw = text ? ui.comp(text, ui.label) : nullptr;
    if (!lw) return nullptr;
    // Same label setup as the v2.4.4 in-run list: free anchor, top-right pivot, grows down.
    void* no_target[] = {nullptr};
    if (Method m = find_method(find_class("", "UIRect"), "SetAnchor", {"UnityEngine.GameObject"}, true))
        ui.run(m, lw, no_target, "Probe label anchor");
    int32_t top_right = 2, right = 3, resize_freely = 2;
    void* pivot[] = {&top_right};
    void* align[] = {&right};
    void* overflow[] = {&resize_freely};
    ui.run(find_method(ui.widget, "set_pivot", {"UIWidget.Pivot"}, true), lw, pivot, "Probe label pivot");
    ui.run(find_method(ui.label, "set_alignment", {"NGUIText.Alignment"}), lw, align, "Probe label alignment");
    ui.run(find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true), lw, overflow, "Probe label overflow");
    ui.position(text, kTextX, kTextY);
    ui.active(text, true);
    LOGI("KINJA_BLACK_PROBE button and counters created");
    return text;
}

inline void draw(backup_ui::Ui& ui, Obj panel) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Probe panel transform");
    Obj top_t = root ? ui.find(root, pacts_rt::kFightTopPath) : nullptr;
    if (!top_t) return;
    Obj text_t = ui.find(top_t, kTextName);
    Obj text = text_t ? ui.go(text_t) : nullptr;
    if (!text && !ui.find(top_t, kButtonName)) text = create(ui, top_t, root, panel);
    Obj lw = text ? ui.comp(text, ui.label) : nullptr;
    if (lw) ui.text(lw, kinja::probe_text(stats, gate, taps, lock_enabled, last_run).c_str(), kTextSize);
}

inline void do_update_hook(Obj self, float delta, Method method) {
    original_do_update(self, delta, method);
    if (delta > 0 && delta < 1) fight_seconds += delta;
    stats.fight_ms = static_cast<int64_t>(fight_seconds * 1000);
    const int64_t now = telemetry_now_ms();
    if (now < next_sample_ms) return;
    next_sample_ms = now + kSampleMs;
    const std::string saved_error = last_error;
    {
        backup_ui::Ui ui;
        sample_weapon();
        sample_combo();
        sample_enemies(ui);
        sample_bullets(ui);
        draw(ui, self);
    }
    last_error = saved_error;
}

inline void install(uintptr_t base) {
    const std::array<uint8_t,16> update = {
        0xff,0x03,0x06,0xd1, 0xeb,0x2b,0x10,0x6d, 0xe9,0x23,0x11,0x6d, 0xfc,0x6f,0x12,0xa9
    };
    if (void* t = make_entry_trampoline(base, 0x27b74dc, update)) {
        original_do_update = reinterpret_cast<DoUpdateOriginal>(t);
        if (!patch_entry(base, 0x27b74dc, update, "UIFightPanel.DoUpdate probe", reinterpret_cast<uintptr_t>(&do_update_hook)))
            LOGE("KINJA_BLACK_PROBE DoUpdate hook: %s", last_error.c_str());
    }
    const std::array<uint8_t,16> request = {
        0xff,0x83,0x04,0xd1, 0xe8,0x73,0x00,0xfd, 0xfc,0x77,0x00,0xf9, 0xf6,0x57,0x0f,0xa9
    };
    if (void* t = make_entry_trampoline(base, 0x2721534, request)) {
        original_process_request = reinterpret_cast<ProcessRequestOriginal>(t);
        if (!patch_entry(base, 0x2721534, request, "PlayerCtrl.ProcessRequest probe", reinterpret_cast<uintptr_t>(&process_request_hook)))
            LOGE("KINJA_BLACK_PROBE ProcessRequest hook: %s", last_error.c_str());
    }
    LOGI("KINJA_BLACK_PROBE hooks requested");
}

}  // namespace black_probe
#endif
