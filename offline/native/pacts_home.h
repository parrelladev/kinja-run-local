#pragma once
// Punishment Pacts: Home entry (NGUI button next to Play), HTML modal, Play
// blocking outside the chapter window and the modal actions. Unity thread only.
// Included after backup_ui.h and challenges_runtime.h (uses backup_ui::Ui and
// challenges_rt::open_overlay_jni). See analysis/native/PACTS_HOME_V2_4.md.

namespace pacts_rt {

constexpr const char* kHomeButtonName = "OfflinePacts.Open";
constexpr const char* kHomeBadgeName = "OfflinePacts.Badge";
// Third button of the row above Play: Activities, Idle gains, Pacts (user request). mainGrid is the
// game's own UIGrid (pivot Center, one cell every 132 units, inactive children skipped, order of the
// children), so a third child keeps the row centred by itself. Same mould as its neighbours: the gray
// box is huodong_kuang, cloned from the inactive imgIcon of the Activities button, and the strip is
// the one of the Idle gains countdown, shown only with Pacts on.
constexpr const char* kHomeParentPath = "Content/Page/Main/Bottom/mainGrid";
constexpr const char* kHomeBoxTemplatePath = "btnActivityPage/imgIcon";
constexpr const char* kHomeStripTemplatePath = "btnHangUp/txtHangUpCountDown";
constexpr int kHomeButtonSize = 100;                   // like the two neighbours
constexpr int kHomeBoxWidth = 97, kHomeBoxHeight = 94;
constexpr int kHomeIconWidth = 60, kHomeIconHeight = 67;  // 228x256 PNG aspect
constexpr float kHomeStripY = -45.0f;
constexpr int kHomeBadgeSize = 15;
uint32_t home_handle = 0;
uint32_t icon_tex_handle = 0;
uint32_t hud_bg_tex_handle = 0;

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

// PNG from assets/ui as a Texture2D, cached in a GC handle (Unity thread).
inline Obj load_ui_texture(const char* asset, uint32_t& handle, Roots& roots) {
    if (handle) {
        Obj cached = api.gchandle_get_target(handle);
        if (cached) return roots.retain(cached);
        api.gchandle_free(handle);
        handle = 0;
    }
    if (!api.object_new) return nullptr;
    const std::string png = read_asset(asset);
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
    if (!b64_str || !invoke(from_b64, nullptr, b64_args, "Convert.FromBase64String pacts texture", &bytes) || !bytes) return nullptr;
    roots.retain(bytes);
    Obj tex = roots.retain(api.object_new(tex2d_cls));
    if (!tex) return nullptr;
    int32_t w = 2, h = 2;
    void* ctor_args[] = {&w, &h};
    if (!invoke(tex_ctor, tex, ctor_args, "Texture2D.ctor pacts texture")) return nullptr;
    void* load_args[] = {tex, bytes};
    Obj ok_box = nullptr;
    if (!invoke(load_img, nullptr, load_args, "ImageConversion.LoadImage pacts texture", &ok_box) || !ok_box) return nullptr;
    roots.retain(ok_box);
    if (!*static_cast<uint8_t*>(api.object_unbox(ok_box))) return nullptr;
    handle = api.gchandle_new(tex, false);
    LOGI("Loaded Punishment Pacts texture %s (%zu PNG bytes)", asset, png.size());
    return tex;
}

inline Obj load_icon_texture(Roots& roots) { return load_ui_texture("ui/icon_pacts.png", icon_tex_handle, roots); }

// Strip of the Home button: the bonus of the Pacts that are on, red when they do not count in the
// selected chapter. Hidden with no Pact on.
inline void refresh_badge(backup_ui::Ui& ui, Obj button_go) {
    uint32_t mask = 0;
    const std::string saved_error = last_error;
    if (!load_mask(mask)) LOGE("Pacts badge: %s", last_error.c_str());
    Obj badge_t = ui.find(ui.trans(button_go), kHomeBadgeName);
    Obj badge_go = badge_t ? ui.go(badge_t) : nullptr;
    Obj badge_w = badge_go ? ui.comp(badge_go, ui.label) : nullptr;
    if (badge_w) {
        ui.active(badge_go, mask != 0);
        if (mask != 0) {
            const bool counts = kinja::pact_chapter_allowed(selected_chapter(), frontier_chapter());
            ui.text(badge_w, ("+" + std::to_string(kinja::pact_bonus_percent(mask)) + "%").c_str(), kHomeBadgeSize);
            ui.color(badge_w, counts ? backup_ui::Color{1, 1, 1, 1} : backup_ui::Color{1.0f, 0.4f, 0.4f, 1.0f});
        }
    }
    last_error = saved_error;
}

inline void reposition_row(backup_ui::Ui& ui, Obj row_t) {
    Klass grid_cls = find_class("", "UIGrid");
    Obj grid = grid_cls ? ui.comp(ui.go(row_t), grid_cls) : nullptr;
    if (!grid || !ui.run(find_method(grid_cls, "Reposition", {}), grid, nullptr, "Home row reposition"))
        LOGE("Home row not centred: %s", last_error.c_str());
}

// Long labels shrink to the label box instead of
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
    const bool unlocked = kinja::pacts_unlocked(frontier_chapter());
    if (Obj existing = home_button(ui, home)) {
        // A partial first creation left it inactive; show it again.
        // A save imported or reset in this session may have closed the Pacts again.
        ui.active(existing, unlocked);
        if (unlocked) refresh_badge(ui, existing);
        // The neighbours may have been unlocked since.
        if (Obj row_t = ui.find(ui.call(find_method(ui.component, "get_transform", {}, true), home, nullptr, "Pacts home transform"), kHomeParentPath))
            reposition_row(ui, row_t);
        last_error = saved_error;
        return;
    }
    if (!unlocked) {
        LOGI("Pacts Home button hidden until Chapter %d", kinja::kPactUnlockChapter);
        last_error = saved_error;
        return;
    }
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), home, nullptr, "Pacts home transform");
    Obj row_t = root ? ui.find(root, kHomeParentPath) : nullptr;
    Obj box_t = row_t ? ui.find(row_t, kHomeBoxTemplatePath) : nullptr;
    Obj strip_t = row_t ? ui.find(row_t, kHomeStripTemplatePath) : nullptr;
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Roots roots;
    Obj tex = load_icon_texture(roots);
    if (!box_t || !strip_t || !set_tex || !tex) {
        LOGE("Pacts Home button unavailable (row=%d box=%d strip=%d texture=%d)", row_t ? 1 : 0, box_t ? 1 : 0,
             strip_t ? 1 : 0, tex ? 1 : 0);
        last_error = saved_error;
        return;
    }
    Obj button_go = ui.child(ui.go(row_t), kHomeButtonName);
    Obj area = button_go ? ui.add_component(button_go, ui.widget) : nullptr;
    Obj box_go = area ? ui.clone(button_go, ui.go(box_t), "Box") : nullptr;
    Obj box_w = box_go ? ui.comp(box_go, ui.widget) : nullptr;
    Obj icon_go = box_w ? ui.child(button_go, "Icon") : nullptr;
    Obj icon_w = icon_go ? ui.add_component(icon_go, uitex_cls) : nullptr;
    void* t_args[] = {tex};
    if (!icon_w || !ui.dimensions(area, kHomeButtonSize, kHomeButtonSize) ||
        !ui.dimensions(box_w, kHomeBoxWidth, kHomeBoxHeight) || !ui.position(box_go, 0, -2) || !ui.active(box_go, true) ||
        !ui.run(set_tex, icon_w, t_args, "UITexture.set_mainTexture pacts icon") ||
        !ui.dimensions(icon_w, kHomeIconWidth, kHomeIconHeight) || !ui.depth(icon_w, 0) || !ui.position(icon_go, 1, 0) ||
        !ui.collider(button_go) || !ui.bind(button_go, home)) {
        LOGE("Pacts Home button creation failed: %s", last_error.c_str());
        if (button_go) ui.active(button_go, false);
        reposition_row(ui, row_t);
        last_error = saved_error;
        return;
    }
    // The neighbours draw the box mirrored, with its shadow on the left. UIBasicSprite.Flip.Horizontally = 1.
    int32_t mirrored = 1;
    void* flip_args[] = {&mirrored};
    if (!ui.run(find_method(find_class("", "UIBasicSprite"), "set_flip", {"UIBasicSprite.Flip"}), box_w, flip_args, "Pacts box flip"))
        LOGE("Pacts Home box not mirrored: %s", last_error.c_str());
    Obj badge_go = ui.clone(button_go, ui.go(strip_t), kHomeBadgeName);
    Obj strip_bg_t = badge_go && ui.position(badge_go, 0, kHomeStripY) ? ui.find(ui.trans(badge_go), "imgIconBg") : nullptr;
    Obj strip_bg = strip_bg_t ? ui.comp(ui.go(strip_bg_t), ui.widget) : nullptr;
    if (!strip_bg || !ui.depth(strip_bg, 1)) LOGE("Pacts Home strip creation failed: %s", last_error.c_str());
    ui.active(button_go, true);
    refresh_badge(ui, button_go);
    reposition_row(ui, row_t);
    LOGI("Punishment Pacts Home button created in the row above Play");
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
    // Still locked, or unreadable progress (frontier 0): EnterFight suspends the Pacts.
    // An unreadable or pre-chapter selection (chapter 0) is outside the window: blocked.
    if (!kinja::pacts_unlocked(frontier) || kinja::pact_chapter_allowed(chapter, frontier)) return false;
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
// coin at x +24.4 and the dark tips_bg3 background at x -32.6 (163x53 units).
// Device findings: copies of the counter's SpriteRenderer children (imgCoinBg, imgCoin) never
// show (v2.4.6, v2.4.9), and the counter's digits are drawn by its NumberRenderer, not by its
// UILabel (v2.4.9 clone showed nothing). What does show: plain NGUI widgets (the UITexture icon
// and a UILabel in the coin font, v2.4.8). So the badge is three NGUI widgets one row lower:
// - Bg: UITexture with ui/pacts_hud_bg.png, the game's tips_bg3 sprite (black, alpha 92,
//   9-slice borders 18/19) stretched to 163x53 at 2x, same place and size as the coin's;
// - Icon: ui/icon_pacts.png where the coin is;
// - Text: "+145%" as an image in the coin digits' own style. The counter's digits are the
//   NumberRenderer sprites InGameNumbers_0..9 (its UILabel is disabled in the prefab), so
//   tools/assets/make_pacts_hud_numbers.py pre-renders ui/pacts_pct_<N>.png for every reachable
//   bonus from those sprites (+ and % from supercell_num with the same outline). v2.4.10 used a
//   supercell_num UILabel: close, but a thicker outline and no bottom shadow (device capture).
constexpr const char* kFightTopPath = "Centent/DynamicPanel2/Top";
constexpr const char* kFightHudName = "OfflinePacts.FightBadge";
constexpr float kFightRowY = -204.0f;                       // coin row -140.4, one row lower
// Same height and right edge (342.7) as the coin background, wider to the left so "+145%"
// (126 units from x 164) keeps the coin digits' margin (v2.4.11 capture: the "+" stuck out).
constexpr int kFightBgWidth = 195, kFightBgHeight = 53;     // ui/pacts_hud_bg.png at 2x
constexpr float kFightBgX = 342.7f - kFightBgWidth / 2.0f;
constexpr float kFightIconX = 318.2f;                       // coin x (293.8 + 24.4)
constexpr int kFightIconWidth = 46, kFightIconHeight = 52;  // coin-sized (228x256 PNG aspect)
constexpr float kFightTextRight = 290.0f;                   // coin digits end at 293.8; small gap
constexpr int kFightTextHeight = 32;                        // a touch under the coin digits (~34)
constexpr int kFightTextPngHeight = 85;                     // pacts_pct_<N>.png height
uint32_t fight_handle = 0;
std::map<int, uint32_t> pct_tex_handles;                    // bonus -> cached Texture2D

inline Obj fight_hud(backup_ui::Ui& ui, Obj panel) {
    Obj root = panel ? ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr,
                               "Pacts fight panel transform") : nullptr;
    Obj top_t = root ? ui.find(root, kFightTopPath) : nullptr;
    Obj hud_t = top_t ? ui.find(top_t, kFightHudName) : nullptr;
    return hud_t ? ui.go(hud_t) : nullptr;
}

// PNG width from the IHDR chunk (bytes 16..19, big endian); 0 if not a PNG.
inline int png_width(const std::string& png) {
    if (png.size() < 24 || png.compare(1, 3, "PNG") != 0) return 0;
    const auto b = [&](size_t i) { return static_cast<uint32_t>(static_cast<unsigned char>(png[i])); };
    return static_cast<int>((b(16) << 24) | (b(17) << 16) | (b(18) << 8) | b(19));
}

inline void draw_fight_hud(backup_ui::Ui& ui, Obj hud_go) {
    // Only the bonus: the player chose the Pacts before the run (user request after v2.4.7).
    const uint32_t mask = run_mask.load() & kinja::kPactMaskAll;
    if (mask == 0) {
        ui.active(hud_go, false);
        return;
    }
    ui.active(hud_go, true);
    const int bonus = kinja::pact_bonus_percent(mask);
    const std::string asset = "ui/pacts_pct_" + std::to_string(bonus) + ".png";
    Obj text_t = ui.find(ui.trans(hud_go), "Text");
    Obj uitex = text_t ? ui.comp(ui.go(text_t), find_class("", "UITexture")) : nullptr;
    Method set_tex = find_method(find_class("", "UITexture"), "set_mainTexture", {"UnityEngine.Texture"});
    Roots roots;
    Obj tex = load_ui_texture(asset.c_str(), pct_tex_handles[bonus], roots);
    const int png_w = png_width(read_asset(asset.c_str()));
    if (!uitex || !set_tex || !tex || png_w <= 0) {
        LOGE("Pacts fight badge text image unavailable: %s", asset.c_str());
        if (text_t) ui.active(ui.go(text_t), false);
        return;
    }
    void* t_args[] = {tex};
    const int width = png_w * kFightTextHeight / kFightTextPngHeight;
    ui.run(set_tex, uitex, t_args, "UITexture.set_mainTexture pacts bonus");
    ui.dimensions(uitex, width, kFightTextHeight);
    ui.position(ui.go(text_t), kFightTextRight - width / 2.0f, kFightRowY);
    ui.active(ui.go(text_t), true);
}

inline int widget_width(backup_ui::Ui& ui, Obj widget) {
    Obj boxed = ui.call(find_method(ui.widget, "get_width", {}, true), widget, nullptr, "Pacts label width");
    void* value = boxed ? api.object_unbox(boxed) : nullptr;
    return value ? *static_cast<int32_t*>(value) : 0;
}

inline Obj add_texture(backup_ui::Ui& ui, Obj parent, const char* name, Klass uitex_cls, Method set_tex, Obj tex,
                       int width, int height, int depth, float x, float y) {
    Obj go = ui.child(parent, name);
    Obj uitex = go ? ui.add_component(go, uitex_cls) : nullptr;
    void* t_args[] = {tex};
    if (!uitex || !ui.run(set_tex, uitex, t_args, "UITexture.set_mainTexture pacts badge") ||
        !ui.dimensions(uitex, width, height) || !ui.depth(uitex, depth) || !ui.position(go, x, y))
        return nullptr;
    return go;
}

// Created once per panel instance (Unity thread).
inline Obj create_fight_hud(backup_ui::Ui& ui, Obj panel) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Pacts fight panel transform");
    Obj top_t = root ? ui.find(root, kFightTopPath) : nullptr;
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Roots roots;
    Obj icon_tex = load_icon_texture(roots);
    Obj bg_tex = load_ui_texture("ui/pacts_hud_bg.png", hud_bg_tex_handle, roots);
    if (!top_t || !uitex_cls || !set_tex || !icon_tex || !bg_tex) {
        LOGE("Pacts fight badge unavailable (top=%d icon=%d bg=%d)", top_t ? 1 : 0, icon_tex ? 1 : 0, bg_tex ? 1 : 0);
        return nullptr;
    }
    Obj hud_go = ui.child(ui.go(top_t), kFightHudName);
    if (!hud_go || !ui.position(hud_go, 0.0f, 0.0f)) return nullptr;
    // Text starts with the icon texture as a placeholder; draw_fight_hud sets the bonus image.
    if (!add_texture(ui, hud_go, "Bg", uitex_cls, set_tex, bg_tex, kFightBgWidth, kFightBgHeight, 94, kFightBgX, kFightRowY) ||
        !add_texture(ui, hud_go, "Icon", uitex_cls, set_tex, icon_tex, kFightIconWidth, kFightIconHeight, 96, kFightIconX, kFightRowY) ||
        !add_texture(ui, hud_go, "Text", uitex_cls, set_tex, icon_tex, kFightTextHeight, kFightTextHeight, 98, kFightTextRight, kFightRowY)) {
        ui.active(hud_go, false);
        return nullptr;
    }
    LOGI("Punishment Pacts fight badge created (NGUI background, icon and coin-style bonus image)");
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

// ---- Result screen: everything that came from the Pacts (Phase 2) ----
// UINewFightResult (clientgameobjectsuib3.ht) shows the run rewards as GoodsItem cards cloned
// into Centent/PageObj (card tuqi_0 138x138, icon imgIconBg/imgIcon from atlas ItemIcon, number
// imgIconBg/imgNumBg/txtNum: TTF, size 25, outline). Each card's item comes from the public
// GoodsItem.Cfg (ItemCfg row) and its public field id. Every Pacts gain gets a pill
// "[Pacts icon] +N [item icon]" (user request: "everything that comes from the Pacts must be
// marked"); at most 3: gold (item 101, run_pact_bonus_gold), EXP (no card on this screen; the
// EXP item sprite "104" from the same atlas, run_pact_bonus_exp) and the Hardcore +2 hero
// fragments (run_pact_fragment_item / run_pact_bonus_fragments).
// The pills form one centred row in the gap between the chapter bar (Centent/imgSectionBg,
// centre y 188.8, height 90: bottom 143.8) and the top of the first card row (device capture
// v2.4.15: pills under the cards overlapped a second row of cards). The row is a child of
// Centent (screen centre, same frame as the bar); the gold card's top is converted into that
// frame with Transform.TransformPoint / InverseTransformPoint, because the cards sit under an
// intermediate parent with its own origin and scale (v2.4.16 used the card's localPosition and
// the row landed on the second card row, shifted right).
// RefreshPage builds the cards; DoUpdate retries a few frames in case they appear later.
constexpr const char* kResultRowName = "OfflinePacts.ResultRow";
constexpr int kResultRetryFrames = 180;
constexpr float kResultBarBottom = 143.8f;        // imgSectionBg bottom in Centent
constexpr float kResultCardHalf = 69.0f;          // GoodsItem card 138x138
constexpr int kResultPillHeight = 46, kResultPillGap = 16;
uint32_t result_handle = 0;
int result_tries = -1;  // -1: nothing pending

struct ResultGains { int64_t gold = 0, exp = 0; int32_t fragment_item = 0, fragments = 0; };

inline ResultGains result_gains() {
    ResultGains g;
    g.gold = run_pact_bonus_gold.load();
    g.exp = run_pact_bonus_exp.load();
    g.fragment_item = run_pact_fragment_item.load();
    g.fragments = run_pact_bonus_fragments.load();
    return g;
}

inline bool any_gain(const ResultGains& g) { return g.gold > 0 || g.exp > 0 || (g.fragment_item > 0 && g.fragments > 0); }

// Active reward card of the given ItemCfg id, or nullptr.
inline Obj result_card(backup_ui::Ui& ui, Obj panel, int32_t item_id) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Pacts result transform");
    Obj page_t = root ? ui.find(root, "Centent/PageObj") : nullptr;
    Klass goods_cls = find_class("", "GoodsItem");
    Method get_cfg = goods_cls ? find_method(goods_cls, "get_Cfg", {}) : nullptr;
    Method child_count = find_method(ui.transform, "get_childCount", {}, true);
    Method get_child = find_method(ui.transform, "GetChild", {"System.Int32"}, true);
    Method active_in = find_method(ui.game, "get_activeInHierarchy", {}, true);
    if (!page_t || !goods_cls || !get_cfg || !child_count || !get_child || !active_in) return nullptr;
    Obj boxed = ui.call(child_count, page_t, nullptr, "Pacts result card count");
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    const int32_t count = raw ? *static_cast<int32_t*>(raw) : 0;
    for (int32_t i = 0; i < count && i < 64; ++i) {
        void* args[] = {&i};
        Obj child_t = ui.call(get_child, page_t, args, "Pacts result card");
        Obj card = child_t ? ui.comp(ui.go(child_t), goods_cls) : nullptr;
        Obj cfg = card ? ui.call(get_cfg, card, nullptr, "GoodsItem.get_Cfg pacts result") : nullptr;
        Field id_field = cfg ? api.class_get_field_from_name(api.object_get_class(cfg), "id") : nullptr;
        if (!id_field || type_name(api.field_get_type(id_field)) != "System.Int32") continue;
        int32_t id = 0;
        api.field_get_value(cfg, id_field, &id);
        if (id != item_id) continue;
        Obj card_go = ui.go(child_t);
        Obj active = ui.call(active_in, card_go, nullptr, "Pacts result card active");
        void* on = active ? api.object_unbox(active) : nullptr;
        if (on && *static_cast<uint8_t*>(on)) return card_go;
    }
    return nullptr;
}

// Point `local` of transform `from`, expressed in transform `to` (Unity's own math).
inline bool point_in(backup_ui::Ui& ui, Obj from_t, UnityVector3 local, Obj to_t, UnityVector3& out) {
    void* a1[] = {&local};
    Obj world = ui.call(find_method(ui.transform, "TransformPoint", {"UnityEngine.Vector3"}, true), from_t, a1,
                        "Pacts result TransformPoint");
    void* w = world ? api.object_unbox(world) : nullptr;
    if (!w) return false;
    UnityVector3 world_point = *static_cast<UnityVector3*>(w);
    void* a2[] = {&world_point};
    Obj inside = ui.call(find_method(ui.transform, "InverseTransformPoint", {"UnityEngine.Vector3"}, true), to_t, a2,
                         "Pacts result InverseTransformPoint");
    void* r = inside ? api.object_unbox(inside) : nullptr;
    if (!r) return false;
    out = *static_cast<UnityVector3*>(r);
    return true;
}

// One pill "[Pacts icon] +N [item icon]" built at x = 0 inside the row; returns its width.
// num_template: a card's txtNum; icon_template: a card's imgIcon (UISprite, atlas ItemIcon),
// shown with item_sprite when given (EXP) or as is.
inline int add_result_pill(backup_ui::Ui& ui, Obj row, const char* name, int64_t amount, Obj num_template,
                           Obj icon_template, const char* item_sprite) {
    Klass uitex_cls = find_class("", "UITexture");
    Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Roots roots;
    Obj pact_tex = load_icon_texture(roots);
    Obj bg_tex = load_ui_texture("ui/pacts_hud_bg.png", hud_bg_tex_handle, roots);
    if (!num_template || !uitex_cls || !set_tex || !pact_tex || !bg_tex) return 0;
    Obj pill = ui.child(row, name);
    if (!pill) return 0;
    const std::string text = "+" + std::to_string(amount);
    Obj text_go = ui.add_label(pill, num_template, "Text", text.c_str(), 160, 30, 26, 112, 0.0f, 0.0f);
    Obj lw = text_go ? ui.comp(text_go, ui.label) : nullptr;
    if (!lw) {
        ui.active(pill, false);
        return 0;
    }
    int32_t left_pivot = 3;  // UIWidget.Pivot.Left
    void* pivot_args[] = {&left_pivot};
    ui.run(find_method(ui.widget, "set_pivot", {"UIWidget.Pivot"}, true), lw, pivot_args, "Pacts result text pivot");
    Method set_overflow = find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true);
    int32_t resize_freely = 2;
    void* overflow_args[] = {&resize_freely};
    if (set_overflow) ui.run(set_overflow, lw, overflow_args, "Pacts result text overflow");
    ui.text(lw, text.c_str(), 26);
    ui.active(text_go, true);
    int text_w = widget_width(ui, lw);
    if (text_w <= 0) text_w = static_cast<int>(text.size()) * 15;
    const int pact_w = 34, pact_h = 38, item_size = 38, gap = 6, pad = 15;
    const int item_w = icon_template ? gap + item_size : 0;
    const int inner = pact_w + gap + text_w + item_w;
    const float left = -inner / 2.0f;
    ui.position(text_go, left + pact_w + gap, 0.0f);
    if (!add_texture(ui, pill, "Icon", uitex_cls, set_tex, pact_tex, pact_w, pact_h, 111, left + pact_w / 2.0f, 0.0f) ||
        !add_texture(ui, pill, "Bg", uitex_cls, set_tex, bg_tex, inner + 2 * pad, kResultPillHeight, 110, 0.0f, 0.0f))
        LOGE("Pacts result pill %s icon/background failed: %s", name, last_error.c_str());
    if (icon_template) {
        Obj item_go = ui.clone(pill, icon_template, "Item");
        Obj iw = item_go ? ui.comp(item_go, ui.widget) : nullptr;
        if (!iw || (item_sprite && !ui.sprite_name(item_go, item_sprite)) || !ui.dimensions(iw, item_size, item_size) ||
            !ui.depth(iw, 111) || !ui.position(item_go, left + inner - item_size / 2.0f, 0.0f))
            LOGE("Pacts result pill %s item icon failed: %s", name, last_error.c_str());
        else ui.active(item_go, true);
    }
    LOGI("Pacts result pill %s: +%lld", name, static_cast<long long>(amount));
    return inner + 2 * pad;
}

// Builds the row once the gold card exists (and the fragment card, when there are Hardcore
// fragments). True when done.
inline bool attach_result_pills(backup_ui::Ui& ui, Obj panel, const ResultGains& g) {
    Obj gold = result_card(ui, panel, 101);
    const bool want_fragments = g.fragment_item > 0 && g.fragments > 0;
    Obj frag = want_fragments ? result_card(ui, panel, g.fragment_item) : nullptr;
    if (!gold || (want_fragments && !frag)) return false;
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Pacts result transform");
    Obj centent_t = root ? ui.find(root, "Centent") : nullptr;
    if (!centent_t) return true;
    if (ui.find(centent_t, kResultRowName)) return true;
    // Card top measured in the card's parent, not in the card itself: the cards pop in with a
    // scale animation, and a half-scaled card made the row sit too low (device capture v2.4.17).
    // The bar's bottom is read from the bar too (it may be anchored), falling back to 143.8.
    Obj gold_t0 = ui.trans(gold);
    Obj parent_t = ui.call(find_method(ui.transform, "get_parent", {}, true), gold_t0, nullptr, "Pacts result card parent");
    Obj pos_box = ui.call(find_method(ui.transform, "get_localPosition", {}, true), gold_t0, nullptr, "Pacts result card position");
    void* pos_raw = pos_box ? api.object_unbox(pos_box) : nullptr;
    if (!parent_t || !pos_raw) return true;
    UnityVector3 local_top = *static_cast<UnityVector3*>(pos_raw);
    local_top.y += kResultCardHalf;
    UnityVector3 card_top{};
    if (!point_in(ui, parent_t, local_top, centent_t, card_top)) return true;
    float bar_bottom = kResultBarBottom;
    if (Obj bar_t = ui.find(centent_t, "imgSectionBg")) {
        UnityVector3 bar_point{};
        if (point_in(ui, bar_t, UnityVector3{0.0f, -45.0f, 0.0f}, centent_t, bar_point)) bar_bottom = bar_point.y;
    }
    // Centre of the gap between the first card row's top and the chapter bar's bottom.
    float row_y = (card_top.y + bar_bottom) / 2.0f;
    // Never closer than 6 units to the card tops, as long as the bar leaves room.
    const float half = kResultPillHeight / 2.0f, min_y = card_top.y + half + 6.0f, max_y = bar_bottom - half;
    if (row_y < min_y) row_y = min_y < max_y ? min_y : max_y;
    Obj row = ui.child(ui.go(centent_t), kResultRowName);
    if (!row || !ui.position(row, 0.0f, row_y)) return true;
    Obj gold_t = ui.trans(gold);
    Obj gold_num = ui.find(gold_t, "imgIconBg/imgNumBg/txtNum");
    Obj gold_icon = ui.find(gold_t, "imgIconBg/imgIcon");
    Obj frag_icon = frag ? ui.find(ui.trans(frag), "imgIconBg/imgIcon") : nullptr;
    struct Placed { Obj go; int width; };
    std::vector<Placed> pills;
    auto place = [&](const char* name, int64_t amount, Obj icon, const char* sprite) {
        const int width = add_result_pill(ui, row, name, amount, gold_num ? ui.go(gold_num) : nullptr,
                                          icon ? ui.go(icon) : nullptr, sprite);
        Obj pill_t = width > 0 ? ui.find(ui.trans(row), name) : nullptr;
        if (pill_t) pills.push_back({ui.go(pill_t), width});
    };
    if (g.gold > 0) place("Gold", g.gold, gold_icon, nullptr);
    if (g.exp > 0) place("Exp", g.exp, gold_icon, "104");
    if (want_fragments) place("Fragments", g.fragments, frag_icon, nullptr);
    int total = 0;
    for (const auto& p : pills) total += p.width;
    total += kResultPillGap * (pills.empty() ? 0 : static_cast<int>(pills.size()) - 1);
    float x = -total / 2.0f;
    for (const auto& p : pills) {
        ui.position(p.go, x + p.width / 2.0f, 0.0f);
        x += p.width + kResultPillGap;
    }
    LOGI("Pacts result row: %zu pills at y=%.1f (card top %.1f, bar bottom %.1f in Centent)", pills.size(), row_y,
         card_top.y, bar_bottom);
    return true;
}

inline void try_result_badge() {
    if (result_tries < 0 || !result_handle) return;
    const ResultGains gains = result_gains();
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    Obj panel = ui.keep(api.gchandle_get_target(result_handle));
    bool done = !any_gain(gains) || !panel || attach_result_pills(ui, panel, gains);
    if (!done && ++result_tries > kResultRetryFrames) {
        LOGE("Pacts result pills: reward cards not found after %d frames", kResultRetryFrames);
        done = true;
    }
    if (done) result_tries = -1;
    last_error = saved_error;
}

// UINewFightResult.RefreshPage / DoUpdate (Unity thread).
inline void on_result_refresh(Obj panel) {
    if (!panel || !any_gain(result_gains())) return;
    if (result_handle) api.gchandle_free(result_handle);
    result_handle = api.gchandle_new(panel, false);
    result_tries = 0;
    try_result_badge();
}

inline void on_result_update() { try_result_badge(); }

}  // namespace pacts_rt
