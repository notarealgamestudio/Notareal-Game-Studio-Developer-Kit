// Somari Maker - procedural level generator (40 campaign levels + the random 100-lives challenge) built from hand-tuned chunks.
// Every chunk keeps jumps inside what the physics allows (gaps <= 4 tiles, steps <= 2 tiles, ledges <= 3 tiles above the floor).
#pragma once

static u32 gseed;
static int grnd(int n) { gseed = gseed * 1664525u + 1013904223u; return (int)((gseed >> 16) % (u32)n); }
#define GT(r, c) s->t[r][c]
static void gput(Slot *s, int r, int c, int id) { if (r >= 0 && r < LH && c >= 0 && c < s->len) s->t[r][c] = id; }
static void gobj(Slot *s, int r, int c, int id) { if (r >= 0 && r < LH && c >= 0 && c < s->len && !solid_t(s->t[r][c])) s->o[r][c] = id; }
static void gfloor(Slot *s, int c0, int c1) { for (int c = c0; c < c1; c++) { gput(s, 10, c, T_GROUND); gput(s, 11, c, T_GROUND); } }
static void gap(Slot *s, int c0, int w) { for (int c = c0; c < c0 + w; c++) { s->t[10][c] = 0; s->t[11][c] = 0; } }

static void gen_level(Slot *s, u32 seed, int theme, int diff, int boss, int style)
{
    int c, len, mid_cp = 0, warp_open = 0; gseed = seed * 2654435761u + 12345; memset(s, 0, sizeof *s);
    len = 100 + diff * 9 + grnd(30); if (len > 230) len = 230; if (boss) len = 90 + diff * 4;
    s->used = 1; s->theme = theme; s->style = style; s->len = len; s->timer = (u16)(len * 2 + 80); s->scroll = 0; strcpy(s->name, "WORLD");
    gfloor(s, 0, len); s->t[9][3] = T_START;
    c = 10;
    while (c < len - 28)
    {
        int k = grnd(100 + (diff >= 1) * 4 + (diff >= 2) * 4 + (diff >= 1) * 3), w = 6 + grnd(5);
        if (!mid_cp && c > len / 2) { gput(s, 9, c, T_CHECK); mid_cp = 1; c += 4; continue; }
        if (k < 14)       // coin run on flat ground
        { for (int i = 0; i < w - 2; i++) gput(s, 8, c + 1 + i, T_COIN); c += w; }
        else if (k < 28)  // gap with a coin arc
        { int gw = 2 + grnd(2 + (diff > 3)) + (theme == TH_SKY); if (gw > 4) gw = 4; gap(s, c + 2, gw); for (int i = 0; i < gw; i++) gput(s, 7 + (i == 0 || i == gw - 1), c + 2 + i, T_COIN); c += gw + 5; }
        else if (k < 38)  // stairs
        { int h = 2 + grnd(2); for (int i = 0; i < h; i++) for (int j = 0; j <= i; j++) gput(s, 9 - j, c + i * 2, T_HARD), gput(s, 9 - j, c + i * 2 + 1, T_HARD); c += h * 2 + 3; }
        else if (k < 52)  // ledge with blocks
        { int l = 4 + grnd(3); for (int i = 0; i < l; i++) gput(s, 7, c + i, T_ONEWAY); gput(s, 6, c + 1, grnd(2) ? T_QGROW : T_QCOIN); gput(s, 6, c + 2, T_BRICK); gput(s, 6, c + 3, grnd(3) ? T_QCOIN : (diff > 3 ? T_QSHOOT : T_QSTAR)); if (grnd(3) == 0) gput(s, 9, c + 5, T_HIDDEN); c += l + 3; }
        else if (k < 70)  // enemies
        { int n = 1 + grnd(1 + (diff > 2) + (diff > 5)), wing = diff > 3 && grnd(3) == 0 ? O_WING : 0;
          for (int i = 0; i < n; i++) { int e = 1 + grnd(diff > 2 ? 4 : 3); if (e == O_SPIKER && diff < 3) e = O_WALK; if (e == O_FLY) gobj(s, 6, c + 2 + i * 3, e); else gobj(s, 9, c + 2 + i * 3, e | (e != O_FLY ? wing : 0)); }
          c += 4 + n * 3; }
        else if (k < 77 && diff >= 1)  // spikes to hop
        { int sw = 2 + (diff > 5); for (int i = 0; i < sw; i++) gput(s, 9, c + 2 + i, T_SPIKE); for (int i = 0; i < sw + 1; i++) gput(s, 7, c + 2 + i, T_COIN); c += sw + 6; }
        else if (k < 83)  // spring to a high reward
        { gput(s, 9, c + 1, T_SPRING); for (int i = 0; i < 4; i++) gput(s, 4, c + 4 + i, T_ONEWAY); gput(s, 3, c + 5, T_COIN); gput(s, 3, c + 6, T_COIN); gput(s, 3, c + 7, T_COIN); c += 10; }
        else if (k < 88 && diff >= 2)  // conveyor belt
        { int d = grnd(2) ? T_CONVR : T_CONVL, cw = 5 + grnd(3); for (int i = 0; i < cw; i++) gput(s, 10, c + 1 + i, d); gobj(s, 9, c + 3, O_WALK); c += cw + 3; }
        else if (k < 92)  // note blocks
        { gput(s, 9, c + 1, T_NOTE); gput(s, 9, c + 5, T_NOTE); for (int i = 0; i < 3; i++) gput(s, 5, c + 2 + i, T_COIN); c += 8; }
        else if (k < 96 && diff >= 3)  // flame burner
        { gput(s, 9, c + 2, T_BURNER); c += 7; }
        else if (k < 98 && diff >= 4)  // fire bar over a ledge
        { gput(s, 6, c + 3, T_FIREBAR); for (int i = 0; i < 3; i++) gput(s, 9, c + 2 + i * 2, T_COIN); c += 8; }
        else if (k < 100) { int h = 2 + grnd(2); for (int i = 0; i < h; i++) gput(s, 9 - i, c + 3, T_PIPE); c += 7; }
        else if (k < 104)  // key on the path, then a door that only the key opens
        { gput(s, 9, c + 1, T_KEY); gput(s, 8, c + 7, T_DOOR); gput(s, 9, c + 7, T_DOOR); for (int i = 0; i < 3; i++) gput(s, 9, c + 9 + i, T_COIN); c += 13; }
        else if (k < 108)  // gap too wide to jump, bridged by a sliding lift
        { gap(s, c + 2, 5); gput(s, 9, c + 1, T_LIFT); for (int i = 0; i < 4; i++) gput(s, 6, c + 3 + i, T_COIN); c += 13; }
        else if (k < 111)  // a pair of warp pipes: stand on the first, press DOWN, come out of the second
        { if (!warp_open) { gput(s, 9, c + 2, T_WARP); warp_open = 1; c += 5; } else { gput(s, 9, c + 2, T_WARP); warp_open = 0; c += 5; } }
        else if (k < 114 && diff >= 2)  // a tunnel with a boost pad in front of it: run in low, get fired out of the top
        { for (int j = 0; j < 5; j++) for (int i = 0; i < 2; i++) gput(s, 9 - j, c + 3 + i, T_TUNNEL);
          gput(s, 9, c + 1, T_BOOSTR); for (int i = 0; i < 3; i++) gput(s, 2, c + 2 + i, T_COIN); c += 9; }
        else { for (int i = 0; i < w - 2; i++) gput(s, 8, c + 1 + i, T_COIN); c += w; }
    }
    if (warp_open) for (int cc = len - 1; cc >= 0; cc--) for (int rr = 0; rr < LH; rr++) if (s->t[rr][cc] == T_WARP) { s->t[rr][cc] = T_PIPE; cc = -1; break; }   // an unpaired warp becomes a plain pipe
    gfloor(s, len - 32 < 0 ? 0 : len - 32, len);
    for (int r = 0; r < 10; r++) for (int cc = len - 32; cc < len; cc++) if (cc >= 0 && (!solid_t(s->t[r][cc]) || s->t[r][cc] == T_DOOR) && s->t[r][cc] != T_START) { s->t[r][cc] = 0; s->o[r][cc] = 0; }
    gput(s, 10, len - 32, T_GROUND);
    for (int cc = 0; cc < len - 2; cc++) if (s->t[9][cc] == T_LIFT && (s->t[10][cc + 1] || s->t[10][cc + 2])) s->t[9][cc] = 0;   // the closing floor filled this gap: no lift needed
    // Boss arena. The arch at len-33 marks the entrance, but the wall used to run from row 4 to row 9, so it sealed the
    // corridor and the boss (row 9, len-14) and the goal (len-6) could never be reached. The owner reported exactly that
    // on level 5. The arch now stops at row 7, leaving rows 8 and 9 open as a doorway a small or grown hero walks under.
    // If the key+door chunk landed on the arena mouth, the door IS the gate (the owner's report: the door opened but the
    // wall above it stayed, so the arena was still sealed). Then no arch is drawn at all, so nothing is left to block.
    int gate = 0; if (boss) for (int cc = len - 36; cc <= len - 30; cc++) for (int r = 0; r < LH; r++) if (cc >= 0 && cc < len && s->t[r][cc] == T_DOOR) gate = 1;
    if (boss) { for (int r = 4; r < 8; r++) { if (!gate) gput(s, r, len - 33, T_HARD); else gput(s, r, len - 33, T_AIR); } gput(s, 8, len - 33, T_AIR); gput(s, 9, len - 33, T_AIR); s->o[8][len - 33] = 0; s->o[9][len - 33] = 0;
        gobj(s, 9, len - 14, O_BHOP + ((diff + theme) & 3)); gput(s, 6, len - 22, T_QGROW); gput(s, 6, len - 8, T_QSHOOT); gput(s, 7, len - 18, T_ONEWAY); gput(s, 7, len - 17, T_ONEWAY); gput(s, 7, len - 12, T_ONEWAY); gput(s, 7, len - 11, T_ONEWAY); }
    for (int r = 7; r <= 9; r++) gput(s, r, len - 6, T_GOAL);
    if (s->t[9][3] != T_START) s->t[9][3] = T_START;
}
static const u8 WORLD_THEME[8] = { TH_MEADOW, TH_CAVERN, TH_SKY, TH_FORT, TH_HAUNT, TH_WATER, TH_MEADOW, TH_FORT };
static void camp_level(Slot *s, int k)
{
    int w = k / 5, n = k % 5, diff = k / 4 + (n == 4); if (diff > 9) diff = 9;
    gen_level(s, 1000 + k * 7919, WORLD_THEME[w], diff, n == 4, (w + n) & 3 ? 1 : (w & 3));
    sprintf(s->name, "WORLD %d-%d", w + 1, n + 1);
    if (diff >= 6 && n == 2) s->scroll = 1; if (diff >= 8 && n == 1) s->scroll = 2;
    // level 40 is the last one, so the main boss waits there: Dr. Gatorman in his metal-cup copter, not a world boss
    if (k == NCAMP - 1) for (int r = 0; r < LH; r++) for (int c = 0; c < s->len; c++) if ((s->o[r][c] & 63) >= O_BHOP) s->o[r][c] = O_BGAT;
}
