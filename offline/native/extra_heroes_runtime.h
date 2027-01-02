#pragma once
// Heroes the original 1.9.1 does not have: Robin, the Greenwood Archer (4004), and the Shadow Mage (4005).
// To add another one: his generated headers, a line in kExtraHeroes and docs/development/NEW_HERO.md.
// - Data: the generated rows become original configuration objects (JsonConvert) and join the game's own
//   tables in memory, before the login callbacks. Nothing is written to the game files.
// - Look: ResourceManager.FetchPrefabSync is asked for hero_cat_<name>/display_cat_<name>, which do not
//   exist; the hook fetches hero_cat01/display_cat01 (same skeleton) and gives that instance the hero's mesh.
//   Instances are destroyed after use, never pooled, so hero 1001 is not touched.
// If any step of the data fails they all stay out and the login goes on (see session_payload).
// Reports: docs/testing/HERO_ROBIN.md and HERO_MAGE.md. Unity thread only.

namespace extra_heroes {

struct ExtraHero {
    int32_t id, fragment, talent_group, volleys, first_volley_skill;
    const char* name;          // hero_cat_<name>, and <name>_model.bundle, _color, _light, _card, _icons in assets/ui
    const char* paint;         // ending of his colour file: the painting of the mage is too large for a PNG
    const char* plate;         // his card in the hero bar: a "???" plate of the original screen
    const char* shot;          // original weapon behaviour his skill copies
    const char* bullet;        // original effect that replaces the one of that shot (nullptr = keep it)
    float fight_emission;      // brightness on the track; the hero screen keeps the original value
    const kinja::HeroRow* rows; size_t row_count;
    const kinja::HeroIcon* icons; size_t icon_count;
};
constexpr ExtraHero kExtraHeroes[] = {
    {kinja::kRobinHeroId, kinja::kRobinFragmentId, kinja::kRobinTalentGroup, kinja::kRobinVolleys, kinja::kRobinFirstVolleySkill,
     "robin", "_color.png", "heroItem4", "Weapon_1003_1", nullptr, 1.1f, kinja::kRobinRows, std::size(kinja::kRobinRows), kinja::kRobinIcons, std::size(kinja::kRobinIcons)},
    {kinja::kMageHeroId, kinja::kMageFragmentId, kinja::kMageTalentGroup, kinja::kMageVolleys, kinja::kMageFirstVolleySkill,
     "mage", "_color.jpg", "heroItem5", "Weapon_1002_1", "FX_zidan_fenshen_advance", 1.15f, kinja::kMageRows, std::size(kinja::kMageRows), kinja::kMageIcons, std::size(kinja::kMageIcons)},
};
constexpr int32_t kOriginalHeroes = 3;
constexpr size_t kExtraCount = std::size(kExtraHeroes);

struct Look { uint32_t mesh = 0, color = 0, light = 0, card = 0, icons = 0, atlas = 0; bool failed = false; };  // GC handles
// Pictures served by set_sprite_name_hook: one sheet of each hero, then the portraits of the profile screen.
struct IconSheet { const char* name; const kinja::HeroIcon* icons; size_t count; };
constexpr size_t kSheetCount = kExtraCount + 1;
inline IconSheet icon_sheet(size_t n) {
    if (n < kExtraCount) return {kExtraHeroes[n].name, kExtraHeroes[n].icons, kExtraHeroes[n].icon_count};
    return {"portrait", kinja::kPortraitIcons, std::size(kinja::kPortraitIcons)};
}
Look looks[kSheetCount];
bool data_ready = false;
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
    Obj hit = call(roots, method_named(dictionary, "ContainsKey", 1), dictionary, args, "Hero table lookup");
    void* raw = hit ? api.object_unbox(hit) : nullptr;
    return raw && *static_cast<uint8_t*>(raw);
}

inline bool put(Obj dictionary, void* key, Obj value) {
    void* args[] = {key, value};
    return dictionary && invoke(method_named(dictionary, "set_Item", 2), dictionary, args, "Hero table row");
}

inline int32_t count_of(Obj list, Roots& roots) {
    int32_t n = -1;
    to_int(call(roots, method_named(list, "get_Count", 0), list, nullptr, "Hero list count"), n);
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
    if (!source || !to_int(call(roots, length_m, source, nullptr, "Hero table length"), length) || length <= 0) return nullptr;
    int32_t total = length + static_cast<int32_t>(t.rows.size());
    void* create_args[] = {type_of(t.klass, roots), &total};
    Obj grown = call(roots, create, nullptr, create_args, "Hero table array");
    void* copy_args[] = {source, grown, &length};
    if (!grown || !copy || !set || !invoke(copy, nullptr, copy_args, "Hero table copy")) return nullptr;
    for (Obj row : t.rows) {
        void* set_args[] = {row, &length};
        if (!invoke(set, grown, set_args, "Hero table append")) return nullptr;
        ++length;
    }
    return grown;
}

inline bool list_add(Obj list, Obj value) {
    void* args[] = {value};
    return list && invoke(method_named(list, "Add", 1), list, args, "Hero list add");
}

inline Obj copy_array(Obj source, Roots& roots) {
    Klass array = find_class("System", "Array");
    Obj copy = source && array ? call(roots, find_method(array, "Clone", {}), source, nullptr, "Hero array copy") : nullptr;
    return copy && copy != source ? copy : nullptr;
}

// Copy of a shot that fires another effect. The game keeps its data in private arrays, out of reach of
// JsonConvert, so each object on the way to the name of the effect is copied and the original stays as it was.
inline bool change_bullet(Obj group, const char* bullet, Roots& roots) {
    Obj infos = field_object(group, "WeaponBehaviorInfos", roots);
    Klass array = find_class("System", "Array");
    if (!infos || !array) return false;
    int32_t zero = 0;
    // The game has no List.GetRange: copy the list and give the copy its own array.
    Obj list = count_of(infos, roots) > 0 ? call(roots, method_named(infos, "MemberwiseClone", 0), infos, nullptr, "Hero shot steps") : nullptr;
    Obj steps = list ? copy_array(field_object(list, "_items", roots), roots) : nullptr;
    Field of_list = list ? api.class_get_field_from_name(api.object_get_class(list), "_items") : nullptr;
    if (!steps || !of_list) return fail("The original shot has unexpected steps");
    api.field_set_value(list, of_list, steps);
    void* first[] = {&zero};
    Obj info = list ? call(roots, method_named(list, "get_Item", 1), list, first, "Hero shot step") : nullptr;
    Obj step = info ? call(roots, method_named(info, "MemberwiseClone", 0), info, nullptr, "Hero shot step copy") : nullptr;
    Obj old = step ? field_object(step, "WeaponBehaviorData", roots) : nullptr;
    Obj data = old ? call(roots, method_named(old, "MemberwiseClone", 0), old, nullptr, "Hero shot data copy") : nullptr;
    Obj names = data ? field_object(data, "Strings", roots) : nullptr;
    Obj mine = copy_array(names, roots);
    if (!mine) return fail("The original shot has an unexpected shape");
    Obj effect = roots.retain(api.string_new(bullet));
    void* set[] = {effect, &zero};
    void* put_step[] = {&zero, step};
    Field strings = api.class_get_field_from_name(api.object_get_class(data), "Strings"), of_step = api.class_get_field_from_name(api.object_get_class(step), "WeaponBehaviorData");
    Field of_group = api.class_get_field_from_name(api.object_get_class(group), "WeaponBehaviorInfos");
    if (!strings || !of_step || !of_group ||
        !invoke(find_method(array, "SetValue", {"System.Object", "System.Int32"}), mine, set, "Hero shot effect")) return false;
    // il2cpp_field_set_value takes the object itself for reference fields.
    api.field_set_value(data, strings, mine);
    api.field_set_value(step, of_step, data);
    if (!invoke(method_named(list, "set_Item", 2), list, put_step, "Hero shot step change")) return false;
    api.field_set_value(group, of_group, list);
    return true;
}

// The volleys are the shot of an original weapon under our ids and skill rows.
inline bool add_volleys(const ExtraHero& hero, Roots& roots) {
    Klass k = find_class("", "WeaponBehaviourManager");
    Obj manager = k ? singleton(k, roots) : nullptr;
    Obj groups = field_object(manager, "_weaponBehaviorGroups", roots);
    Obj source_key = roots.retain(api.string_new(hero.shot));
    if (!groups || !contains(groups, source_key, roots)) return fail(std::string("Behaviour group not found: ") + hero.shot);
    void* get_args[] = {source_key};
    Obj source = call(roots, method_named(groups, "get_Item", 1), groups, get_args, "Hero shot");
    Method clone = source ? method_named(source, "MemberwiseClone", 0) : nullptr;
    Klass type = source ? api.object_get_class(source) : nullptr;
    Field id_f = type ? api.class_get_field_from_name(type, "WeaponBehaviourId") : nullptr;
    Field skill_f = type ? api.class_get_field_from_name(type, "SkillCfgId") : nullptr;
    if (!clone || !id_f || !skill_f) return fail("The original shot has an unexpected shape");
    for (int32_t n = 0; n < hero.volleys; ++n) {
        Obj id = roots.retain(api.string_new(("hero_star_skill_" + std::to_string(hero.id) + "_" + std::to_string(n + 1)).c_str()));
        Obj group = call(roots, clone, source, nullptr, "Hero volley behaviour");
        int32_t skill = hero.first_volley_skill + n;
        if (!group || (hero.bullet && !change_bullet(group, hero.bullet, roots))) return false;
        // il2cpp_field_set_value takes the object itself for reference fields.
        api.field_set_value(group, id_f, id);
        api.field_set_value(group, skill_f, &skill);
        if (!put(groups, id, group)) return false;
    }
    return true;
}

// Hero 1001 as SR: her own rows of the game's tables, changed in place before HeroManager reads them.
struct RowChange { Obj row = nullptr, wanted = nullptr; };
inline bool plan_blade(Method json, std::vector<RowChange>& plan, Roots& roots) {
    for (size_t n = kinja::kBladeNewRows; n < std::size(kinja::kBladeRows); ++n) {
        const kinja::HeroRow& change = kinja::kBladeRows[n];
        Klass k = find_class("", change.cls);
        int32_t key = change.key;
        void* args[] = {&key};
        Obj all = k ? call(roots, find_method(k, "GetAllCfg", {}), nullptr, nullptr, "Blade original table") : nullptr;
        RowChange c;
        c.row = all && contains(all, &key, roots) ? call(roots, method_named(all, "get_Item", 1), all, args, "Blade original row") : nullptr;
        c.wanted = deserialize_local_payload(json, k, change.json, roots);
        if (!c.row || !c.wanted) return fail(std::string("Blade row not found: ") + change.cls);
        for (const char* name : {"quality", "level_buff", "buff_target"}) {
            const bool hero_only = std::strcmp(name, "quality") != 0;
            if (!(hero_only && std::strcmp(change.cls, "HeroCfg") != 0) && !api.class_get_field_from_name(k, name)) return fail(std::string("Blade row has no ") + name);
        }
        plan.push_back(c);
    }
    return true;
}
inline void change_blade(const std::vector<RowChange>& plan, Roots& roots) {
    for (const auto& c : plan) {
        Klass k = api.object_get_class(c.row);
        int32_t quality = 0;
        Field q = api.class_get_field_from_name(k, "quality");
        api.field_get_value(c.wanted, q, &quality);
        api.field_set_value(c.row, q, &quality);
        for (const char* name : {"level_buff", "buff_target"}) {
            Field f = api.class_get_field_from_name(k, name);
            // il2cpp_field_set_value takes the object itself for reference fields.
            if (Obj value = f ? field_object(c.wanted, name, roots) : nullptr) api.field_set_value(c.row, f, value);
        }
    }
}

inline bool verify(Obj heroes, Klass hero_class, Roots& roots) {
    Method cfg = find_method(hero_class, "GetHeroCfg", {"System.Int32"});
    Method star = find_method(hero_class, "GetHeroStarCfgOne", {"System.Int32", "System.Int32"});
    Method talents = find_method(hero_class, "GetHeroTalentCfg", {"System.Int32"});
    Method top = find_method(hero_class, "GetHeroMaxLevel", {"System.Int32"});
    std::vector<int32_t> groups = {100101, 400201, 400301};
    for (const auto& hero : kExtraHeroes) {
        int32_t id = hero.id, last = 8, max_level = 0;
        void* id_args[] = {&id};
        void* star_args[] = {&id, &last};
        if (!call(roots, cfg, heroes, id_args, "New HeroCfg check") || !call(roots, star, heroes, star_args, "New hero star check") ||
            !to_int(call(roots, top, heroes, id_args, "New hero level cap check"), max_level) || max_level != 100)
            return fail(std::string("Rows did not reach HeroManager: ") + hero.name);
        groups.push_back(hero.talent_group);
    }
    const int32_t all = count_of(field_object(heroes, "AllHeroCfg", roots), roots), expected = kOriginalHeroes + static_cast<int32_t>(kExtraCount);
    // A list that was appended to instead of rebuilt would show repeated rows here.
    for (int32_t group : groups) {
        void* args[] = {&group};
        const int32_t n = count_of(call(roots, talents, heroes, args, "New hero talent check"), roots);
        if (n != 8) return fail("Hero talent group " + std::to_string(group) + " has " + std::to_string(n) + " rows");
    }
    return all == expected || fail("HeroManager lists " + std::to_string(all) + " heroes, expected " + std::to_string(expected));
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
    std::vector<RowChange> blade;
    if (!plan_blade(json, blade, roots)) return false;
    std::vector<std::pair<const kinja::HeroRow*, const char*>> rows;
    for (const auto& hero : kExtraHeroes) for (size_t n = 0; n < hero.row_count; ++n) rows.emplace_back(&hero.rows[n], hero.name);
    for (int32_t n = 0; n < kinja::kBladeNewRows; ++n) rows.emplace_back(&kinja::kBladeRows[n], "blade");
    for (const auto& row : kinja::kPortraitRows) rows.emplace_back(&row, "portrait");
    for (const auto& source : rows) {
        const kinja::HeroRow& row = *source.first;
        auto table = std::find_if(tables.begin(), tables.end(), [&](const NewTable& t) { return std::strcmp(t.cls, row.cls) == 0; });
        if (table == tables.end()) {
            tables.emplace_back();
            table = tables.end() - 1;
            table->cls = row.cls;
            table->klass = find_class("", row.cls);
            if (!table->klass) return false;
        }
        Obj object = deserialize_local_payload(json, table->klass, row.json, roots);
        if (!object) return fail(std::string("New hero row rejected: ") + source.second + " " + row.cls);
        table->rows.push_back(object);
        table->keys.push_back(row.key);
    }
    for (auto& t : tables) {
        t.name = roots.retain(api.string_new(t.cls));
        if (std::strcmp(t.cls, "Language") != 0) {
            // Loads the table if no one asked for it yet.
            t.all = call(roots, find_method(t.klass, "GetAllCfg", {}), nullptr, nullptr, "Hero original table");
            if (!t.all) return false;
        }
        if (!contains(arrays, t.name, roots)) return fail(std::string("Original table not loaded: ") + t.cls);
        void* args[] = {t.name};
        t.grown = grow(t, call(roots, method_named(arrays, "get_Item", 1), arrays, args, "Hero original rows"), roots);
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
            Obj key = call(roots, find_method(array, "GetValue", {"System.Int32"}), words, args, "Hero text key");
            if (!key || !put(languages, key, t.rows[i])) return false;
        }
    }
    change_blade(blade, roots);
    if (!invoke(dto_init, nullptr, nullptr, "BuffCfgDto.Init with the new heroes") ||
        !invoke(hero_init, heroes, nullptr, "HeroManager.InitCfgData with the new heroes") || !verify(heroes, hero_class, roots)) return false;
    // ItemManager keeps its own list of hero shards (type 2), built when it was created.
    int32_t shards = 2;
    void* shard_args[] = {&shards};
    Obj list = call(roots, find_method(item_class, "GetItemCfgByType", {"System.Int32"}), items, shard_args, "Hero shard list");
    if (list && count_of(list, roots) == kOriginalHeroes)
        for (const auto& t : tables) if (std::strcmp(t.cls, "Item") == 0) for (Obj shard : t.rows) if (!list_add(list, shard)) return false;
    for (const auto& hero : kExtraHeroes) if (!add_volleys(hero, roots)) return false;
    return true;
}

// Before anything reads the hero save. Never blocks the login.
inline void prepare(Roots& roots) {
    if (data_ready) return;
    if (!original_fetch_prefab) { LOGE("New heroes stay out: the model hook is not installed"); return; }
    const std::string saved = last_error;
    data_ready = inject(roots);
    if (data_ready) LOGI("New heroes joined the hero tables (%zu)", kExtraCount);
    else LOGE("New heroes stay out of this session: %s", last_error.c_str());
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

// Without their tables the game cannot show them: the session gets the save without the new heroes, with
// hero 1001 selected if it was one of them. The file keeps them, and hero actions refuse to write while the two differ.
inline std::string session_payload(const char* filename, const std::string& text) {
    if (data_ready) return text;
    const bool items = std::strcmp(filename, "seed_items.json") == 0;
    if (!items && std::strcmp(filename, "seed_heroes.json") != 0) return text;
    std::string out = text;
    for (const auto& hero : kExtraHeroes) {
        if (out.find(std::to_string(items ? hero.fragment : hero.id)) == std::string::npos) continue;
        int64_t selected = 0;
        if (items) { if (!drop_record(out, "ItemsInfo", "ItemId", hero.fragment)) return text; continue; }
        if (!json_read_int(out, "EquipHeroId", selected) || !drop_record(out, "HerosInfo", "HeroId", hero.id) ||
            (selected == hero.id && !json_set_int(out, "EquipHeroId", 1001))) return text;
        // Who started with one of them may not own hero 1001: the session still needs someone to run.
        if (selected == hero.id && out.find("\"HeroId\":1001") == std::string::npos) {
            const size_t list = json_member_value(out, "HerosInfo");
            if (list == std::string::npos || out[list] != '[') return text;
            const size_t next = out.find_first_not_of(" \r\n\t", list + 1);
            out.insert(list + 1, std::string("{\"HeroId\":1001,\"Level\":1,\"Star\":1,\"HeroTalent\":[10010101]}") + (next != std::string::npos && out[next] == ']' ? "" : ","));
        }
        LOGE("Session without hero %d; the hero save on disk was not changed", hero.id);
    }
    return out;
}

// ---- Look -------------------------------------------------------------------------------------

inline bool keep_loaded(backup_ui::Ui& ui, Obj asset) {
    int32_t flags = 32;  // HideFlags.DontUnloadUnusedAsset: scene changes unload what only we reference
    void* args[] = {&flags};
    return ui.run(find_method(find_class("UnityEngine", "Object"), "set_hideFlags", {"UnityEngine.HideFlags"}), asset, args, "Hero keep asset");
}

inline Obj held(backup_ui::Ui& ui, uint32_t handle) {
    Obj target = handle ? api.gchandle_get_target(handle) : nullptr;
    if (!target) return nullptr;
    // A destroyed Unity object keeps its managed shell: ask the engine.
    void* args[] = {target};
    Obj alive = ui.call(find_method(find_class("UnityEngine", "Object"), "op_Implicit", {"UnityEngine.Object"}), nullptr, args, "Hero asset alive");
    void* raw = alive ? api.object_unbox(alive) : nullptr;
    return raw && *static_cast<uint8_t*>(raw) ? ui.keep(target) : nullptr;
}

inline Obj texture(backup_ui::Ui& ui, const char* asset, uint32_t& handle) {
    if (Obj ready = held(ui, handle)) return ready;
    if (handle) { api.gchandle_free(handle); handle = 0; }
    Obj loaded = pacts_rt::load_ui_texture(asset, handle, ui.roots);
    return loaded && keep_loaded(ui, loaded) ? loaded : nullptr;
}

inline Obj mesh(backup_ui::Ui& ui, const ExtraHero& hero, uint32_t& mesh_handle) {
    if (Obj ready = held(ui, mesh_handle)) return ready;
    if (mesh_handle) { api.gchandle_free(mesh_handle); mesh_handle = 0; }
    const std::string file = std::string(hero.name) + "_model.bundle", data = read_asset("ui/" + file), path = files_dir + "/" + file;
    if (data.empty() || !write_file(path, data)) { fail("Hero model file unavailable"); return nullptr; }
    Klass bundle_class = find_class("UnityEngine", "AssetBundle"), mesh_class = find_class("UnityEngine", "Mesh");
    if (!bundle_class || !mesh_class) return nullptr;
    void* file_args[] = {ui.string(path.c_str())};
    Obj bundle = ui.call(find_method(bundle_class, "LoadFromFile", {"System.String"}), nullptr, file_args, "Hero model bundle");
    if (!bundle) { fail("Hero model bundle rejected"); return nullptr; }
    void* load_args[] = {ui.string((std::string(hero.name) + "_mesh").c_str()), type_of(mesh_class, ui.roots)};
    Obj loaded = ui.call(find_method(bundle_class, "LoadAsset", {"System.String", "System.Type"}), bundle, load_args, "Hero mesh");
    uint8_t also_assets = 0;
    void* unload_args[] = {&also_assets};
    ui.run(find_method(bundle_class, "Unload", {"System.Boolean"}), bundle, unload_args, "Hero bundle release");
    unlink(path.c_str());
    if (!loaded || !keep_loaded(ui, loaded)) { fail("Hero mesh not found in its bundle"); return nullptr; }
    mesh_handle = api.gchandle_new(loaded, false);
    return loaded;
}

inline std::string file_of(const ExtraHero& hero, const char* what) { return std::string("ui/") + hero.name + what; }

inline bool dress(Obj model, const ExtraHero& hero, Look& look, bool fight) {
    backup_ui::Ui ui;
    ui.keep(model);
    Klass skin_class = find_class("UnityEngine", "SkinnedMeshRenderer"), renderer = find_class("UnityEngine", "Renderer");
    Klass material_class = find_class("UnityEngine", "Material");
    Obj body = ui.find(ui.trans(model), "kinjia"), skin = body && skin_class ? ui.comp(ui.go(body), skin_class) : nullptr;
    Obj shape = mesh(ui, hero, look.mesh), color = texture(ui, file_of(hero, hero.paint).c_str(), look.color), light = texture(ui, file_of(hero, "_light.png").c_str(), look.light);
    if (!skin || !shape || !color || !light || !material_class) return fail(std::string("Look incomplete, ") + hero.name + ": " + last_error);
    // get_material gives this renderer its own copy; the shared one stays as hero 1001 needs it.
    Obj material = ui.call(find_method(renderer, "get_material", {}), skin, nullptr, "Hero own material");
    Method set_texture = find_method(material_class, "SetTexture", {"System.String", "UnityEngine.Texture"});
    Method set_float = find_method(material_class, "SetFloat", {"System.String", "System.Single"});
    void* mesh_args[] = {shape};
    if (!material || !set_texture || !ui.run(find_method(skin_class, "set_sharedMesh", {"UnityEngine.Mesh"}), skin, mesh_args, "Hero mesh swap")) return false;
    void* color_args[] = {ui.string("_MainTex"), color};
    void* light_args[] = {ui.string("_LiMTex"), light};
    bool ok = ui.run(set_texture, material, color_args, "Hero colours") && ui.run(set_texture, material, light_args, "Hero light map");
    // Shading of cat_robin_day_sign_mat, the only material of Robin the game still has.
    // The screen material needs its own stronger emission; on the track that one washes the colours out.
    const std::pair<const char*, float> shading[] = {{"_FirShadow", 0.5f}, {"_SecShadow", 0.591f}, {"_Gloss", 7.2f}, {"_RimIntensity", 0.25f}, {"_Emission", hero.fight_emission}};
    for (const auto& s : shading) {
        if (!fight && std::strcmp(s.first, "_Emission") == 0) continue;
        float value = s.second;
        void* args[] = {ui.string(s.first), &value};
        if (set_float) ui.run(set_float, material, args, "Hero shading");
    }
    return ok;
}

inline bool same_text(const uint16_t* text, int32_t length, const char* prefix, const char* name) {
    int32_t i = 0;
    for (const char* part : {prefix, name}) for (; *part; ++part, ++i) if (i >= length || text[i] != static_cast<uint8_t>(*part)) return false;
    return i == length;
}

// Called for every prefab of the game (shots and effects included): the common path compares one length.
Obj fetch_prefab_hook(Obj self, Obj name, Method method) {
    if (name) {
        const int32_t length = api.string_length(name);
        if (length >= 12 && length <= 18) {
            const uint16_t* text = api.string_chars(name);
            for (size_t n = 0; n < kExtraCount; ++n) {
                const bool fight = same_text(text, length, "hero_cat_", kExtraHeroes[n].name);
                if (!fight && !same_text(text, length, "display_cat_", kExtraHeroes[n].name)) continue;
                Roots roots;
                Obj host = roots.retain(api.string_new(fight ? "hero_cat01" : "display_cat01"));
                Obj model = original_fetch_prefab(self, host, method);
                if (model && !looks[n].failed) {
                    const std::string saved = last_error;
                    roots.retain(model);
                    if (dress(model, kExtraHeroes[n], looks[n], fight)) LOGI("Hero model ready: %s (%s)", kExtraHeroes[n].name, fight ? "fight" : "screen");
                    else { looks[n].failed = true; LOGE("Hero %s keeps the look of hero 1001: %s", kExtraHeroes[n].name, last_error.c_str()); }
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
// chosen through UISprite.set_spriteName, so ours are served there from an atlas made of <name>_icons.png,
// and a reused sprite gets its original atlas back when the next name is not ours.
using SetSpriteNameOriginal = void (*)(Obj, Obj, Method);
SetSpriteNameOriginal original_set_sprite_name = nullptr;
std::map<Obj, uint32_t> atlas_before;  // sprite now showing our atlas -> handle of the atlas it had
// UISprite.set_atlas clears the name and calls set_spriteName again with the old one, so our hook is
// entered from inside choose_atlas. That inner call must go straight to the game: when it was handled,
// it erased the record the outer call was still using (double free) and put our atlas back.
bool switching_atlas = false;

// Sheet that has this icon (icon_sheet), or -1. Almost every name of the game stops at the length.
inline int icon_owner(Obj name) {
    static const uint64_t lengths = [] {
        uint64_t bits = 0;
        for (size_t n = 0; n < kSheetCount; ++n) for (size_t i = 0; i < icon_sheet(n).count; ++i) bits |= 1ull << std::min<size_t>(63, std::strlen(icon_sheet(n).icons[i].name));
        return bits;
    }();
    const int32_t length = name ? api.string_length(name) : 0;
    if (length <= 0 || length > 62 || !(lengths >> length & 1)) return -1;
    const uint16_t* text = api.string_chars(name);
    for (size_t n = 0; n < kSheetCount; ++n) {
        const IconSheet sheet = icon_sheet(n);
        for (size_t i = 0; i < sheet.count; ++i) if (same_text(text, length, "", sheet.icons[i].name)) return static_cast<int>(n);
    }
    return -1;
}

inline Obj atlas(backup_ui::Ui& ui, Obj model_atlas, const IconSheet& from, Look& look) {
    uint32_t& atlas_handle = look.atlas;
    if (Obj ready = held(ui, atlas_handle)) return ready;
    if (atlas_handle) { api.gchandle_free(atlas_handle); atlas_handle = 0; }
    Klass atlas_class = find_class("", "UIAtlas"), data_class = find_class("", "UISpriteData"), object = find_class("UnityEngine", "Object");
    Klass material_class = find_class("UnityEngine", "Material"), json_class = find_class("Newtonsoft.Json", "JsonConvert");
    Method json = json_class ? find_method(json_class, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Obj sheet = texture(ui, (std::string("ui/") + from.name + "_icons.png").c_str(), look.icons);
    if (!sheet || !atlas_class || !data_class || !material_class || !json || !model_atlas) return nullptr;
    Obj source = ui.call(method_named(model_atlas, "get_spriteMaterial", 0), model_atlas, nullptr, "Hero atlas model material");
    Obj material = source ? ui.keep(api.object_new(material_class)) : nullptr;
    void* source_args[] = {source};
    void* sheet_args[] = {sheet};
    if (!material || !ui.run(find_method(material_class, ".ctor", {"UnityEngine.Material"}), material, source_args, "Hero atlas material") ||
        !ui.run(find_method(material_class, "set_mainTexture", {"UnityEngine.Texture"}), material, sheet_args, "Hero atlas sheet") ||
        !keep_loaded(ui, material)) return nullptr;
    Obj holder = ui.keep(api.object_new(ui.game));
    void* name_args[] = {ui.string((std::string("OfflineAtlas.") + from.name).c_str())};
    if (!holder || !ui.run(find_method(ui.game, ".ctor", {"System.String"}), holder, name_args, "Hero atlas holder")) return nullptr;
    void* holder_args[] = {holder};
    ui.run(find_method(object, "DontDestroyOnLoad", {"UnityEngine.Object"}), nullptr, holder_args, "Hero atlas stays");
    Obj made = ui.add_component(holder, atlas_class);
    void* material_args[] = {material};
    if (!made || !ui.run(find_method(atlas_class, "set_spriteMaterial", {"UnityEngine.Material"}), made, material_args, "Hero atlas material set")) return nullptr;
    Obj list = ui.call(find_method(atlas_class, "get_spriteList", {}), made, nullptr, "Hero atlas list");
    if (!list) return nullptr;
    for (size_t i = 0; i < from.count; ++i) {
        const kinja::HeroIcon& icon = from.icons[i];
        std::ostringstream row;
        row << "{\"name\":\"" << icon.name << "\",\"x\":" << icon.x << ",\"y\":" << icon.y << ",\"width\":" << icon.width << ",\"height\":" << icon.height << "}";
        Obj data = deserialize_local_payload(json, data_class, row.str(), ui.roots);
        if (!data || !list_add(list, data)) return nullptr;
    }
    ui.run(find_method(atlas_class, "MarkSpriteListAsChanged", {}), made, nullptr, "Hero atlas index");
    atlas_handle = api.gchandle_new(made, false);
    LOGI("Hero icons ready: %s (%zu)", from.name, from.count);
    return made;
}

inline bool set_atlas(backup_ui::Ui& ui, Obj sprite, Obj value) {
    void* args[] = {value};
    return ui.run(find_method(ui.sprite, "set_atlas", {"INGUIAtlas"}), sprite, args, "Hero sprite atlas");
}

inline void choose_atlas(Obj sprite, int owner) {
    backup_ui::Ui ui;
    ui.keep(sprite);
    Obj now = ui.call(find_method(ui.sprite, "get_atlas", {}), sprite, nullptr, "Hero current atlas");
    if (owner >= 0 && now && now == held(ui, looks[owner].atlas)) return;
    bool showing_ours = false;
    for (const auto& look : looks) showing_ours = showing_ours || (now && now == held(ui, look.atlas));
    // Take the record out before calling the game: nothing below may hold on to a map entry.
    uint32_t before_handle = 0;
    const auto known = atlas_before.find(sprite);
    if (known != atlas_before.end()) { before_handle = known->second; atlas_before.erase(known); }
    // From one new hero to another the sprite still has to remember the original atlas, not the first hero's.
    // The address may belong to a newer sprite by now: the record only counts while our atlas is on it.
    Obj original = showing_ours ? held(ui, before_handle) : now;
    if (owner >= 0) {
        Obj made = original ? atlas(ui, original, icon_sheet(static_cast<size_t>(owner)), looks[owner]) : nullptr;
        if (!made) LOGE("Hero icon unavailable: %s", last_error.c_str());
        else if (set_atlas(ui, sprite, made)) atlas_before[sprite] = api.gchandle_new(original, false);
    } else if (showing_ours && original) set_atlas(ui, sprite, original);
    if (before_handle) api.gchandle_free(before_handle);
}

// Called for every icon change of the game: without our heroes on screen it costs one length test.
void set_sprite_name_hook(Obj sprite, Obj name, Method method) {
    if (sprite && data_ready && !switching_atlas) {
        const int owner = icon_owner(name);
        if (owner >= 0 || (!atlas_before.empty() && atlas_before.count(sprite))) {
            const std::string saved = last_error;
            switching_atlas = true;
            choose_atlas(sprite, owner);
            switching_atlas = false;
            last_error = saved;
        }
    }
    __attribute__((musttail)) return original_set_sprite_name(sprite, name, method);
}

// The hero bar has three working cards and two "???" plates with the same children (heroItem4 and 5).
// The screen looks cards up by name, so giving a plate the missing component makes it the card of the next hero.
using HeroScreenOriginal = void (*)(Obj, Method);
HeroScreenOriginal original_hero_screen_awake = nullptr;

inline bool open_card(backup_ui::Ui& ui, Obj screen, const ExtraHero& hero, Look& look) {
    Klass item_class = find_class("", "UIHeroItem"), widget_texture = find_class("", "UITexture");
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), screen, nullptr, "Hero hero screen");
    // Original helper of the game: child by name at any depth.
    Klass util = find_class("", "Util");
    uint8_t deep = 1;
    void* args[] = {root ? ui.go(root) : nullptr, ui.string(hero.plate), &deep};
    Obj found = util && args[0] ? ui.call(find_method(util, "GetChildGameObject", {"UnityEngine.GameObject", "System.String", "System.Boolean"}),
                                          nullptr, args, "Hero card plate") : nullptr;
    Obj plate = found ? ui.trans(found) : nullptr;
    Obj picture = plate ? ui.find(plate, "imgIconTex") : nullptr;
    Obj image = picture && widget_texture ? ui.comp(ui.go(picture), widget_texture) : nullptr;
    Obj art = texture(ui, file_of(hero, "_card.png").c_str(), look.card);
    if (!item_class || !image || !art) return fail("Hero card plate not found");
    if (ui.comp(ui.go(plate), item_class)) return true;
    for (const char* child : {"imgRight", "RedPointObj", "txtSliderNum", "imgSliderBgFinish", "HeroSlider"}) {
        Obj t = ui.find(picture, child);
        if (!t || !ui.active(ui.go(t), true)) return fail(std::string("Hero card has no ") + child);
    }
    Obj tick = ui.go(ui.find(picture, "imgRight"));
    ui.sprite_name(tick, "dui");
    ui.dimensions(ui.comp(tick, ui.widget), 35, 29);
    void* art_args[] = {art};
    return ui.run(find_method(widget_texture, "set_mainTexture", {"UnityEngine.Texture"}, true), image, art_args, "Hero card picture") &&
           ui.color(image, {1, 1, 1, 1}) && ui.add_component(ui.go(plate), item_class) != nullptr;
}

// Her picture is painted on the blue plate of the R heroes: ours is the same one on the SR plate.
uint32_t blade_card = 0;
inline bool blade_plate(backup_ui::Ui& ui, Obj screen) {
    Klass widget_texture = find_class("", "UITexture");
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), screen, nullptr, "Blade screen");
    Obj picture = root ? ui.find(root, "obj/Content/Bottom/HeroItemPanel/HeroGrid/heroItem1/imgIconTex") : nullptr;
    Obj image = picture && widget_texture ? ui.comp(ui.go(picture), widget_texture) : nullptr, art = image ? texture(ui, "ui/blade_card.png", blade_card) : nullptr;
    void* args[] = {art};
    return art && ui.run(find_method(widget_texture, "set_mainTexture", {"UnityEngine.Texture"}, true), image, args, "Blade card picture");
}

// The row of cards. The game already has it inside a scroll view, and every card already passes its drags on, but
// it was left scrolling vertically and with a window wider than the screen, so it never moved. Cards keep their size.
struct CardRow {
    Obj panel_go = nullptr, panel_t = nullptr, panel = nullptr, scroll = nullptr, grid = nullptr;
    float x = 0;      // how far the row is now (0 = first card in place, negative = moved left)
    float half = 0;   // half of the visible width
};

inline bool read_vector(backup_ui::Ui& ui, Obj t, const char* getter, UnityVector3& out) {
    Obj boxed = t ? ui.call(find_method(ui.transform, getter, {}), t, nullptr, "Hero row position") : nullptr;
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    if (raw) out = *static_cast<UnityVector3*>(raw);
    return raw != nullptr;
}

inline bool card_row(backup_ui::Ui& ui, Obj screen, CardRow& row) {
    Klass panel = find_class("", "UIPanel"), scroll = find_class("", "UIScrollView"), root_class = find_class("", "UIRoot"),
          display = find_class("UnityEngine", "Screen");
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), screen, nullptr, "Hero row screen");
    row.panel_t = root ? ui.find(root, "obj/Content/Bottom/HeroItemPanel") : nullptr;
    row.grid = row.panel_t ? ui.find(row.panel_t, "HeroGrid") : nullptr;
    row.panel_go = row.panel_t ? ui.go(row.panel_t) : nullptr;
    row.panel = row.panel_go && panel ? ui.comp(row.panel_go, panel) : nullptr;
    row.scroll = row.panel_go && scroll ? ui.comp(row.panel_go, scroll) : nullptr;
    UnityVector3 at{};
    int32_t pixels = 0;
    // Asked of the UI root itself: while the screen is being created it is not under it yet, and the answer would be 1.
    void* name[] = {ui.string("UIRoot")};
    void* args[] = {ui.call(find_method(ui.game, "Find", {"System.String"}), nullptr, name, "Hero row UI root")};
    Obj ratio = args[0] && row.grid && row.panel && row.scroll && root_class && display
        ? ui.call(find_method(root_class, "GetPixelSizeAdjustment", {"UnityEngine.GameObject"}), nullptr, args, "Hero row pixel size") : nullptr;
    void* raw = ratio ? api.object_unbox(ratio) : nullptr;
    if (!raw || !read_vector(ui, row.panel_t, "get_localPosition", at) ||
        !to_int(ui.call(find_method(display, "get_width", {}), nullptr, nullptr, "Hero row screen width"), pixels)) return fail("Hero row has an unexpected shape");
    row.x = at.x;
    row.half = pixels * *static_cast<float*>(raw) * 0.5f;
    return row.half > 200 && row.half < 2000 ? true : fail("Hero row has an unexpected width");
}

// The window becomes as wide as the screen; the height stays. On a screen wide enough for all the cards the game
// itself turns the dragging off (disableDragIfFits).
inline bool free_row(backup_ui::Ui& ui, Obj screen) {
    CardRow row;
    if (!card_row(ui, screen, row)) return false;
    Klass panel = api.object_get_class(row.panel), scroll = api.object_get_class(row.scroll);
    Obj boxed = ui.call(find_method(panel, "get_baseClipRegion", {}), row.panel, nullptr, "Hero row window");
    void* raw = boxed ? api.object_unbox(boxed) : nullptr;
    Field movement = api.class_get_field_from_name(scroll, "movement");
    if (!raw || !movement || type_name(api.field_get_type(movement)) != "UIScrollView.Movement") return fail("Hero row cannot scroll");
    UnityVector4 window = *static_cast<UnityVector4*>(raw);
    window.x = 0;
    window.z = row.half * 2;
    void* args[] = {&window};
    int32_t horizontal = 0;
    api.field_set_value(row.scroll, movement, &horizontal);
    LOGI("Hero row scrolls: visible width %.0f", window.z);
    return ui.run(find_method(panel, "set_baseClipRegion", {"UnityEngine.Vector4"}), row.panel, args, "Hero row window size");
}

inline bool slide_row(backup_ui::Ui& ui, const CardRow& row, float x) {
    UnityVector3 to{}, still{};
    if (!read_vector(ui, row.panel_t, "get_localPosition", to)) return false;
    to.x = x;
    float strength = 13.0f;
    void* stop[] = {&still};
    void* args[] = {row.panel_go, &to, &strength};
    return ui.run(find_method(api.object_get_class(row.scroll), "set_currentMomentum", {"UnityEngine.Vector3"}), row.scroll, stop, "Hero row stop") &&
           ui.run(find_method(find_class("", "SpringPanel"), "Begin", {"UnityEngine.GameObject", "UnityEngine.Vector3", "System.Single"}), nullptr, args, "Hero row slide");
}

inline bool in_training(Obj screen, bool& value) {
    Field flag = api.class_get_field_from_name(api.object_get_class(screen), "_inTrain");
    uint8_t raw = 0;
    if (!flag) return fail("Hero screen has no training flag");
    api.field_get_value(screen, flag, &raw);
    value = raw != 0;
    return true;
}

// Where a card is in the row that was not dragged: its middle, and half of its width with a margin.
inline bool card_place(backup_ui::Ui& ui, const CardRow& row, Obj card, float& middle, float& half) {
    Obj picture = card ? ui.find(card, "imgIconTex") : nullptr;
    Obj image = picture ? ui.comp(ui.go(picture), find_class("", "UITexture")) : nullptr;
    UnityVector3 grid{}, at{}, inside{};
    int32_t width = 0;
    if (!image || !read_vector(ui, row.grid, "get_localPosition", grid) || !read_vector(ui, card, "get_localPosition", at) ||
        !read_vector(ui, picture, "get_localPosition", inside) ||
        !to_int(ui.call(find_method(ui.widget, "get_width", {}), image, nullptr, "Hero card width"), width)) return fail("Hero card not found in the row");
    middle = grid.x + at.x + inside.x;
    half = width * 0.5f + 14.0f;
    return true;
}

// Brings the chosen card whole into view: at once when the screen opens, sliding after a tap on a cut card.
inline bool show_card(backup_ui::Ui& ui, Obj screen, Obj picture, bool slide) {
    bool training = false;
    if (!in_training(screen, training)) return false;
    if (training) return true;
    CardRow row;
    float middle = 0, half = 0;
    Obj picture_t = ui.call(find_method(ui.component, "get_transform", {}, true), picture, nullptr, "Hero card transform");
    Obj card = picture_t ? ui.call(find_method(ui.transform, "get_parent", {}), picture_t, nullptr, "Hero card parent") : nullptr;
    if (!card || !card_row(ui, screen, row) || !card_place(ui, row, card, middle, half)) return false;
    float x = row.x;
    if (middle + half + x > row.half) x = row.half - half - middle;
    if (middle - half + x < -row.half) x = -row.half + half - middle;
    if (x > 0) x = 0;
    if (x > row.x - 1 && x < row.x + 1) return true;
    if (slide) return slide_row(ui, row, x);
    UnityVector3 to{};
    if (!read_vector(ui, row.panel_t, "get_localPosition", to)) return false;
    struct { float x, y; } offset{-x, 0};
    void* args[] = {&offset};
    return ui.position(row.panel_go, x, to.y, to.z) &&
           ui.run(find_method(api.object_get_class(row.panel), "set_clipOffset", {"UnityEngine.Vector2"}), row.panel, args, "Hero row window place");
}

}  // namespace extra_heroes

#include "hero_shards.h"  // uses the helpers above, and is used by the hooks below

namespace extra_heroes {

using HeroCardOriginal = void (*)(Obj, Obj, Obj, Obj, Obj, bool, Method);
HeroCardOriginal original_hero_card = nullptr;

// UIHeroInfomation.OnClickItemCallBack: the game calls it for a tap and also for the hero shown on opening.
void hero_card_hook(Obj self, Obj item, Obj picture, Obj config, Obj info, bool clicked, Method method) {
    if (self && picture && data_ready) {
        const std::string saved = last_error;
        { backup_ui::Ui ui; ui.keep(self); ui.keep(picture); if (!show_card(ui, self, picture, clicked)) LOGE("Hero card not brought into view: %s", last_error.c_str()); }
        int32_t id = 0;
        bool training = false;
        if (!in_training(self, training) || !hero_cfg_int(config, "id", id) || !hero_shards::refresh(self, training ? 0 : id))
            LOGE("Shard button: %s", last_error.c_str());
        last_error = saved;
    }
    __attribute__((musttail)) return original_hero_card(self, item, picture, config, info, clicked, method);
}

// Opening the training page, the game pushes the row aside by a fixed distance, enough only for a row that was not
// dragged: the first cards stayed in the corner. The row goes back to its start on the way out, and returns after.
using HeroButtonOriginal = void (*)(Obj, Obj, Method);
HeroButtonOriginal original_train = nullptr, original_train_back = nullptr;
float row_before_training = 0;

inline bool row_for_training(Obj screen, bool entering) {
    backup_ui::Ui ui;
    ui.keep(screen);
    bool training = false;
    CardRow row;
    if (!in_training(screen, training)) return false;
    if (training != entering) return true;  // the game ignored the tap: still moving
    if (!card_row(ui, screen, row)) return false;
    if (entering) {
        // A row still gliding may be past its end.
        int32_t cards = 0;
        float middle = 0, half = 0;
        if (!to_int(ui.call(find_method(ui.transform, "get_childCount", {}), row.grid, nullptr, "Hero row cards"), cards) ||
            !card_place(ui, row, ui.find(row.grid, ("heroItem" + std::to_string(cards)).c_str()), middle, half)) return false;
        row_before_training = std::min(0.0f, std::max(row.x, row.half - half - middle));
    }
    return slide_row(ui, row, entering ? 0 : row_before_training);
}

void train_hook(Obj self, Obj button, Method method) {
    if (self && data_ready && hero_shards::is_ours(button)) return hero_shards::click(self);
    original_train(self, button, method);
    if (!self || !data_ready) return;
    const std::string saved = last_error;
    bool training = false;
    if (in_training(self, training) && training && !hero_shards::refresh(self, 0)) LOGE("Shard button: %s", last_error.c_str());
    if (!row_for_training(self, true)) LOGE("Hero row not put away: %s", last_error.c_str());
    last_error = saved;
}

void train_back_hook(Obj self, Obj button, Method method) {
    original_train_back(self, button, method);
    if (!self || !data_ready) return;
    const std::string saved = last_error;
    if (!row_for_training(self, false)) LOGE("Hero row not brought back: %s", last_error.c_str());
    bool training = true;
    if (in_training(self, training) && !training && !hero_shards::refresh(self, hero_shards::hero_on_screen(self))) LOGE("Shard button: %s", last_error.c_str());
    last_error = saved;
}

void hero_screen_awake_hook(Obj self, Method method) {
    if (self && data_ready) {
        const std::string saved = last_error;
        for (size_t n = 0; n < kExtraCount; ++n) {
            backup_ui::Ui ui;
            ui.keep(self);
            if (!open_card(ui, self, kExtraHeroes[n], looks[n])) LOGE("Hero %s has no card on the hero screen: %s", kExtraHeroes[n].name, last_error.c_str());
        }
        { backup_ui::Ui ui; ui.keep(self); if (!blade_plate(ui, self)) LOGE("Hero 1001 keeps the R card: %s", last_error.c_str()); }
        { backup_ui::Ui ui; ui.keep(self); if (!free_row(ui, self)) LOGE("Hero row does not scroll: %s", last_error.c_str()); }
        last_error = saved;
    }
    __attribute__((musttail)) return original_hero_screen_awake(self, method);
}

}  // namespace extra_heroes
