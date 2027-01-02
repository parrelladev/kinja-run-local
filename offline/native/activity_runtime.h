#pragma once
// Offline runtime for Phase 1 Activity modes (v2.6.0):
//   - Endless Boss (2001, EndlessBossActivity, open_day Tue/Thu/Sat/Sun, 2/day)
//   - Fugu / Sushi Catch (1002, CatchMonsterActivity, daily, 2/day)
//   - Daily Challenge (3001, DailyChallengeActivity, daily after Ch.15, 2 free + 1 for 100 gems)
// Included inside the bridge anonymous namespace after challenges_runtime.h / pacts_runtime.h.
// activity_modes.h is included at the top of offline_bridge.cpp (global ::kinja namespace).

bool patch_entry(uintptr_t base, uintptr_t rva, const std::array<uint8_t, 16>& expected,
                 const char* label, uintptr_t target);
void* make_entry_trampoline(uintptr_t base, uintptr_t method_va,
                            const std::array<uint8_t, 16>& expected);

namespace activity_rt {

LocalTaskApi enter_activity_task;
LocalTaskApi kill_activity_task;
LocalTaskApi end_activity_task;
LocalTaskApi update_monster_count_task;
LocalTaskApi refresh_skill_task;
LocalTaskApi enter_globefish_task;
LocalTaskApi kill_globefish_task;
LocalTaskApi end_globefish_task;
LocalTaskApi add_buff_task;
LocalTaskApi extra_time_task;
LocalTaskApi select_hard_task;
LocalTaskApi gain_reward_task;
LocalTaskApi extra_reward_task;

struct RunTotals {
    int32_t activity_id = 0;
    int32_t kill_count = 0;
    int32_t gold = 0;
    int32_t gems = 0;
    int32_t exp = 0;
    bool ended = false;
    std::vector<std::pair<int32_t, int32_t>> items;
    // Endless Boss only: every G2C_KillActivityEnemy answered in this run, for
    // endless_boss_show_result_hook.
    std::vector<std::string> boss_kill_payloads;
};

RunTotals current_run;

inline std::string state_path() {
    return files_dir + "/offline_save/activity_state.json";
}

inline int32_t read_saved_max_region() {
    int64_t mr = 2;
    json_read_int(load_seed("seed_regions.json"), "MaxRegion", mr);
    return std::max<int32_t>(2, static_cast<int32_t>(mr));
}

inline int32_t current_chapter() {
    return std::max<int32_t>(1, read_saved_max_region() - 1);
}

inline bool load_state(kinja::ActivityState& out) {
    std::string text;
    if (read_local_text(state_path(), text) && !text.empty()) {
        if (kinja::parse_activity_state(text, out)) return true;
        LOGE("activity_state.json invalid; resetting to fresh daily state");
    }
    out = kinja::ActivityState{};
    return true;
}

inline bool save_state(const kinja::ActivityState& s) {
    if (files_dir.empty()) return false;
    return write_file(state_path(), kinja::serialize_activity_state(s));
}

inline bool load_and_rollover(kinja::ActivityState& s) {
    load_state(s);
    const int32_t today = local_calendar_day();
    const int32_t mr = read_saved_max_region();
    if (kinja::ensure_activity_day(s, today, mr)) {
        save_state(s);
    }
    return true;
}

inline bool sync_activity_manager(const kinja::ActivityState& s, Roots& roots) {
    Klass jc = find_class("Newtonsoft.Json", "JsonConvert");
    Klass msg_cls = find_class("ET", "G2C_FightActivityInfo");
    Klass mgr_cls = find_class("", "ActivityManager");
    Method deser = jc ? find_method(jc, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Method on_data = mgr_cls ? find_method(mgr_cls, "OnGetActivityData", {"ET.G2C_FightActivityInfo"}) : nullptr;
    Obj mgr = mgr_cls ? singleton(mgr_cls, roots) : nullptr;
    if (!jc || !msg_cls || !deser || !on_data || !mgr) {
        LOGE("ActivityManager.OnGetActivityData unavailable");
        return false;
    }
    const int64_t now_sec = static_cast<int64_t>(std::time(nullptr));
    const std::string payload = kinja::serialize_fight_activity_info_json(s, now_sec);
    Obj resp = deserialize_local_payload(deser, msg_cls, payload, roots);
    if (!resp) return false;
    void* args[] = {resp};
    return invoke(on_data, mgr, args, "ActivityManager.OnGetActivityData local sync");
}

inline void on_bootstrap(Roots& roots) {
    const std::string saved_error = last_error;
    kinja::ActivityState s;
    load_and_rollover(s);
    if (!sync_activity_manager(s, roots)) {
        LOGE("Activity bootstrap sync failed: %s", last_error.c_str());
    } else {
        LOGI("ActivityManager initialized (day=%d fugu=%d/2 boss=%d/2 daily=%d/3 hard=%d stage=%d region=%d)",
             s.day, s.fugu_times, s.boss_times, s.daily_times, s.daily_select_hard, s.daily_stage, s.daily_region_id);
    }
    last_error = saved_error;
}

// Returns true while GameSceneManager.ActivityFightScript is non-null (used to isolate
// Pacts / HTML pause / HTML death from Activity runs).
inline bool is_in_activity_fight(Roots& roots) {
    const std::string saved_error = last_error;
    Klass gsm_cls = find_class("", "GameSceneManager");
    Obj gsm = gsm_cls ? singleton(gsm_cls, roots) : nullptr;
    Field f = gsm_cls ? api.class_get_field_from_name(gsm_cls, "_activityFightScript") : nullptr;
    Obj script = nullptr;
    if (gsm && f) api.field_get_value(gsm, f, &script);
    last_error = saved_error;
    return script != nullptr;
}

inline void reset_pacts_for_activity() {
    pacts_rt::run_mask.store(0);
    {
        std::lock_guard<std::mutex> lock(pacts_rt::fury_mutex);
        pacts_rt::fury_state = kinja::FuryState{};
    }
    pacts_rt::hud_dirty.store(true);
}

inline void add_run_item(int32_t item_id, int32_t count) {
    if (item_id <= 0 || count <= 0) return;
    for (auto& kv : current_run.items) {
        if (kv.first == item_id) { kv.second += count; return; }
    }
    current_run.items.push_back({item_id, count});
}

inline std::string serialize_items_array(const std::vector<std::pair<int32_t, int32_t>>& items) {
    std::ostringstream o;
    o << "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) o << ",";
        o << "{\"ItemId\":" << items[i].first << ",\"ItemCount\":" << items[i].second << "}";
    }
    o << "]";
    return o.str();
}

inline bool credit_run_rewards(int32_t gold, int32_t exp, int32_t gems,
                               const std::vector<std::pair<int32_t, int32_t>>& items, Roots& roots) {
    bool all_ok = true;
    if (gold > 0 || exp > 0 || gems > 0) {
        if (!grant_local_currency_reward(gold, exp, roots, gems)) {
            LOGE("Activity currency credit failed: %s", last_error.c_str());
            all_ok = false;
        }
    }
    if (!items.empty()) {
        std::string items_json = load_seed("seed_items.json");
        bool ok = !items_json.empty();
        for (const auto& kv : items) {
            if (ok) ok = json_add_item(items_json, "ItemsInfo", kv.first, kv.second, "ItemId", "Count");
        }
        if (ok && write_file(files_dir + "/offline_save/seed_items.json", items_json)) {
            refresh_local_chest_inventory(roots);
        } else {
            LOGE("Activity item credit failed");
            all_ok = false;
        }
    }
    return all_ok;
}

inline void notify_activity_update(int32_t activity_id, int32_t times, int32_t level, Roots& roots) {
    Klass mgr_cls = find_class("", "ActivityManager");
    Obj mgr = mgr_cls ? singleton(mgr_cls, roots) : nullptr;
    Method upd = mgr_cls ? find_method(mgr_cls, "OnUpdateActivityData",
                                       {"System.Int32", "System.Int32", "System.Int32"}) : nullptr;
    if (!mgr || !upd) return;
    int32_t a = activity_id, t = times, lv = level;
    void* args[] = {&a, &t, &lv};
    invoke(upd, mgr, args, "ActivityManager.OnUpdateActivityData");
}

inline Obj complete_bool_task(LocalTaskApi& task, bool value, Roots& roots) {
    if (!task.create || !task.set_result) return nullptr;
    return complete_local_task(task, nullptr, value, roots);
}

inline Obj complete_obj_task(LocalTaskApi& task, const char* msg_name, const std::string& json, Roots& roots) {
    if (!task.create || !task.set_result) return nullptr;
    Klass jc = find_class("Newtonsoft.Json", "JsonConvert");
    Klass msg_cls = find_class("ET", msg_name);
    Method deser = jc ? find_method(jc, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Obj resp = (jc && msg_cls && deser) ? deserialize_local_payload(deser, msg_cls, json, roots) : nullptr;
    return complete_local_task(task, resp, false, roots);
}

// ---- 13 ET RPC Hooks -------------------------------------------------------------

inline bool is_endless_boss_open_now() {
    const std::time_t now = std::time(nullptr);
    std::tm tm_local{};
    localtime_r(&now, &tm_local);
    const int d = (tm_local.tm_wday == 0) ? 7 : tm_local.tm_wday;
    return d == 2 || d == 4 || d == 6 || d == 7;
}

Obj enter_activity_hook(int32_t activity_id, int32_t /*enemy_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    reset_pacts_for_activity();
    pause_rt::on_enter_fight();
    death_rt::on_enter_fight();
    kinja::ActivityState st;
    load_and_rollover(st);
    if (activity_id == kinja::kActivityIdEndlessBoss && !is_endless_boss_open_now()) {
        LOGI("EnterActivity(2001) refused: Endless Boss closed today");
        last_error = saved_error;
        return complete_bool_task(enter_activity_task, false, roots);
    }
    const int32_t gem_cost = kinja::activity_entry_gem_cost(st, activity_id);
    if (gem_cost < 0) {
        LOGI("EnterActivity(%d) refused: daily limit reached", activity_id);
        last_error = saved_error;
        return complete_bool_task(enter_activity_task, false, roots);
    }
    if (gem_cost > 0) {
        if (!grant_local_currency_reward(0, 0, roots, -gem_cost)) {
            LOGI("EnterActivity(%d) refused: insufficient gems (%d)", activity_id, gem_cost);
            last_error = saved_error;
            return complete_bool_task(enter_activity_task, false, roots);
        }
    }
    current_run = RunTotals{};
    current_run.activity_id = activity_id;
    primordial::on_enter_mode(activity_id);
    challenges_rt::in_activity_or_secret_run = true;
    challenges_rt::returning_from_activity_run = false;
    LOGI("EnterActivity(%d) accepted (gemCost=%d)", activity_id, gem_cost);
    last_error = saved_error;
    return complete_bool_task(enter_activity_task, true, roots);
}

Obj enter_globefish_hook(int32_t activity_id, int32_t /*enemy_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    reset_pacts_for_activity();
    pause_rt::on_enter_fight();
    death_rt::on_enter_fight();
    kinja::ActivityState st;
    load_and_rollover(st);
    if (kinja::activity_entry_gem_cost(st, kinja::kActivityIdFugu) < 0) {
        LOGI("EnterGlobeFish(%d) refused: daily limit reached", activity_id);
        last_error = saved_error;
        return complete_bool_task(enter_globefish_task, false, roots);
    }
    current_run = RunTotals{};
    current_run.activity_id = kinja::kActivityIdFugu;
    primordial::on_enter_mode(kinja::kActivityIdFugu);
    challenges_rt::in_activity_or_secret_run = true;
    challenges_rt::returning_from_activity_run = false;
    LOGI("EnterGlobeFish(%d) accepted", activity_id);
    last_error = saved_error;
    return complete_bool_task(enter_globefish_task, true, roots);
}

Obj kill_activity_enemy_hook(int32_t /*enemy_id*/, int32_t instance_id, uint8_t is_boss, uint8_t is_elite, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    primordial::on_kill(instance_id);
    const int32_t ch = current_chapter();
    kinja::ActivityKillReward r;
    if (current_run.activity_id == kinja::kActivityIdEndlessBoss) {
        r = kinja::endless_boss_kill_reward(current_run.kill_count, ch);
    } else {
        kinja::ActivityState st;
        load_and_rollover(st);
        const int32_t diff = st.daily_select_hard >= 1 ? st.daily_select_hard : 1;
        r = kinja::daily_challenge_kill_reward(diff, ch, is_boss != 0, is_elite != 0);
    }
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
      << ",\"Items\":" << serialize_items_array(drop)
      << ",\"EquipsUid\":[],\"InstanceId\":" << instance_id << "}";
    if (current_run.activity_id == kinja::kActivityIdEndlessBoss) {
        current_run.boss_kill_payloads.push_back(o.str());
    }
    last_error = saved_error;
    return complete_obj_task(kill_activity_task, "G2C_KillActivityEnemy", o.str(), roots);
}

Obj kill_globefish_enemy_hook(int32_t /*enemy_id*/, int32_t instance_id, uint8_t /*is_boss*/, uint8_t /*is_elite*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    primordial::on_kill(instance_id);
    const kinja::ActivityKillReward r = kinja::fugu_kill_reward(current_run.kill_count, current_chapter(), current_run.gold);
    ++current_run.kill_count;
    current_run.gold += r.gold;
    std::vector<std::pair<int32_t, int32_t>> drop;
    if (r.item_id > 0 && r.item_count > 0) {
        add_run_item(r.item_id, r.item_count);
        drop.push_back({r.item_id, r.item_count});
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"Gold\":" << r.gold
      << ",\"Items\":" << serialize_items_array(drop)
      << ",\"InstanceId\":" << instance_id << "}";
    last_error = saved_error;
    return complete_obj_task(kill_globefish_task, "G2C_KillGlobefishEnemy", o.str(), roots);
}

Obj end_activity_hook(int32_t stage, int64_t /*score*/, int32_t /*bud_count*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    kinja::ActivityState st;
    load_and_rollover(st);
    const int32_t aid = current_run.activity_id > 0 ? current_run.activity_id : kinja::kActivityIdEndlessBoss;
    int32_t times = 0, level = 1;
    if (!current_run.ended) {
        current_run.ended = true;
        // The original gave half the gold again for watching an ad. There are none here: it comes with the prize, and
        // hide_daily_ad_hook takes the button away.
        if (aid == kinja::kActivityIdDailyChallenge) current_run.gold += current_run.gold / 2;
        credit_run_rewards(current_run.gold, current_run.exp, current_run.gems, current_run.items, roots);
        if (aid == kinja::kActivityIdEndlessBoss) {
            ++st.boss_times;
            times = st.boss_times;
            level = st.boss_level;
        } else if (aid == kinja::kActivityIdDailyChallenge) {
            ++st.daily_times;
            if (stage > st.daily_stage) st.daily_stage = stage;
            times = st.daily_times;
            level = 1;
        }
        save_state(st);
        notify_activity_update(aid, times, level, roots);
        if (aid == kinja::kActivityIdDailyChallenge) sync_activity_manager(st, roots);
        if (current_run.kill_count > 0) challenges_rt::record_event();
        LOGI("EndActivity(%d) stage=%d kills=%d gold=%d gems=%d exp=%d items=%zu times=%d",
             aid, stage, current_run.kill_count, current_run.gold, current_run.gems,
             current_run.exp, current_run.items.size(), times);
    } else {
        times = (aid == kinja::kActivityIdEndlessBoss) ? st.boss_times : st.daily_times;
        level = (aid == kinja::kActivityIdEndlessBoss) ? st.boss_level : 1;
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"ActivityId\":" << aid
      << ",\"Gold\":" << current_run.gold
      << ",\"Diamond\":" << current_run.gems
      << ",\"Exp\":" << current_run.exp
      << ",\"Items\":" << serialize_items_array(current_run.items)
      << ",\"EquipsUid\":[],\"ChallengeTimes\":" << times
      << ",\"ActivityLevel\":" << level << "}";
    last_error = saved_error;
    return complete_obj_task(end_activity_task, "G2C_EndActivity", o.str(), roots);
}

Obj end_globefish_hook(int32_t /*stage*/, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    kinja::ActivityState st;
    load_and_rollover(st);
    if (!current_run.ended) {
        current_run.ended = true;
        credit_run_rewards(current_run.gold, 0, 0, current_run.items, roots);
        ++st.fugu_times;
        save_state(st);
        notify_activity_update(kinja::kActivityIdFugu, st.fugu_times, st.fugu_level, roots);
        if (current_run.kill_count > 0) challenges_rt::record_event();
        LOGI("EndGlobeFish kills=%d gold=%d items=%zu times=%d",
             current_run.kill_count, current_run.gold, current_run.items.size(), st.fugu_times);
    }
    std::ostringstream o;
    o << "{\"Error\":0,\"GlobefishId\":" << kinja::kActivityIdFugu
      << ",\"Gold\":" << current_run.gold
      << ",\"Items\":" << serialize_items_array(current_run.items)
      << ",\"ChallengeTimes\":" << st.fugu_times
      << ",\"GlobefishLevel\":" << st.fugu_level
      << ",\"KillEnemyCount\":" << current_run.kill_count << "}";
    last_error = saved_error;
    return complete_obj_task(end_globefish_task, "G2C_EndGlobefish", o.str(), roots);
}

Obj update_activity_monster_count_hook(int32_t /*enemy_count*/, Method) {
    Roots roots;
    return complete_bool_task(update_monster_count_task, true, roots);
}

Obj refresh_activity_skill_hook(uint8_t ad, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    // Offline mode removes the ad-refresh button; only purple-gem refresh (80 gems) is allowed.
    bool ok = false;
    if (!ad) ok = grant_local_currency_reward(0, 0, roots, -80);
    last_error = saved_error;
    return complete_bool_task(refresh_skill_task, ok, roots);
}

Obj activity_add_buff_hook(Obj /*buffs*/, Method) {
    Roots roots;
    return complete_bool_task(add_buff_task, true, roots);
}

Obj activity_extra_time_hook(Method) {
    Roots roots;
    return complete_bool_task(extra_time_task, true, roots);
}

Obj select_hard_hook(int32_t activity_id, int32_t hard_num, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    bool ok = false;
    if (activity_id == kinja::kActivityIdDailyChallenge && hard_num >= 1 && hard_num <= 3) {
        kinja::ActivityState st;
        load_and_rollover(st);
        if (st.daily_times == 0 && st.daily_stage == 0) {
            st.daily_select_hard = hard_num;
            if (save_state(st)) {
                sync_activity_manager(st, roots);
                ok = true;
                LOGI("DailyChallenge SelectHard=%d saved", hard_num);
            }
        }
    }
    last_error = saved_error;
    return complete_bool_task(select_hard_task, ok, roots);
}

Obj gain_reward_hook(int32_t activity_id, int32_t cur_box, Method) {
    Roots roots;
    const std::string saved_error = last_error;
    bool ok = false;
    if (activity_id == kinja::kActivityIdDailyChallenge) {
        kinja::ActivityState st;
        load_and_rollover(st);
        if (kinja::can_claim_daily_box(st, cur_box)) {
            const int32_t gems = kinja::daily_challenge_box_gems(st.daily_select_hard, cur_box);
            st.daily_chest_status[static_cast<size_t>(cur_box)] = 1;
            if (grant_local_currency_reward(0, 0, roots, gems) && save_state(st)) {
                sync_activity_manager(st, roots);
                ok = true;
                LOGI("DailyChallenge GainReward box=%d diff=%d gems=%d", cur_box, st.daily_select_hard, gems);
            }
        }
    }
    last_error = saved_error;
    return complete_bool_task(gain_reward_task, ok, roots);
}

Obj get_activity_extra_reward_hook(Method) {  // already paid by EndActivity
    Roots roots;
    return complete_bool_task(extra_reward_task, true, roots);
}

// ---- UI Hooks (Fugu Buff Modal & Daily Events Visibility) ------------------------

using Activity1RefreshSkillOriginal = void (*)(Obj, Method);
Activity1RefreshSkillOriginal original_activity1_refresh_skill = nullptr;

inline Obj ui_base_get_go(Obj ui_base, const char* name, Roots& roots) {
    if (!ui_base || !name || !api.string_new) return nullptr;
    Klass ui_cls = find_class("", "UIBase");
    Method get_go = ui_cls ? find_method(ui_cls, "GetGameObject", {"System.String"}, true) : nullptr;
    if (!get_go) return nullptr;
    Obj s = roots.retain(api.string_new(name));
    if (!s) return nullptr;
    void* args[] = {s};
    Obj go = nullptr;
    if (!invoke(get_go, ui_base, args, std::string("UIBase.GetGameObject ") + name, &go) || !go)
        return nullptr;
    return roots.retain(go);
}

inline void set_go_active(Obj go, bool active) {
    if (!go) return;
    Klass go_cls = api.object_get_class(go);
    Method set_act = go_cls ? find_method(go_cls, "SetActive", {"System.Boolean"}) : nullptr;
    if (!set_act) return;
    uint8_t flag = active ? 1 : 0;
    void* args[] = {&flag};
    invoke(set_act, go, args, "GameObject.SetActive");
}

// Puts a button in the middle of its row.
inline void centre_go(Obj go, Roots& roots) {
    if (go) {
        Klass go_cls = api.object_get_class(go);
        Method get_tr = go_cls ? find_method(go_cls, "get_transform", {}) : nullptr;
        Obj tr = nullptr;
        if (get_tr && invoke(get_tr, go, nullptr, "UI button get_transform", &tr) && tr) {
            roots.retain(tr);
            Klass tr_cls = api.object_get_class(tr);
            Method get_lp = tr_cls ? find_method(tr_cls, "get_localPosition", {}) : nullptr;
            Method set_lp = tr_cls ? find_method(tr_cls, "set_localPosition", {"UnityEngine.Vector3"}) : nullptr;
            Obj boxed = nullptr;
            if (get_lp && set_lp &&
                invoke(get_lp, tr, nullptr, "UI button get_localPosition", &boxed) && boxed) {
                roots.retain(boxed);
                if (auto* pos = static_cast<UnityVector3*>(api.object_unbox(boxed))) {
                    UnityVector3 centered{0.0f, pos->y, pos->z};
                    void* args[] = {&centered};
                    invoke(set_lp, tr, args, "UI button set_localPosition center");
                }
            }
        }
    }
}

// UIFightFailDaily.UpdatePage (0x27ac114), the result of the Daily Challenge: its second button offered the prize again
// for an ad. The bonus is already in the prize (EndActivity), so only "claim" stays, in the middle.
using FightFailDailyUpdateOriginal = void (*)(Obj, Obj, Obj, Method);
FightFailDailyUpdateOriginal original_fight_fail_daily_update = nullptr;
void hide_daily_ad_hook(Obj self, Obj response, Obj cfg, Method method) {
    if (original_fight_fail_daily_update) original_fight_fail_daily_update(self, response, cfg, method);
    const std::string saved_error = last_error;
    Roots roots;
    // The group with the prize holds the list, the claim button and the whole ad offer: button, panel, text and doubled items.
    int hidden = 0;
    if (Obj group = ui_base_get_go(self, "existRewardGroup", roots)) {
        backup_ui::Ui ui;
        Obj parent = ui.trans(group);
        int32_t children = 0;
        if (Obj boxed = parent ? ui.call(find_method(ui.transform, "get_childCount", {}), parent, nullptr, "Daily result children") : nullptr)
            children = *static_cast<int32_t*>(api.object_unbox(boxed));
        for (int32_t i = 0; i < children; ++i) {
            void* args[] = {&i};
            Obj child = ui.call(find_method(ui.transform, "GetChild", {"System.Int32"}), parent, args, "Daily result child");
            Obj go = child ? ui.go(child) : nullptr;
            Obj label = go ? ui.call(find_method(find_class("UnityEngine", "Object"), "get_name", {}), go, nullptr, "Daily result child name") : nullptr;
            const std::string name = challenges_rt::managed_utf8(label);
            if (name.empty() || name == "btnBreak" || name == "itemList") continue;
            set_go_active(go, false);
            ++hidden;
        }
        if (hidden) centre_go(ui_base_get_go(self, "btnBreak", roots), roots);
    }
    LOGI("Daily Challenge result: %d parts of the ad offer hidden", hidden);
    last_error = saved_error;
}

// UIActivity1FightPanel.RefreshSkill (0x1165714): hide the blue Ad Refresh button and
// center the purple Gem x80 Refresh button horizontally.
void ui_activity1_refresh_skill_hook(Obj self, Method method) {
    if (original_activity1_refresh_skill) original_activity1_refresh_skill(self, method);
    const std::string saved_error = last_error;
    Roots roots;
    Obj btn_ad = ui_base_get_go(self, "btnAdRefreshBuff", roots);
    if (btn_ad) set_go_active(btn_ad, false);
    centre_go(ui_base_get_go(self, "btnDiamondRefreshBuff", roots), roots);
    last_error = saved_error;
}

using EndlessBossShowResultOriginal = void (*)(Obj, Obj, Method);
EndlessBossShowResultOriginal original_endless_boss_show_result = nullptr;

// Hands the kill responses of this run to EndlessBossActivity.KillEnemyResp again.
// Offline the response is delivered inside SetInstanceData, before EndlessBossActivity.Update
// adds the dead boss to KillBossList, so the original match by InstanceId finds nothing.
// Display only: the rewards themselves are credited by end_activity_hook.
inline void replay_endless_boss_kills(Obj result_ui, Roots& roots) {
    if (!result_ui || current_run.activity_id != kinja::kActivityIdEndlessBoss ||
        current_run.boss_kill_payloads.empty()) return;
    Klass ui_cls = find_class("", "UIEndlessBossFightResult");
    Klass act_cls = find_class("", "EndlessBossActivity");
    Klass msg_cls = find_class("ET", "G2C_KillActivityEnemy");
    Klass jc = find_class("Newtonsoft.Json", "JsonConvert");
    Field act_field = ui_cls ? api.class_get_field_from_name(ui_cls, "_activity") : nullptr;
    Method on_kill = act_cls ? find_method(act_cls, "KillEnemyResp", {"ET.G2C_KillActivityEnemy"}) : nullptr;
    Method deser = jc ? find_method(jc, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Obj activity = nullptr;
    if (act_field) api.field_get_value(result_ui, act_field, &activity);
    if (!activity || !on_kill || !msg_cls || !deser) {
        LOGE("EndlessBoss result replay unavailable: %s", last_error.c_str());
        return;
    }
    roots.retain(activity);
    size_t replayed = 0;
    for (const std::string& payload : current_run.boss_kill_payloads) {
        Obj resp = deserialize_local_payload(deser, msg_cls, payload, roots);
        if (!resp) continue;
        void* args[] = {resp};
        if (invoke(on_kill, activity, args, "EndlessBossActivity.KillEnemyResp replay")) ++replayed;
    }
    LOGI("EndlessBoss result: replayed %zu/%zu kill responses", replayed,
         current_run.boss_kill_payloads.size());
}

// UIEndlessBossFightResult.ShowResult (0x1250e80): the original drops every defeated boss
// whose Resp is null, which hid all the chests offline.
void endless_boss_show_result_hook(Obj self, Obj resp, Method method) {
    {
        const std::string saved_error = last_error;
        Roots roots;
        roots.retain(self);
        roots.retain(resp);
        replay_endless_boss_kills(self, roots);
        last_error = saved_error;
    }
    if (original_endless_boss_show_result) original_endless_boss_show_result(self, resp, method);
}

inline void install_hooks(uintptr_t base) {
    Klass fh = find_class("ET", "FightHelper");
    Klass ah = find_class("ET", "ActivityHelper");
    auto hook_et = [&](Klass cls, LocalTaskApi& task, const char* name,
                       const std::vector<std::string>& params, const char* response_name,
                       uintptr_t rva, const std::array<uint8_t, 16>& pro, uintptr_t fn) {
        if (!cls) return;
        if (!configure_task(task, cls, name, params, response_name)) {
            LOGE("Activity task config failed for %s: %s", name, last_error.c_str());
            return;
        }
        if (!patch_entry(base, rva, pro, name, fn)) {
            LOGE("Activity hook patch failed for %s: %s", name, last_error.c_str());
        }
    };

    hook_et(fh, enter_activity_task, "EnterActivity", {"System.Int32", "System.Int32"}, nullptr, 0x29c382c,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&enter_activity_hook));
    hook_et(fh, kill_activity_task, "KillActivityEnemy",
            {"System.Int32", "System.Int32", "System.Boolean", "System.Boolean"}, "G2C_KillActivityEnemy", 0x29c4bec,
            {0xff,0xc3,0x01,0xd1, 0xf7,0x1b,0x00,0xf9, 0xf6,0x57,0x04,0xa9, 0xf4,0x4f,0x05,0xa9},
            reinterpret_cast<uintptr_t>(&kill_activity_enemy_hook));
    hook_et(fh, end_activity_task, "EndActivity", {"System.Int32", "System.Int64", "System.Int32"}, "G2C_EndActivity", 0x29c4080,
            {0xff,0x83,0x01,0xd1, 0xf6,0x57,0x03,0xa9, 0xf4,0x4f,0x04,0xa9, 0xfd,0x7b,0x05,0xa9},
            reinterpret_cast<uintptr_t>(&end_activity_hook));
    hook_et(fh, update_monster_count_task, "UpdateActivityMonsterCount", {"System.Int32"}, nullptr, 0x29c3e50,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&update_activity_monster_count_hook));
    hook_et(fh, refresh_skill_task, "RefreshActivitySkill", {"System.Boolean"}, nullptr, 0x29c49c4,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&refresh_activity_skill_hook));
    hook_et(fh, enter_globefish_task, "EnterGlobeFish", {"System.Int32", "System.Int32"}, nullptr, 0x29c3a24,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&enter_globefish_hook));
    hook_et(fh, kill_globefish_task, "KillGlobeFishEnemy",
            {"System.Int32", "System.Int32", "System.Boolean", "System.Boolean"}, "G2C_KillGlobefishEnemy", 0x29c4d1c,
            {0xff,0x83,0x01,0xd1, 0xf7,0x13,0x00,0xf9, 0xf6,0x57,0x03,0xa9, 0xf4,0x4f,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&kill_globefish_enemy_hook));
    hook_et(fh, end_globefish_task, "EndGlobeFish", {"System.Int32"}, "G2C_EndGlobefish", 0x29c42a4,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&end_globefish_hook));
    hook_et(fh, add_buff_task, "ActivityAddBuff", {"System.Collections.Generic.List<System.Int32>"}, nullptr, 0x29c53c0,
            {0xff,0x43,0x01,0xd1, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9, 0xfd,0x03,0x01,0x91},
            reinterpret_cast<uintptr_t>(&activity_add_buff_hook));
    hook_et(fh, extra_time_task, "ActivityExtraTime", {}, nullptr, 0x29c55b8,
            {0xff,0x03,0x01,0xd1, 0xf3,0x13,0x00,0xf9, 0xfd,0x7b,0x03,0xa9, 0xfd,0xc3,0x00,0x91},
            reinterpret_cast<uintptr_t>(&activity_extra_time_hook));
    hook_et(ah, select_hard_task, "SelectHard", {"System.Int32", "System.Int32"}, nullptr, 0x2a5e938,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&select_hard_hook));
    hook_et(ah, gain_reward_task, "GainReward", {"System.Int32", "System.Int32"}, nullptr, 0x2a5ea3c,
            {0xff,0x43,0x01,0xd1, 0xf5,0x13,0x00,0xf9, 0xf4,0x4f,0x03,0xa9, 0xfd,0x7b,0x04,0xa9},
            reinterpret_cast<uintptr_t>(&gain_reward_hook));
    hook_et(ah, extra_reward_task, "GetActivityExtraReward", {}, nullptr, 0x2a5eb40,
            {0xff,0x03,0x01,0xd1, 0xf3,0x13,0x00,0xf9, 0xfd,0x7b,0x03,0xa9, 0xfd,0xc3,0x00,0x91},
            reinterpret_cast<uintptr_t>(&get_activity_extra_reward_hook));

    const std::array<uint8_t, 16> act1_refresh_skill = {
        0xff,0xc3,0x01,0xd1, 0xfc,0x6f,0x01,0xa9, 0xfa,0x67,0x02,0xa9, 0xf8,0x5f,0x03,0xa9
    };
    if (void* tr = make_entry_trampoline(base, 0x1165714, act1_refresh_skill)) {
        original_activity1_refresh_skill = reinterpret_cast<Activity1RefreshSkillOriginal>(tr);
        if (!patch_entry(base, 0x1165714, act1_refresh_skill, "UIActivity1FightPanel.RefreshSkill",
                         reinterpret_cast<uintptr_t>(&ui_activity1_refresh_skill_hook))) {
            original_activity1_refresh_skill = nullptr;
            LOGE("Could not install UIActivity1FightPanel.RefreshSkill hook: %s", last_error.c_str());
        }
    } else LOGE("Could not allocate UIActivity1FightPanel.RefreshSkill trampoline");

    const std::array<uint8_t, 16> fail_daily_update = {
        0xff,0xc3,0x01,0xd1, 0xfc,0x6f,0x01,0xa9, 0xfa,0x67,0x02,0xa9, 0xf8,0x5f,0x03,0xa9
    };
    if (void* tr = make_entry_trampoline(base, 0x27ac114, fail_daily_update)) {
        original_fight_fail_daily_update = reinterpret_cast<FightFailDailyUpdateOriginal>(tr);
        if (!patch_entry(base, 0x27ac114, fail_daily_update, "UIFightFailDaily.UpdatePage",
                         reinterpret_cast<uintptr_t>(&hide_daily_ad_hook))) {
            original_fight_fail_daily_update = nullptr;
            LOGE("Could not install UIFightFailDaily.UpdatePage hook: %s", last_error.c_str());
        }
    } else LOGE("Could not allocate UIFightFailDaily.UpdatePage trampoline");

    const std::array<uint8_t, 16> boss_show_result = {
        0xff,0x43,0x02,0xd1, 0xe9,0x23,0x02,0x6d, 0xfc,0x6f,0x03,0xa9, 0xfa,0x67,0x04,0xa9
    };
    if (void* tr = make_entry_trampoline(base, 0x1250e80, boss_show_result)) {
        original_endless_boss_show_result = reinterpret_cast<EndlessBossShowResultOriginal>(tr);
        if (!patch_entry(base, 0x1250e80, boss_show_result, "UIEndlessBossFightResult.ShowResult",
                         reinterpret_cast<uintptr_t>(&endless_boss_show_result_hook))) {
            original_endless_boss_show_result = nullptr;
            LOGE("Could not install UIEndlessBossFightResult.ShowResult hook: %s", last_error.c_str());
        }
    } else LOGE("Could not allocate UIEndlessBossFightResult.ShowResult trampoline");
}

}  // namespace activity_rt
