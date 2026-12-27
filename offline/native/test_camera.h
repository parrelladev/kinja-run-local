#pragma once
// Records the 3D hero of the hero screen, without the background, for pages that show the heroes.
// Part of the test channel (KINJA_OFFLINE_QA_CHANNEL): no normal build has it. PC side: tools/assets/record_heroes.py.
// The game draws that hero with a camera of its own into a texture; each frame of that texture becomes a PNG.

namespace test_camera {

int32_t wanted = 0, taken = 0, last_frame = -1;
float step = 0, next_at = 0;
std::string folder, problem;

inline Obj hero_texture(qa_channel::Game& g) {
    Klass k = find_class("", "UIHeroInfomation");
    Obj screen = g.screen("UIHeroInfomation"), self = screen && k ? g.comp(screen, k) : nullptr;
    Field f = self ? api.class_get_field_from_name(k, "_imgModelTex") : nullptr;
    Obj image = nullptr;
    if (f) api.field_get_value(self, f, &image);
    return image ? g.call(find_method(api.object_get_class(g.keep(image)), "get_mainTexture", {}, true), image, nullptr, "Camera texture") : nullptr;
}

inline bool save_frame(qa_channel::Game& g, Obj source) {
    Klass rt = find_class("UnityEngine", "RenderTexture"), t2 = find_class("UnityEngine", "Texture2D"), convert = find_class("UnityEngine", "ImageConversion"),
          file = find_class("System.IO", "File"), object = find_class("UnityEngine", "Object");
    int32_t w = 0, h = 0;
    if (!rt || !t2 || !convert || !file || !g.value(find_method(rt, "get_width", {}), source, nullptr, w) || !g.value(find_method(rt, "get_height", {}), source, nullptr, h))
        return fail("no hero texture");
    Obj picture = g.keep(api.object_new(t2));
    int32_t format = 4;  // RGBA32
    uint8_t no = 0;
    void* make[] = {&w, &h, &format, &no};
    if (!picture || !g.run(find_method(t2, ".ctor", {"System.Int32", "System.Int32", "UnityEngine.TextureFormat", "System.Boolean"}), picture, make, "Camera picture")) return false;
    Obj before = g.call(find_method(rt, "get_active", {}), nullptr, nullptr, "Camera active");
    void* use[] = {source};
    void* back[] = {before};
    struct { float x, y, w, h; } all{0, 0, static_cast<float>(w), static_cast<float>(h)};
    int32_t zero = 0;
    void* read[] = {&all, &zero, &zero};
    bool ok = g.run(find_method(rt, "set_active", {"UnityEngine.RenderTexture"}), nullptr, use, "Camera use") &&
              g.run(find_method(t2, "ReadPixels", {"UnityEngine.Rect", "System.Int32", "System.Int32"}), picture, read, "Camera read");
    g.run(find_method(rt, "set_active", {"UnityEngine.RenderTexture"}), nullptr, back, "Camera back");
    void* encode[] = {picture};
    Obj png = ok ? g.call(find_method(convert, "EncodeToPNG", {"UnityEngine.Texture2D"}), nullptr, encode, "Camera PNG") : nullptr;
    char name[32];
    std::snprintf(name, sizeof(name), "/hero_%03d.png", taken);
    void* write[] = {g.string((folder + name).c_str()), png};
    ok = png && g.run(find_method(file, "WriteAllBytes", {"System.String", "System.Byte[]"}), nullptr, write, "Camera file");
    void* drop[] = {picture};
    g.run(find_method(object, "Destroy", {"UnityEngine.Object"}), nullptr, drop, "Camera drop");
    return ok;
}

// record <frames> <frames per second of game time> <folder> | recorded
inline std::string command(const std::vector<std::string>& r) {
    if (r[0] == "recorded") {
        if (!problem.empty()) return qa_channel::error(problem);
        return "{\"ok\":true,\"taken\":" + std::to_string(taken) + ",\"done\":" + (taken >= wanted ? "true" : "false") + "}";
    }
    if (r.size() < 4) return qa_channel::error("record <frames> <per second> <folder>");
    wanted = std::min(240, std::atoi(r[1].c_str()));
    step = 1.0f / std::max(1.0f, static_cast<float>(std::atof(r[2].c_str())));
    folder = r[3];
    taken = 0;
    next_at = 0;
    problem.clear();
    return "{\"ok\":true}";
}

inline void tick() {
    if (taken >= wanted) return;
    qa_channel::Game g;
    Klass time = find_class("UnityEngine", "Time");
    int32_t frame = 0;
    float now = 0;
    if (!time || !g.value(find_method(time, "get_frameCount", {}), nullptr, nullptr, frame) || frame == last_frame ||
        !g.value(find_method(time, "get_time", {}), nullptr, nullptr, now) || now < next_at) return;
    last_frame = frame;
    next_at = next_at == 0 ? now + step : next_at + step;
    Obj source = hero_texture(g);
    if (source && save_frame(g, source)) { ++taken; return; }
    problem = last_error.empty() ? "no hero texture" : last_error;
    wanted = 0;
}

const bool linked = (qa_channel::camera = &command, qa_channel::camera_tick = &tick, true);

}  // namespace test_camera
