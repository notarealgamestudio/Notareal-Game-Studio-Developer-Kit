// Somari Maker v2 - level model + atlas-art drawing (tiles with autotiling, animated tiles, enemies, bosses, heroes, decor, UI icons).
// Art is pre-drawn by tools/gen_maker_art.py into data/art.bin (8-bit indexed) and recoloured per theme x style from data/pal.bin.
#pragma once
#include "mk_atlas.h"

#define LW 240
#define LH 12
#define NSLOT 8
#define NCAMP 40

enum { T_AIR, T_GROUND, T_BRICK, T_HARD, T_QCOIN, T_QGROW, T_QSHOOT, T_QSTAR, T_SPIKE, T_SPRING, T_COIN, T_GOAL, T_START, T_ONEWAY, T_USED,
       T_HIDDEN, T_NOTE, T_PIPE, T_CONVL, T_CONVR, T_CHECK, T_BURNER, T_FIREBAR, T_SLOPER, T_SLOPEL, T_LOOP, T_BOOSTR, T_BOOSTL, T_KEY, T_DOOR, T_WARP, T_LIFT, T_FALL, T_TUNNEL,
       T_FEATHER, T_SWITCH, T_BLOCK_ON, T_BLOCK_OFF, T_NT, T_SHIELD };   // new items go on the end: the tile ids are written into .sav and .nrl level files
enum { O_NONE, O_WALK, O_SHELL, O_FLY, O_SPIKER, O_BHOP, O_BTHR, O_BCHG, O_BFLM, O_BGAT, O_NO };
#define O_WING 64
#define O_ALT 32         // tile variant bit (tap the same item again): fast conveyor, tall burner, high spring, warp to the sub area
#define O_LOOPMARK 128   // o-layer value 128+k marks cell k (0..24) of a 5x5 loop footprint (so erase/move find the whole loop)
#define O_FX 160         // o-layer value O_FX+n is a Mario Maker 3DS Soundfrog-style sound effect (n = FX id, 0..FX_N-1); 160..191 are free
#define FX_N 7           // sound effects in the SOUND tab (names below); O_FX + 24 still fits in a byte
static const char *const FX_NAME[FX_N] = { "BOING!", "POP!", "DING!", "ZAP!", "HONK!", "YAY!", "BUMP!" };
#define TUBE_W 2         // tunnels are 2 tiles wide and 5 tall (32 x 80 px): run in at the bottom, or drop in at the top
#define TUBE_H 5
enum { TH_MEADOW, TH_CAVERN, TH_SKY, TH_FORT, TH_HAUNT, TH_WATER, TH_N };
#define NSTYLE 4
static const char *const STYLE_NAMES[NSTYLE] = { "8-BIT", "CLASSIC", "SMOOTH", "HD" };

typedef struct { u8 used, theme, cleared, style, len, scroll, win, pad; u16 timer; char name[14]; u8 t[LH][LW], o[LH][LW]; } Slot;   // win: clear condition preset (CONDS); pad: course music (0 AUTO, 1..6 song, 7 OFF)

// clear conditions: the goal flag only opens when the course's condition is met. Every condition is a counter the
// engine already keeps, so a preset is all a maker has to pick (course settings, WIN row).
enum { CT_GOAL, CT_COINS, CT_KILLS, CT_NOHIT, CT_DOOR, CT_ALLC, CT_NODEATH, CT_FAST };
typedef struct { const char *name; u8 type, val; } Cond;
#define NCONDS 11
static const Cond CONDS[NCONDS] = {
    { "REACH GOAL", CT_GOAL, 0 }, { "10 COINS", CT_COINS, 10 }, { "30 COINS", CT_COINS, 30 }, { "50 COINS", CT_COINS, 50 },
    { "10 ENEMIES", CT_KILLS, 10 }, { "20 ENEMIES", CT_KILLS, 20 }, { "NO HITS", CT_NOHIT, 0 }, { "OPEN THE DOOR", CT_DOOR, 0 },
    { "ALL COINS", CT_ALLC, 0 }, { "NO DEATHS", CT_NODEATH, 0 }, { "FAST: 45s", CT_FAST, 45 } };

static int reveal;   // 1 in the editor: START marker, hidden blocks and the secret contents of ? blocks are visible
static int sw_on;    // the ON/OFF switch: blocks marked ON are solid while it is 1, blocks marked OFF while it is 0
static int gfrm;     // global animation frame (shared with main.c)
static const u8 *AR(int off) { return art_bin + off; }
static void set_pal(int th, int style) { cur_pal = (const u16 *)pal_bin + (th * NSTYLE + style) * 128; }
static u16 sky_c(int th, int k) { return ((const u16 *)sky_bin)[th * 2 + k]; }

// ---- palette items: what the item bag offers
enum { K_TILE, K_OBJ, K_FX };
typedef struct { u8 kind, id; const char *name; } Item;
enum { TAB_LAND, TAB_BLOCK, TAB_ITEM, TAB_FOE, TAB_BOSS, TAB_GIZMO, TAB_SPIN, TAB_PLAT, TAB_SOUND, NTAB };
static const char *const TAB_NAMES[NTAB] = { "GROUND", "BLOCKS", "ITEMS", "ENEMIES", "BOSSES", "GADGETS", "SPIN", "PIECES", "SOUND" };
#define NBAG 7
static const Item BAG[NTAB][NBAG] = {
    { { K_TILE, T_GROUND, "GROUND" }, { K_TILE, T_BRICK, "BRICK" }, { K_TILE, T_HARD, "HARD BLOCK" }, { K_TILE, T_ONEWAY, "LEDGE (JUMP THROUGH)" }, { K_TILE, T_PIPE, "PIPE" }, { 0, 0, 0 } },
    { { K_TILE, T_QCOIN, "? BLOCK: COIN" }, { K_TILE, T_QGROW, "? BLOCK: GROW" }, { K_TILE, T_QSHOOT, "? BLOCK: BOLT" }, { K_TILE, T_QSTAR, "? BLOCK: STAR" }, { K_TILE, T_HIDDEN, "HIDDEN BLOCK" }, { K_TILE, T_NOTE, "NOTE BLOCK" } },
    { { K_TILE, T_COIN, "COIN" }, { K_TILE, T_SPRING, "SPRING (TAP AGAIN: HIGH)" }, { K_TILE, T_SPIKE, "SPIKES" }, { K_TILE, T_START, "START" }, { K_TILE, T_GOAL, "GOAL FLAG" }, { K_TILE, T_CHECK, "CHECKPOINT" },
      { K_TILE, T_FEATHER, "FEATHER (A:GLIDE)" } },
    { { K_OBJ, O_WALK, "WALKER (TAP AGAIN: WINGS)" }, { K_OBJ, O_SHELL, "SHELLBACK (TAP AGAIN: WINGS)" }, { K_OBJ, O_FLY, "SWOOPER" }, { K_OBJ, O_SPIKER, "SPIKER (TAP AGAIN: WINGS)" }, { 0, 0, 0 }, { 0, 0, 0 } },
    { { K_OBJ, O_BHOP, "BOSS: HOPPER" }, { K_OBJ, O_BTHR, "BOSS: THROWER" }, { K_OBJ, O_BCHG, "BOSS: CHARGER" }, { K_OBJ, O_BFLM, "BOSS: FLAMER" }, { K_OBJ, O_BGAT, "BOSS: DR. GATORMAN" }, { 0, 0, 0 } },
    { { K_TILE, T_CONVL, "CONVEYOR LEFT (TAP AGAIN: FAST)" }, { K_TILE, T_CONVR, "CONVEYOR RIGHT (TAP AGAIN: FAST)" }, { K_TILE, T_BURNER, "FLAME BURNER (TAP AGAIN: TALL)" }, { K_TILE, T_FIREBAR, "FIRE BAR" },
      { K_TILE, T_SWITCH, "ON/OFF SWITCH" }, { K_TILE, T_BLOCK_ON, "BLOCK: SOLID ON" }, { K_TILE, T_BLOCK_OFF, "BLOCK: SOLID OFF" } },
    { { K_TILE, T_LOOP, "LOOP (NEEDS SPEED)" }, { K_TILE, T_SLOPER, "SLOPE UP-RIGHT" }, { K_TILE, T_SLOPEL, "SLOPE UP-LEFT" }, { K_TILE, T_BOOSTR, "BOOST PAD RIGHT" }, { K_TILE, T_BOOSTL, "BOOST PAD LEFT" }, { K_TILE, T_TUNNEL, "TUNNEL: RUN IN LOW, OUT HIGH" },
      { K_TILE, T_SHIELD, "SHIELD (BLOCKS ONE HIT)" } },
    { { K_TILE, T_LIFT, "LIFT (MOVES SIDEWAYS)" }, { K_TILE, T_FALL, "FALLING LIFT" }, { K_TILE, T_KEY, "KEY" }, { K_TILE, T_DOOR, "DOOR (NEEDS KEY)" }, { K_TILE, T_WARP, "WARP PIPE (TAP AGAIN: TO SUB AREA)" }, { 0, 0, 0 } },
    { { K_FX, 0, "SOUND: BOING!" }, { K_FX, 1, "SOUND: POP!" }, { K_FX, 2, "SOUND: DING!" }, { K_FX, 3, "SOUND: ZAP!" }, { K_FX, 4, "SOUND: HONK!" }, { K_FX, 5, "SOUND: YAY!" }, { K_FX, 6, "SOUND: BUMP!" } },
};
static int is_fx(int o) { return o >= O_FX; }
static int is_loop_cell(int o) { return o >= O_LOOPMARK && o < O_FX; }
static int tab_n(int tab) { int n = 0; while (n < NBAG && BAG[tab][n].name) n++; return n; }
// items that have a second setting on the same cell: tap the same item again to flip it (O_ALT)
static int has_alt(int id) { return id == T_CONVL || id == T_CONVR || id == T_SPRING || id == T_BURNER || id == T_WARP; }

static inline int solid_t(int t) { return t == T_GROUND || t == T_BRICK || t == T_HARD || (t >= T_QCOIN && t <= T_QSTAR) || t == T_USED || t == T_SPRING || t == T_NOTE || t == T_PIPE || t == T_CONVL || t == T_CONVR || t == T_BURNER || t == T_FIREBAR || t == T_BOOSTR || t == T_BOOSTL || t == T_DOOR || t == T_WARP || t == T_SWITCH || t == T_BLOCK_ON || t == T_BLOCK_OFF; }

// neighbour query for autotiling: outside the level to the sides / below counts as ground so the edges blend into the frame
static inline int nb(const u8 (*T)[LW], int len, int tx, int ty) { if (tx < 0 || tx >= len || ty >= LH) return 1; if (ty < 0) return 0; return T[ty][tx]; }

static const u8 (*draw_o)[LW];   // o layer of the level being drawn (loop footprints are marked there)
static int loop_anchor_at(int tx, int ty) { return draw_o && draw_o[ty][tx] == O_LOOPMARK; }
// warp pipes pair up in order of column (1st<->2nd, 3rd<->4th ...); the pip colour shows the pair
static int warp_pair(const u8 (*T)[LW], int len, int tx, int ty) { int n = 0; for (int c = 0; c < len; c++) for (int r = 0; r < LH; r++) if (T[r][c] == T_WARP) { if (c == tx && r == ty) return n >> 1; n++; } return 0; }
static int cp_tx = -1, cp_ty = -1, cp_set;   // active checkpoint (game side sets these)

// s = on-screen size of the cell (16 = native). (x,y) = top-left. tx,ty = cell (for autotiling); T/len = the level layer.
static void put(const u8 *a, int w, int h, int x, int y, int s, int flip) { if (s == 16) blit(a, w, h, x, y, flip, 0); else blit_sc(a, w, h, x, y, w * s / 16, h * s / 16, flip); }
static void draw_tile(int id, int x, int y, int s, const u8 (*T)[LW], int len, int tx, int ty)
{
    int f4 = (gfrm >> 3) & 3, f2 = (gfrm >> 4) & 1;
    switch (id)
    {
    case T_GROUND: { int m = (nb(T, len, tx, ty - 1) == T_GROUND ? 1 : 0) | (nb(T, len, tx + 1, ty) == T_GROUND ? 2 : 0) | (nb(T, len, tx, ty + 1) == T_GROUND ? 4 : 0) | (nb(T, len, tx - 1, ty) == T_GROUND ? 8 : 0);
        if (s == 16) blit_op(AR(A_GROUND0 + m * 256), 16, 16, x, y); else blit_sc(AR(A_GROUND0 + m * 256), 16, 16, x, y, s, s, 0); break; }
    case T_BRICK: if (s == 16) blit_op(AR(A_BRICK), 16, 16, x, y); else put(AR(A_BRICK), 16, 16, x, y, s, 0); break;
    case T_HARD: if (s == 16) blit_op(AR(A_HARD), 16, 16, x, y); else put(AR(A_HARD), 16, 16, x, y, s, 0); break;
    case T_QCOIN: case T_QGROW: case T_QSHOOT: case T_QSTAR:
        put(AR(A_Q0 + f4 * 256), 16, 16, x, y, s, 0);
        if (reveal && id != T_QCOIN) { static const int ic[4] = { 0, A_ITEM0, A_ITEM1, A_ITEM2 }; int q = s / 2; blit_sc(AR(ic[id - T_QCOIN]), 16, 16, x + s - q - 1, y + s - q - 1, q, q, 0); }
        else if (reveal) { int q = s / 2; blit_sc(AR(A_COIN0), 16, 16, x + s - q - 1, y + s - q - 1, q, q, 0); }
        break;
    case T_USED: put(AR(A_USED), 16, 16, x, y, s, 0); break;
    case T_SPIKE: put(AR(A_SPIKES), 16, 16, x, y, s, 0); break;
    case T_SPRING: put(AR(A_SPRING0), 16, 16, x, y, s, 0); break;
    case T_COIN: put(AR(A_COIN0 + f4 * 256), 16, 16, x, y, s, 0); break;
    case T_GOAL: put(AR(nb(T, len, tx, ty - 1) == T_GOAL ? A_GOAL_POLE : (f2 ? A_GOAL_TOP1 : A_GOAL_TOP0)), 16, 16, x, y, s, 0); break;
    case T_START: if (reveal) put(AR(A_START), 16, 16, x, y, s, 0); break;
    case T_ONEWAY: { int l = nb(T, len, tx - 1, ty) == T_ONEWAY, r = nb(T, len, tx + 1, ty) == T_ONEWAY; put(AR(A_SEMI0 + (l ? (r ? 1 : 2) : (r ? 0 : 1)) * 256), 16, 16, x, y, s, 0); break; }
    case T_HIDDEN: if (reveal) put(AR(A_HIDDEN), 16, 16, x, y, s, 0); break;
    case T_NOTE: put(AR(A_NOTE0), 16, 16, x, y, s, 0); break;
    case T_PIPE: put(AR(nb(T, len, tx, ty - 1) == T_PIPE ? A_PIPEBODY : A_PIPETOP), 16, 16, x, y, s, 0); break;
    case T_CONVL: case T_CONVR: put(AR(A_CONVL0 + ((id == T_CONVR) ? 1024 : 0) + f4 * 256), 16, 16, x, y, s, 0); if (draw_o && (draw_o[ty][tx] & O_ALT)) rect(x + s / 2 - 2, y + (id == T_CONVR ? s - 3 : 1), 4, 2, CRGB(31, 26, 4)); break;   // amber mark: fast
    case T_CHECK: put(AR((cp_set && cp_tx == tx && cp_ty == ty) ? A_CHECK1 : A_CHECK0), 16, 16, x, y, s, 0); break;
    case T_BURNER: put(AR(A_BURNER), 16, 16, x, y, s, 0); if (draw_o && (draw_o[ty][tx] & O_ALT)) put(AR(A_FIRE1), 16, 16, x, y - s / 2, s, 0); break;   // tall flame: a flame sprite above the burner
    case T_FIREBAR: put(AR(A_FIREBAR), 16, 16, x, y, s, 0); break;
    case T_SLOPER: put(AR(A_SLOPER), 16, 16, x, y, s, 0); break;
    case T_SLOPEL: put(AR(A_SLOPEL), 16, 16, x, y, s, 0); break;
    case T_BOOSTR: put(AR(A_BOOSTR0 + f2 * 256), 16, 16, x, y, s, 0); break;
    case T_BOOSTL: put(AR(A_BOOSTL0 + f2 * 256), 16, 16, x, y, s, 0); break;
    case T_KEY: put(AR(A_KEY), 16, 16, x, y + ((gfrm >> 3) & 1) * (s >= 12), s, 0); break;
    case T_FEATHER: put(AR(A_FEATHER), 16, 16, x, y + ((gfrm >> 2) & 1) * (s >= 12), s, 0); break;   // bobs, so it reads as a pickup
    case T_SHIELD: { int cx = x + s / 2, cy = y + s / 2 + ((gfrm >> 3) & 1) * (s >= 12), rr = s / 2 - 1; rect(cx - rr, cy - rr / 2, 2 * rr, rr, CRGB(2, 10, 22)); rect(cx - rr / 2, cy - rr, rr, rr, CRGB(2, 10, 22)); rect(cx - rr + 1, cy - rr + 1, 2 * rr - 2, 1, CRGB(18, 30, 31)); rect(cx - rr + 1, cy + rr - 2, 2 * rr - 2, 1, CRGB(18, 30, 31)); rect(cx - rr + 1, cy - rr + 2, 1, 2 * rr - 4, CRGB(18, 30, 31)); rect(cx + rr - 2, cy - rr + 2, 1, 2 * rr - 4, CRGB(18, 30, 31)); rect(cx - rr / 2, cy - rr / 2, rr, rr, CRGB(22, 31, 31)); break; }
    case T_SWITCH: {   // a lever you bump from below: it flips every ON/OFF block in the course
        int on = sw_on, kx = on ? x + s - 6 : x + 4;
        rect(x + 1, y + 1, s - 2, s - 2, CRGB(14, 14, 18));
        rect(x + 2, y + 2, s - 4, 3, CRGB(26, 26, 32));
        rect(x + s / 2 - 1, y + 6, 2, s - 11, CRGB(26, 24, 20));
        rect(kx, y + s - 7, 3, 3, on ? CRGB(12, 30, 8) : CRGB(30, 10, 8));
        break; }
    case T_BLOCK_ON: case T_BLOCK_OFF: {
        int on = (id == T_BLOCK_ON), solid = on ? sw_on : !sw_on;
        if (reveal || solid) put(AR(A_HARD), 16, 16, x, y, s, 0);
        rect(x, y, s, 1, on ? CRGB(6, 26, 6) : CRGB(26, 6, 6)); rect(x, y + s - 1, s, 1, on ? CRGB(6, 26, 6) : CRGB(26, 6, 6));
        rect(x, y, 1, s, on ? CRGB(6, 26, 6) : CRGB(26, 6, 6)); rect(x + s - 1, y, 1, s, on ? CRGB(6, 26, 6) : CRGB(26, 6, 6));
        if (solid) rect(x + s / 2 - 2, y + s / 2 - 2, 3, 3, CRGB(31, 30, 12));
        break; }
    case T_DOOR: put(AR(A_DOOR), 16, 16, x, y, s, 0); break;
    case T_WARP: { static const u16 PC[4] = { CRGB(30, 25, 4), CRGB(6, 28, 31), CRGB(31, 12, 24), CRGB(8, 30, 8) }; int sub = draw_o && (draw_o[ty][tx] & O_ALT); put(AR(A_PIPETOP), 16, 16, x, y, s, 0); rect(x + s / 2 - 2, y + s / 2 - 1, 4, 4, 0x8000); rect(x + s / 2 - 1, y + s / 2, 2, 2, sub ? CRGB(31, 26, 4) : PC[warp_pair(T, len, tx, ty) & 3]); break; }
    case T_LIFT: case T_FALL: for (int k = 0; k < 3; k++) put(AR((id == T_FALL ? A_FALL0 : A_LIFT0) + k * 512), 16, 16, x + k * s, y, s, 0); break;
    case T_LOOP: if (loop_anchor_at(tx, ty)) blit_sc(AR(A_RING), 64, 64, x, y, 5 * s, 5 * s, 0); break;
    case T_TUNNEL: {   // one 16x16 slice of the 2x5 tube art: which slice is the cell's place in the tube
        int up = 0; while (up < TUBE_H - 1 && ty - up - 1 >= 0 && T[ty - up - 1][tx] == T_TUNNEL) up++;
        int left = !(tx > 0 && T[ty][tx - 1] == T_TUNNEL);
        put(AR(A_TUBE0 + (up * 2 + (left ? 0 : 1)) * 256), 16, 16, x, y, s, 0); break; }
    }
}

// enemies / bosses: o = O_* (| O_WING). (x,y) = top-left of the cell box of size s; bosses stand on the cell's bottom edge centred, 2x bigger.
// A placed sound effect (Soundfrog): a tiny coloured speech bubble with a note in it, so the maker can see where the
// sound sits. In play it is not drawn until the hero touches it, when its name pops up in the message strip.
static void fx_draw(int x, int y, int s, int id, int bob)
{
    static const u16 FC[FX_N] = { CRGB(31, 26, 4), CRGB(31, 14, 20), CRGB(18, 31, 31), CRGB(22, 12, 31), CRGB(31, 20, 8), CRGB(10, 30, 12), CRGB(24, 24, 28) };
    int m = s * 2 / 16, bx = x + m, by = y + m + ((bob && s >= 12) ? -1 : 0), bw = s - 2 * m, bh = s * 10 / 16;
    if (id < 0 || id >= FX_N) id = 0;
    rect(bx - 1, by - 1, bw + 2, bh + 2, 0x8000);
    rect(bx, by, bw, bh, FC[id]);
    rect(bx + 1, by + 1, bw - 2, 1, C_WHITE);   // shine along the top, like the UI buttons
    if (s >= 12) {   // the tail and the note inside
        rect(bx + s / 8, by + bh, s / 4, s / 8, 0x8000);
        rect(bx + s / 8 + 1, by + bh, s / 4 - 2, s / 8 - 1, FC[id]);
        rect(bx + bw / 2 - 3, by + bh - 4, 3, 3, C_WHITE);
        rect(bx + bw / 2, by + 1, 1, bh - 3, C_WHITE);
        rect(bx + bw / 2 + 1, by + 1, 2, 2, C_WHITE);
    } else rect(bx + bw / 2 - 1, by + bh / 2 - 1, 2, 2, C_WHITE);
}

static void draw_obj(int o, int x, int y, int s, int dir, int ph)
{
    int wing = o & O_WING, ty = o & 63, f = (ph >> 3) & 1; const u8 *a = 0; int w = 16, h = 16, flip = dir < 0;
    switch (ty)
    {
    case O_WALK: a = AR(A_WALK0 + f * 256); break;
    case O_SHELL: a = AR(A_SNAIL0 + f * 256); flip = dir >= 0; break;
    case O_FLY: a = AR(A_FLY0 + ((ph >> 2) & 1) * 256); break;
    case O_SPIKER: a = AR(A_SPIKER0 + f * 256); break;
    case O_BHOP: a = AR(A_B_HOPPER0 + (ph & 1) * 1024); w = h = 32; break;
    case O_BTHR: a = AR(A_B_THROWER0 + (ph & 1) * 1024); w = h = 32; break;
    case O_BCHG: a = AR(A_B_CHARGER0 + (ph & 1) * 1024); w = h = 32; break;
    case O_BFLM: a = AR(A_B_FLAMER0 + (ph & 1) * 1024); w = h = 32; break;
    case O_BGAT: a = AR(A_B_GATORMAN0 + (ph & 1) * 1024); w = h = 32; break;
    default: return;
    }
    if (w == 32) { int sz = s * 2; blit_sc(a, 32, 32, x - s / 2, y + s - sz, sz, sz, flip); return; }
    if (s == 16) { blit(a, 16, 16, x, y, flip, 0); if (wing) blit(AR(A_WINGS0 + ((gfrm >> 2) & 1) * 256), 16, 16, x, y - 2, 0, 0); }
    else { blit_sc(a, 16, 16, x, y, s, s, flip); if (wing) blit_sc(AR(A_WINGS0), 16, 16, x, y - s / 8, s, s, 0); }
}

// ---- heroes: atlas art by default (two original stand-ins, 9 poses small / 7 poses big). Optional user art ('MKHR' section: 4 frames of 16x16 RGB555) replaces them.
static u16 hs[2][9][256]; static u8 hu[2];   // hu: 0 = built-in art, 1 = user art with 4 frames (MKHR), 2 = user art with 9 poses (MKH9)
static const u8 UMAP[9] = { 0, 1, 2, 1, 3, 0, 3, 0, 0 };
#define HFR(h, pose) (hu[h] == 2 ? (pose) : UMAP[pose])
static void hero_pose_draw(int x, int y, int big, int hero, int pose, int flip, int star)
{
    if (hu[hero])
    {
        int h = big ? 28 : 16; const u16 *s = hs[hero][HFR(hero, pose > 8 ? 0 : pose)];
        for (int dy = 0; dy < h; dy++) { int sy = dy * 16 / h; for (int dx = 0; dx < 16; dx++) { int sx = flip ? 15 - dx : dx; u16 c = s[sy * 16 + sx]; if (c) { if (star) c = gold_mix(c); px(x + dx, y + dy, c); } } }
        return;
    }
    if (big) blit(AR((hero ? A_HERO1B0 : A_HERO0B0) + (pose > 6 ? 0 : pose) * 448), 16, 28, x, y, flip, star);
    else blit(AR((hero ? A_HERO1S0 : A_HERO0S0) + pose * 256), 16, 16, x, y, flip, star);
}
static void hero_scaled(int x, int y, int w, int h, int pose, int hero, int flip)   // menu portraits: nearest-scaled, outline stays crisp
{
    if (hu[hero]) { const u16 *s = hs[hero][HFR(hero, pose)]; for (int dy = 0; dy < h; dy++) for (int dx = 0; dx < w; dx++) { int sx = dx * 16 / w; u16 c = s[(dy * 16 / h) * 16 + (flip ? 15 - sx : sx)]; if (c) px(x + dx, y + dy, c); } return; }
    blit_sc(AR((hero ? A_HERO1S0 : A_HERO0S0) + pose * 256), 16, 16, x, y, w, h, flip);
}

// ---- pre-baked background: sky gradient + the theme's parallax strip, 512 wide so it wraps. Copied row-by-row (DMA on VRAM) each frame.
static u16 bgbuf[192][512]; static int bg_th = -1, bg_st = -1;
static u16 mixc(u16 a, u16 b, int t, int n) { int r = ((a & 31) * (n - t) + (b & 31) * t) / n, g = (((a >> 5) & 31) * (n - t) + ((b >> 5) & 31) * t) / n, bl = (((a >> 10) & 31) * (n - t) + ((b >> 10) & 31) * t) / n; return (u16)(r | (g << 5) | (bl << 10) | 0x8000); }
static void bg_bake(int th, int st)
{
    if (bg_th == th && bg_st == st) return; bg_th = th; bg_st = st; set_pal(th, st);
    const u8 *strip = AR(A_BG0 + th * 96 * 256); u16 c1 = sky_c(th, 0), c2 = sky_c(th, 1);
    for (int y = 0; y < 192; y++) { u16 g = mixc(c1, c2, y, 192); for (int x = 0; x < 512; x++) { int v = y >= 96 ? strip[(y - 96) * 256 + (x & 255)] : 0; bgbuf[y][x] = v ? cur_pal[v] : g; } }
    DC_FlushRange(bgbuf, sizeof bgbuf);
}
static void bg_draw(int camx, int dma)
{
    int off = ((camx / 3) & 255) & ~1;
    for (int y = 0; y < 192; y++)
    {
        if (dma) dmaCopyWords(3, &bgbuf[y][off], &fb[y * 256], 512);
        else { u32 *d = (u32 *)&fb[y * 256]; const u32 *s = (const u32 *)&bgbuf[y][off]; for (int i = 0; i < 128; i += 4) { d[i] = s[i]; d[i + 1] = s[i + 1]; d[i + 2] = s[i + 2]; d[i + 3] = s[i + 3]; } }
    }
}

// ---- decor (play/preview only, drawn behind the tiles on exposed ground tops; deterministic per column)
static void draw_decor(int th, int x, int ground_y, int tx)
{
    static const u8 pick[TH_N][2] = { { 0, 1 }, { 2, 2 }, { 0, 0 }, { 3, 3 }, { 4, 5 }, { 6, 7 } };
    int k = ((tx * 7 + (tx >> 2) * 3) & 1); const u8 p = pick[th][k]; int dx = 0, dy = 0; const u8 *a = 0; int w = 16, h = 16;
    switch (p)
    {
    case 0: a = AR(A_D_BUSH); w = 32; h = 16; break;
    case 1: a = AR(A_D_TREE); w = 32; h = 48; break;
    case 2: a = AR(A_D_CRYSTAL); w = 32; h = 32; break;
    case 3: a = AR(A_D_TORCH0 + ((gfrm >> 3) & 1) * 512); w = 16; h = 32; break;
    case 4: a = AR(A_D_TOMB); w = 16; h = 24; break;
    case 5: a = AR(A_D_DEAD); w = 32; h = 48; break;
    case 6: a = AR(A_D_WEED0 + ((gfrm >> 4) & 1) * 512); w = 16; h = 32; break;
    default: a = AR(A_D_CORAL); w = 32; h = 24; break;
    }
    (void)dy; dx = (16 - w) / 2; blit(a, w, h, x + dx, ground_y - h, 0, 0);
}
