#pragma once
// Runtime of the Primordial tier (primordial.h): upgrade in the original fusion
// screen (a red +4 weapon opens the HTML forge), frame of awakened weapons), charge during a campaign run, weapon icon and the eight
// specials. Everything runs on the Unity thread. Damage goes through the original
// FightDataManager.DeductEnemyHp with mainAttack off, so it never feeds the combo; freezing
// uses EntityItem.SetTimescale, which expires by itself.
namespace primordial {

using DoUpdateOriginal = void (*)(Obj, float, Method);
DoUpdateOriginal original_do_update = nullptr;
void (*original_update_tips)(Obj, Method) = nullptr;

// ---- State ----
constexpr int kCopies = kinja::kPrimordialCopies;
inline std::string state_path() { return files_dir + "/offline_save/primordial_state.json"; }

#if KINJA_OFFLINE_PRIMORDIAL_FAST
constexpr int kNeedDivisor = 30;  // local QA only: shorter charge
#else
constexpr int kNeedDivisor = 1;
#endif

inline bool load_mask(uint32_t& mask) {
    mask = 0;
    std::ifstream saved(state_path(), std::ios::binary);
    if (!saved) return true;
    const std::string json((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    return kinja::primordial_from_json(json, mask) || fail("Malformed primordial state file");
}

inline bool save_mask(uint32_t mask) {
    uint32_t readback = 0;
    return (write_file(state_path(), kinja::primordial_to_json(mask)) && load_mask(readback) && readback == mask) ||
           fail("Cannot persist the primordial state file");
}

// Items are redrawn all the time: the screens read this copy (Unity thread only).
inline uint32_t& shown_mask() {
    static uint32_t mask = [] {
        uint32_t m = 0;
        if (!load_mask(m)) LOGE("Primordial state: %s", last_error.c_str());
        return m;
    }();
    return mask;
}

struct SavedWeapon { int64_t uid = 0, id = 0, quality = 0, level = 0; bool worn = false; };

inline std::vector<SavedWeapon> saved_weapons(const std::string& json) {
    std::vector<SavedWeapon> out;
    size_t scan = json_member_value(json, "EquipsInfo");
    while (scan != std::string::npos && (scan = json.find("\"Uid\"", scan)) != std::string::npos) {
        const size_t start = json.rfind('{', scan);
        const size_t end = start == std::string::npos ? start : json_object_end(json, start);
        if (end == std::string::npos) break;
        const std::string record = json.substr(start, end - start);
        SavedWeapon w;
        if (json_read_int(record, "Uid", w.uid) && json_read_int(record, "EquipId", w.id) &&
            json_read_int(record, "Quality", w.quality) && json_read_int(record, "Level", w.level) &&
            json_read_bool(record, "IsWear", w.worn) && kinja::primordial_index(w.id) >= 0) out.push_back(w);
        scan = end;
    }
    return out;
}

// ---- Forge ----
int64_t forge_uid = 0;

inline std::vector<SavedWeapon> copies_for(const std::vector<SavedWeapon>& all, const SavedWeapon& root) {
    std::vector<SavedWeapon> copies;
    for (const auto& w : all)
        if (w.uid != root.uid && w.id == root.id && w.quality == kinja::kPrimordialCopyQuality && !w.worn) copies.push_back(w);
    std::sort(copies.begin(), copies.end(), [](const SavedWeapon& a, const SavedWeapon& b) {
        return a.level != b.level ? a.level < b.level : a.uid < b.uid;
    });
    return copies;
}

inline std::string forge_json(bool forged, bool failed) {
    const auto all = saved_weapons(load_seed("seed_equipment.json"));
    const auto root = std::find_if(all.begin(), all.end(), [](const SavedWeapon& w) { return w.uid == forge_uid; });
    if (root == all.end()) return "";
    const int32_t i = kinja::primordial_index(root->id);
    const auto& def = kinja::kPrimordial[i];
    uint32_t mask = 0;
    if (!load_mask(mask)) LOGE("Primordial forge: %s", last_error.c_str());
    return "{\"view\":\"fuse\",\"lang\":" + std::to_string(current_game_language()) + ",\"weapon\":" + std::to_string(root->id) +
           ",\"need\":" + std::to_string(def.need) + ",\"combo\":" + (def.kind == kinja::ChargeKind::Combo ? "true" : "false") +
           ",\"copies\":" + std::to_string(copies_for(all, *root).size()) + ",\"cost\":" + std::to_string(kCopies) +
           ",\"owned\":" + ((mask & (1u << i)) ? "true" : "false") + ",\"forged\":" + (forged ? "true" : "false") +
           ",\"failed\":" + (failed ? "true" : "false") + "}";
}

inline bool forge() {
    if (!reconcile_pending_equip_upgrade()) return false;
    if (equip_upgrade_in_progress.load() || chest_purchase_in_progress.load() || equip_compound_in_progress.load())
        return fail("Primordial forge refused while another inventory transaction is active");
    const std::string before = load_seed("seed_equipment.json");
    const auto all = saved_weapons(before);
    const auto root = std::find_if(all.begin(), all.end(), [](const SavedWeapon& w) { return w.uid == forge_uid; });
    if (root == all.end() || root->quality != kinja::kPrimordialQuality) return fail("Primordial forge needs a red +4 weapon");
    const uint32_t bit = 1u << kinja::primordial_index(root->id);
    uint32_t mask = 0;
    if (!load_mask(mask)) return false;
    if (mask & bit) return fail("Weapon is already Primordial");
    const auto copies = copies_for(all, *root);
    if (static_cast<int>(copies.size()) < kCopies) return fail("Not enough red copies for the Primordial forge");
    std::string after = before;
    for (int i = 0; i < kCopies; ++i)
        if (!remove_equipment_uid(after, static_cast<int>(copies[i].uid))) return fail("Cannot prepare the Primordial forge save");
    // State first: a crash between the two writes never destroys copies without the reward.
    if (!save_mask(mask | bit)) { save_mask(mask); return false; }
    shown_mask() = mask | bit;  // the refresh below redraws the bag
    {
        Roots roots;
        const std::string path = files_dir + "/offline_save/seed_equipment.json";
        if (!write_file(path, after) || !refresh_local_chest_inventory(roots)) {
            const std::string cause = last_error;
            shown_mask() = mask;
            write_file(path, before);
            refresh_local_chest_inventory(roots);
            save_mask(mask);
            return fail("Primordial forge rolled back: " + cause);
        }
    }
    LOGI("Primordial forge committed weapon=%lld copies=%d mask=%u->%u", static_cast<long long>(root->id), kCopies, mask, mask | bit);
    return true;
}

inline std::string handle_action(int32_t action) {
    if (action != 801) return "";
    const std::string saved_error = last_error;
    const bool ok = forge();
    if (!ok) LOGE("Primordial forge: %s", last_error.c_str());
    last_error = saved_error;
    return forge_json(ok, !ok);
}

template <typename T>
bool unbox(Obj boxed, T& value) {
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    if (!raw) return false;
    std::memcpy(&value, raw, sizeof(T));
    return true;
}

inline Method method_by_count(Klass klass, const char* name, uint32_t count) {
    for (Klass k = klass; k; k = api.class_get_parent(k)) {
        void* it = nullptr;
        while (Method m = api.class_get_methods(k, &it))
            if (std::strcmp(api.method_get_name(m), name) == 0 && api.method_get_param_count(m) == count) return m;
    }
    return nullptr;
}

// ---- Equipment screens ----
void (*original_prepare_effect)(Obj, bool, Method) = nullptr;
void (*original_collect_effect)(Obj, Method) = nullptr;
void (*original_fusion_item)(Obj, int32_t, int32_t, UnityVector3, Method) = nullptr;
void (*original_fusion_click)(Obj, Obj, Method) = nullptr;
constexpr const char* kFrameName = "OfflinePrimordial.Frame";
constexpr const char* kSkillName = "OfflinePrimordial.Skill";
constexpr const char* kInfoIconName = "OfflinePrimordial.InfoIcon";
void (*original_click_compound)(Obj, Obj, Method) = nullptr;
void (*original_guide_click)(Obj, Obj, Method) = nullptr;
uint32_t info_tex = 0;
uint32_t frame_tex = 0;
Obj last_item = nullptr;  // EquipItem drawn inside the current original call

inline bool int_field(Obj obj, const char* name, int32_t& value) {
    Field f = obj ? api.class_get_field_from_name(api.object_get_class(obj), name) : nullptr;
    if (!f || type_name(api.field_get_type(f)) != "System.Int32") return false;
    api.field_get_value(obj, f, &value);
    return true;
}
inline Obj object_field(Obj obj, const char* name) {
    Field f = obj ? api.class_get_field_from_name(api.object_get_class(obj), name) : nullptr;
    Obj value = nullptr;
    if (f) api.field_get_value(obj, f, &value);
    return value;
}
inline int32_t item_weapon(Obj item, int32_t& quality) {
    Obj cfg = object_field(item, "_cfg");
    int32_t id = 0;
    quality = 0;
    return cfg && int_field(cfg, "id", id) && int_field(cfg, "quality", quality) ? id : 0;
}
inline Obj named_go(backup_ui::Ui& ui, Obj self, const char* name) {
    void* args[] = {ui.string(name)};
    return ui.call(find_method(api.object_get_class(self), "GetGameObject", {"System.String"}, true), self, args, "Primordial named object");
}
inline Obj parent_of(backup_ui::Ui& ui, Obj go) {
    Obj t = go ? ui.trans(go) : nullptr;
    return t ? ui.call(find_method(ui.transform, "get_parent", {}), t, nullptr, "Primordial parent") : nullptr;
}
inline Obj frame_of(backup_ui::Ui& ui, Obj item) {
    Obj parent = parent_of(ui, named_go(ui, item, "imgIconBg"));
    Obj t = parent ? ui.find(parent, kFrameName) : nullptr;
    return t ? ui.go(t) : nullptr;
}

// The frame takes the layer of the original background. The background only loses its image:
// it is the touch area of the piece, so it must stay enabled. The corner badge becomes the
// game's gold one. Every UpdateItem sets both again.
inline void swap_background(backup_ui::Ui& ui, Obj item) {
    void* args[] = {ui.string("offline_none")};
    ui.run(find_method(api.object_get_class(item), "SetItemBg", {"System.String"}), item, args, "Primordial original background");
    Klass sprite_cls = find_class("", "UISprite");
    Obj badge = named_go(ui, item, "imgQualityPart");
    Obj sprite = badge && sprite_cls ? ui.comp(badge, sprite_cls) : nullptr;
    void* badge_args[] = {ui.string("quality_part5")};
    if (sprite) ui.run(find_method(sprite_cls, "set_spriteName", {"System.String"}), sprite, badge_args, "Primordial gold badge");
}

// PrepareEffect ends every UpdateItem of EquipItem (worn pieces, fusion) and of
// EquipCollectItem (bag, details). Both classes have the same fields and widget names.
inline void draw_frame(Obj item) {
    int32_t quality = 0;
    const int32_t id = item_weapon(item, quality);
    const bool awake = kinja::primordial_active(shown_mask(), id, quality);
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    static int seen = 0;
    if (kinja::primordial_index(id) >= 0 && seen++ < 40) LOGI("Primordial QA item id=%d quality=%d mask=%u", id, quality, shown_mask());
#endif
    if (!awake && !frame_tex) return;  // no frame was ever created
    backup_ui::Ui ui;
    if (Obj old = frame_of(ui, item)) {
        ui.active(old, awake);
        if (awake) {
            swap_background(ui, item);
            ui.color(ui.comp(old, ui.widget), {1, 1, 1, 1});
        }
    } else if (awake) {
        Klass uitex = find_class("", "UITexture");
        Method set_tex = uitex ? find_method(uitex, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
        Obj tex = pacts_rt::load_ui_texture("ui/prim_frame.png", frame_tex, ui.roots);
        Obj bg = named_go(ui, item, "imgIconBg");
        Obj bg_w = bg ? ui.comp(bg, ui.widget) : nullptr;
        Obj parent = parent_of(ui, bg);
        int32_t depth = 0, width = 0, height = 0;
        UnityVector3 p{}, scale{};
        if (!set_tex || !tex || !bg_w || !parent ||
            !unbox(ui.call(find_method(ui.widget, "get_depth", {}), bg_w, nullptr, "Primordial background depth"), depth) ||
            !unbox(ui.call(find_method(ui.widget, "get_width", {}), bg_w, nullptr, "Primordial background width"), width) ||
            !unbox(ui.call(find_method(ui.widget, "get_height", {}), bg_w, nullptr, "Primordial background height"), height) ||
            !unbox(ui.call(find_method(ui.transform, "get_localPosition", {}), ui.trans(bg), nullptr, "Primordial background position"), p) ||
            !unbox(ui.call(find_method(ui.transform, "get_localScale", {}), ui.trans(bg), nullptr, "Primordial background scale"), scale)) {
            LOGE("Primordial frame parts are unavailable: %s", last_error.c_str());
            return;
        }
// prim_frame.png has the margins of the original sprite: same widget size, same drawing.
        const int w = static_cast<int>(static_cast<float>(width) * scale.x + 0.5f), h = static_cast<int>(static_cast<float>(height) * scale.y + 0.5f);
        if (!pacts_rt::add_texture(ui, ui.go(parent), kFrameName, uitex, set_tex, tex, w, h, depth, p.x, p.y)) {
            LOGE("Primordial frame: %s", last_error.c_str());
            return;
        }
        swap_background(ui, item);
        LOGI("Primordial frame size=%dx%d depth=%d", w, h, depth);
    }
    if (awake)
        if (Obj token = named_go(ui, item, "imgQualityToken")) ui.active(token, false);  // "+4" is not its level any more
}
inline void after_item_drawn(Obj self) {
    if (!self) return;
    const std::string saved_error = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    draw_frame(self);
    quiet_invokes = quiet;
    last_error = saved_error;
}
inline void prepare_effect_hook(Obj self, bool clip, Method method) {
    original_prepare_effect(self, clip, method);
    last_item = self;
    after_item_drawn(self);
}
inline void collect_effect_hook(Obj self, Method method) {
    original_collect_effect(self, method);
    after_item_drawn(self);
}

inline int32_t selected_count(Obj page) {
    Obj list = object_field(page, "_selected");
    int32_t count = -1;
    return list && int_field(list, "_size", count) ? count : -1;
}

// A red +4 weapon with enough copies and not awakened yet.
inline bool ready_to_fuse(const std::vector<SavedWeapon>& all, int32_t id, int32_t quality) {
    if (kinja::primordial_index(id) < 0 || quality != kinja::kPrimordialQuality ||
        kinja::primordial_active(shown_mask(), id, quality)) return false;
    return std::count_if(all.begin(), all.end(), [&](const SavedWeapon& w) {
        return w.id == id && w.quality == kinja::kPrimordialCopyQuality && !w.worn;
    }) >= kCopies;
}

// UICompoundEquipTips.RefreshGridData: the original leaves red +4 pieces at the end of the
// list; the weapons ready to become Primordial go to the top.
void (*original_refresh_grid)(Obj, Method) = nullptr;
struct EquipInsValue { int32_t uid, id, quality, level, part; };
inline void refresh_grid_hook(Obj self, Method method) {
    original_refresh_grid(self, method);
    if (!self || selected_count(self) != 0) return;
    const std::string saved_error = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    backup_ui::Ui ui;
    const auto all = saved_weapons(load_seed("seed_equipment.json"));
    Obj list = object_field(self, "_gridData");
    Klass cls = list ? api.object_get_class(list) : nullptr;
    Method item_m = cls ? method_by_count(cls, "get_Item", 1) : nullptr;
    Method remove_m = cls ? method_by_count(cls, "RemoveAt", 1) : nullptr;
    Method insert_m = cls ? method_by_count(cls, "Insert", 2) : nullptr;
    int32_t count = 0, front = 0;
    if (item_m && remove_m && insert_m && int_field(list, "_size", count))
        for (int32_t i = 0; i < count; ++i) {
            void* index[] = {&i};
            EquipInsValue value{};
            if (!unbox(ui.call(item_m, list, index, "Primordial grid item"), value)) break;
            if (!ready_to_fuse(all, value.id, value.quality)) continue;
            if (i != front) {
                void* insert_args[] = {&front, &value};
                if (!ui.run(remove_m, list, index, "Primordial grid remove") ||
                    !ui.run(insert_m, list, insert_args, "Primordial grid insert")) break;
            }
            ++front;
        }
    quiet_invokes = quiet;
    last_error = saved_error;
}

// UICompoundEquipTips.OnUpdateItem: the original locks every red +4 piece. A weapon that can
// become Primordial is unlocked; an awakened one stays locked, with its frame dimmed too.
inline void fusion_item_hook(Obj self, int32_t pool, int32_t data, UnityVector3 position, Method method) {
    last_item = nullptr;
    original_fusion_item(self, pool, data, position, method);
    Obj item = last_item;
    int32_t quality = 0;
    const int32_t id = item ? item_weapon(item, quality) : 0;
    if (kinja::primordial_index(id) < 0 || quality != kinja::kPrimordialQuality) return;
    const std::string saved_error = last_error;
    const bool quiet = quiet_invokes;
    quiet_invokes = true;
    backup_ui::Ui ui;
    if (kinja::primordial_active(shown_mask(), id, quality)) {
        Obj frame = frame_of(ui, item);
        if (frame) ui.color(ui.comp(frame, ui.widget), {0.45f, 0.45f, 0.5f, 1});
    } else if (selected_count(self) == 0) {
        if (ready_to_fuse(saved_weapons(load_seed("seed_equipment.json")), id, quality)) {
            uint8_t off = 0;
            void* lock_args[] = {&off};
            backup_ui::Color white{1, 1, 1, 1};
            void* color_args[] = {&white, &off};
            Klass cls = api.object_get_class(item);
            ui.run(find_method(cls, "SetLock", {"System.Boolean"}), item, lock_args, "Primordial unlock");
            ui.run(find_method(cls, "SetSpriteColor", {"UnityEngine.Color", "System.Boolean"}), item, color_args, "Primordial unlocked colour");
            for (const char* name : {"txtLv", "imgQualityToken", "txtQualityToken", "imgQualityPart", "imgPartToken"})
                if (Obj part = named_go(ui, item, name))
                    if (Obj widget = ui.comp(part, ui.widget)) ui.color(widget, white);
        }
    }
    quiet_invokes = quiet;
    last_error = saved_error;
}

// UICompoundEquipTips.OnClickCompoundEquipItem: with nothing selected, a red +4 weapon opens
// its upgrade to Primordial (or shows what is missing).
inline void fusion_click_hook(Obj self, Obj item, Method method) {
    const std::string saved_error = last_error;
    int32_t quality = 0;
    const int32_t id = item ? item_weapon(item, quality) : 0;
    if (kinja::primordial_index(id) >= 0 && quality == kinja::kPrimordialQuality && selected_count(self) == 0) {
        backup_ui::Ui ui;
        int32_t uid = 0;
        if (unbox(ui.call(find_method(api.object_get_class(item), "get_Uid", {}), item, nullptr, "Primordial fusion uid"), uid) && uid > 0) {
            forge_uid = uid;
            const std::string json = forge_json(false, false);
            if (!json.empty()) {
                challenges_rt::open_overlay_jni("primordial", json, 0, 0, 0, 0, 0, 0, 0);
                last_error = saved_error;
                return;
            }
        }
    }
    last_error = saved_error;
    original_fusion_click(self, item, method);
}

// UICompoundEquipTips.OnClickOneKeyDetail, the "i" of the fusion screen: every level up to
// Primordial and the special of each weapon, in place of UIOneKeyDetailPanel.
inline void guide_click_hook(Obj self, Obj go, Method method) {
    std::string needs;
    for (const auto& def : kinja::kPrimordial)
        needs += (needs.empty() ? "[" : ",[") + std::to_string(def.need) + (def.kind == kinja::ChargeKind::Combo ? ",1]" : ",0]");
    const std::string json = "{\"view\":\"guide\",\"lang\":" + std::to_string(current_game_language()) +
                             ",\"mask\":" + std::to_string(shown_mask()) + ",\"needs\":[" + needs + "]}";
    challenges_rt::open_overlay_jni("primordial", json, 0, 0, 0, 0, 0, 0, 0);
    (void)self; (void)go; (void)method;
}

// Target of the "i" in the details of a Primordial weapon. No
// original button calls UIEquipTips.OnClickCompound.
inline void click_compound_hook(Obj self, Obj go, Method method) {
    int32_t quality = 0;
    const int32_t id = self ? item_weapon(self, quality) : 0;
    if (!kinja::primordial_active(shown_mask(), id, quality)) { original_click_compound(self, go, method); return; }
    const auto& def = kinja::kPrimordial[kinja::primordial_index(id)];
    const std::string json = "{\"view\":\"special\",\"lang\":" + std::to_string(current_game_language()) +
                             ",\"weapon\":" + std::to_string(id) + ",\"need\":" + std::to_string(def.need) +
                             ",\"combo\":" + (def.kind == kinja::ChargeKind::Combo ? "true" : "false") + "}";
    challenges_rt::open_overlay_jni("primordial", json, 0, 0, 0, 0, 0, 0, 0);
}

// The "i" sits on the lower right corner of the piece of the details window.
inline void draw_info_icon(backup_ui::Ui& ui, Obj tips, bool awake) {
    Obj item = named_go(ui, tips, "tipsEquipItem");
    Obj piece = item ? ui.comp(item, find_class("", "EquipCollectItem")) : nullptr;
    Obj bg = piece ? named_go(ui, piece, "imgIconBg") : nullptr;
    Obj root = parent_of(ui, bg);
    if (!root) { if (awake) LOGE("Primordial info icon: no piece in the details"); return; }
    if (Obj old = ui.find(root, kInfoIconName)) { ui.active(ui.go(old), awake); return; }
    if (!awake) return;
    Klass uitex = find_class("", "UITexture");
    Method set_tex = uitex ? find_method(uitex, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    Obj tex = pacts_rt::load_ui_texture("ui/prim_info.png", info_tex, ui.roots);
    int32_t size = 0;
    UnityVector3 p{}, scale{};
    Obj icon = nullptr;
    if (set_tex && tex && unbox(ui.call(find_method(ui.widget, "get_width", {}), ui.comp(bg, ui.widget), nullptr, "Primordial piece width"), size) &&
        unbox(ui.call(find_method(ui.transform, "get_localPosition", {}), ui.trans(bg), nullptr, "Primordial piece position"), p) &&
        unbox(ui.call(find_method(ui.transform, "get_localScale", {}), ui.trans(bg), nullptr, "Primordial piece scale"), scale)) {
        const float w = static_cast<float>(size) * scale.x;
        icon = pacts_rt::add_texture(ui, ui.go(root), kInfoIconName, uitex, set_tex, tex, static_cast<int>(w * 0.32f), static_cast<int>(w * 0.336f),
                                     130, p.x + w * 0.31f, p.y - w * 0.31f);
    }
    if (!icon || !ui.collider(icon) || !ui.bind(icon, tips, "OnClickCompound")) LOGE("Primordial info icon: %s", last_error.c_str());
}

// What each special does, in kPrimordial order: Portuguese, Spanish, English. Same texts as primordial.html.
constexpr const char* kSkillText[kinja::kPrimordialCount][3] = {
    {"Lâminas giram por 8s, cortam e apagam tiros.",
     "Cuchillas giran 8s, cortan y borran disparos.",
     "Blades spin for 8s, cutting and erasing shots."},
    {"Freia inimigos em 99% e dobra o dano por 5s (chefe +50%).",
     "Frena enemigos un 99% y dobla el daño 5s (jefe +50%).",
     "Slows enemies by 99% and doubles damage for 5s (boss +50%)."},
    {"Flechas de fogo na tela toda por 4s.",
     "Flechas de fuego en toda la pantalla 4s.",
     "Fire arrows hit the whole screen for 4s."},
    {"Atordoa todos e lança 10 raios no de mais vida.",
     "Aturde a todos y lanza 10 rayos al de más vida.",
     "Stuns all and strikes the healthiest with 10 bolts."},
    {"Corta a tela, apaga tiros e cura 3% por inimigo (até 30%).",
     "Corta la pantalla, borra disparos y cura 3% por enemigo (hasta 30%).",
     "Slashes the screen, erases shots and heals 3% per enemy (up to 30%)."},
    {"Morcegos atacam e você sofre metade do dano por 8s.",
     "Murciélagos atacan y sufres la mitad del daño 8s.",
     "Bats attack and you take half damage for 8s."},
    {"Dano triplo por 6s.",
     "Daño triple durante 6s.",
     "Triple damage for 6s."},
    {"Derrota todos, menos o chefe.",
     "Derrota a todos, menos al jefe.",
     "Defeats all but the boss."},
};

inline std::string skill_text(int32_t index) {
    const auto& def = kinja::kPrimordial[index];
    const int32_t lang = current_game_language();
    const int32_t column = lang == 8 ? 0 : lang == 7 ? 1 : 2;
    const std::string need = std::to_string(def.need);
    constexpr const char* head[] = {"Habilidade da arma: ", "Habilidad del arma: ", "Weapon skill: "};
    constexpr const char* load[] = {" Carga: ", " Carga: ", " Charge: "};
    constexpr const char* kills[] = {" abates.", " bajas.", " kills."};
    const std::string charge = def.kind == kinja::ChargeKind::Kills ? need + kills[column]
                               : column == 2 ? need + "-hit combo." : "combo de " + need + ".";
    return std::string(head[column]) + kSkillText[index][column] + load[column] + charge;
}

// Fifth row of the magic attributes: a copy of a row of the original list, filled by the original
// EquipPropertyItem.UpdateItem, below the last visible one. index < 0 hides it.
inline void draw_skill(backup_ui::Ui& ui, Obj tips, int32_t index) {
    Obj first = named_go(ui, tips, "buffQuality");
    Obj grid = parent_of(ui, first);
    if (!grid) { if (index >= 0) LOGE("Primordial skill row: no attribute list"); return; }
    Obj found = ui.find(grid, kSkillName);
    Obj row = found ? ui.go(found) : nullptr;
    if (index < 0) { if (row) ui.active(row, false); return; }

    int32_t count = 0;
    if (!unbox(ui.call(find_method(ui.transform, "get_childCount", {}), grid, nullptr, "Primordial attribute rows"), count)) return;
    float y = 0;
    Obj source = nullptr;
    for (int32_t i = 0; i < count; ++i) {
        void* args[] = {&i};
        Obj child = ui.call(find_method(ui.transform, "GetChild", {"System.Int32"}), grid, args, "Primordial attribute row");
        Obj go = child ? ui.go(child) : nullptr;
        uint8_t active = 0;
        UnityVector3 p{};
        int32_t height = 0;
        Obj label = go && (!found || ui.go(found) != go) ? ui.find(child, "txtBuffQ") : nullptr;
        if (!label || !unbox(ui.call(find_method(ui.game, "get_activeSelf", {}), go, nullptr, "Primordial row state"), active) || !active ||
            !unbox(ui.call(find_method(ui.transform, "get_localPosition", {}), child, nullptr, "Primordial row position"), p) ||
            !unbox(ui.call(find_method(ui.widget, "get_height", {}), ui.comp(ui.go(label), ui.widget), nullptr, "Primordial row height"), height)) continue;
        source = go;
        y = std::min(y, p.y - static_cast<float>(height) - 3);  // spacing of UpdateTips
    }
    if (!row) row = source ? ui.clone(ui.go(grid), source, kSkillName) : nullptr;
    Klass item_class = find_class("", "EquipPropertyItem");
    Obj item = row && ui.active(row, true) ? ui.comp(row, item_class) : nullptr;
    int32_t quality = 6;
    uint8_t unlocked = 1;
    const std::string text = skill_text(index);
    void* args[] = {ui.string(text.c_str()), &quality, &unlocked};
    if (!item || !ui.position(row, 0, y) ||
        !ui.call(find_method(item_class, "UpdateItem", {"System.String", "System.Int32", "System.Boolean"}), item, args, "Primordial skill row")) {
        LOGE("Primordial skill row: %s", last_error.c_str());
        return;
    }
    // The tier square is a tinted white sprite: gold behind, black in front.
    const auto square = [&](const char* name, int width, int height, int order, backup_ui::Color tint) {
        Obj t = ui.find(ui.trans(row), name);
        Obj go = t ? ui.go(t) : nullptr;
        Obj w = go && ui.active(go, true) ? ui.comp(go, ui.widget) : nullptr;
        return w && ui.dimensions(w, width, height) && ui.depth(w, order) && ui.color(w, tint);
    };
    if (!square("imgIcon6", 32, 33, 5, {0.96f, 0.74f, 0.2f, 1}) || !square("imgIcon5", 25, 26, 6, {0.07f, 0.06f, 0.09f, 1}))
        LOGE("Primordial skill icon: %s", last_error.c_str());
    Obj list = parent_of(ui, ui.go(parent_of(ui, ui.go(grid))));
    Klass scroll = find_class("", "UIScrollView");
    if (Obj view = list ? ui.comp(ui.go(list), scroll) : nullptr)
        ui.run(find_method(scroll, "InvalidateBounds", {}), view, nullptr, "Primordial attribute list bounds");
}

// UIEquipTips.UpdateTips: an awakened weapon shows its special and how to charge it.
inline void draw_info(Obj tips) {
    int32_t quality = 0;
    const int32_t id = item_weapon(tips, quality);  // same field names as EquipItem
    const bool awake = kinja::primordial_active(shown_mask(), id, quality);
    backup_ui::Ui ui;
    draw_info_icon(ui, tips, awake);
    if (awake)
        if (Obj name = named_go(ui, tips, "txtEquipQuality")) ui.text(ui.comp(name, ui.label), "Primordial", 24);
    draw_skill(ui, tips, awake ? kinja::primordial_index(id) : -1);
}
inline void update_tips_hook(Obj self, Method method) {
    original_update_tips(self, method);
    if (!self) return;
    const std::string saved_error = last_error;
    draw_info(self);
    last_error = saved_error;
}

// ---- Run state ----
struct Enemy { int32_t id = 0; int64_t hp = 0, max_hp = 0; bool boss = false, visible = false; float x = 0, y = 0; };

kinja::PrimordialCharge charge;
int32_t run_attack = 0;
std::vector<Enemy> enemies;
std::unordered_set<int32_t> special_hits;   // enemies whose last hit came from the special
bool applying = false;                      // inside a special's own DeductEnemyHp
float sample_left = 0, pulse_left = 0, clear_left = 0, spawn_left = 0, banner_left = 0, clock = 0;
int32_t pulses = 0;
float hero_x = 0, hero_y = -580;            // UI units: 720 wide, origin at the top centre
float ui_height = 1280;
bool ui_failed = false;
bool armed = false;                         // tapped: fires at the first enemy on screen
int bullet_failures = 0;

inline const kinja::PrimordialDef& def() { return kinja::kPrimordial[charge.index]; }
inline bool is_boss(int32_t id) {
    for (const auto& e : enemies) if (e.id == id) return e.boss;
    return false;
}

template <typename T>
bool read_field(Obj obj, const char* name, const char* type, T& value) {
    Field f = obj ? api.class_get_field_from_name(api.object_get_class(obj), name) : nullptr;
    if (!f || type_name(api.field_get_type(f)) != type) return false;
    api.field_get_value(obj, f, &value);
    return true;
}

#if KINJA_OFFLINE_PRIMORDIAL_ARENA
// Local animation lab: enemies keep a large life that refills itself, the hero takes no damage,
// the special is always ready, TROCAR changes the weapon it belongs to and FASE clears the wave.
constexpr const char* kNextName = "OfflinePrimordial.Next";
constexpr const char* kStageName = "OfflinePrimordial.Stage";
bool next_weapon = false, next_stage = false, arena_kill = false;

// 150 hits: a whole special (15 to 30 hits) moves the life bar and never empties it.
inline int64_t arena_hp() { return static_cast<int64_t>(std::max(run_attack, 100)) * 150; }

// SWInstanceDataBase is a struct: the getter returns a copy, stored back by the original setter.
inline void arena_refill(backup_ui::Ui& ui, Obj gsm, int32_t enemy_id, Obj data) {
    int64_t hp = 0, max_hp = 0, full = arena_hp();
    if (!read_field(data, "HP", "System.Int64", hp) || !read_field(data, "MaxHp", "System.Int64", max_hp)) return;
    if (hp <= 0 || (max_hp == full && hp > full / 2)) return;
    for (const char* name : {"MaxHp", "HP"})
        api.field_set_value(data, api.class_get_field_from_name(api.object_get_class(data), name), &full);
    void* args[] = {&enemy_id, api.object_unbox(data)};
    if (!ui.run(method_by_count(api.object_get_class(gsm), "SetInstanceData", 2), gsm, args, "Primordial arena life"))
        LOGE("Primordial arena life: %s", last_error.c_str());
}
inline void arena_refill(int32_t enemy_id) {
    backup_ui::Ui ui;
    Klass cls = find_class("", "GameSceneManager");
    Obj gsm = cls ? singleton(cls, ui.roots) : nullptr;
    Method get = cls ? method_by_count(cls, "GetInstanceDataByInstanceId", 1) : nullptr;
    void* args[] = {&enemy_id};
    if (Obj data = gsm && get ? ui.call(get, gsm, args, "Primordial arena enemy") : nullptr) arena_refill(ui, gsm, enemy_id, data);
}
#endif

// Called by deduct_enemy_hp_hook before the Pacts multiplier.
inline int64_t on_outgoing(int32_t enemy_id, int64_t damage, bool main_attack) {
    if (charge.index < 0 || damage <= 0) return damage;
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    if (!arena_kill && (!applying || def().weapon != 1008)) {  // only Ashes and FASE kill
        const std::string saved_error = last_error;
        arena_refill(enemy_id);
        last_error = saved_error;
        damage = std::min<int64_t>(damage, arena_hp() / 20);
    }
#endif
    if (applying) { special_hits.insert(enemy_id); return damage; }
    special_hits.erase(enemy_id);
    if (main_attack) kinja::charge_add(charge, kinja::ChargeKind::Combo);
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    int64_t cap = 40;  // QA: enemies survive, bosses longer; not sampled yet = almost no damage
    for (const auto& e : enemies) if (e.id == enemy_id) cap = e.max_hp / (e.boss ? 60 : 12) + 1;
    damage = std::min(damage, cap);
#endif
    return kinja::primordial_outgoing(charge, damage, main_attack, is_boss(enemy_id));
}
inline bool is_special_hit() { return applying; }
inline int32_t on_incoming(int32_t damage, bool force_kill) {
    return kinja::primordial_incoming(charge, damage, force_kill);
}
inline void on_kill(int32_t instance_id) {
    if (charge.index < 0 || special_hits.erase(instance_id)) return;
    kinja::charge_add(charge, kinja::ChargeKind::Kills);
}

// ---- Game calls ----
inline Obj target(uint32_t handle) { return handle ? api.gchandle_get_target(handle) : nullptr; }
inline uint32_t hold(Obj obj) { return obj ? api.gchandle_new(obj, false) : 0; }
inline void drop(uint32_t& handle) { if (handle) api.gchandle_free(handle); handle = 0; }
inline bool viewport_to_ui(backup_ui::Ui& ui, Obj camera, Method viewport, UnityVector3 world, float& x, float& y, bool& visible) {
    void* args[] = {&world};
    UnityVector3 v{};
    if (!unbox(ui.call(viewport, camera, args, "Primordial viewport point"), v)) return false;
    visible = v.z > 0 && v.x >= 0 && v.x <= 1 && v.y >= 0 && v.y <= 1;
    x = v.x * 720.0f - 360.0f;
    y = -(1.0f - v.y) * ui_height;
    return true;
}

uint32_t hero_handle = 0;  // PlayerCtrl of this run

inline void sample_hero(backup_ui::Ui& ui, Obj camera, Method viewport);
inline void sample(backup_ui::Ui& ui) {
    enemies.clear();
    Klass gsm_cls = find_class("", "GameSceneManager"), cam_cls = find_class("UnityEngine", "Camera");
    Obj gsm = gsm_cls ? singleton(gsm_cls, ui.roots) : nullptr;
    Method list_m = gsm_cls ? method_by_count(gsm_cls, "GetWidgetGosByWidgetSubType", 4) : nullptr;
    Method data_m = gsm_cls ? method_by_count(gsm_cls, "GetInstanceDataByInstanceId", 1) : nullptr;
    Obj camera = cam_cls ? ui.call(find_method(cam_cls, "get_main", {}), nullptr, nullptr, "Primordial main camera") : nullptr;
    Method viewport = cam_cls ? find_method(cam_cls, "WorldToViewportPoint", {"UnityEngine.Vector3"}) : nullptr;
    Method position_m = find_method(ui.transform, "get_position", {});
    Method id_m = find_method(find_class("UnityEngine", "Object"), "GetInstanceID", {});
    if (!gsm || !list_m || !data_m || !camera || !viewport || !position_m || !id_m) return;

    sample_hero(ui, camera, viewport);

    // 25 = BeAtkTrap, the type of every attackable enemy. With a null cache the original
    // returns the list it rebuilds each frame; it is only read here.
    int32_t type = 25, count = 0;
    uint8_t enemy = 1, force = 0;
    void* list_args[] = {&type, &enemy, nullptr, &force};
    Obj list = ui.call(list_m, gsm, list_args, "Primordial attackable enemies");
    Method count_m = list ? find_method(api.object_get_class(list), "get_Count", {}, true) : nullptr;
    Method item_m = list ? method_by_count(api.object_get_class(list), "get_Item", 1) : nullptr;
    if (!count_m || !item_m || !unbox(ui.call(count_m, list, nullptr, "Primordial enemy count"), count)) return;
    for (int32_t i = 0; i < std::min(count, 128); ++i) {
        void* index[] = {&i};
        Obj go = ui.call(item_m, list, index, "Primordial enemy item");
        Enemy e;
        if (!go || !unbox(ui.call(id_m, go, nullptr, "Primordial enemy id"), e.id)) continue;
        void* id_args[] = {&e.id};
        Obj data = ui.call(data_m, gsm, id_args, "Primordial enemy data");
        uint8_t die = 0, ignore = 0, boss = 0;
        if (!read_field(data, "HP", "System.Int64", e.hp) || !read_field(data, "MaxHp", "System.Int64", e.max_hp) ||
            !read_field(data, "IsBoss", "System.Boolean", boss)) {
#if KINJA_OFFLINE_PRIMORDIAL_FAST
            LOGI("Primordial QA drop id=%d data=%d error=%s", e.id, data ? 1 : 0, last_error.c_str());
#endif
            continue;
        }
        read_field(data, "Die", "System.Boolean", die);
        read_field(data, "Ignore", "System.Boolean", ignore);
#if KINJA_OFFLINE_PRIMORDIAL_FAST
        if (boss || ignore || die) LOGI("Primordial QA flags id=%d boss=%d ignore=%d die=%d hp=%lld/%lld", e.id, boss, ignore, die,
                                        static_cast<long long>(e.hp), static_cast<long long>(e.max_hp));
#endif
        if (die || ignore || e.hp <= 0) continue;
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
        arena_refill(ui, gsm, e.id, data);
        read_field(data, "HP", "System.Int64", e.hp);
        read_field(data, "MaxHp", "System.Int64", e.max_hp);
#endif
        e.boss = boss != 0;
        Obj t = ui.trans(go);
        UnityVector3 p{};
        if (t && unbox(ui.call(position_m, t, nullptr, "Primordial enemy position"), p))
            viewport_to_ui(ui, camera, viewport, p, e.x, e.y, e.visible);
        enemies.push_back(e);
    }
}

inline void sample_hero(backup_ui::Ui& ui, Obj camera, Method viewport) {
    if (!camera || !viewport) return;
    Method position_m = find_method(ui.transform, "get_position", {});
    Obj hero = hero_handle ? ui.keep(api.gchandle_get_target(hero_handle)) : nullptr;
    if (!hero) {
        Klass player = find_class("", "PlayerCtrl");
        Obj type = player ? ui.keep(api.type_get_object(api.class_get_type(player))) : nullptr;
        void* args[] = {type};
        hero = type ? ui.call(find_method(find_class("UnityEngine", "Object"), "FindObjectOfType", {"System.Type"}), nullptr, args,
                              "Primordial find hero") : nullptr;
        if (hero) hero_handle = api.gchandle_new(hero, false);
    }
    if (hero) {
        Obj t = ui.call(find_method(ui.component, "get_transform", {}, true), hero, nullptr, "Primordial hero transform");
        if (!t) drop(hero_handle);  // hero object replaced: find it again on the next sample
        UnityVector3 p{};
        float x = 0, y = 0;
        bool visible = false;
        if (t && unbox(ui.call(position_m, t, nullptr, "Primordial hero position"), p) &&
            viewport_to_ui(ui, camera, viewport, p, x, y, visible) && visible) { hero_x = x; hero_y = y; }
    }
}

inline int32_t hero_attack(backup_ui::Ui& ui) {
    Klass fdm_cls = find_class("", "FightDataManager"), hero_cls = find_class("", "HeroManager");
    Obj fdm = fdm_cls ? singleton(fdm_cls, ui.roots) : nullptr, heroes = hero_cls ? singleton(hero_cls, ui.roots) : nullptr;
    Method id_m = fdm_cls ? find_method(fdm_cls, "RuningHeroId", {}) : nullptr;
    Method prop_m = hero_cls ? method_by_count(hero_cls, "GetCurrentHeroProperty", 5) : nullptr;
    int32_t hero = 0, property = 1, attack = 0;
    uint8_t yes = 1, no = 0;
    if (!fdm || !heroes || !id_m || !prop_m || !unbox(ui.call(id_m, fdm, nullptr, "Primordial running hero"), hero)) return 0;
    void* args[] = {&hero, &property, &yes, &no, &yes};
    unbox(ui.call(prop_m, heroes, args, "Primordial hero attack"), attack);
    return attack;
}


inline void damage(backup_ui::Ui& ui, const Enemy& e, int64_t amount) {
    Klass fdm_cls = find_class("", "FightDataManager"), ent_cls = find_class("", "EntitysManager");
    Obj fdm = fdm_cls ? singleton(fdm_cls, ui.roots) : nullptr, ents = ent_cls ? singleton(ent_cls, ui.roots) : nullptr;
    Method deduct = fdm_cls ? method_by_count(fdm_cls, "DeductEnemyHp", 15) : nullptr;
    Method point_m = ent_cls ? find_method(ent_cls, "GetEnemyDamagePoint", {"System.Int32"}) : nullptr;
    if (!fdm || !deduct || amount <= 0) return;
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    LOGI("Primordial QA strike enemy=%d amount=%lld", e.id, static_cast<long long>(amount));
    if (def().weapon != 1008) amount = std::min<int64_t>(amount, e.max_hp / (e.boss ? 60 : 12) + 1);  // QA: enemies survive
#endif
    int32_t id = e.id, source = 2 /* PlayerSkill */, attenuation = 1, element = 0;
    UnityVector3 point{}, euler{};
    void* id_args[] = {&id};
    if (ents && point_m) unbox(ui.call(point_m, ents, id_args, "Primordial damage point"), point);
    uint8_t off = 0;
    SkillTriggerData trigger{false, false};
    void* args[] = {&id, &amount, &point, &off, &source, &trigger, nullptr, &attenuation, &euler, &element, nullptr,
                    &off, &off, &off, &off};
    applying = true;
    ui.call(deduct, fdm, args, "Primordial special damage");
    applying = false;
}

inline void strike(backup_ui::Ui& ui, const Enemy& e, int32_t percent) {
    damage(ui, e, static_cast<int64_t>(run_attack) * percent / 100 * def().attack_permille / 1000);
}

// Enemy buff rows carry the game's own body effect (fire, ice, stun, blood, whirlwind).
inline void add_buff(backup_ui::Ui& ui, const Enemy& e, int32_t buff, int32_t level = 1) {
    Klass cls = find_class("", "EnemyBuffManager");
    Obj manager = cls ? singleton(cls, ui.roots) : nullptr;
    Method add = cls ? find_method(cls, "AddBuff", {"System.Int32", "System.Int32", "System.Int32"}) : nullptr;
    int32_t id = e.id;
    void* args[] = {&id, &buff, &level};
    if (manager && add) ui.run(add, manager, args, "Primordial enemy buff");
}

// 99% slower: movement, animation, tweens and attacks. The game restores it by itself.
inline void freeze(backup_ui::Ui& ui, const Enemy& e, float seconds) {
    Klass cls = find_class("", "EntitysManager");
    Obj manager = cls ? singleton(cls, ui.roots) : nullptr;
    Method get = cls ? find_method(cls, "GetTrapEntityByInsId", {"System.Int32"}) : nullptr;
    int32_t id = e.id;
    void* args[] = {&id};
    Obj entity = manager && get ? ui.call(get, manager, args, "Primordial enemy entity") : nullptr;
    Method slow = entity ? find_method(api.object_get_class(entity), "SetTimescale", {"System.Single", "System.Single"}, true) : nullptr;
    float scale = 0.01f;
    void* slow_args[] = {&scale, &seconds};
    if (slow) ui.run(slow, entity, slow_args, "Primordial freeze");
}

inline void clear_bullets(backup_ui::Ui& ui) {
    if (bullet_failures >= 3) return;
    Klass cls = find_class("", "BulletShooter");
    Method all = cls ? find_method(cls, "GetAllEnemyBullet", {}) : nullptr;
    Method owner = cls ? find_method(cls, "GetShooterByBulletId", {"System.Int32"}) : nullptr;
    Method recycle = cls ? find_method(cls, "RecycleBullet", {"UnityEngine.GameObject"}) : nullptr;
    Method id_m = find_method(find_class("UnityEngine", "Object"), "GetInstanceID", {});
    Obj list = all ? ui.call(all, nullptr, nullptr, "Primordial enemy bullets") : nullptr;
    Method count_m = list ? find_method(api.object_get_class(list), "get_Count", {}, true) : nullptr;
    Method item_m = list ? method_by_count(api.object_get_class(list), "get_Item", 1) : nullptr;
    int32_t count = 0;
    if (!owner || !recycle || !id_m || !item_m || !count_m || !unbox(ui.call(count_m, list, nullptr, "Primordial bullet count"), count)) {
        ++bullet_failures;
        return;
    }
    std::vector<Obj> bullets;
    for (int32_t i = 0; i < std::min(count, 256); ++i) {
        void* index[] = {&i};
        Obj item = ui.call(item_m, list, index, "Primordial bullet item");
        Obj go = nullptr;
        if (read_field(item, "Bullet", "UnityEngine.GameObject", go) && go) bullets.push_back(ui.keep(go));
    }
    for (Obj go : bullets) {
        int32_t id = 0;
        if (!unbox(ui.call(id_m, go, nullptr, "Primordial bullet id"), id)) continue;
        void* id_args[] = {&id};
        Obj shooter = ui.call(owner, nullptr, id_args, "Primordial bullet owner");
        void* go_args[] = {go};
        if (shooter && !ui.run(recycle, shooter, go_args, "Primordial bullet removal")) { ++bullet_failures; return; }
    }
}

inline void heal(backup_ui::Ui& ui, int32_t percent) {
    Klass cls = find_class("", "FightDataManager");
    Obj fdm = cls ? singleton(cls, ui.roots) : nullptr;
    Method total_m = cls ? find_method(cls, "GetCurPlayerTotalHp", {}) : nullptr;
    Method recover = cls ? find_method(cls, "RecoverPlayerHp", {"System.Int32", "System.Boolean", "System.Boolean"}) : nullptr;
    int32_t total = 0;
    if (percent <= 0 || !fdm || !recover || !total_m || !unbox(ui.call(total_m, fdm, nullptr, "Primordial total HP"), total)) return;
    int32_t amount = static_cast<int32_t>(static_cast<int64_t>(total) * percent / 100);
    uint8_t yes = 1, no = 0;
    void* args[] = {&amount, &yes, &no};
    if (amount > 0) ui.run(recover, fdm, args, "Primordial heal");
}

// ---- Screen: weapon icon, banner, tint and particles (plain NGUI widgets) ----
constexpr const char* kRootName = "OfflinePrimordial";
constexpr const char* kButtonName = "OfflinePrimordial.Special";
constexpr const char* kLabelTemplatePath = "Centent/DynamicPanel2/Top/txtWaveLevel/txtWaveLevelTips";
constexpr float kButtonX = 285.0f, kButtonY = -760.0f;
constexpr int kButtonSize = 118, kSpriteCount = 15;
constexpr int kBlades = 5;  // Iron Cyclone: 5 blades, each with 2 trailing copies

struct Sprite {
    uint32_t go = 0, transform = 0, widget = 0;
    bool on = false;
    float x = 0, y = 0, vx = 0, vy = 0, rotation = 0, spin = 0, life = 0, phase = 0;
};
Sprite sprites[kSpriteCount];
uint32_t ring_go = 0, ring_transform = 0, ring_widget = 0, ring_tex = 0;
float cyclone_time = 0;
uint32_t root_handle = 0, button_widget = 0, button_transform = 0, count_label = 0, banner_label = 0, tint_widget = 0;
uint32_t icon_tex[kinja::kPrimordialCount]{}, fx_tex[kinja::kPrimordialCount]{}, white_tex = 0;
std::string shown_count;
int shown_look = -1;


inline void release_ui() {
    for (auto& s : sprites) { drop(s.go); drop(s.transform); drop(s.widget); s = Sprite{}; }
    for (uint32_t* h : {&root_handle, &button_widget, &button_transform, &count_label, &banner_label, &tint_widget, &ring_go, &ring_transform, &ring_widget}) drop(*h);
    shown_count.clear();
    shown_look = -1;
}

// Small per-frame setters with the methods resolved once.
inline void set_vector(uint32_t transform, const char* name, float x, float y, float z) {
    static std::map<std::string, Method> cache;
    Method& m = cache[name];
    if (!m) m = find_method(find_class("UnityEngine", "Transform"), name, {"UnityEngine.Vector3"});
    UnityVector3 v{x, y, z};
    void* args[] = {&v};
    if (Obj t = target(transform)) invoke(m, t, args, name);
}
inline void set_color(uint32_t widget, float r, float g, float b, float a) {
    static Method m = find_method(find_class("", "UIWidget"), "set_color", {"UnityEngine.Color"});
    backup_ui::Color c{r, g, b, a};
    void* args[] = {&c};
    if (Obj w = target(widget)) invoke(m, w, args, "Primordial widget color");
}
inline void set_active(uint32_t go, bool value) {
    static Method m = find_method(find_class("UnityEngine", "GameObject"), "SetActive", {"System.Boolean"});
    uint8_t v = value ? 1 : 0;
    void* args[] = {&v};
    if (Obj o = target(go)) invoke(m, o, args, "Primordial visibility");
}

inline Obj add_text(backup_ui::Ui& ui, Obj parent, Obj source, const char* name, int size, int depth, float x, float y) {
    Obj go = ui.add_label(parent, source, name, " ", 640, size + 8, size, depth, x, y);
    Obj lw = go ? ui.comp(go, ui.label) : nullptr;
    if (!lw) return nullptr;
    // Same setup as the in-run list seen on the device in v2.4.6 and in the lab probe.
    void* no_target[] = {nullptr};
    if (Method m = find_method(find_class("", "UIRect"), "SetAnchor", {"UnityEngine.GameObject"}, true))
        ui.run(m, lw, no_target, "Primordial label anchor");
    int32_t center = 4, align = 2, resize_freely = 2;
    void* pivot_args[] = {&center};
    void* align_args[] = {&align};
    void* overflow_args[] = {&resize_freely};
    ui.run(find_method(ui.widget, "set_pivot", {"UIWidget.Pivot"}, true), lw, pivot_args, "Primordial label pivot");
    ui.run(find_method(ui.label, "set_alignment", {"NGUIText.Alignment"}), lw, align_args, "Primordial label alignment");
    ui.run(find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true), lw, overflow_args, "Primordial label overflow");
    ui.position(go, x, y);
    ui.active(go, true);
    return lw;
}

inline bool create_ui(backup_ui::Ui& ui, Obj panel) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Primordial panel transform");
    Obj top_t = root ? ui.find(root, pacts_rt::kFightTopPath) : nullptr;
    Obj label_t = root ? ui.find(root, kLabelTemplatePath) : nullptr;
    Klass uitex = find_class("", "UITexture");
    Method set_tex = uitex ? find_method(uitex, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    const int i = charge.index;
    const std::string id = std::to_string(def().weapon);
    Obj icon = pacts_rt::load_ui_texture(("ui/prim_weapon_" + id + ".png").c_str(), icon_tex[i], ui.roots);
    Obj fx = pacts_rt::load_ui_texture(("ui/prim_fx_" + id + ".png").c_str(), fx_tex[i], ui.roots);
    Obj white = pacts_rt::load_ui_texture("ui/prim_white.png", white_tex, ui.roots);
    if (!top_t || !label_t || !set_tex || !icon || !fx || !white) return fail("Primordial HUD parts are unavailable");
    if (Obj old = ui.find(top_t, kRootName)) {  // same panel reused by a new run
        ui.active(ui.go(old), false);
        void* args[] = {ui.go(old)};
        ui.run(find_method(find_class("UnityEngine", "Object"), "Destroy", {"UnityEngine.Object"}), nullptr, args, "Primordial old HUD");
    }
    release_ui();
    Klass screen = find_class("UnityEngine", "Screen");
    int32_t w = 0, h = 0;
    if (unbox(ui.call(find_method(screen, "get_width", {}), nullptr, nullptr, "Primordial screen width"), w) &&
        unbox(ui.call(find_method(screen, "get_height", {}), nullptr, nullptr, "Primordial screen height"), h) && w > 0)
        ui_height = 720.0f * static_cast<float>(h) / static_cast<float>(w);

    Obj holder = ui.child(ui.go(top_t), kRootName);
    if (!holder || !ui.position(holder, 0, 0)) return false;
    root_handle = hold(holder);
    Obj tint = pacts_rt::add_texture(ui, holder, "Tint", uitex, set_tex, white, 900, static_cast<int>(ui_height) + 200, 60, 0, -ui_height / 2);
    if (!tint) return false;
    tint_widget = hold(ui.comp(tint, uitex));
    set_color(tint_widget, 1, 1, 1, 0);
    if (def().weapon == 1001) {
        Obj wind = pacts_rt::load_ui_texture("ui/prim_ring_1001.png", ring_tex, ui.roots);
        Obj go = wind ? pacts_rt::add_texture(ui, holder, "Wind", uitex, set_tex, wind, 470, 202, 66, 0, 0) : nullptr;
        if (!go) return false;
        ring_go = hold(go);
        ring_transform = hold(ui.trans(go));
        ring_widget = hold(ui.comp(go, uitex));
        ui.active(go, false);
    }
    int width = 124, height = 124;
    switch (def().weapon) {
        case 1002: width = height = 80; break;
        case 1003: width = height = 110; break;
        case 1004: width = 130; height = 520; break;
        case 1005: width = 700; height = 350; break;
        case 1006: width = height = 104; break;
        case 1007: width = 48; height = 96; break;
        case 1008: width = height = 60; break;
        default: break;
    }
    for (int n = 0; n < kSpriteCount; ++n) {
        const std::string name = "Fx" + std::to_string(n);
        Obj go = pacts_rt::add_texture(ui, holder, name.c_str(), uitex, set_tex, fx, width, height, 70, 0, 0);
        if (!go) return false;
        sprites[n].go = hold(go);
        sprites[n].transform = hold(ui.trans(go));
        sprites[n].widget = hold(ui.comp(go, uitex));
        ui.active(go, false);
    }
    Obj button = pacts_rt::add_texture(ui, holder, kButtonName, uitex, set_tex, icon, kButtonSize, kButtonSize, 120, kButtonX, kButtonY);
    if (!button || !ui.collider(button) || !ui.bind(button, panel, "OnClickPauseFight")) return false;
    button_widget = hold(ui.comp(button, uitex));
    button_transform = hold(ui.trans(button));
    count_label = hold(add_text(ui, holder, ui.go(label_t), "Count", 24, 122, kButtonX, kButtonY - 74));
    banner_label = hold(add_text(ui, holder, ui.go(label_t), "Banner", 50, 124, 0, -290));
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    const auto arena_button = [&](const char* name, const char* text, float y) {
        Obj go = pacts_rt::add_texture(ui, holder, name, uitex, set_tex, white, 132, 60, 120, kButtonX, y);
        if (!go || !ui.collider(go) || !ui.bind(go, panel, "OnClickPauseFight")) return false;
        ui.color(ui.comp(go, uitex), {0.1f, 0.1f, 0.2f, 0.85f});
        Obj label = add_text(ui, holder, ui.go(label_t), (std::string(name) + "Text").c_str(), 24, 122, kButtonX, y);
        return label && ui.text(label, text, 24);
    };
    if (!arena_button(kNextName, "TROCAR", kButtonY + 110) || !arena_button(kStageName, "FASE", kButtonY + 190)) return false;
#endif
    LOGI("Primordial HUD created weapon=%d attack=%d", def().weapon, run_attack);
    return true;
}

inline void set_text(uint32_t label, const std::string& text, int size) {
    backup_ui::Ui ui;
    if (Obj lw = target(label)) ui.text(ui.keep(lw), text.c_str(), size);
}

inline void draw_button() {
    // Dim while charging, normal colour when available (user request).
    const int look = charge.active_left > 0 ? 2 : charge.ready ? 1 : 0;
    if (look != shown_look) {
        shown_look = look;
        if (look == 1) set_color(button_widget, 1, 1, 1, 1);
        else set_color(button_widget, 0.42f, 0.42f, 0.46f, 0.6f);
        if (look != 1) set_vector(button_transform, "set_localScale", 1, 1, 1);
    }
    if (look == 1) {
        const float s = 1.06f + 0.06f * std::sin(clock * 6.0f);
        set_vector(button_transform, "set_localScale", s, s, 1);
    }
    std::string text = " ";
    if (look == 0) text = std::to_string(charge.progress) + "/" + std::to_string(charge.need);
    if (look == 1 && armed) text = "...";
    if (look == 2) text = std::to_string(static_cast<int>(std::ceil(charge.active_left))) + "s";
    if (text != shown_count) { shown_count = text; set_text(count_label, text, 24); }
}

inline float random01() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }

inline Sprite* spawn(float x, float y, float vx, float vy, float rotation, float spin, float life) {
    for (auto& s : sprites) {
        if (s.on) continue;
        s.on = true;
        s.x = x; s.y = y; s.vx = vx; s.vy = vy; s.rotation = rotation; s.spin = spin; s.life = life;
        s.phase = 0;
        set_vector(s.transform, "set_localPosition", x, y, 0);
        set_vector(s.transform, "set_localEulerAngles", 0, 0, rotation);
        set_active(s.go, true);
        return &s;
    }
    return nullptr;
}

inline void hide_sprites() {
    for (auto& s : sprites) if (s.on) { s.on = false; set_active(s.go, false); }
}

// Blades in a tilted orbit (larger and brighter in front of the hero), opening from the hero,
// diving on the enemy they cut and flying away at the end. vx, vy, phase: target and dive time.
inline void move_cyclone(float delta) {
    cyclone_time += delta;
    const float open = std::min(1.0f, cyclone_time / 0.35f);
    const float leaving = std::max(0.0f, 1.0f - charge.active_left / 0.4f);
    const float radius = (1.0f - (1.0f - open) * (1.0f - open)) * (1.0f + 1.6f * leaving);
    const float alpha = open * (1.0f - leaving);
    const float cx = hero_x, cy = hero_y + 42.0f;
    for (int n = 0; n < kBlades; ++n) {
        Sprite& blade = sprites[n * 3];
        blade.phase = std::max(0.0f, blade.phase - delta);
        const float dive = blade.phase > 0 ? std::sin(3.1416f * (1.0f - blade.phase / 0.32f)) : 0.0f;
        for (int k = 0; k < 3; ++k) {
            Sprite& s = sprites[n * 3 + k];
            if (!s.on) continue;
            const float a = -(cyclone_time - 0.045f * static_cast<float>(k)) * 6.4f + static_cast<float>(n) * 6.2832f / kBlades;
            const float front = 0.5f - 0.5f * std::sin(a);  // 0 behind the hero, 1 in front
            const float reach = dive * (1.0f - 0.18f * static_cast<float>(k));
            const float x = cx + 205.0f * radius * std::cos(a), y = cy + 82.0f * radius * std::sin(a);
            const float size = (0.62f + 0.5f * front) * (1.0f - 0.12f * static_cast<float>(k)) * (1.0f - 0.25f * dive);
            const float shade = 0.72f + 0.28f * front;
            set_vector(s.transform, "set_localPosition", x + (blade.vx - x) * reach, y + (blade.vy - y) * reach, 0);
            set_vector(s.transform, "set_localScale", size, size, 1);
            set_vector(s.transform, "set_localEulerAngles", 0, 0, cyclone_time * 1500.0f + static_cast<float>(n * 70));
            set_color(s.widget, shade, shade, 1, alpha * (k == 0 ? 1.0f : k == 1 ? 0.38f : 0.16f));
        }
    }
    const float beat = 0.94f + 0.06f * std::sin(cyclone_time * 11.0f);
    const float flip = std::fmod(cyclone_time, 0.24f) < 0.12f ? 1.0f : -1.0f;  // the streaks run around the hero
    set_vector(ring_transform, "set_localPosition", cx, cy - 6.0f, 0);
    set_vector(ring_transform, "set_localScale", flip * beat * radius, beat * radius, 1);
    set_color(ring_widget, 1, 1, 1, 0.62f * alpha);
}

inline void move_sprites(float delta) {
    if (charge.index >= 0 && def().weapon == 1001) {
        if (charge.active_left > 0) move_cyclone(delta);
        return;
    }
    int n = 0;
    for (auto& s : sprites) {
        ++n;
        if (!s.on) continue;
        s.life -= delta;
        if (s.life <= 0) { s.on = false; set_active(s.go, false); continue; }
        s.rotation += s.spin * delta;
        if (charge.active_left > 0 && def().weapon == 1006) {   // fly around, dive on the target
            s.phase -= delta;
            float tx = hero_x + 260.0f * std::cos(clock * 1.7f + static_cast<float>(n) * 0.9f);
            float ty = hero_y + 260.0f * std::sin(clock * 2.3f + static_cast<float>(n) * 1.3f);
            if (s.phase > 0) { tx = s.vx; ty = s.vy; }
            const float k = std::min(1.0f, delta * (s.phase > 0 ? 14.0f : 5.0f));
            s.x += (tx - s.x) * k;
            s.y += (ty - s.y) * k;
        } else {
            s.x += s.vx * delta;
            s.y += s.vy * delta;
        }
        set_vector(s.transform, "set_localPosition", s.x, s.y, 0);
        if (s.spin != 0) set_vector(s.transform, "set_localEulerAngles", 0, 0, s.rotation);
    }
}

// ---- The eight specials ----
inline bool on_screen(const Enemy& e) { return e.visible; }

inline void tint(float r, float g, float b, float a) { set_color(tint_widget, r, g, b, a); }

inline void start_special() {
    backup_ui::Ui ui;
    run_attack = hero_attack(ui);
    pulse_left = 0;
    clear_left = 0;
    spawn_left = 0;
    pulses = 0;
    banner_left = 1.6f;
    set_text(banner_label, current_game_language() == 8 ? def().pt : def().en, 50);
    LOGI("Primordial special weapon=%d attack=%d enemies=%zu", def().weapon, run_attack, enemies.size());
    hide_sprites();
    int hits = 0;
    switch (def().weapon) {
        case 1001:
            cyclone_time = 0;
            for (int i = 0; i < kSpriteCount; ++i) spawn(hero_x, hero_y, 0, 0, 0, 0, def().seconds);
            set_active(ring_go, true);
            break;
        case 1002: tint(0.45f, 0.8f, 1.0f, 0.28f); break;
        case 1003: tint(1.0f, 0.35f, 0.05f, 0.16f); break;
        case 1004:
            tint(0.15f, 0.1f, 0.4f, 0.35f);
            for (const auto& e : enemies) if (on_screen(e) && !e.boss) { add_buff(ui, e, 2000); freeze(ui, e, 2.0f); }
            break;
        case 1005:
            tint(0.1f, 0.8f, 0.45f, 0.25f);
            spawn(0, -ui_height, 0, ui_height / 0.55f, 0, 0, 0.6f);
            for (const auto& e : enemies) if (on_screen(e)) { ++hits; add_buff(ui, e, 200801); strike(ui, e, 800); }
            clear_bullets(ui);
            heal(ui, std::min(30, hits * 3));
            break;
        case 1006:
            tint(0.08f, 0.0f, 0.16f, 0.5f);
            for (int i = 0; i < 12; ++i) spawn(hero_x, hero_y, 0, 0, 0, 0, def().seconds);
            break;
        case 1007: tint(0.7f, 0.9f, 1.0f, 0.2f); break;
        case 1008:
            tint(0.75f, 0.05f, 0.02f, 0.5f);
            // Every living loaded enemy, on screen or not, except the boss.
            for (const auto& e : enemies) if (!e.boss) { add_buff(ui, e, 1000); damage(ui, e, e.hp * 2 + 1); }
            break;
        default: break;
    }
}

inline void pulse(backup_ui::Ui& ui) {
    ++pulses;
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    for (const auto& e : enemies) LOGI("Primordial QA pulse=%d enemy=%d hp=%lld/%lld boss=%d seen=%d xy=%.0f,%.0f", pulses, e.id,
        static_cast<long long>(e.hp), static_cast<long long>(e.max_hp), e.boss, e.visible, e.x, e.y);
#endif
    std::vector<const Enemy*> seen;
    for (const auto& e : enemies) if (on_screen(e)) seen.push_back(&e);
    switch (def().weapon) {
        case 1001: {  // the five closest enemies: 300% per second
            std::sort(seen.begin(), seen.end(), [](const Enemy* a, const Enemy* b) {
                return std::hypot(a->x - hero_x, a->y - hero_y) < std::hypot(b->x - hero_x, b->y - hero_y);
            });
            if (seen.size() > 5) seen.resize(5);
            for (size_t i = 0; i < seen.size(); ++i) {
                Sprite& blade = sprites[i * 3];
                blade.vx = seen[i]->x;
                blade.vy = seen[i]->y;
                blade.phase = 0.32f;
                add_buff(ui, *seen[i], 10001, 2);
                strike(ui, *seen[i], 150);
            }
            pulse_left = 0.5f;
            break;
        }
        case 1002:  // keeps arriving enemies frozen too
            for (const Enemy* e : seen) if (!e->boss) { add_buff(ui, *e, 3002); freeze(ui, *e, charge.active_left); }
            pulse_left = 0.5f;
            break;
        case 1003:  // 8 pulses of 375% = 3000% on each enemy
            if (pulses <= 8) for (const Enemy* e : seen) { add_buff(ui, *e, 1000); strike(ui, *e, 375); }
            pulse_left = 0.5f;
            break;
        case 1004: {  // ten bolts on the enemy with the most life
            const Enemy* best = nullptr;
            for (const Enemy* e : seen) if (!best || e->hp > best->hp) best = e;
            if (best && pulses <= 10) {
                spawn(best->x, best->y + 250, 0, 0, 0, 0, 0.16f);
                strike(ui, *best, 250);
            }
            pulse_left = 0.18f;
            break;
        }
        case 1006:  // 24 bites of 150%
            if (!seen.empty() && pulses <= 24) {
                const Enemy& e = *seen[static_cast<size_t>(std::rand()) % seen.size()];
                Sprite& bat = sprites[pulses % 12];
                if (bat.on) { bat.vx = e.x; bat.vy = e.y; bat.phase = 0.3f; }
                add_buff(ui, e, 200801);
                strike(ui, e, 150);
            }
            pulse_left = 0.33f;
            break;
        default: pulse_left = 0.5f; break;
    }
}

inline void particles(float delta) {
    spawn_left -= delta;
    if (spawn_left > 0) return;
    spawn_left = 0.09f;
    const float x = random01() * 680.0f - 340.0f;
    switch (def().weapon) {
        case 1002: spawn(x, 40, 30, -650, random01() * 360, 120, ui_height / 600.0f); break;
        case 1003: spawn(x, 60, 0, -1300, 0, 0, ui_height / 1250.0f); break;
        case 1007: {
            const float vx = random01() * 700.0f - 350.0f;
            spawn(hero_x, hero_y + 60, vx, 1100, -vx * 0.045f, 0, 0.8f);
            break;
        }
        case 1008: spawn(x, -ui_height * random01(), 0, 500, random01() * 360, 200, 0.9f); break;
        default: break;
    }
}

// ---- Hooks ----
inline void on_enter_fight(int32_t region_id) {
    const std::string saved_error = last_error;
    charge = kinja::PrimordialCharge{};
    enemies.clear();
    special_hits.clear();
    drop(hero_handle);
    if (root_handle) set_active(root_handle, false);  // the panel may be reused with another weapon
    release_ui();
    ui_failed = false;
    armed = false;
    bullet_failures = 0;
    sample_left = banner_left = 0;
    hero_x = 0;
    hero_y = -580;
    uint32_t mask = 0;
    if (!load_mask(mask)) LOGE("Primordial at EnterFight: %s", last_error.c_str());
    if (mask && region_id > 1)
        for (const auto& w : saved_weapons(load_seed("seed_equipment.json")))
            if (w.worn && kinja::primordial_active(mask, w.id, w.quality)) charge.start(kinja::primordial_index(w.id), kNeedDivisor);
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    next_weapon = next_stage = false;
    if (charge.index < 0) charge.start(0);
#endif
    LOGI("Primordial run region=%d mask=%u weapon=%d", region_id, mask, charge.index < 0 ? 0 : def().weapon);
    last_error = saved_error;
}

inline bool on_click(Obj go) {
    if (!go || charge.index < 0) return false;
    backup_ui::Ui ui;
    Obj name = ui.call(find_method(find_class("UnityEngine", "Object"), "get_name", {}), go, nullptr, "Primordial clicked object");
    if (!name) return false;
    std::string text;
    const uint16_t* chars = api.string_chars(name);
    for (int i = 0; i < api.string_length(name); ++i) if (chars[i] < 128) text += static_cast<char>(chars[i]);
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    if (text == kNextName) { next_weapon = true; return true; }
    if (text == kStageName) { next_stage = true; return true; }
#endif
    if (text != kButtonName) return false;
    // Tapped with nobody on screen, the special waits instead of being wasted.
    if (charge.ready) armed = true;
    return true;
}

inline void update(Obj panel, float delta) {
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    if (next_weapon) {
        next_weapon = false;
        const int32_t index = (charge.index + 1) % kinja::kPrimordialCount;
        charge = kinja::PrimordialCharge{};
        charge.start(index);
        armed = false;
        banner_left = 0;
        release_ui();  // the HUD is built again below, with the art of the new weapon
    }
    if (charge.active_left <= 0) charge.ready = true;
    if (next_stage) {
        next_stage = false;
        backup_ui::Ui ui;
        sample(ui);
        arena_kill = true;
        for (const auto& e : enemies) if (on_screen(e)) damage(ui, e, e.hp * 2 + 1);
        arena_kill = false;
    }
#endif
    if (!root_handle) {
        backup_ui::Ui ui;
        run_attack = hero_attack(ui);
        if (!create_ui(ui, panel)) {
            ui_failed = true;
            if (Obj holder = target(root_handle)) ui.active(ui.keep(holder), false);
            LOGE("Primordial HUD: %s", last_error.c_str());
            return;
        }
    }
    clock += delta;
    if (charge.active_left > 0 && def().seconds >= 4) {  // the blades and bats follow the hero every frame
        backup_ui::Ui ui;
        Klass cam = find_class("UnityEngine", "Camera");
        sample_hero(ui, ui.call(find_method(cam, "get_main", {}), nullptr, nullptr, "Primordial main camera"),
                    find_method(cam, "WorldToViewportPoint", {"UnityEngine.Vector3"}));
    }
    if ((sample_left -= delta) <= 0) {
        sample_left = 0.2f;
        backup_ui::Ui ui;
        sample(ui);
    }
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    if (charge.ready) armed = true;  // QA: fires by itself
    static float boss_log = 0;
    if ((boss_log -= delta) <= 0)
        for (const auto& e : enemies) if (e.boss) {
            boss_log = 0.5f;
            LOGI("Primordial QA boss=%d hp=%lld/%lld seen=%d progress=%d active=%.1f", e.id, static_cast<long long>(e.hp),
                 static_cast<long long>(e.max_hp), e.visible, charge.progress, charge.active_left);
        }
#endif
    if (armed && std::any_of(enemies.begin(), enemies.end(), on_screen)) {
        backup_ui::Ui ui;
        sample(ui);  // the last enemy may have died since the previous sample
        if (std::any_of(enemies.begin(), enemies.end(), on_screen)) {
            armed = false;
            if (kinja::charge_use(charge)) start_special();
        }
    }
    const bool was_active = charge.active_left > 0;
    kinja::charge_tick(charge, delta, std::any_of(enemies.begin(), enemies.end(), on_screen));
    if (charge.active_left > 0) {
        pulse_left -= delta;
        clear_left -= delta;
        if (pulse_left <= 0) { backup_ui::Ui ui; pulse(ui); }
        if (clear_left <= 0 && def().weapon == 1001) { clear_left = 0.25f; backup_ui::Ui ui; clear_bullets(ui); }
        particles(delta);
    } else if (was_active) {
        tint(1, 1, 1, 0);
        if (def().weapon == 1001 || def().weapon == 1006) hide_sprites();
        if (def().weapon == 1001) set_active(ring_go, false);
    }
    move_sprites(delta);
    if (banner_left > 0 && (banner_left -= delta) <= 0) set_text(banner_label, " ", 50);
    draw_button();
}

inline void do_update_hook(Obj self, float delta, Method method) {
    original_do_update(self, delta, method);
    if (charge.index < 0 || ui_failed || pause_rt::page_open || death_rt::is_open()) return;
    const std::string saved_error = last_error;
    quiet_invokes = true;
    // Same clock as the original combo: stops with the game.
    static Method time_m = find_method(find_class("UnityEngine", "Time"), "get_deltaTime", {});
    Obj boxed = nullptr;
    float scaled = 0;
    if (time_m && invoke(time_m, nullptr, nullptr, "Primordial Time.deltaTime", &boxed) && unbox(boxed, scaled) &&
        scaled > 0 && scaled < 0.5f) update(self, scaled);
    quiet_invokes = false;
    last_error = saved_error;
}

inline void install(uintptr_t base) {
    const std::array<uint8_t,16> update_bytes = {
        0xff,0x03,0x06,0xd1, 0xeb,0x2b,0x10,0x6d, 0xe9,0x23,0x11,0x6d, 0xfc,0x6f,0x12,0xa9
    };
    if (void* t = make_entry_trampoline(base, 0x27b74dc, update_bytes)) {
        original_do_update = reinterpret_cast<DoUpdateOriginal>(t);
        if (!patch_entry(base, 0x27b74dc, update_bytes, "UIFightPanel.DoUpdate", reinterpret_cast<uintptr_t>(&do_update_hook)))
            LOGE("Primordial DoUpdate hook: %s", last_error.c_str());
    } else LOGE("Could not allocate UIFightPanel.DoUpdate trampoline");
    const std::array<uint8_t,16> tips_bytes = {
        0xff,0xc3,0x03,0xd1, 0xe8,0x43,0x00,0xfd, 0xfc,0x6f,0x09,0xa9, 0xfa,0x67,0x0a,0xa9
    };
    if (void* t = make_entry_trampoline(base, 0x15b1c34, tips_bytes)) {
        original_update_tips = reinterpret_cast<void (*)(Obj, Method)>(t);
        if (!patch_entry(base, 0x15b1c34, tips_bytes, "UIEquipTips.UpdateTips", reinterpret_cast<uintptr_t>(&update_tips_hook)))
            LOGE("Primordial forge button hook: %s", last_error.c_str());
    } else LOGE("Could not allocate UIEquipTips.UpdateTips trampoline");
    const auto hook = [&](uintptr_t rva, const std::array<uint8_t,16>& bytes, const char* name, auto& original, auto handler) {
        void* t = make_entry_trampoline(base, rva, bytes);
        if (!t) { LOGE("Could not allocate %s trampoline", name); return; }
        original = reinterpret_cast<std::remove_reference_t<decltype(original)>>(t);
        if (!patch_entry(base, rva, bytes, name, reinterpret_cast<uintptr_t>(handler))) LOGE("%s hook: %s", name, last_error.c_str());
    };
    hook(0x15b0a58, {0xf6,0x57,0xbd,0xa9, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91},
         "UIEquipTips.OnClickCompound", original_click_compound, &click_compound_hook);
    hook(0x12f6b08, {0xf5,0x0f,0x1d,0xf8, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91},
         "UICompoundEquipTips.OnClickOneKeyDetail", original_guide_click, &guide_click_hook);
    hook(0x2c309a8, {0xea,0x0f,0x1a,0xfc, 0xe9,0xa3,0x00,0x6d, 0xf9,0x0f,0x00,0xf9, 0xf8,0x5f,0x02,0xa9},
         "EquipItem.PrepareEffect", original_prepare_effect, &prepare_effect_hook);
    hook(0x2c2b2e8, {0xea,0x0f,0x1a,0xfc, 0xe9,0xa3,0x00,0x6d, 0xf9,0x0f,0x00,0xf9, 0xf8,0x5f,0x02,0xa9},
         "EquipCollectItem.PrepareEffect", original_collect_effect, &collect_effect_hook);
    hook(0x12f6e78, {0xff,0xc3,0x03,0xd1, 0xfc,0x6f,0x09,0xa9, 0xfa,0x67,0x0a,0xa9, 0xf8,0x5f,0x0b,0xa9},
         "UICompoundEquipTips.RefreshGridData", original_refresh_grid, &refresh_grid_hook);
    hook(0x12f7390, {0xff,0x83,0x03,0xd1, 0xee,0x2b,0x00,0xfd, 0xed,0xb3,0x05,0x6d, 0xeb,0xab,0x06,0x6d},
         "UICompoundEquipTips.OnUpdateItem", original_fusion_item, &fusion_item_hook);
    hook(0x12f9c18, {0xff,0x83,0x02,0xd1, 0xf7,0x33,0x00,0xf9, 0xf6,0x57,0x07,0xa9, 0xf4,0x4f,0x08,0xa9},
         "UICompoundEquipTips.OnClickCompoundEquipItem", original_fusion_click, &fusion_click_hook);
}

}  // namespace primordial
