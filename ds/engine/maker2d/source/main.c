// SOMARI MAKER - a 2D level-maker for the DS. Bottom screen = editor (drag/drop, paint, scroll), top screen = level preview / live test play.
// Eight save slots; building four unlocks the second hero. NOTAREAL Game Studio Dev Kit engine "maker2d".
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fat.h>
#include "nrg.h"
#include "font_bin.h"
#include "splash_bin.h"

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_master(int vol);
void snd_input(void);
void snd_stop(int ch);
extern const unsigned char nr_gamedata[];

#include "mk_draw.h"
#include "mk_art.h"
#include "mk_game.h"

enum { M_SPLASH, M_MENU, M_EDIT, M_PLAY };
static Slot S[NSLOT], W;          // the eight saved levels; W = the level being edited
static int mode, play_from, sel, unlocked, hero_sel, gfrm, ban_t, jt, confirm_t, discard_t;
static char hname[2][17] = { "HERO A", "HERO B" };
static char savepath[128]; static int saveok;
static u16 *tbuf[2]; static int tback = 1; static volatile int vbl_count;
static void vbl_isr(void) { vbl_count++; }
#define TOPFB (tbuf[tback])
static int kh_, kd_, pheld, pdown, prel, tx_ = -50, ty_ = -50, lastx, lasty;

// ---- debug probes for the headless test (read with nm + a RAM dump)
__attribute__((used)) volatile int dbg_mode, dbg_px, dbg_py, dbg_coins, dbg_pw, dbg_slots, dbg_unlocked, dbg_win, dbg_bosses, dbg_dead, dbg_item, dbg_cleared, dbg_nlev, dbg_star, dbg_gfrm, dbg_pf, dbg_t_grad, dbg_t_hill, dbg_t_tiles, dbg_t_ent, dbg_t_all, dbg_t_max, dbg_t_bot, dbg_t_logic;

// ---- sound
static int kill_at[16], rr;
static void beep(int duty, int hz, int vol, int fr) { int ch = 12 + (rr ^= 1); snd_psg_ch(ch, duty, hz, vol, 64); kill_at[ch] = gfrm + fr; }
static void noise(int hz, int fr) { snd_noise_ch(15, hz, 90, 64); kill_at[15] = gfrm + fr; }
static void sfx_jump(void) { beep(2, 620 + (phero ? 120 : 0), 70, 7); }
static void sfx_coin(void) { beep(1, 1568, 60, 8); }
static void sfx_stomp(void) { noise(2600, 5); }
static void sfx_hurt(void) { beep(4, 180, 90, 20); }
static void sfx_goal(void) { beep(2, 1046, 80, 30); }
static void sfx_power(void) { beep(2, 880, 80, 16); }
static void sfx_boss(void) { noise(700, 10); beep(4, 150, 80, 10); }
static void sfx_spring(void) { beep(3, 440, 80, 10); }
static void sfx_shoot(void) { beep(3, 1200, 50, 5); }
static void sfx_bump(void) { beep(3, 200, 70, 4); }
static void ui_tap(void) { beep(2, 900, 40, 3); }
static const u16 JING[] = { 523, 659, 784, 1046, 784, 1046, 1318, 0 };
static void jingle_tick(void) { if (jt > 0) { int i = (60 - jt) / 7; if ((60 - jt) % 7 == 0 && JING[i]) beep(2, JING[i], 80, 6); jt--; } }

// ---- save file: <rom>.sav next to the ROM
typedef struct { char magic[10]; u8 unlocked, hero; } SaveHdr;
static void save_path(int argc, char **argv)
{
    char *dot; savepath[0] = 0;
    if (argc < 1 || !argv[0] || strlen(argv[0]) < 4 || strlen(argv[0]) > 120) return;
    strcpy(savepath, argv[0]); dot = strrchr(savepath, '.'); if (dot) strcpy(dot, ".sav"); else strcat(savepath, ".sav");
}
static void save_all(void)
{
    SaveHdr h; FILE *f; if (!saveok || !savepath[0]) return;
    memset(&h, 0, sizeof h); memcpy(h.magic, "SOMARIMK1", 9); h.unlocked = unlocked; h.hero = hero_sel;
    f = fopen(savepath, "wb"); if (!f) return; fwrite(&h, sizeof h, 1, f); fwrite(S, sizeof S, 1, f); fclose(f);
}
static void load_all(void)
{
    SaveHdr h; FILE *f; if (!saveok || !savepath[0]) return;
    f = fopen(savepath, "rb"); if (!f) return;
    if (fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, "SOMARIMK1", 9) && fread(S, sizeof S, 1, f) == 1) { unlocked = h.unlocked ? 1 : 0; hero_sel = unlocked ? (h.hero & 1) : 0; }
    else memset(S, 0, sizeof S);
    fclose(f);
}
static int nused(void) { int n = 0; for (int i = 0; i < NSLOT; i++) n += S[i].used ? 1 : 0; return n; }

// ---- optional user hero art: section 'MKHR' = names[2][16] + 2 heroes x 4 frames x 256 RGB555 (bit15 = opaque)
static void load_mkhr(void)
{
    const NrgHeader *h = (const NrgHeader *)nr_gamedata; hero_build();
    if (memcmp(h->magic, "NRGDATA1", 8) || h->used == 0 || h->count > 32) return;
    for (u32 i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "MKHR", 4) && h->sec[i].size >= 32 + 2 * 4 * 512)
    {
        const u8 *d = nr_gamedata + h->sec[i].off; const u16 *fr = (const u16 *)(d + 32);
        for (int k = 0; k < 2; k++) { if (d[k * 16]) { memcpy(hname[k], d + k * 16, 16); hname[k][16] = 0; } }
        for (int k = 0; k < 8; k++) for (int j = 0; j < 256; j++) { u16 c = fr[k * 256 + j]; hs[k / 4][k % 4][j] = (c & 0x8000) ? c : 0; }
    }
}

// ---- level helpers
static void new_level(Slot *s, int theme)
{
    memset(s, 0, sizeof *s); s->theme = theme; strcpy(s->name, "LEVEL");
    for (int x = 0; x < LW; x++) { s->t[10][x] = T_GROUND; s->t[11][x] = T_GROUND; }
    s->t[9][3] = T_START; for (int r = 7; r <= 9; r++) s->t[r][155] = T_GOAL;
}
static int has_start(const u8 (*T)[LW]) { for (int r = 0; r < LH; r++) for (int c = 0; c < LW; c++) if (T[r][c] == T_START) return 1; return 0; }
static int has_goal(const u8 (*T)[LW]) { for (int r = 0; r < LH; r++) for (int c = 0; c < LW; c++) if (T[r][c] == T_GOAL) return 1; return 0; }
static int valid_level(const Slot *s) { return has_start(s->t) && has_goal(s->t); }
static void begin_play(const Slot *s, int from)
{
    memcpy(pt, s->t, sizeof pt); memcpy(po, s->o, sizeof po); ptheme = s->theme; phero = hero_sel; spawn_level(); play_from = from; mode = M_PLAY; reveal = 0; pmsg_t = 0; frm = 0;
}

// ---- drawing: world
static int hit(int x, int y, int w, int h, int mx, int my) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static void bigtext(int x, int y, const char *s, int sc, u16 c)
{
    for (; *s; s++, x += 8 * sc) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int r = 0; r < 8; r++) for (int cc = 0; cc < 8; cc++) if (g[r * 8 + cc]) rect(x + cc * sc, y + r * sc, sc, sc, c); }
}
#define HB 60
static u16 hstrip[HB][384];
static void draw_bg(int camx_, int th)
{
    const Theme *T = &TH[th];
    static u16 gcol[192]; static int gth = -1; cpuStartTiming(1);
    if (gth != th)
    {
        for (int y = 0; y < 192; y++) gcol[y] = mix(T->sky1, T->sky2, y, 192); gth = th;
        if (th == TH_MEADOW)   // pre-rendered hill band (sky gradient baked in), blitted with a 2px-granular parallax scroll
            for (int r = 0; r < HB; r++) for (int x = 0; x < 384; x++)
            {
                int y = 192 - HB + r, d1 = (x % 128) - 64, h1 = 48 - (48 * d1 * d1) / 4096, d2 = ((x + 40) % 96) - 48, h2 = 34 - (34 * d2 * d2) / 2304;
                u16 c = gcol[y]; if (y >= 192 - h1 - 6) c = T->far1; if (y >= 192 - h2 - 10) c = T->far2; hstrip[r][x] = c;
            }
    }
    for (int y = 0; y < 192; y++) { u32 w = (u32)gcol[y] | ((u32)gcol[y] << 16); u32 *row = (u32 *)&fb[y * 256]; for (int x = 0; x < 128; x += 4) { row[x] = w; row[x + 1] = w; row[x + 2] = w; row[x + 3] = w; } }
    dbg_t_grad = cpuGetTiming(); if (dbg_pf & 1) return;
    if (th == TH_MEADOW)
    {
        int off = ((camx_ / 3) % 128) & ~1;
        for (int r = 0; r < HB; r++) { u32 *dst = (u32 *)&fb[(192 - HB + r) * 256]; const u32 *src = (const u32 *)&hstrip[r][off]; for (int i = 0; i < 128; i += 4) { dst[i] = src[i]; dst[i + 1] = src[i + 1]; dst[i + 2] = src[i + 2]; dst[i + 3] = src[i + 3]; } }
    }
    else if (th == TH_CAVERN) for (int i = -1; i < 9; i++) { int x = i * 37 - ((camx_ / 2) % 37) + 10, hgt = 26 + ((i * 7) & 15); for (int r = 0; r < hgt; r++) { int w = (hgt - r) / 3; rect(x - w, r, w * 2 + 1, 1, T->far1); } }
    else if (th == TH_SKY) for (int i = -1; i < 4; i++) { int cx = i * 90 - ((camx_ / 4) % 90) + 30, cy = 30 + ((i * 29) & 31); disc(cx, cy, 12, T->far1); disc(cx + 14, cy + 4, 10, T->far1); disc(cx - 14, cy + 5, 9, T->far1); }
    else for (int j = 0; j < 12; j++) for (int i = -1; i < 9; i++) { int x = i * 32 - ((camx_ / 2) % 32) + ((j & 1) ? 16 : 0); rect(x, j * 16 + 15, 30, 1, T->far2); rect(x + ((j & 1) ? 30 : 0), j * 16, 1, 16, T->far2); }
    dbg_t_hill = cpuGetTiming() - dbg_t_grad;
}
static void draw_world(int cx, const u8 (*T)[LW], int th)
{
    int t0 = cx >> 4; draw_bg(cx, th); cpuStartTiming(2);
    if (dbg_pf & 2) return;
    for (int tx = t0; tx <= t0 + 16 && tx < LW; tx++) for (int ty = 0; ty < LH; ty++)
    {
        int t = T[ty][tx];
        if (t) draw_tile(t, tx * 16 - cx, ty * 16, 16, th, 0);
        else if (th == TH_FORT && ty == LH - 1) { int x = tx * 16 - cx, w = (gfrm >> 3) & 3; rect(x, ty * 16 + 5 + w % 2, 16, 11, CRGB(28, 8, 2)); rect(x, ty * 16 + 9, 16, 7, CRGB(30, 16, 3)); rect(x + 3 + w * 3, ty * 16 + 7, 4, 2, CRGB(31, 26, 8)); }
    }
    dbg_t_tiles = cpuGetTiming();
}
static void draw_static_objs(int cx, const u8 (*O)[LW])
{
    for (int tx = (cx >> 4) - 2; tx <= (cx >> 4) + 18; tx++) { if (tx < 0 || tx >= LW) continue; for (int ty = 0; ty < LH; ty++) { int o = O[ty][tx]; if (!o) continue; if (o >= O_BHOP) draw_obj(o, tx * 16 - 5 - cx, ty * 16 - 10, 26, 0, gfrm); else draw_obj(o, tx * 16 + 1 - cx, ty * 16 + 1, 14, -1, gfrm); } }
}
static void draw_entities(void)
{
    for (int i = 0; i < MAXE; i++)
    {
        En *e = &en[i]; int x = (e->b.x >> FXS) - camx, y = e->b.y >> FXS, dir = e->dir == 2 ? -1 : 1;
        if (!e->type || x < -30 || x > 270) continue;
        switch (e->type)
        {
        case E_WALK: draw_obj(O_WALK, x, y, 14, dir, e->timer); break;
        case E_SHELL: if (e->state) { disc(x + 7, y + 8, 6, CRGB(6, 22, 8)); disc(x + 7, y + 8, 3, CRGB(10, 28, 12)); } else draw_obj(O_SHELL, x, y, 14, dir, e->timer); break;
        case E_FLY: draw_obj(O_FLY, x, y, 14, dir, e->timer); break;
        case E_SPIKER: draw_obj(O_SPIKER, x, y, 14, dir, e->timer); break;
        case E_BHOP: case E_BTHR: case E_BCHG: case E_BFLM:
            if (e->inv > 0 && (e->inv & 2)) break;
            draw_obj(O_BHOP + (e->type - E_BHOP), x, y, 26, dir, e->timer);
            if (e->type == E_BCHG && e->state == 2) text(x + 4, y - 8, "!?", C_GOLD);
            break;
        case E_BOLT: disc(x + 3, y + 3, 3, CRGB(10, 28, 31)); px(x + 3, y + 3, C_WHITE); break;
        case E_EPROJ: if (e->sub) { disc(x + 4, y + 4, 4, CRGB(30, 12, 3)); disc(x + 4, y + 4, 2, CRGB(31, 27, 8)); } else disc(x + 4, y + 4, 4, CRGB(13, 13, 15)); break;
        case E_PODO: disc(x + 4, y + 4, 5, CRGB(30, 10, 2)); disc(x + 4, y + 5, 3, CRGB(31, 26, 8)); break;
        case E_ITEM:
            if (e->sub == 0) { disc(x + 7, y + 8, 6, CRGB(6, 26, 10)); rect(x + 6, y + 4, 2, 8, C_WHITE); rect(x + 3, y + 7, 8, 2, C_WHITE); }
            else if (e->sub == 1) { disc(x + 7, y + 8, 6, CRGB(6, 22, 30)); glyph(x + 3, y + 4, 'B', C_WHITE); }
            else { u16 c = (gfrm >> 2) & 1 ? CRGB(31, 28, 6) : CRGB(31, 14, 4); disc(x + 7, y + 8, 4, c); rect(x + 6, y + 1, 2, 14, c); rect(x, y + 7, 14, 2, c); }
            break;
        }
    }
}
static void draw_player(void)
{
    int x = (P.b.x >> FXS) - camx - 2, bot = (P.b.y >> FXS) + P.b.h, fr = P.dead ? 3 : !P.ground ? 3 : (P.b.vx == 0 ? 0 : 1 + ((P.anim >> 2) & 1));
    if (P.inv > 0 && (P.inv & 4) && !P.dead) return;
    if (P.b.h == 28) draw_hero(x, bot - 28, 16, 28, fr, phero, P.dir < 0, P.star > 0 && (gfrm >> 1) & 1);
    else draw_hero(x, bot - 16, 16, 16, fr, phero, P.dir < 0, P.star > 0 && (gfrm >> 1) & 1);
    if (P.pw == 2) rect(x + (P.dir > 0 ? 13 : 0), bot - (P.b.h == 28 ? 16 : 8), 3, 3, CRGB(10, 28, 31));
}
static void draw_play_top(void)
{
    fb = TOPFB; reveal = 0; draw_world(camx, pt, ptheme); cpuStartTiming(2); if (!(dbg_pf & 8)) { draw_entities(); draw_player(); } dbg_t_ent = cpuGetTiming();
    for (int i = 0; i < MAXP; i++) if (pa[i].life > 0) rect(pa[i].x - camx, pa[i].y, 2, 2, pa[i].c);
    char b[24]; sprintf(b, "COINS %02d", P.coins); rect(2, 2, 76, 12, CRGB(1, 1, 4)); text(5, 4, b, C_GOLD);
    rect(178, 2, 76, 12, CRGB(1, 1, 4)); text(181, 4, P.pw == 2 ? "BOLT" : P.pw == 1 ? "BIG" : "SMALL", C_WHITE); if (P.star > 0) text(221, 4, "*", C_GOLD);
    for (int i = 0; i < MAXE; i++) if (en[i].type >= E_BHOP && en[i].type <= E_BFLM && abs(((en[i].b.x >> FXS) + 13) - (camx + 128)) < 200)
    { for (int k = 0; k < 5; k++) rect(88 + k * 16, 18, 14, 5, k < en[i].hp ? C_RED : CRGB(8, 2, 2)); text(100, 25, "BOSS", C_WHITE); break; }
    if (pmsg_t > 0) { rect(0, 78, 256, 20, CRGB(1, 1, 4)); textc(128, 84, pmsg, C_WHITE); }
}

// ---- editor
static int edit_ver, ed_ver_seen = -1, ed_item, ex, ey, hand_t, hand_o, hand_fc, hand_fr, hand_on, last_c = -1, last_r = -1, has_und; static u8 und_t[LH][LW], und_o[LH][LW]; static char emsg[28]; static int emsg_t;
static void say_e(const char *s, int t) { strncpy(emsg, s, 27); emsg[27] = 0; emsg_t = t; }
#define VX0 2
#define VY0 12
static int cell_at(int x, int y, int *c, int *r) { if (x < VX0 || x >= VX0 + 252 || y < VY0 || y >= VY0 + 120) return 0; *c = ex + (x - VX0) / 12; *r = ey + (y - VY0) / 12; return *c < LW && *r < LH; }
static void snapshot(void) { memcpy(und_t, W.t, sizeof und_t); memcpy(und_o, W.o, sizeof und_o); has_und = 1; }
static int is_boss(int o) { return o >= O_BHOP; }
static int put_tile(int c, int r, int id)
{
    edit_ver++;
    if (id == T_START) for (int rr_ = 0; rr_ < LH; rr_++) for (int cc = 0; cc < LW; cc++) if (W.t[rr_][cc] == T_START) W.t[rr_][cc] = T_AIR;
    if (solid_t(id) || id == T_START || id == T_GOAL) W.o[r][c] = 0;
    W.t[r][c] = id; W.cleared = 0; return 1;
}
static int put_obj(int c, int r, int id)
{
    edit_ver++;
    if (solid_t(W.t[r][c]) || W.t[r][c] == T_START || W.t[r][c] == T_GOAL) return 0;
    if (is_boss(id)) for (int rr_ = 0; rr_ < LH; rr_++) for (int cc = 0; cc < LW; cc++) if (is_boss(W.o[rr_][cc])) W.o[rr_][cc] = 0;
    W.o[r][c] = id; W.cleared = 0; return 1;
}
static void paint(int c, int r)
{
    const Item *it = &ITEMS[ed_item];
    if (it->kind == K_TILE) { if (W.t[r][c] != it->id || W.o[r][c]) put_tile(c, r, it->id); }
    else if (it->kind == K_OBJ) { if (W.o[r][c] != it->id) put_obj(c, r, it->id); }
    else if (it->kind == K_ERASE) { if (W.t[r][c] || W.o[r][c]) { edit_ver++; W.t[r][c] = 0; W.o[r][c] = 0; W.cleared = 0; } }
}
static void stroke(int c, int r)
{
    int n = abs(c - last_c) > abs(r - last_r) ? abs(c - last_c) : abs(r - last_r);
    if (last_c < 0 || n == 0) { paint(c, r); }
    else for (int i = 1; i <= n; i++) paint(last_c + (c - last_c) * i / n, last_r + (r - last_r) * i / n);
    last_c = c; last_r = r;
}
static void edit_scroll(int dc, int dr)
{
    edit_ver++;
    ex += dc; ey += dr; if (ex < 0) ex = 0; if (ex > LW - 21) ex = LW - 21; if (ey < 0) ey = 0; if (ey > LH - 10) ey = LH - 10;
}
static int do_save(void)
{
    if (!valid_level(&W)) { say_e("NEED START + GOAL", 100); return 0; }
    W.used = 1; S[sel] = W; int was = unlocked;
    if (!unlocked && nused() >= 4) { unlocked = 1; ban_t = 260; jt = 60; }
    save_all(); say_e(unlocked && !was ? "SAVED! NEW HERO!" : "SAVED", 90); return 1;
}
static const char *BARN[5] = { "PLAY", "WORLD", "UNDO", "SAVE", "MENU" };
static void edit_update(void)
{
    int c, r;
    if (emsg_t > 0) emsg_t--; if (discard_t > 0) discard_t--;
    if (kh_ & KEY_LEFT) edit_scroll(-1, 0); if (kh_ & KEY_RIGHT) edit_scroll(1, 0); if (kd_ & KEY_UP) edit_scroll(0, -1); if (kd_ & KEY_DOWN) edit_scroll(0, 1);
    if (kh_ & KEY_L) edit_scroll(-3, 0); if (kh_ & KEY_R) edit_scroll(3, 0);
    if (kd_ & KEY_START) { if (valid_level(&W)) begin_play(&W, 0); else say_e("NEED START + GOAL", 100); return; }
    if (pdown)
    {
        for (int i = 0; i < 5; i++) if (hit(i * 51, 0, 50, 11, tx_, ty_))
        {
            ui_tap();
            if (i == 0) { if (valid_level(&W)) begin_play(&W, 0); else say_e("NEED START + GOAL", 100); }
            else if (i == 1) { W.theme = (W.theme + 1) % TH_N; W.cleared = 0; edit_ver++; say_e(TH[W.theme].name, 60); }
            else if (i == 2) { if (has_und) { edit_ver++; static u8 tt[LH][LW], to[LH][LW]; memcpy(tt, W.t, sizeof tt); memcpy(to, W.o, sizeof to); memcpy(W.t, und_t, sizeof tt); memcpy(W.o, und_o, sizeof to); memcpy(und_t, tt, sizeof tt); memcpy(und_o, to, sizeof to); say_e("UNDONE (TAP AGAIN: REDO)", 60); } }
            else if (i == 3) do_save();
            else { if (valid_level(&W)) { do_save(); mode = M_MENU; } else if (discard_t > 0) { mode = M_MENU; } else { say_e("TAP MENU AGAIN TO DISCARD", 120); discard_t = 120; } }
            return;
        }
        if (ty_ >= 132 && ty_ < 142) { ex = tx_ * LW / 256 - 10; edit_scroll(0, 0); hand_on = 0; return; }
        if (ty_ >= 142 && ty_ < 182) { int col = (tx_ - 8) / 20, row = (ty_ - 142) / 20, k = row * 12 + col; if (tx_ >= 8 && col < 12 && k < NITEM) { ed_item = k; ui_tap(); } return; }
        if (cell_at(tx_, ty_, &c, &r))
        {
            snapshot(); last_c = last_r = -1; hand_on = 0;
            if (ITEMS[ed_item].kind == K_HAND)
            {
                if (W.o[r][c]) { hand_o = W.o[r][c]; hand_t = 0; W.o[r][c] = 0; hand_on = 1; }
                else if (W.t[r][c]) { hand_t = W.t[r][c]; hand_o = 0; W.t[r][c] = 0; hand_on = 1; }
                hand_fc = c; hand_fr = r;
            }
            else stroke(c, r);
        }
    }
    else if (pheld)
    {
        if (ty_ >= 132 && ty_ < 142 && !hand_on) { ex = tx_ * LW / 256 - 10; edit_scroll(0, 0); }
        else if (cell_at(tx_, ty_, &c, &r) && ITEMS[ed_item].kind != K_HAND && last_c >= 0) stroke(c, r);
    }
    else if (prel && hand_on)
    {
        int ok = 0; hand_on = 0;
        if (cell_at(lastx, lasty, &c, &r)) { if (hand_o) ok = put_obj(c, r, hand_o); else ok = put_tile(c, r, hand_t); }
        if (!ok) { if (hand_o) W.o[hand_fr][hand_fc] = hand_o; else W.t[hand_fr][hand_fc] = hand_t; }
    }
    if (prel) last_c = last_r = -1;
}
static void draw_icon(const Item *it, int x, int y)
{
    reveal = 1;
    if (it->kind == K_TILE) { rect(x, y, 16, 16, TH[W.theme].sky2); draw_tile(it->id, x, y, 16, W.theme, 0); }
    else if (it->kind == K_OBJ) { rect(x, y, 16, 16, TH[W.theme].sky2); if (it->id >= O_BHOP) draw_obj(it->id, x, y, 16, 1, 0); else draw_obj(it->id, x, y, 16, 1, 0); }
    else if (it->kind == K_ERASE) { rect(x, y, 16, 16, CRGB(6, 2, 2)); for (int i = 2; i < 14; i++) { px(x + i, y + i, C_RED); px(x + 15 - i, y + i, C_RED); px(x + i + 1, y + i, C_RED); px(x + 14 - i, y + i, C_RED); } }
    else { rect(x, y, 16, 16, CRGB(3, 6, 10)); disc(x + 8, y + 9, 5, C_ACC); rect(x + 6, y + 1, 4, 6, C_ACC); rect(x + 3, y + 4, 3, 5, C_ACC); }
}
static void draw_edit_bottom(void)
{
    fb = botb; rect(0, 0, 256, 192, C_BG); reveal = 1;
    for (int i = 0; i < 5; i++) { rect(i * 51, 0, 50, 11, i == 3 ? CRGB(3, 12, 5) : C_BTN); textc(i * 51 + 25, 2, BARN[i], C_WHITE); }
    grad(VY0, VY0 + 120, TH[W.theme].sky1, TH[W.theme].sky2);
    for (int j = 0; j < 10; j++) for (int i = 0; i < 21; i++)
    {
        int c = ex + i, r = ey + j, x = VX0 + i * 12, y = VY0 + j * 12, t = W.t[r][c];
        if (t) draw_tile(t, x, y, 12, W.theme, 0); else px(x, y, CRGB(20, 20, 26));
        if (W.theme == TH_FORT && r == LH - 1 && !t) rect(x, y + 4, 12, 8, CRGB(28, 10, 2));
    }
    for (int j = 0; j < 10; j++) for (int i = 0; i < 21; i++) { int o = W.o[ey + j][ex + i]; if (!o) continue; int x = VX0 + i * 12, y = VY0 + j * 12; if (o >= O_BHOP) draw_obj(o, x - 6, y - 12, 24, 1, 0); else draw_obj(o, x, y, 12, 1, 0); }
    if (hand_on && pheld) { if (hand_o) draw_obj(hand_o, tx_ - 6, ty_ - 6, 12, 1, 0); else draw_tile(hand_t, tx_ - 6, ty_ - 6, 12, W.theme, 0); }
    // minimap / scroll bar
    rect(0, 132, 256, 9, CRGB(1, 1, 3));
    for (int x = 0; x < 256; x++) { int c = x * LW / 256; for (int rr_ = 0; rr_ < 6; rr_++) { int t = W.t[rr_ * 2][c] | W.t[rr_ * 2 + 1][c]; int o = W.o[rr_ * 2][c] | W.o[rr_ * 2 + 1][c]; if (t || o) px(x, 133 + rr_ + (rr_ > 5), o ? C_RED : t == T_GOAL ? C_WHITE : t == T_START ? C_GRN : solid_t(t) ? CRGB(14, 12, 8) : C_GOLD); } }
    frame(ex * 256 / LW, 132, 21 * 256 / LW + 1, 9, C_ACC);
    for (int k = 0; k < NITEM; k++)
    {
        int col = k % 12, row = k / 12, x = 8 + col * 20, y = 142 + row * 20;
        rect(x, y, 20, 20, k == ed_item ? CRGB(10, 10, 4) : C_BTN); draw_icon(&ITEMS[k], x + 2, y + 2); frame(x, y, 20, 20, k == ed_item ? C_GOLD : CRGB(2, 2, 6));
    }
    rect(0, 183, 256, 9, CRGB(1, 1, 3)); if (emsg_t > 0) text(4, 184, emsg, C_GOLD); else text(4, 184, ITEMS[ed_item].name, C_WHITE);
    reveal = 0;
}
static void draw_edit_top(void)
{
    int cx = (ex + 10) * 16 - 128; if (cx < 0) cx = 0; if (cx > LW * 16 - 256) cx = LW * 16 - 256;
    fb = TOPFB; reveal = 1; draw_world(cx, W.t, W.theme); draw_static_objs(cx, W.o); reveal = 0;
    frame(ex * 16 - cx, ey * 16, 21 * 16 > 256 ? 255 - (ex * 16 - cx > 0 ? ex * 16 - cx : 0) : 21 * 16, 10 * 16 > 192 - ey * 16 ? 192 - ey * 16 : 160, CRGB(31, 31, 8));
    char b[40]; sprintf(b, "%s  LEVEL %d%s", TH[W.theme].name, sel + 1, W.cleared ? "  CLEARED" : ""); rect(0, 0, 256, 11, CRGB(1, 1, 4)); text(4, 2, b, C_WHITE);
    if (ban_t > 0) { rect(20, 70, 216, 50, CRGB(2, 2, 8)); frame(20, 70, 216, 50, C_GOLD); textc(128, 78, "NEW CHARACTER UNLOCKED", C_GOLD); textc(128, 94, hname[1], C_WHITE); draw_hero(120, 102, 16, 16, 0, 1, 0, 0); }
}

// ---- menu
static void draw_menu_top(void)
{
    fb = TOPFB; draw_bg(gfrm, TH_MEADOW);
    for (int x = 0; x < 256; x += 16) draw_tile(T_GROUND, x, 176, 16, TH_MEADOW, 0), draw_tile(T_GROUND, x, 160 + 16 * 0, 16, TH_MEADOW, 0);
    textc(128, 18, "NOTAREAL GAME STUDIOS", C_WHITE);
    bigtext(128 - 6 * 8 * 2 - 8, 34, "SOMARI", 3, CRGB(31, 8, 6)); bigtext(128 - 5 * 8 * 2 + 4, 62, "MAKER", 3, CRGB(31, 24, 4));
    draw_hero(60, 104, 48, 48, ((gfrm >> 3) & 1) ? 1 : 2, 0, 0, 0);
    if (unlocked) draw_hero(150, 104, 48, 48, ((gfrm >> 3) & 1) ? 2 : 1, 1, 1, 0); else { rect(150, 104, 48, 48, CRGB(2, 2, 6)); bigtext(162, 112, "?", 4, C_GREY); }
    textc(84, 154, hname[0], hero_sel == 0 ? C_GOLD : C_WHITE); textc(174, 154, unlocked ? hname[1] : "LOCKED", hero_sel == 1 ? C_GOLD : C_GREY);
    if (ban_t > 0) { rect(20, 80, 216, 40, CRGB(2, 2, 8)); frame(20, 80, 216, 40, C_GOLD); textc(128, 88, "NEW CHARACTER UNLOCKED", C_GOLD); textc(128, 102, hname[1], C_WHITE); }
}
static void draw_menu_bottom(void)
{
    char b[40]; fb = botb; rect(0, 0, 256, 192, C_BG); textc(128, 6, "YOUR LEVELS", C_ACC); if (!saveok) text(200, 6, "NO SD", C_RED);
    for (int i = 0; i < NSLOT; i++)
    {
        int x = 6 + (i & 3) * 62, y = 20 + (i >> 2) * 54; rect(x, y, 58, 50, i == sel ? CRGB(8, 8, 3) : C_BTN); frame(x, y, 58, 50, i == sel ? C_GOLD : CRGB(2, 2, 6));
        if (S[i].used)
        {
            const Theme *T = &TH[S[i].theme]; rect(x + 3, y + 3, 52, 24, T->sky1);
            for (int c = 0; c < 52; c++) for (int r = 0; r < 12; r++) { int t = S[i].t[r][c * LW / 52]; if (t) px(x + 3 + c, y + 3 + r * 2, solid_t(t) ? T->gtop : t == T_GOAL ? C_WHITE : C_GOLD), px(x + 3 + c, y + 4 + r * 2, solid_t(t) ? T->gnd : t == T_GOAL ? C_WHITE : C_GOLD); }
            sprintf(b, "LEVEL %d", i + 1); textc(x + 29, y + 30, b, C_WHITE); textc(x + 29, y + 40, S[i].cleared ? "CLEARED" : TH[S[i].theme].name, S[i].cleared ? C_GRN : C_GREY);
        }
        else { textc(x + 29, y + 16, "EMPTY", C_GREY); sprintf(b, "SLOT %d", i + 1); textc(x + 29, y + 32, b, CRGB(8, 8, 12)); }
    }
    rect(6, 132, 78, 20, CRGB(5, 12, 5)); textc(45, 138, "BUILD", C_WHITE);
    rect(90, 132, 78, 20, S[sel].used ? CRGB(5, 12, 5) : CRGB(3, 3, 6)); textc(129, 138, "PLAY", S[sel].used ? C_WHITE : C_GREY);
    rect(174, 132, 76, 20, confirm_t > 0 ? CRGB(14, 3, 3) : CRGB(8, 3, 3)); textc(212, 138, confirm_t > 0 ? "SURE?" : "ERASE", C_WHITE);
    sprintf(b, "HERO: %s", unlocked ? hname[hero_sel] : hname[0]); rect(6, 158, 244, 16, C_BTN); textc(128, 162, b, unlocked ? C_GOLD : C_WHITE);
    if (unlocked) text(190, 162, "TAP", C_GREY); else { sprintf(b, "BUILD %d MORE TO UNLOCK 2ND HERO", 4 - nused() > 0 ? 4 - nused() : 0); textc(128, 180, b, C_GREY); }
    sprintf(b, "%d/8 BUILT", nused()); if (unlocked) textc(128, 180, b, C_GREY);
}
static void menu_update(void)
{
    if (confirm_t > 0) confirm_t--;
    if (kd_ & KEY_RIGHT) sel = (sel + 1) % NSLOT; if (kd_ & KEY_LEFT) sel = (sel + NSLOT - 1) % NSLOT; if (kd_ & KEY_DOWN) sel = (sel + 4) % NSLOT; if (kd_ & KEY_UP) sel = (sel + 4) % NSLOT;
    int build = (kd_ & KEY_X) != 0, play = 0, erase = 0, herob = (kd_ & KEY_Y) != 0;
    if (kd_ & KEY_A) { if (S[sel].used) play = 1; else build = 1; }
    if (pdown)
    {
        for (int i = 0; i < NSLOT; i++) if (hit(6 + (i & 3) * 62, 20 + (i >> 2) * 54, 58, 50, tx_, ty_)) { if (sel == i && S[i].used) play = 0; sel = i; ui_tap(); }
        if (hit(6, 132, 78, 20, tx_, ty_)) build = 1; if (hit(90, 132, 78, 20, tx_, ty_)) play = 1; if (hit(174, 132, 76, 20, tx_, ty_)) erase = 1; if (hit(6, 158, 244, 16, tx_, ty_)) herob = 1;
    }
    if (herob) { if (unlocked) { hero_sel ^= 1; save_all(); ui_tap(); } else ban_t = 0; }
    if (build) { if (S[sel].used) W = S[sel]; else new_level(&W, 0); edit_ver++; ex = 0; ey = LH - 10; has_und = 0; emsg_t = 0; mode = M_EDIT; ui_tap(); }
    else if (play && S[sel].used) { begin_play(&S[sel], 1); }
    if (erase) { if (confirm_t > 0 && S[sel].used) { memset(&S[sel], 0, sizeof(Slot)); save_all(); confirm_t = 0; } else if (S[sel].used) confirm_t = 90; }
}

// ---- play wrapper (bottom screen panel + stop)
static void draw_play_bottom(void)
{
    char b[40]; fb = botb; rect(0, 0, 256, 192, C_BG); textc(128, 10, play_from ? "PLAYING" : "TEST PLAY", C_ACC);
    sprintf(b, "%s   COINS %02d   %s", hname[phero], P.coins, P.pw == 2 ? "BOLT" : P.pw == 1 ? "BIG" : "SMALL"); textc(128, 24, b, C_WHITE);
    rect(0, 44, 256, 38, TH[ptheme].sky1);
    for (int x = 0; x < 256; x++) { int c = x * LW / 256; for (int r = 0; r < LH; r++) { int t = pt[r][c]; if (t) px(x, 46 + r * 3, solid_t(t) ? TH[ptheme].gtop : t == T_GOAL ? C_WHITE : C_GOLD); if (t) px(x, 47 + r * 3, solid_t(t) ? TH[ptheme].gnd : C_GOLD); } }
    rect(((P.b.x >> FXS) * 256 / (LW * 16)) - 1, 44, 3, 38, C_RED);
    frame(camx * 256 / (LW * 16), 44, 256 * 256 / (LW * 16), 38, C_ACC);
    rect(70, 130, 116, 34, CRGB(8, 3, 3)); frame(70, 130, 116, 34, C_WHITE); textc(128, 143, "STOP", C_WHITE);
    text(8, 176, "D-PAD MOVE  A JUMP  B RUN/BOLT", C_GREY);
}
static void play_update(int steps)
{
    if ((kd_ & KEY_SELECT) || (pdown && hit(70, 130, 116, 34, tx_, ty_))) { mode = play_from ? M_MENU : M_EDIT; return; }
    world_update(kh_, kd_); for (int i = 1; i < steps && mode == M_PLAY && !play_clear; i++) world_update(kh_, 0);
    if (play_clear)
    {
        if (play_from) { S[sel].cleared = 1; save_all(); mode = M_MENU; } else { W.cleared = 1; mode = M_EDIT; say_e("CLEARED! SAVE TO KEEP", 150); }
    }
}

int main(int argc, char **argv)
{
    int splash_t = 0, last_vbl = 0;
    defaultExceptionHandler(); powerOn(POWER_ALL_2D); lcdMainOnTop();
    videoSetMode(MODE_5_2D); videoSetModeSub(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG_0x06000000); vramSetBankB(VRAM_B_MAIN_BG_0x06020000); vramSetBankC(VRAM_C_SUB_BG);
    int b1 = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0), b2 = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); topv = bgGetGfxPtr(b1); botv = bgGetGfxPtr(b2); tbuf[0] = topv; tbuf[1] = (u16 *)0x06020000; irqSet(IRQ_VBLANK, vbl_isr); irqEnable(IRQ_VBLANK);
    for (int i = 0; i < 60; i++) { swiWaitForVBlank(); snd_input(); } snd_master(110);
    save_path(argc, argv); saveok = savepath[0] && fatInitDefault(); load_mkhr(); load_all();
    mode = M_SPLASH; new_level(&W, 0);
    for (;;)
    {
        cpuStartTiming(3); touchPosition t; int was = pheld; snd_input(); scanKeys(); kh_ = keysHeld(); kd_ = keysDown(); touchRead(&t); gfrm++;
        pheld = (kh_ & KEY_TOUCH) ? 1 : 0; pdown = pheld && !was; prel = !pheld && was;
        if (pheld) { tx_ = t.px; ty_ = t.py; lastx = tx_; lasty = ty_; } else if (!prel) { tx_ = -50; ty_ = -50; } else { tx_ = lastx; ty_ = lasty; }
        for (int c = 8; c < 16; c++) if (kill_at[c] && gfrm >= kill_at[c]) { snd_stop(c); kill_at[c] = 0; }
        jingle_tick(); if (ban_t > 0) ban_t--;
        int vsteps = vbl_count - last_vbl; last_vbl = vbl_count; if (vsteps < 1) vsteps = 1; if (vsteps > 3) vsteps = 3;
        int drawt = 0, drawb = 0, any = pheld || prel || kh_ || kd_;
        static int lastmode = -1, lastsig = -1, lastbt = -1; int fresh = mode != lastmode; lastmode = mode;
        switch (mode)
        {
        case M_SPLASH: if (fresh) { dmaCopy(splash_bin, TOPFB, 98304); fb = botb; rect(0, 0, 256, 192, C_BG); textc(128, 90, "SOMARI MAKER", C_GOLD); textc(128, 106, "TOUCH TO START", C_WHITE); drawt = drawb = 1; }
            if (++splash_t > 240 || pdown || (kd_ & (KEY_A | KEY_START))) mode = M_MENU; break;
        case M_MENU: menu_update(); if (mode == M_MENU) { int sig = sel + confirm_t * 16 + unlocked * 4096 + hero_sel * 8192 + nused() * 65536 + (ban_t > 0) * 1048576;
                if (fresh || any || sig != lastsig) { draw_menu_bottom(); drawb = 1; } if (fresh || any || (gfrm & 7) == 0 || ban_t > 0 || sig != lastsig) { draw_menu_top(); drawt = 1; } lastsig = sig; } break;
        case M_EDIT: edit_update(); if (mode == M_EDIT) {
                if (fresh || edit_ver != ed_ver_seen || ban_t > 0 || lastbt > 0) { draw_edit_top(); drawt = 1; ed_ver_seen = edit_ver; } lastbt = ban_t;
                if (fresh || any || emsg_t > 0 || emsg_t != -1 && lastsig != 7777) { draw_edit_bottom(); drawb = 1; } lastsig = emsg_t > 0 ? 7777 : -1; } break;
        case M_PLAY: { int t0_ = cpuGetTiming(); play_update(vsteps); dbg_t_logic = cpuGetTiming() - t0_; if (mode == M_PLAY) { draw_play_top(); drawt = 1; if (fresh || pdown || prel || (gfrm % 12) == 0) { int t1_ = cpuGetTiming(); draw_play_bottom(); dbg_t_bot = cpuGetTiming() - t1_; drawb = 1; } } } break;
        }
        if (mode == M_MENU && (pdown || (kd_ & (KEY_A | KEY_X | KEY_Y)))) { /* menu_update may have switched mode; frame drawn next loop */ }
        if (mode == M_EDIT && !pheld && !prel && 0) {}
        dbg_mode = mode; dbg_px = P.b.x >> FXS; dbg_py = P.b.y >> FXS; dbg_coins = P.coins; dbg_pw = P.pw; dbg_slots = nused(); dbg_unlocked = unlocked; dbg_win = P.win; dbg_bosses = bosses; dbg_dead = P.dead; dbg_item = ed_item; dbg_cleared = (mode == M_EDIT) ? W.cleared : S[sel].cleared; dbg_nlev = sel; dbg_star = P.star; dbg_gfrm = gfrm;
        dbg_t_all = cpuGetTiming(); if (mode == M_PLAY && dbg_t_all > dbg_t_max) dbg_t_max = dbg_t_all;
        swiWaitForVBlank(); if (drawt) { REG_BG3CNT = (REG_BG3CNT & ~(0x1F << 8)) | ((tback ? 8 : 0) << 8); tback ^= 1; } if (drawb) { DC_FlushRange(botb, sizeof botb); dmaCopy(botb, botv, sizeof botb); }
    }
}
