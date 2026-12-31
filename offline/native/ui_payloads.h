#pragma once
// JSON payloads of the HTML chest reveal (shop.html + chest_open.js) and of the HTML
// pause menu (pause.html). Pure logic, testable on host: the runtime collects the
// values from the original configs (TBContentCfg, EquipCfg, Item, HalidomCfg,
// BuffCfg) and translated strings (Util.ToTrans) on UnityMain, then calls these.
//
// Rarity keys are the Design System tiers used by both pages. Equipment/item quality
// follows EquipQualityCfg (1 white, 2 green, 3 blue, 4-6 purple, 7-10 gold,
// 11-15 red); EquipCfg.special == 1 (Divine) overrides it. HalidomCfg.qulity is 0..5.
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace kinja {

// UTF-16 -> JNI "modified UTF-8" (what NewStringUTF accepts): BMP code units as
// 1-3 bytes; each surrogate of a supplementary character as its own 3-byte unit
// (CESU-8), never a 4-byte sequence; U+0000 dropped.
inline std::string utf16_to_utf8(const uint16_t* chars, int32_t length) {
    std::string out;
    if (!chars || length <= 0) return out;
    out.reserve(static_cast<size_t>(length));
    for (int32_t i = 0; i < length; ++i) {
        const uint32_t c = chars[i];
        if (c == 0) continue;
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

// Escapes a UTF-8 string for a JSON string literal. NGUI color tags such as
// "[ff0000]" and "[-]" are kept: the pages strip them before showing the text.
inline std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    static const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 15];
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

inline const char* quality_rarity_key(int quality) {
    if (quality <= 1) return "common";
    if (quality == 2) return "superior";
    if (quality == 3) return "rare";
    if (quality <= 6) return "epic";
    if (quality <= 10) return "legendary";
    return "mythic";
}

// Column of the piece in item_frames.webp, as EquipItem.UpdateItem (0x2c312b0) picks the background:
// "quality_<n>", or "S_quality_<n>" when EquipCfg.special > 1 (Sanguis). n: 1 grey ... 6 red.
inline int quality_tier(int quality) {
    if (quality <= 1) return 1;
    if (quality <= 3) return quality;
    if (quality <= 6) return 4;
    return quality <= 10 ? 5 : 6;
}
inline std::string equip_frame(int quality, int special) {
    return (special > 1 ? "s" : "q") + std::to_string(quality_tier(quality));
}

inline const char* chest_rarity_key(int quality, int special) {
    return special == 1 ? "divine" : quality_rarity_key(quality);
}

inline const char* halidom_rarity_key(int qulity) {
    switch (qulity) {
        case 2: return "superior";
        case 3: return "rare";
        case 4: return "epic";
        case 5: return "legendary";
        default: return "common";
    }
}

// Card frame of a run skill, as UIFightPause.UpdateSkillBg (0x27BAF24) picks it:
// maxed skill (maxlevel > 0, level >= maxlevel): dikuang_ss if tied to the worn weapon,
// else dikuang_s; skill tied to the worn weapon (equip_id == worn weapon, != 0): by
// qulity 1 dikuang, 2 dikuang_s, 3 dikuang_sss (other qulity: no frame in the game,
// dikuang here); any other skill: dikuang.
inline const char* halidom_frame(int level, int max_level, int equip_id, int worn_weapon, int qulity) {
    const bool weapon = equip_id != 0 && equip_id == worn_weapon;
    if (max_level != 0 && level >= max_level) return weapon ? "dikuang_ss" : "dikuang_s";
    if (weapon) {
        if (qulity == 3) return "dikuang_sss";
        if (qulity == 2) return "dikuang_s";
    }
    return "dikuang";
}

// Sprite file names in assets/ui (tools/assets/extract_ui_sprites.py).
inline std::string safe_sprite_name(const std::string& name) {
    std::string out;
    for (char c : name) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
        out += ok ? c : '_';
    }
    return out;
}
inline std::string equip_sprite(const std::string& icon) { return icon.empty() ? "" : "eq_" + safe_sprite_name(icon) + ".webp"; }
inline std::string item_sprite(const std::string& icon) { return icon.empty() ? "" : "it_" + safe_sprite_name(icon) + ".webp"; }
inline std::string halidom_sprite(const std::string& icon) { return icon.empty() ? "" : "hal_" + safe_sprite_name(icon) + ".webp"; }

// ---- Chest reveal ----

inline const char* chest_type_key(int chest_id) {
    if (chest_id == 101 || chest_id == 1010) return "bronze";
    if (chest_id == 102 || chest_id == 116) return "weapon";
    return "diamond";
}

struct ChestPrice {
    bool known = false;
    bool affordable = false;
    const char* icon = "";   // asset in assets/ui
    int cost = 0;
};

// Same route the purchase takes: keys first when enough are held, then currency.
// 115/116 also accept the Uncommon Key 1004 when the Divine Key 1002 is short.
inline ChestPrice chest_price(int chest_id, int64_t gold, int64_t gem, int64_t bronze_key,
                              int64_t divine_key, int64_t uncommon_key) {
    ChestPrice p;
    int keys = 0, currency = 0;
    bool bronze = false;
    switch (chest_id) {
        case 101: keys = 1; currency = 1000; bronze = true; break;
        case 1010: keys = 10; currency = 9000; bronze = true; break;
        case 115: case 102: keys = 1; currency = 250; break;
        case 108: case 116: keys = 10; currency = 2200; break;
        default: return p;
    }
    p.known = true;
    if (bronze) {
        if (bronze_key >= keys) { p.icon = "icon_key_bronze.png"; p.cost = keys; p.affordable = true; }
        else { p.icon = "icon_coin.png"; p.cost = currency; p.affordable = gold >= currency; }
        return p;
    }
    if (divine_key >= keys) { p.icon = "icon_key.png"; p.cost = keys; p.affordable = true; return p; }
    if ((chest_id == 115 || chest_id == 116) && uncommon_key >= keys) {
        p.icon = "it_1004.webp"; p.cost = keys; p.affordable = true; return p;
    }
    p.icon = "icon_diamond.png"; p.cost = currency; p.affordable = gem >= currency;
    return p;
}

struct RevealReward {
    int id = 0;            // TBContentCfg row
    int item_id = 0;
    std::string name;      // translated, UTF-8
    std::string sprite;    // eq_*/it_*.webp
    std::string rarity;    // Design System key
    std::string frame = "item";  // original background: q1-q6, s1-s6 or item (item_kuang)
    int part = 0;          // EquipCfg.part (1-6), 0 for items
    int qty = 1;
};

inline std::string reveal_json(int chest_id, int64_t serial, const std::vector<RevealReward>& rewards,
                               const ChestPrice& again) {
    std::ostringstream o;
    o << "{\"serial\":" << serial << ",\"chestId\":" << chest_id
      << ",\"chestType\":\"" << chest_type_key(chest_id) << "\",\"rewards\":[";
    for (size_t i = 0; i < rewards.size(); ++i) {
        const RevealReward& r = rewards[i];
        if (i) o << ",";
        o << "{\"id\":" << r.id << ",\"itemId\":" << r.item_id
          << ",\"name\":\"" << json_escape(r.name) << "\",\"sprite\":\"" << json_escape(r.sprite)
          << "\",\"rarity\":\"" << json_escape(r.rarity) << "\",\"frame\":\"" << json_escape(r.frame)
          << "\",\"part\":" << r.part << ",\"qty\":" << (r.qty > 0 ? r.qty : 1) << "}";
    }
    o << "],\"again\":{\"enabled\":" << (again.known && again.affordable ? "true" : "false")
      << ",\"icon\":\"" << json_escape(again.icon ? again.icon : "") << "\",\"cost\":" << again.cost << "}}";
    return o.str();
}

// chest_open.js / pause.html sound hooks -> original AudioManager sound names.
// Anything else is refused by the bridge (no arbitrary strings reach PlaySound).
inline const char* ui_sound_for_event(const std::string& event) {
    if (event == "land") return "audio_e_stamp";
    if (event == "charge") return "audio_openchest_process";
    if (event == "bump") return "audio_open_chest_n";
    if (event == "open") return "audio_open_chest";
    if (event == "fly") return "audio_bounty_open_chest_card";
    if (event == "tease") return "audio_bounty_open_chest_haojiao";
    if (event == "reveal_epic" || event == "reveal_legendary") return "audio_artifact_box_get";
    if (event == "reveal_mythic" || event == "reveal_divine") return "audio_huanhu";
    if (event == "collect") return "audio_qianbi";
    // pause.html / death.html
    if (event == "ui_pause_open" || event == "ui_pause_close" || event == "ui_tap" || event == "ui_tab" ||
        event == "ui_select" || event == "ui_toggle" || event == "ui_slider_tick" || event == "ui_cancel" ||
        event == "ui_warning" || event == "ui_confirm" || event == "ui_error") return "audio_button";
    if (event == "ui_death_open" || event == "ui_last_chance") return "audio_e_stamp";
    if (event == "ui_countdown_tick" || event == "ui_countdown_tick_low") return "audio_resurgence_countdown";
    return nullptr;  // reveal_common/superior/rare stay silent (the flip has its own burst)
}

// ---- Pause menu ----

struct PauseSkill {
    int id = 0;            // HalidomCfg id (first occurrence)
    std::string name, desc, sprite, rarity;
    std::string frame = "dikuang";  // halidom_frame()
    int level = 0;         // HalidomCfg.level (0 = none)
    int max_level = 0;
    int stacks = 1;        // repeated picks of the same id
};

struct PausePact {
    int index = 0;         // pacts.h index
    std::string key, name, desc;
    int bonus_pct = 0;
    int stacks = -1;       // Fury stacks; -1 = none
    int max_stacks = 0;
};

struct PauseState {
    int lang = 2;
    int chapter = 1;
    int stage = 1;
    int max_stage = 0;
    std::vector<PausePact> pacts;
    std::vector<PauseSkill> skills;
    int sound = 100, music = 100, sensitivity = 33;
};

inline std::string pause_json(const PauseState& s) {
    std::ostringstream o;
    o << "{\"langIdx\":" << s.lang << ",\"chapter\":" << s.chapter << ",\"stage\":" << s.stage
      << ",\"maxStage\":" << s.max_stage << ",\"pacts\":[";
    for (size_t i = 0; i < s.pacts.size(); ++i) {
        const PausePact& p = s.pacts[i];
        if (i) o << ",";
        o << "{\"id\":\"" << json_escape(p.key) << "\",\"index\":" << p.index
          << ",\"name\":\"" << json_escape(p.name) << "\",\"desc\":\"" << json_escape(p.desc)
          << "\",\"bonusPct\":" << p.bonus_pct;
        if (p.stacks >= 0) o << ",\"stacks\":" << p.stacks << ",\"maxStacks\":" << p.max_stacks;
        o << "}";
    }
    o << "],\"skills\":[";
    for (size_t i = 0; i < s.skills.size(); ++i) {
        const PauseSkill& k = s.skills[i];
        if (i) o << ",";
        o << "{\"id\":" << k.id << ",\"name\":\"" << json_escape(k.name) << "\",\"desc\":\"" << json_escape(k.desc)
          << "\",\"sprite\":\"" << json_escape(k.sprite) << "\",\"rarity\":\"" << json_escape(k.rarity)
          << "\",\"frame\":\"" << json_escape(halidom_sprite(k.frame)) << "\"";
        if (k.level > 0) o << ",\"level\":" << k.level;
        if (k.max_level > 0) o << ",\"maxLevel\":" << k.max_level;
        if (k.stacks > 1) o << ",\"stacks\":" << k.stacks;
        o << "}";
    }
    o << "],\"audio\":{\"sound\":" << s.sound << ",\"music\":" << s.music
      << ",\"sensitivity\":" << s.sensitivity << "}}";
    return o.str();
}

// Collapses repeated HalidomCfg ids (picked again in the run) into one tile with stacks,
// keeping the order of first pick. ids that fail lookup are skipped by the caller.
inline std::vector<int> unique_in_order(const std::vector<int>& ids, std::vector<int>& counts) {
    std::vector<int> out;
    counts.clear();
    for (int id : ids) {
        bool found = false;
        for (size_t i = 0; i < out.size(); ++i) {
            if (out[i] == id) { ++counts[i]; found = true; break; }
        }
        if (!found) { out.push_back(id); counts.push_back(1); }
    }
    return out;
}

// ---- Death / resurgence screen ----

struct DeathState {
    int lang = 2;
    int chapter = 1;
    int stage = 1;
    int max_stage = 0;
    int revives_max = 1;
    int revives_used = 0;
    bool can_revive = true;
    bool hardcore = false;
    int countdown = 10;
};

inline std::string death_json(const DeathState& s) {
    std::ostringstream o;
    o << "{\"langIdx\":" << s.lang
      << ",\"chapter\":" << s.chapter
      << ",\"stage\":" << s.stage
      << ",\"maxStage\":" << s.max_stage
      << ",\"revivesMax\":" << (s.revives_max > 0 ? s.revives_max : 0)
      << ",\"revivesUsed\":" << (s.revives_used > 0 ? s.revives_used : 0)
      << ",\"canRevive\":" << (s.can_revive ? "true" : "false")
      << ",\"hardcore\":" << (s.hardcore ? "true" : "false")
      << ",\"countdown\":" << (s.countdown >= 0 ? s.countdown : 0) << "}";
    return o.str();
}

}  // namespace kinja
