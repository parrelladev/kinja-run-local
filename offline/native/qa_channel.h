#pragma once
// Test channel: lets tools/qa/kinja_qa.py drive a test copy of the game without blind taps.
// Compiled only with KINJA_OFFLINE_QA_CHANNEL (build-native.ps1 -QaChannel) and refused by build.ps1 and
// by start() outside a *.offline.qa.* package. A normal build has none of this code.
// - Transport: abstract Unix socket, reached with `adb forward`. Only adb (shell/root) may connect.
// - The socket thread only moves text. Every game call runs on the Unity thread, from UIBase.Update.
// Request: fields split by tabs, one line. Answer: one line of JSON. Manual: docs/development/QA_CHANNEL.md.
// Included inside the bridge namespace: its system headers are at the top of offline_bridge.cpp.

namespace qa_channel {

constexpr char kSocketName[] = "kinja-qa-channel";
std::mutex lock;
std::condition_variable answered;
std::vector<std::string> request;    // guarded by lock
std::string answer;                  // guarded by lock
std::atomic<bool> waiting{false};    // a request is there for the Unity thread

struct Vec3 { float x, y, z; };
using kinja::json_escape;

struct Game : backup_ui::Ui {
    Klass object = find_class("UnityEngine", "Object"), array = find_class("System", "Array");
    Klass base = find_class("", "UIBase"), camera = find_class("", "UICamera");

    std::string name(Obj o) {
        Obj text = call(find_method(object, "get_name", {}), o, nullptr, "QA name");
        return challenges_rt::managed_utf8(text);
    }
    template <typename T> bool value(Method m, Obj self, void** args, T& out) {
        Obj boxed = call(m, self, args, "QA value");
        void* raw = boxed ? api.object_unbox(boxed) : nullptr;
        if (raw) std::memcpy(&out, raw, sizeof(T));
        return raw != nullptr;
    }
    bool shown(Obj go_) { uint8_t b = 0; return go_ && value(find_method(game, "get_activeInHierarchy", {}), go_, nullptr, b) && b; }
    // Active components of class k under the object, in the order of the tree.
    std::vector<Obj> all(Obj root, Klass k) {
        std::vector<Obj> out;
        Obj type = k ? keep(api.type_get_object(api.class_get_type(k))) : nullptr;
        if (!root || !type) return out;
        uint8_t no = 0, yes = 1;
        void* args[] = {type, &no, &yes, &no, &no, nullptr};
        Obj list = call(find_method(game, "GetComponentsInternal", {"System.Type", "System.Boolean", "System.Boolean", "System.Boolean", "System.Boolean", "System.Object"}),
                        root, args, "QA components");
        int32_t n = 0;
        if (!list || !value(find_method(array, "get_Length", {}), list, nullptr, n)) return out;
        Method at = find_method(array, "GetValue", {"System.Int32"});
        for (int32_t i = 0; i < n; ++i) {
            void* index[] = {&i};
            if (Obj item = call(at, list, index, "QA component")) out.push_back(item);
        }
        return out;
    }
    Obj ui_root() {
        Klass k = find_class("", "UIManager");
        Obj manager = k ? singleton(k, roots) : nullptr;
        Field f = manager ? api.class_get_field_from_name(k, "UIRoot") : nullptr;
        Obj root = nullptr;
        if (f) api.field_get_value(manager, f, &root);
        return root ? go(keep(root)) : nullptr;
    }
    std::vector<std::pair<std::string, Obj>> screens() {
        std::vector<std::pair<std::string, Obj>> out;
        for (Obj ui : all(ui_root(), base)) out.emplace_back(api.class_get_name(api.object_get_class(ui)), go(ui));
        return out;
    }
    Obj screen(const std::string& wanted) {
        for (const auto& s : screens()) if (s.first == wanted) return s.second;
        return nullptr;
    }
    std::string path(Obj go_, Obj top) {
        std::string out = name(go_);
        Method parent = find_method(transform, "get_parent", {});
        Obj t = trans(go_), end = top ? trans(top) : nullptr;
        for (int depth = 0; depth < 40 && (t = call(parent, t, nullptr, "QA parent")) && t != end; ++depth) out = name(go(t)) + "/" + out;
        return out;
    }
    bool screen_point(Obj go_, Vec3& out) {
        int32_t layer = 0;
        value(find_method(game, "get_layer", {}), go_, nullptr, layer);
        void* layer_args[] = {&layer};
        Obj ui_camera = call(find_method(camera, "FindCameraForLayer", {"System.Int32"}), nullptr, layer_args, "QA camera");
        Obj cam = ui_camera ? call(find_method(camera, "get_cachedCamera", {}), ui_camera, nullptr, "QA camera view") : nullptr;
        if (!cam) return false;
        Vec3 world{};
        Obj w = comp(go_, widget);
        if (!(w && value(find_method(widget, "get_worldCenter", {}), w, nullptr, world)) &&
            !value(find_method(transform, "get_position", {}), trans(go_), nullptr, world)) return false;
        void* args[] = {&world};
        return value(find_method(find_class("UnityEngine", "Camera"), "WorldToScreenPoint", {"UnityEngine.Vector3"}), cam, args, out);
    }
    // What a finger on that point of the screen would touch.
    Obj touched(Vec3 at) {
        uint8_t hit = 0;
        void* args[] = {&at};
        Field f = api.class_get_field_from_name(camera, "mRayHitObject");
        Obj found = nullptr;
        if (f && value(find_method(camera, "Raycast", {"UnityEngine.Vector3"}), nullptr, args, hit) && hit) api.field_static_get_value(f, &found);
        return keep(found);
    }
    std::string labels(Obj root) {
        std::string out;
        Method get = find_method(label, "get_text", {});
        for (Obj l : all(root, label)) {
            const std::string text = challenges_rt::managed_utf8(call(get, l, nullptr, "QA text"));
            if (!text.empty()) out += (out.empty() ? "\"" : ",\"") + json_escape(text) + "\"";
        }
        return "[" + out + "]";
    }
};

// Name of the HTML page over the game ("" = none).
inline std::string overlay() {
    JNIEnv* env = nullptr;
    if (!backup_vm || backup_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) return "";
    jfieldID f = env->GetStaticFieldID(backup_activity, "activeOverlayMode", "Ljava/lang/String;");
    jstring text = f ? static_cast<jstring>(env->GetStaticObjectField(backup_activity, f)) : nullptr;
    if (env->ExceptionCheck()) env->ExceptionClear();
    const char* raw = text ? env->GetStringUTFChars(text, nullptr) : nullptr;
    const std::string out = raw ? raw : "";
    if (raw) env->ReleaseStringUTFChars(text, raw);
    if (text) env->DeleteLocalRef(text);
    return out;
}

inline std::string error(const std::string& why) { return "{\"ok\":false,\"error\":\"" + json_escape(why) + "\"}"; }

inline std::string state(Game& g) {
    std::string screens;
    bool fight = false;
    for (const auto& s : g.screens()) {
        screens += (screens.empty() ? "\"" : ",\"") + s.first + "\"";
        fight = fight || s.first == "UIFightPanel";
    }
    int32_t opening = 0, selected = 0, region = 0;
    Klass ui = find_class("", "UIManager"), data = find_class("", "SceneDataManager");
    if (ui) telemetry_invoke_int(singleton(ui, g.roots), "get_OpeningCount", opening);
    Method cfg = data ? find_method(data, "GetCurSelectRegionCfg", {}) : nullptr;
    if (cfg) telemetry_field_int(g.call(cfg, singleton(data, g.roots), nullptr, "QA region"), "id", region);
    std::string heroes, live;
    std::vector<LocalHeroRecord> saved;
    read_saved_heroes(load_seed("seed_heroes.json"), saved, selected);
    Klass hk = find_class("", "HeroManager");
    Obj manager = hk ? singleton(hk, g.roots) : nullptr;
    for (const auto& h : saved) {
        // Save and memory side by side: they must never differ.
        int32_t id = h.id, level = -1, star = -1;
        void* args[] = {&id};
        Obj info = manager ? g.call(find_method(hk, "GetHeroInfo", {"System.Int32"}), manager, args, "QA hero") : nullptr;
        telemetry_invoke_int(info, "get_Level", level);
        telemetry_invoke_int(info, "get_Star", star);
        heroes += (heroes.empty() ? "" : ",") + std::string("{\"id\":") + std::to_string(id) + ",\"level\":" + std::to_string(h.level) +
                  ",\"star\":" + std::to_string(h.star) + ",\"live_level\":" + std::to_string(level) + ",\"live_star\":" + std::to_string(star) + "}";
    }
    std::ostringstream out;
    out << "{\"ok\":true,\"screens\":[" << screens << "],\"opening\":" << opening << ",\"overlay\":\"" << json_escape(overlay())
        << "\",\"region\":" << region << ",\"hero\":" << selected << ",\"heroes\":[" << heroes << "],\"fight\":" << (fight ? "true" : "false");
    if (fight) {
        int32_t hp = 0, stage = 0, kills = 0;
        Klass fk = find_class("", "FightDataManager");
        Obj fd = fk ? singleton(fk, g.roots) : nullptr;
        telemetry_invoke_int(fd, "GetCurPlayerHp", hp);
        telemetry_invoke_int(fd, "get_CurrentRegion", stage);
        telemetry_field_int(fd, "KillEnemyCount", kills);
        out << ",\"hp\":" << hp << ",\"stage\":" << stage << ",\"kills\":" << kills;
    }
    out << "}";
    return out.str();
}

// "a/b" matches the end of the path of an object, whole names only.
inline bool ends_path(const std::string& path, const std::string& wanted) {
    return path.size() >= wanted.size() && path.compare(path.size() - wanted.size(), wanted.size(), wanted) == 0 &&
           (path.size() == wanted.size() || path[path.size() - wanted.size() - 1] == '/');
}

// Same message a finger sends, and only where a finger could: on an active button that nothing covers.
inline std::string click(Game& g, const std::string& screen, const std::string& wanted) {
    const std::string page = overlay();
    if (!page.empty()) return error("covered by the page " + page);
    Obj root = g.screen(screen);
    if (!root) return error("screen not open: " + screen);
    std::string why = "no active button " + wanted;
    for (Obj collider : g.all(root, find_class("UnityEngine", "Collider"))) {
        Obj button = g.go(collider);
        if (!ends_path(g.path(button, root), wanted)) continue;
        Vec3 at{};
        if (!g.screen_point(button, at)) { why = "no position for " + wanted; continue; }
        Obj hit = g.touched(at);
        if (hit != button) { why = wanted + " covered by " + (hit ? g.path(hit, nullptr) : std::string("nothing (outside the screen)")); continue; }
        void* args[] = {button, g.string("OnClick"), nullptr};
        if (!g.run(find_method(g.camera, "Notify", {"UnityEngine.GameObject", "System.String", "System.Object"}), nullptr, args, "QA click")) return error(last_error);
        return "{\"ok\":true,\"x\":" + std::to_string(static_cast<int>(at.x)) + ",\"y\":" + std::to_string(static_cast<int>(at.y)) + "}";
    }
    return error(why);
}

inline std::string buttons(Game& g, const std::string& screen) {
    Obj root = g.screen(screen);
    if (!root) return error("screen not open: " + screen);
    std::string out;
    for (Obj collider : g.all(root, find_class("UnityEngine", "Collider"))) {
        Obj button = g.go(collider);
        Vec3 at{};
        const bool free = g.screen_point(button, at) && g.touched(at) == button;
        out += (out.empty() ? "" : ",") + std::string("{\"path\":\"") + json_escape(g.path(button, root)) + "\",\"free\":" + (free ? "true" : "false") +
               ",\"text\":" + g.labels(button) + "}";
    }
    return "{\"ok\":true,\"buttons\":[" + out + "]}";
}

// Every icon in sight, and whether its atlas really has it: a sprite with a name and no drawing is a hole.
inline std::string sprites(Game& g, const std::string& screen) {
    Obj root = g.screen(screen);
    if (!root) return error("screen not open: " + screen);
    std::string out;
    Method get_name = find_method(g.sprite, "get_spriteName", {}), drawing = find_method(g.sprite, "GetAtlasSprite", {});
    for (Obj s : g.all(root, g.sprite)) {
        const std::string icon = challenges_rt::managed_utf8(g.call(get_name, s, nullptr, "QA sprite"));
        if (icon.empty()) continue;
        const bool drawn = g.call(drawing, s, nullptr, "QA sprite drawing") != nullptr;
        out += (out.empty() ? "" : ",") + std::string("{\"path\":\"") + json_escape(g.path(g.go(s), root)) + "\",\"sprite\":\"" + json_escape(icon) +
               "\",\"drawn\":" + (drawn ? "true" : "false") + "}";
    }
    return "{\"ok\":true,\"sprites\":[" + out + "]}";
}

// Replaces a save file and ends the process at once, so that the running game cannot write over it.
inline std::string put_save(const std::string& file, const std::string& json) {
    static const char* const allowed[] = {"seed_heroes.json", "seed_items.json", "seed_player.json", "seed_regions.json", "seed_equipment.json", "secret_state.json",
                                          "challenges_state.json", "hero_shards.json", "hangup_local_state.json",
                                          "seed_talents.json", "activity_state.json", "pacts_state.json", "primordial_state.json"};
    if (std::none_of(std::begin(allowed), std::end(allowed), [&](const char* a) { return file == a; })) return error("file not allowed: " + file);
    if (json.empty() || json[0] != '{') return error("not a JSON object");
    return write_file(files_dir + "/offline_save/" + file, json) ? "{\"ok\":true}" : error(last_error);
}

// test_arena.h, included later.
std::string (*arena)(const std::vector<std::string>&) = nullptr;
void (*arena_tick)() = nullptr;
// test_camera.h, included later.
std::string (*camera)(const std::vector<std::string>&) = nullptr;
void (*camera_tick)() = nullptr;
void (*probe_tick)() = nullptr;  // test_probe.h
std::string (*probe)(const std::vector<std::string>&) = nullptr;
void (*steer_tick)() = nullptr;  // test_steer.h
std::string (*steer)(const std::vector<std::string>&) = nullptr;

inline bool holds(Game& g, const std::vector<std::string>& r) {  // wait <milliseconds> <condition> [arguments]
    const std::string& what = r[2];
    if (what == "page") return overlay() == (r.size() > 3 ? r[3] : "");
    if (r.size() < 4) return false;
    Obj root = g.screen(r[3]);
    if (what == "open" || what == "closed") {
        int32_t opening = 0;
        Klass ui = find_class("", "UIManager");
        if (ui) telemetry_invoke_int(singleton(ui, g.roots), "get_OpeningCount", opening);
        return (root != nullptr) == (what == "open") && opening == 0;
    }
    if (what == "text" && root && r.size() > 4) return g.labels(root).find(json_escape(r[4])) != std::string::npos;
    return false;
}

[[gnu::noinline]] inline void serve() {
    static bool busy = false;
    static int64_t started = 0, next_try = 0;
    const int64_t now = telemetry_now_ms();
    if (busy || now < next_try) return;
    std::vector<std::string> r;
    { std::lock_guard<std::mutex> guard(lock); r = request; }
    if (r.empty()) return;
    busy = true;
    if (!started) started = now;
    const std::string saved_error = last_error;
    const bool saved_quiet = quiet_invokes;
    quiet_invokes = true;
    std::string out;
    {
        Game g;
        const std::string& c = r[0];
        if (c == "state") out = state(g);
        else if (c == "click" && r.size() == 4) {  // click <milliseconds> <screen> <object>
            out = click(g, r[2], r[3]);
            if (out.compare(0, 11, "{\"ok\":false") == 0 && now - started < std::atoll(r[1].c_str())) out.clear();
        } else if (c == "wait" && r.size() >= 3) {
            if (holds(g, r)) out = "{\"ok\":true,\"ms\":" + std::to_string(now - started) + "}";
            else if (now - started >= std::atoll(r[1].c_str())) out = error("timeout");
        } else if (c == "buttons" && r.size() == 2) out = buttons(g, r[1]);
        else if (c == "sprites" && r.size() == 2) out = sprites(g, r[1]);
        else if (c == "labels" && r.size() == 2) { Obj s = g.screen(r[1]); out = s ? "{\"ok\":true,\"labels\":" + g.labels(s) + "}" : error("screen not open: " + r[1]); }
        else if (c == "save" && r.size() == 2) { const std::string text = load_seed(r[1].c_str()); out = text.empty() ? error("no save " + r[1]) : "{\"ok\":true,\"save\":" + text + "}"; }
        else if (c == "arena" && r.size() >= 2 && arena) out = arena(r);
        else if ((c == "record" || c == "recorded") && camera) out = camera(r);
        else if (c == "exp" && r.size() == 2) {  // account experience, as the rewards of the Home give it
            Roots roots;
            out = grant_local_currency_reward(0, std::atoi(r[1].c_str()), roots) ? "{\"ok\":true}" : error(last_error);
        }
        else if (c == "probe" && r.size() == 2 && probe) out = probe(r);
        else if (c == "steer" && r.size() == 2 && steer) out = steer(r);
        else if (c == "put" && r.size() == 3) out = put_save(r[1], r[2]);
        else if (c == "act" && r.size() == 3) {  // what a button of the HTML pages does: shop, challenges, activities
            const int32_t action = std::atoi(r[1].c_str()), arg = std::atoi(r[2].c_str());
            const bool activity = action >= 700 && action < 710, known = activity || (action >= 1 && action <= 7) || (action >= 101 && action <= 104);
            const std::string page = !known ? "" : activity ? secret_rt::handle_activities_action(action, arg) : challenges_rt::handle_action_unity(action, arg);
            out = known ? "{\"ok\":true,\"page\":" + (page.empty() ? std::string("null") : page) + "}" : error("no such action " + r[1]);
        }
        else out = error("unknown request " + c);
    }
    quiet_invokes = saved_quiet;
    last_error = saved_error;
    if (out.empty()) next_try = now + 30;  // not yet: look again in two frames
    else {
        started = next_try = 0;
        for (char& ch : out) if (ch == '\n' || ch == '\r') ch = ' ';
        std::lock_guard<std::mutex> guard(lock);
        request.clear();
        answer = out;
        waiting.store(false);
        answered.notify_all();
    }
    busy = false;
}

inline void tick() {
    if (arena_tick) arena_tick();
    if (camera_tick) camera_tick();
    if (probe_tick) probe_tick();
    if (steer_tick) steer_tick();
    if (waiting.load(std::memory_order_relaxed)) serve();
}

inline bool send_line(int client, std::string text) {
    text += '\n';
    for (size_t at = 0; at < text.size();) {
        const ssize_t n = send(client, text.data() + at, text.size() - at, MSG_NOSIGNAL);
        if (n <= 0) return false;
        at += static_cast<size_t>(n);
    }
    return true;
}

inline void talk(int client) {
    std::string buffer;
    char chunk[4096];
    for (;;) {
        const ssize_t n = recv(client, chunk, sizeof(chunk), 0);
        if (n <= 0 || buffer.size() > 1024 * 1024) return;
        buffer.append(chunk, static_cast<size_t>(n));
        for (size_t end; (end = buffer.find('\n')) != std::string::npos;) {
            std::vector<std::string> fields(1);
            for (size_t i = 0; i < end; ++i) { if (buffer[i] == '\t') fields.emplace_back(); else fields.back() += buffer[i]; }
            buffer.erase(0, end + 1);
            if (fields[0] == "exit") { send_line(client, "{\"ok\":true}"); LOGI("Test channel: exit requested"); _exit(0); }
            std::string out;
            {
                std::unique_lock<std::mutex> guard(lock);
                request = fields;
                answer.clear();
                waiting.store(true);
                // Unity stops while the app is behind another one: say so instead of hanging.
                const int64_t own = fields.size() > 1 && (fields[0] == "click" || fields[0] == "wait") ? std::atoll(fields[1].c_str()) : 0;
                if (!answered.wait_for(guard, std::chrono::milliseconds(own + 5000), [] { return !answer.empty(); })) {
                    request.clear();
                    waiting.store(false);
                    answer = error("the game did not answer: still starting, or not in the foreground");
                }
                out = answer;
            }
            if (!send_line(client, out)) return;
        }
    }
}

inline void listen_loop() {
    const int server = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path + 1, kSocketName, sizeof(kSocketName) - 1);  // leading zero: abstract name, no file
    const socklen_t size = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + sizeof(kSocketName));
    if (server < 0 || bind(server, reinterpret_cast<sockaddr*>(&address), size) != 0 || listen(server, 1) != 0) {
        LOGE("Test channel unavailable: %s", std::strerror(errno));
        return;
    }
    LOGI("Test channel ready");
    for (;;) {
        const int client = accept4(server, nullptr, nullptr, SOCK_CLOEXEC);
        if (client < 0) continue;
        ucred who{};
        socklen_t length = sizeof(who);
        // 0 = root, 2000 = shell: adb. No other app of the device may drive the game.
        if (getsockopt(client, SOL_SOCKET, SO_PEERCRED, &who, &length) == 0 && (who.uid == 0 || who.uid == 2000)) talk(client);
        else LOGE("Test channel: connection from uid %d refused", static_cast<int>(who.uid));
        close(client);
    }
}

inline void start() {
    if (files_dir.find("/com.habby.kinjarun.offline.qa.") == std::string::npos) { LOGE("Test channel refused outside a test package"); return; }
    std::thread(listen_loop).detach();
}

}  // namespace qa_channel
