// NOTAREAL Game Studio - DS rail shooter engine ("CORRIDOR PATROL").
// The camera rides down a corridor drawn in perspective on the bottom screen, so the stylus can aim.
// Hostiles step out of the doorways, tick down an aiming telegraph, then shoot back. Aim with the
// stylus or the d-pad, fire with A or a tap, reload with R or the reload box. Three waves, then a boss.
// Data: the optional "RAIL" section of the NRGDATA1 block:
//   0..23 title | 24 waves | 25 hostiles per wave | 26 shots to kill a hostile | 27 magazine
//   28 reload (x4 frames) | 29 telegraph frames | 30 boss hp (x2) | 31 difficulty (10 = normal)
//   32 accent | 34 wall | 36 floor | 38 hostile colour (u16 RGB15 each)
// Without the section the engine plays its defaults, so a bare ROM is still a finished game.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"

extern const unsigned char nr_gamedata[];
void snd_input(void);
void rail_psg(int ch, int duty, int hz, int vol, int pan);
void rail_noise(int hz, int vol);

static const NrgHeader *H;
static const u8 *sec(const char *id, u32 *size)
{
    for (u32 i = 0; i < H->count; i++)
        if (!memcmp(H->sec[i].id, id, 4)) {
            if (size) *size = H->sec[i].size;
            return (const u8 *)H + H->sec[i].off;
        }
    if (size) *size = 0;
    return 0;
}

/* ---- screens: the corridor on the touch screen, the status panel on the top ---- */
#define W 256
#define HGT 192
static u16 *gfx, *hudfb;
static u16 game[W * HGT], hud[W * HGT];
static u16 *dst = game;
static u32 kd, kh;
static touchPosition tp;
static int frame;

static void input(void) { snd_input(); scanKeys(); kd = keysDown(); kh = keysHeld(); touchRead(&tp); }
static void wait_frame(void)
{
    ++frame;
    swiWaitForVBlank();
    dmaCopy(game, gfx, W * HGT * 2);
    if ((frame & 3) == 0) dmaCopy(hud, hudfb, W * HGT * 2);
    input();
}
static void px(int x, int y, u16 c) { if ((unsigned)x < W && (unsigned)y < HGT) dst[y * W + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > W ? W : x + w, y0 = y < 0 ? 0 : y, y1 = y + h > HGT ? HGT : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) dst[j * W + i] = c;
}
static void disc(int cx, int cy, int r, u16 c)
{
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r) px(cx + x, cy + y, c);
}
static void line(int x0, int y0, int x1, int y1, u16 c)
{
    int dx = x1 - x0, dy = y1 - y0, sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int err = dx - dy;
    for (;;) {
        px(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}
/* a 3x5 font, so the engine carries no font asset; sc scales each pixel */
static const char *GLY[37] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111",
    "010101111101101", "110101110101110", "011100100100011", "110101101101110", "111100110100111",
    "111100110100100", "011100101101011", "101101111101101", "111010010010111", "001001001101111",
    "101101110101101", "100100100100111", "101111111101101", "101111111111101", "010101101101010",
    "111101111100100", "010101101111011", "111101110101101", "011100010001110", "111010010010010",
    "101101101101111", "101101101010010", "101101111111101", "101101010101101", "101101010010010",
    "111001010100111", " " /* space */ };
static void texts(int x, int y, const char *s, u16 c, int sc)
{
    for (; *s; s++, x += 4 * sc) {
        char ch = *s; int g;
        if (ch == ' ') continue;
        if (ch >= '0' && ch <= '9') g = ch - '0';
        else if (ch >= 'A' && ch <= 'Z') g = 10 + ch - 'A';
        else if (ch >= 'a' && ch <= 'z') g = 10 + ch - 'a';
        else if (ch == '-') { rect(x, y + 2 * sc, 3 * sc, sc, c); continue; }
        else if (ch == ':') { rect(x + sc, y + sc, sc, sc, c); rect(x + sc, y + 3 * sc, sc, sc, c); continue; }
        else if (ch == '/') { px(x + 2 * sc, y, c); px(x + 2 * sc, y + sc, c); px(x + sc, y + 2 * sc, c); px(x, y + 3 * sc, c); px(x, y + 4 * sc, c); continue; }
        else if (ch == '!') { rect(x + sc, y, sc, 3 * sc, c); px(x + sc, y + 4 * sc, c); continue; }
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (b[j * 3 + i] == '1') rect(x + i * sc, y + j * sc, sc, sc, c);
    }
}
static void text(int x, int y, const char *s, u16 c) { texts(x, y, s, c, 1); }
static void ctext(int y, const char *s, u16 c, int sc) { texts((W - (int)strlen(s) * 4 * sc) / 2, y, s, c, sc); }

/* colours: RGB15 words from the data section, shaded by distance */
static u16 accent, wallc, floorc, ceilc, hc, darkc;
static u16 shade(u16 c, int f)
{
    if (f < 1) f = 1;
    if (f > 16) f = 16;
    int r = (c & 31) * f >> 4, g = ((c >> 5) & 31) * f >> 4, b = ((c >> 10) & 31) * f >> 4;
    return RGB15(r, g, b) | BIT(15);
}

/* ---- the corridor ---- */
#define HORIZON 80
#define FOCAL 200
#define EYE 92
#define CEIL 100
#define HALFW 170
#define SPACING 110
#define CAM_SPEED 4
#define DOOR_GAP 330
#define MAXH 18
#define MAXHP 3

/* ---- state ---- */
typedef struct { int z, side, state, t, t0, hp, flash, hide; } Host;   /* state: 0 arriving 1 aiming 2 retreating 3 gone */
static Host hs[MAXH];
static int nh, wave, waves, per, hhp, waveGap, wavePause;
static int mag, reloadFrames, tele, bossHpMax, diff;
static int hp, ammo, reloading, reloadT, score, shots, hits, kills, camz;
static int cx = 128, cy = 96, banner, dmgflash, phase, muzzle, hitmark;
static int bossOn, bossHp, bossT, bossFlash;
static char title[25];

static void load(void)
{
    u32 sz = 0; const u8 *p = sec("RAIL", &sz);
    memset(title, 0, sizeof title); strcpy(title, "CORRIDOR PATROL");
    waves = 3; per = 4; hhp = 2; mag = 6; reloadFrames = 45; tele = 50; bossHpMax = 24; diff = 10;
    accent = RGB15(31, 26, 8) | BIT(15);
    wallc = RGB15(7, 7, 9) | BIT(15);
    floorc = RGB15(9, 7, 6) | BIT(15);
    ceilc = RGB15(5, 5, 7) | BIT(15);
    hc = RGB15(31, 10, 10) | BIT(15);
    darkc = RGB15(2, 2, 3) | BIT(15);
    if (p && sz >= 40) {
        memcpy(title, p, 24);
        if (p[24]) waves = p[24];
        if (p[25]) per = p[25];
        if (p[26]) hhp = p[26];
        if (p[27]) mag = p[27];
        if (p[28]) reloadFrames = p[28] * 4;
        if (p[29]) tele = p[29];
        if (p[30]) bossHpMax = p[30] * 2;
        if (p[31]) diff = p[31];
        accent = (p[32] | p[33] << 8) | BIT(15); wallc = (p[34] | p[35] << 8) | BIT(15);
        floorc = (p[36] | p[37] << 8) | BIT(15); hc = (p[38] | p[39] << 8) | BIT(15);
    }
    title[24] = 0;
    if (waves < 1) waves = 1;
    if (waves > 6) waves = 6;
    if (per < 1) per = 1;
    if (per > MAXH) per = MAXH;
    if (hhp < 1) hhp = 1;
    if (hhp > 6) hhp = 6;
    if (mag < 1) mag = 1;
    if (mag > 9) mag = 9;
    if (reloadFrames < 12) reloadFrames = 12;
    if (reloadFrames > 240) reloadFrames = 240;
    if (tele < 12) tele = 12;
    if (tele > 120) tele = 120;
    if (diff < 3) diff = 3;
    if (diff > 20) diff = 20;
}

static void spawn_wave(void)
{
    int i;
    nh = per > MAXH ? MAXH : per;
    for (i = 0; i < nh; i++) {
        Host *h = &hs[i];
        int door = camz / DOOR_GAP + 3 + (i % 6);
        h->z = door * DOOR_GAP;
        h->side = (door & 1) ? -1 : 1;      /* the doorway the hostile is standing in */
        h->state = 0; h->hp = hhp; h->t = 0; h->t0 = 1; h->flash = 0; h->hide = 0;
    }
    banner = 70;
}
static void reset(void)
{
    hp = MAXHP; ammo = mag; reloading = 0; reloadT = 0; score = 0; shots = hits = kills = 0;
    camz = 0; wave = 0; waveGap = 0; wavePause = 30;
    bossOn = bossHp = bossT = bossFlash = 0;
    phase = 0; banner = 90; dmgflash = 0; muzzle = 0; hitmark = 0; cx = 128; cy = 96; nh = 0;
    spawn_wave();
}

/* ---- projection ---- */
static void door_geom(int k, int *x, int *y, int *w, int *h)
{
    int d = k * DOOR_GAP - camz, sc, wall, side;
    if (d < 40) d = 40;
    sc = (FOCAL * 256) / d;
    wall = (HALFW * FOCAL) / d;
    side = (k & 1) ? -1 : 1;
    *w = (70 * sc) >> 8;
    *h = (120 * sc) >> 8;
    *x = (128 + side * wall) - (side > 0 ? *w : 0);
    *y = HORIZON + ((24 * sc) >> 8) - *h;
}
static void host_box(Host *o, int *x, int *y, int *w, int *h)
{
    int d = o->z - camz;
    if (d < 40) d = 40;
    int sc = (FOCAL * 256) / d, wall = (HALFW * FOCAL) / d;
    int ww = (54 * sc) >> 8, hh = (86 * sc) >> 8;
    int base = HORIZON + ((26 * sc) >> 8);
    if (ww < 3) ww = 3;
    if (hh < 5) hh = 5;
    *w = ww; *h = hh;
    *x = 128 + o->side * (wall - (34 * FOCAL) / d) - ww / 2;
    *y = base - hh;
}
static void boss_box(int *x, int *y, int *w, int *h)
{
    int sc = (FOCAL * 256) / 760;
    *w = (150 * sc) >> 8; *h = (150 * sc) >> 8;
    *x = 128 - *w / 2;
    *y = HORIZON + ((30 * sc) >> 8) - *h;
}

/* ---- rules ---- */
static void start_reload(void)
{
    if (reloading || ammo == mag || phase) return;
    reloading = 1; reloadT = reloadFrames;
    rail_psg(13, 2, 240, 40, 64);
}
static void fire_at_player(void)
{
    if (phase) return;
    if (hp > 0) hp--;
    dmgflash = 14;
    rail_noise(1400, 70);
    if (hp <= 0) { hp = 0; phase = 2; }
}
static void shoot(void)
{
    int i, x, y, w, h, got = -1, bd = 1 << 20, bossAim = 0;
    if (phase || reloading) return;
    if (ammo <= 0) { start_reload(); return; }
    ammo--; shots++; muzzle = 5;
    rail_psg(12, 2, 1250, 56, 64);
    if (bossOn && bossHp > 0) {
        boss_box(&x, &y, &w, &h);
        if (cx >= x && cx < x + w && cy >= y && cy < y + h) bossAim = 1;
    }
    if (!bossAim)
        for (i = 0; i < nh; i++) {
            Host *o = &hs[i]; int d = o->z - camz;
            if (o->state == 3 || d < 30 || d > 1900) continue;
            host_box(o, &x, &y, &w, &h);
            if (cx >= x && cx < x + w && cy >= y && cy < y + h && d < bd) { bd = d; got = i; }
        }
    if (bossAim) {
        bossHp--; bossFlash = 8; hits++; score += 120; hitmark = 5;
        rail_psg(13, 2, 1700, 60, 64);
        if (bossHp <= 0) { bossHp = 0; bossT = 90; kills++; score += 900; rail_noise(700, 70); }
    } else if (got >= 0) {
        Host *o = &hs[got];
        o->hp--; o->flash = 6; hits++; score += 60; hitmark = 5;
        rail_psg(13, 2, 1500, 56, 64);
        if (o->hp <= 0) { o->state = 3; kills++; score += 150; rail_noise(800, 50); }
    }
}
static void start_boss(void)
{
    int i;
    bossOn = 1; bossHp = bossHpMax; bossT = 80; bossFlash = 0; banner = 100;
    for (i = 0; i < nh; i++) hs[i].state = 3;
    rail_psg(13, 2, 160, 70, 64);
}
static void boss_step(void)
{
    if (bossFlash) bossFlash--;
    if (bossHp <= 0) {
        if (bossT > 0 && --bossT == 0) { phase = 1; score += 2000; }
        return;
    }
    if (--bossT <= 0) {
        fire_at_player();
        bossT = 130 - diff * 5;
        if (bossT < 60) bossT = 60;
    }
}
static void update(void)
{
    int i, busy = 0;
    if (phase) { if (kd & KEY_START) reset(); return; }
    if (kh & KEY_R) start_reload();
    camz += CAM_SPEED;
    if (banner) banner--;
    if (dmgflash) dmgflash--;
    if (muzzle) muzzle--;
    if (hitmark) hitmark--;
    if (reloading && --reloadT <= 0) { reloading = 0; ammo = mag; }
    if (bossOn) { boss_step(); return; }
    for (i = 0; i < nh; i++) {
        Host *h = &hs[i];
        int d = h->z - camz;
        if (h->flash) h->flash--;
        if (h->state == 3) continue;
        if (d < 30) { h->state = 3; continue; }                 /* it got past you */
        if (h->state == 0 && d < 1200) {
            h->state = 1;
            h->t = tele * 10 / diff;
            if (h->t < 16) h->t = 16;
            h->t0 = h->t;
            rail_psg(13, 2, 900, 30, 64);
        } else if (h->state == 1) {
            if (--h->t <= 0) { fire_at_player(); h->state = 2; h->hide = 0; }
        } else if (h->state == 2) {
            if (++h->hide > 30) h->state = 3;
        }
        if (h->state < 2) busy = 1;
    }
    if (!busy) {
        if (wavePause > 0) wavePause--;
        else if (wave + 1 < waves) { wave++; spawn_wave(); wavePause = 40; }
        else start_boss();
    }
}

/* ---- drawing ---- */
static void draw_corridor(void)
{
    int y;
    for (y = 0; y < HGT; y++) {
        int dy = y - HORIZON;
        int ad = dy < 0 ? -dy : dy;
        int d = (FOCAL * (dy < 0 ? CEIL : EYE)) / (ad < 1 ? 1 : ad);
        int hw = (HALFW * FOCAL) / d;
        int f = 15 - d * 12 / 2500;
        int stripe = ((camz + d) / SPACING) & 1;
        u16 base = dy < 0 ? ceilc : floorc;
        u16 w = shade(wallc, stripe ? f : f - 2);
        u16 in = shade(base, stripe ? f : f - 2);
        if (hw > W) hw = W;
        rect(0, y, W, 1, w);
        if (128 - hw > 0) rect(0, y, 128 - hw, 1, w);
        if (128 + hw < W) rect(128 + hw, y, W - 128 - hw, 1, w);
        rect(128 - hw, y, hw * 2, 1, in);
        if (dy > 0 && stripe && hw > 8) rect(128 - hw / 14, y, hw / 7, 1, shade(accent, 4 + f / 3));   /* floor markings */
    }
}
static void draw_doors(void)
{
    int k, k0 = camz / DOOR_GAP - 1, k1 = camz / DOOR_GAP + 8;
    for (k = k1; k >= k0; k--) {
        int d = k * DOOR_GAP - camz, x, y, w, h;
        if (d < 40 || d > 2500) continue;
        door_geom(k, &x, &y, &w, &h);
        int f = 15 - d * 11 / 2500;
        rect(x, y, w, h, shade(darkc, f + 4));
        rect(x, y, w, 2, shade(accent, f));
        rect(x, y, 2, h, shade(accent, f));
        rect(x + w - 2, y, 2, h, shade(accent, f));
        rect(x + 3, y + 3, w - 6, 2, shade(0x4208 | BIT(15), f));
    }
}
static void draw_host(Host *o)
{
    int x, y, w, h, head;
    host_box(o, &x, &y, &w, &h);
    int f = 16 - (o->z - camz) * 12 / 2400;
    u16 body = o->flash ? 0xFFFF : shade(hc, f);
    head = h / 4; if (head < 2) head = 2;
    if (o->state == 1) y += (o->t / 6) & 1;
    rect(x, y + head + 1, w, h - head - 1, body);
    rect(x + w / 4, y, w / 2, head, shade(hc, f - 3));
    rect(x + w / 2 - 1, y + head + 2, 2, h / 2, shade(darkc, f));
    if (o->state == 1) {
        u16 hot = (o->t & 8) ? (u16)0xF800 : (u16)0x7C00;
        line(x + w / 2, y + h / 2, 128, HGT - 6, hot);
        rect(x, y - 3, w, 2, 0x4000);
        int p = w * o->t / (o->t0 ? o->t0 : 1);
        if (p > w) p = w;
        rect(x, y - 3, p, 2, 0xF800);
    }
    if (o->flash) {
        rect(x - 1, y - 1, w + 2, 1, 0xFFFF);
        rect(x - 1, y + h, w + 2, 1, 0xFFFF);
    }
}
static void draw_hosts(void)
{
    int i, j, order[MAXH];
    for (i = 0; i < nh; i++) order[i] = i;
    for (i = 1; i < nh; i++) {                        /* farthest first, so near figures overlap far ones */
        int v = order[i];
        j = i - 1;
        while (j >= 0 && hs[order[j]].z < hs[v].z) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
    for (i = 0; i < nh; i++) {
        Host *o = &hs[order[i]];
        int d = o->z - camz;
        if (o->state == 3 || d < 30 || d > 2100) continue;
        draw_host(o);
    }
}
static void draw_boss(void)
{
    int x, y, w, h;
    boss_box(&x, &y, &w, &h);
    u16 plate = bossFlash ? 0xFFFF : shade(hc, 12);
    int core = (bossT < 30) ? (bossT & 4 ? 0xF800 : 0x7C00) : shade(darkc, 14);
    if (bossHp <= 0) plate = shade(darkc, 6);
    rect(x, y + h / 5, w, h - h / 5, plate);                       /* hull */
    rect(x + w / 6, y, w * 2 / 3, h / 4, shade(plate, 15));        /* head plate */
    rect(x - w / 6, y + h / 3, w / 5, h / 3, shade(plate, 13));    /* gun pods */
    rect(x + w + w / 30, y + h / 3, w / 5, h / 3, shade(plate, 13));
    disc(x + w / 2, y + h / 2, w / 7, core);                        /* the weak point */
    if (bossHp > 0 && bossT < 30) line(x + w / 2, y + h / 2, 128, HGT - 6, (bossT & 8) ? 0xF800 : 0x7C00);
}
static void draw_crosshair(void)
{
    int hot = 0;
    if (bossOn && bossHp > 0) {
        int x, y, w, h;
        boss_box(&x, &y, &w, &h);
        if (cx >= x && cx < x + w && cy >= y && cy < y + h) hot = 1;
    }
    for (int i = 0; i < nh; i++) {
        int x, y, w, h;
        if (hs[i].state == 3 || hs[i].z - camz < 30) continue;
        host_box(&hs[i], &x, &y, &w, &h);
        if (cx >= x && cx < x + w && cy >= y && cy < y + h) hot = 1;
    }
    u16 c = hot ? (u16)0xF800 : accent;
    rect(cx - 7, cy, 5, 1, c); rect(cx + 3, cy, 5, 1, c);
    rect(cx, cy - 7, 1, 5, c); rect(cx, cy + 3, 1, 5, c);
    px(cx, cy, c);
    if (muzzle) disc(cx, cy, 4 - (5 - muzzle) / 2, shade(accent, 15));
}
static void draw_reload_box(void)
{
    int x = W - 66, y = HGT - 30, w = 60, h = 22;
    rect(x, y, w, h, shade(darkc, 13));
    rect(x, y, w, 1, accent); rect(x, y + h - 1, w, 1, accent);
    rect(x, y, 1, h, accent); rect(x + w - 1, y, 1, h, accent);
    if (reloading) {
        int p = (reloadFrames - reloadT) * (w - 6) / (reloadFrames ? reloadFrames : 1);
        rect(x + 3, y + h / 2 - 2, p, 4, accent);
    } else text(x + 8, y + 7, ammo ? "RELOAD" : "RELOAD!", ammo ? accent : (u16)0xF800);
}
static void draw_game(void)
{
    int i;
    dst = game;
    draw_corridor();
    draw_doors();
    draw_hosts();
    if (bossOn) draw_boss();
    draw_reload_box();
    draw_crosshair();
    if (dmgflash) {
        u16 r = (dmgflash & 4) ? (u16)0xF800 : (u16)0x7C00;
        rect(0, 0, W, 3, r); rect(0, HGT - 3, W, 3, r);
        rect(0, 0, 3, HGT, r); rect(W - 3, 0, 3, HGT, r);
    }
    if (banner) {
        char b[24];
        if (bossOn) strcpy(b, "WARNING");
        else snprintf(b, sizeof b, "WAVE %d", wave + 1);
        ctext(HGT - 52, b, accent, 2);
    }
    if (phase) {
        char b[40];
        rect(0, 60, W, 74, 0x0000);
        rect(0, 60, W, 1, accent); rect(0, 133, W, 1, accent);
        ctext(68, phase == 1 ? "CORRIDOR CLEAR" : "YOU WERE HIT", phase == 1 ? (u16)0x07E0 : (u16)0xF800, 2);
        snprintf(b, sizeof b, "SCORE %d", score); ctext(88, b, 0xFFFF, 1);
        snprintf(b, sizeof b, "ACCURACY %d", shots ? hits * 100 / shots : 0);
        ctext(100, b, 0xFFFF, 1);
        snprintf(b, sizeof b, "HOSTILES %d", kills); ctext(112, b, 0xFFFF, 1);
        ctext(122, "START: PATROL AGAIN", accent, 1);
        (void)i;
    }
}
static void draw_hud(void)
{
    char b[40];
    int i;
    dst = hud;
    rect(0, 0, W, HGT, shade(0x0421 | BIT(15), 14));
    rect(0, 0, W, 18, shade(darkc, 15));
    text(6, 6, title, accent);
    snprintf(b, sizeof b, "%d", score);
    texts(W - 8 - (int)strlen(b) * 4, 6, b, 0xFFFF, 1);
    for (i = 0; i < MAXHP; i++) {
        rect(8 + i * 12, 26, 9, 9, i < hp ? (u16)0xF800 : shade(darkc, 14));
        rect(8 + i * 12, 26, 9, 1, i < hp ? (u16)0xFC00 : shade(darkc, 15));
    }
    texts(8, 44, "AMMO", 0xFFFF, 1);
    for (i = 0; i < ammo; i++) rect(40 + i * 7, 45, 5, 6, accent);
    if (reloading) {
        int p = (reloadFrames - reloadT) * 90 / (reloadFrames ? reloadFrames : 1);
        rect(40, 45, 90, 6, shade(darkc, 15));
        rect(40, 45, p, 6, accent);
    } else if (ammo == 0) texts(40, 44, "RELOAD", 0xF800, 1);
    snprintf(b, sizeof b, "WAVE %d/%d", wave + 1, waves);
    texts(8, 60, b, 0xFFFF, 1);
    snprintf(b, sizeof b, "HOSTILES %d", kills);
    texts(8, 70, b, shade(0xC618 | BIT(15), 15), 1);
    if (bossOn) {
        texts(8, 84, "BOSS", 0xF800, 1);
        rect(8, 94, 120, 8, shade(darkc, 15));
        rect(8, 94, bossHpMax ? bossHp * 120 / bossHpMax : 0, 8, 0xF800);
    }
    texts(8, 118, "STYLUS OR D-PAD: AIM", shade(0x8410 | BIT(15), 15), 1);
    texts(8, 128, "A OR TAP: FIRE", shade(0x8410 | BIT(15), 15), 1);
    texts(8, 138, "R OR TAP BOX: RELOAD", shade(0x8410 | BIT(15), 15), 1);
    texts(8, 148, "START: RESTART", shade(0x8410 | BIT(15), 15), 1);
    snprintf(b, sizeof b, "ACCURACY %d", shots ? hits * 100 / shots : 0);
    texts(8, 170, b, shade(0xC618 | BIT(15), 15), 1);
}
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    hudfb = (u16 *)bgGetGfxPtr(bg);
    bgSetPriority(bg, 3);
    videoSetModeSub(MODE_5_2D | DISPLAY_BG3_ACTIVE);
    vramSetBankC(VRAM_C_SUB_BG);
    REG_BG3CNT_SUB = BG_BMP16_256x256 | BG_BMP_BASE(0) | BG_PRIORITY(3);
    REG_BG3PA_SUB = 1 << 8; REG_BG3PB_SUB = 0; REG_BG3PC_SUB = 0; REG_BG3PD_SUB = 1 << 8;
    REG_BG3X_SUB = 0; REG_BG3Y_SUB = 0;
    gfx = (u16 *)BG_BMP_RAM_SUB(0);
    load(); reset();
    for (;;) {
        wait_frame();
        /* aiming: the stylus owns the crosshair while it is down, the d-pad otherwise */
        if (kh & KEY_TOUCH) { cx = tp.px; cy = tp.py; }
        else {
            if (kh & KEY_LEFT) cx -= 3;
            if (kh & KEY_RIGHT) cx += 3;
            if (kh & KEY_UP) cy -= 3;
            if (kh & KEY_DOWN) cy += 3;
        }
        if (cx < 6) cx = 6;
        if (cx > W - 6) cx = W - 6;
        if (cy < 26) cy = 26;
        if (cy > HGT - 6) cy = HGT - 6;
        if (kd & KEY_A) shoot();
        if (kd & KEY_TOUCH) {
            if (tp.px > W - 70 && tp.py > HGT - 32) start_reload();
            else shoot();
        }
        update();
        draw_game();
        if ((frame & 3) == 0) draw_hud();
    }
}
