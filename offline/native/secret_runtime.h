#pragma once
// Offline runtime for Phase 2 Activity modes (v2.6.0):
//   - Small Secret / Reino Secreto (SecretType == 1, 30 stages, 3-star missions & chests)
//   - Big Secret / Grande Reino Secreto (SecretType == 2, 20 tiers, daily player/monster buffs)
// Included inside the bridge anonymous namespace right after activity_runtime.h.
// secret_modes.h is included at the top of offline_bridge.cpp (global ::kinja namespace).

namespace secret_rt {

LocalTaskApi enter_secret_task;
LocalTaskApi kill_secret_task;
LocalTaskApi end_secret_task;
LocalTaskApi gain_secret_reward_task;
LocalTaskApi enter_big_secret_task;
LocalTaskApi kill_big_secret_task;
LocalTaskApi end_big_secret_task;
LocalTaskApi top1_rank_task;
LocalTaskApi rank_info_task;

using UIActivityPanelDoAwakeOriginal = void (*)(Obj, Method);
UIActivityPanelDoAwakeOriginal original_activity_panel_awake = nullptr;
using ActivityItemClickOriginal = void (*)(Obj, Obj, Method);
ActivityItemClickOriginal original_activity_item_click = nullptr;
uint32_t daily_entry_item_handle = 0;

struct SecretRunTotals {
    bool is_big = false;
    int32_t secret_id = 0;
    int32_t region_id = 0;
    int32_t kill_count = 0;
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    int64_t start_time = 0;
    bool ended = false;
    std::vector<std::pair<int32_t, int32_t>> items;
};

SecretRunTotals current_run;

inline std::string state_path() {
    return files_dir + "/offline_save/secret_state.json";
}

inline bool load_state(kinja::SecretState& out) {
    std::string text;
    if (read_local_text(state_path(), text) && !text.empty()) {
        if (kinja::parse_secret_state(text, out)) return true;
        LOGE("secret_state.json invalid; resetting to fresh secret state");
    }
    out = kinja::SecretState{};
    return true;
}

inline bool save_state(const kinja::SecretState& s) {
    if (files_dir.empty()) return false;
    return write_file(state_path(), kinja::serialize_secret_state(s));
}

inline bool load_and_rollover(kinja::SecretState& s) {
    load_state(s);
    const int32_t today = local_calendar_day();
    const int32_t mr = activity_rt::read_saved_max_region();
    if (kinja::ensure_secret_day(s, today, mr)) {
        save_state(s);
    }
    return true;
}

inline void add_run_item(int32_t item_id, int32_t count) {
    if (item_id <= 0 || count <= 0) return;
    for (auto& kv : current_run.items) {
        if (kv.first == item_id) { kv.second += count; return; }
    }
    current_run.items.push_back({item_id, count});
}

inline bool invoke_et_handler(const char* handler_name, const char* msg_name,
                              const std::string& json, Roots& roots) {
    Klass jc = find_class("Newtonsoft.Json", "JsonConvert");
    Klass msg_cls = find_class("ET", msg_name);
    Klass h_cls = find_class("ET", handler_name);
    Method deser = jc ? find_method(jc, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Method run = h_cls ? find_method(h_cls, "Run", {"ET.Session", std::string("ET.") + msg_name}, true) : nullptr;
    if (!jc || !msg_cls || !h_cls || !deser || !run || !api.object_new) {
        LOGE("Secret handler %s unavailable", handler_name);
        return false;
    }
    Obj msg = deserialize_local_payload(deser, msg_cls, json, roots);
    if (!msg) return false;
    Obj handler = roots.retain(api.object_new(h_cls));
    if (!handler) return false;
    void* args[] = {nullptr, msg};
    return invoke(run, handler, args, std::string("ET.") + handler_name + ".Run");
}

inline bool sync_small_secrets_all(const kinja::SecretState& s, Roots& roots) {
    return invoke_et_handler("G2C_SecretDataHandler", "G2C_SecretData",
                             kinja::serialize_secret_data_json(s), roots);
}

inline bool sync_small_secret_one(const kinja::SecretState& s, int32_t secret_id, Roots& roots) {
    return invoke_et_handler("G2C_SecretUpdateHandler", "G2C_SecretUpdate",
                             kinja::serialize_secret_update_json(s, secret_id), roots);
}

inline bool sync_big_secret(const kinja::SecretState& s, Roots& roots) {
    return invoke_et_handler("G2C_BigSecretDataHandler", "G2C_BigSecretData",
                             kinja::serialize_big_secret_data_json(s), roots);
}

inline void raise_secret_update_event(Roots& roots) {
    Klass names = find_class("", "GameEventName");
    Field f = names ? api.class_get_field_from_name(names, "OnSecretUpdate") : nullptr;
    Klass em_cls = find_class("", "EventManager");
    Obj em = em_cls ? singleton(em_cls, roots) : nullptr;
    Method trig = em_cls ? find_method(em_cls, "TriggerEvent", {"System.String"}) : nullptr;
    if (!trig && em_cls) trig = find_method(em_cls, "Raise", {"System.String"});
    if (!f || !api.field_static_get_value || !em || !trig) return;
    Obj name = nullptr;
    api.field_static_get_value(f, &name);
    if (!name) return;
    roots.retain(name);
    void* args[] = {name};
    invoke(trig, em, args, "EventManager.TriggerEvent OnSecretUpdate");
}

inline void on_bootstrap(Roots& roots) {
    const std::string saved_error = last_error;
    kinja::SecretState s;
    load_and_rollover(s);
    const bool ok_small = sync_small_secrets_all(s, roots);
    const bool ok_big = sync_big_secret(s, roots);
    LOGI("SecretManager initialized small=%d big=%d (day=%d bigId=%d bigStage=%d buff=%d mbuff=%d)",
         ok_small ? 1 : 0, ok_big ? 1 : 0, s.day, s.big_secret_id, s.big_max_stage,
         s.big_daily_buff, s.big_daily_monster_buff);
    last_error = saved_error;
}

inline Obj get_secret_cfg(int32_t secret_id, Roots& roots) {
    Klass cls = find_class("", "SecretCfg");
    Method get = cls ? find_method(cls, "GetCfg", {"System.Int32"}, true) : nullptr;
    if (!get) return nullptr;
    int32_t id = secret_id;
    void* args[] = {&id};
    Obj cfg = nullptr;
    if (!invoke(get, nullptr, args, "SecretCfg.GetCfg", &cfg) || !cfg) return nullptr;
    return roots.retain(cfg);
}

inline Obj get_condition_cfg(int32_t cond_id, Roots& roots) {
    Klass cls = find_class("", "SecretConditionCfg");
    Method get = cls ? find_method(cls, "GetCfg", {"System.Int32"}, true) : nullptr;
    if (!get) return nullptr;
    int32_t id = cond_id;
    void* args[] = {&id};
    Obj cfg = nullptr;
    if (!invoke(get, nullptr, args, "SecretConditionCfg.GetCfg", &cfg) || !cfg) return nullptr;
    return roots.retain(cfg);
}

inline bool read_int_array_field(Obj cfg, const char* field_name, std::vector<int32_t>& out, Roots& roots) {
    out.clear();
    std::vector<Obj> boxed;
    bool present = false;
    if (!read_cfg_sequence(cfg, field_name, "System.Int32", boxed, roots, present) || !present) return false;
    for (Obj b : boxed) {
        if (void* raw = b ? api.object_unbox(b) : nullptr) out.push_back(*static_cast<int32_t*>(raw));
    }
    return !out.empty();
}

inline bool grant_reward_cfg_row(int32_t reward_id, Roots& roots) {
    if (!resolve_chapter_cfg_api() || !chapter_cfg_api.reward_get) return false;
    int32_t rid = reward_id;
    void* args[] = {&rid};
    Obj cfg = nullptr;
    if (!invoke(chapter_cfg_api.reward_get, nullptr, args, "Reward.GetCfg secret chest", &cfg) || !cfg)
        return false;
    roots.retain(cfg);

    int32_t gold = 0, gems = 0, exp = 0;
    std::vector<int32_t> vals;
    if (read_int_array_field(cfg, "coin", vals, roots) && !vals.empty()) gold += vals[0];
    if (read_int_array_field(cfg, "jewel", vals, roots) && !vals.empty()) gems += vals[0];
    if (read_int_array_field(cfg, "exp", vals, roots) && !vals.empty()) exp += vals[0];

    std::vector<std::pair<int32_t, int32_t>> items;
    std::vector<Obj> tokens;
    bool present = false;
    if (read_cfg_sequence(cfg, "item_ids", "System.String", tokens, roots, present)) {
        for (Obj t : tokens) {
            std::string str;
            kinja::RewardGrant g{};
            if (managed_ascii(t, str) && kinja::parse_fixed_reward_token(str, g) && g.item_id > 0 && g.count > 0) {
                if (g.item_id == 101) gold += g.count;
                else if (g.item_id == 102) gems += g.count;
                else if (g.item_id == 104) exp += g.count;
                else items.push_back({g.item_id, g.count});
            }
        }
    }
    return activity_rt::credit_run_rewards(gold, exp, gems, items, roots);
}

// ---- 9 ET RPC Hooks -------------------------------------------------------------

Obj enter_secret_hook(int32_t secret_id, int32_t /*enemy_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    activity_rt::reset_pacts_for_activity();
    current_run = SecretRunTotals{};
    current_run.is_big = false;
    current_run.secret_id = secret_id;
    current_run.start_time = static_cast<int64_t>(std::time(nullptr));
    if (Obj cfg = get_secret_cfg(secret_id, roots)) {
        read_cfg_int(cfg, "RegionId", current_run.region_id, true);
    }
    LOGI("EnterSecret(%d) region=%d accepted", secret_id, current_run.region_id);
    last_error = saved_error;
    return activity_rt::complete_bool_task(enter_secret_task, true, roots);
}

Obj kill_secret_enemy_hook(int32_t /*enemy_id*/, int32_t /*instance_id*/, uint8_t is_boss, uint8_t is_elite, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    const int32_t sid = current_run.secret_id >= kinja::kSmallSecretFirstId
        ? current_run.secret_id : kinja::kSmallSecretFirstId;
    const kinja::SecretKillReward r = kinja::small_secret_kill_reward(
        sid, current_run.kill_count, is_boss != 0, is_elite != 0);
    ++current_run.kill_count;
    current_run.gold += r.gold;
    current_run.gems += r.gems;
    current_run.exp += r.exp;
    std::vector<std::pair<int32_t, int32_t>> drop;
    if (r.item_id > 0 && r.item_count > 0) {
        add_run_item(r.item_id, r.item_count);
        drop.push_back({r.item_id, r.item_count});
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"Gold\":" << r.gold
      << ",\"Diamond\":" << r.gems
      << ",\"Exp\":" << r.exp
      << ",\"Items\":" << activity_rt::serialize_items_array(drop)
      << ",\"EquipsUid\":[]}";
    last_error = saved_error;
    return activity_rt::complete_obj_task(kill_secret_task, "G2C_KillSecretEnemy", o.str(), roots);
}

Obj end_secret_hook(int32_t stage, int32_t damage_count, int64_t kill_boss_time,
                    int32_t damage_count_in_boss_time, int32_t run_harm_times, int32_t drop_count, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    const int32_t sid = current_run.secret_id >= kinja::kSmallSecretFirstId
        ? current_run.secret_id : kinja::kSmallSecretFirstId;
    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    const int64_t cost_time = current_run.start_time > 0 && now >= current_run.start_time
        ? (now - current_run.start_time) : 0;
    // Small Secret GameRegionCfg rows have 9 stages (stage >= 9 means boss cleared).
    const bool passed = stage >= 9;

    std::array<bool, 3> stars = {false, false, false};
    if (passed) {
        std::vector<int32_t> cond_ids;
        if (Obj cfg = get_secret_cfg(sid, roots)) {
            read_int_array_field(cfg, "ConditionGroup", cond_ids, roots);
        }
        for (size_t i = 0; i < 3; ++i) {
            if (i < cond_ids.size()) {
                Obj cc = get_condition_cfg(cond_ids[i], roots);
                int32_t ctype = 0, cparam = 0;
                if (cc && read_cfg_int(cc, "ConditionType", ctype, true)) {
                    read_cfg_int(cc, "ConditionParam", cparam, true);
                    stars[i] = kinja::evaluate_secret_condition(
                        ctype, cparam, passed, damage_count, kill_boss_time,
                        damage_count_in_boss_time, run_harm_times, drop_count, cost_time);
                }
            } else if (i == 0) {
                stars[0] = true;
            }
        }
    }

    if (!current_run.ended) {
        current_run.ended = true;
        activity_rt::credit_run_rewards(current_run.gold, current_run.exp, current_run.gems, current_run.items, roots);
        kinja::SecretState st;
        load_and_rollover(st);
        const int32_t idx = kinja::small_secret_index(sid);
        if (idx >= 0 && passed) {
            uint8_t mask = st.small[static_cast<size_t>(idx)].stars_mask;
            for (int i = 0; i < 3; ++i) {
                if (stars[static_cast<size_t>(i)]) mask |= static_cast<uint8_t>(1u << i);
            }
            st.small[static_cast<size_t>(idx)].stars_mask = mask;
            save_state(st);
            sync_small_secret_one(st, sid, roots);
            raise_secret_update_event(roots);
        }
        LOGI("EndSecret(%d) stage=%d pass=%d stars=[%d,%d,%d] cost=%lld gold=%d items=%zu",
             sid, stage, passed ? 1 : 0, stars[0] ? 1 : 0, stars[1] ? 1 : 0, stars[2] ? 1 : 0,
             static_cast<long long>(cost_time), current_run.gold, current_run.items.size());
    }

    std::ostringstream o;
    o << "{\"Error\":0,\"RegionId\":" << current_run.region_id
      << ",\"IsPass\":" << (passed ? "true" : "false")
      << ",\"Gold\":" << current_run.gold
      << ",\"Diamond\":" << current_run.gems
      << ",\"Exp\":" << current_run.exp
      << ",\"CostTime\":" << cost_time
      << ",\"Items\":" << activity_rt::serialize_items_array(current_run.items)
      << ",\"EquipsUid\":[]"
      << ",\"Stars\":[" << (stars[0] ? "true" : "false") << ","
                        << (stars[1] ? "true" : "false") << ","
                        << (stars[2] ? "true" : "false") << "]}";
    last_error = saved_error;
    return activity_rt::complete_obj_task(end_secret_task, "G2C_EndSecret", o.str(), roots);
}

Obj gain_secret_reward_hook(int32_t secret_id, int32_t chest_number, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    bool ok = false;
    kinja::SecretState st;
    load_and_rollover(st);
    if (kinja::can_claim_secret_chest(st, secret_id, chest_number)) {
        std::vector<int32_t> reward_ids;
        int32_t reward_id = 0;
        if (Obj cfg = get_secret_cfg(secret_id, roots)) {
            if (read_int_array_field(cfg, "RewardId", reward_ids, roots) &&
                static_cast<size_t>(chest_number) < reward_ids.size()) {
                reward_id = reward_ids[static_cast<size_t>(chest_number)];
            }
        }
        if (reward_id > 0 && grant_reward_cfg_row(reward_id, roots)) {
            const int32_t idx = kinja::small_secret_index(secret_id);
            st.small[static_cast<size_t>(idx)].claimed_mask |= static_cast<uint8_t>(1u << chest_number);
            if (save_state(st)) {
                sync_small_secret_one(st, secret_id, roots);
                raise_secret_update_event(roots);
                ok = true;
                LOGI("GainSecretReward(%d, chest=%d) rewardId=%d claimed", secret_id, chest_number, reward_id);
            }
        }
    }
    last_error = saved_error;
    return activity_rt::complete_bool_task(gain_secret_reward_task, ok, roots);
}

Obj enter_big_secret_hook(int32_t /*enemy_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    activity_rt::reset_pacts_for_activity();
    kinja::SecretState st;
    load_and_rollover(st);
    current_run = SecretRunTotals{};
    current_run.is_big = true;
    current_run.secret_id = st.big_secret_id;
    current_run.start_time = static_cast<int64_t>(std::time(nullptr));
    std::ostringstream o;
    o << "{\"Error\":0,\"BigSecretId\":" << st.big_secret_id
      << ",\"DailyBuff\":" << st.big_daily_buff
      << ",\"DailyMonsterBuff\":" << st.big_daily_monster_buff << "}";
    LOGI("EnterBigSecret id=%d buff=%d mbuff=%d", st.big_secret_id, st.big_daily_buff, st.big_daily_monster_buff);
    last_error = saved_error;
    return activity_rt::complete_obj_task(enter_big_secret_task, "G2C_EnterBigSecret", o.str(), roots);
}

Obj kill_big_secret_enemy_hook(int32_t /*enemy_id*/, int32_t /*instance_id*/, uint8_t is_boss, uint8_t is_elite, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    const int32_t bid = current_run.secret_id >= kinja::kBigSecretFirstId
        ? current_run.secret_id : kinja::kBigSecretFirstId;
    const kinja::SecretKillReward r = kinja::big_secret_kill_reward(
        bid, current_run.kill_count, is_boss != 0, is_elite != 0);
    ++current_run.kill_count;
    current_run.gold += r.gold;
    current_run.gems += r.gems;
    current_run.exp += r.exp;
    std::vector<std::pair<int32_t, int32_t>> drop;
    if (r.item_id > 0 && r.item_count > 0) {
        add_run_item(r.item_id, r.item_count);
        drop.push_back({r.item_id, r.item_count});
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"Gold\":" << r.gold
      << ",\"Diamond\":" << r.gems
      << ",\"Exp\":" << r.exp
      << ",\"Items\":" << activity_rt::serialize_items_array(drop)
      << ",\"EquipsUid\":[]}";
    last_error = saved_error;
    return activity_rt::complete_obj_task(kill_big_secret_task, "G2C_KillBigSecretEnemy", o.str(), roots);
}

Obj end_big_secret_hook(int32_t stage, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    kinja::SecretState st;
    load_and_rollover(st);
    const int32_t bid = current_run.secret_id >= kinja::kBigSecretFirstId
        ? current_run.secret_id : st.big_secret_id;
    if (!current_run.ended) {
        current_run.ended = true;
        activity_rt::credit_run_rewards(current_run.gold, current_run.exp, current_run.gems, current_run.items, roots);
        if (stage > st.big_max_stage) {
            st.big_max_stage = stage;
            save_state(st);
            sync_big_secret(st, roots);
        }
        LOGI("EndBigSecret(%d) stage=%d best=%d gold=%d gems=%d items=%zu",
             bid, stage, st.big_max_stage, current_run.gold, current_run.gems, current_run.items.size());
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"Gold\":" << current_run.gold
      << ",\"Diamond\":" << current_run.gems
      << ",\"Exp\":" << current_run.exp
      << ",\"BigSecretId\":" << bid
      << ",\"Rank\":1,\"Stage\":" << stage
      << ",\"Items\":" << activity_rt::serialize_items_array(current_run.items)
      << ",\"EquipsUid\":[]}";
    last_error = saved_error;
    return activity_rt::complete_obj_task(end_big_secret_task, "G2C_EndBigSecret", o.str(), roots);
}

Obj top1_rank_hook(Method) {
    Roots roots;
    kinja::SecretState st;
    load_and_rollover(st);
    std::ostringstream o;
    o << "{\"Error\":0,\"BigSecretId\":" << st.big_secret_id << ",\"Ranks\":[]}";
    return activity_rt::complete_obj_task(top1_rank_task, "G2C_BigSecretTotalRank", o.str(), roots);
}

Obj rank_info_hook(int32_t /*rank_id*/, Method) {
    Roots roots;
    return activity_rt::complete_obj_task(rank_info_task, "G2C_CommonRankingData",
                                          "{\"Error\":0,\"PlayerCount\":0,\"Ranks\":[]}", roots);
}

// ---- UIActivityPanel Activation Hooks (unlock Small Secret & Big Secret tabs) ----

inline void invoke_panel_void(Obj panel, const char* method_name) {
    if (!panel) return;
    Klass cls = api.object_get_class(panel);
    Method m = cls ? find_method(cls, method_name, {}, true) : nullptr;
    if (m) invoke(m, panel, nullptr, std::string("UIActivityPanel.") + method_name);
}

inline void invoke_panel_tab_update(Obj panel, int32_t index) {
    if (!panel) return;
    Klass cls = api.object_get_class(panel);
    Method m = cls ? find_method(cls, "OnActivityItemUpdate", {"System.Int32"}, true) : nullptr;
    if (!m) return;
    int32_t idx = index;
    void* args[] = {&idx};
    invoke(m, panel, args, "UIActivityPanel.OnActivityItemUpdate");
}

// Opens the native UIActivityPage (which holds the full Activity3001 Daily Challenge card
// with difficulty selector, 3 gem chests, and 4 daily modifiers).
inline void open_native_activity_page(Roots& roots) {
    Klass ui_mgr_cls = find_class("", "UIManager");
    Obj ui_mgr = ui_mgr_cls ? singleton(ui_mgr_cls, roots) : nullptr;
    Method get_base = ui_mgr_cls ? find_method(ui_mgr_cls, "GetUiBase", {"System.String"}) : nullptr;
    Klass main_cls = find_class("", "UIMainPanel");
    Method on_click = main_cls ? find_method(main_cls, "OnClickActivity", {"UnityEngine.GameObject"}, true) : nullptr;
    if (!ui_mgr || !get_base || !on_click || !api.string_new) return;
    Obj mp_name = roots.retain(api.string_new("UIMainPanel"));
    if (!mp_name) return;
    void* gargs[] = {mp_name};
    Obj main_panel = nullptr;
    if (!invoke(get_base, ui_mgr, gargs, "UIManager.GetUiBase(UIMainPanel)", &main_panel) || !main_panel)
        return;
    roots.retain(main_panel);
    Obj null_go = nullptr;
    void* cargs[] = {null_go};
    invoke(on_click, main_panel, cargs, "UIMainPanel.OnClickActivity");
}

void activity_item_on_click_hook(Obj self, Obj go, Method method) {
    if (daily_entry_item_handle != 0 && self == api.gchandle_get_target(daily_entry_item_handle)) {
        const std::string saved_error = last_error;
        Roots roots;
        open_native_activity_page(roots);
        last_error = saved_error;
        return;
    }
    if (original_activity_item_click) original_activity_item_click(self, go, method);
}

inline Obj clone_activity_card(Obj template_go, Obj parent_go, float y_pos, Roots& roots) {
    if (!template_go || !parent_go) return nullptr;
    Klass obj_cls = find_class("UnityEngine", "Object");
    Method inst = obj_cls
        ? find_method(obj_cls, "Instantiate", {"UnityEngine.Object", "UnityEngine.Transform", "System.Boolean"}, true)
        : nullptr;
    Klass go_cls = api.object_get_class(parent_go);
    Method get_tr = go_cls ? find_method(go_cls, "get_transform", {}, true) : nullptr;
    if (!inst || !get_tr) return nullptr;
    Obj parent_tr = nullptr;
    if (!invoke(get_tr, parent_go, nullptr, "ActivityChild.get_transform", &parent_tr) || !parent_tr)
        return nullptr;
    roots.retain(parent_tr);
    uint8_t in_world_space = 0;
    void* iargs[] = {template_go, parent_tr, &in_world_space};
    Obj clone = nullptr;
    if (!invoke(inst, nullptr, iargs, "Object.Instantiate(ActivityFish,parent,false)", &clone) || !clone)
        return nullptr;
    roots.retain(clone);
    Obj clone_tr = nullptr;
    if (invoke(get_tr, clone, nullptr, "clone.get_transform", &clone_tr) && clone_tr) {
        roots.retain(clone_tr);
        Klass tr_cls = api.object_get_class(clone_tr);
        Method set_pos = tr_cls ? find_method(tr_cls, "set_localPosition", {"UnityEngine.Vector3"}) : nullptr;
        Method set_scl = tr_cls ? find_method(tr_cls, "set_localScale", {"UnityEngine.Vector3"}) : nullptr;
        if (set_scl) {
            UnityVector3 one{1.0f, 1.0f, 1.0f};
            void* sargs[] = {&one};
            invoke(set_scl, clone_tr, sargs, "clone.set_localScale");
        }
        if (set_pos) {
            UnityVector3 pos{0.0f, y_pos, 0.0f};
            void* pargs[] = {&pos};
            invoke(set_pos, clone_tr, pargs, "clone.set_localPosition");
        }
    }
    return clone;
}

inline Obj find_first_child_go(Obj parent_go, Roots& roots) {
    if (!parent_go) return nullptr;
    Klass go_cls = api.object_get_class(parent_go);
    Method get_tr = go_cls ? find_method(go_cls, "get_transform", {}, true) : nullptr;
    if (!get_tr) return nullptr;
    Obj ptr = nullptr;
    if (!invoke(get_tr, parent_go, nullptr, "parent.get_transform", &ptr) || !ptr) return nullptr;
    roots.retain(ptr);
    Klass tr_cls = api.object_get_class(ptr);
    Method get_cnt = tr_cls ? find_method(tr_cls, "get_childCount", {}, true) : nullptr;
    Method get_ch = tr_cls ? find_method(tr_cls, "GetChild", {"System.Int32"}, true) : nullptr;
    Method tr_go = tr_cls ? find_method(tr_cls, "get_gameObject", {}, true) : nullptr;
    if (!get_cnt || !get_ch || !tr_go) return nullptr;
    Obj box = nullptr;
    if (!invoke(get_cnt, ptr, nullptr, "Transform.get_childCount", &box) || !box) return nullptr;
    roots.retain(box);
    auto* cnt = static_cast<int32_t*>(api.object_unbox(box));
    if (!cnt || *cnt <= 0) return nullptr;
    int32_t zero = 0;
    void* args[] = {&zero};
    Obj ch_tr = nullptr;
    if (!invoke(get_ch, ptr, args, "Transform.GetChild(0)", &ch_tr) || !ch_tr) return nullptr;
    roots.retain(ch_tr);
    Obj ch_go = nullptr;
    if (!invoke(tr_go, ch_tr, nullptr, "Transform.get_gameObject", &ch_go) || !ch_go) return nullptr;
    return roots.retain(ch_go);
}

inline Obj get_activity_item_component(Obj card_go, Roots& roots) {
    if (!card_go || !api.string_new) return nullptr;
    Klass go_cls = api.object_get_class(card_go);
    Method get_comp = go_cls ? find_method(go_cls, "GetComponent", {"System.String"}, true) : nullptr;
    if (!get_comp) return nullptr;
    Obj cname = roots.retain(api.string_new("ActivityItem"));
    if (!cname) return nullptr;
    void* args[] = {cname};
    Obj comp = nullptr;
    if (!invoke(get_comp, card_go, args, "GameObject.GetComponent(ActivityItem)", &comp) || !comp)
        return nullptr;
    return roots.retain(comp);
}

inline void set_card_title_label(Obj card_go, const char* text, Roots& roots) {
    if (!card_go || !text || !api.string_new) return;
    Obj title_go = activity_rt::find_child_go(card_go, "txtActivityTitle", roots);
    if (!title_go) return;
    Klass go_cls = api.object_get_class(title_go);
    Method get_comp = go_cls ? find_method(go_cls, "GetComponent", {"System.String"}, true) : nullptr;
    if (!get_comp) return;
    // Disable UILocalize so it doesn't overwrite our custom title back to "Puffer Sushi Clash".
    if (Obj loc_name = roots.retain(api.string_new("UILocalize"))) {
        void* largs[] = {loc_name};
        Obj loc = nullptr;
        if (invoke(get_comp, title_go, largs, "txtActivityTitle.GetComponent(UILocalize)", &loc) && loc) {
            roots.retain(loc);
            Klass loc_cls = api.object_get_class(loc);
            Method set_en = loc_cls ? find_method(loc_cls, "set_enabled", {"System.Boolean"}, true) : nullptr;
            if (set_en) {
                uint8_t off = 0;
                void* eargs[] = {&off};
                invoke(set_en, loc, eargs, "UILocalize.set_enabled(false)");
            }
        }
    }
    Obj lname = roots.retain(api.string_new("UILabel"));
    if (!lname) return;
    void* gargs[] = {lname};
    Obj lbl = nullptr;
    if (!invoke(get_comp, title_go, gargs, "txtActivityTitle.GetComponent(UILabel)", &lbl) || !lbl)
        return;
    roots.retain(lbl);
    Klass lbl_cls = api.object_get_class(lbl);
    Method set_txt = lbl_cls ? find_method(lbl_cls, "set_text", {"System.String"}, true) : nullptr;
    Obj val = roots.retain(api.string_new(text));
    if (set_txt && val) {
        void* sargs[] = {val};
        invoke(set_txt, lbl, sargs, "UILabel.set_text");
    }
}

// UIActivityPanel.DoAwake (0x11915a0):
// 1. Activate the prefab's disabled Bottom tab bar (Events / Small Secret / Big Secret).
// 2. Activate BigSecretIcon inside moduleGrid and call BigSecretAwake().
// 3. Populate Tab 0 (ActivityChild) with Endless Boss (type 5) and Daily Challenge entry
//    (when MaxRegion >= 16) alongside Puffer Sushi Clash.
void ui_activity_panel_awake_hook(Obj self, Method method) {
    if (original_activity_panel_awake) original_activity_panel_awake(self, method);
    const std::string saved_error = last_error;
    Roots roots;
    kinja::SecretState st;
    load_and_rollover(st);
    sync_small_secrets_all(st, roots);
    sync_big_secret(st, roots);

    // 1. Reveal the bottom 3-tab bar (inactive by default in 1.9.1 UIActivityPanel prefab).
    if (Obj bottom_go = activity_rt::find_child_go(self, "Bottom", roots)) {
        activity_rt::set_go_active(bottom_go, true);
    }

    // 2. Enable BigSecret page container inside moduleGrid, fix its vertical offset
    //    (in 1.9.1 prefab BigSecretIcon1 sits at y=-299, pushing btnBigSecretBattle off-screen),
    //    and call BigSecretAwake().
    Obj mod_grid = activity_rt::ui_base_get_go(self, "moduleGrid", roots);
    Obj big_page = mod_grid ? activity_rt::find_child_go(mod_grid, "BigSecretIcon", roots) : nullptr;
    if (!big_page) big_page = activity_rt::ui_base_get_go(self, "BigSecretIcon", roots);
    if (big_page) {
        activity_rt::set_go_active(big_page, true);
        if (Obj big_inner = activity_rt::find_child_go(big_page, "BigSecretIcon1", roots)) {
            Klass go_cls = api.object_get_class(big_inner);
            Method get_tr = go_cls ? find_method(go_cls, "get_transform", {}, true) : nullptr;
            Obj tr = nullptr;
            if (get_tr && invoke(get_tr, big_inner, nullptr, "BigSecretIcon1.get_transform", &tr) && tr) {
                roots.retain(tr);
                Klass tr_cls = api.object_get_class(tr);
                Method set_pos = tr_cls ? find_method(tr_cls, "set_localPosition", {"UnityEngine.Vector3"}) : nullptr;
                if (set_pos) {
                    UnityVector3 pos{0.0f, 240.0f, 0.0f};
                    void* pargs[] = {&pos};
                    invoke(set_pos, tr, pargs, "BigSecretIcon1.set_localPosition");
                }
            }
        }
    }
    if (Obj btn_big = activity_rt::ui_base_get_go(self, "btnBigSecret", roots)) {
        if (Obj clock_go = activity_rt::find_child_go(btn_big, "imgClock", roots))
            activity_rt::set_go_active(clock_go, false);
        if (Obj icon_go = activity_rt::find_child_go(btn_big, "imgMijingIcon", roots))
            activity_rt::set_go_active(icon_go, true);
    }
    invoke_panel_void(self, "BigSecretAwake");
    if (mod_grid) {
        Klass grid_cls = find_class("", "UIGrid");
        Klass go_cls = api.object_get_class(mod_grid);
        Method get_comp = go_cls ? find_method(go_cls, "GetComponent", {"System.Type"}, true) : nullptr;
        Method reposition = grid_cls ? find_method(grid_cls, "Reposition", {}, true) : nullptr;
        Obj grid_type = (grid_cls && api.class_get_type && api.type_get_object)
            ? roots.retain(api.type_get_object(api.class_get_type(grid_cls))) : nullptr;
        Obj grid_comp = nullptr;
        if (get_comp && reposition && grid_type) {
            void* args[] = {grid_type};
            if (invoke(get_comp, mod_grid, args, "moduleGrid.GetComponent<UIGrid>", &grid_comp) && grid_comp) {
                roots.retain(grid_comp);
                invoke(reposition, grid_comp, nullptr, "moduleGrid.Reposition");
            }
        }
    }

    // 3. Add a single clean launcher card below ActivityFish (y=-345, safely above the
    //    bottom tab bar) that opens the full native UIActivityPage (with real artwork &
    //    widgets for Endless Boss 2001 and Daily Challenge 3001).
    Obj act_child = activity_rt::find_child_go(self, "obj/modulePanel/moduleGrid/Activity/ActivityChild", roots);
    Obj fish_go = act_child ? find_first_child_go(act_child, roots) : nullptr;
    if (act_child && fish_go) {
        if (daily_entry_item_handle != 0) {
            api.gchandle_free(daily_entry_item_handle);
            daily_entry_item_handle = 0;
        }
        if (Obj more_card = clone_activity_card(fish_go, act_child, -345.0f, roots)) {
            if (Obj more_item = get_activity_item_component(more_card, roots)) {
                daily_entry_item_handle = api.gchandle_new(more_item, false);
            }
            const bool pt = current_game_language() == 6;  // Portuguese
            set_card_title_label(more_card,
                                 pt ? "Boss Infinito & Desafio Diário" : "Endless Boss & Daily Challenge",
                                 roots);
            if (Obj g = activity_rt::find_child_go(more_card, "imgFish", roots))
                activity_rt::set_go_active(g, false);
            if (Obj g = activity_rt::find_child_go(more_card, "imgRemainTimeIcon", roots))
                activity_rt::set_go_active(g, false);
            if (Obj g = activity_rt::find_child_go(more_card, "ActivityUnLock/txtRemainTimesHint", roots))
                activity_rt::set_go_active(g, false);
        }
    }
    last_error = saved_error;
}

// Replace the 1.9.1 "c_stay_tuned" stubs on btnSecret & btnBigSecret with real tab switches.
void ui_activity_panel_click_secret_hook(Obj self, Obj /*go*/, Method) {
    const std::string saved_error = last_error;
    Roots roots;
    kinja::SecretState st;
    load_and_rollover(st);
    sync_small_secrets_all(st, roots);
    invoke_panel_void(self, "SmallSecret");
    invoke_panel_tab_update(self, 1);
    last_error = saved_error;
}

void ui_activity_panel_click_big_secret_hook(Obj self, Obj /*go*/, Method) {
    const std::string saved_error = last_error;
    Roots roots;
    kinja::SecretState st;
    load_and_rollover(st);
    sync_big_secret(st, roots);
    invoke_panel_void(self, "BigSecret");
    invoke_panel_tab_update(self, 2);
    last_error = saved_error;
}

inline void install_hooks(uintptr_t base) {
    Klass fh = find_class("ET", "FightHelper");
    Klass ah = find_class("ET", "ActivityHelper");
    Klass rh = find_class("ET", "RankHelper");
    auto hook_et = [&](Klass cls, LocalTaskApi& task, const char* name,
                       const std::vector<std::string>& params, const char* response_name,
                       uintptr_t rva, const std::array<uint8_t, 16>& pro, uintptr_t fn) {
        if (!cls) return;
        if (!configure_task(task, cls, name, params, response_name)) {
            LOGE("Secret task config failed for %s: %s", name, last_error.c_str());
            return;
        }
        if (!patch_entry(base, rva, pro, name, fn)) {
            LOGE("Secret hook patch failed for %s: %s", name, last_error.c_str());
        }
    };

    hook_et(fh, enter_secret_task, "EnterSecret", {"System.Int32", "System.Int32"}, nullptr, 0x29c3b28,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&enter_secret_hook));
    hook_et(fh, kill_secret_task, "KillSecretEnemy",
            {"System.Int32", "System.Int32", "System.Boolean", "System.Boolean"}, "G2C_KillSecretEnemy", 0x29c4e38,
            {0xff,0xc3,0x01,0xd1, 0xf7,0x1b,0x00,0xf9, 0xf6,0x57,0x04,0xa9, 0xf4,0x4f,0x05,0xa9},
            reinterpret_cast<uintptr_t>(&kill_secret_enemy_hook));
    hook_et(fh, end_secret_task, "EndSecret",
            {"System.Int32", "System.Int32", "System.Int64", "System.Int32", "System.Int32", "System.Int32"},
            "G2C_EndSecret", 0x29c4398,
            {0xff,0x43,0x02,0xd1, 0xf9,0x23,0x00,0xf9, 0xf8,0x5f,0x05,0xa9, 0xf6,0x57,0x06,0xa9},
            reinterpret_cast<uintptr_t>(&end_secret_hook));
    hook_et(ah, gain_secret_reward_task, "GainSecretReward", {"System.Int32", "System.Int32"}, nullptr, 0x2a5ec28,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&gain_secret_reward_hook));
    hook_et(fh, enter_big_secret_task, "EnterBigSecret", {"System.Int32"}, "G2C_EnterBigSecret", 0x29c3c2c,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&enter_big_secret_hook));
    hook_et(fh, kill_big_secret_task, "KillBigSecretEnemy",
            {"System.Int32", "System.Int32", "System.Boolean", "System.Boolean"}, "G2C_KillBigSecretEnemy", 0x29c4f68,
            {0xff,0xc3,0x01,0xd1, 0xf7,0x1b,0x00,0xf9, 0xf6,0x57,0x04,0xa9, 0xf4,0x4f,0x05,0xa9},
            reinterpret_cast<uintptr_t>(&kill_big_secret_enemy_hook));
    hook_et(fh, end_big_secret_task, "EndBigSecret", {"System.Int32"}, "G2C_EndBigSecret", 0x29c44e4,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&end_big_secret_hook));
    hook_et(rh, top1_rank_task, "UnchartedTop1RankInfo", {}, "G2C_BigSecretTotalRank", 0x28eb710,
            {0xff,0x03,0x01,0xd1, 0xf3,0x13,0x00,0xf9, 0xfd,0x7b,0x03,0xa9, 0xfd,0xc3,0x00,0x91},
            reinterpret_cast<uintptr_t>(&top1_rank_hook));
    hook_et(rh, rank_info_task, "UnchartedRankInfo", {"System.Int32"}, "G2C_CommonRankingData", 0x28eb61c,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&rank_info_hook));

    const std::array<uint8_t, 16> panel_awake = {
        0xf6,0x57,0xbd,0xa9, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91
    };
    if (void* tr = make_entry_trampoline(base, 0x11915a0, panel_awake)) {
        original_activity_panel_awake = reinterpret_cast<UIActivityPanelDoAwakeOriginal>(tr);
        if (!patch_entry(base, 0x11915a0, panel_awake, "UIActivityPanel.DoAwake",
                         reinterpret_cast<uintptr_t>(&ui_activity_panel_awake_hook))) {
            original_activity_panel_awake = nullptr;
            LOGE("Could not install UIActivityPanel.DoAwake hook: %s", last_error.c_str());
        }
    } else LOGE("Could not allocate UIActivityPanel.DoAwake trampoline");

    const std::array<uint8_t, 16> click_secret = {
        0xf5,0x0f,0x1d,0xf8, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91
    };
    if (!patch_entry(base, 0x1192b58, click_secret, "UIActivityPanel.OnClickSecret",
                     reinterpret_cast<uintptr_t>(&ui_activity_panel_click_secret_hook))) {
        LOGE("Could not install UIActivityPanel.OnClickSecret hook: %s", last_error.c_str());
    }
    if (!patch_entry(base, 0x1192c50, click_secret, "UIActivityPanel.OnClickBigSecret",
                     reinterpret_cast<uintptr_t>(&ui_activity_panel_click_big_secret_hook))) {
        LOGE("Could not install UIActivityPanel.OnClickBigSecret hook: %s", last_error.c_str());
    }

    const std::array<uint8_t, 16> act_item_click = {
        0xff,0xc3,0x01,0xd1, 0xf6,0x57,0x04,0xa9, 0xf4,0x4f,0x05,0xa9, 0xfd,0x7b,0x06,0xa9
    };
    if (void* tr = make_entry_trampoline(base, 0x2a61b2c, act_item_click)) {
        original_activity_item_click = reinterpret_cast<ActivityItemClickOriginal>(tr);
        if (!patch_entry(base, 0x2a61b2c, act_item_click, "ActivityItem.OnClickSelf",
                         reinterpret_cast<uintptr_t>(&activity_item_on_click_hook))) {
            original_activity_item_click = nullptr;
            LOGE("Could not install ActivityItem.OnClickSelf hook: %s", last_error.c_str());
        }
    } else LOGE("Could not allocate ActivityItem.OnClickSelf trampoline");
}

}  // namespace secret_rt
