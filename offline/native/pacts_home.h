#pragma once
// Punishment Pacts: Home entry (NGUI button next to Play), HTML modal, Play
// blocking outside the chapter window and the modal actions. Unity thread only.
// Included after backup_ui.h and challenges_runtime.h (uses backup_ui::Ui and
// challenges_rt::open_overlay_jni). See analysis/native/PACTS_HOME_V2_4.md.

namespace pacts_rt {

constexpr const char* kHomeButtonName = "OfflinePacts.Open";
constexpr const char* kHomeBadgeName = "OfflinePacts.Badge";
// Left side column, like the original event icons: Top/leftIconGrid sits at local (-282, -408)
// with one icon every 120 units (first slot btnPiggy at y 0, hidden offline). The button is a
// child of Top, outside the grid, so UpdateMenusShrink/UpdateLeftShrink never move or hide it.
constexpr const char* kHomeParentPath = "Content/Page/Main/Top";
constexpr const char* kHomeLabelTemplatePath = "Content/Page/Main/Top/StoragePanel/imgStorageBg/btnSetting/txtSetting";
// Device checks: v2.4.1 (-290, 270) next to Play covered the chapter arrow; v2.4.2 above the
// arrow was too big. Side-icon size now, with a small label under it.
constexpr float kHomeButtonX = -282.0f;
constexpr float kHomeButtonY = -408.0f;
constexpr int kHomeIconWidth = 76;
constexpr int kHomeIconHeight = 85;  // 228x256 PNG aspect
constexpr int kHomeBadgeWidth = 150;
constexpr int kHomeBadgeSize = 20;
uint32_t home_handle = 0;
uint32_t icon_tex_handle = 0;

inline std::string build_ui_json() {
    uint32_t mask = 0;
    const std::string saved_error = last_error;
    if (!load_mask(mask)) LOGE("Pacts UI: %s", last_error.c_str());
    const std::string json = kinja::pacts_ui_json(mask, current_game_language(), frontier_chapter(), selected_chapter());
    last_error = saved_error;
    return json;
}

inline void open_modal() {
    challenges_rt::open_overlay_jni("pacts", build_ui_json(), 0, 0, 0, 0, 0, 0, 0);
    LOGI("HTML Pacts modal opened");
}

inline Obj load_icon_texture(Roots& roots) {
    if (icon_tex_handle) {
        Obj cached = api.gchandle_get_target(icon_tex_handle);
        if (cached) return roots.retain(cached);
        api.gchandle_free(icon_tex_handle);
        icon_tex_handle = 0;
    }
    if (!api.object_new) return nullptr;
    const std::string png = read_asset("ui/icon_pacts.png");
    if (png.empty()) return nullptr;
    const std::string b64 = challenges_rt::base64_encode(png);
    Klass conv_cls = find_class("System", "Convert");
    Method from_b64 = conv_cls ? find_method(conv_cls, "FromBase64String", {"System.String"}) : nullptr;
    Klass tex2d_cls = find_class("UnityEngine", "Texture2D");
    Method tex_ctor = tex2d_cls ? find_method(tex2d_cls, ".ctor", {"System.Int32", "System.Int32"}) : nullptr;
    Klass img_conv_cls = find_class("UnityEngine", "ImageConversion");
    Method load_img = img_conv_cls ? find_method(img_conv_cls, "LoadImage", {"UnityEngine.Texture2D", "System.Byte[]"}) : nullptr;
    if (!from_b64 || !tex_ctor || !load_img) return nullptr;
    Obj b64_str = roots.retain(api.string_new(b64.c_str()));
    Obj bytes = nullptr;
    void* b64_args[] = {b64_str};
    if (!b64_str || !invoke(from_b64, nullptr, b64_args, "Convert.FromBase64String pacts icon", &bytes) || !bytes) return nullptr;
    roots.retain(bytes);
    Obj tex = roots.retain(api.object_new(tex2d_cls));
    if (!tex) return nullptr;
    int32_t w = 2, h = 2;
    void* ctor_args[] = {&w, &h};
    if (!invoke(tex_ctor, tex, ctor_args, "Texture2D.ctor pacts icon")) return nullptr;
    void* load_args[] = {tex, bytes};
    Obj ok_box = nullptr;
    if (!invoke(load_img, nullptr, load_args, "ImageConversion.LoadImage pacts icon", &ok_box) || !ok_box) return nullptr;
    roots.retain(ok_box);
    if (!*static_cast<uint8_t*>(api.object_unbox(ok_box))) return nullptr;
    icon_tex_handle = api.gchandle_new(tex, false);
    LOGI("Loaded Punishment Pacts icon Texture2D (%zu PNG bytes)", png.size());
    return tex;
}

// Label under the Home button: name when off, "2 Pacts +55%" inside the chapter
// window, "Pacts inactive in this chapter" outside it.
inline std::string badge_text(uint32_t mask, int lang) {
    if (mask == 0) return kinja::pact_home_label(lang);
    if (!kinja::pact_chapter_allowed(selected_chapter(), frontier_chapter())) return kinja::pact_inactive_badge(lang);
    return kinja::pact_badge_text(lang, mask);
}

inline void refresh_badge(backup_ui::Ui& ui, Obj button_go) {
    uint32_t mask = 0;
    const std::string saved_error = last_error;
    if (!load_mask(mask)) LOGE("Pacts badge: %s", last_error.c_str());
    Obj badge_t = ui.find(ui.trans(button_go), kHomeBadgeName);
    Obj badge_w = badge_t ? ui.comp(ui.go(badge_t), ui.label) : nullptr;
    if (badge_w) {
        const std::string text = badge_text(mask, current_game_language());
        ui.text(badge_w, text.c_str(), kHomeBadgeSize);
        ui.color(badge_w, mask != 0 ? backup_ui::Color{1.0f, 0.55f, 0.55f, 1.0f} : backup_ui::Color{1, 1, 1, 1});
    }
    last_error = saved_error;
}

// Long labels ("Pactos inativos neste capítulo") shrink to the label box instead of
// running past the screen edge. UILabel.Overflow.ShrinkContent = 0.
inline void shrink_to_width(backup_ui::Ui& ui, Obj label_go) {
    Obj lw = ui.comp(label_go, ui.label);
    Method set_overflow = find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true);
    int32_t shrink = 0;
    void* args[] = {&shrink};
    if (!lw || !set_overflow || !ui.run(set_overflow, lw, args, "Pacts label shrink"))
        LOGE("Pacts label keeps its overflow mode: %s", last_error.c_str());
}

inline Obj home_button(backup_ui::Ui& ui, Obj home) {
    Obj root = home ? ui.call(find_method(ui.component, "get_transform", {}, true), home, nullptr, "Pacts home transform") : nullptr;
    Obj parent_t = root ? ui.find(root, kHomeParentPath) : nullptr;
    Obj button_t = parent_t ? ui.find(parent_t, kHomeButtonName) : nullptr;
    return button_t ? ui.go(button_t) : nullptr;
}

// Called from UIMainPanel.DoOpen: creates the button once, then refreshes the label.
inline void apply_home_button(Obj home) {
    if (!home) return;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    if (home_handle) api.gchandle_free(home_handle);
    home_handle = api.gchandle_new(home, false);
    if (Obj existing = home_button(ui, home)) {
        // A partial first creation left it inactive; show it again.
        ui.active(existing, true);
        refresh_badge(ui, existing);
        last_error = saved_error;
        return;
    }
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), home, nullptr, "Pacts home transform");
    Obj parent_t = root ? ui.find(root, kHomeParentPath) : nullptr;
    Obj label_template_t = root ? ui.find(root, kHomeLabelTemplatePath) : nullptr;
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Roots roots;
    Obj tex = load_icon_texture(roots);
    if (!parent_t || !label_template_t || !uitex_cls || !set_tex || !tex) {
        LOGE("Pacts Home button unavailable (parent=%d template=%d texture=%d)", parent_t ? 1 : 0,
             label_template_t ? 1 : 0, tex ? 1 : 0);
        last_error = saved_error;
        return;
    }
    Obj button_go = ui.child(ui.go(parent_t), kHomeButtonName);
    Obj uitex = button_go ? ui.add_component(button_go, uitex_cls) : nullptr;
    void* t_args[] = {tex};
    // 228x256 PNG: keep the aspect ratio.
    if (!uitex || !ui.run(set_tex, uitex, t_args, "UITexture.set_mainTexture pacts icon") ||
        !ui.dimensions(uitex, kHomeIconWidth, kHomeIconHeight) || !ui.depth(uitex, 40) ||
        !ui.position(button_go, kHomeButtonX, kHomeButtonY) || !ui.collider(button_go) || !ui.bind(button_go, home)) {
        LOGE("Pacts Home button creation failed: %s", last_error.c_str());
        if (button_go) ui.active(button_go, false);
        last_error = saved_error;
        return;
    }
    Obj badge = ui.add_label(button_go, ui.go(label_template_t), kHomeBadgeName, "", kHomeBadgeWidth, 28, kHomeBadgeSize, 41, 0, -56);
    if (!badge) LOGE("Pacts Home badge creation failed: %s", last_error.c_str());
    else shrink_to_width(ui, badge);
    ui.active(button_go, true);
    refresh_badge(ui, button_go);
    LOGI("Punishment Pacts Home button created next to Play");
    last_error = saved_error;
}

inline void refresh_home_badge() {
    if (!home_handle) return;
    backup_ui::Ui ui;
    Obj home = ui.keep(api.gchandle_get_target(home_handle));
    if (Obj button = home_button(ui, home)) refresh_badge(ui, button);
}

inline void show_popup(const std::string& text) {
    Roots roots;
    Klass ui_class = find_class("", "UIManager");
    Obj ui = ui_class ? singleton(ui_class, roots) : nullptr;
    Method show = ui_class ? find_method(ui_class, "ShowPopupTips",
        {"System.String", "UnityEngine.Color", "System.Boolean"}) : nullptr;
    Obj message = roots.retain(api.string_new(text.c_str()));
    struct { float r, g, b, a; } white{1, 1, 1, 1};
    uint8_t is_set = 0;
    void* args[] = {message, &white, &is_set};
    if (ui && show && message) invoke(show, ui, args, "UIManager.ShowPopupTips pacts");
}

// Play/boss entry from the Home: true = blocked (message shown, original not called).
inline bool block_fight_entry(const char* source) {
    const std::string saved_error = last_error;
    uint32_t mask = 0;
    if (!load_mask(mask)) LOGE("Pacts at Play: %s", last_error.c_str());
    const int32_t frontier = frontier_chapter(), chapter = selected_chapter();
    last_error = saved_error;
    if (mask == 0) return false;
    // Unreadable progress (frontier 0): no window to point to; EnterFight suspends the Pacts.
    // An unreadable or pre-chapter selection (chapter 0) is outside the window: blocked.
    if (frontier <= 0 || kinja::pact_chapter_allowed(chapter, frontier)) return false;
    const int32_t low = kinja::pact_window_low(frontier);
    LOGI("Pacts blocked %s: mask=%u chapter=%d window=%d..%d", source, mask, chapter, low, frontier);
    show_popup("[ff4040]" + kinja::pact_block_message(current_game_language(), low, frontier));
    refresh_home_badge();
    return true;
}

// Native actions 401..499 from pacts.html (Unity thread).
inline std::string handle_action(int32_t action, int32_t arg) {
    if (action != 401) return "";
    if (arg < 0 || arg >= kinja::kPactCount) return build_ui_json();
    const std::string saved_error = last_error;
    uint32_t mask = 0;
    // A malformed file reads as no Pact; this toggle rewrites it with a valid state.
    if (!load_mask(mask)) LOGE("Pacts toggle over a malformed save (rewritten): %s", last_error.c_str());
    const uint32_t next = mask ^ (1u << arg);
    if (!save_mask(next)) LOGE("Pacts toggle not saved: %s", last_error.c_str());
    else LOGI("Pacts toggled index=%d mask=%u->%u bonus=%d%%", arg, mask, next, kinja::pact_bonus_percent(next));
    last_error = saved_error;
    refresh_home_badge();
    return build_ui_json();
}

// ---- In-run badge under the coin counter (Phase 2) ----
// UIFightPanel (clientgameobjectsui2.ht): the coin counter is
// Centent/DynamicPanel2/Top/txtKillEnemyCount at local (293.8, -140.4), pivot Right, with the
// coin sprite at x +24.4 (66x66) and the dark tips_bg3 background imgCoinBg at x -32.6
// (163x53). The Pacts badge copies that design one row lower: the same background (cloned
// from imgCoinBg), the Pacts icon where the coin is, and "2 Pacts +55%" right-aligned where
// the number is. The space under the counter is free in a normal run (only inactive widgets).
constexpr const char* kFightTopPath = "Centent/DynamicPanel2/Top";
// Label in the coin font supercell_num (bitmap, glyphs " %+-.0123456789KSks"), no children.
constexpr const char* kFightLabelTemplatePath = "Centent/DynamicPanel2/Top/ProgressPage/txtFeverTimePercent";
constexpr const char* kFightBgTemplatePath = "Centent/DynamicPanel2/Top/txtKillEnemyCount/imgCoinBg";
constexpr const char* kFightHudName = "OfflinePacts.FightBadge";
// imgCoinBg and imgCoin are drawn by a SpriteRenderer: their visible size comes from the
// transform scale (bg 75x54 for 163x53 units, coin 60x60), not from the widget size. The clone
// (NGUITools.AddChild resets the scale to 1) gets its scale back; device check v2.4.6 showed
// the background missing without it.
constexpr float kFightRowY = -204.0f;           // coin row y -140.4, one background height + gap lower
constexpr float kFightTextRight = 293.8f;       // the coin number's right edge
constexpr float kFightIconX = 318.2f;           // the coin sprite's x
constexpr float kFightBgRight = 342.7f;         // imgCoinBg right edge: 261.2 + 163 / 2
constexpr float kFightBgScaleX = 75.0f, kFightBgScaleY = 54.0f, kFightBgUnits = 163.0f;
constexpr int kFightBgMinWidth = 163;
constexpr int kFightIconWidth = 46, kFightIconHeight = 52;  // coin-sized (v2.4.6 56x63 was too big)
constexpr int kFightTextSize = 35;  // the coin number's size
uint32_t fight_handle = 0;

inline Obj fight_hud(backup_ui::Ui& ui, Obj panel) {
    Obj root = panel ? ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr,
                               "Pacts fight panel transform") : nullptr;
    Obj top_t = root ? ui.find(root, kFightTopPath) : nullptr;
    Obj hud_t = top_t ? ui.find(top_t, kFightHudName) : nullptr;
    return hud_t ? ui.go(hud_t) : nullptr;
}

inline bool set_scale(backup_ui::Ui& ui, Obj go, float x, float y) {
    UnityVector3 v{x, y, 1.0f};
    void* args[] = {&v};
    return ui.run(find_method(ui.transform, "set_localScale", {"UnityEngine.Vector3"}), ui.trans(go), args,
                  "Pacts fight badge background scale");
}

// Background width in units -> the SpriteRenderer scale/position used by the coin counter.
inline void place_fight_bg(backup_ui::Ui& ui, Obj bg_go, int width) {
    set_scale(ui, bg_go, kFightBgScaleX * width / kFightBgUnits, kFightBgScaleY);
    ui.position(bg_go, kFightBgRight - width / 2.0f, kFightRowY);
}

inline int widget_width(backup_ui::Ui& ui, Obj widget) {
    Obj boxed = ui.call(find_method(ui.widget, "get_width", {}, true), widget, nullptr, "Pacts badge label width");
    void* value = boxed ? api.object_unbox(boxed) : nullptr;
    return value ? *static_cast<int32_t*>(value) : 0;
}

inline void draw_fight_hud(backup_ui::Ui& ui, Obj hud_go) {
    // Only the bonus: the player chose the Pacts before the run (user request after v2.4.7).
    const std::string text = kinja::pact_hud_percent(run_mask.load());
    if (text.empty()) {
        ui.active(hud_go, false);
        return;
    }
    ui.active(hud_go, true);
    Obj text_t = ui.find(ui.trans(hud_go), "Text");
    Obj bg_t = ui.find(ui.trans(hud_go), "Bg");
    Obj lw = text_t ? ui.comp(ui.go(text_t), ui.label) : nullptr;
    if (!lw) return;
    ui.text(lw, text.c_str(), kFightTextSize);
    if (!bg_t) return;
    // The background grows to the left with the text, like a wider coin counter.
    int text_width = widget_width(ui, lw);
    if (text_width <= 0) text_width = static_cast<int>(text.size()) * 20;
    int bg_width = text_width + 90;
    if (bg_width < kFightBgMinWidth) bg_width = kFightBgMinWidth;
    place_fight_bg(ui, ui.go(bg_t), bg_width);
}

// Created once per panel instance (Unity thread).
inline Obj create_fight_hud(backup_ui::Ui& ui, Obj panel) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Pacts fight panel transform");
    Obj top_t = root ? ui.find(root, kFightTopPath) : nullptr;
    Obj template_t = root ? ui.find(root, kFightLabelTemplatePath) : nullptr;
    Obj bg_template_t = root ? ui.find(root, kFightBgTemplatePath) : nullptr;
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Roots roots;
    Obj tex = load_icon_texture(roots);
    if (!top_t || !template_t || !bg_template_t || !uitex_cls || !set_tex || !tex) {
        LOGE("Pacts fight badge unavailable (top=%d template=%d bg=%d texture=%d)", top_t ? 1 : 0,
             template_t ? 1 : 0, bg_template_t ? 1 : 0, tex ? 1 : 0);
        return nullptr;
    }
    Obj hud_go = ui.child(ui.go(top_t), kFightHudName);
    if (!hud_go || !ui.position(hud_go, 0.0f, 0.0f)) return nullptr;
    // Background: the coin counter's own tips_bg3 sprite.
    Obj bg_go = ui.clone(hud_go, ui.go(bg_template_t), "Bg");
    if (!bg_go) {
        ui.active(hud_go, false);
        return nullptr;
    }
    place_fight_bg(ui, bg_go, kFightBgMinWidth);
    ui.active(bg_go, true);
    // Icon where the coin is (228x256 PNG aspect).
    Obj icon_go = ui.child(hud_go, "Icon");
    Obj uitex = icon_go ? ui.add_component(icon_go, uitex_cls) : nullptr;
    void* t_args[] = {tex};
    if (!uitex || !ui.run(set_tex, uitex, t_args, "UITexture.set_mainTexture pacts fight icon") ||
        !ui.dimensions(uitex, kFightIconWidth, kFightIconHeight) || !ui.depth(uitex, 101) || !ui.position(icon_go, kFightIconX, kFightRowY)) {
        ui.active(hud_go, false);
        return nullptr;
    }
    // Text where the number is: white with the template's outline, right edge fixed.
    Obj text_go = ui.add_label(hud_go, ui.go(template_t), "Text", "", 300, 36, kFightTextSize, 102,
                               kFightTextRight, kFightRowY);
    Obj lw = text_go ? ui.comp(text_go, ui.label) : nullptr;
    if (!lw) {
        ui.active(hud_go, false);
        return nullptr;
    }
    Klass rect_class = find_class("", "UIRect");
    Method set_anchor = rect_class ? find_method(rect_class, "SetAnchor", {"UnityEngine.GameObject"}, true) : nullptr;
    void* no_target[] = {nullptr};
    if (set_anchor) ui.run(set_anchor, lw, no_target, "Pacts fight badge anchor reset");
    int32_t right_pivot = 5;  // UIWidget.Pivot.Right, like txtKillEnemyCount
    void* pivot_args[] = {&right_pivot};
    ui.run(find_method(ui.widget, "set_pivot", {"UIWidget.Pivot"}, true), lw, pivot_args, "Pacts fight badge pivot");
    int32_t right = 3;  // NGUIText.Alignment.Right
    void* align_args[] = {&right};
    ui.run(find_method(ui.label, "set_alignment", {"NGUIText.Alignment"}), lw, align_args, "Pacts fight badge alignment");
    Method set_overflow = find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true);
    int32_t resize_freely = 2;  // UILabel.Overflow.ResizeFreely: width follows the text
    void* overflow_args[] = {&resize_freely};
    if (set_overflow) ui.run(set_overflow, lw, overflow_args, "Pacts fight badge overflow");
    ui.color(lw, backup_ui::Color{1, 1, 1, 1});
    ui.position(text_go, kFightTextRight, kFightRowY);
    ui.active(text_go, true);  // the clone keeps the template's active flag
    LOGI("Punishment Pacts fight badge created under the coin counter");
    return hud_go;
}

// Redraws the list when something changed (hud_dirty) or when forced. Unity thread only.
inline void refresh_fight_hud(bool force) {
    if (!fight_handle) return;
    const bool dirty = hud_dirty.exchange(false);
    if (!force && !dirty) return;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    Obj panel = ui.keep(api.gchandle_get_target(fight_handle));
    Obj hud = fight_hud(ui, panel);
    // The panel may open before EnterFight sets the run's Pacts: create the list late.
    if (!hud && panel && run_mask.load() != 0) hud = create_fight_hud(ui, panel);
    if (hud) draw_fight_hud(ui, hud);
    last_error = saved_error;
}

// UIFightPanel.DoOpen (Unity thread).
inline void on_fight_panel_open(Obj panel) {
    if (!panel) return;
    const std::string saved_error = last_error;
    if (fight_handle) api.gchandle_free(fight_handle);
    fight_handle = api.gchandle_new(panel, false);
    backup_ui::Ui ui;
    Obj hud = fight_hud(ui, panel);
    if (!hud && run_mask.load() != 0) hud = create_fight_hud(ui, panel);
    if (hud) draw_fight_hud(ui, hud);
    hud_dirty.store(false);
    last_error = saved_error;
}

}  // namespace pacts_rt
