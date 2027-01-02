#pragma once
// Player profile: the portraits and frames everyone has, the name, and the list the game gets in place of the
// server's. Pure rules, tested in tests/player_profile_test.cpp. Report: docs/testing/PLAYER_PROFILE.md.
#include <cstdint>
#include <sstream>
#include <string>

#include "ui_payloads.h"

namespace kinja {

constexpr int32_t kOriginalPortraits[] = {100, 101, 102, 103, 151};
constexpr int32_t kFirstOurPortrait = 401, kLastOurPortrait = 410;  // rows of player_portraits.h
// 200 is "no frame". 301 and 302 are left out: they expire in 7 days and have the picture of 311 and 312.
constexpr int32_t kFrames[] = {200, 201, 202, 203, 251, 311, 312};
// What the Home draws for who never chose: touxiang_1 and kuang_6.
constexpr int32_t kDefaultPortrait = 100, kDefaultFrame = 312;

// `ours`: the rows of the characters joined the tables of this session.
inline bool portrait_exists(int64_t id, bool ours) {
    for (int32_t known : kOriginalPortraits) if (known == id) return true;
    return ours && id >= kFirstOurPortrait && id <= kLastOurPortrait;
}
inline bool frame_exists(int64_t id) {
    for (int32_t known : kFrames) if (known == id) return true;
    return false;
}
// The game throws when asked for a portrait it does not have.
inline int32_t portrait_or_default(int64_t id, bool ours) { return portrait_exists(id, ours) ? static_cast<int32_t>(id) : kDefaultPortrait; }
inline int32_t frame_or_default(int64_t id) { return frame_exists(id) ? static_cast<int32_t>(id) : kDefaultFrame; }

// The screen already limits the name to 3..12 visible characters; an emoji can be several code points, so here
// only the lower limit is counted and the upper one is what the backup accepts. The Home shows "#nick" as empty.
inline bool valid_player_name(const std::string& name) {
    if (name.size() > 256 || name == "#nick") return false;
    int letters = 0;
    bool visible = false;
    for (unsigned char c : name) {
        if (c < 0x20 || c == 0x7f) return false;
        if ((c & 0xc0) != 0x80) ++letters;
        visible = visible || c != ' ';
    }
    return visible && letters >= 3;
}

// Writes the name in seed_player.json. Walks the old text by its escapes: it may end in a backslash.
inline bool set_player_name(std::string& json, const std::string& name) {
    size_t at = json.find("\"PlayerName\"");
    if (at == std::string::npos) return false;
    at = json.find_first_not_of(" \t\r\n", at + 12);
    if (at == std::string::npos || json[at] != ':') return false;
    at = json.find_first_not_of(" \t\r\n", at + 1);
    if (at == std::string::npos || json[at] != '"') return false;
    size_t end = at + 1;
    while (end < json.size() && json[end] != '"') end += json[end] == '\\' ? 2 : 1;
    if (end >= json.size()) return false;
    json.replace(at + 1, end - at - 1, json_escape(name));
    return true;
}

// Reply ET.G2C_PlayerIcon.
inline std::string player_icons_json(int32_t portrait, int32_t frame, bool ours) {
    std::ostringstream o;
    const char* comma = "";
    const auto add = [&](int32_t id, int type) {
        o << comma << "{\"IconId\":" << id << ",\"ExpireTime\":0,\"IconType\":" << type << "}";
        comma = ",";
    };
    o << "{\"Error\":0,\"playerIcons\":[";
    for (int32_t id : kOriginalPortraits) add(id, 1);
    for (int32_t id = kFirstOurPortrait; ours && id <= kLastOurPortrait; ++id) add(id, 1);
    for (int32_t id : kFrames) add(id, 2);
    o << "],\"EquipIconId\":" << portrait << ",\"EquipIconFrameId\":" << frame << "}";
    return o.str();
}

}  // namespace kinja
