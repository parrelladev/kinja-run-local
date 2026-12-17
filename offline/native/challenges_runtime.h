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
    // LanguageType index 8 is Portuguese in ConfigTool.CurrentLanguageIndex.
    ctx.lang = (current_game_language() == 8) ? "pt" : "en";
    ctx.reset_in = local_reset_countdown();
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

inline void open_overlay_jni(const std::string& ui_json, int32_t bottom_bar_px,
                             int32_t screen_w, int32_t screen_h,
                             int32_t icon_x, int32_t icon_y, int32_t icon_w, int32_t icon_h) {
    if (!backup_vm || !backup_activity || !challenges_open) {
        LOGE("Challenges WebView JNI contract unavailable");
        return;
    }
    JNIEnv* env = nullptr;
    bool attached = false;
    if (backup_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (backup_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
        attached = true;
    }
    jstring payload = env->NewStringUTF(ui_json.c_str());
    if (payload) {
        env->CallStaticVoidMethod(backup_activity, challenges_open, payload,
            static_cast<jint>(bottom_bar_px), static_cast<jint>(screen_w), static_cast<jint>(screen_h),
            static_cast<jint>(icon_x), static_cast<jint>(icon_y), static_cast<jint>(icon_w), static_cast<jint>(icon_h));
        env->DeleteLocalRef(payload);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) backup_vm->DetachCurrentThread();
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

inline const char* tab_title_for_language(int lang) {
    // ConfigTool.CurrentLanguageIndex 0..15:
    // zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr
    static const char* const kTitles[16] = {
        "挑战", "挑戰", "Challenges", "도전", "チャレンジ", "Aufgaben", "Défis", "Desafíos",
        "Desafios", "Задания", "Sfide", "Tantangan", "ท้าทาย", "Thử thách", "التحديات", "Görevler"
    };
    return (lang >= 0 && lang < 16) ? kTitles[lang] : kTitles[2];
}

inline void apply_tab_icon_and_label(Obj main_panel) {
    if (!main_panel) return;
    const std::string saved_error = last_error;
    backup_ui::Ui ui;
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), main_panel, nullptr, "Challenges tab root");
    if (!root) { last_error = saved_error; return; }
    for (int idx = 0; idx < 2; ++idx) {
        const char* icon_path = (idx == 0)
            ? "Content/Tab/Bottom/TogLineup/tabActivity/togActivity/imgIcon"
            : "Content/Tab/Bottom/TogLineup/tabActivity/Enable/imgIcon (4)";
        Obj t = ui.find(root, icon_path);
        Obj go = t ? ui.go(t) : nullptr;
        if (go && ui.sprite_name(go, "cup")) {
            // cup is 60x67; 124x138 preserves aspect ratio and matches sibling tab icon heights (135..145).
            Obj w = ui.comp(go, ui.widget);
            if (w) ui.dimensions(w, 124, 138);
            if (idx == 0) {
                ui.position(go, 2.0f, 60.0f, 0.0f);
            } else {
                // Active state icon is rendered by the floating ImageView above the WebView so it pops out cleanly without duplicating.
                ui.active(go, false);
            }
        }
    }
    Obj lbl_t = ui.find(root, "Content/Tab/Bottom/TogLineup/tabActivity/Enable/txtFunc (1)");
    Obj lbl_go = lbl_t ? ui.go(lbl_t) : nullptr;
    Obj lbl_w = lbl_go ? ui.comp(lbl_go, ui.label) : nullptr;
    if (lbl_w) {
        ui.text(lbl_w, tab_title_for_language(current_game_language()), 34);
    }
    last_error = saved_error;
}

inline void measure_tab_layout_px(Obj main_panel, int32_t& out_bottom_px, int32_t& out_screen_w, int32_t& out_screen_h,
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
        int32_t bar_w = 0;
        if (project_widget_corners("Content/Tab/Bottom/TogLineup/tabActivity/Enable", bar_bl, bar_tr)) {
            int32_t measured = static_cast<int32_t>(std::lround(bar_tr.y));
            if (measured > 20 && measured < out_screen_h / 3) out_bottom_px = measured - 2;
            bar_w = static_cast<int32_t>(std::lround(bar_tr.x - bar_bl.x));
        }
        UnityVector3 ico_bl{}, ico_tr{};
        if (project_widget_corners("Content/Tab/Bottom/TogLineup/tabActivity/Enable/imgIcon (4)", ico_bl, ico_tr)) {
            int32_t iw = static_cast<int32_t>(std::lround(ico_tr.x - ico_bl.x));
            int32_t ih = static_cast<int32_t>(std::lround(ico_tr.y - ico_bl.y));
            // Center horizontally on the final rightmost active tab plate (aligned with "Desafios" after ResetTab tween).
            int32_t ix = (bar_w > 20 && out_screen_w > bar_w)
                ? (out_screen_w - bar_w / 2 - iw / 2)
                : static_cast<int32_t>(std::lround(ico_bl.x));
            // Android Y originates at top of screen, Unity screen Y originates at bottom.
            int32_t iy = static_cast<int32_t>(std::lround(out_screen_h - ico_tr.y));
            if (iw > 10 && ih > 10 && iw < out_screen_w / 2 && ih < out_screen_h / 3) {
                out_icon_x = ix;
                out_icon_y = iy;
                out_icon_w = iw;
                out_icon_h = ih;
                LOGI("Measured active tab cup icon rect=(%d,%d %dx%d) barW=%d bottom=%d screen=%dx%d",
                     ix, iy, iw, ih, bar_w, out_bottom_px, out_screen_w, out_screen_h);
            }
        } else {
            LOGE("Could not project active tab cup icon worldCorners");
        }
    }

    if (out_bottom_px <= 0) {
        out_bottom_px = static_cast<int32_t>((static_cast<int64_t>(out_screen_h) * 82) / 1000);
    }
    last_error = saved_error;
}

inline void return_to_main_tab() {
    const std::string saved_error = last_error;
    Roots roots;
    Klass main_cls = find_class("", "UIMainPanel");
    Method get_inst = main_cls ? find_method(main_cls, "get_Instance", {}) : nullptr;
    Method on_main = main_cls ? find_method(main_cls, "OnClickMain", {"UnityEngine.GameObject"}) : nullptr;
    Obj inst = nullptr;
    if (get_inst && on_main && invoke(get_inst, nullptr, nullptr, "UIMainPanel.get_Instance", &inst) && inst) {
        roots.retain(inst);
        Obj null_go = nullptr;
        void* args[] = {null_go};
        invoke(on_main, inst, args, "UIMainPanel.OnClickMain from Challenges back");
    }
    last_error = saved_error;
}

inline void on_reset_tab(Obj self, Obj go, int32_t cur_tab_index, Method method) {
    if (original_main_panel_reset_tab) {
        original_main_panel_reset_tab(self, go, cur_tab_index, method);
    }
    if (cur_tab_index != 4) {
        close_overlay_jni(true);
    }
}

inline void on_tab_click(Obj self, Obj go, Method /*method*/) {
    const std::string saved_error = last_error;
    apply_tab_icon_and_label(self);
    if (original_main_panel_reset_tab && self && go) {
        original_main_panel_reset_tab(self, go, 4, nullptr);
    }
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
    measure_tab_layout_px(self, bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
    open_overlay_jni(build_ui_json(state), bottom_px, screen_w, screen_h, icon_x, icon_y, icon_w, icon_h);
    last_error = saved_error;
}

inline std::string handle_action_unity(int32_t action, int32_t arg) {
    if (action == 99) {
        return_to_main_tab();
        return "";
    }
    const std::string saved_error = last_error;
    kinja::ChallengesState state, previous;
    if (!load_state(state)) {
        LOGE("Challenges action load failed: %s", last_error.c_str());
        last_error = saved_error;
        return "";
    }
    kinja::ensure_daily_day(state, local_calendar_day());
    sync_from_saves(state);
    previous = state;

    kinja::ChallengeRewardBundle bundle;
    bool claimed = false;
    switch (action) {
        case 1: claimed = kinja::claim_daily(state, arg, bundle); break;
        case 2: claimed = kinja::claim_daily_bonus(state, bundle); break;
        case 3: claimed = kinja::claim_achievement(state, arg, bundle); break;
        case 4: claimed = kinja::claim_all_daily(state, bundle); break;
        case 5: claimed = kinja::claim_all_achievements(state, bundle); break;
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
    if (ok && (bundle.gold > 0 || bundle.gems > 0)) {
        const int g = static_cast<int>(std::min<int64_t>(bundle.gold, INT32_MAX));
        const int d = static_cast<int>(std::min<int64_t>(bundle.gems, INT32_MAX));
        ok = grant_local_currency_reward(g, 0, roots, d);
    }
    if (!ok) {
        LOGE("Challenges reward grant failed (action=%d arg=%d); rolling back: %s",
             action, arg, last_error.c_str());
        if (items_written) write_file(files_dir + "/offline_save/seed_items.json", items_before);
        if (!save_state(previous)) LOGE("Challenges rollback failed: %s", last_error.c_str());
        last_error = saved_error;
        return build_ui_json(previous);
    }
    LOGI("Challenges claim committed action=%d arg=%d gold=%lld gems=%lld items=%zu",
         action, arg, static_cast<long long>(bundle.gold),
         static_cast<long long>(bundle.gems), bundle.items.size());
    last_error = saved_error;
    return build_ui_json(state);
}

inline void record_combat(int32_t region, int64_t score, bool passed, bool reached_boss, int64_t floor_gold) {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::CombatChallengeEvent ev;
    ev.won = passed;
    ev.reached_boss = passed || reached_boss;
    ev.chapter = std::max<int32_t>(1, region - 1);
    ev.score = score;
    ev.best_single_hit = run_best_single_hit.load();
    ev.ground_coins = static_cast<int32_t>(std::min<int64_t>(std::max<int64_t>(0, floor_gold), INT32_MAX));
    ev.weapon_equip_id = read_equipped_weapon_id();
    ev.hero_id = read_equipped_hero_id();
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
    last_error = saved_error;
}

inline void record_chest(int32_t chest_id) {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    const int32_t draws = (chest_id == 108 || chest_id == 116) ? 10 : 1;
    kinja::record_chest_opened(state, local_calendar_day(), chest_id, draws, 0);
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges chest save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_upgrade() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::record_equip_upgrade(state, local_calendar_day(), 1);
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges upgrade save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_fusion() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::record_equip_fusion(state, local_calendar_day(), 1, 0);
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges fusion save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_recycle() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::record_equip_recycle(state, local_calendar_day(), 1);
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges recycle save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_talent() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    int64_t common_lv = 0, blue_lv = 0;
    const std::string talents = load_seed("seed_talents.json");
    json_read_int(talents, "TalentLevel", common_lv);
    json_read_int(talents, "ExtraTalentLevel", blue_lv);
    const bool is_blue = blue_lv > state.stat(kinja::ChallengeStat::BlueTalents);
    kinja::record_talent_upgrade(state, local_calendar_day(), is_blue,
        static_cast<int32_t>(is_blue ? blue_lv : common_lv));
    sync_from_saves(state);
    if (!save_state(state)) LOGE("Challenges talent save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_hangup() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::record_hangup_claim(state, local_calendar_day());
    if (!save_state(state)) LOGE("Challenges hangup save failed: %s", last_error.c_str());
    last_error = saved_error;
}

inline void record_shop_daily() {
    const std::string saved_error = last_error;
    kinja::ChallengesState state;
    if (!load_state(state)) { last_error = saved_error; return; }
    kinja::record_shop_daily_claim(state, local_calendar_day());
    if (!save_state(state)) LOGE("Challenges shop daily save failed: %s", last_error.c_str());
    last_error = saved_error;
}

} // namespace challenges_rt
