#pragma once
// Lab probe for the black weapon tier (phase 1 of docs/development/DLC_NIVEL_PRETO.md).
// Pure part: counters, touch gate and on-screen text; no IL2CPP or Android dependency.
// It measures only: no damage, payout or save is changed here.
#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace kinja {

struct ProbeStats {
    int32_t weapon = 0;            // EquipManager.EquipWeaponId (1001..1008)
    int64_t fight_ms = 0;          // time with the fight panel updating, not wall clock
    int32_t main_hits = 0;         // DeductEnemyHp with mainAttack (the hits the game's combo counts)
    int32_t other_hits = 0;        // skills, companions, burns...
    int32_t combo = 0, combo_max = 0, combo_breaks = 0;
    int32_t kills = 0, boss_kills = 0;
    int32_t kills_matched = 0;     // KillEnemy instance id seen before in DeductEnemyHp
    int32_t enemies = 0, visible = 0, enemies_max = 0, hidden_max = 0;
    bool boss_listed = false;      // a live boss was in the attackable list at least once
    int32_t bullets_max = 0;
    bool combo_read = false, enemies_read = false, visible_read = false;
    bool distance_read = false, bullets_read = false;
    int32_t distance_max = 0;      // hero to farthest attackable enemy, world units
    int64_t kill_delay_max = 0;    // last hit on an enemy -> its KillEnemy, ms
    std::unordered_map<int32_t, int64_t> hit_ids;  // instance id -> time of the last hit
};

inline void probe_hit(ProbeStats& s, int32_t enemy_id, bool main_attack, int64_t now_ms) {
    if (main_attack) ++s.main_hits; else ++s.other_hits;
    s.hit_ids[enemy_id] = now_ms;
}

inline void probe_combo(ProbeStats& s, int32_t combo) {
    s.combo_read = true;
    if (combo < s.combo) ++s.combo_breaks;
    s.combo = combo;
    s.combo_max = std::max(s.combo_max, combo);
}

inline void probe_kill(ProbeStats& s, int32_t instance_id, bool boss, int64_t now_ms) {
    if (boss) ++s.boss_kills; else ++s.kills;
    const auto hit = s.hit_ids.find(instance_id);
    if (hit == s.hit_ids.end()) return;
    ++s.kills_matched;
    s.kill_delay_max = std::max(s.kill_delay_max, now_ms - hit->second);
}

// visible or distance below zero: that read failed.
inline void probe_enemies(ProbeStats& s, int32_t loaded, int32_t visible, bool boss, int32_t distance) {
    s.enemies_read = true;
    s.enemies = loaded;
    s.enemies_max = std::max(s.enemies_max, loaded);
    if (visible >= 0) {
        s.visible_read = true;
        s.visible = visible;
        s.hidden_max = std::max(s.hidden_max, loaded - visible);
    }
    s.boss_listed = s.boss_listed || boss;
    if (distance >= 0) {
        s.distance_read = true;
        s.distance_max = std::max(s.distance_max, distance);
    }
}

// InputManager drops the "button down" event of a touch that starts on a UI collider, but
// not the following "press" frames. A press without its down therefore came from a button.
// PlayerCtrl.ProcessRequest ignores such a drag by itself (_onButtonDown), so this count alone
// does not mean the hero moved; the player has to watch the hero.
struct TouchGate {
    bool down_seen = false;
    bool leaking = false;
    int32_t leaked_touches = 0;    // touches, not frames
    int32_t leaked_frames = 0;
};

// state: InputButtonState (1 down, 2 press, 3 up). True when the event leaked from the UI.
inline bool touch_event(TouchGate& g, int32_t state) {
    if (state == 1) { g.down_seen = true; g.leaking = false; return false; }
    if (state != 2 && state != 3) return false;
    const bool leaked = !g.down_seen;
    if (state == 2 && leaked) {
        ++g.leaked_frames;
        if (!g.leaking) { g.leaking = true; ++g.leaked_touches; }
    }
    if (state == 3) { g.down_seen = false; g.leaking = false; }
    return leaked;
}

// A metric without a single successful read shows "?", never a zero.
inline std::string probe_value(bool read, int64_t value) { return read ? std::to_string(value) : "?"; }

inline std::string probe_last_text(const ProbeStats& s) {
    const auto n = [](int64_t v) { return std::to_string(v); };
    return "arma " + probe_value(s.weapon > 0, s.weapon) + "  " + n(s.fight_ms / 1000) + "s\n" +
           "golpes " + n(s.main_hits) + "  outros " + n(s.other_hits) +
           "  combo " + probe_value(s.combo_read, s.combo_max) + "\n" +
           "abates " + n(s.kills) + "+" + n(s.boss_kills) + "  ligados " + n(s.kills_matched) +
           "  atraso " + n(s.kill_delay_max) + "ms\n" +
           "max " + probe_value(s.enemies_read, s.enemies_max) + "  fora " + probe_value(s.visible_read, s.hidden_max) +
           "  dist " + probe_value(s.distance_read, s.distance_max) +
           "  chefe " + (!s.enemies_read ? "?" : s.boss_listed ? "SIM" : "nao") +
           "  tiros " + probe_value(s.bullets_read, s.bullets_max);
}

inline std::string probe_text(const ProbeStats& s, const TouchGate& g, int32_t taps, bool lock,
                              const std::string& last) {
    const auto n = [](int64_t v) { return std::to_string(v); };
    std::string t = "SONDA " + probe_last_text(s) + "\n";
    t += "agora: combo " + probe_value(s.combo_read, s.combo) + "  quebras " + n(s.combo_breaks) +
         "  inimigos " + probe_value(s.enemies_read, s.enemies) +
         "  na tela " + probe_value(s.visible_read, s.visible) + "\n";
    t += "toques " + n(taps) + "  arrastes de botao " + n(g.leaked_touches) + "  trava " + (lock ? "LIGADA" : "desligada");
    if (!last.empty()) t += "\nANTES " + last;
    return t;
}

}  // namespace kinja
