#pragma once
// Runtime of the Primordial tier (primordial.h): forge (HTML modal opened by the original
// Fuse button of a red +4 weapon), charge during a campaign run, weapon icon and the eight
// specials. Everything runs on the Unity thread. Damage goes through the original
// FightDataManager.DeductEnemyHp with mainAttack off, so it never feeds the combo; freezing
// uses EntityItem.SetTimescale, which expires by itself.
namespace primordial {

using DoUpdateOriginal = void (*)(Obj, float, Method);
using ClickCompoundOriginal = void (*)(Obj, Obj, Method);
DoUpdateOriginal original_do_update = nullptr;
ClickCompoundOriginal original_click_compound = nullptr;

// ---- State ----
#if KINJA_OFFLINE_PRIMORDIAL_LAB
constexpr int kCopies = 0;  // lab build: free awakening of any weapon, in a file of its own
constexpr bool kAnyQuality = true;
inline std::string state_path() { return files_dir + "/offline_save/primordial_state_lab.json"; }
#else
constexpr int kCopies = kinja::kPrimordialCopies;
constexpr bool kAnyQuality = false;
inline std::string state_path() { return files_dir + "/offline_save/primordial_state.json"; }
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
    return "{\"lang\":" + std::to_string(current_game_language()) + ",\"weapon\":" + std::to_string(root->id) +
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
    if (root == all.end() || (!kAnyQuality && root->quality != kinja::kPrimordialQuality)) return fail("Primordial forge needs a red +4 weapon");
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
    if (kCopies > 0) {
        Roots roots;
        const std::string path = files_dir + "/offline_save/seed_equipment.json";
        if (!write_file(path, after) || !refresh_local_chest_inventory(roots)) {
            const std::string cause = last_error;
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

// UIEquipTips.OnClickCompound: a red +4 weapon has no next original quality (the game only
// says so); its Fuse button opens the Primordial forge. Other pieces keep the original.
inline void click_compound_hook(Obj self, Obj go, Method method) {
    const std::string saved_error = last_error;
    Field field = self ? api.class_get_field_from_name(api.object_get_class(self), "_curSelectEquipUid") : nullptr;
    int32_t uid = 0;
    if (field && type_name(api.field_get_type(field)) == "System.Int32") api.field_get_value(self, field, &uid);
    bool forgeable = false;
    uint32_t mask = 0;
    if (kAnyQuality) load_mask(mask);  // lab: once awakened, the button fuses again
    if (uid > 0)
        for (const auto& w : saved_weapons(load_seed("seed_equipment.json")))
            if (w.uid == uid && (w.quality == kinja::kPrimordialQuality ||
                (kAnyQuality && !(mask & (1u << kinja::primordial_index(w.id)))))) forgeable = true;
    if (forgeable) {
        forge_uid = uid;
        challenges_rt::open_overlay_jni("primordial", forge_json(false, false), 0, 0, 0, 0, 0, 0, 0);
    }
    last_error = saved_error;
    if (!forgeable) original_click_compound(self, go, method);
}

// ---- Run state ----
struct Enemy { int32_t id = 0; int64_t hp = 0, max_hp = 0; bool boss = false, visible = false; float x = 0, y = 0; };

kinja::PrimordialCharge charge;
std::vector<Enemy> enemies;
std::unordered_set<int32_t> special_hits;   // enemies whose last hit came from the special
bool applying = false;                      // inside a special's own DeductEnemyHp
float sample_left = 0, pulse_left = 0, clear_left = 0, spawn_left = 0, banner_left = 0, clock = 0;
int32_t pulses = 0;
float hero_x = 0, hero_y = -580;            // UI units: 720 wide, origin at the top centre
float ui_height = 1280;
bool ui_failed = false;
int bullet_failures = 0;

inline const kinja::PrimordialDef& def() { return kinja::kPrimordial[charge.index]; }
inline bool is_boss(int32_t id) {
    for (const auto& e : enemies) if (e.id == id) return e.boss;
    return false;
}

// Called by deduct_enemy_hp_hook before the Pacts multiplier.
inline int64_t on_outgoing(int32_t enemy_id, int64_t damage, bool main_attack) {
    if (charge.index < 0 || damage <= 0) return damage;
    if (applying) { special_hits.insert(enemy_id); return damage; }
    special_hits.erase(enemy_id);
    if (main_attack) kinja::charge_add(charge, kinja::ChargeKind::Combo);
    return kinja::primordial_outgoing(charge, damage, main_attack, is_boss(enemy_id));
}
inline bool is_special_hit() { return applying; }
inline int32_t on_incoming(int32_t damage, bool force_kill) { return kinja::primordial_incoming(charge, damage, force_kill); }
inline void on_kill(int32_t instance_id) {
    if (charge.index < 0 || special_hits.erase(instance_id)) return;
    kinja::charge_add(charge, kinja::ChargeKind::Kills);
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

template <typename T>
bool read_field(Obj obj, const char* name, const char* type, T& value) {
    Field f = obj ? api.class_get_field_from_name(api.object_get_class(obj), name) : nullptr;
    if (!f || type_name(api.field_get_type(f)) != type) return false;
    api.field_get_value(obj, f, &value);
    return true;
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
            !read_field(data, "IsBoss", "System.Boolean", boss)) continue;
        read_field(data, "Die", "System.Boolean", die);
        read_field(data, "Ignore", "System.Boolean", ignore);
        if (die || ignore || e.hp <= 0) continue;
        e.boss = boss != 0;
        Obj t = ui.trans(go);
        UnityVector3 p{};
        if (t && unbox(ui.call(position_m, t, nullptr, "Primordial enemy position"), p))
            viewport_to_ui(ui, camera, viewport, p, e.x, e.y, e.visible);
        enemies.push_back(e);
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

int32_t run_attack = 0;

inline void damage(backup_ui::Ui& ui, const Enemy& e, int64_t amount) {
    Klass fdm_cls = find_class("", "FightDataManager"), ent_cls = find_class("", "EntitysManager");
    Obj fdm = fdm_cls ? singleton(fdm_cls, ui.roots) : nullptr, ents = ent_cls ? singleton(ent_cls, ui.roots) : nullptr;
    Method deduct = fdm_cls ? method_by_count(fdm_cls, "DeductEnemyHp", 15) : nullptr;
    Method point_m = ent_cls ? find_method(ent_cls, "GetEnemyDamagePoint", {"System.Int32"}) : nullptr;
    if (!fdm || !deduct || amount <= 0) return;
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
constexpr int kButtonSize = 118, kSpriteCount = 14;

struct Sprite {
    uint32_t go = 0, transform = 0, widget = 0;
    bool on = false;
    float x = 0, y = 0, vx = 0, vy = 0, rotation = 0, spin = 0, life = 0, phase = 0;
};
Sprite sprites[kSpriteCount];
uint32_t root_handle = 0, button_widget = 0, button_transform = 0, count_label = 0, banner_label = 0, tint_widget = 0;
uint32_t icon_tex[kinja::kPrimordialCount]{}, fx_tex[kinja::kPrimordialCount]{}, white_tex = 0;
std::string shown_count;
int shown_look = -1;


inline void release_ui() {
    for (auto& s : sprites) { drop(s.go); drop(s.transform); drop(s.widget); s = Sprite{}; }
    for (uint32_t* h : {&root_handle, &button_widget, &button_transform, &count_label, &banner_label, &tint_widget}) drop(*h);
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
    int width = 96, height = 96;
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
    banner_label = hold(add_text(ui, holder, ui.go(label_t), "Banner", 50, 124, 0, -400));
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
    if (look == 0) text = std::to_string(charge.progress) + "/" + std::to_string(def().need);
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

inline void move_sprites(float delta) {
    int n = 0;
    for (auto& s : sprites) {
        ++n;
        if (!s.on) continue;
        s.life -= delta;
        if (s.life <= 0) { s.on = false; set_active(s.go, false); continue; }
        s.rotation += s.spin * delta;
        if (charge.active_left > 0 && def().weapon == 1001) {          // around the hero
            const float a = clock * 7.0f + static_cast<float>(n) * 6.2832f / 7.0f;
            s.x = hero_x + 165.0f * std::cos(a);
            s.y = hero_y + 165.0f * std::sin(a);
        } else if (charge.active_left > 0 && def().weapon == 1006) {   // fly around, dive on the target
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
    sample(ui);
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
            for (int i = 0; i < 7; ++i) spawn(hero_x, hero_y, 0, 0, 0, 900, def().seconds);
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
    std::vector<const Enemy*> seen;
    for (const auto& e : enemies) if (on_screen(e)) seen.push_back(&e);
    switch (def().weapon) {
        case 1001: {  // the five closest enemies: 300% per second
            std::sort(seen.begin(), seen.end(), [](const Enemy* a, const Enemy* b) {
                return std::hypot(a->x - hero_x, a->y - hero_y) < std::hypot(b->x - hero_x, b->y - hero_y);
            });
            if (seen.size() > 5) seen.resize(5);
            for (const Enemy* e : seen) { add_buff(ui, *e, 10001, 2); strike(ui, *e, 150); }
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
    bullet_failures = 0;
    sample_left = banner_left = 0;
    hero_x = 0;
    hero_y = -580;
    uint32_t mask = 0;
    if (!load_mask(mask)) LOGE("Primordial at EnterFight: %s", last_error.c_str());
    if (mask && region_id > 1)
        for (const auto& w : saved_weapons(load_seed("seed_equipment.json")))
            if (w.worn && kinja::primordial_active(mask, w.id, kAnyQuality ? kinja::kPrimordialQuality : w.quality)) charge.index = kinja::primordial_index(w.id);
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
    if (text != kButtonName) return false;
    if (kinja::charge_use(charge)) start_special();
    return true;
}

inline void update(Obj panel, float delta) {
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
    if ((sample_left -= delta) <= 0) {
        sample_left = 0.2f;
        backup_ui::Ui ui;
        sample(ui);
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
    const std::array<uint8_t,16> compound_bytes = {
        0xf6,0x57,0xbd,0xa9, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91
    };
    if (void* t = make_entry_trampoline(base, 0x15b0a58, compound_bytes)) {
        original_click_compound = reinterpret_cast<ClickCompoundOriginal>(t);
        if (!patch_entry(base, 0x15b0a58, compound_bytes, "UIEquipTips.OnClickCompound", reinterpret_cast<uintptr_t>(&click_compound_hook)))
            LOGE("Primordial forge hook: %s", last_error.c_str());
    } else LOGE("Could not allocate UIEquipTips.OnClickCompound trampoline");
}

}  // namespace primordial
