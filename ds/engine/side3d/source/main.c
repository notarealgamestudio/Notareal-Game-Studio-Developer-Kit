// NOTAREAL Game Studio - DS side-scrolling 3D platformer ("BLOCK AVENUE").
// The avenue is a lane of 3D boxes drawn in perspective: you run right along the lane, jump gaps,
// land on platforms above and below it, collect three keys, stomp the walkers and reach the exit.
// Three levels, each one deeper (longer lane, more boxes, more walkers).
// Data: the optional "SDE3" section of the NRGDATA1 block (title, levels, lives, run, jump, gravity,
// lanes and colours). Without it the engine plays Block Avenue with its defaults, so a bare ROM is a
// finished game the editor can then rewrite.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"
#include "../../../shared/nr_panel.h"

extern const unsigned char nr_gamedata[];
void snd_input(void);
void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);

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

/* ---- screen ---- */
#define W 256
#define HGT 192
static u16 *fb;
static u16 buf[W * HGT];
static u32 kd, kh;
#define RGB(r, g, b) (RGB15((r), (g), (b)) | BIT(15))
static void input(void) { snd_input(); scanKeys(); kd = keysDown(); kh = keysHeld(); }
static void present(void) { swiWaitForVBlank(); dmaCopy(buf, fb, W * HGT * 2); }
static void px(int x, int y, u16 c) { if ((unsigned)x < W && (unsigned)y < HGT) buf[y * W + x] = c; }
static void rect(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > W ? W : x + w, y0 = y < 0 ? 0 : y, y1 = y + h > HGT ? HGT : y + h;
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) buf[j * W + i] = c;
}
static void disc(int cx, int cy, int r, u16 c)
{
    for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r) px(cx + x, cy + y, c);
}
/* 3x5 digits and letters: the engine carries no font asset */
static const char *GLY[37] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111",
    "010101111101101", "110101110101110", "011100100100011", "110101101101110", "111100110100111",
    "111100110100100", "011100101101011", "101101111101101", "111010010010111", "001001001101111",
    "101101110101101", "100100100100111", "101111111101101", "101111111111101", "010101101101010",
    "111101111100100", "010101101111011", "111101110101101", "011100010001110", "111010010010010",
    "101101101101111", "101101101010010", "101101111111101", "101101010101101", "101101010010010",
    "111001010100111", " " /* space */ };
static void text(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 4) {
        char ch = *s; int g;
        if (ch == ' ') continue;
        if (ch >= '0' && ch <= '9') g = ch - '0';
        else if (ch >= 'A' && ch <= 'Z') g = 10 + ch - 'A';
        else if (ch >= 'a' && ch <= 'z') g = 10 + ch - 'a';
        else if (ch == '-') { rect(x, y + 2, 3, 1, c); continue; }
        else if (ch == ':') { px(x + 1, y + 1, c); px(x + 1, y + 3, c); continue; }
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (b[j * 3 + i] == '1') px(x + i, y + j, c);
    }
}
static void ctext(int y, const char *s, u16 c) { text((W - (int)strlen(s) * 4) / 2, y, s, c); }
static int rr = 1;
static void beep(int hz, int hz2) { snd_psg_ch(12 + (rr ^= 1), 2, hz, 90, 64); if (hz2) snd_psg_ch(12 + (rr ^= 1), 2, hz2, 70, 64); }
static void thud(void) { snd_psg_ch(14, 1, 96, 80, 64); }

/* ---- the avenue, in perspective ---- */
#define HORIZON 92
#define CAMH 40          /* camera height above the lane floor */
#define DEPTH0 256       /* the lane floor, the depth the player runs on */
#define LANE_D 96        /* each background lane sits this much further away */
#define SCREENX 76       /* the player's screen x on the lane floor */
static float pl_x, pl_y;    /* the player, in world pixels on the lane floor */

static int prjx(int wx, int wz) { int d = DEPTH0 + wz * LANE_D; return SCREENX + (wx - (int)pl_x) * DEPTH0 / d; }
static int prjy(int wy, int wz) { int d = DEPTH0 + wz * LANE_D; return HORIZON + (CAMH - wy) * DEPTH0 / d; }
static int prjs(int wz) { int d = DEPTH0 + wz * LANE_D; return DEPTH0 * 256 / d; }

/* ---- state ---- */
#define MAXB 220
#define MAXF 14
#define PW 12
#define PH 22
#define MAXJ 10
#define MAXLEN 2000

typedef struct { int x, y, w, h, kind; } Blk;     /* x left, y bottom; kind 0 solid, 1 hazard */
typedef struct { float x, y, x0, x1; int dir, alive, wz; } Foe;

static Blk blk[MAXB];
static int nb;
static Foe foe[MAXF];
static int nf;
static int keyx[3], keyy[3], keygot[3];
static int exitx, exity;
static float pl_vx, pl_vy, pl_spawn;
static int grounded, facing;
static int lvl, nlvl, lives, keys, score, phase, frames;
static char title[25];
static float runspd, jumpv, grav;
static int lanes;
static u16 skyc, boxc, accc, darkc, playerc;
static int rng = 1;
static int rnd(int n) { rng = rng * 1664525 + 1013904223; return (int)((unsigned)rng >> 8) % (n > 0 ? n : 1); }

static void load(void)
{
    u32 sz = 0; const u8 *p = sec("SDE3", &sz);
    memset(title, 0, sizeof title);
    strcpy(title, "BLOCK AVENUE");
    nlvl = 3; lives = 3; runspd = 2.2f; jumpv = 7.0f; grav = 0.42f; lanes = 3;
    skyc = RGB(8, 14, 30); boxc = RGB(24, 27, 36); accc = RGB(31, 21, 8);
    darkc = RGB(12, 13, 18); playerc = RGB(31, 22, 6);
    if (p && sz >= 37) {
        memcpy(title, p, 24);
        nlvl = p[24]; lives = p[25];
        if (p[26]) runspd = p[26] / 10.0f;
        if (p[27]) jumpv = p[27] / 10.0f;
        if (p[28]) grav = p[28] / 100.0f;
        lanes = p[29] < 1 ? 1 : p[29] > 3 ? 3 : p[29];
        skyc = (p[30] | p[31] << 8) | BIT(15);
        boxc = (p[32] | p[33] << 8) | BIT(15);
        accc = (p[34] | p[35] << 8) | BIT(15);
        darkc = RGB(12, 13, 18);
    }
    title[24] = 0;
    if (nlvl < 1) nlvl = 1;
    if (nlvl > 9) nlvl = 9;
    if (lives < 1) lives = 1;
    if (lives > 9) lives = 9;
    if (runspd < 1.0f) runspd = 1.0f;
    if (runspd > 4.0f) runspd = 4.0f;
    if (jumpv < 4.0f) jumpv = 4.0f;
    if (jumpv > 11.0f) jumpv = 11.0f;
    if (grav < 0.2f) grav = 0.2f;
    if (grav > 0.9f) grav = 0.9f;
}

static void add(int x, int y, int w, int h, int kind)
{
    if (nb >= MAXB) return;
    blk[nb++] = (Blk){ x, y, w, h, kind };
}

/* A level is a run of floor slabs with jumpable gaps between them, platforms above the lane,
 * hazards on some of those platforms, three keys over solid ground, walkers and the exit. */
static void build_level(void)
{
    nb = 0; nf = 0; keys = 0; frames = 0; phase = 0; facing = 1;
    rng = 9173 + lvl * 7717;
    int len = 1300 + lvl * 620;
    add(-90, -40, 200, 40, 0);
    int ground[64], ng = 0;
    int x = 110;
    while (x < len && ng < 60) {
        int gap = 24 + rnd(26);
        int seg = 90 + rnd(130);
        x += gap;
        add(x, -40, seg, 40, 0);
        ground[ng++] = x;
        int npl = rnd(3);
        for (int i = 0; i < npl; i++) {
            int pw = 30 + rnd(40), ph = 28 + rnd(18);
            int bx = x + 6 + rnd(seg > 44 ? seg - 40 : 1);
            add(bx, ph, pw, 10, 0);
            if (rnd(3) == 0) add(bx + pw / 2 - 8, ph + 10, 16, 4, 1);   /* spikes on the platform */
        }
        x += seg;
    }
    /* the exit yard */
    add(len, -40, 120, 40, 0);
    exitx = len + 34; exity = 26;

    /* three keys, spread over the solid slabs, floating above the lane floor */
    for (int i = 0; i < 3; i++) {
        int pick = ng > 2 ? (1 + i * (ng - 2) / 3) : 0;
        if (pick >= ng) pick = ng - 1;
        if (pick < 0) pick = 0;
        keyx[i] = ng ? ground[pick] + 40 : 140;
        keyy[i] = 26;
        keygot[i] = 0;
    }
    /* walkers patrol the slabs, never the start yard or the exit yard */
    for (int i = 1; i < ng && nf < MAXF - 2; i++) {
        if (rnd(2)) continue;
        Foe *f = &foe[nf++];
        f->x0 = ground[i] + 10; f->x1 = ground[i] + 90;
        f->x = f->x0 + rnd(40); f->y = 0; f->dir = 1; f->alive = 1; f->wz = 0;
    }
    pl_x = 0; pl_y = 0; pl_vx = 0; pl_vy = 0; pl_spawn = 0; grounded = 1;
}

static void new_game(void)
{
    load();
    lvl = 0; score = 0; keys = 0; phase = 0;
    build_level();
}

static void die(void)
{
    lives--;
    thud();
    if (lives <= 0) { phase = 2; beep(180, 120); return; }
    beep(220, 160);
    pl_x = pl_spawn; pl_y = 40; pl_vx = 0; pl_vy = 0; grounded = 0;
}

static int hit(int i, float x, float y)
{
    const Blk *b = &blk[i];
    return x + PW > b->x && x < b->x + b->w && y + PH > b->y && y < b->y + b->h;
}
static int over_hazard(void)
{
    for (int i = 0; i < nb; i++) if (blk[i].kind == 1 && hit(i, pl_x, pl_y)) return 1;
    return 0;
}

static void step(void)
{
    frames++;
    int l = (kh & KEY_LEFT) ? 1 : 0, r = (kh & KEY_RIGHT) ? 1 : 0;
    float ax = (float)(r - l);
    pl_vx += ax * 0.55f;
    if (!ax) pl_vx *= 0.80f;
    if (pl_vx > runspd) pl_vx = runspd;
    if (pl_vx < -runspd) pl_vx = -runspd;
    if (pl_vx > 0.2f) facing = 1; else if (pl_vx < -0.2f) facing = -1;
    if (grounded && (kd & KEY_A)) { pl_vy = jumpv; grounded = 0; beep(760, 1080); }

    float dxsign = pl_vx;
    pl_x += pl_vx;
    for (int i = 0; i < nb; i++) {
        if (blk[i].kind == 1 || !hit(i, pl_x, pl_y)) continue;
        if (dxsign > 0) pl_x = blk[i].x - PW - 0.01f;
        else if (dxsign < 0) pl_x = blk[i].x + blk[i].w + 0.01f;
        pl_vx = 0;
    }

    pl_vy -= grav;
    if (pl_vy < -9.0f) pl_vy = -9.0f;
    pl_y += pl_vy;
    grounded = 0;
    for (int i = 0; i < nb; i++) {
        if (blk[i].kind == 1 || !hit(i, pl_x, pl_y)) continue;
        if (pl_vy <= 0) { pl_y = blk[i].y + blk[i].h; pl_vy = 0; grounded = 1; }
        else { pl_y = blk[i].y - PH - 0.01f; pl_vy = 0; }
    }
    if (grounded) pl_spawn = pl_x;

    if (over_hazard() || pl_y < -140) { die(); return; }

    for (int i = 0; i < nf; i++) {
        Foe *f = &foe[i];
        if (!f->alive) continue;
        f->x += f->dir * 0.6f;
        if (f->x < f->x0 || f->x > f->x1) { f->dir = -f->dir; f->x = f->x < f->x0 ? f->x0 : f->x > f->x1 ? f->x1 : f->x; }
        if (pl_x + PW > f->x - 7 && pl_x < f->x + 7 && pl_y + PH > f->y && pl_y < f->y + 18) {
            if (pl_vy < 0 && pl_y > f->y + 6) { f->alive = 0; pl_vy = jumpv * 0.65f; score += 100; beep(1000, 1400); }
            else { die(); return; }
        }
    }

    for (int i = 0; i < 3; i++) {
        if (keygot[i]) continue;
        if (pl_x + PW > keyx[i] - 6 && pl_x < keyx[i] + 6 && pl_y + PH > keyy[i] && pl_y < keyy[i] + 12) {
            keygot[i] = 1; keys++; score += 150; beep(1240, 1650);
        }
    }

    if (keys >= 3 && pl_x > exitx - 10 && pl_x < exitx + 40 && pl_y > exity - 60) {
        score += 300 + (frames < 2400 ? (2400 - frames) / 12 : 0);
        lvl++;
        beep(1400, 1800);
        if (lvl >= nlvl) { phase = 1; beep(1560, 1980); }
        else build_level();
    }
}

/* ---- drawing ---- */
static void box(int wx, int wy, int ww, int wh, u16 face, u16 top)
{
    int x0 = prjx(wx, 0), x1 = prjx(wx + ww, 0);
    int y0 = prjy(wy + wh, 0), y1 = prjy(wy, 0);
    if (x1 < 0 || x0 > W || y1 < 0 || y0 > HGT) return;
    rect(x0, y0, x1 - x0, y1 - y0, face);
    rect(x1, y0, 4, y1 - y0, darkc);                     /* the right side recedes */
    for (int i = 0; i < 6; i++) rect(x0 + i, y0 - 6 + i, x1 - x0 - i * 2, 1, top);   /* the top face */
}
static void player_box(int sx, int sy, u16 c)
{
    rect(sx - 6, sy - PH, 12, PH, c);
    rect(sx - 6, sy - PH, 12, 3, RGB(31, 28, 20));
    rect(sx + 4, sy - PH, 4, PH, darkc);
    rect(sx - 5, sy - PH + 4, 3, 3, RGB(28, 24, 18));
    if (facing > 0) rect(sx + 1, sy - PH + 4, 3, 3, RGB(28, 24, 18));
    rect(sx - 6, sy - 1, 12, 2, darkc);
}
static void background(void)
{
    for (int y = 0; y < HGT; y++) {
        int t = y * 12 / HGT;
        u16 c = RGB((6 + t) / 2, (10 + t) / 2, (20 + t * 2) / 2);
        rect(0, y, W, 1, c);
    }
    rect(0, HORIZON, W, 1, RGB(30, 26, 40));
    /* the avenue's depth: skyline blocks in the far lanes, dimmer the further they sit */
    for (int lane = lanes; lane >= 1; lane--) {
        int sc = prjs(lane), chunk = (int)pl_x / 46, base = prjy(0, lane);
        for (int i = -6; i < 14; i++) {
            int wx = (chunk + i) * 46 + lane * 13;
            unsigned h = (unsigned)wx * 2654435761u + (unsigned)lane * 40503u;
            int hh = (30 + (int)(h % 70u)) * sc / 256;
            int bx0 = prjx(wx, lane), bx1 = prjx(wx + 30, lane);
            if (bx1 < 0 || bx0 > W) continue;
            rect(bx0, base - hh, bx1 - bx0, hh, RGB(6 + lane, 8 + lane * 2, 14 + lane * 3));
        }
        rect(0, base, W, 1, RGB(9 + lane, 11 + lane, 18 + lane * 2));
    }
    /* the lane floor recedes from the horizon down to the bottom of the screen */
    int floor_y = prjy(0, 0);
    rect(0, prjy(0, lanes), W, HGT - prjy(0, lanes), RGB(10, 11, 15));
    rect(0, floor_y - 4, W, HGT - floor_y + 4, RGB(15, 16, 22));
    rect(0, floor_y, W, 2, accc);
}

static void draw(void)
{
    background();
    /* what is behind the player goes first, so a nearer box covers it */
    for (int i = 0; i < nb; i++) {
        const Blk *b = &blk[i];
        if (b->x > pl_x + 200) continue;
        if (b->x + b->w < pl_x - 120) continue;
        if (b->kind == 1) box(b->x, b->y, b->w, b->h, RGB(28, 6, 6), RGB(31, 14, 14));
        else box(b->x, b->y, b->w, b->h, b->y < -20 ? darkc : boxc, b->y < -20 ? RGB(20, 22, 30) : RGB(34, 37, 48));
    }
    /* the exit gate, a box with a glow when it is open */
    box(exitx, 0, 14, 46, keys >= 3 ? RGB(16, 31, 20) : RGB(20, 20, 24), keys >= 3 ? RGB(24, 31, 26) : RGB(28, 28, 34));
    rect(prjx(exitx, 0) + 2, prjy(46, 0), 10, 46, keys >= 3 ? RGB(8, 26, 12) : RGB(10, 10, 12));
    /* keys */
    for (int i = 0; i < 3; i++) {
        if (keygot[i]) continue;
        int sx = prjx(keyx[i], 0) - 4, sy = prjy(keyy[i], 0);
        disc(sx + 4, sy - 6, 4, accc);
        rect(sx + 4, sy - 2, 2, 8, accc);
        rect(sx + 5, sy + 5, 3, 2, accc);
    }
    /* the walkers */
    for (int i = 0; i < nf; i++) {
        Foe *f = &foe[i];
        if (!f->alive) continue;
        int sx = prjx((int)f->x, 0), sy = prjy(0, 0);
        rect(sx - 7, sy - 18, 14, 18, RGB(26, 10, 30));
        rect(sx - 7, sy - 18, 14, 3, RGB(31, 18, 34));
        rect(sx - 4, sy - 14, 3, 3, RGB(31, 6, 6));
        rect(sx + 2, sy - 14, 3, 3, RGB(31, 6, 6));
    }
    /* the player */
    player_box(SCREENX, prjy((int)pl_y, 0), playerc);
    rect(SCREENX - 8, prjy(0, 0) + 1, 16, 3, RGB(6, 7, 10));    /* the shadow on the lane floor */

    /* HUD */
    rect(0, 0, W, 22, RGB(2, 3, 6));
    char s[48];
    snprintf(s, sizeof s, "%s", title); text(2, 2, s, RGB(28, 28, 34));
    snprintf(s, sizeof s, "LV %d/%d", lvl + 1, nlvl); text(2, 11, s, RGB(22, 24, 30));
    snprintf(s, sizeof s, "KEY %d/3", keys); text(64, 11, s, keys >= 3 ? accc : RGB(24, 24, 30));
    snprintf(s, sizeof s, "SC %d", score); text(132, 11, s, RGB(24, 24, 30));
    for (int i = 0; i < lives && i < 3; i++) rect(W - 8 - i * 7, 3, 5, 6, playerc);
    if (phase == 1) {
        rect(0, 76, W, 40, RGB(0, 0, 0));
        ctext(82, "AVENUE CLEARED!", accc);
        ctext(96, "START: PLAY AGAIN", RGB(30, 30, 36));
    } else if (phase == 2) {
        rect(0, 76, W, 40, RGB(0, 0, 0));
        ctext(82, "OUT OF LIVES", RGB(30, 14, 14));
        ctext(96, "START: TRY AGAIN", RGB(30, 30, 36));
    }
}

static const char *const NRP_LINES[] = { "LEFT RIGHT: RUN", "A: JUMP", "COLLECT 3 KEYS TO OPEN THE DOOR" };
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    soundEnable();
    load(); nrp_panel(title, NRP_LINES, 3, "START: NEW GAME WHEN OVER"); new_game();
    for (;;) {
        draw();
        present();
        input();
        if (phase && (kd & KEY_START)) new_game();
        if (!phase) step();
    }
}
