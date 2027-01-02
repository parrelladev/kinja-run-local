#pragma once
// The original profile screens offline: UIPersonalPanel, UIRoleHeadPortraitPanel and UIRoleName. The Home opens the
// first one from the portrait when function 209 is open (set_local_opening_functions). Here are the four answers of
// the server and what the login used to bring. Saved in seed_player.json: PlayerName, RenameCount, Icon, IconFrame.
// The rows and pictures of the characters join the game in extra_heroes_runtime.h. Rules in player_profile.h.
// Included after extra_heroes_runtime.h. Unity thread only. Report: docs/testing/PLAYER_PROFILE.md.

namespace player_profile {

LocalTaskApi list_task, change_task, remove_task, name_task;
using SelfOriginal = void (*)(Obj, Method);
using UpdateNameOriginal = void (*)(Obj, bool, Method);
SelfOriginal original_personal_awake = nullptr, original_personal_refresh = nullptr;
UpdateNameOriginal original_update_name = nullptr;

inline std::string save_path() { return files_dir + "/offline_save/seed_player.json"; }

inline void chosen(const std::string& player, int32_t& portrait, int32_t& frame) {
    int64_t icon = 0, icon_frame = 0;
    json_read_int(player, "Icon", icon);
    json_read_int(player, "IconFrame", icon_frame);
    portrait = kinja::portrait_or_default(icon, extra_heroes::data_ready);
    frame = kinja::frame_or_default(icon_frame);
}

inline Obj icons_reply(Klass model, Method json, Roots& roots) {
    int32_t portrait = 0, frame = 0;
    chosen(load_seed("seed_player.json"), portrait, frame);
    return deserialize_local_payload(json, model, kinja::player_icons_json(portrait, frame, extra_heroes::data_ready), roots);
}

inline bool set_int_field(Obj self, const char* name, int32_t value) {
    Field field = self ? api.class_get_field_from_name(api.object_get_class(self), name) : nullptr;
    if (!field) return fail(std::string("Missing field ") + name);
    api.field_set_value(self, field, &value);
    return true;
}

// The profile opens the name screen by itself, in a mode that cannot be closed, while this count is 0.
inline bool name_was_chosen(Obj pdm) {
    int32_t once = 1;
    void* args[] = {&once};
    Klass k = pdm ? api.object_get_class(pdm) : nullptr;
    Method set = k ? find_method(k, "set_RenameCount", {"System.Int32"}) : nullptr;
    return set && invoke(set, pdm, args, "PlayerDataManager.set_RenameCount local profile");
}

// The screen draws every frame of the table, with a padlock on the ones that are not in the list. Nobody can get
// those two here (player_profile.h), so they leave the screen.
inline bool drop_missing_frames(Obj manager, Roots& roots) {
    Obj list = extra_heroes::field_object(manager, "PortraitFrameCfgs", roots);
    Method get = list ? extra_heroes::method_named(list, "get_Item", 1) : nullptr, remove = list ? extra_heroes::method_named(list, "RemoveAt", 1) : nullptr;
    if (!get || !remove) return false;
    for (int32_t i = extra_heroes::count_of(list, roots) - 1; i >= 0; --i) {
        void* args[] = {&i};
        Obj row = extra_heroes::call(roots, get, list, args, "Profile frame row");
        Field field = row ? api.class_get_field_from_name(api.object_get_class(row), "IconId") : nullptr;
        int32_t id = 0;
        if (!field) return fail("Profile frame row without IconId");
        api.field_get_value(row, field, &id);
        if (!kinja::frame_exists(id) && !invoke(remove, list, args, "Profile frame removed")) return false;
    }
    return true;
}

// What ET.G2C_PlayerIconDataHandler does with the login message. Never blocks the login.
inline void begin_session(Obj pdm, Roots& roots) {
    const std::string saved = last_error;
    Klass manager_class = find_class("", "PlayerHeadManager"), model = find_class("ET", "G2C_PlayerIcon");
    Klass json_class = find_class("Newtonsoft.Json", "JsonConvert");
    Method json = json_class ? find_method(json_class, "DeserializeObject", {"System.String", "System.Type"}) : nullptr;
    Obj manager = manager_class ? singleton(manager_class, roots) : nullptr;
    Obj reply = manager && model && json ? icons_reply(model, json, roots) : nullptr;
    Obj list = reply ? extra_heroes::field_object(reply, "playerIcons", roots) : nullptr;
    // Lists built before our rows joined the table are completed: the method skips what is already there.
    Method fill = manager ? find_method(manager_class, "InitPortraitData", {}) : nullptr;
    Method init = manager ? extra_heroes::method_named(manager, "InitPlayerPortraitData", 1) : nullptr;
    // The portrait screen draws nothing while this list is empty.
    Field at_start = manager ? api.class_get_field_from_name(manager_class, "PlayerIconAppStart") : nullptr;
    void* args[] = {list};
    int32_t portrait = 0, frame = 0;
    chosen(load_seed("seed_player.json"), portrait, frame);
    const bool ok = list && at_start && fill && init && invoke(fill, manager, nullptr, "PlayerHeadManager.InitPortraitData") && drop_missing_frames(manager, roots) &&
        invoke(init, manager, args, "PlayerHeadManager.InitPlayerPortraitData") &&
        set_int_field(manager, "CurHeadId", portrait) && set_int_field(manager, "CurHeadFrameId", frame) && name_was_chosen(pdm);
    if (ok) api.field_set_value(manager, at_start, list);  // the object itself: a reference field
    if (ok) LOGI("Player profile ready: portrait=%d frame=%d list=%d", portrait, frame,
                 extra_heroes::count_of(extra_heroes::field_object(manager, "PortraitCfgs", roots), roots));
    else LOGE("Player profile not ready: %s", last_error.c_str());
    last_error = saved;
}

inline Obj answer(const LocalTaskApi& task, const std::string& json, Roots& roots) {
    Obj reply = deserialize_local_payload(task.json_method, task.response_class, json, roots);
    return reply ? complete_local_task(task, reply, false, roots) : nullptr;
}

inline bool save_choice(const char* key, int32_t id) {
    std::string player = load_seed("seed_player.json");
    return !player.empty() && json_set_int(player, key, id) && write_file(save_path(), player) &&
        (load_seed("seed_player.json") == player || fail("Profile save differs after writing"));
}

Obj list_hook(Method) {
    Roots roots;
    Obj reply = icons_reply(list_task.response_class, list_task.json_method, roots);
    return reply ? complete_local_task(list_task, reply, false, roots) : nullptr;
}

Obj change_hook(int32_t id, int32_t type, Method) {
    Roots roots;
    const bool known = type == 1 ? kinja::portrait_exists(id, extra_heroes::data_ready) : type == 2 && kinja::frame_exists(id);
    const bool ok = known && save_choice(type == 1 ? "Icon" : "IconFrame", id);
    if (ok) LOGI("Profile %s saved: %d", type == 1 ? "portrait" : "frame", id);
    else LOGE("Profile choice refused: id=%d type=%d", id, type);
    return answer(change_task, ok ? "{\"Error\":0}" : "{\"Error\":1}", roots);
}

Obj remove_hook(Method) {
    Roots roots;
    const bool ok = save_choice("IconFrame", 200);
    if (ok) LOGI("Profile frame removed");
    return answer(remove_task, ok ? "{\"Error\":0}" : "{\"Error\":1}", roots);
}

inline bool rename_player(Obj text, Obj screen, Roots& roots) {
    Klass player_class = find_class("", "PlayerDataManager"), ui_class = find_class("", "UIManager"), activity = find_class("", "ActivityManager");
    // The button raised the "waiting for the server" flag; the original reply lowers it first of all.
    Obj waiting = activity ? singleton(activity, roots) : nullptr;
    if (waiting) invoke(find_method(activity, "FreeServerBusyFlag", {}), waiting, nullptr, "ActivityManager.FreeServerBusyFlag");
    std::string name = challenges_rt::managed_utf8(text);
    const size_t first = name.find_first_not_of(' ');
    name = first == std::string::npos ? "" : name.substr(first, name.find_last_not_of(' ') - first + 1);
    if (!kinja::valid_player_name(name)) return fail("Profile name refused");
    Obj pdm = player_class ? singleton(player_class, roots) : nullptr, ui = ui_class ? singleton(ui_class, roots) : nullptr;
    Method set_name = player_class ? find_method(player_class, "set_PlayerName", {"System.String"}) : nullptr;
    Method close = ui_class ? find_method(ui_class, "Close", {"UIBase", "System.Boolean"}) : nullptr;
    Obj value = roots.retain(api.string_new(name.c_str()));
    std::string player = load_seed("seed_player.json");
    int64_t count = 0;
    if (!pdm || !ui || !set_name || !close || !value || !screen || !json_read_int(player, "RenameCount", count) ||
        !kinja::set_player_name(player, name) || !json_set_int(player, "RenameCount", std::min<int64_t>(count + 1, 1000000)) ||
        !write_file(save_path(), player)) return fail("Profile name not saved: " + last_error);
    void* name_args[] = {value};
    if (!invoke(set_name, pdm, name_args, "PlayerDataManager.set_PlayerName")) return false;
    uint8_t upper = 0;
    void* close_args[] = {screen, &upper};
    invoke(close, ui, close_args, "UIManager.Close UIRoleName");
    challenges_rt::trigger_game_event("OnPlayerNameUpdate", roots);
    LOGI("Profile name saved (%zu bytes)", name.size());
    return true;
}

Obj name_hook(Obj text, Obj screen, Method) {
    Roots roots;
    if (text) roots.retain(text);
    if (screen) roots.retain(screen);
    const std::string saved = last_error;
    const bool ok = rename_player(text, screen, roots);
    if (!ok) LOGE("Name not changed: %s", last_error.c_str());
    last_error = saved;
    return complete_local_task(name_task, nullptr, ok, roots);
}

// Always the screen that can be closed, with the free button and no price.
void update_name_hook(Obj self, bool, Method method) {
    original_update_name(self, false, method);
    if (!self) return;
    const std::string saved = last_error;
    backup_ui::Ui ui;
    ui.keep(self);
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), self, nullptr, "Name screen");
    Obj free_button = root ? ui.find(root, "Content/Obj/btnFree") : nullptr, paid = root ? ui.find(root, "Content/Obj/btnChangeName") : nullptr;
    Method check = extra_heroes::method_named(self, "NameCheck", 0);
    if (!free_button || !paid || !set_int_field(self, "_costDiamond", 0) || !ui.active(ui.go(free_button), true) ||
        !ui.active(ui.go(paid), false) || !ui.run(check, self, nullptr, "UIRoleName.NameCheck free"))
        LOGE("Name screen kept its price: %s", last_error.c_str());
    last_error = saved;
}

// Badges came from the server.
void personal_awake_hook(Obj self, Method method) {
    original_personal_awake(self, method);
    if (!self) return;
    const std::string saved = last_error;
    backup_ui::Ui ui;
    ui.keep(self);
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), self, nullptr, "Profile screen");
    Obj badges = root ? ui.find(root, "Content/Obj/itemList/Badge") : nullptr;
    Obj hero = root ? ui.find(root, "Content/Obj/itemList/Hero") : nullptr;
    // The equipment goes up to where they were.
    if (!badges || !hero || !ui.active(ui.go(badges), false) ||
        !ui.position(ui.go(hero), 1, 15)) LOGE("Badges still on the profile: %s", last_error.c_str());
    last_error = saved;
}

// Without badge data the original stops at the first one, before it writes the name and the level: none to draw.
void personal_refresh_hook(Obj self, Method method) {
    if (self && !set_int_field(self, "_dataLength", 0)) LOGE("Profile badges not skipped: %s", last_error.c_str());
    // Tail call: a managed exception must not cross a frame of ours.
    __attribute__((musttail)) return original_personal_refresh(self, method);
}

template <typename Original>
inline void wrap(uintptr_t base, uintptr_t rva, const std::array<uint8_t,16>& entry, const char* name, Original hook, Original& original) {
    void* trampoline = make_entry_trampoline(base, rva, entry);
    if (trampoline) original = reinterpret_cast<Original>(trampoline);
    if (!trampoline || !patch_entry(base, rva, entry, name, reinterpret_cast<uintptr_t>(hook))) LOGE("%s not hooked: %s", name, last_error.c_str());
}

// Without any of these the profile only loses that action. No entry has PC-relative code.
inline void install(uintptr_t base) {
    Klass heads = find_class("ET", "PlayerHeadHelper"), info = find_class("ET", "PlayerInfoHelper");
    const std::array<uint8_t,16> short_entry = {0xff,0x03,0x01,0xd1,0xf3,0x13,0x00,0xf9,0xfd,0x7b,0x03,0xa9,0xfd,0xc3,0x00,0x91};
    const std::array<uint8_t,16> change_entry = {0xff,0x43,0x01,0xd1,0xf5,0x13,0x00,0xf9,0xf4,0x4f,0x03,0xa9,0xfd,0x7b,0x04,0xa9};
    const std::array<uint8_t,16> name_entry = {0xff,0x83,0x01,0xd1,0xf5,0x1b,0x00,0xf9,0xf4,0x4f,0x04,0xa9,0xfd,0x7b,0x05,0xa9};
    if (!heads || !configure_task(list_task, heads, "GetPlayerHeadData", {}, "G2C_PlayerIcon") ||
        !patch_entry(base, 0x279cfb0, short_entry, "PlayerHeadHelper.GetPlayerHeadData", reinterpret_cast<uintptr_t>(&list_hook)))
        LOGE("Local portrait list not installed: %s", last_error.c_str());
    if (!heads || !configure_task(change_task, heads, "ReqChangePlayerHead", {"System.Int32", "System.Int32"}, "G2C_ChangeIcon") ||
        !patch_entry(base, 0x279d098, change_entry, "PlayerHeadHelper.ReqChangePlayerHead", reinterpret_cast<uintptr_t>(&change_hook)))
        LOGE("Local portrait change not installed: %s", last_error.c_str());
    if (!heads || !configure_task(remove_task, heads, "ReqDischargePlayerHeadFrame", {}, "G2C_UnloadPlayerIconFrame") ||
        !patch_entry(base, 0x279d19c, short_entry, "PlayerHeadHelper.ReqDischargePlayerHeadFrame", reinterpret_cast<uintptr_t>(&remove_hook)))
        LOGE("Local frame removal not installed: %s", last_error.c_str());
    if (!info || !configure_task(name_task, info, "SetName", {"System.String", "UIRoleName"}, nullptr) ||
        !patch_entry(base, 0x279f534, name_entry, "PlayerInfoHelper.SetName", reinterpret_cast<uintptr_t>(&name_hook)))
        LOGE("Local name change not installed: %s", last_error.c_str());
    wrap<UpdateNameOriginal>(base, 0x14644c0, {0xff,0x03,0x01,0xd1,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9,0xfd,0x7b,0x03,0xa9},
                             "UIRoleName.UpdatePage", &update_name_hook, original_update_name);
    wrap<SelfOriginal>(base, 0x154abcc, {0xf9,0x0f,0x1b,0xf8,0xf8,0x5f,0x01,0xa9,0xf6,0x57,0x02,0xa9,0xf4,0x4f,0x03,0xa9},
                       "UIPersonalPanel.DoAwake", &personal_awake_hook, original_personal_awake);
    wrap<SelfOriginal>(base, 0x154bcc0, {0xff,0xc3,0x04,0xd1,0xfc,0x6f,0x0d,0xa9,0xfa,0x67,0x0e,0xa9,0xf8,0x5f,0x0f,0xa9},
                       "UIPersonalPanel.RefreshPanel", &personal_refresh_hook, original_personal_refresh);
}

}  // namespace player_profile
