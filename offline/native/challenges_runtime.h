#pragma once
// Runtime glue connecting offline/native/challenges.h to offline_bridge.cpp and
// OfflineActivity's offline WebView overlay. Unity thread only.

namespace challenges_rt {

inline std::string state_path() { return files_dir + "/offline_save/challenges_state.json"; }

inline bool load_state(kinja::ChallengesState& state) {
    state = kinja::ChallengesState{};
    std::ifstream saved(state_path(), std::ios::binary);
    if (!saved) return true;
    const std::string json((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    if (!kinja::parse_challenges_state(json, state))
        return fail("Malformed challenges_state.json; challenges paused");
    return true;
}

inline bool save_state(const kinja::ChallengesState& state) {
    const std::string json = kinja::serialize_challenges_state(state);
    kinja::ChallengesState readback;
    if (!write_file(state_path(), json) || !load_state(readback) ||
        kinja::serialize_challenges_state(readback) != json)
        return fail("Cannot persist challenges_state.json");
    return true;
}

inline std::string local_reset_countdown() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    if (!localtime_r(&now, &local)) return "00h 00m";
    const int secs_today = local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
    int remain = 86400 - secs_today;
    if (remain < 0) remain = 0;
    const int hours = remain / 3600;
    const int mins = (remain % 3600) / 60;
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%02dh %02dm", hours, mins);
    return std::string(buf);
}

inline int64_t read_saved_item_qty(const std::string& items_json, int32_t target_id) {
    size_t pos = 0;
    const std::string needle = "\"ItemId\":" + std::to_string(target_id);
    while ((pos = items_json.find(needle, pos)) != std::string::npos) {
        const size_t after = pos + needle.size();
        if (after < items_json.size() && std::isdigit(static_cast<unsigned char>(items_json[after]))) {
            pos = after;
            continue;
        }
        const size_t obj_end = items_json.find('}', after);
        if (obj_end == std::string::npos) break;
        int64_t count = 0;
        if (json_read_int(items_json.substr(pos, obj_end - pos), "Count", count) && count >= 0) return count;
        pos = obj_end;
    }
    return 0;
}

inline int32_t read_equipped_weapon_id() {
    const std::string eq = load_seed("seed_equipment.json");
    size_t pos = 0;
    while ((pos = eq.find('{', pos)) != std::string::npos) {
        const size_t end = eq.find('}', pos);
        if (end == std::string::npos) break;
        const std::string chunk = eq.substr(pos, end - pos + 1);
        int64_t part = 0, equip_id = 0;
        if (chunk.find("\"IsWear\":true") != std::string::npos &&
            json_read_int(chunk, "Part", part) && part == 1 &&
            json_read_int(chunk, "EquipId", equip_id) && equip_id >= 1001 && equip_id <= 1008) {
            return static_cast<int32_t>(equip_id);
        }
        pos = end + 1;
    }
    return 0;
}

inline int32_t read_equipped_hero_id() {
    int64_t hero_id = 0;
    if (json_read_int(load_seed("seed_heroes.json"), "EquipHeroId", hero_id) && hero_id > 0)
        return static_cast<int32_t>(hero_id);
    return 1001;
}

inline void sync_from_saves(kinja::ChallengesState& state) {
    int64_t max_region = 2, level = 1, talent_common = 0, talent_blue = 0;
    json_read_int(load_seed("seed_regions.json"), "MaxRegion", max_region);
    json_read_int(load_seed("seed_player.json"), "Level", level);
    const std::string talents = load_seed("seed_talents.json");
    json_read_int(talents, "TalentLevel", talent_common);
    json_read_int(talents, "ExtraTalentLevel", talent_blue);

    int32_t heroes_owned = 0, max_hero_lv = 1, max_hero_star = 1;
    {
        const std::string h = load_seed("seed_heroes.json");
        size_t pos = h.find("\"HerosInfo\"");
        if (pos != std::string::npos) {
            while ((pos = h.find("\"HeroId\":", pos)) != std::string::npos) {
                const size_t end = h.find('}', pos);
                if (end == std::string::npos) break;
                const std::string chunk = h.substr(pos, end - pos + 1);
                int64_t lv = 1, st = 1;
                json_read_int(chunk, "Level", lv);
                json_read_int(chunk, "Star", st);
                ++heroes_owned;
                if (lv > max_hero_lv) max_hero_lv = static_cast<int32_t>(lv);
                if (st > max_hero_star) max_hero_star = static_cast<int32_t>(st);
                pos = end + 1;
            }
        }
    }
    if (heroes_owned < 1) heroes_owned = 1;

    int32_t max_quality = 1;
    {
        const std::string eq = load_seed("seed_equipment.json");
        size_t pos = 0;
        while ((pos = eq.find("\"Quality\":", pos)) != std::string::npos) {
            const size_t end = eq.find('}', pos);
            if (end == std::string::npos) break;
            int64_t q = 1;
            if (json_read_int(eq.substr(pos, end - pos + 1), "Quality", q) && q > max_quality)
                max_quality = static_cast<int32_t>(q);
            pos = end + 1;
        }
    }

    const int32_t max_chapter = std::max<int32_t>(1, static_cast<int32_t>(max_region - 1));
    kinja::sync_profile_snapshots(state, max_chapter, static_cast<int32_t>(level),
        static_cast<int32_t>(talent_common), static_cast<int32_t>(talent_blue),
        heroes_owned, max_hero_lv, max_hero_star, max_quality);
}

inline std::string build_ui_json(const kinja::ChallengesState& state) {
    kinja::ChallengeUiContext ctx;
    // LanguageType index 0..15 from ConfigTool.CurrentLanguageIndex (8 = Portuguese).
    const int lang_idx = current_game_language();
    ctx.lang = (lang_idx == 8) ? "pt" : "en";
    ctx.lang_idx = lang_idx;
    ctx.reset_in = local_reset_countdown();
    ctx.week_days_left = kinja::week_days_left(local_calendar_day());
    const std::string player = load_seed("seed_player.json");
    const std::string items = load_seed("seed_items.json");
    int64_t coin = 0, diamond = 0;
    json_read_int(player, "Coin", coin);
    json_read_int(player, "Diamond", diamond);
    ctx.gold = std::max<int64_t>(0, coin);
    ctx.gems = std::max<int64_t>(0, diamond);
    ctx.crystals = read_saved_item_qty(items, 40001);
    ctx.keys = read_saved_item_qty(items, 1002);
    return kinja::build_challenges_ui_json(state, ctx);
}

inline bool shop_reopen_after_chest = false;
inline bool suppress_shop_reopen_once = false;
inline int32_t active_overlay_tab = -1;
inline bool suppress_auto_tab_open = false;
inline bool reopen_activities_after_do_open = false;
inline bool in_activity_or_secret_run = false;
inline bool returning_from_activity_run = false;

inline std::string build_shop_ui_json(const char* toast_code = "", const std::string& reveal_json = "") {
    const std::string player = load_seed("seed_player.json");
    const std::string items = load_seed("seed_items.json");
    int64_t coin = 0, diamond = 0;
    json_read_int(player, "Coin", coin);
    json_read_int(player, "Diamond", diamond);
    const int64_t bkey = read_saved_item_qty(items, 1001);
    const int64_t dkey = read_saved_item_qty(items, 1002);
    const int today = local_calendar_day();
    std::string daily_state;
    int64_t last_date = 0;
    if (read_local_text(daily_shop_claim_path(), daily_state)) json_read_int(daily_state, "Date", last_date);
    const bool daily_claimed = (today > 0 && last_date == today);
    std::ostringstream o;
    o << "{\"langIdx\":" << current_game_language()
      << ",\"gold\":" << std::max<int64_t>(0, coin)
      << ",\"gem\":" << std::max<int64_t>(0, diamond)
      << ",\"bkey\":" << bkey
      << ",\"dkey\":" << dkey
      << ",\"crystals\":" << read_saved_item_qty(items, 40001)
      << ",\"spare\":" << spare_blue_crystals()
      << ",\"dailyClaimed\":" << (daily_claimed ? "true" : "false")
      << ",\"toast\":\"" << (toast_code ? toast_code : "") << "\"";
    if (!reveal_json.empty()) o << ",\"reveal\":" << reveal_json;
    o << "}";
    return o.str();
}

// ---- Nova Loja HTML: chest reveal payload (shop.html + chest_open.js) ----

inline std::string managed_utf8(Obj text) {
    if (!text || !api.string_length || !api.string_chars) return "";
    const int32_t length = api.string_length(text);
    if (length <= 0 || length > 4096) return "";
    return kinja::utf16_to_utf8(api.string_chars(text), length);
}

// Original translation of a LanguageCfg key in the current game language (Util.ToTrans).
inline std::string translate_key(const std::string& key, Roots& roots) {
    if (key.empty()) return "";
    static Method to_trans = nullptr;
    if (!to_trans) {
        Klass util_cls = find_class("", "Util");
        to_trans = util_cls ? find_method(util_cls, "ToTrans", {"System.String"}, true) : nullptr;
    }
    if (!to_trans) return "";
    Obj k = roots.retain(api.string_new(key.c_str()));
    if (!k) return "";
    void* args[] = {k};
    Obj translated = nullptr;
    if (!invoke(to_trans, nullptr, args, "Util.ToTrans UI payload", &translated) || !translated) return "";
    roots.retain(translated);
    return managed_utf8(translated);
}

// The same translation for an HTML page. In Arabic, Util.ToTrans gives the letters already joined and in screen order,
// as the original labels need; a browser would turn them around again. The row of the table has the plain text.
inline std::string page_text(const std::string& key, Roots& roots) {
    constexpr int32_t kArabic = 14, kFirstColumn = 4;
    if (key.empty() || current_game_language() != kArabic) return translate_key(key, roots);
    Klass manager = find_class("", "LanguageManager"), array = find_class("System", "Array");
    Method get = manager ? find_method(manager, "GetLanguageCfg", {"System.String"}) : nullptr;
    Method item = array ? find_method(array, "GetValue", {"System.Int32"}) : nullptr;
    Obj self = manager ? singleton(manager, roots) : nullptr, name = roots.retain(api.string_new(key.c_str()));
    Obj row = nullptr, text = nullptr;
    void* args[] = {name};
    if (self && get && item && name && invoke(get, self, args, "LanguageManager.GetLanguageCfg", &row) && row) {
        roots.retain(row);
        Field words = api.class_get_field_from_name(api.object_get_class(row), "languages");
        Obj all = nullptr;
        if (words) api.field_get_value(row, words, &all);
        roots.retain(all);
        int32_t column = kFirstColumn + kArabic;
        void* at[] = {&column};
        if (all && invoke(item, all, at, "Arabic text", &text) && text) {
            roots.retain(text);
            const std::string plain = managed_utf8(text);
            if (!plain.empty()) return plain;
        }
    }
    return translate_key(key, roots);
}

inline bool read_cfg_int(Obj cfg, const char* field, int32_t& out) {
    Field f = cfg ? api.class_get_field_from_name(api.object_get_class(cfg), field) : nullptr;
    if (!f) return false;
    api.field_get_value(cfg, f, &out);
    return true;
}

inline std::string read_cfg_string(Obj cfg, const char* field) {
    Field f = cfg ? api.class_get_field_from_name(api.object_get_class(cfg), field) : nullptr;
    if (!f) return "";
    Obj value = nullptr;
    api.field_get_value(cfg, f, &value);
    return managed_utf8(value);
}

inline Obj config_row(const char* klass, int32_t id, Roots& roots) {
    Klass cls = find_class("", klass);
    Method get_cfg = cls ? find_method(cls, "GetCfg", {"System.Int32"}) : nullptr;
    if (!get_cfg) return nullptr;
    void* args[] = {&id};
    Obj row = nullptr;
    if (!invoke(get_cfg, nullptr, args, std::string(klass) + ".GetCfg UI payload", &row) || !row) return nullptr;
    return roots.retain(row);
}

inline kinja::ChestPrice shop_chest_price(int32_t chest_id) {
    const std::string player = load_seed("seed_player.json");
    const std::string items = load_seed("seed_items.json");
    int64_t coin = 0, diamond = 0;
    json_read_int(player, "Coin", coin);
    json_read_int(player, "Diamond", diamond);
    return kinja::chest_price(chest_id, coin, diamond, read_saved_item_qty(items, 1001),
                              read_saved_item_qty(items, 1002), read_saved_item_qty(items, 1004));
}

inline std::string build_chest_reveal_json(int32_t chest_id, const std::vector<int32_t>& content_ids) {
    static int64_t serial = 0;
    const std::string saved_error = last_error;
    Roots roots;
    std::vector<kinja::RevealReward> rewards;
    for (int32_t content_id : content_ids) {
        kinja::RevealReward r;
        r.id = content_id;
        int32_t type = 0, item_id = 0, quality = 0, count = 1;
        Obj content = config_row("TBContentCfg", content_id, roots);
        if (content) {
            read_cfg_int(content, "type", type);
            read_cfg_int(content, "item_id", item_id);
            read_cfg_int(content, "quality", quality);
            read_cfg_int(content, "count", count);
        }
        r.item_id = item_id;
        r.qty = count > 0 ? count : 1;
        if (type == 1) {
            Obj equip = config_row("EquipCfg", item_id, roots);
            int32_t special = 0;
            if (equip) read_cfg_int(equip, "special", special);
            if (equip) read_cfg_int(equip, "part", r.part);
            r.rarity = kinja::chest_rarity_key(quality, special);
            r.frame = kinja::equip_frame(quality, special);
            r.sprite = kinja::equip_sprite(read_cfg_string(equip, "icon"));
            r.name = page_text(read_cfg_string(equip, "language"), roots);
        } else {
            Obj item = config_row("Item", item_id, roots);
            int32_t item_quality = quality;
            if (item) read_cfg_int(item, "quality", item_quality);
            r.rarity = kinja::quality_rarity_key(item_quality);
            r.sprite = kinja::item_sprite(read_cfg_string(item, "icon"));
            r.name = page_text(read_cfg_string(item, "language"), roots);
        }
        rewards.push_back(r);
    }
    last_error = saved_error;
    return kinja::reveal_json(chest_id, ++serial, rewards, shop_chest_price(chest_id));
}

inline std::mutex play_time_mutex;
inline int64_t session_resume_ms = 0;

inline int64_t steady_now_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

// Folds elapsed foreground seconds into challenges_state.json (preserving sub-second remainder).
// Safe to call from Android UI thread (onPause) or UnityMain (backup open / export): touches only
// challenges_state.json, never IL2CPP/Unity objects.
inline int64_t flush_play_time_locked(bool keep_running) {
    int64_t delta_sec = 0;
    const int64_t now = steady_now_ms();
    if (session_resume_ms > 0 && now > session_resume_ms) {
        const int64_t raw = (now - session_resume_ms) / 1000;
        delta_sec = std::min<int64_t>(raw, 86400);
        session_resume_ms = keep_running ? (session_resume_ms + raw * 1000) : 0;
    } else if (!keep_running) {
        session_resume_ms = 0;
    }
    if (!configured.load() || files_dir.empty()) return 0;
    kinja::ChallengesState st;
    if (!load_state(st)) return 0;
    if (delta_sec > 0) {
        st.play_time_sec = std::max<int64_t>(0, st.play_time_sec) + delta_sec;
        save_state(st);
    }
    return std::max<int64_t>(0, st.play_time_sec);
}

inline void set_app_foreground(bool foreground) {
    std::lock_guard<std::mutex> lock(play_time_mutex);
    if (foreground) {
        if (session_resume_ms == 0) session_resume_ms = steady_now_ms();
    } else {
        flush_play_time_locked(false);
    }
}

inline int64_t flush_and_get_play_time_sec() {
    std::lock_guard<std::mutex> lock(play_time_mutex);
    if (session_resume_ms == 0) session_resume_ms = steady_now_ms();
    return flush_play_time_locked(true);
}

inline std::string build_backup_ui_json() {
    const int64_t play_time_sec = flush_and_get_play_time_sec();
    int64_t max_region = 2, level = 1, coin = 0, diamond = 0;
    json_read_int(load_seed("seed_regions.json"), "MaxRegion", max_region);
    const std::string player = load_seed("seed_player.json");
    json_read_int(player, "Level", level);
    json_read_int(player, "Coin", coin);
    json_read_int(player, "Diamond", diamond);
    int32_t ach_done = 0;
    kinja::ChallengesState st;
    if (load_state(st)) {
        for (int i = 0; i < kinja::kAchievementCount; ++i) ach_done += st.ach_claimed[i];
    }
    const int32_t chapter = std::max<int32_t>(1, static_cast<int32_t>(max_region - 1));
    std::ostringstream o;
    o << "{\"langIdx\":" << current_game_language()
      << ",\"version\":\"" << kinja::kOfflineDisplayVersion << "\""
      << ",\"chapter\":" << chapter
      << ",\"level\":" << std::max<int64_t>(1, level)
      << ",\"achDone\":" << ach_done
      << ",\"achTotal\":" << kinja::total_achievement_tiers()
      << ",\"gold\":" << std::max<int64_t>(0, coin)
      << ",\"gem\":" << std::max<int64_t>(0, diamond)
      << ",\"playTimeSec\":" << play_time_sec << "}";
    return o.str();
}

inline void open_overlay_jni(const char* mode, const std::string& ui_json, int32_t bottom_bar_px,
                             int32_t screen_w, int32_t screen_h,
                             int32_t icon_x, int32_t icon_y, int32_t icon_w, int32_t icon_h) {
    if (!backup_vm || !backup_activity || !challenges_open) {
        LOGE("Overlay WebView JNI contract unavailable");
        return;
    }
    JNIEnv* env = nullptr;
    bool attached = false;
    if (backup_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (backup_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
        attached = true;
    }
    jstring jmode = env->NewStringUTF(mode ? mode : "challenges");
    jstring payload = env->NewStringUTF(ui_json.c_str());
    if (jmode && payload) {
        env->CallStaticVoidMethod(backup_activity, challenges_open, jmode, payload,
            static_cast<jint>(bottom_bar_px), static_cast<jint>(screen_w), static_cast<jint>(screen_h),
            static_cast<jint>(icon_x), static_cast<jint>(icon_y), static_cast<jint>(icon_w), static_cast<jint>(icon_h));
    }
    if (jmode) env->DeleteLocalRef(jmode);
    if (payload) env->DeleteLocalRef(payload);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) backup_vm->DetachCurrentThread();
}

inline void open_backup_modal() {
    open_overlay_jni("backup", build_backup_ui_json(), 0, 0, 0, 0, 0, 0, 0);
}

inline void trigger_game_event(const char* event_field_name, Roots& roots) {
    if (!event_field_name || !*event_field_name) return;
    Klass names_cls = find_class("", "GameEventName");
    Field field = names_cls ? api.class_get_field_from_name(names_cls, event_field_name) : nullptr;
    Obj ev_str = nullptr;
    if (field && api.field_static_get_value) api.field_static_get_value(field, &ev_str);
    if (!ev_str) return;
    roots.retain(ev_str);
    Klass mgr_cls = find_class("", "EventManager");
    Obj mgr = mgr_cls ? singleton(mgr_cls, roots) : nullptr;
    Method trigger = mgr_cls ? find_method(mgr_cls, "TriggerEvent", {"System.String"}) : nullptr;
    if (mgr && trigger) {
        void* args[] = {ev_str};
        invoke(trigger, mgr, args, "EventManager.TriggerEvent");
    }
}

inline std::string build_settings_ui_json() {
    const std::string saved_error = last_error;
    Roots roots;
    int32_t sound_pct = 100, music_pct = 100, sens_pct = 33;
    auto read_float_pct = [&](Obj target, Method getter, const char* label, int32_t fallback) -> int32_t {
        if (!target || !getter) return fallback;
        Obj boxed = nullptr;
        if (!invoke(getter, target, nullptr, label, &boxed) || !boxed) return fallback;
        roots.retain(boxed);
        auto* raw = static_cast<float*>(api.object_unbox(boxed));
        if (!raw || !std::isfinite(*raw)) return fallback;
        int32_t pct = static_cast<int32_t>(std::lround(*raw * 100.0f));
        return std::max<int32_t>(0, std::min<int32_t>(100, pct));
    };
    Klass audio_cls = find_class("", "AudioManager");
    Obj audio = audio_cls ? singleton(audio_cls, roots) : nullptr;
    if (audio) {
        sound_pct = read_float_pct(audio, find_method(audio_cls, "get_SoundVolume", {}), "AudioManager.get_SoundVolume", 100);
        music_pct = read_float_pct(audio, find_method(audio_cls, "get_MusicVolume", {}), "AudioManager.get_MusicVolume", 100);
    }
    Klass pdm_cls = find_class("", "PlayerDataManager");
    Obj pdm = pdm_cls ? singleton(pdm_cls, roots) : nullptr;
    if (pdm) {
        sens_pct = read_float_pct(pdm, find_method(pdm_cls, "get_OperationSensitivity", {}), "PlayerDataManager.get_OperationSensitivity", 33);
    }
    last_error = saved_error;
    std::ostringstream o;
    o << "{\"langIdx\":" << current_game_language()
      << ",\"version\":\"" << kinja::kOfflineDisplayVersion << "\""
      << ",\"sound\":" << sound_pct
      << ",\"music\":" << music_pct
      << ",\"sensitivity\":" << sens_pct << "}";
    return o.str();
}

inline void refresh_all_ui_labels_for_language(Roots& roots) {
    Klass obj_cls = find_class("UnityEngine", "Object");
    Klass label_cls = find_class("", "UILabel");
    Klass arr_cls = find_class("System", "Array");
    Klass str_cls = find_class("System", "String");
    Klass font_cls = find_class("", "UIFontCarrier");
    Klass lang_mgr_cls = find_class("", "LanguageManager");
    Klass util_cls = find_class("", "Util");
    if (!obj_cls || !label_cls || !arr_cls || !str_cls || !util_cls) return;

    Method find_objs = find_method(obj_cls, "FindObjectsOfType", {"System.Type", "System.Boolean"}, true);
    Method arr_len = find_method(arr_cls, "get_Length", {});
    Method arr_get = find_method(arr_cls, "GetValue", {"System.Int32"});
    Method is_null_empty = find_method(str_cls, "IsNullOrEmpty", {"System.String"}, true);
    Method to_trans = find_method(util_cls, "ToTrans", {"System.String"}, true);
    Method set_text = find_method(label_cls, "set_text", {"System.String"});
    Field lang_key_field = api.class_get_field_from_name(label_cls, "mLanguageKey");
    if (!find_objs || !arr_len || !arr_get || !is_null_empty || !to_trans || !set_text || !lang_key_field) return;

    Obj font_carrier = nullptr;
    Method update_font = nullptr;
    if (font_cls) {
        Method get_font = find_method(font_cls, "get_Instance", {}, true);
        update_font = find_method(font_cls, "UpdateFontWithLanguage", {"UILabel"});
        if (get_font && invoke(get_font, nullptr, nullptr, "UIFontCarrier.get_Instance", &font_carrier) && font_carrier) {
            roots.retain(font_carrier);
        }
    }
    Obj lang_mgr = lang_mgr_cls ? singleton(lang_mgr_cls, roots) : nullptr;
    Method has_pattern = lang_mgr_cls ? find_method(lang_mgr_cls, "HasPattern", {"System.String"}) : nullptr;

    Obj label_type = roots.retain(api.type_get_object(api.class_get_type(label_cls)));
    if (!label_type) return;
    bool include_inactive = true;
    void* find_args[] = {label_type, &include_inactive};
    Obj labels_arr = nullptr;
    if (!invoke(find_objs, nullptr, find_args, "Object.FindObjectsOfType UILabel", &labels_arr) || !labels_arr) return;
    roots.retain(labels_arr);

    Obj len_box = nullptr;
    if (!invoke(arr_len, labels_arr, nullptr, "UILabel[].get_Length", &len_box) || !len_box) return;
    roots.retain(len_box);
    int32_t count = *static_cast<int32_t*>(api.object_unbox(len_box));
    int32_t updated = 0;
    for (int32_t i = 0; i < count; ++i) {
        Roots iter_roots;
        void* idx_args[] = {&i};
        Obj label = nullptr;
        if (!invoke(arr_get, labels_arr, idx_args, "UILabel[].GetValue", &label) || !label) continue;
        iter_roots.retain(label);
        if (font_carrier && update_font) {
            void* f_args[] = {label};
            invoke(update_font, font_carrier, f_args, "UIFontCarrier.UpdateFontWithLanguage");
        }
        Obj key_str = nullptr;
        api.field_get_value(label, lang_key_field, &key_str);
        if (!key_str) continue;
        iter_roots.retain(key_str);
        void* k_args[] = {key_str};
        Obj empty_box = nullptr;
        if (!invoke(is_null_empty, nullptr, k_args, "String.IsNullOrEmpty", &empty_box) || !empty_box) continue;
        iter_roots.retain(empty_box);
        if (*static_cast<uint8_t*>(api.object_unbox(empty_box))) continue;
        if (lang_mgr && has_pattern) {
            Obj pat_box = nullptr;
            if (invoke(has_pattern, lang_mgr, k_args, "LanguageManager.HasPattern", &pat_box) && pat_box) {
                iter_roots.retain(pat_box);
                if (*static_cast<uint8_t*>(api.object_unbox(pat_box))) continue;
            }
        }
        Obj translated = nullptr;
        if (invoke(to_trans, nullptr, k_args, "Util.ToTrans", &translated) && translated) {
            iter_roots.retain(translated);
            void* t_args[] = {translated};
            if (invoke(set_text, label, t_args, "UILabel.set_text")) ++updated;
        }
    }
    LOGI("Settings language refresh updated %d/%d UILabels", updated, count);
}

inline void open_settings_modal() {
    open_overlay_jni("settings", build_settings_ui_json(), 0, 0, 0, 0, 0, 0, 0);
}

inline void on_setting_click(Obj /*self*/, Obj /*go*/, Method /*method*/) {
    const std::string saved_error = last_error;
    open_settings_modal();
    last_error = saved_error;
}

inline void close_overlay_jni(bool animated) {
    if (!backup_vm || !backup_activity || !challenges_close) return;
    JNIEnv* env = nullptr;
    bool attached = false;
    if (backup_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (backup_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
        attached = true;
    }
    env->CallStaticVoidMethod(backup_activity, challenges_close, static_cast<jboolean>(animated ? JNI_TRUE : JNI_FALSE));
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) backup_vm->DetachCurrentThread();
}

// Tap on the Celestial special: our own sound (assets/ui/energy.wav), at the game's sound volume.
// The 1.9.1 runtime has no AudioClip.Create, so Android plays it.
inline void play_special_sound() {
    if (!backup_vm || !backup_activity || !special_sound) return;
    const std::string saved_error = last_error;
    Roots roots;
    Klass audio_cls = find_class("", "AudioManager");
    Obj audio = audio_cls ? singleton(audio_cls, roots) : nullptr;
    Method get = audio_cls ? find_method(audio_cls, "get_SoundVolume", {}) : nullptr;
    Obj boxed = nullptr;
    float volume = 0;
    if (audio && get && invoke(get, audio, nullptr, "AudioManager.get_SoundVolume special", &boxed) && boxed)
        volume = *static_cast<float*>(api.object_unbox(boxed));
    last_error = saved_error;
    if (!(volume > 0)) return;
    JNIEnv* env = nullptr;
    bool attached = false;
    if (backup_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (backup_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
        attached = true;
    }
    env->CallStaticVoidMethod(backup_activity, special_sound, static_cast<jfloat>(std::min(volume, 1.0f)));
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) backup_vm->DetachCurrentThread();
}

inline const char* tab_title_for_language(int lang) {
    // ConfigTool.CurrentLanguageIndex 0..15:
    // zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr
    static const char* const kTitles[16] = {
        "挑战", "挑戰", "Challenges", "도전", "チャレンジ", "Aufgaben", "Défis", "Desafíos",
        "Desafios", "Задания", "Sfide", "Tantangan", "ท้าทาย", "Thử thách", "التحديات", "Görevler"
    };
    return (lang >= 0 && lang < 16) ? kTitles[lang] : kTitles[2];
}

inline uint32_t challenges_icon_tex_handle = 0;

inline std::string base64_encode(const std::string& in) {
    static const char kTbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((in.size() + 2) / 3) * 4);
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(kTbl[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(kTbl[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

inline Obj load_challenges_icon_texture(Roots& roots) {
    if (challenges_icon_tex_handle) {
        Obj cached = api.gchandle_get_target(challenges_icon_tex_handle);
        if (cached) return roots.retain(cached);
        api.gchandle_free(challenges_icon_tex_handle);
        challenges_icon_tex_handle = 0;
    }
    if (!api.object_new) return nullptr;
    const std::string png = read_asset("ui/icon_challenges.png");
    if (png.empty()) return nullptr;
    const std::string b64 = base64_encode(png);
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
    if (!b64_str || !invoke(from_b64, nullptr, b64_args, "Convert.FromBase64String icon", &bytes) || !bytes) return nullptr;
    roots.retain(bytes);
    Obj tex = roots.retain(api.object_new(tex2d_cls));
    if (!tex) return nullptr;
    int32_t w = 2, h = 2;
    void* ctor_args[] = {&w, &h};
    if (!invoke(tex_ctor, tex, ctor_args, "Texture2D.ctor icon")) return nullptr;
    void* load_args[] = {tex, bytes};
    Obj ok_box = nullptr;
    if (!invoke(load_img, nullptr, load_args, "ImageConversion.LoadImage icon", &ok_box) || !ok_box) return nullptr;
    roots.retain(ok_box);
    if (!*static_cast<uint8_t*>(api.object_unbox(ok_box))) return nullptr;
    challenges_icon_tex_handle = api.gchandle_new(tex, false);
    LOGI("Loaded custom challenges shield-scroll Texture2D (%zu PNG bytes)", png.size());
    return tex;
}

inline bool has_claimable_rewards(const kinja::ChallengesState& state) {
    return kinja::claimable_daily_count(state) + kinja::claimable_weekly_count(state) + kinja::claimable_achievement_count(state) > 0;
}

inline void update_challenges_red_dot(Obj main_panel, const kinja::ChallengesState* opt_state = nullptr) {
    const std::string saved_error = last_error;
    Roots roots;
    if (!main_panel) {
        Klass main_cls = find_class("", "UIMainPanel");
        Method get_inst = main_cls ? find_method(main_cls, "get_Instance", {}) : nullptr;
        if (!get_inst || !invoke(get_inst, nullptr, nullptr, "UIMainPanel.get_Instance red dot", &main_panel) || !main_panel) {
            last_error = saved_error;
            return;
        }
        roots.retain(main_panel);
    }
    kinja::ChallengesState loaded;
    const kinja::ChallengesState* st = opt_state;
    if (!st) {
        if (!load_state(loaded)) { last_error = saved_error; return; }
        kinja::ensure_daily_day(loaded, local_calendar_day());
        sync_from_saves(loaded);
        st = &loaded;
    }
    const bool show = has_claimable_rewards(*st);
    backup_ui::Ui ui;
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), main_panel, nullptr, "Red dot root");
    Obj tog_t = root ? ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/togActivity") : nullptr;
    if (tog_t) {
        // Same badge as the other bottom tabs: a copy of the Shop tab's native red dot
        // (tabShop/togShop/RedPoint at (30, 30), child point: sprite red_point_new 40x44,
        // pivot BottomLeft, depth 101). The tab's own RedPoint lives under the original imgIcon,
        // which the custom challenges icon hides. Until v2.4.14 this was a hand-made red_point
        // 46x46 sprite, visibly different from the Shop/Hero/Talent badges (user report).
        // Only the point sprite is copied, not the RedPoint object with its game script.
        Obj red_t = ui.find(tog_t, "OfflineChallengesRed");
        Obj red_go = red_t ? ui.go(red_t) : nullptr;
        if (!red_go) {
            Obj shop_point_t = root ? ui.find(root, "Content/Tab/Bottom/TogLineup/tabShop/togShop/RedPoint/point") : nullptr;
            Obj tog_go = ui.go(tog_t);
            if (shop_point_t && tog_go) {
                red_go = ui.clone(tog_go, ui.go(shop_point_t), "OfflineChallengesRed");
                if (red_go && !ui.position(red_go, 30.0f, 30.0f)) red_go = nullptr;
            }
            if (!red_go) LOGE("Challenges red dot: Shop tab badge not found to copy");
        }
        if (red_go) ui.active(red_go, show);
    }
    last_error = saved_error;
}

inline void apply_tab_icon_and_label(Obj main_panel) {
    if (!main_panel) return;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), main_panel, nullptr, "Challenges tab root");
    if (!root) { last_error = saved_error; return; }
    // Inactive tab icon: prefer custom shield-scroll PNG via UITexture; fallback to cup sprite.
    Obj tog_t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/togActivity");
    Obj inactive_t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/togActivity/imgIcon");
    Obj inactive_go = inactive_t ? ui.go(inactive_t) : nullptr;
    bool custom_applied = false;
    if (tog_t) {
        Obj custom_t = ui.find(tog_t, "OfflineChallengesIcon");
        if (custom_t) {
            custom_applied = true;
            if (inactive_go) ui.active(inactive_go, false);
        } else {
            Roots roots;
            Obj tex = load_challenges_icon_texture(roots);
            Klass uitex_cls = find_class("", "UITexture");
            Method set_tex = uitex_cls ? find_method(uitex_cls, "set_mainTexture", {"UnityEngine.Texture"}) : nullptr;
            Method set_depth = ui.widget ? find_method(ui.widget, "set_depth", {"System.Int32"}) : nullptr;
            Obj tog_go = ui.go(tog_t);
            if (tex && uitex_cls && set_tex && set_depth && tog_go) {
                Obj custom_go = ui.child(tog_go, "OfflineChallengesIcon");
                Obj uitex = custom_go ? ui.add_component(custom_go, uitex_cls) : nullptr;
                if (uitex) {
                    int32_t depth = 10;
                    void* t_args[] = {tex};
                    void* d_args[] = {&depth};
                    if (ui.run(set_tex, uitex, t_args, "UITexture.set_mainTexture icon") &&
                        ui.run(set_depth, uitex, d_args, "UITexture.set_depth icon")) {
                        ui.dimensions(uitex, 136, 136);
                        ui.position(custom_go, 2.0f, 6.0f, 0.0f);
                        ui.active(custom_go, true);
                        if (inactive_go) ui.active(inactive_go, false);
                        custom_applied = true;
                    }
                }
            }
        }
    }
    if (!custom_applied && inactive_go && ui.sprite_name(inactive_go, "cup")) {
        Obj w = ui.comp(inactive_go, ui.widget);
        if (w) ui.dimensions(w, 124, 138);
        ui.position(inactive_go, 2.0f, 60.0f, 0.0f);
    }
    // Active state icon is rendered by the floating ImageView above the WebView so it pops out cleanly without duplicating.
    Obj active_t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/Enable/imgIcon (4)");
    Obj active_go = active_t ? ui.go(active_t) : nullptr;
    if (active_go) ui.active(active_go, false);
    Obj lbl_t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/Enable/txtFunc (1)");
    Obj lbl_go = lbl_t ? ui.go(lbl_t) : nullptr;
    Obj lbl_w = lbl_go ? ui.comp(lbl_go, ui.label) : nullptr;
    if (lbl_w) {
        ui.text(lbl_w, tab_title_for_language(current_game_language()), 34);
    }
    update_challenges_red_dot(main_panel);
    last_error = saved_error;
}

inline void hide_shop_active_icon(Obj main_panel) {
    if (!main_panel) return;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), main_panel, nullptr, "Shop tab root");
    if (root) {
        Obj t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabShop/Enable/imgIcon (1)");
        Obj go = t ? ui.go(t) : nullptr;
        if (go) ui.active(go, false);
    }
    last_error = saved_error;
}

inline void measure_tab_layout_px(Obj main_panel, const char* bar_path, const char* icon_path, bool align_right,
                                  int32_t& out_bottom_px, int32_t& out_screen_w, int32_t& out_screen_h,
                                  int32_t& out_icon_x, int32_t& out_icon_y, int32_t& out_icon_w, int32_t& out_icon_h) {
    out_bottom_px = out_screen_w = out_screen_h = 0;
    out_icon_x = out_icon_y = out_icon_w = out_icon_h = 0;
    const std::string saved_error = last_error;
    Roots roots;
    Klass screen_cls = find_class("UnityEngine", "Screen");
    Method get_w = screen_cls ? find_method(screen_cls, "get_width", {}) : nullptr;
    Method get_h = screen_cls ? find_method(screen_cls, "get_height", {}) : nullptr;
    Obj w_box = nullptr, h_box = nullptr;
    if (get_w && invoke(get_w, nullptr, nullptr, "Screen.get_width", &w_box) && w_box) {
        roots.retain(w_box);
        if (void* p = api.object_unbox(w_box)) out_screen_w = *static_cast<int32_t*>(p);
    }
    if (get_h && invoke(get_h, nullptr, nullptr, "Screen.get_height", &h_box) && h_box) {
        roots.retain(h_box);
        if (void* p = api.object_unbox(h_box)) out_screen_h = *static_cast<int32_t*>(p);
    }
    if (out_screen_h <= 0) { last_error = saved_error; return; }

    if (main_panel) {
        backup_ui::Ui ui;
        Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), main_panel, nullptr, "Bottom bar root");
        Klass cam_cls = find_class("UnityEngine", "Camera");
        Klass array_cls = find_class("System", "Array");
        // Must resolve override on UIWidget (UIRect.get_worldCorners is abstract; runtime_invoke does not virtual-dispatch it).
        Method get_corners = ui.widget ? find_method(ui.widget, "get_worldCorners", {}, true) : nullptr;
        Method get_layer = ui.game ? find_method(ui.game, "get_layer", {}, true) : nullptr;
        Method find_cam = ui.tools ? find_method(ui.tools, "FindCameraForLayer", {"System.Int32"}) : nullptr;
        Method world_to_screen = cam_cls ? find_method(cam_cls, "WorldToScreenPoint", {"UnityEngine.Vector3"}) : nullptr;
        Method arr_get = array_cls ? find_method(array_cls, "GetValue", {"System.Int32"}) : nullptr;

        auto project_widget_corners = [&](const char* path, UnityVector3& out_bl, UnityVector3& out_tr) -> bool {
            Obj t = root ? ui.find(root, path) : nullptr;
            Obj go = t ? ui.go(t) : nullptr;
            Obj w = go ? ui.comp(go, ui.widget) : nullptr;
            if (!go || !w || !get_corners || !get_layer || !find_cam || !world_to_screen || !arr_get) return false;
            Obj corners = ui.call(get_corners, w, nullptr, "widget.get_worldCorners");
            Obj layer_box = ui.call(get_layer, go, nullptr, "widget.get_layer");
            if (!corners || !layer_box) return false;
            int32_t layer = *static_cast<int32_t*>(api.object_unbox(layer_box));
            void* cam_args[] = {&layer};
            Obj cam = ui.call(find_cam, nullptr, cam_args, "NGUITools.FindCameraForLayer");
            if (!cam) return false;
            int32_t idx0 = 0, idx2 = 2; // 0 = bottom-left, 2 = top-right
            void* a0[] = {&idx0};
            void* a2[] = {&idx2};
            Obj c0 = ui.call(arr_get, corners, a0, "worldCorners[0]");
            Obj c2 = ui.call(arr_get, corners, a2, "worldCorners[2]");
            if (!c0 || !c2) return false;
            UnityVector3 w0 = *static_cast<UnityVector3*>(api.object_unbox(c0));
            UnityVector3 w2 = *static_cast<UnityVector3*>(api.object_unbox(c2));
            void* p0[] = {&w0};
            void* p2[] = {&w2};
            Obj s0 = ui.call(world_to_screen, cam, p0, "WorldToScreenPoint[0]");
            Obj s2 = ui.call(world_to_screen, cam, p2, "WorldToScreenPoint[2]");
            if (!s0 || !s2) return false;
            out_bl = *static_cast<UnityVector3*>(api.object_unbox(s0));
            out_tr = *static_cast<UnityVector3*>(api.object_unbox(s2));
            return true;
        };

        UnityVector3 bar_bl{}, bar_tr{};
        int32_t bar_w = 0, bar_h = 0;
        if (project_widget_corners(bar_path, bar_bl, bar_tr)) {
            int32_t measured = static_cast<int32_t>(std::lround(bar_tr.y));
            if (measured > 20 && measured < out_screen_h / 3) out_bottom_px = measured - 2;
            bar_w = static_cast<int32_t>(std::lround(bar_tr.x - bar_bl.x));
            bar_h = static_cast<int32_t>(std::lround(bar_tr.y - bar_bl.y));
        }
        // Compute active tab icon rect from the static bar plate height and final 1.9.1 active plate center
        // (284 / 1080 = 26.3% width -> center at 13.15% left for Shop, 86.85% right for Challenges; immune to ResetTab tween).
        (void)icon_path;
        if (bar_h > 20 && out_screen_w > 100) {
            int32_t icon_sz = static_cast<int32_t>(std::lround(bar_h * 0.68));
            int32_t cx = align_right
                ? static_cast<int32_t>(std::lround(out_screen_w * 0.8685))
                : static_cast<int32_t>(std::lround(out_screen_w * 0.1315));
            int32_t ix = cx - icon_sz / 2;
            int32_t iy = static_cast<int32_t>(std::lround(out_screen_h - bar_tr.y - bar_h * 0.14));
            if (icon_sz > 10 && icon_sz < out_screen_w / 2) {
                out_icon_x = ix;
                out_icon_y = iy;
                out_icon_w = icon_sz;
                out_icon_h = icon_sz;
                LOGI("Computed active tab icon rect=(%d,%d %dx%d) bar=%dx%d bottom=%d screen=%dx%d",
                     ix, iy, icon_sz, icon_sz, bar_w, bar_h, out_bottom_px, out_screen_w, out_screen_h);
            }
        }
    }

    if (out_bottom_px <= 0) {
        out_bottom_px = static_cast<int32_t>((static_cast<int64_t>(out_screen_h) * 82) / 1000);
    }
    last_error = saved_error;
}

inline void switch_panel_to_main_tab(Obj main_panel);

inline void return_to_main_tab() {
    switch_panel_to_main_tab(nullptr);
}

inline void on_reset_tab(Obj self, Obj go, int32_t cur_tab_index, Method method) {
    if (original_main_panel_reset_tab) {
        original_main_panel_reset_tab(self, go, cur_tab_index, method);
    }
    if ((active_overlay_tab == 4 && cur_tab_index != 4) ||
        (active_overlay_tab == 0 && cur_tab_index != 0)) {
        active_overlay_tab = -1;
        shop_reopen_after_chest = false;
        close_overlay_jni(true);
    }
    update_challenges_red_dot(self);
}

inline void open_shop_for_panel(Obj main_panel, bool instant = false) {
    if (!main_panel) return;
    hide_shop_active_icon(main_panel);
    active_overlay_tab = 0;
    int32_t bottom_px = 0, screen_w = 0, screen_h = 0;
    int32_t icon_x = 0, icon_y = 0, icon_w = 0, icon_h = 0;
    measure_tab_layout_px(main_panel,
        "Content/Tab/Bottom/TogLineup/tabShop/Enable",
        "Content/Tab/Bottom/TogLineup/tabShop/Enable/imgIcon (1)", false,
        bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
    open_overlay_jni(instant ? "shop_instant" : "shop", build_shop_ui_json(), bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
}

inline void switch_panel_to_main_tab(Obj main_panel) {
    const std::string saved_error = last_error;
    Roots roots;
    Klass main_cls = find_class("", "UIMainPanel");
    Obj inst = main_panel;
    if (!inst && main_cls) {
        Method get_inst = find_method(main_cls, "get_Instance", {});
        if (get_inst && invoke(get_inst, nullptr, nullptr, "UIMainPanel.get_Instance", &inst) && inst) {
            roots.retain(inst);
        }
    }
    if (inst && main_cls) {
        // SelectMainTab(2) resolves the real internal togMain GameObject from UIMainPanel's
        // tab array and invokes OnClickMain(togMain) without hiding the parent tabMain container.
        Method select_tab = nullptr;
        for (void* it = nullptr; Method m = api.class_get_methods(main_cls, &it);) {
            if (std::strcmp(api.method_get_name(m), "SelectMainTab") == 0 &&
                api.method_get_param_count(m) == 1) {
                select_tab = m;
                break;
            }
        }
        if (select_tab) {
            int32_t main_tab_index = 2;
            void* args[] = {&main_tab_index};
            invoke(select_tab, inst, args, "UIMainPanel.SelectMainTab(2) restore Battle tab");
        } else {
            Method on_main = find_method(main_cls, "OnClickMain", {"UnityEngine.GameObject"});
            if (on_main) {
                Obj null_go = nullptr;
                void* args[] = {null_go};
                invoke(on_main, inst, args, "UIMainPanel.OnClickMain fallback restore Battle tab");
            }
        }
    }
    last_error = saved_error;
}

inline void on_shop_tab_click(Obj self, Obj go, Method /*method*/) {
    if (suppress_auto_tab_open) {
        switch_panel_to_main_tab(self);
        return;
    }
    const std::string saved_error = last_error;
    shop_reopen_after_chest = false;
    suppress_shop_reopen_once = false;
    Roots roots;
    sync_shop_daily_red_point(roots);
    if (original_main_panel_reset_tab && self && go) {
        original_main_panel_reset_tab(self, go, 0, nullptr);
    }
    open_shop_for_panel(self, false);
    last_error = saved_error;
}

inline void reopen_shop_if_pending() {
    if (suppress_shop_reopen_once) {
        suppress_shop_reopen_once = false;
        return;
    }
    if (!shop_reopen_after_chest) return;
    shop_reopen_after_chest = false;
    const std::string saved_error = last_error;
    Roots roots;
    Klass main_cls = find_class("", "UIMainPanel");
    Method get_inst = main_cls ? find_method(main_cls, "get_Instance", {}) : nullptr;
    Obj inst = nullptr;
    if (get_inst && invoke(get_inst, nullptr, nullptr, "UIMainPanel.get_Instance reopen shop", &inst) && inst) {
        roots.retain(inst);
        open_shop_for_panel(inst, true);
    }
    last_error = saved_error;
}

inline void on_tab_click(Obj self, Obj go, Method /*method*/) {
    if (suppress_auto_tab_open) {
        switch_panel_to_main_tab(self);
        return;
    }
    const std::string saved_error = last_error;
    shop_reopen_after_chest = false;
    apply_tab_icon_and_label(self);
    if (original_main_panel_reset_tab && self && go) {
        original_main_panel_reset_tab(self, go, 4, nullptr);
    }
    active_overlay_tab = 4;
    kinja::ChallengesState state;
    if (!load_state(state)) {
        LOGE("Challenges open failed: %s", last_error.c_str());
        last_error = saved_error;
        return;
    }
    const std::string before = kinja::serialize_challenges_state(state);
    kinja::ensure_daily_day(state, local_calendar_day());
    sync_from_saves(state);
    if (kinja::serialize_challenges_state(state) != before) {
        if (!save_state(state)) LOGE("Challenges sync save failed: %s", last_error.c_str());
    }
    int32_t bottom_px = 0, screen_w = 0, screen_h = 0;
    int32_t icon_x = 0, icon_y = 0, icon_w = 0, icon_h = 0;
    measure_tab_layout_px(self,
        "Content/Tab/Bottom/TogLineup/tabActivity/Enable",
        "Content/Tab/Bottom/TogLineup/tabActivity/Enable/imgIcon (4)", true,
        bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
    open_overlay_jni("challenges", build_ui_json(state), bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
    last_error = saved_error;
}

inline void play_ui_sound(const char* sound_name) {
    if (!sound_name || !*sound_name) return;
    const std::string saved_error = last_error;
    Roots roots;
    Klass audio_cls = find_class("", "AudioManager");
    Obj audio = audio_cls ? singleton(audio_cls, roots) : nullptr;
    Method play = audio_cls ? find_method(audio_cls, "PlaySound", {"System.String", "System.Boolean"}) : nullptr;
    if (audio && play) {
        Obj name_str = roots.retain(api.string_new(sound_name));
        bool same_replay = true;
        if (name_str) {
            void* args[] = {name_str, &same_replay};
            invoke(play, audio, args, "AudioManager.PlaySound UI");
        }
    }
    last_error = saved_error;
}

inline std::string handle_action_unity(int32_t action, int32_t arg) {
    if (action == 98) {
        play_ui_sound("audio_button");
        return "";
    }
    if (action == 99) {
        active_overlay_tab = -1;
        shop_reopen_after_chest = false;
        return_to_main_tab();
        return "";
    }
    // Shop actions (101: buy chest, 102: daily gold, 103: gem-to-gold exchange)
    if (action == 101) {
        // Nova Loja HTML: buy without leaving the WebView; the reveal plays in chest_open.js.
        const std::string saved_error = last_error;
        const bool is_bronze = (arg == 101 || arg == 1010);
        const kinja::ChestPrice price = shop_chest_price(arg);
        if (!price.known) {
            last_error = saved_error;
            return build_shop_ui_json();
        }
        if (!price.affordable) {
            last_error = saved_error;
            return build_shop_ui_json(is_bronze ? "no_gold" : "no_gem");
        }
        Roots roots;
        Klass shop_cls = find_class("", "ShopManager");
        Obj shop = shop_cls ? singleton(shop_cls, roots) : nullptr;
        if (!shop) {
            LOGE("Shop HTML chest buy failed: ShopManager singleton unavailable");
            last_error = saved_error;
            return build_shop_ui_json("buy_fail");
        }
        shop_reopen_after_chest = false;
        std::vector<int32_t> content_ids;
        if (!html_buy_treasure_chest(shop, arg, content_ids) || content_ids.empty()) {
            LOGE("Shop HTML chest buy refused chest=%d: %s", arg, last_error.c_str());
            last_error = saved_error;
            return build_shop_ui_json("buy_fail");
        }
        const std::string reveal = build_chest_reveal_json(arg, content_ids);
        LOGI("Shop HTML chest reveal chest=%d rewards=%zu", arg, content_ids.size());
        last_error = saved_error;
        return build_shop_ui_json("", reveal);
    }
    if (action == 102) {
        const std::string saved_error = last_error;
        Roots roots;
        const bool ok = perform_shop_daily_claim(nullptr, roots);
        if (ok) {
            record_shop_daily();
            play_ui_sound("audio_qianbi");
        }
        last_error = saved_error;
        return build_shop_ui_json(ok ? "daily_ok" : "");
    }
    if (action == 103) {
        const std::string saved_error = last_error;
        const int cost = (arg == 2) ? 500 : 100;
        const int reward = (arg == 2) ? 118888 : 20000;
        const char* cfg_key = (arg == 2) ? "diamond_buy_huge_coin" : "diamond_buy_lot_coin";
        int64_t diamond = 0;
        json_read_int(load_seed("seed_player.json"), "Diamond", diamond);
        if (diamond < cost) {
            last_error = saved_error;
            return build_shop_ui_json("no_gem");
        }
        Roots roots;
        const bool ok = perform_shop_coin_exchange(cfg_key, reward, cost, roots);
        if (ok) play_ui_sound("audio_qianbi");
        last_error = saved_error;
        return build_shop_ui_json(ok ? "ex_ok" : "");
    }
    if (action == 104) {  // spare blue crystals -> hero manuals; arg = how many, 0 = all the spare ones
        const std::string saved_error = last_error;
        Roots roots;
        const bool ok = trade_spare_crystals(arg, roots);
        if (ok) play_ui_sound("audio_qianbi");
        else LOGE("Crystal trade refused: %s", last_error.c_str());
        last_error = saved_error;
        return build_shop_ui_json(ok ? "cr_ok" : "");
    }
    // Backup export action (201): capture preferences on UnityMain and hand off to Android SAF.
    if (action == 201) {
        const std::string saved_error = last_error;
        flush_and_get_play_time_sec();
        std::string prefs;
        if (logical_backup_preferences(prefs)) {
            const std::string payload = "2\n" + prefs;
            backup_java(backup_action, &payload);
        } else {
            const std::string payload = std::string("4\n") +
                kinja::backup_text(kinja::BackupText::kCaptureFailed, current_game_language());
            backup_java(backup_action, &payload);
        }
        last_error = saved_error;
        return "";
    }
    // Settings actions (301: sound, 302: music, 303: sensitivity, 304: language, 305: open backup)
    if (action == 301 || action == 302) {
        const std::string saved_error = last_error;
        const int32_t pct = std::max<int32_t>(0, std::min<int32_t>(100, arg));
        float vol = static_cast<float>(pct) / 100.0f;
        Roots roots;
        Klass audio_cls = find_class("", "AudioManager");
        Obj audio = audio_cls ? singleton(audio_cls, roots) : nullptr;
        Method setter = audio_cls ? find_method(audio_cls, action == 301 ? "set_SoundVolume" : "set_MusicVolume", {"System.Single"}) : nullptr;
        if (audio && setter) {
            void* args[] = {&vol};
            invoke(setter, audio, args, action == 301 ? "AudioManager.set_SoundVolume" : "AudioManager.set_MusicVolume");
        }
        if (action == 301 && pct > 0) play_ui_sound("audio_button");
        last_error = saved_error;
        return "";
    }
    if (action == 303) {
        const std::string saved_error = last_error;
        const int32_t pct = std::max<int32_t>(0, std::min<int32_t>(100, arg));
        float sens = static_cast<float>(pct) / 100.0f;
        Roots roots;
        Klass pdm_cls = find_class("", "PlayerDataManager");
        Obj pdm = pdm_cls ? singleton(pdm_cls, roots) : nullptr;
        Method setter = pdm_cls ? find_method(pdm_cls, "set_OperationSensitivity", {"System.Single"}) : nullptr;
        if (pdm && setter) {
            void* args[] = {&sens};
            invoke(setter, pdm, args, "PlayerDataManager.set_OperationSensitivity");
            trigger_game_event("OnSensitivityUpdate", roots);
        }
        last_error = saved_error;
        return "";
    }
    if (action == 304) {
        const std::string saved_error = last_error;
        if (arg >= 0 && arg < 16) {
            int32_t lang = arg;
            Roots roots;
            Klass cfg_cls = find_class("", "ConfigTool");
            Field lang_field = cfg_cls ? api.class_get_field_from_name(cfg_cls, "CurrentLanguageIndex") : nullptr;
            if (lang_field && api.field_static_set_value && type_name(api.field_get_type(lang_field)) == "System.Int32") {
                api.field_static_set_value(lang_field, &lang);
            }
            Klass prefs_cls = find_class("UnityEngine", "PlayerPrefs");
            Method set_int = prefs_cls ? find_method(prefs_cls, "SetInt", {"System.String", "System.Int32"}, true) : nullptr;
            Method save_prefs = prefs_cls ? find_method(prefs_cls, "Save", {}, true) : nullptr;
            if (set_int) {
                Obj key = roots.retain(api.string_new("game_language"));
                if (key) {
                    void* args[] = {key, &lang};
                    invoke(set_int, nullptr, args, "PlayerPrefs.SetInt game_language");
                    if (save_prefs) invoke(save_prefs, nullptr, nullptr, "PlayerPrefs.Save game_language");
                }
            }
            refresh_all_ui_labels_for_language(roots);
            trigger_game_event("ChangeLanguage", roots);
            trigger_game_event("OnGetRandomShopList", roots);
            Klass main_cls = find_class("", "UIMainPanel");
            Method get_inst = main_cls ? find_method(main_cls, "get_Instance", {}) : nullptr;
            Obj main_inst = nullptr;
            if (get_inst && invoke(get_inst, nullptr, nullptr, "UIMainPanel.get_Instance lang refresh", &main_inst) && main_inst) {
                roots.retain(main_inst);
                apply_tab_icon_and_label(main_inst);
                backup_ui::initialize(main_inst);
            }
            // The Pacts label under the Home side icon is native text, not a language key:
            // redraw it in the new language (refresh_all_ui_labels_for_language skips it).
            pacts_rt::refresh_home_badge();
            const std::string lang_payload = "5\n" + std::to_string(lang);
            backup_java(backup_action, &lang_payload);
        }
        last_error = saved_error;
        return build_settings_ui_json();
    }
    if (action == 305) {
        open_backup_modal();
        return "";
    }
    const std::string saved_error = last_error;
    kinja::ChallengesState state, previous;
    if (!load_state(state)) {
        LOGE("Challenges action load failed: %s", last_error.c_str());
        last_error = saved_error;
        return "";
    }
    sync_from_saves(state);
    kinja::ensure_daily_day(state, local_calendar_day());
    previous = state;

    kinja::ChallengeRewardBundle bundle;
    bool claimed = false;
    switch (action) {
        case 1: claimed = kinja::claim_daily(state, arg, bundle); break;
        case 2: claimed = kinja::claim_daily_bonus(state, bundle); break;
        case 3: claimed = kinja::claim_achievement(state, arg, bundle); break;
        case 4: claimed = kinja::claim_all_daily(state, bundle); break;
        case 5: claimed = kinja::claim_all_achievements(state, bundle); break;
        case 6: claimed = kinja::claim_weekly(state, arg, bundle); break;
        case 7: claimed = kinja::claim_all_weekly(state, bundle); break;
        default: break;
    }
    if (!claimed || bundle.empty()) {
        last_error = saved_error;
        return build_ui_json(state);
    }
    // Prepare inventory update in memory before persisting ledger or crediting currency.
    std::vector<std::pair<int, int>> item_list;
    std::string items_before, items_after;
    if (!bundle.items.empty()) {
        items_before = load_seed("seed_items.json");
        items_after = items_before;
        if (items_after.empty()) {
            LOGE("Challenges claim failed: unreadable seed_items.json");
            last_error = saved_error;
            return build_ui_json(previous);
        }
        item_list.reserve(bundle.items.size());
        for (const auto& kv : bundle.items) {
            if (!json_add_item(items_after, "ItemsInfo", kv.first, kv.second, "ItemId", "Count")) {
                LOGE("Challenges claim failed: cannot add ItemId=%d Count=%d", kv.first, kv.second);
                last_error = saved_error;
                return build_ui_json(previous);
            }
            item_list.emplace_back(kv.first, kv.second);
        }
    }

    // Persist ledger state FIRST so an interruption can never pay twice.
    if (!save_state(state)) {
        LOGE("Challenges claim persist failed: %s", last_error.c_str());
        last_error = saved_error;
        return build_ui_json(previous);
    }

    Roots roots;
    bool ok = true;
    bool items_written = false;
    if (!item_list.empty()) {
        if (!write_file(files_dir + "/offline_save/seed_items.json", items_after)) {
            ok = false;
        } else {
            items_written = true;
            ok = apply_local_reward_items(item_list, roots);
        }
    }
    if (ok && (bundle.gold > 0 || bundle.gems > 0 || bundle.exp > 0)) {
        const int g = static_cast<int>(std::min<int64_t>(bundle.gold, INT32_MAX));
        const int d = static_cast<int>(std::min<int64_t>(bundle.gems, INT32_MAX));
        const int e = static_cast<int>(std::min<int64_t>(bundle.exp, INT32_MAX));
        ok = grant_local_currency_reward(g, e, roots, d);
    }
    if (!ok) {
        LOGE("Challenges reward grant failed (action=%d arg=%d); rolling back: %s",
             action, arg, last_error.c_str());
        if (items_written) write_file(files_dir + "/offline_save/seed_items.json", items_before);
        if (!save_state(previous)) LOGE("Challenges rollback failed: %s", last_error.c_str());
        last_error = saved_error;
        return build_ui_json(previous);
    }
    LOGI("Challenges claim committed action=%d arg=%d gold=%lld gems=%lld exp=%lld items=%zu",
         action, arg, static_cast<long long>(bundle.gold),
         static_cast<long long>(bundle.gems), static_cast<long long>(bundle.exp), bundle.items.size());
    play_ui_sound("audio_qianbi");
    update_challenges_red_dot(nullptr, &state);
    last_error = saved_error;
    return build_ui_json(state);
}

inline void record_combat(int32_t region, int64_t score, bool passed, bool reached_boss, int64_t floor_gold) {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    // The challenges of a new day depend on the chapter reached.
    sync_from_saves(state);
    kinja::ensure_daily_day(state, local_calendar_day());
    kinja::CombatChallengeEvent ev;
    ev.won = passed;
    ev.reached_boss = passed || reached_boss;
    ev.chapter = std::max<int32_t>(1, region - 1);
    ev.score = score;
    ev.best_single_hit = run_best_single_hit.load();
    ev.ground_coins = static_cast<int32_t>(std::min<int64_t>(std::max<int64_t>(0, floor_gold), INT32_MAX));
    ev.weapon_equip_id = read_equipped_weapon_id();
    ev.hero_id = read_equipped_hero_id();
    ev.pacts_mask = pacts_rt::run_mask.load();
    {
        std::lock_guard<std::mutex> lock(telemetry_mutex);
        ev.kills = run_telemetry.kills_common + run_telemetry.kills_elite + run_telemetry.kills_boss;
        ev.elites_killed = run_telemetry.kills_elite;
        ev.bosses_killed = run_telemetry.kills_boss;
        ev.revives_used = run_telemetry.revives;
        ev.hits_taken = run_telemetry.player_hits;
        if (run_telemetry.start_ms > 0) {
            const int64_t elapsed_ms = telemetry_now_ms() - run_telemetry.start_ms;
            if (elapsed_ms > 0) ev.duration_seconds = static_cast<int32_t>(elapsed_ms / 1000);
        }
    }
    kinja::record_combat_result(state, local_calendar_day(), ev);
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges combat save failed: %s", last_error.c_str());
    update_challenges_red_dot(nullptr, &state);
    last_error = saved_error;
}

// Loads the state, lets `change` record what happened, saves and lights the red dot when something became claimable.
template <typename Change>
void record(const char* what, Change change) {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (load_state(state)) {
        sync_from_saves(state);
        const int32_t day = local_calendar_day();
        kinja::ensure_daily_day(state, day);
        change(state, day);
        sync_from_saves(state);
        if (save_state(state)) update_challenges_red_dot(nullptr, &state);
        else LOGE("Challenges %s save failed: %s", what, last_error.c_str());
    }
    last_error = saved_error;
}

inline void record_chest(int32_t chest_id) {
    const int32_t draws = (chest_id == 108 || chest_id == 116 || chest_id == 1010) ? 10 : 1;
    record("chest", [&](auto& state, int32_t day) { kinja::record_chest_opened(state, day, chest_id, draws, 0); });
}

inline void record_upgrade(int32_t levels) {
    record("upgrade", [&](auto& state, int32_t day) { kinja::record_equip_upgrade(state, day, levels); });
}

inline void record_fusion() {
    record("fusion", [](auto& state, int32_t day) { kinja::record_equip_fusion(state, day, 1, 0); });
}

inline void record_recycle() {
    record("recycle", [](auto& state, int32_t day) { kinja::record_equip_recycle(state, day, 1); });
}

inline void record_talent(int64_t blue_before) {
    int64_t common_lv = 0, blue_lv = 0;
    const std::string talents = load_seed("seed_talents.json");
    json_read_int(talents, "TalentLevel", common_lv);
    json_read_int(talents, "ExtraTalentLevel", blue_lv);
    const bool is_blue = blue_lv > blue_before;
    record("talent", [&](auto& state, int32_t day) {
        kinja::record_talent_upgrade(state, day, is_blue, static_cast<int32_t>(is_blue ? blue_lv : common_lv));
    });
}

inline void record_hangup() {
    record("hangup", [](auto& state, int32_t day) { kinja::record_hangup_claim(state, day); });
}

inline void record_shop_daily() {
    record("shop daily", [](auto& state, int32_t day) { kinja::record_shop_daily_claim(state, day); });
}

inline void record_hero() {  // level or star
    record("hero", [](auto& state, int32_t day) { kinja::record_hero_growth(state, day, 0, 0, 0); });
}

inline void record_event() {
    record("event", [](auto& state, int32_t day) { kinja::record_event_run(state, day); });
}

inline void record_secret() {
    record("secret realm", [](auto& state, int32_t day) { kinja::record_secret_clear(state, day); });
}

} // namespace challenges_rt
