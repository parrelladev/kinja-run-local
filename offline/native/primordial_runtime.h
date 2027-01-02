#pragma once
// Runtime of the Primordial tier (primordial.h): upgrade in the original fusion
// screen (a red +4 weapon opens the HTML forge), frame of awakened weapons), charge during a run of any mode, weapon icon and the eight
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
           ",\"need\":" + std::to_string(def.need) + ",\"copies\":" + std::to_string(copies_for(all, *root).size()) + ",\"cost\":" + std::to_string(kCopies) +
           ",\"owned\":" + ((mask & (1u << i)) ? "true" : "false") + ",\"forged\":" + (forged ? "true" : "false") +
           ",\"failed\":" + (failed ? "true" : "false") + "}";
}

std::vector<SavedWeapon> forged_copies;  // consumed by the last fusion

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
    forged_copies.assign(copies.begin(), copies.begin() + kCopies);
    LOGI("Primordial forge committed weapon=%lld copies=%d mask=%u->%u", static_cast<long long>(root->id), kCopies, mask, mask | bit);
    return true;
}

// The save is already committed: EquipManager.OnGetCompoundEquip, called with the same response of
// a common fusion, opens UICompoundEquipResult with the original animation, sounds and reward.
// That screen has places for three materials, the whole cost of the recipe.
int64_t celebrated_uid = 0;  // read by show_equip_hook, which may run after the screen loads
inline bool play_fusion() {
    Roots roots;
    Klass json_class = find_class("Newtonsoft.Json", "JsonConvert");
    Klass response_class = find_class("ET", "G2C_CompoundEquip"), manager_class = find_class("", "EquipManager");
    Method deserialize = json_class ? find_method(json_class, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Method on_compound = manager_class ? find_method(manager_class, "OnGetCompoundEquip", {"ET.G2C_CompoundEquip"}) : nullptr;
    Obj manager = manager_class ? singleton(manager_class, roots) : nullptr;
    if (!response_class || !deserialize || !on_compound || !manager) return fail("Original fusion screen is unavailable");
    std::string costs;
    for (size_t i = 0; i < forged_copies.size() && i < 3; ++i)
        costs += (i ? ",{\"EquipId\":" : "{\"EquipId\":") + std::to_string(forged_copies[i].id) + ",\"EquipLevel\":" +
                 std::to_string(forged_copies[i].level) + ",\"EquipQuality\":" + std::to_string(forged_copies[i].quality) + "}";
    const std::string json = "{\"RpcId\":0,\"Error\":0,\"Message\":\"offline\",\"EquipUid\":" + std::to_string(forge_uid) +
                             ",\"CostEquips\":[" + costs + "]}";
    Obj text = roots.retain(api.string_new(json.c_str()));
    Obj type = roots.retain(api.type_get_object(api.class_get_type(response_class)));
    void* args[] = {text, type};
    Obj response = nullptr;
    if (!text || !type || !invoke(deserialize, nullptr, args, "Primordial fusion response", &response) || !response) return false;
    roots.retain(response);
    void* callback_args[] = {response};
    celebrated_uid = forge_uid;
    if (invoke(on_compound, manager, callback_args, "EquipManager.OnGetCompoundEquip Primordial")) return true;
    celebrated_uid = 0;
    return false;
}

inline std::string handle_action(int32_t action) {
    if (action != 801) return "";
    const std::string saved_error = last_error;
    const bool ok = forge();
    if (!ok) LOGE("Primordial forge: %s", last_error.c_str());
    if (ok) {
        if (play_fusion()) {
            challenges_rt::close_overlay_jni(true);
            last_error = saved_error;
            return "";
        }
        LOGE("Primordial fusion animation: %s", last_error.c_str());  // the window shows the result instead
    }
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
constexpr const char* kPlaqueName = "OfflinePrimordial.Plaque";
void (*original_click_compound)(Obj, Obj, Method) = nullptr;
void (*original_guide_click)(Obj, Obj, Method) = nullptr;
uint32_t info_tex = 0;
uint32_t plaque_tex = 0;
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
// game's purple one, which matches the crystal frame. Every UpdateItem sets both again.
inline void swap_background(backup_ui::Ui& ui, Obj item) {
    void* args[] = {ui.string("offline_none")};
    ui.run(find_method(api.object_get_class(item), "SetItemBg", {"System.String"}), item, args, "Primordial original background");
    Klass sprite_cls = find_class("", "UISprite");
    Obj badge = named_go(ui, item, "imgQualityPart");
    Obj sprite = badge && sprite_cls ? ui.comp(badge, sprite_cls) : nullptr;
    void* badge_args[] = {ui.string("quality_part4")};
    if (sprite) ui.run(find_method(sprite_cls, "set_spriteName", {"System.String"}), sprite, badge_args, "Primordial purple badge");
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

// The golden wings and the light that runs over a piece are one effect of the game (UI_special1,
// UI_special_clip1), which PrepareEffect picks for EquipCfg.special == 1. A common weapon that became
// Primordial shows it too: the row says "divine" only while the original runs. The row is shared by
// the whole game (chests, sorting), so it must always get its own value back.
class DivineLook {
public:
    explicit DivineLook(Obj item) {
        int32_t quality = 0, special = 0;
        const int32_t id = item ? item_weapon(item, quality) : 0;
        if (!kinja::primordial_active(shown_mask(), id, quality)) return;
        Obj cfg = object_field(item, "_cfg");
        if (!int_field(cfg, "special", special) || special != 0) return;
        cfg_ = roots_.retain(cfg);
        write(1);
    }
    ~DivineLook() { if (cfg_) write(0); }
    DivineLook(const DivineLook&) = delete;
    DivineLook& operator=(const DivineLook&) = delete;

private:
    void write(int32_t value) {
        api.field_set_value(cfg_, api.class_get_field_from_name(api.object_get_class(cfg_), "special"), &value);
    }
    Roots roots_;
    Obj cfg_ = nullptr;
};

inline void prepare_effect_hook(Obj self, bool clip, Method method) {
    {
        DivineLook look(self);
        original_prepare_effect(self, clip, method);
    }
    last_item = self;
    after_item_drawn(self);
}
inline void collect_effect_hook(Obj self, Method method) {
    {
        DivineLook look(self);
        original_collect_effect(self, method);
    }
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
        needs += (needs.empty() ? "" : ",") + std::to_string(def.need);
    const std::string json = "{\"view\":\"guide\",\"lang\":" + std::to_string(current_game_language()) +
                             ",\"needs\":[" + needs + "]}";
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
                             ",\"weapon\":" + std::to_string(id) + ",\"need\":" + std::to_string(def.need) + "}";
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

inline const kinja::PrimordialText& game_text() { return kinja::kPrimordialText[current_game_language()]; }

// width: letters that fit in a line. Arabic is drawn already reversed, so the label cannot break its lines.
inline std::string skill_text(int32_t index, size_t width) {
    const auto& def = kinja::kPrimordial[index];
    const auto& t = game_text();
    std::string charge = t.fill;
    charge.replace(charge.find("{0}"), 3, std::to_string(def.need));
    std::string text = std::string(t.head) + t.fx[index] + t.load + charge;
    if (current_game_language() != 14) return text;
    size_t letters = 0, space = std::string::npos;
    for (size_t i = 0; i < text.size(); ++i) {
        if ((static_cast<uint8_t>(text[i]) & 0xc0) != 0x80) ++letters;
        if (text[i] == ' ') space = i;
        if (letters > width && space != std::string::npos) {
            text[space] = '\n';
            letters = 0;
            for (size_t k = space + 1; k <= i; ++k) letters += (static_cast<uint8_t>(text[k]) & 0xc0) != 0x80;
            space = std::string::npos;
        }
    }
    return text;
}

// Fifth row of the magic attributes: a copy of a row of the original list, filled by the original
// EquipPropertyItem.UpdateItem, below the last visible one. Like the other rows, a weapon that has
// not reached the level shows it in gray with a lock. index < 0 (not a weapon) hides it.
inline void draw_skill(backup_ui::Ui& ui, Obj tips, int32_t index, bool awake) {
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
    uint8_t unlocked = awake ? 1 : 0;
    const std::string text = skill_text(index, 38);
    void* args[] = {ui.display_string(text.c_str()), &quality, &unlocked};
    if (!item || !ui.position(row, 0, y) ||
        !ui.call(find_method(item_class, "UpdateItem", {"System.String", "System.Int32", "System.Boolean"}), item, args, "Primordial skill row")) {
        LOGE("Primordial skill row: %s", last_error.c_str());
        return;
    }
    // The tier square is a tinted white sprite: pearl behind, crystal blue in front.
    const auto square = [&](const char* name, int width, int height, int order, backup_ui::Color tint) {
        Obj t = ui.find(ui.trans(row), name);
        Obj go = t ? ui.go(t) : nullptr;
        Obj w = go && ui.active(go, true) ? ui.comp(go, ui.widget) : nullptr;
        return w && ui.dimensions(w, width, height) && ui.depth(w, order) && ui.color(w, tint);
    };
    if (!square("imgIcon6", 32, 33, 5, {0.94f, 0.88f, 1, 1}) || !square("imgIcon5", 25, 26, 6, {0.5f, 0.6f, 0.98f, 1}))
        LOGE("Primordial skill icon: %s", last_error.c_str());
    Obj list = parent_of(ui, ui.go(parent_of(ui, ui.go(grid))));
    Klass scroll = find_class("", "UIScrollView");
    if (Obj view = list ? ui.comp(ui.go(list), scroll) : nullptr)
        ui.run(find_method(scroll, "InvalidateBounds", {}), view, nullptr, "Primordial attribute list bounds");
}

// The game paints the name of a piece in the colour of its level, with an NGUI code at the start of
// the text ("[ff0000]Name"). Only the code changes, so the translated (and, in Arabic, already
// shaped) name stays as the original wrote it. Every original call writes the text again.
constexpr const char* kNameColor = "[d9c8ff]";  // lilac of the crystal
inline void paint_name(backup_ui::Ui& ui, Obj window) {
    Obj go = named_go(ui, window, "txtEquipName");
    Obj label = go ? ui.comp(go, ui.label) : nullptr;
    Obj text = label ? ui.call(find_method(ui.label, "get_text", {}), label, nullptr, "Primordial weapon name") : nullptr;
    const int32_t length = text ? api.string_length(text) : 0;
    const uint16_t* chars = length > 8 ? api.string_chars(text) : nullptr;
    if (!chars || chars[0] != '[' || chars[7] != ']') { LOGE("Primordial name colour: unexpected text"); return; }
    int32_t start = 8;
    void* cut[] = {&start};
    Klass string_cls = api.object_get_class(text);
    Obj name = ui.call(find_method(string_cls, "Substring", {"System.Int32"}), text, cut, "Primordial plain name");
    void* parts[] = {ui.string(kNameColor), name};
    Obj painted = name ? ui.call(find_method(string_cls, "Concat", {"System.String", "System.String"}), nullptr, parts, "Primordial painted name") : nullptr;
    void* args[] = {painted};
    if (!painted || !ui.run(find_method(ui.label, "set_text", {"System.String"}), label, args, "Primordial name colour"))
        LOGE("Primordial name colour: %s", last_error.c_str());
}

// Top of the details window. The crystal behind the level name is "quality<show_quality>", so a
// Primordial weapon had the red one of Mythic: its own takes that place. "specialToken" holds the
// golden ornaments of the divine pieces and the "Divine" tag; a common Primordial weapon gets it
// too. UpdateTips sets quality1..6 and specialToken again on every call.
inline void draw_header(backup_ui::Ui& ui, Obj tips, bool awake) {
    Obj cfg = object_field(tips, "_cfg");
    int32_t special = 0, shown = 0;
    const bool known = int_field(cfg, "special", special) && int_field(cfg, "show_quality", shown);
    if (awake && known && special == 0)
        if (Obj token = named_go(ui, tips, "specialToken")) ui.active(token, true);
    Obj original = named_go(ui, tips, ("quality" + std::to_string(known ? shown : 6)).c_str());
    Obj root = parent_of(ui, original);
    if (!root) { if (awake) LOGE("Primordial plaque: no original crystal"); return; }
    Obj old = ui.find(root, kPlaqueName);
    Obj plaque = old ? ui.go(old) : nullptr;
    if (!plaque && awake) {
        Klass uitex = find_class("", "UITexture");
        Method set_tex = uitex ? find_method(uitex, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
        Obj tex = pacts_rt::load_ui_texture("ui/prim_plaque.png", plaque_tex, ui.roots);
        // Place, size and depth of the original sprites (between the ornaments, 11, and the text, 100).
        if (set_tex && tex) plaque = pacts_rt::add_texture(ui, ui.go(root), kPlaqueName, uitex, set_tex, tex, 168, 48, 12, -3, 552);
        if (!plaque) { LOGE("Primordial plaque: %s", last_error.c_str()); return; }  // the red one stays
    }
    if (plaque) ui.active(plaque, awake);
    if (awake) ui.active(original, false);
}

// UIEquipTips.UpdateTips: every weapon lists its special and how to charge it, locked until awakened.
inline void draw_info(Obj tips) {
    int32_t quality = 0;
    const int32_t id = item_weapon(tips, quality);  // same field names as EquipItem
    const bool awake = kinja::primordial_active(shown_mask(), id, quality);
    backup_ui::Ui ui;
    draw_info_icon(ui, tips, awake);
    draw_header(ui, tips, awake);
    if (awake) paint_name(ui, tips);
    if (awake)
        if (Obj name = named_go(ui, tips, "txtEquipQuality")) ui.text(ui.comp(name, ui.label), game_text().tier, 24);
    draw_skill(ui, tips, kinja::primordial_index(id), awake);
}
inline void update_tips_hook(Obj self, Method method) {
    original_update_tips(self, method);
    if (!self) return;
    const std::string saved_error = last_error;
    draw_info(self);
    last_error = saved_error;
}

// UICompoundEquipResult.ShowEquip: the original fills the reward of a fusion. A Primordial one keeps
// level limit and attack, so the skill takes their place, in the block of the new attribute.
void (*original_show_equip)(Obj, Obj, Method) = nullptr;
inline void show_equip_hook(Obj self, Obj response, Method method) {
    original_show_equip(self, response, method);
    static bool changed = false;  // the game keeps the screen and reuses it in the next fusion
    int32_t uid = 0;
    const bool ours = celebrated_uid && response && int_field(response, "<EquipUid>k__BackingField", uid) && uid == celebrated_uid;
    celebrated_uid = 0;
    if (!self || (!ours && !changed)) return;
    changed = ours;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    for (const char* part : {"txtLastLv", "txtLastProperty"})  // rows of what changed
        if (Obj row = parent_of(ui, named_go(ui, self, part))) ui.active(ui.go(row), !ours);
    Obj block = named_go(ui, self, "buff");
    if (block) ui.position(block, 0, ours ? 40.0f : -217.0f);
    if (!ours) { last_error = saved_error; return; }
    paint_name(ui, self);
    if (Obj name = named_go(ui, self, "txtEquipQualityType")) ui.text(ui.comp(name, ui.label), game_text().tier, 24);
    int32_t quality = 0;
    Obj item = named_go(ui, self, "EquipItem");
    Obj piece = item ? ui.comp(item, find_class("", "EquipItem")) : nullptr;
    const int32_t index = piece ? kinja::primordial_index(item_weapon(piece, quality)) : -1;
    for (int32_t i = 1; i <= 6; ++i)
        if (Obj row = named_go(ui, self, ("buffQuality" + std::to_string(i)).c_str())) ui.active(row, i == 6);
    Obj label = named_go(ui, self, "txtBuffQ6");
    Obj text = label ? ui.comp(label, ui.label) : nullptr;
    if (index < 0 || !block || !text || !ui.active(block, true) ||
        !ui.dimensions(text, 600, 150) || !ui.position(label, 252, -50) || !ui.color(text, {1, 1, 1, 1}) ||
        !ui.text(text, skill_text(index, 42).c_str(), 30))
        LOGE("Primordial fusion reward: %s", last_error.c_str());
    last_error = saved_error;
}

// ---- Run state ----
struct Enemy { int32_t id = 0; int64_t hp = 0, max_hp = 0; bool boss = false, visible = false; float x = 0, y = 0; };

kinja::PrimordialCharge charge;
int32_t run_attack = 0;
int32_t run_weapon_level = 1;  // of the equipped Celestial weapon: scales the share of life
std::vector<Enemy> enemies;
std::unordered_set<int32_t> special_hits;   // enemies whose last hit came from the special
bool applying = false;                      // inside a special's own DeductEnemyHp
struct BossUses { int32_t last = 0, count = 0; };
std::unordered_map<int32_t, BossUses> boss_uses;  // specials that already hit each boss of this run
int32_t special_serial = 0;
float sample_left = 0, banner_left = 0, clock = 0;
UnityVector3 hero_world{};
float hero_x = 0, hero_y = -580;            // UI units: 720 wide, origin at the top centre
float ui_height = 1280;
bool ui_failed = false;
bool armed = false;                         // tapped: fires at the first enemy on screen
int bullet_failures = 0;
std::vector<int32_t> blizzard_hits;         // enemies just struck by the main attack during Endless Blizzard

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
double meter_main = 0, meter_other = 0;
float meter_time = 0;
std::unordered_map<int32_t, int> meter_hits;
std::unordered_map<int32_t, double> meter_special;  // share of life each enemy lost to the special, in %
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
    if (!arena_kill && !applying) {  // strength of the weapon in hand, in multiples of the attack
        (main_attack ? meter_main : meter_other) += static_cast<double>(damage) / std::max(run_attack, 1);
        if (main_attack) ++meter_hits[enemy_id];
    }
    if (!arena_kill && (!applying || def().weapon != 1008)) {  // only Ashes and FASE kill
        const std::string saved_error = last_error;
        arena_refill(enemy_id);
        last_error = saved_error;
        damage = std::min<int64_t>(damage, arena_hp() / 20);
    }
#endif
    if (applying) { special_hits.insert(enemy_id); return damage; }
    special_hits.erase(enemy_id);
    if (main_attack && charge.active_left > 0 && def().weapon == 1007 && blizzard_hits.size() < 8) blizzard_hits.push_back(enemy_id);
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
    boss_uses.erase(instance_id);  // the game may reuse the object, and its id, for the next boss
    if (charge.index < 0 || special_hits.erase(instance_id)) return;
    kinja::charge_kill(charge);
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
            viewport_to_ui(ui, camera, viewport, p, x, y, visible) && visible) { hero_x = x; hero_y = y; hero_world = p; }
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

inline void strike(backup_ui::Ui& ui, const Enemy& e, const kinja::PrimordialBlow& blow) {
    int32_t repeat = 0;
    if (e.boss) {  // counted once per special
        BossUses& uses = boss_uses[e.id];
        if (uses.last != special_serial) { uses.last = special_serial; ++uses.count; }
        repeat = uses.count - 1;
    }
    const int64_t amount = kinja::primordial_blow(blow, charge.index, run_attack, e.max_hp, e.boss, run_weapon_level, repeat);
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    meter_special[e.id] += static_cast<double>(amount) * 100 / static_cast<double>(std::max<int64_t>(e.max_hp, 1));
#endif
    damage(ui, e, amount);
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
}  // namespace primordial
#include "primordial_fx.h"
namespace primordial {

constexpr const char* kRootName = "OfflinePrimordial";
constexpr const char* kButtonName = "OfflinePrimordial.Special";
constexpr const char* kLabelTemplatePath = "Centent/DynamicPanel2/Top/txtWaveLevel/txtWaveLevelTips";
// Each mode has its own combat panel, and only UIFightPanel is hooked by its DoUpdate. Paths read
// from the 1.9.1 prefabs: the anchor sticks to the top edge and no animation moves it; the label
// is only a font to clone, so it has no children. x brings the holder back to the centre.
struct PanelHud { const char* panel; const char* anchor; float x; const char* label; const char* pause; };
constexpr PanelHud kPanels[] = {
    {"UIFightPanel", pacts_rt::kFightTopPath, 0, kLabelTemplatePath, nullptr},          // campaign, Daily Challenge, Grand Realm
    {"UIActivityFightPanel", pacts_rt::kFightTopPath, 0, kLabelTemplatePath, nullptr},  // Secret Realm
    {"UIActivity1FightPanel", "Content/Fighting/TopRight", -360, "Content/Fighting/TopLeft/imgTimeBg/txtTime (1)", nullptr},  // Fugu
    // Endless Boss: its pause button calls a closure, not a method of the panel.
    {"UIActivityBossFightPanel", "Content/Top", 0, "Content/Top/TopHP/sliderTop/txtHP", "Content/Top/btnClose"},
};
constexpr size_t kPanelCount = sizeof(kPanels) / sizeof(kPanels[0]);

inline const PanelHud* panel_hud(Obj panel) {
    static const std::array<Klass, kPanelCount> classes = [] {
        std::array<Klass, kPanelCount> found{};
        for (size_t i = 0; i < kPanelCount; ++i) found[i] = find_class("", kPanels[i].panel);
        return found;
    }();
    Klass cls = panel ? api.object_get_class(panel) : nullptr;
    for (size_t i = 0; i < kPanelCount; ++i) if (cls && classes[i] == cls) return &kPanels[i];
    return nullptr;
}
constexpr float kButtonX = 276.0f, kButtonY = -760.0f;
constexpr int kButtonSize = 100, kRingSize = 156, kStarSize = 50;
constexpr float kRingRadius = kRingSize * 110.0f / 260;  // middle of the bar in the drawing (make_primordial_ring.py)
uint32_t panel_handle = 0;  // panel that holds the HUD
uint32_t root_handle = 0, button_widget = 0, button_transform = 0, track_transform = 0, ring_widget = 0, ring_transform = 0, star_widget = 0, star_transform = 0, count_label = 0, banner_label = 0;
uint32_t icon_tex[kinja::kPrimordialCount]{}, sheet_tex = 0, white_tex = 0, track_tex = 0, ring_tex = 0, star_tex = 0;
std::string shown_count;
int shown_look = -1;
float shown_fill = -1;
bool shown_star = true;


inline void release_ui() {
    { backup_ui::Ui ui; fx_reset(ui); }
    for (auto& p : parts) { drop(p.go); drop(p.transform); drop(p.widget); p = Part{}; }
    for (uint32_t* h : {&panel_handle, &root_handle, &button_widget, &button_transform, &track_transform, &ring_widget, &ring_transform, &star_widget, &star_transform, &count_label, &banner_label, &tint_widget}) drop(*h);
    shown_count.clear();
    shown_look = -1;
    shown_fill = -1;
    shown_star = true;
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

inline Obj panel_part(backup_ui::Ui& ui, Obj panel, const char* path) {
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), panel, nullptr, "Primordial panel transform");
    return root ? ui.find(root, path) : nullptr;
}

// Fugu keeps its combat page off until the player picks the buffs.
inline bool page_is_on(backup_ui::Ui& ui, Obj panel, const PanelHud& hud) {
    Obj top_t = panel_part(ui, panel, hud.anchor);
    uint8_t on = 0;
    if (!top_t) return true;  // create_ui reports the missing part
    return unbox(ui.call(find_method(ui.game, "get_activeInHierarchy", {}), ui.go(top_t), nullptr, "Primordial combat page"), on) && on;
}

// Every tap goes through the pause callback of the panel, already hooked, which tells the buttons apart by name.
inline bool bind_tap(backup_ui::Ui& ui, Obj button, Obj panel, const PanelHud& hud) {
    if (!hud.pause) return ui.bind(button, panel, "OnClickPauseFight");
    Klass listener = find_class("", "UIEventListener");
    Method getter = listener ? find_method(listener, "get_onClick", {}) : nullptr;
    Method setter = listener ? method_by_count(listener, "set_onClick", 1) : nullptr;
    Method get = listener ? find_method(listener, "Get", {"UnityEngine.GameObject"}) : nullptr;
    Obj pause_t = panel_part(ui, panel, hud.pause);
    Obj source = pause_t && listener ? ui.comp(ui.go(pause_t), listener) : nullptr;
    Obj callback = source && getter ? ui.call(getter, source, nullptr, "Primordial pause callback") : nullptr;
    void* get_args[] = {button};
    Obj own = callback && get ? ui.call(get, nullptr, get_args, "Primordial button listener") : nullptr;
    void* set_args[] = {callback};
    return own && setter && ui.run(setter, own, set_args, "Primordial button callback");
}

inline bool create_ui(backup_ui::Ui& ui, Obj panel, const PanelHud& hud) {
    Obj top_t = panel_part(ui, panel, hud.anchor);
    Obj label_t = panel_part(ui, panel, hud.label);
    Klass uitex = find_class("", "UITexture");
    Method set_tex = uitex ? find_method(uitex, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
    const int i = charge.index;
    const std::string id = std::to_string(def().weapon);
    Obj icon = pacts_rt::load_ui_texture(("ui/prim_weapon_" + id + ".png").c_str(), icon_tex[i], ui.roots);
    Obj fx = pacts_rt::load_ui_texture("ui/prim_fx.png", sheet_tex, ui.roots);
    Obj white = pacts_rt::load_ui_texture("ui/prim_white.png", white_tex, ui.roots);
    Obj ring = pacts_rt::load_ui_texture("ui/prim_ring.png", ring_tex, ui.roots);
    Obj track_art = pacts_rt::load_ui_texture("ui/prim_ring_track.png", track_tex, ui.roots);
    Obj star_art = pacts_rt::load_ui_texture("ui/prim_ring_star.png", star_tex, ui.roots);
    if (!top_t || !label_t || !set_tex || !icon || !fx || !white || !ring || !track_art || !star_art) return fail("Primordial HUD parts are unavailable");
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
    if (!holder || !ui.position(holder, hud.x, 0)) return false;
    root_handle = hold(holder);
    panel_handle = hold(panel);
    Obj tint = pacts_rt::add_texture(ui, holder, "Tint", uitex, set_tex, white, 900, static_cast<int>(ui_height) + 200, 60, 0, -ui_height / 2);
    if (!tint) return false;
    tint_widget = hold(ui.comp(tint, uitex));
    set_color(tint_widget, 1, 1, 1, 0);
    for (int n = 0; n < kPartCount; ++n) {  // behind: ambience; in front: what happens to the enemies
        const std::string name = "Fx" + std::to_string(n);
        Obj go = pacts_rt::add_texture(ui, holder, name.c_str(), uitex, set_tex, fx, 64, 64, n < kBackParts ? 62 : 70, 0, 0);
        if (!go) return false;
        parts[n].go = hold(go);
        parts[n].transform = hold(ui.trans(go));
        parts[n].widget = hold(ui.comp(go, uitex));
        ui.active(go, false);
    }
    // The ring, drawn by the user: crystal track, prismatic bar up to the share already charged, star at its end.
    // The track takes the taps, so the whole ring is the button and not only the weapon inside it.
    Obj button = pacts_rt::add_texture(ui, holder, kButtonName, uitex, set_tex, track_art, kRingSize, kRingSize, 118, kButtonX, kButtonY);
    if (!button || !ui.collider(button) || !bind_tap(ui, button, panel, hud)) return false;
    Obj weapon = pacts_rt::add_texture(ui, holder, "Weapon", uitex, set_tex, icon, kButtonSize, kButtonSize, 120, kButtonX, kButtonY);
    Obj star = pacts_rt::add_texture(ui, holder, "Star", uitex, set_tex, star_art, kStarSize, kStarSize, 121, kButtonX, kButtonY + kRingRadius);
    Obj bar = pacts_rt::add_texture(ui, holder, "Ring", uitex, set_tex, ring, kRingSize, kRingSize, 119, kButtonX, kButtonY);
    Obj bar_widget = bar ? ui.comp(bar, uitex) : nullptr;
    int32_t filled = 3, around = 4;  // UIBasicSprite.Type.Filled, FillDirection.Radial360
    void* type_args[] = {&filled};
    void* direction_args[] = {&around};
    uint8_t clockwise = 1;
    void* invert_args[] = {&clockwise};
    if (!weapon || !star || !bar_widget || !ui.run(find_method(uitex, "set_type", {"UIBasicSprite.Type"}, true), bar_widget, type_args, "Primordial ring type") ||
        !ui.run(find_method(uitex, "set_fillDirection", {"UIBasicSprite.FillDirection"}, true), bar_widget, direction_args, "Primordial ring direction") ||
        !ui.run(find_method(uitex, "set_invert", {"System.Boolean"}, true), bar_widget, invert_args, "Primordial ring turn"))
        return false;
    track_transform = hold(ui.trans(button));
    star_widget = hold(ui.comp(star, uitex));
    star_transform = hold(ui.trans(star));
    ring_widget = hold(bar_widget);
    ring_transform = hold(ui.trans(bar));
    button_widget = hold(ui.comp(weapon, uitex));
    button_transform = hold(ui.trans(weapon));
    count_label = hold(add_text(ui, holder, ui.go(label_t), "Count", 24, 122, kButtonX, kButtonY - 88));
    banner_label = hold(add_text(ui, holder, ui.go(label_t), "Banner", 44, 124, 0, -560));
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    const auto arena_button = [&](const char* name, const char* text, float y) {
        Obj go = pacts_rt::add_texture(ui, holder, name, uitex, set_tex, white, 132, 60, 120, kButtonX, y);
        if (!go || !ui.collider(go) || !bind_tap(ui, go, panel, hud)) return false;
        ui.color(ui.comp(go, uitex), {0.1f, 0.1f, 0.2f, 0.85f});
        Obj label = add_text(ui, holder, ui.go(label_t), (std::string(name) + "Text").c_str(), 24, 122, kButtonX, y);
        return label && ui.text(label, text, 24);
    };
    if (!arena_button(kNextName, "TROCAR", kButtonY + 110) || !arena_button(kStageName, "FASE", kButtonY + 190)) return false;
#endif
    LOGI("Primordial HUD created panel=%s weapon=%d attack=%d", hud.panel, def().weapon, run_attack);
    return true;
}

inline void set_text(uint32_t label, const std::string& text, int size) {
    backup_ui::Ui ui;
    if (Obj lw = target(label)) ui.text(ui.keep(lw), text.c_str(), size);
}

// Short buzz of the game's own library, the one of its jumps. It does nothing where there is no motor.
inline void buzz() {
    static Method m = find_method(find_class("MoreMountains.NiceVibrations", "MMVibrationManager"), "Haptic",
                                  {"MoreMountains.NiceVibrations.HapticTypes"});
    int32_t medium = 5;
    void* args[] = {&medium};
    if (m) invoke(m, nullptr, args, "Primordial ready");
}

inline void set_fill(float share) {
    static Method m = find_method(find_class("", "UITexture"), "set_fillAmount", {"System.Single"}, true);
    // Steps of one degree are smooth enough, and NGUI rebuilds the panel at each change.
    const float shown = std::round(share * 360) / 360;
    Obj w = target(ring_widget);
    if (shown == shown_fill || !m || !w) return;
    float value = shown_fill = shown;
    void* args[] = {&value};
    invoke(m, w, args, "Primordial ring");
}

inline void draw_button() {
    // Dim while charging, normal colour when available (user request). The ring fills, and empties during the special.
    static const auto scale_ring = [](float s) { for (uint32_t t : {button_transform, track_transform, ring_transform}) set_vector(t, "set_localScale", s, s, 1); };
    const int look = charge.active_left > 0 ? 2 : charge.ready ? 1 : 0;
    if (look != shown_look) {
        if (look == 1) buzz();
        shown_look = look;
        if (look == 1) set_color(button_widget, 1, 1, 1, 1);
        else set_color(button_widget, 0.42f, 0.42f, 0.46f, 0.6f);
        if (look != 1) scale_ring(1);
    }
    float size = 1;
    if (look == 1) {
        size = 1 + 0.05f + 0.05f * std::sin(clock * 6.0f);
        scale_ring(size);
    }
    const float whole = def().seconds;
    const float share = look == 2 ? (whole > 0 ? charge.active_left / whole : 0) : charge.share();
    set_fill(share);
    // The star sits at the end of the bar and twinkles; ready, it runs around the full ring.
    const float turn = (look == 1 ? std::fmod(clock / 1.6f, 1.0f) : share) * 2 * 3.14159265f, radius = kRingRadius * size;
    const float twinkle = 0.5f - 0.5f * std::cos(clock * 2 * 3.14159265f / 1.8f), s = 1 + 0.18f * twinkle;
    set_vector(star_transform, "set_localPosition", kButtonX + radius * std::sin(turn), kButtonY + radius * std::cos(turn), 0);
    set_vector(star_transform, "set_localScale", s, s, 1);
    set_vector(star_transform, "set_localEulerAngles", 0, 0, -12 * twinkle);
    const bool star_on = share > 0.005f;
    if (star_on != shown_star) { shown_star = star_on; set_color(star_widget, 1, 1, 1, star_on ? 1 : 0); }
    std::string text = " ";
    if (look == 1 && armed) text = "...";
    if (look == 2) text = std::to_string(static_cast<int>(std::ceil(charge.active_left))) + "s";
    if (text != shown_count) { shown_count = text; set_text(count_label, text, 24); }
}

// ---- The eight specials ----
inline bool on_screen(const Enemy& e) { return e.visible; }

inline void start_special() {
    backup_ui::Ui ui;
    run_attack = hero_attack(ui);
    ++special_serial;
    fx_reset(ui);
    banner_left = 1.6f;
    set_text(banner_label, game_text().names[charge.index], 44);
    LOGI("Primordial special weapon=%d level=%d attack=%d enemies=%zu", def().weapon, run_weapon_level, run_attack, enemies.size());
    start_fx(ui);
}

// ---- Hooks ----
inline void begin_run(const char* kind, int32_t id, bool allowed) {
    const std::string saved_error = last_error;
    charge = kinja::PrimordialCharge{};
    enemies.clear();
    special_hits.clear();
    boss_uses.clear();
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
    if (mask && allowed)
        for (const auto& w : saved_weapons(load_seed("seed_equipment.json")))
            if (w.worn && kinja::primordial_active(mask, w.id, w.quality)) {
                charge.start(kinja::primordial_index(w.id), kNeedDivisor);
                run_weapon_level = static_cast<int32_t>(w.level);
            }
#if KINJA_OFFLINE_PRIMORDIAL_ARENA
    next_weapon = next_stage = false;
    if (charge.index < 0) charge.start(0);
#endif
    LOGI("Primordial run %s=%d mask=%u weapon=%d", kind, id, mask, charge.index < 0 ? 0 : def().weapon);
    last_error = saved_error;
}
// Every accepted entry goes through one of these two: a run never inherits the charge of another.
inline void on_enter_fight(int32_t region_id) { begin_run("region", region_id, region_id > 1); }  // 1 = tutorial
// Daily events (1002, 2001, 3001) and realms (101 to 130, 201 to 220).
inline void on_enter_mode(int32_t mode_id) { begin_run("mode", mode_id, true); }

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
    if (charge.ready && !armed) {
        armed = true;
        challenges_rt::play_special_sound();
        LOGI("Primordial special tapped weapon=%d", def().weapon);
    }
    return true;
}

inline void update(Obj panel, const PanelHud& hud, float delta) {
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
    if (charge.active_left <= 0 && !meter_special.empty() && !fx_busy()) {
        std::string lost;
        for (const auto& [id, share] : meter_special) {
            const Enemy* e = enemy(id);
            lost += " " + std::to_string(static_cast<int>(share + 0.5)) + (e && e->boss ? "% boss" : "%");
        }
        LOGI("Primordial meter special=%d life lost by each enemy:%s", def().weapon, lost.c_str());
        meter_special.clear();
    }
    if ((meter_time += delta) >= 5) {
        int hits = 0, most = 0;
        for (const auto& h : meter_hits) { hits += h.second; most = std::max(most, h.second); }
        LOGI("Primordial meter attack=%d enemies=%zu hit=%zu hits=%d most=%d main=%.2f/s other=%.2f/s", run_attack, enemies.size(),
             meter_hits.size(), hits, most, meter_main / meter_time, meter_other / meter_time);
        meter_time = 0; meter_main = meter_other = 0; meter_hits.clear();
    }
    if (next_stage) {
        next_stage = false;
        backup_ui::Ui ui;
        sample(ui);
        arena_kill = true;
        for (const auto& e : enemies) if (on_screen(e)) damage(ui, e, e.hp * 2 + 1);
        arena_kill = false;
    }
#endif
    if (root_handle && target(panel_handle) != panel) {  // the game opened another panel for this run
        set_active(root_handle, false);
        release_ui();
    }
    if (!root_handle) {
        backup_ui::Ui ui;
        if (!page_is_on(ui, panel, hud)) return;
        run_attack = hero_attack(ui);
        if (!create_ui(ui, panel, hud)) {
            ui_failed = true;
            if (Obj holder = target(root_handle)) ui.active(ui.keep(holder), false);
            LOGE("Primordial HUD: %s", last_error.c_str());
            return;
        }
    }
    clock += delta;
    if ((sample_left -= delta) <= 0) {
        sample_left = charge.active_left > 0 ? 0.1f : 0.2f;
        backup_ui::Ui ui;
        sample(ui);
    }
#if KINJA_OFFLINE_PRIMORDIAL_FAST
    if (charge.ready) armed = true;  // QA: fires by itself
    static float boss_log = 0;
    if ((boss_log -= delta) <= 0)
        for (const auto& e : enemies) if (e.boss) {
            boss_log = 0.5f;
            LOGI("Primordial QA boss=%d hp=%lld/%lld seen=%d progress=%.1f active=%.1f", e.id, static_cast<long long>(e.hp),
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
    kinja::charge_tick(charge, delta, std::any_of(enemies.begin(), enemies.end(), on_screen));
    update_fx(delta);
    if (banner_left > 0 && (banner_left -= delta) <= 0) set_text(banner_label, " ", 44);
    draw_button();
}

inline void tick(Obj self, const PanelHud& hud) {
    if (charge.index < 0 || ui_failed || pause_rt::page_open || death_rt::is_open()) return;
    const std::string saved_error = last_error;
    quiet_invokes = true;
    // Same clock as the original combo: stops with the game.
    static Method time_m = find_method(find_class("UnityEngine", "Time"), "get_deltaTime", {});
    Obj boxed = nullptr;
    float scaled = 0;
    if (time_m && invoke(time_m, nullptr, nullptr, "Primordial Time.deltaTime", &boxed) && unbox(boxed, scaled) &&
        scaled > 0 && scaled < 0.5f) update(self, hud, scaled);
    quiet_invokes = false;
    last_error = saved_error;
}

inline void do_update_hook(Obj self, float delta, Method method) {
    original_do_update(self, delta, method);
    tick(self, kPanels[0]);
}
// UIBase.Update runs for every open screen: only the combat panels of the other modes matter here.
// Some screens throw inside it (UIResourceBar does, without a server) and Unity handles that, so
// this hook may not leave a frame in the way: the exception crashed in our static unwinder. It
// does its work first and then jumps to the original.
void (*original_base_update)(Obj, Method) = nullptr;
[[gnu::noinline]] inline void tick_other_modes(Obj self) {
    const PanelHud* hud = panel_hud(self);
    if (hud && hud != &kPanels[0]) tick(self, *hud);
}
inline void base_update_hook(Obj self, Method method) {
#ifdef KINJA_OFFLINE_QA_CHANNEL
    qa_channel::tick();
#endif
    if (charge.index >= 0) tick_other_modes(self);
    [[clang::musttail]] return original_base_update(self, method);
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
    hook(0x141f3c8, {0xff,0x83,0x01,0xd1, 0xe8,0x1b,0x00,0xfd, 0xf4,0x4f,0x04,0xa9, 0xfd,0x7b,0x05,0xa9},
         "UIBase.Update", original_base_update, &base_update_hook);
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
    hook(0x12f5484, {0xff,0x03,0x04,0xd1, 0xfc,0x6f,0x0a,0xa9, 0xfa,0x67,0x0b,0xa9, 0xf8,0x5f,0x0c,0xa9},
         "UICompoundEquipResult.ShowEquip", original_show_equip, &show_equip_hook);
}

}  // namespace primordial
