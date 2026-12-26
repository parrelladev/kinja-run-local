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

struct LastSecretRunSummary {
    bool valid = false;
    bool is_big = false;
    bool passed = false;
    int32_t id = 0;
    int32_t stage = 0;
    int32_t stars = 0;
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    int32_t items = 0;
};

struct ClaimedChestReward {
    bool valid = false;
    std::string chest_img;
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    std::vector<std::pair<int32_t, int32_t>> items;
};

SecretRunTotals current_run;
LastSecretRunSummary last_run_summary;
ClaimedChestReward last_claimed_reward;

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

inline bool grant_reward_cfg_row(int32_t reward_id, Roots& roots, ClaimedChestReward* out_summary = nullptr) {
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
    if (read_int_array_field(cfg, "gold", vals, roots) && !vals.empty()) gold += vals[0];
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
    if (!activity_rt::credit_run_rewards(gold, exp, gems, items, roots)) return false;
    if (out_summary) {
        out_summary->valid = true;
        out_summary->gold = gold;
        out_summary->gems = gems;
        out_summary->exp = exp;
        out_summary->items = items;
    }
    return true;
}

// ---- 9 ET RPC Hooks -------------------------------------------------------------

Obj enter_secret_hook(int32_t secret_id, int32_t /*enemy_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    activity_rt::reset_pacts_for_activity();
    pause_rt::on_enter_fight();
    death_rt::on_enter_fight();
    current_run = SecretRunTotals{};
    current_run.is_big = false;
    current_run.secret_id = secret_id;
    primordial::on_enter_mode(secret_id);
    current_run.start_time = static_cast<int64_t>(std::time(nullptr));
    challenges_rt::in_activity_or_secret_run = true;
    challenges_rt::returning_from_activity_run = false;
    if (Obj cfg = get_secret_cfg(secret_id, roots)) {
        read_cfg_int(cfg, "RegionId", current_run.region_id, true);
    }
    LOGI("EnterSecret(%d) region=%d accepted", secret_id, current_run.region_id);
    last_error = saved_error;
    return activity_rt::complete_bool_task(enter_secret_task, true, roots);
}

Obj kill_secret_enemy_hook(int32_t /*enemy_id*/, int32_t instance_id, uint8_t is_boss, uint8_t is_elite, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    primordial::on_kill(instance_id);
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
    // Determine victory dynamically from FightDataManager + GameSceneManager (matches fight_won
    // logic instead of hardcoding a stage number, since Small Secret stage counts can vary).
    int32_t region_count = 0;
    int32_t current_region = stage;
    int32_t player_hp = 1;
    uint8_t drop_die = 0;
    {
        Klass fdm_cls = find_class("", "FightDataManager");
        Obj fdm = fdm_cls ? singleton(fdm_cls, roots) : nullptr;
        if (fdm) {
            Method get_cnt = find_method(fdm_cls, "get_RegionCount", {});
            Method get_cur = find_method(fdm_cls, "get_CurrentRegion", {});
            Method get_hp  = find_method(fdm_cls, "GetCurPlayerHp", {});
            Obj box = nullptr;
            if (get_cnt && invoke(get_cnt, fdm, nullptr, "FDM.get_RegionCount secret", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                region_count = *static_cast<int32_t*>(api.object_unbox(box));
            }
            box = nullptr;
            if (get_cur && invoke(get_cur, fdm, nullptr, "FDM.get_CurrentRegion secret", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                current_region = *static_cast<int32_t*>(api.object_unbox(box));
            }
            box = nullptr;
            if (get_hp && invoke(get_hp, fdm, nullptr, "FDM.GetCurPlayerHp secret", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                player_hp = *static_cast<int32_t*>(api.object_unbox(box));
            }
        }
        Klass gsm_cls = find_class("", "GameSceneManager");
        Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
        Field f_drop = gsm_cls ? api.class_get_field_from_name(gsm_cls, "DropDie") : nullptr;
        if (gsm && f_drop) api.field_get_value(gsm, f_drop, &drop_die);
    }
    const bool hero_alive = (player_hp > 0 && drop_die == 0);
    // Match normal campaign fight_won: CurrentRegion advances past RegionCount only after clearing
    // the final boss, and Pause->Quit calls QuitMidway() while hero_alive is still true.
    const bool passed = !pause_rt::quit_requested && hero_alive &&
                        (region_count > 0 ? (current_region > region_count || stage > region_count) : (stage >= 1));
    LOGI("EndSecret(%d) check: stage=%d cur=%d cnt=%d hp=%d dropDie=%d quit=%d -> passed=%d",
         sid, stage, current_region, region_count, player_hp, static_cast<int>(drop_die),
         pause_rt::quit_requested ? 1 : 0, passed ? 1 : 0);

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
        int32_t total_items = 0;
        for (const auto& kv : current_run.items) total_items += kv.second;
        int32_t earned_stars = (stars[0] ? 1 : 0) + (stars[1] ? 1 : 0) + (stars[2] ? 1 : 0);
        last_run_summary = LastSecretRunSummary{
            true, false, passed, sid, current_region, earned_stars,
            current_run.gold, current_run.gems, current_run.exp, total_items
        };
        LOGI("EndSecret(%d) stage=%d pass=%d stars=[%d,%d,%d] cost=%lld gold=%d items=%zu",
             sid, stage, passed ? 1 : 0, stars[0] ? 1 : 0, stars[1] ? 1 : 0, stars[2] ? 1 : 0,
             static_cast<long long>(cost_time), current_run.gold, current_run.items.size());
    }

    // NOTE: Despite its protobuf field name "RegionId", UISecretFightResult.UpdatePage (0x12aaa3c)
    // passes G2C_EndSecret.RegionId directly to SecretCfg.GetCfg(key), "sec_Land_" + key, and
    // "SecretName_" + key — it must be the SecretId (101..130), not GameRegionCfg.RegionId.
    std::ostringstream o;
    o << "{\"Error\":0,\"RegionId\":" << sid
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
    pause_rt::on_enter_fight();
    death_rt::on_enter_fight();
    kinja::SecretState st;
    load_and_rollover(st);
    current_run = SecretRunTotals{};
    current_run.is_big = true;
    last_run_summary = LastSecretRunSummary{};
    current_run.secret_id = st.big_secret_id;
    primordial::on_enter_mode(st.big_secret_id);
    current_run.start_time = static_cast<int64_t>(std::time(nullptr));
    challenges_rt::in_activity_or_secret_run = true;
    challenges_rt::returning_from_activity_run = false;
    std::ostringstream o;
    o << "{\"Error\":0,\"BigSecretId\":" << st.big_secret_id
      << ",\"DailyBuff\":" << st.big_daily_buff
      << ",\"DailyMonsterBuff\":" << st.big_daily_monster_buff << "}";
    LOGI("EnterBigSecret id=%d buff=%d mbuff=%d", st.big_secret_id, st.big_daily_buff, st.big_daily_monster_buff);
    last_error = saved_error;
    return activity_rt::complete_obj_task(enter_big_secret_task, "G2C_EnterBigSecret", o.str(), roots);
}

Obj kill_big_secret_enemy_hook(int32_t /*enemy_id*/, int32_t instance_id, uint8_t is_boss, uint8_t is_elite, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    primordial::on_kill(instance_id);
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
    int32_t effective_stage = stage;
    int32_t region_count = 0;
    int32_t player_hp = 1;
    uint8_t drop_die = 0;
    {
        Klass fdm_cls = find_class("", "FightDataManager");
        Obj fdm = fdm_cls ? singleton(fdm_cls, roots) : nullptr;
        if (fdm) {
            Method get_cnt = find_method(fdm_cls, "get_RegionCount", {});
            Method get_cur = find_method(fdm_cls, "get_CurrentRegion", {});
            Method get_hp  = find_method(fdm_cls, "GetCurPlayerHp", {});
            Obj box = nullptr;
            if (get_cnt && invoke(get_cnt, fdm, nullptr, "FDM.get_RegionCount big", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                region_count = *static_cast<int32_t*>(api.object_unbox(box));
            }
            box = nullptr;
            if (effective_stage <= 0 && get_cur && invoke(get_cur, fdm, nullptr, "FDM.get_CurrentRegion big", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                effective_stage = *static_cast<int32_t*>(api.object_unbox(box));
            }
            box = nullptr;
            if (get_hp && invoke(get_hp, fdm, nullptr, "FDM.GetCurPlayerHp big", &box) && box && api.object_unbox(box)) {
                roots.retain(box);
                player_hp = *static_cast<int32_t*>(api.object_unbox(box));
            }
        }
        Klass gsm_cls = find_class("", "GameSceneManager");
        Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
        Field f_drop = gsm_cls ? api.class_get_field_from_name(gsm_cls, "DropDie") : nullptr;
        if (gsm && f_drop) api.field_get_value(gsm, f_drop, &drop_die);
    }
    const bool hero_alive = (player_hp > 0 && drop_die == 0);
    const bool passed = !pause_rt::quit_requested && hero_alive &&
                        (region_count > 0 && effective_stage > region_count);
    if (region_count > 0 && effective_stage > region_count) effective_stage = region_count;
    if (!current_run.ended) {
        current_run.ended = true;
        activity_rt::credit_run_rewards(current_run.gold, current_run.exp, current_run.gems, current_run.items, roots);
        if (effective_stage > st.big_max_stage) {
            st.big_max_stage = effective_stage;
            save_state(st);
            sync_big_secret(st, roots);
        }
        int32_t total_items = 0;
        for (const auto& kv : current_run.items) total_items += kv.second;
        last_run_summary = LastSecretRunSummary{
            true, true, passed, bid, effective_stage, 0,
            current_run.gold, current_run.gems, current_run.exp, total_items
        };
        LOGI("EndBigSecret(%d) stage=%d eff=%d cnt=%d best=%d gold=%d gems=%d items=%zu",
             bid, stage, effective_stage, region_count, st.big_max_stage,
             current_run.gold, current_run.gems, current_run.items.size());
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"Gold\":" << current_run.gold
      << ",\"Diamond\":" << current_run.gems
      << ",\"Exp\":" << current_run.exp
      << ",\"BigSecretId\":" << bid
      << ",\"Rank\":1,\"Stage\":" << effective_stage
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

// ---- HTML Activities Hub (assets/ui/activities.html) ----------------------------

inline std::string json_esc(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (unsigned char c : in) {
        if (c == '\"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else if (c < 0x20) out += ' ';
        else out.push_back(static_cast<char>(c));
    }
    return out;
}

inline int32_t local_iso_day_of_week() {
    const std::time_t now = std::time(nullptr);
    std::tm tm_local{};
    localtime_r(&now, &tm_local);
    // C tm_wday: 0=Sun..6=Sat -> ISO 1=Mon..7=Sun (matches ActivityCfg.open_day [2,4,6,7])
    return tm_local.tm_wday == 0 ? 7 : tm_local.tm_wday;
}

inline bool is_endless_boss_open_today() {
    const int32_t d = local_iso_day_of_week();
    return d == 2 || d == 4 || d == 6 || d == 7;
}

inline int32_t read_player_gems() {
    int64_t g = 0;
    json_read_int(load_seed("seed_player.json"), "Diamond", g);
    return static_cast<int32_t>(std::max<int64_t>(0, g));
}

inline std::string describe_buff(int32_t buff_id, Roots& roots) {
    if (buff_id <= 0) return "";
    const bool pt = (current_game_language() == 8);
    // Patch two missing/broken entries in 1.9.1 LanguageCfgData (651001 empty PT, 661006 "#ERROR!").
    if (buff_id == 651001) {
        return pt ? "Remova uma resposta errada: Escolhas de habilidade reduzidas para 2"
                  : "Remove a wrong answer: Skill choices reduced to 2";
    }
    if (buff_id == 661006) {
        return pt ? "Velocidade de ataque do herói aumentada" : "Player ASPD UP";
    }
    Obj buff = challenges_rt::config_row("BuffCfg", buff_id, roots);
    if (!buff) return "Buff #" + std::to_string(buff_id);
    const std::string name_key = challenges_rt::read_cfg_string(buff, "buff_name_key");
    const std::string desc_key = challenges_rt::read_cfg_string(buff, "buff_desc_key");
    const std::string name = challenges_rt::translate_key(name_key, roots);
    const std::string desc = challenges_rt::translate_key(desc_key, roots);
    const bool ok_n = !name.empty() && name != name_key && name != "#ERROR!";
    const bool ok_d = !desc.empty() && desc != desc_key && desc != "#ERROR!";
    if (ok_n && ok_d) return name + ": " + desc;
    if (ok_d) return desc;
    if (ok_n) return name;
    return "Buff #" + std::to_string(buff_id);
}

inline std::string format_secret_condition(int32_t cond_type, int32_t param, bool pt) {
    switch (cond_type) {
        case 1: return pt ? "Concluir a fase" : "Clear the stage";
        case 2: return pt ? ("Concluir em até " + std::to_string(param) + " min")
                          : ("Clear within " + std::to_string(param) + " min");
        case 3: return pt ? ("Sofrer dano ≤ " + std::to_string(param) + " vezes")
                          : ("Take ≤ " + std::to_string(param) + " hits total");
        case 4: return pt ? ("Derrotar o chefe em até " + std::to_string(param) + "s")
                          : ("Defeat boss within " + std::to_string(param) + "s");
        case 5: return pt ? ("Dano no chefe ≤ " + std::to_string(param) + " vezes")
                          : ("Take ≤ " + std::to_string(param) + " hits vs boss");
        case 6: return pt ? ("Dano na corrida ≤ " + std::to_string(param) + " vezes")
                          : ("Take ≤ " + std::to_string(param) + " run hits");
        case 7: return pt ? ("Cair ≤ " + std::to_string(param) + " vez(es)")
                          : ("Fall off ≤ " + std::to_string(param) + " time(s)");
        default: return pt ? "Completar objetivo" : "Complete objective";
    }
}

static std::string last_launched_tab = "events";

// Cards of the reward windows of activities.html: [{icon,name,count},...] without the brackets.
inline void write_reward_entries(std::ostream& o, bool pt, int32_t gold, int32_t gems, int32_t exp,
                                 const std::vector<std::pair<int32_t, int32_t>>& items, Roots& roots) {
    bool first = true;
    auto push_entry = [&](const char* icon, const std::string& name, int32_t cnt) {
        if (!first) o << ",";
        first = false;
        o << "{\"icon\":\"" << icon << "\",\"name\":\"" << json_esc(name) << "\",\"count\":" << cnt << "}";
    };
    if (gems > 0) push_entry("icon_diamond.png", pt ? "Gemas" : "Gems", gems);
    if (gold > 0) push_entry("icon_coin.png", pt ? "Ouro" : "Gold", gold);
    if (exp > 0) push_entry("it_hero_exp.webp", "EXP", exp);
    for (const auto& kv : items) {
        const int32_t iid = kv.first;
        const char* icon = "icon_crystal.png";
        if (iid == 1004) icon = "it_1004.webp";
        else if (iid == 1002) icon = "it_1002.webp";
        else if (iid == 1001) icon = "it_1001.webp";
        else if (iid >= 20001 && iid <= 20006) icon = "icon_book.png";
        else if (iid >= 700000 && iid < 800000) icon = "icon_crown.png";
        const std::string gkey = "goods_" + std::to_string(iid);
        std::string nm = challenges_rt::translate_key(gkey, roots);
        if (nm.empty() || nm == gkey || nm == "#ERROR!") {
            if (iid == 1004) nm = pt ? "Chave de Armamentos" : "Armaments Key";
            else if (iid >= 700000 && iid < 800000) nm = pt ? "Fragmento de Herói" : "Hero Shard";
            else if (iid >= 20001 && iid <= 20006) nm = pt ? "Pergaminho" : "Scroll";
            else nm = "Item #" + std::to_string(iid);
        }
        push_entry(icon, nm, kv.second);
    }
}

inline std::string build_activities_hub_json(const char* initial_tab = nullptr) {
    const std::string saved_error = last_error;
    Roots roots;
    kinja::ActivityState act;
    activity_rt::load_and_rollover(act);
    kinja::SecretState sec;
    load_and_rollover(sec);

    const int32_t lang = current_game_language();
    const bool pt = (lang == 8);  // ConfigTool index 8 = Portuguese
    const int32_t mr = activity_rt::read_saved_max_region();
    const int32_t ch = activity_rt::current_chapter();
    const int32_t gems = read_player_gems();
    const int32_t dow = local_iso_day_of_week();
    const bool boss_open = is_endless_boss_open_today();

    std::ostringstream o;
    o << "{\"lang\":" << lang
      << ",\"maxRegion\":" << mr
      << ",\"chapter\":" << ch
      << ",\"gems\":" << gems
      << ",\"dayOfWeek\":" << dow
      << ",\"bossOpenToday\":" << (boss_open ? "true" : "false")
      << ",\"fugu\":{\"times\":" << act.fugu_times << ",\"max\":2}"
      << ",\"boss\":{\"times\":" << act.boss_times << ",\"max\":2}"
      << ",\"daily\":{\"unlocked\":" << (mr >= 16 ? "true" : "false")
      << ",\"times\":" << act.daily_times
      << ",\"free\":2,\"max\":3"
      << ",\"hard\":" << (act.daily_select_hard >= 1 ? act.daily_select_hard : 1)
      << ",\"stage\":" << act.daily_stage
      << ",\"chests\":[" << act.daily_chest_status[0] << "," << act.daily_chest_status[1] << "," << act.daily_chest_status[2] << "]"
      << ",\"buffs\":[";
    for (int i = 0; i < 4; ++i) {
        if (i) o << ",";
        o << "\"" << json_esc(describe_buff(act.daily_buffs[static_cast<size_t>(i)], roots)) << "\"";
    }
    o << "]},\"smallSecret\":[";

    for (int32_t i = 0; i < kinja::kSmallSecretCount; ++i) {
        if (i) o << ",";
        const int32_t sid = kinja::kSmallSecretFirstId + i;
        int32_t unlock_reg = 4 + i * 3;
        std::vector<int32_t> cond_ids;
        if (Obj cfg = get_secret_cfg(sid, roots)) {
            read_cfg_int(cfg, "ChapterRegionId", unlock_reg, true);
            read_int_array_field(cfg, "ConditionGroup", cond_ids, roots);
        }
        const bool unlocked = (mr >= unlock_reg);
        const auto& prog = sec.small[static_cast<size_t>(i)];
        o << "{\"id\":" << sid
          << ",\"unlockRegion\":" << unlock_reg
          << ",\"unlocked\":" << (unlocked ? "true" : "false")
          << ",\"stars\":" << static_cast<int>(prog.stars_mask & 0x7u)
          << ",\"claimed\":" << static_cast<int>(prog.claimed_mask & 0x7u)
          << ",\"conds\":[";
        for (size_t c = 0; c < 3; ++c) {
            if (c) o << ",";
            std::string desc = pt ? "Concluir a fase" : "Clear the stage";
            if (c < cond_ids.size()) {
                if (Obj cc = get_condition_cfg(cond_ids[c], roots)) {
                    int32_t ctype = 1, cparam = 0;
                    read_cfg_int(cc, "ConditionType", ctype, true);
                    read_cfg_int(cc, "ConditionParam", cparam, true);
                    desc = format_secret_condition(ctype, cparam, pt);
                }
            }
            o << "\"" << json_esc(desc) << "\"";
        }
        o << "]}";
    }

    const int32_t big_tier = std::max<int32_t>(1, sec.big_secret_id - kinja::kBigSecretFirstId + 1);
    o << "],\"bigSecret\":{\"id\":" << sec.big_secret_id
      << ",\"unlocked\":" << (mr >= 6 ? "true" : "false")
      << ",\"tier\":" << big_tier
      << ",\"maxStage\":" << sec.big_max_stage
      << ",\"playerBuff\":\"" << json_esc(describe_buff(sec.big_daily_buff, roots)) << "\""
      << ",\"monsterBuff\":\"" << json_esc(describe_buff(sec.big_daily_monster_buff, roots)) << "\"}";
    if (initial_tab && *initial_tab) {
        o << ",\"initialTab\":\"" << json_esc(initial_tab) << "\"";
    }
    if (last_run_summary.valid) {
        const auto& r = last_run_summary;
        o << ",\"lastRun\":{\"isBig\":" << (r.is_big ? "true" : "false")
          << ",\"passed\":" << (r.passed ? "true" : "false")
          << ",\"id\":" << r.id
          << ",\"stage\":" << r.stage
          << ",\"stars\":" << r.stars
          << ",\"gold\":" << r.gold
          << ",\"gems\":" << r.gems
          << ",\"exp\":" << r.exp
          << ",\"items\":" << r.items << "}";
        last_run_summary.valid = false;
    }
    if (last_claimed_reward.valid) {
        const auto& cr = last_claimed_reward;
        o << ",\"claimedReward\":{\"chestImg\":\"" << json_esc(cr.chest_img) << "\",\"entries\":[";
        write_reward_entries(o, pt, cr.gold, cr.gems, cr.exp, cr.items, roots);
        o << "]}";
        last_claimed_reward = ClaimedChestReward{};
    }
    o << "}";

    last_error = saved_error;
    return o.str();
}

inline bool req_enter_fight_cfg(Obj cfg, Roots& roots) {
    if (!cfg) return false;
    Klass frm_cls = find_class("", "FightRecordManager");
    Obj frm = frm_cls ? singleton(frm_cls, roots) : nullptr;
    Method req = frm_cls ? find_method(frm_cls, "ReqEnterFight", {"ConfigBase", "System.Boolean"}, true) : nullptr;
    if (!frm || !req) {
        LOGE("FightRecordManager.ReqEnterFight unavailable");
        return false;
    }
    uint8_t is_restart = 0;
    void* args[] = {cfg, &is_restart};
    return invoke(req, frm, args, "FightRecordManager.ReqEnterFight(ConfigBase, false)");
}

inline Obj get_activity_cfg(int32_t activity_id, Roots& roots) {
    Klass cls = find_class("", "ActivityCfg");
    Method get = cls ? find_method(cls, "GetCfg", {"System.Int32"}, true) : nullptr;
    if (!get) return nullptr;
    int32_t id = activity_id;
    void* args[] = {&id};
    Obj cfg = nullptr;
    if (!invoke(get, nullptr, args, "ActivityCfg.GetCfg", &cfg) || !cfg) return nullptr;
    return roots.retain(cfg);
}

// UIBigSecretFightResult of 1.9.1 has no field nor method for the gains: it only opens and closes.
// Our result window covers it as soon as it opens; its button closes the original one, which leaves
// the fight by the original route. Without this hook, the hub still shows the gains on Home.
void (*original_big_result_open)(Obj, Method) = nullptr;
uint32_t big_result_handle = 0;

inline void big_result_open_hook(Obj self, Method method) {
    if (original_big_result_open) original_big_result_open(self, method);
    if (!self || !last_run_summary.valid || !last_run_summary.is_big) return;
    const std::string saved_error = last_error;
    Roots roots;
    const int32_t lang = current_game_language();
    std::ostringstream o;
    o << "{\"lang\":" << lang << ",\"runResult\":{\"passed\":" << (last_run_summary.passed ? "true" : "false")
      << ",\"stage\":" << last_run_summary.stage << ",\"entries\":[";
    write_reward_entries(o, lang == 8, current_run.gold, current_run.gems, current_run.exp, current_run.items, roots);
    o << "]}}";
    if (big_result_handle) api.gchandle_free(big_result_handle);
    big_result_handle = api.gchandle_new(self, false);
    last_run_summary.valid = false;
    challenges_rt::open_overlay_jni("activities", o.str(), 0, 0, 0, 0, 0, 0, 0);
    LOGI("Grand Realm result window opened over UIBigSecretFightResult (%zu bytes)", o.str().size());
    last_error = saved_error;
}

inline void close_big_result(Roots& roots) {
    if (!big_result_handle) return;
    Obj ui = roots.retain(api.gchandle_get_target(big_result_handle));
    api.gchandle_free(big_result_handle);
    big_result_handle = 0;
    Method close = ui ? find_method(api.object_get_class(ui), "OnClickClose", {"UnityEngine.GameObject"}) : nullptr;
    void* args[] = {nullptr};
    if (!close || !invoke(close, ui, args, "UIBigSecretFightResult.OnClickClose"))
        LOGE("Grand Realm result: original window did not close: %s", last_error.c_str());
}

inline std::string handle_activities_action(int32_t action, int32_t arg) {
    const std::string saved_error = last_error;
    Roots roots;

    if (action == 710) {  // button of the Grand Realm result window
        challenges_rt::close_overlay_jni(false);
        close_big_result(roots);
        last_error = saved_error;
        return "";
    }

    if (action == 701) {
        // Enter Daily Event: 1002 (Fugu), 2001 (Endless Boss), 3001 (Daily Challenge)
        kinja::ActivityState st;
        activity_rt::load_and_rollover(st);
        if (arg == kinja::kActivityIdEndlessBoss && !is_endless_boss_open_today()) {
            last_error = saved_error;
            return build_activities_hub_json();
        }
        if (arg == kinja::kActivityIdDailyChallenge) {
            if (activity_rt::read_saved_max_region() < 16) {
                last_error = saved_error;
                return build_activities_hub_json();
            }
            if (st.daily_select_hard < 1 || st.daily_select_hard > 3) {
                st.daily_select_hard = 1;
                activity_rt::save_state(st);
            }
        }
        const int32_t gem_cost = kinja::activity_entry_gem_cost(st, arg);
        if (gem_cost < 0 || (gem_cost > 0 && read_player_gems() < gem_cost)) {
            last_error = saved_error;
            return build_activities_hub_json();
        }
        activity_rt::sync_activity_manager(st, roots);
        if (Obj cfg = get_activity_cfg(arg, roots)) {
            last_launched_tab = "events";
            challenges_rt::close_overlay_jni(false);
            req_enter_fight_cfg(cfg, roots);
            last_error = saved_error;
            return "";
        }
    } else if (action == 702) {
        // Select Daily Challenge difficulty (1..3) — locked once 1st entry/progress is made today
        if (arg >= 1 && arg <= 3) {
            kinja::ActivityState st;
            activity_rt::load_and_rollover(st);
            if (st.daily_times == 0 && st.daily_stage == 0) {
                st.daily_select_hard = arg;
                activity_rt::save_state(st);
                activity_rt::sync_activity_manager(st, roots);
            }
        }
    } else if (action == 703) {
        // Claim Daily Challenge chest (0..2)
        kinja::ActivityState st;
        activity_rt::load_and_rollover(st);
        if (kinja::can_claim_daily_box(st, arg)) {
            const int32_t diff = st.daily_select_hard >= 1 ? st.daily_select_hard : 1;
            const int32_t gems = kinja::daily_challenge_box_gems(diff, arg);
            st.daily_chest_status[static_cast<size_t>(arg)] = 1;
            if (grant_local_currency_reward(0, 0, roots, gems) && activity_rt::save_state(st)) {
                activity_rt::sync_activity_manager(st, roots);
                last_claimed_reward = ClaimedChestReward{};
                last_claimed_reward.valid = true;
                last_claimed_reward.chest_img = (arg == 2) ? "act_progress_b2.png" : "act_progress_b1.png";
                last_claimed_reward.gems = gems;
                LOGI("HTML Activities: claimed Daily box %d (+%d gems)", arg, gems);
            }
        }
    } else if (action == 704) {
        // Enter Small Secret stage (101..130)
        kinja::SecretState st;
        load_and_rollover(st);
        sync_small_secrets_all(st, roots);
        if (Obj cfg = get_secret_cfg(arg, roots)) {
            last_launched_tab = "secret";
            challenges_rt::close_overlay_jni(false);
            req_enter_fight_cfg(cfg, roots);
            last_error = saved_error;
            return "";
        }
    } else if (action == 705) {
        // Claim Small Secret chest: arg = secret_id * 10 + chest_number
        const int32_t secret_id = arg / 10;
        const int32_t chest_number = arg % 10;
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
            ClaimedChestReward summary;
            if (reward_id > 0 && grant_reward_cfg_row(reward_id, roots, &summary)) {
                const int32_t idx = kinja::small_secret_index(secret_id);
                st.small[static_cast<size_t>(idx)].claimed_mask |= static_cast<uint8_t>(1u << chest_number);
                if (save_state(st)) {
                    sync_small_secret_one(st, secret_id, roots);
                    summary.chest_img = (chest_number == 2) ? "act_starbox_2.png" : "act_starbox_1.png";
                    last_claimed_reward = summary;
                    LOGI("HTML Activities: claimed Secret %d chest %d (reward %d)", secret_id, chest_number, reward_id);
                }
            }
        }
    } else if (action == 706) {
        // Enter Big Secret (unlocks at Chapter 5, ChapterRegionId == 6)
        if (activity_rt::read_saved_max_region() < 6) {
            last_error = saved_error;
            return build_activities_hub_json();
        }
        kinja::SecretState st;
        load_and_rollover(st);
        sync_big_secret(st, roots);
        if (Obj cfg = get_secret_cfg(st.big_secret_id, roots)) {
            last_launched_tab = "big";
            challenges_rt::close_overlay_jni(false);
            req_enter_fight_cfg(cfg, roots);
            last_error = saved_error;
            return "";
        }
    }

    last_error = saved_error;
    return build_activities_hub_json();
}

inline void open_activities_hub_now(const char* initial_tab = nullptr) {
    const std::string saved_error = last_error;
    const std::string json = build_activities_hub_json(initial_tab);
    challenges_rt::open_overlay_jni("activities", json, 0, 0, 0, 0, 0, 0, 0);
    LOGI("HTML Activities hub opened (tab=%s, %zu bytes)", initial_tab ? initial_tab : "default", json.size());
    last_error = saved_error;
}

// Replaces UIMainPanel.OnClickActivityPage (0xfca0b4) and UIMainPanel.OnClickActivity (0xfc8f80)
// so every manual entry point on Home opens our HTML Activities hub (activities.html).
void open_activities_hub_hook(Obj /*self*/, Obj /*go*/, Method) {
    open_activities_hub_now(nullptr);
}

// Wraps UIMainPanel.DoStart (0xfcbde4): when returning from any Daily Event, Secret Realm, or
// Big Secret fight, GameSceneManager.Instance.EndActivity is true and DoStart would open the
// legacy native UIActivityPanel. Clear EndActivity before calling the original DoStart, then
// open our HTML Activities hub on the tab the player launched from.
using MainPanelDoStartOriginal = void (*)(Obj, Method);
MainPanelDoStartOriginal original_main_panel_do_start = nullptr;

// Wraps GameSceneManager.Exit (0x269f210): called ONLY after the player closes the native
// fight result screen (or quits from Pause) to leave the fight scene and return to Home.
// This guarantees activities.html NEVER flashes over any native reward screen.
using GameSceneExitOriginal = void (*)(Obj, Method);
GameSceneExitOriginal original_game_scene_exit = nullptr;

inline void close_stale_fight_uis(Roots& roots) {
    Klass ui_cls = find_class("", "UIManager");
    Obj ui_mgr = ui_cls ? singleton(ui_cls, roots) : nullptr;
    Method check_m = ui_cls ? find_method(ui_cls, "CheckUiIsOpen", {"System.String"}) : nullptr;
    Method close_m = ui_cls ? find_method(ui_cls, "Close", {"System.String"}) : nullptr;
    if (!ui_mgr || !check_m || !close_m) return;
    static const char* kFightOnlyPanels[] = {
        "UISelectHalidomPanel",
        "UIRollHalidomPanel",
        "UIRandomBuffPanel",
        "UIUnchartedSkillTips"
    };
    for (const char* name : kFightOnlyPanels) {
        if (pause_rt::ui_is_open(ui_mgr, check_m, name, roots)) {
            Obj s = roots.retain(api.string_new(name));
            if (s) {
                void* args[] = {s};
                invoke(close_m, ui_mgr, args, "UIManager.Close stale fight UI");
                LOGI("Closed stale fight UI panel: %s", name);
            }
        }
    }
}

void game_scene_exit_hook(Obj self, Method method) {
    if (challenges_rt::in_activity_or_secret_run) {
        challenges_rt::in_activity_or_secret_run = false;
        // Only if the Grand Realm result window did not show the gains (big_result_open_hook):
        // the hub banner shows them on Home. Every other mode stays on Home.
        challenges_rt::returning_from_activity_run =
            last_launched_tab == "big" && last_run_summary.valid && last_run_summary.is_big;
        LOGI("GameSceneManager.Exit from Activity/Secret run -> Home (Grand Realm summary=%d)",
             challenges_rt::returning_from_activity_run ? 1 : 0);
    }
    {
        const std::string saved_error = last_error;
        Roots roots;
        close_stale_fight_uis(roots);
        last_error = saved_error;
    }
    if (original_game_scene_exit) {
        original_game_scene_exit(self, method);
    }
}

void main_panel_do_start_hook(Obj self, Method method) {
    {
        const std::string saved_error = last_error;
        Roots roots;
        Klass gsm_cls = find_class("", "GameSceneManager");
        Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
        Field f_end = gsm_cls ? api.class_get_field_from_name(gsm_cls, "EndActivity") : nullptr;
        if (gsm && f_end) {
            uint8_t val = 0;
            api.field_get_value(gsm, f_end, &val);
            if (val != 0) {
                uint8_t zero = 0;
                api.field_set_value(gsm, f_end, &zero);
            }
        }
        last_error = saved_error;
    }

    if (original_main_panel_do_start) {
        original_main_panel_do_start(self, method);
    }
}

// Wraps BigSecretActivity.<>c__DisplayClass4_0.<OnUnchartedGetSkill>b__0 (0xf9bf30):
// In 1.9.1, Habby passed the raw Chinese developer strings buffCfg.buff_name / buffCfg.buff_desc
// to UIUnchartedSkillTips.UpdateTips instead of translating buff_name_key / buff_desc_key.
// We localize those fields on buffCfg via official IL2CPP APIs before calling the original
// callback, and record the bonus buff ID so the HTML Pause menu also displays it.
using UnchartedSkillCbOriginal = void (*)(Obj, Obj, Method);
UnchartedSkillCbOriginal original_uncharted_skill_cb = nullptr;

void uncharted_skill_cb_hook(Obj closure, Obj ui, Method method) {
    if (closure) {
        const std::string saved_error = last_error;
        Roots roots;
        Klass cls = api.object_get_class(closure);
        Field f_cfg = cls ? api.class_get_field_from_name(cls, "buffCfg") : nullptr;
        Obj buff_cfg = nullptr;
        if (f_cfg) api.field_get_value(closure, f_cfg, &buff_cfg);
        if (buff_cfg) {
            roots.retain(buff_cfg);
            int32_t bid = 0;
            challenges_rt::read_cfg_int(buff_cfg, "id", bid);
            if (bid > 0) pause_rt::bonus_buff_ids.push_back(bid);

            const std::string name_key = challenges_rt::read_cfg_string(buff_cfg, "buff_name_key");
            const std::string desc_key = challenges_rt::read_cfg_string(buff_cfg, "buff_desc_key");
            std::string name = challenges_rt::translate_key(name_key, roots);
            std::string desc = challenges_rt::translate_key(desc_key, roots);
            const bool ok_n = !name.empty() && name != name_key && name != "#ERROR!";
            const bool ok_d = !desc.empty() && desc != desc_key && desc != "#ERROR!";
            Klass bcls = api.object_get_class(buff_cfg);
            if (bcls && ok_n) {
                if (Field fn = api.class_get_field_from_name(bcls, "buff_name")) {
                    Obj s = roots.retain(api.string_new(name.c_str()));
                    if (s) api.field_set_value(buff_cfg, fn, s);
                }
            } else if (bcls && ok_d) {
                // If buff_name_key has no translation (e.g. 5100902), show a clean localized label instead of Chinese.
                const bool pt = (current_game_language() == 8);
                if (Field fn = api.class_get_field_from_name(bcls, "buff_name")) {
                    Obj s = roots.retain(api.string_new(pt ? "Bônus do Grande Reino" : "Grand Realm Bonus"));
                    if (s) api.field_set_value(buff_cfg, fn, s);
                }
            }
            if (bcls && ok_d) {
                if (Field fd = api.class_get_field_from_name(bcls, "buff_desc")) {
                    Obj s = roots.retain(api.string_new(desc.c_str()));
                    if (s) api.field_set_value(buff_cfg, fd, s);
                }
            }
            LOGI("BigSecret bonus buff %d localized: name='%s' desc='%s'", bid,
                 ok_n ? name.c_str() : "(fallback)", ok_d ? desc.c_str() : "(raw)");
        }
        last_error = saved_error;
    }
    if (original_uncharted_skill_cb) {
        original_uncharted_skill_cb(closure, ui, method);
    }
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

    const std::array<uint8_t, 16> big_result_open = {
        0xf3,0x0f,0x1e,0xf8, 0xfd,0x7b,0x01,0xa9, 0xfd,0x43,0x00,0x91, 0xf3,0x03,0x00,0xaa
    };
    if (void* t = make_entry_trampoline(base, 0x12a1ad0, big_result_open)) {
        original_big_result_open = reinterpret_cast<void (*)(Obj, Method)>(t);
        if (!patch_entry(base, 0x12a1ad0, big_result_open, "UIBigSecretFightResult.DoOpen",
                         reinterpret_cast<uintptr_t>(&big_result_open_hook)))
            LOGE("Grand Realm result hook: %s", last_error.c_str());
    } else LOGE("Could not allocate UIBigSecretFightResult.DoOpen trampoline");

    const std::array<uint8_t, 16> open_act_page = {
        0xf6,0x57,0xbd,0xa9, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91
    };
    if (!patch_entry(base, 0xfca0b4, open_act_page, "UIMainPanel.OnClickActivityPage HTML hub",
                     reinterpret_cast<uintptr_t>(&open_activities_hub_hook))) {
        LOGE("Could not install UIMainPanel.OnClickActivityPage HTML hook: %s", last_error.c_str());
    }
    if (!patch_entry(base, 0xfc8f80, open_act_page, "UIMainPanel.OnClickActivity HTML hub",
                     reinterpret_cast<uintptr_t>(&open_activities_hub_hook))) {
        LOGE("Could not install UIMainPanel.OnClickActivity HTML hook: %s", last_error.c_str());
    }

    const std::array<uint8_t, 16> main_do_start = {
        0xf8,0x5f,0xbc,0xa9, 0xf6,0x57,0x01,0xa9, 0xf4,0x4f,0x02,0xa9, 0xfd,0x7b,0x03,0xa9
    };
    void* do_start_trampoline = make_entry_trampoline(base, 0xfcbde4, main_do_start);
    if (do_start_trampoline) {
        original_main_panel_do_start = reinterpret_cast<MainPanelDoStartOriginal>(do_start_trampoline);
        if (!patch_entry(base, 0xfcbde4, main_do_start, "UIMainPanel.DoStart EndActivity HTML hub",
                         reinterpret_cast<uintptr_t>(&main_panel_do_start_hook))) {
            original_main_panel_do_start = nullptr;
            LOGE("Could not install UIMainPanel.DoStart HTML hub hook: %s", last_error.c_str());
        }
    } else {
        LOGE("Could not allocate UIMainPanel.DoStart trampoline");
    }

    const std::array<uint8_t, 16> gsm_exit = {
        0xf8,0x5f,0xbc,0xa9, 0xf6,0x57,0x01,0xa9, 0xf4,0x4f,0x02,0xa9, 0xfd,0x7b,0x03,0xa9
    };
    void* exit_trampoline = make_entry_trampoline(base, 0x269f210, gsm_exit);
    if (exit_trampoline) {
        original_game_scene_exit = reinterpret_cast<GameSceneExitOriginal>(exit_trampoline);
        if (!patch_entry(base, 0x269f210, gsm_exit, "GameSceneManager.Exit Activity return",
                         reinterpret_cast<uintptr_t>(&game_scene_exit_hook))) {
            original_game_scene_exit = nullptr;
            LOGE("Could not install GameSceneManager.Exit hook: %s", last_error.c_str());
        }
    } else {
        LOGE("Could not allocate GameSceneManager.Exit trampoline");
    }

    const std::array<uint8_t, 16> uncharted_cb = {
        0xf5,0x0f,0x1d,0xf8, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91
    };
    void* uncharted_trampoline = make_entry_trampoline(base, 0xf9bf30, uncharted_cb);
    if (uncharted_trampoline) {
        original_uncharted_skill_cb = reinterpret_cast<UnchartedSkillCbOriginal>(uncharted_trampoline);
        if (!patch_entry(base, 0xf9bf30, uncharted_cb, "BigSecretActivity.<OnUnchartedGetSkill>b__0",
                         reinterpret_cast<uintptr_t>(&uncharted_skill_cb_hook))) {
            original_uncharted_skill_cb = nullptr;
            LOGE("Could not install BigSecret bonus buff localization hook: %s", last_error.c_str());
        }
    } else {
        LOGE("Could not allocate BigSecret bonus buff trampoline");
    }
}

}  // namespace secret_rt
