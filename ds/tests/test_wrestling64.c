/* Host regression test for the N64 wrestling match core. Build:
 *   cc -std=c99 -I ds/engine/wrestling64/source \
 *      ds/tests/test_wrestling64.c ds/engine/wrestling64/source/match.c -lm
 */
#include "wr64.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static WrHeader header(int type) {
    WrHeader h; memset(&h, 0, sizeof h);
    memcpy(h.magic, "WR64", 4); h.version = 1; h.wrestler_count = 4;
    h.match_type = type; h.difficulty = 1; h.time_minutes = 5;
    h.rules = 1 | 2 | 4 | 8; h.rounds = type == WR_FALLS ? 2 : 0;
    strcpy(h.title, "TEST CARD");
    h.ring_r = 18; h.ring_g = 8; h.ring_b = 10; h.rope_r = 28; h.rope_g = 24; h.rope_b = 8;
    h.mat_r = 10; h.mat_g = 18; h.mat_b = 30;
    return h;
}
static WrWrestler man(const char *name, int style) {
    WrWrestler w; memset(&w, 0, sizeof w);
    strncpy(w.name, name, 15); w.strength = 70; w.speed = 65; w.endurance = 70;
    w.technique = 75; w.spirit_gain = 70; w.ai_style = style; w.finisher = 18;
    for (int i = 0; i < 12; i++) w.moves[i] = i < 12 ? i : 0;
    w.moves[0] = 0; w.moves[1] = 2; w.moves[2] = 6; w.moves[3] = 7;
    w.moves[4] = 8; w.moves[5] = 9; w.moves[6] = 11; w.moves[7] = 13;
    w.moves[8] = 16; w.moves[9] = 18; w.moves[10] = 4; w.moves[11] = 22;
    return w;
}
static void intro(WrMatch *m) {
    WrInput in; memset(&in, 0, sizeof in);
    for (int i = 0; i < 130; i++) wr_step(m, &in, 1);
}
static void press(WrMatch *m, int a, int b, int z, int pin) {
    WrInput in; memset(&in, 0, sizeof in);
    in.a = a; in.b = b; in.z = z; in.z_edge = z; in.pin = pin;
    wr_step(m, &in, 1);
}
static void tick(WrMatch *m, int n) {
    WrInput in; memset(&in, 0, sizeof in);
    for (int i = 0; i < n; i++) wr_step(m, &in, 1);
}

int main(void) { setbuf(stdout, NULL);
    assert(sizeof(WrHeader) == 64);
    assert(sizeof(WrWrestler) == 52);
    assert(wr_move_count() == 24);
    assert(wr_move(0) && wr_move(23));
    assert(!wr_move(24));
    assert(strcmp(wr_match_name(WR_LMS), "LAST MAN STANDING") == 0);

    WrHeader h = header(WR_SINGLES);
    WrWrestler r[4] = { man("HERO", 0), man("RIVAL", 2), man("THIRD", 1), man("FOURTH", 4) };
    int picks[2] = { 0, 1 };
    WrMatch m;
    assert(wr_begin(&m, &h, r, 4, picks, 2));
    assert(m.n == 2 && m.state == 0 && m.f[0].human && !m.f[1].human);
    intro(&m);
    assert(m.state == 1);
    assert(m.f[0].hp > 0 && m.f[1].hp > 0);

    /* Close the gap, throw a weak strike and check damage plus spirit. */
    m.f[0].x = 0; m.f[0].z = 0; m.f[1].x = 0.7f; m.f[1].z = 0; m.f[1].frozen = 1;
    int hp0 = m.f[1].hp;
    press(&m, 1, 0, 0, 0);
    tick(&m, 20);
    assert(m.f[1].hp < hp0);
    assert(m.f[0].spirit > 12);

    /* Reversal consumes the reversal window and must not crash. */
    m.f[1].reversing = 12; m.f[1].reversal_t = 100;
    m.f[1].frozen = 1;
    m.f[0].x = 0; m.f[0].z = 0; m.f[1].x = 0.7f; m.f[1].z = 0;
    press(&m, 1, 0, 0, 0);
    tick(&m, 20);
    assert(m.f[0].state != FS_STRIKE);

    /* A downed opponent can be pinned; after the three count the match is over. */
    m.f[1].state = FS_DOWN; m.f[1].t = 0; m.f[1].down_t = 0; m.f[1].getup_at = 9999;
    m.f[1].frozen = 1; m.f[1].hp = 1; m.f[1].x = 0.4f; m.f[1].z = 0;
    m.f[0].x = 0; m.f[0].z = 0; m.f[0].target = 1; m.f[0].state = FS_IDLE; m.f[0].t = 0;
    press(&m, 0, 0, 0, 1);
    for (int i = 0; i < 220 && !m.over; i++) press(&m, 0, 0, 0, 0);
    assert(m.over && m.winner == 0);

    /* Triple threat and fatal four-way both load every selected wrestler. */
    for (int n = 3; n <= 4; n++) {
        int p[4] = { 0, 1, 2, 3 }; WrMatch mm; WrHeader hh = header(n == 3 ? WR_TRIPLE : WR_FATAL);
        assert(wr_begin(&mm, &hh, r, 4, p, n));
        assert(mm.n == n);
        intro(&mm);
        for (int i = 0; i < 900; i++) { WrInput in; memset(&in, 0, sizeof in); in.a = (i % 17) == 0; wr_step(&mm, &in, 1); }
        assert(mm.f[0].hp >= 0 && mm.f[0].hp <= mm.f[0].max_hp);
    }

    /* Last man standing uses a ten count, not a pinfall. */
    WrMatch lm; WrHeader lh = header(WR_LMS);
    assert(wr_begin(&lm, &lh, r, 4, picks, 2));
    intro(&lm);
    lm.f[1].state = FS_DOWN; lm.f[1].down_t = 0; lm.f[1].t = 0; lm.f[1].getup_at = 99999; lm.f[1].hp = 30; lm.f[1].frozen = 1;
    for (int i = 0; i < 650 && !lm.over; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&lm, &in, 1); }
    assert(lm.over);

    /* Two-out-of-three keeps going after the first fall. */
    WrMatch fm; WrHeader fh = header(WR_FALLS);
    assert(wr_begin(&fm, &fh, r, 4, picks, 2));
    intro(&fm);
    fm.f[1].state = FS_DOWN; fm.f[1].t = 0; fm.f[1].down_t = 0; fm.f[1].getup_at = 9999; fm.f[1].hp = 1; fm.f[1].frozen = 1;
    fm.f[1].x = 0.4f; fm.f[1].z = 0; fm.f[0].x = 0; fm.f[0].z = 0; fm.f[0].state = FS_IDLE; fm.f[0].t = 0; fm.f[0].target = 1;
    press(&fm, 0, 0, 0, 1);
    for (int i = 0; i < 220 && fm.falls[0] == 0; i++) press(&fm, 0, 0, 0, 0);
    assert(fm.falls[0] == 1 && !fm.over);
    assert(fm.f[1].state == FS_IDLE && fm.f[1].hp == fm.f[1].max_hp);

    /* Cage climb is reachable and wins. */
    WrMatch cm; WrHeader ch = header(WR_CAGE);
    assert(wr_begin(&cm, &ch, r, 4, picks, 2));
    intro(&cm);
    cm.f[0].x = 4.8f; cm.f[0].z = 4.8f;
    WrInput ci; memset(&ci, 0, sizeof ci); ci.climb = 1;
    wr_step(&cm, &ci, 1);
    for (int i = 0; i < 200 && !cm.over; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&cm, &in, 1); }
    assert(cm.over && cm.winner == 0);

    /* The AI escapes a cage too, and neither a cage nor LMS can be won by a pin. */
    WrMatch ca; WrHeader cah = header(WR_CAGE);
    assert(wr_begin(&ca, &cah, r, 4, picks, 2));
    intro(&ca);
    ca.f[0].frozen = 1; ca.f[1].x = 4.8f; ca.f[1].z = 4.8f;
    for (int i = 0; i < 240 && !ca.over; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&ca, &in, 1); }
    assert(ca.over && ca.winner == 1);

    WrMatch cp; WrHeader cph = header(WR_CAGE);
    assert(wr_begin(&cp, &cph, r, 4, picks, 2));
    intro(&cp);
    cp.f[1].state = FS_DOWN; cp.f[1].getup_at = 9999; cp.f[1].frozen = 1; cp.f[1].x = 0.4f; cp.f[1].z = 0;
    cp.f[0].x = 0; cp.f[0].z = 0; cp.f[0].state = FS_IDLE; cp.f[0].target = 1;
    press(&cp, 0, 0, 0, 1);
    assert(cp.pinner == -1);

    WrMatch lp; WrHeader lph = header(WR_LMS);
    assert(wr_begin(&lp, &lph, r, 4, picks, 2));
    intro(&lp);
    lp.f[1].state = FS_DOWN; lp.f[1].getup_at = 9999; lp.f[1].frozen = 1; lp.f[1].x = 0.4f; lp.f[1].z = 0;
    lp.f[0].x = 0; lp.f[0].z = 0; lp.f[0].state = FS_IDLE; lp.f[0].target = 1;
    press(&lp, 0, 0, 0, 1);
    assert(lp.pinner == -1);

    /* TLC: chair pickup, chair shot, table break, climbing the ladder wins, a hit knocks the climber off, no pins. */
    WrMatch tl; WrHeader tlh = header(WR_TLC);
    assert(wr_begin(&tl, &tlh, r, 4, picks, 2));
    tl.f[1].frozen = 1;
    intro(&tl);
    assert(tl.obj[0].kind == WR_OBJ_LADDER && tl.obj[1].kind == WR_OBJ_TABLE);
    tl.f[1].frozen = 1; tl.f[1].x = 4.5f; tl.f[1].z = -4.5f;
    tl.f[0].x = -3.6f; tl.f[0].z = 2.6f;
    { WrInput in; memset(&in, 0, sizeof in); in.climb = 1; wr_step(&tl, &in, 1); }
    assert(tl.f[0].chair == 3);
    tl.f[0].x = 0; tl.f[0].z = 0.2f;
    { WrInput in; memset(&in, 0, sizeof in); in.climb = 1; wr_step(&tl, &in, 1); }
    assert(tl.f[0].state == FS_CLIMB);
    for (int i = 0; i < 260 && !tl.over; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&tl, &in, 1); }
    assert(tl.over && tl.winner == 0 && tl.belt);

    WrMatch tk; assert(wr_begin(&tk, &tlh, r, 4, picks, 2)); intro(&tk);
    tk.f[1].frozen = 1; tk.f[0].frozen = 1; tk.f[0].x = -0.3f; tk.f[0].z = 0; tk.f[1].x = 0.4f; tk.f[1].z = 0; tk.f[1].state = FS_CLIMB; tk.f[1].climb_t = 50;
    tk.f[0].target = 1; tk.f[0].chair = 2; tk.f[0].frozen = 0;
    int hpk = tk.f[1].hp;
    press(&tk, 1, 0, 0, 0);
    for (int i = 0; i < 60 && tk.f[1].state == FS_CLIMB; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&tk, &in, 1); }
    assert(tk.f[1].state != FS_CLIMB && tk.f[1].hp < hpk);
    tk.obj[1].x = tk.f[1].x; tk.obj[1].z = tk.f[1].z;
    { WrMatch tp = tk; tp.f[1].state = FS_DOWN; tp.f[1].getup_at = 9999; tp.f[0].x = 0; tp.f[0].z = 0; tp.f[0].state = FS_IDLE; tp.f[0].target = 1; tp.f[1].x = 0.4f; tp.f[1].z = 0; press(&tp, 0, 0, 0, 1); assert(tp.pinner == -1); }

    /* Exploding barbed wire: the armed edge blasts anyone standing on it, and thrown fighters take wire damage. */
    WrMatch bb; WrHeader bbh = header(WR_BARB);
    assert(wr_begin(&bb, &bbh, r, 4, picks, 2)); intro(&bb);
    bb.f[0].frozen = 1; bb.f[1].frozen = 1; bb.f[0].x = 4.7f; bb.f[0].z = 0; bb.f[1].x = 0; bb.f[1].z = 0;
    bb.boom_t = 95; int fire = 0, hp1 = bb.f[0].hp;
    for (int i = 0; i < 120; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&bb, &in, 1); if (bb.boom_fire) fire = 1; if (i == 6) bb.boom_side = 1; }
    assert(fire && bb.f[0].hp < hp1 && bb.f[1].hp == bb.f[1].max_hp);
    WrMatch bw; assert(wr_begin(&bw, &bbh, r, 4, picks, 2)); intro(&bw);
    bw.f[1].x = 4.5f; bw.f[1].z = 0; bw.f[0].x = 3.9f; bw.f[0].z = 0; bw.f[0].target = 1; bw.f[1].frozen = 1;
    int hp2 = bw.f[1].hp; press(&bw, 1, 0, 0, 0);
    for (int i = 0; i < 40; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&bw, &in, 1); }
    assert(bw.f[1].hp < hp2);

    /* CPU vs CPU soak on the new types: they must finish (TLC by the belt) without wedging. */
    for (int ty = WR_TLC; ty <= WR_BARB; ty++) {
        int done = 0, belts = 0;
        for (int seed = 0; seed < 6; seed++) {
            WrMatch sm; WrHeader sh = header(ty); sh.wrestler_count = 4 + seed;
            assert(wr_begin(&sm, &sh, r, 4, picks, 2)); sm.f[0].human = 0; sm.f[0].difficulty = 2;
            for (int i = 0; i < 40000 && !sm.over; i++) { WrInput in; memset(&in, 0, sizeof in); wr_step(&sm, &in, 0); }
            if (sm.over) done++;
            if (sm.belt) belts++;
        }
        printf("type %d: %d/6 finished, %d belts\n", ty, done, belts);
        assert(done >= 4);
    }

    /* Iron Man time expiring with equal falls is a draw, not a win for player one. */
    WrMatch im; WrHeader imh = header(WR_IRONMAN);
    assert(wr_begin(&im, &imh, r, 4, picks, 2));
    intro(&im);
    im.timer = 1; im.falls[0] = im.falls[1] = 0;
    press(&im, 0, 0, 0, 0);
    assert(im.over && im.winner == -1);

    /* Count-out: standing outside the ring for ten seconds loses a two-fighter match; stepping back in resets the count. */
    { WrMatch co; WrHeader coh = header(WR_SINGLES); assert(wr_begin(&co, &coh, r, 4, picks, 2)); intro(&co);
      co.f[1].frozen = 1; co.f[0].x = 7.0f; co.f[0].z = 0; tick(&co, 300); assert(!co.over && co.f[0].out_t >= 299);
      co.f[0].x = 0; tick(&co, 100); assert(co.f[0].out_t < 300);
      co.f[0].x = 7.0f; tick(&co, 700); assert(co.over && co.winner == 1);
      WrMatch cg; WrHeader cgh = header(WR_CAGE); assert(wr_begin(&cg, &cgh, r, 4, picks, 2)); intro(&cg); cg.f[1].frozen = 1; cg.f[0].x = 7.0f; tick(&cg, 700); assert(!cg.over || cg.winner != 1); }
    puts("test_wrestling64: OK");
    return 0;
}
