// Profile rules: which portraits and frames exist, the name, and the list the game receives.
#include "../offline/native/player_profile.h"

#include <cassert>
#include <cstdio>

using namespace kinja;

static size_t count(const std::string& text, const std::string& what) {
    size_t n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) ++n;
    return n;
}

int main() {
    for (int id : {100, 101, 102, 103, 151}) assert(portrait_exists(id, true) && portrait_exists(id, false));
    for (int id = 401; id <= 410; ++id) assert(portrait_exists(id, true) && !portrait_exists(id, false));
    for (int id : {-1, 0, 99, 104, 200, 400, 411}) assert(!portrait_exists(id, true));
    for (int id : {200, 201, 202, 203, 251, 311, 312}) assert(frame_exists(id));
    for (int id : {-1, 0, 100, 301, 302, 401}) assert(!frame_exists(id));
    assert(portrait_or_default(0, true) == 100 && portrait_or_default(999, true) == 100);
    assert(portrait_or_default(405, true) == 405 && portrait_or_default(405, false) == 100);
    assert(portrait_or_default((1ll << 32) + 405, true) == 100);
    assert(frame_or_default(0) == 312 && frame_or_default(301) == 312 && frame_or_default(200) == 200);

    assert(!valid_player_name("") && !valid_player_name("ab") && !valid_player_name("   "));
    assert(valid_player_name("abc") && valid_player_name("abcdefghijkl"));
    assert(valid_player_name("Jo\"\\o") && valid_player_name("\xc3\x82ngelo") && valid_player_name("\xe5\xa4\x8d\xe4\xbb\x87\xe5\x88\x83"));
    assert(!valid_player_name("\xc3\x82\xc3\xa9"));                          // two letters, four bytes
    assert(valid_player_name("\xf0\x9f\x90\xb1\xf0\x9f\x90\xb1\xf0\x9f\x90\xb1"));  // three cats
    assert(!valid_player_name("abc\ndef") && !valid_player_name("#nick"));
    assert(!valid_player_name(std::string(257, 'a')));

    std::string save = "{\n  \"PlayerName\": \"Offline\",\n  \"Coin\": 7\n}";
    assert(set_player_name(save, "a\"b\\") && save == "{\n  \"PlayerName\": \"a\\\"b\\\\\",\n  \"Coin\": 7\n}");
    assert(set_player_name(save, "Gato") && save == "{\n  \"PlayerName\": \"Gato\",\n  \"Coin\": 7\n}");
    std::string broken = "{\"PlayerName\":\"abc", none = "{\"Coin\":7}";
    assert(!set_player_name(broken, "Gato") && !set_player_name(none, "Gato"));

    const std::string all = player_icons_json(405, 200, true);
    assert(count(all, "\"IconId\":") == 22 && count(all, "\"IconType\":1") == 15 && count(all, "\"IconType\":2") == 7);
    assert(all.find("\"EquipIconId\":405") != std::string::npos && all.find("\"EquipIconFrameId\":200") != std::string::npos);
    assert(all.find("\"Error\":0") != std::string::npos);
    assert(count(player_icons_json(100, 312, false), "\"IconType\":1") == 5);
    std::puts("player_profile: ok");
    return 0;
}
