#include "../offline/native/black_probe.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace kinja;
    ProbeStats s;
    assert(probe_text(s, TouchGate{}, 0, false, "").find("na tela ?") != std::string::npos);
    assert(probe_last_text(s).find("arma ?") == 0);
    probe_hit(s, 7, true, 1000);
    probe_hit(s, 7, false, 1500);
    probe_hit(s, 8, true, 1600);
    assert(s.main_hits == 2 && s.other_hits == 1);
    probe_combo(s, 2);
    probe_combo(s, 30);
    probe_combo(s, 0);
    probe_combo(s, 0);
    assert(s.combo_max == 30 && s.combo_breaks == 1);
    probe_kill(s, 7, false, 2100);
    probe_kill(s, 99, true, 2200);
    assert(s.kills == 1 && s.boss_kills == 1 && s.kills_matched == 1 && s.kill_delay_max == 600);
    probe_enemies(s, 9, 4, true, 40);
    probe_enemies(s, 3, 3, false, 12);
    probe_enemies(s, 3, -1, false, -1);  // failed reads keep the last good values
    assert(s.enemies == 3 && s.enemies_max == 9 && s.hidden_max == 5 && s.boss_listed && s.distance_max == 40);

    // A normal drag never leaks; a drag that starts on a button does, once per touch.
    TouchGate g;
    for (int state : {1, 2, 2, 3}) assert(!touch_event(g, state));
    assert(g.leaked_touches == 0);
    for (int state : {2, 2, 2, 3}) assert(touch_event(g, state));
    assert(touch_event(g, 2) && touch_event(g, 3));
    assert(g.leaked_touches == 2 && g.leaked_frames == 4);
    for (int state : {1, 2, 3}) assert(!touch_event(g, state));

    s.weapon = 1001;
    s.fight_ms = 60500;
    assert(probe_last_text(s) == "arma 1001  60s\ngolpes 2  outros 1  combo 30\n"
           "abates 1+1  ligados 1  atraso 600ms\nmax 9  fora 5  dist 40  chefe SIM  tiros ?");
    assert(probe_text(s, g, 1, true, "x").find("trava LIGADA\nANTES x") != std::string::npos);
    std::puts("black_probe_test ok");
    return 0;
}
