#pragma once
// Fourth hero: Robin, the Greenwood Archer (id 4004). The original game shipped his mesh, textures,
// HeroShow row and screen cameras, but not his prefabs nor his HeroCfg row.
// - Data: robin_data.h rows become original configuration objects (JsonConvert) and join the game's own
//   tables in memory, before the login callbacks. Nothing is written to the game files.
// - Look: ResourceManager.FetchPrefabSync is asked for hero_cat_robin/display_cat_robin, which do not
//   exist; the hook fetches hero_cat01/display_cat01 (same skeleton) and gives that instance Robin's mesh.
//   Instances are destroyed after use, never pooled, so hero 1001 is not touched.
// If any step of the data fails the hero stays out and the login goes on (see session_payload).
// Report: docs/testing/HERO_ROBIN.md. Unity thread only.

namespace robin {

bool data_ready = false;
uint32_t mesh_handle = 0, color_handle = 0, light_handle = 0;
bool look_failed = false;
using FetchPrefabOriginal = Obj (*)(Obj, Obj, Method);
FetchPrefabOriginal original_fetch_prefab = nullptr;

inline Method method_named(Obj object, const char* name, uint32_t count) {
    for (Klass k = object ? api.object_get_class(object) : nullptr; k; k = api.class_get_parent(k)) {
        void* it = nullptr;
        while (Method m = api.class_get_methods(k, &it))
            if (std::strcmp(api.method_get_name(m), name) == 0 && api.method_get_param_count(m) == count) return m;
    }
    fail(std::string("Missing method ") + name);
    return nullptr;
}

inline Obj call(Roots& roots, Method m, Obj self, void** args, const char* what) {
    Obj out = nullptr;
    return m && invoke(m, self, args, what, &out) && out ? roots.retain(out) : nullptr;
}

inline bool to_int(Obj boxed, int32_t& value) {
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    if (raw) value = *static_cast<int32_t*>(raw);
    return raw != nullptr;
}

inline Obj type_of(Klass k, Roots& roots) { return k ? roots.retain(api.type_get_object(api.class_get_type(k))) : nullptr; }

inline Obj field_object(Obj self, const char* name, Roots& roots) {
    Field f = self ? api.class_get_field_from_name(api.object_get_class(self), name) : nullptr;
    Obj value = nullptr;
    if (!f) { fail(std::string("Missing field ") + name); return nullptr; }
    api.field_get_value(self, f, &value);
    return roots.retain(value);
}

inline bool contains(Obj dictionary, void* key, Roots& roots) {
    void* args[] = {key};
    Obj hit = call(roots, method_named(dictionary, "ContainsKey", 1), dictionary, args, "Robin table lookup");
    void* raw = hit ? api.object_unbox(hit) : nullptr;
    return raw && *static_cast<uint8_t*>(raw);
}

inline bool put(Obj dictionary, void* key, Obj value) {
    void* args[] = {key, value};
    return dictionary && invoke(method_named(dictionary, "set_Item", 2), dictionary, args, "Robin table row");
}

inline int32_t count_of(Obj list, Roots& roots) {
    int32_t n = -1;
    to_int(call(roots, method_named(list, "get_Count", 0), list, nullptr, "Robin list count"), n);
    return n;
}

struct NewTable {
    const char* cls = nullptr;
    Klass klass = nullptr;
    std::vector<int32_t> keys;
    std::vector<Obj> rows;
    Obj name = nullptr, all = nullptr, grown = nullptr;
};

// Original array of the table followed by our rows.
inline Obj grow(NewTable& t, Obj source, Roots& roots) {
    Klass array = find_class("System", "Array");
    Method length_m = array ? find_method(array, "get_Length", {}) : nullptr;
    Method create = array ? find_method(array, "CreateInstance", {"System.Type", "System.Int32"}) : nullptr;
    Method copy = array ? find_method(array, "Copy", {"System.Array", "System.Array", "System.Int32"}) : nullptr;
    Method set = array ? find_method(array, "SetValue", {"System.Object", "System.Int32"}) : nullptr;
    int32_t length = 0;
    if (!source || !to_int(call(roots, length_m, source, nullptr, "Robin table length"), length) || length <= 0) return nullptr;
    int32_t total = length + static_cast<int32_t>(t.rows.size());
    void* create_args[] = {type_of(t.klass, roots), &total};
    Obj grown = call(roots, create, nullptr, create_args, "Robin table array");
    void* copy_args[] = {source, grown, &length};
    if (!grown || !copy || !set || !invoke(copy, nullptr, copy_args, "Robin table copy")) return nullptr;
    for (Obj row : t.rows) {
        void* set_args[] = {row, &length};
        if (!invoke(set, grown, set_args, "Robin table append")) return nullptr;
        ++length;
    }
    return grown;
}

inline bool list_add(Obj list, Obj value) {
    void* args[] = {value};
    return list && invoke(method_named(list, "Add", 1), list, args, "Robin list add");
}

// The volleys are the bow's own shot (group Weapon_1003_1) under our ids and skill rows.
inline bool add_volleys(Roots& roots) {
    Klass k = find_class("", "WeaponBehaviourManager");
    Obj manager = k ? singleton(k, roots) : nullptr;
    Obj groups = field_object(manager, "_weaponBehaviorGroups", roots);
    Obj source_key = roots.retain(api.string_new("Weapon_1003_1"));
    if (!groups || !contains(groups, source_key, roots)) return fail("Bow behaviour group not found");
    void* get_args[] = {source_key};
    Obj source = call(roots, method_named(groups, "get_Item", 1), groups, get_args, "Robin bow behaviour");
    Method clone = source ? method_named(source, "MemberwiseClone", 0) : nullptr;
    Klass type = source ? api.object_get_class(source) : nullptr;
    Field id_f = type ? api.class_get_field_from_name(type, "WeaponBehaviourId") : nullptr;
    Field skill_f = type ? api.class_get_field_from_name(type, "SkillCfgId") : nullptr;
    if (!clone || !id_f || !skill_f) return fail("Bow behaviour group has an unexpected shape");
    for (int32_t n = 0; n < kinja::kRobinVolleys; ++n) {
        Obj id = roots.retain(api.string_new(("hero_star_skill_4004_" + std::to_string(n + 1)).c_str()));
        Obj group = call(roots, clone, source, nullptr, "Robin volley behaviour");
        int32_t skill = kinja::kRobinFirstVolleySkill + n;
        if (!group) return false;
        // il2cpp_field_set_value takes the object itself for reference fields.
        api.field_set_value(group, id_f, id);
        api.field_set_value(group, skill_f, &skill);
        if (!put(groups, id, group)) return false;
    }
    return true;
}

inline bool verify(Obj heroes, Klass hero_class, Roots& roots) {
    Method cfg = find_method(hero_class, "GetHeroCfg", {"System.Int32"});
    Method star = find_method(hero_class, "GetHeroStarCfgOne", {"System.Int32", "System.Int32"});
    Method talents = find_method(hero_class, "GetHeroTalentCfg", {"System.Int32"});
    Method top = find_method(hero_class, "GetHeroMaxLevel", {"System.Int32"});
    int32_t id = kinja::kRobinHeroId, last = 8, max_level = 0;
    void* id_args[] = {&id};
    void* star_args[] = {&id, &last};
    if (!call(roots, cfg, heroes, id_args, "Robin HeroCfg check") || !call(roots, star, heroes, star_args, "Robin star check") ||
        !to_int(call(roots, top, heroes, id_args, "Robin level cap check"), max_level) || max_level != 100)
        return fail("Robin rows did not reach HeroManager");
    const int32_t all = count_of(field_object(heroes, "AllHeroCfg", roots), roots);
    // A list that was appended to instead of rebuilt would show repeated rows here.
    for (int32_t group : {kinja::kRobinTalentGroup, 100101, 400201, 400301}) {
        void* args[] = {&group};
        const int32_t n = count_of(call(roots, talents, heroes, args, "Robin talent check"), roots);
        if (n != 8) return fail("Hero talent group " + std::to_string(group) + " has " + std::to_string(n) + " rows");
    }
    return all == 4 || fail("HeroManager lists " + std::to_string(all) + " heroes, expected 4");
}

inline bool inject(Roots& roots) {
    Klass json_class = find_class("Newtonsoft.Json", "JsonConvert");
    Method json = json_class ? find_method(json_class, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Klass config_class = find_class("", "ConfigDataManager"), hero_class = find_class("", "HeroManager");
    Klass item_class = find_class("", "ItemManager"), language_class = find_class("", "LanguageManager");
    Obj config = config_class ? singleton(config_class, roots) : nullptr;
    Obj arrays = field_object(config, "_allCfgDic", roots);
    if (!json || !arrays || !hero_class || !item_class || !language_class) return false;

    // 1) Build and check everything before the first change.
    std::vector<NewTable> tables;
    for (const auto& row : kinja::kRobinRows) {
        if (tables.empty() || std::strcmp(tables.back().cls, row.cls) != 0) {
            tables.emplace_back();
            tables.back().cls = row.cls;
            tables.back().klass = find_class("", row.cls);
            if (!tables.back().klass) return false;
        }
        Obj object = deserialize_local_payload(json, tables.back().klass, row.json, roots);
        if (!object) return fail(std::string("Robin row rejected: ") + row.cls);
        tables.back().rows.push_back(object);
        tables.back().keys.push_back(row.key);
    }
    for (auto& t : tables) {
        t.name = roots.retain(api.string_new(t.cls));
        if (std::strcmp(t.cls, "Language") != 0) {
            // Loads the table if no one asked for it yet.
            t.all = call(roots, find_method(t.klass, "GetAllCfg", {}), nullptr, nullptr, "Robin original table");
            if (!t.all) return false;
        }
        if (!contains(arrays, t.name, roots)) return fail(std::string("Original table not loaded: ") + t.cls);
        void* args[] = {t.name};
        t.grown = grow(t, call(roots, method_named(arrays, "get_Item", 1), arrays, args, "Robin original rows"), roots);
        if (!t.grown) return fail(std::string("Cannot extend table ") + t.cls);
    }
    Obj languages = field_object(singleton(language_class, roots), "_languagesDic", roots);
    Klass dto = find_class("", "BuffCfgDto");
    Method dto_init = dto ? find_method(dto, "Init", {}) : nullptr;
    Method hero_init = find_method(hero_class, "InitCfgData", {});
    Obj heroes = singleton(hero_class, roots), items = singleton(item_class, roots);
    if (!languages || !dto_init || !hero_init || !heroes || !items) return false;

    // 2) Join the game's tables.
    for (auto& t : tables) {
        if (!put(arrays, t.name, t.grown)) return false;
        for (size_t i = 0; i < t.rows.size(); ++i) {
            if (t.all) { if (!put(t.all, &t.keys[i], t.rows[i])) return false; continue; }
            Obj words = field_object(t.rows[i], "languages", roots);
            Klass array = find_class("System", "Array");
            int32_t key_column = 1;
            void* args[] = {&key_column};
            Obj key = call(roots, find_method(array, "GetValue", {"System.Int32"}), words, args, "Robin text key");
            if (!key || !put(languages, key, t.rows[i])) return false;
        }
    }
    if (!invoke(dto_init, nullptr, nullptr, "BuffCfgDto.Init with Robin") ||
        !invoke(hero_init, heroes, nullptr, "HeroManager.InitCfgData with Robin") || !verify(heroes, hero_class, roots)) return false;
    // ItemManager keeps its own list of hero shards (type 2), built when it was created.
    int32_t shards = 2;
    void* shard_args[] = {&shards};
    Obj list = call(roots, find_method(item_class, "GetItemCfgByType", {"System.Int32"}), items, shard_args, "Robin shard list");
    if (list && count_of(list, roots) == 3 && !list_add(list, tables.front().rows.front())) return false;
    return add_volleys(roots);
}

// Before anything reads the hero save. Never blocks the login.
inline void prepare(Roots& roots) {
    if (data_ready) return;
    if (!original_fetch_prefab) { LOGE("Robin stays out: his model hook is not installed"); return; }
    const std::string saved = last_error;
    data_ready = inject(roots);
    if (data_ready) LOGI("Robin (hero %d) joined the hero tables", kinja::kRobinHeroId);
    else LOGE("Robin stays out of this session: %s", last_error.c_str());
    last_error = saved;
}

// Removes the record whose `id_name` is `id` from the array `list`. False if the text is malformed.
inline bool drop_record(std::string& text, const char* list, const char* id_name, int64_t id) {
    size_t at = json_member_value(text, list);
    if (at == std::string::npos || text[at] != '[') return false;
    std::string kept = "[";
    for (++at; at < text.size() && text[at] != ']';) {
        if (text[at] != '{') { ++at; continue; }
        const size_t end = json_object_end(text, at);
        if (end == std::string::npos) return false;
        const std::string record = text.substr(at, end - at);
        int64_t value = 0;
        if (!json_read_int(record, id_name, value)) return false;
        if (value != id) { if (kept.size() > 1) kept += ','; kept += record; }
        at = end;
    }
    return at < text.size() && json_set_array(text, list, kept + "]");
}

// Without his tables the game cannot show him: the session gets the save without Robin, with hero 1001
// selected if it was him. The file keeps him, and hero actions refuse to write while the two differ.
inline std::string session_payload(const char* filename, std::string text) {
    if (data_ready || text.find(std::to_string(kinja::kRobinHeroId)) == std::string::npos) return text;
    std::string out = text;
    if (std::strcmp(filename, "seed_items.json") == 0) return drop_record(out, "ItemsInfo", "ItemId", kinja::kRobinFragmentId) ? out : text;
    if (std::strcmp(filename, "seed_heroes.json") != 0) return text;
    int64_t selected = 0;
    if (!json_read_int(out, "EquipHeroId", selected) || !drop_record(out, "HerosInfo", "HeroId", kinja::kRobinHeroId) ||
        (selected == kinja::kRobinHeroId && !json_set_int(out, "EquipHeroId", 1001))) return text;
    LOGE("Session without Robin; the hero save on disk was not changed");
    return out;
}

// ---- Look -------------------------------------------------------------------------------------

inline bool keep_loaded(backup_ui::Ui& ui, Obj asset) {
    int32_t flags = 32;  // HideFlags.DontUnloadUnusedAsset: scene changes unload what only we reference
    void* args[] = {&flags};
    return ui.run(find_method(find_class("UnityEngine", "Object"), "set_hideFlags", {"UnityEngine.HideFlags"}), asset, args, "Robin keep asset");
}

inline Obj held(backup_ui::Ui& ui, uint32_t handle) {
    Obj target = handle ? api.gchandle_get_target(handle) : nullptr;
    if (!target) return nullptr;
    // A destroyed Unity object keeps its managed shell: ask the engine.
    void* args[] = {target};
    Obj alive = ui.call(find_method(find_class("UnityEngine", "Object"), "op_Implicit", {"UnityEngine.Object"}), nullptr, args, "Robin asset alive");
    void* raw = alive ? api.object_unbox(alive) : nullptr;
    return raw && *static_cast<uint8_t*>(raw) ? ui.keep(target) : nullptr;
}

inline Obj texture(backup_ui::Ui& ui, const char* asset, uint32_t& handle) {
    if (Obj ready = held(ui, handle)) return ready;
    if (handle) { api.gchandle_free(handle); handle = 0; }
    Obj loaded = pacts_rt::load_ui_texture(asset, handle, ui.roots);
    return loaded && keep_loaded(ui, loaded) ? loaded : nullptr;
}

inline Obj mesh(backup_ui::Ui& ui) {
    if (Obj ready = held(ui, mesh_handle)) return ready;
    if (mesh_handle) { api.gchandle_free(mesh_handle); mesh_handle = 0; }
    const std::string data = read_asset("ui/robin_model.bundle"), path = files_dir + "/robin_model.bundle";
    if (data.empty() || !write_file(path, data)) { fail("Robin model file unavailable"); return nullptr; }
    Klass bundle_class = find_class("UnityEngine", "AssetBundle"), mesh_class = find_class("UnityEngine", "Mesh");
    if (!bundle_class || !mesh_class) return nullptr;
    void* file_args[] = {ui.string(path.c_str())};
    Obj bundle = ui.call(find_method(bundle_class, "LoadFromFile", {"System.String"}), nullptr, file_args, "Robin model bundle");
    if (!bundle) { fail("Robin model bundle rejected"); return nullptr; }
    void* load_args[] = {ui.string("robin_mesh"), type_of(mesh_class, ui.roots)};
    Obj loaded = ui.call(find_method(bundle_class, "LoadAsset", {"System.String", "System.Type"}), bundle, load_args, "Robin mesh");
    uint8_t also_assets = 0;
    void* unload_args[] = {&also_assets};
    ui.run(find_method(bundle_class, "Unload", {"System.Boolean"}), bundle, unload_args, "Robin bundle release");
    unlink(path.c_str());
    if (!loaded || !keep_loaded(ui, loaded)) { fail("Robin mesh not found in its bundle"); return nullptr; }
    mesh_handle = api.gchandle_new(loaded, false);
    return loaded;
}

inline bool dress(Obj model, bool fight) {
    backup_ui::Ui ui;
    ui.keep(model);
    Klass skin_class = find_class("UnityEngine", "SkinnedMeshRenderer"), renderer = find_class("UnityEngine", "Renderer");
    Klass material_class = find_class("UnityEngine", "Material");
    Obj body = ui.find(ui.trans(model), "kinjia"), skin = body && skin_class ? ui.comp(ui.go(body), skin_class) : nullptr;
    Obj shape = mesh(ui), color = texture(ui, "ui/robin_color.png", color_handle), light = texture(ui, "ui/robin_light.png", light_handle);
    if (!skin || !shape || !color || !light || !material_class) return fail("Robin look incomplete: " + last_error);
    // get_material gives this renderer its own copy; the shared one stays as hero 1001 needs it.
    Obj material = ui.call(find_method(renderer, "get_material", {}), skin, nullptr, "Robin own material");
    Method set_texture = find_method(material_class, "SetTexture", {"System.String", "UnityEngine.Texture"});
    Method set_float = find_method(material_class, "SetFloat", {"System.String", "System.Single"});
    void* mesh_args[] = {shape};
    if (!material || !set_texture || !ui.run(find_method(skin_class, "set_sharedMesh", {"UnityEngine.Mesh"}), skin, mesh_args, "Robin mesh swap")) return false;
    void* color_args[] = {ui.string("_MainTex"), color};
    void* light_args[] = {ui.string("_LiMTex"), light};
    bool ok = ui.run(set_texture, material, color_args, "Robin colours") && ui.run(set_texture, material, light_args, "Robin light map");
    // Shading of cat_robin_day_sign_mat, the only material of his the game still has.
    // The screen material needs its own stronger emission; on the track that one washes his colours out.
    const std::pair<const char*, float> shading[] = {{"_FirShadow", 0.5f}, {"_SecShadow", 0.591f}, {"_Gloss", 7.2f}, {"_RimIntensity", 0.25f}, {"_Emission", 1.1f}};
    for (const auto& s : shading) {
        if (!fight && std::strcmp(s.first, "_Emission") == 0) continue;
        float value = s.second;
        void* args[] = {ui.string(s.first), &value};
        if (set_float) ui.run(set_float, material, args, "Robin shading");
    }
    return ok;
}

inline bool ends_as(const uint16_t* text, int32_t length, const char* name) {
    const int32_t n = static_cast<int32_t>(std::strlen(name));
    if (length != n) return false;
    for (int32_t i = n - 1; i >= 0; --i) if (text[i] != static_cast<uint8_t>(name[i])) return false;
    return true;
}

// Called for every prefab of the game (shots and effects included): the common path only compares lengths.
Obj fetch_prefab_hook(Obj self, Obj name, Method method) {
    if (name) {
        const int32_t length = api.string_length(name);
        if (length == 14 || length == 17) {
            const uint16_t* text = api.string_chars(name);
            const bool fight = ends_as(text, length, "hero_cat_robin");
            if (fight || ends_as(text, length, "display_cat_robin")) {
                Roots roots;
                Obj host = roots.retain(api.string_new(fight ? "hero_cat01" : "display_cat01"));
                Obj model = original_fetch_prefab(self, host, method);
                if (model && !look_failed) {
                    const std::string saved = last_error;
                    roots.retain(model);
                    if (dress(model, fight)) LOGI("Robin model ready (%s)", fight ? "fight" : "screen");
                    else { look_failed = true; LOGE("Robin keeps the look of hero 1001: %s", last_error.c_str()); }
                    last_error = saved;
                }
                return model;
            }
        }
    }
    // Tail call: a managed exception must not cross a frame of ours.
    __attribute__((musttail)) return original_fetch_prefab(self, name, method);
}

// ---- Hero screen --------------------------------------------------------------------------------

// Icons: the game picks them by name from its own atlases, which cannot take new pictures. Every icon is
// chosen through UISprite.set_spriteName, so ours are served there from an atlas made of robin_icons.png,
// and a reused sprite gets its original atlas back when the next name is not ours.
using SetSpriteNameOriginal = void (*)(Obj, Obj, Method);
SetSpriteNameOriginal original_set_sprite_name = nullptr;
uint32_t atlas_handle = 0, icons_handle = 0;
std::map<Obj, uint32_t> atlas_before;  // sprite now showing our atlas -> handle of the atlas it had
// UISprite.set_atlas clears the name and calls set_spriteName again with the old one, so our hook is
// entered from inside choose_atlas. That inner call must go straight to the game: when it was handled,
// it erased the record the outer call was still using (double free) and put our atlas back.
bool switching_atlas = false;

inline const kinja::RobinIcon* icon_named(Obj name) {
    const int32_t length = name ? api.string_length(name) : 0;
    if (length != 6 && length != 20) return nullptr;
    const uint16_t* text = api.string_chars(name);
    for (const auto& icon : kinja::kRobinIcons) if (ends_as(text, length, icon.name)) return &icon;
    return nullptr;
}

inline Obj atlas(backup_ui::Ui& ui, Obj model_atlas) {
    if (Obj ready = held(ui, atlas_handle)) return ready;
    if (atlas_handle) { api.gchandle_free(atlas_handle); atlas_handle = 0; }
    Klass atlas_class = find_class("", "UIAtlas"), data_class = find_class("", "UISpriteData"), object = find_class("UnityEngine", "Object");
    Klass material_class = find_class("UnityEngine", "Material"), json_class = find_class("Newtonsoft.Json", "JsonConvert");
    Method json = json_class ? find_method(json_class, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Obj sheet = texture(ui, "ui/robin_icons.png", icons_handle);
    if (!sheet || !atlas_class || !data_class || !material_class || !json || !model_atlas) return nullptr;
    Obj source = ui.call(method_named(model_atlas, "get_spriteMaterial", 0), model_atlas, nullptr, "Robin atlas model material");
    Obj material = source ? ui.keep(api.object_new(material_class)) : nullptr;
    void* source_args[] = {source};
    void* sheet_args[] = {sheet};
    if (!material || !ui.run(find_method(material_class, ".ctor", {"UnityEngine.Material"}), material, source_args, "Robin atlas material") ||
        !ui.run(find_method(material_class, "set_mainTexture", {"UnityEngine.Texture"}), material, sheet_args, "Robin atlas sheet") ||
        !keep_loaded(ui, material)) return nullptr;
    Obj holder = ui.keep(api.object_new(ui.game));
    void* name_args[] = {ui.string("OfflineRobinAtlas")};
    if (!holder || !ui.run(find_method(ui.game, ".ctor", {"System.String"}), holder, name_args, "Robin atlas holder")) return nullptr;
    void* holder_args[] = {holder};
    ui.run(find_method(object, "DontDestroyOnLoad", {"UnityEngine.Object"}), nullptr, holder_args, "Robin atlas stays");
    Obj made = ui.add_component(holder, atlas_class);
    void* material_args[] = {material};
    if (!made || !ui.run(find_method(atlas_class, "set_spriteMaterial", {"UnityEngine.Material"}), made, material_args, "Robin atlas material set")) return nullptr;
    Obj list = ui.call(find_method(atlas_class, "get_spriteList", {}), made, nullptr, "Robin atlas list");
    if (!list) return nullptr;
    for (const auto& icon : kinja::kRobinIcons) {
        std::ostringstream row;
        row << "{\"name\":\"" << icon.name << "\",\"x\":" << icon.x << ",\"y\":" << icon.y << ",\"width\":" << icon.width << ",\"height\":" << icon.height << "}";
        Obj data = deserialize_local_payload(json, data_class, row.str(), ui.roots);
        if (!data || !list_add(list, data)) return nullptr;
    }
    ui.run(find_method(atlas_class, "MarkSpriteListAsChanged", {}), made, nullptr, "Robin atlas index");
    atlas_handle = api.gchandle_new(made, false);
    LOGI("Robin icons ready (%zu)", std::size(kinja::kRobinIcons));
    return made;
}

inline bool set_atlas(backup_ui::Ui& ui, Obj sprite, Obj value) {
    void* args[] = {value};
    return ui.run(find_method(ui.sprite, "set_atlas", {"INGUIAtlas"}), sprite, args, "Robin sprite atlas");
}

inline void choose_atlas(Obj sprite, bool ours) {
    backup_ui::Ui ui;
    ui.keep(sprite);
    Obj now = ui.call(find_method(ui.sprite, "get_atlas", {}), sprite, nullptr, "Robin current atlas");
    Obj mine = held(ui, atlas_handle);
    if (ours && now && now == mine) return;
    // Take the record out before calling the game: nothing below may hold on to a map entry.
    uint32_t before_handle = 0;
    const auto known = atlas_before.find(sprite);
    if (known != atlas_before.end()) { before_handle = known->second; atlas_before.erase(known); }
    if (ours) {
        Obj made = atlas(ui, now);
        if (!made) LOGE("Robin icon unavailable: %s", last_error.c_str());
        else if (set_atlas(ui, sprite, made)) atlas_before[sprite] = api.gchandle_new(now, false);
    } else if (now && now == mine) {
        // The address may belong to a newer sprite by now: only undo what is really ours.
        if (Obj before = held(ui, before_handle)) set_atlas(ui, sprite, before);
    }
    if (before_handle) api.gchandle_free(before_handle);
}

// Called for every icon change of the game: without Robin on screen it costs one length test.
void set_sprite_name_hook(Obj sprite, Obj name, Method method) {
    if (sprite && data_ready && !switching_atlas) {
        const bool ours = icon_named(name) != nullptr;
        if (ours || (!atlas_before.empty() && atlas_before.count(sprite))) {
            const std::string saved = last_error;
            switching_atlas = true;
            choose_atlas(sprite, ours);
            switching_atlas = false;
            last_error = saved;
        }
    }
    __attribute__((musttail)) return original_set_sprite_name(sprite, name, method);
}

// The hero bar has three working cards and two "???" plates with the same children (heroItem4 and 5).
// The screen looks cards up by name, so giving plate 4 the missing component makes it Robin's card.
using HeroScreenOriginal = void (*)(Obj, Method);
HeroScreenOriginal original_hero_screen_awake = nullptr;
uint32_t card_handle = 0;

inline bool open_card(backup_ui::Ui& ui, Obj screen) {
    Klass item_class = find_class("", "UIHeroItem"), widget_texture = find_class("", "UITexture");
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), screen, nullptr, "Robin hero screen");
    // Original helper of the game: child by name at any depth.
    Klass util = find_class("", "Util");
    uint8_t deep = 1;
    void* args[] = {root ? ui.go(root) : nullptr, ui.string("heroItem4"), &deep};
    Obj found = util && args[0] ? ui.call(find_method(util, "GetChildGameObject", {"UnityEngine.GameObject", "System.String", "System.Boolean"}),
                                          nullptr, args, "Robin card plate") : nullptr;
    Obj plate = found ? ui.trans(found) : nullptr;
    Obj picture = plate ? ui.find(plate, "imgIconTex") : nullptr;
    Obj image = picture && widget_texture ? ui.comp(ui.go(picture), widget_texture) : nullptr;
    Obj art = texture(ui, "ui/robin_card.png", card_handle);
    if (!item_class || !image || !art) return fail("Robin card plate not found");
    if (ui.comp(ui.go(plate), item_class)) return true;
    for (const char* child : {"imgRight", "RedPointObj", "txtSliderNum", "imgSliderBgFinish", "HeroSlider"}) {
        Obj t = ui.find(picture, child);
        if (!t || !ui.active(ui.go(t), true)) return fail(std::string("Robin card has no ") + child);
    }
    Obj tick = ui.go(ui.find(picture, "imgRight"));
    ui.sprite_name(tick, "dui");
    ui.dimensions(ui.comp(tick, ui.widget), 35, 29);
    void* art_args[] = {art};
    return ui.run(find_method(widget_texture, "set_mainTexture", {"UnityEngine.Texture"}, true), image, art_args, "Robin card picture") &&
           ui.color(image, {1, 1, 1, 1}) && ui.add_component(ui.go(plate), item_class) != nullptr;
}

void hero_screen_awake_hook(Obj self, Method method) {
    if (self && data_ready) {
        const std::string saved = last_error;
        { backup_ui::Ui ui; ui.keep(self); if (!open_card(ui, self)) LOGE("Robin has no card on the hero screen: %s", last_error.c_str()); }
        last_error = saved;
    }
    __attribute__((musttail)) return original_hero_screen_awake(self, method);
}

}  // namespace robin
