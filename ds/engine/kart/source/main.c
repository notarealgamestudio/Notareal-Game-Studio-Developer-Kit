// NOTAREAL Game Studio - DS kart combat engine ("WRECK ROAD").
// A lap race where everyone is armed: guns, homing missiles, mine drops and pickups,
// on a pseudo-3D road drawn by the shared rules in shared/kartcombat.h (the same rules
// the host harness drives: ds/engine/kart/host_test.c).
// Data: the optional "KRTC" section of the NRGDATA1 block (title, laps, rivals, hp,
// speed, curves, time, difficulty, colours); without it the engine races its defaults,
// so a bare ROM is still a finished game.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "nrg.h"
#include "../../../shared/nr_panel.h"

extern const unsigned char nr_gamedata[];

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

/* ---- screen: 256x192 16bpp bitmap on the top screen ---- */
#define KC_W 256
#define KC_H 192
static u16 *fb;
static u16 buf[KC_W * KC_H];
static u32 kd, kh;

static void input(void) { scanKeys(); kd = keysDown(); kh = keysHeld(); }
/* Bmp16 pixels need bit 15 set or they are transparent (the whole screen came up black): the engine's colours are plain RGB15, so set it on the way out */
static void wait_frame(void) { swiWaitForVBlank(); { const u32 *s = (const u32 *)buf; u32 *d = (u32 *)fb; for (int i = 0; i < KC_W * KC_H / 2; i++) d[i] = s[i] | 0x80008000u; } input(); }

#define KC_RGB(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
static void rect(int x, int y, int w, int h, u16 c)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > KC_W ? KC_W : x + w;
    int y0 = y < 0 ? 0 : y, y1 = y + h > KC_H ? KC_H : y + h;
    if (x0 >= x1 || y0 >= y1) return;
    for (int j = y0; j < y1; j++) {
        u16 *row = buf + j * KC_W;
        for (int i = x0; i < x1; i++) row[i] = c;
    }
}
#define KC_RECT(x, y, w, h, c) rect(x, y, w, h, c)

/* 3x5 glyphs drawn at double size (6x10) on an 8px pitch: the engine carries no font asset */
static const char *GLY[37] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111",
    "010101111101101", "110101110101110", "011100100100011", "110101101101110", "111100110100111",
    "111100110100100", "011100101101011", "101101111101101", "111010010010111", "001001001101111",
    "101101110101101", "100100100100111", "101111111101101", "101111111111101", "010101101101010",
    "111101111100100", "010101101111011", "111101110101101", "011100010001110", "111010010010010",
    "101101101101111", "101101101010010", "101101111111101", "101101010101101", "101101010010010",
    "111001010100111", " " };
static void text(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 8) {
        char ch = *s;
        int g;
        if (ch == ' ') continue;
        if (ch >= '0' && ch <= '9') g = ch - '0';
        else if (ch >= 'A' && ch <= 'Z') g = 10 + ch - 'A';
        else if (ch >= 'a' && ch <= 'z') g = 10 + ch - 'a';
        else if (ch == '-') { rect(x, y + 4, 6, 2, c); continue; }
        else if (ch == ':') { rect(x + 2, y + 1, 2, 3, c); rect(x + 2, y + 7, 2, 3, c); continue; }
        else continue;
        const char *b = GLY[g];
        for (int j = 0; j < 5; j++)
            for (int i = 0; i < 3; i++)
                if (b[j * 3 + i] == '1') rect(x + i * 2, y + j * 2, 2, 2, c);
    }
}
#define KC_TEXT(x, y, s, c) text(x, y, s, c)

/* sound: PSG beeps (0 gun, 1 missile, 2 mine drop, 3 boom, 4 pickup, 5 hurt) */
static void sfx(int kind)
{
    static const u16 hz[6] = { 2093, 1568, 392, 196, 2637, 261 };
    static const u8 ms[6] = { 30, 60, 45, 140, 70, 90 };
    soundPlayPSG(kind == 2 || kind == 3 ? DutyCycle_25 : DutyCycle_50, hz[kind], 22 * 8, ms[kind] * 32);
}
#define KC_SFX(k) sfx(k)

#include "../../../shared/kartcombat.h"

/* ---- game data (optional "KRTC" section) ---- */
static char title[25];
static u16 colA, colB;
static KcCfg cfg;

static void load(void)
{
    u32 sz = 0;
    const u8 *p = sec("KRTC", &sz);
    memset(&cfg, 0, sizeof cfg);
    memset(title, 0, sizeof title);
    strcpy(title, "WRECK ROAD");
    cfg.laps = 3; cfg.rivals = 5; cfg.hp = 100; cfg.rivalHp = 30; cfg.missiles = 3; cfg.mines = 2;
    cfg.gunDamage = 4; cfg.missileDamage = 18; cfg.mineDamage = 22; cfg.maxSpeed = 150;
    cfg.curves = 2; cfg.timeLimit = 150; cfg.difficulty10 = 10;
    colA = RGB15(27, 12, 4); colB = RGB15(31, 20, 6);
    if (p && sz >= 40) {
        memcpy(title, p, 24);
        cfg.laps = p[24]; cfg.rivals = p[25]; cfg.hp = p[26] ? p[26] : 100; cfg.rivalHp = p[27];
        cfg.maxSpeed = p[28] ? p[28] * 2 : 150; cfg.curves = p[29] ? p[29] : 2;
        cfg.timeLimit = p[30] ? p[30] * 2 : 150; cfg.difficulty10 = p[31] ? p[31] : 10;
        cfg.gunDamage = p[32] ? p[32] : 4; cfg.missileDamage = p[33] ? p[33] : 18;
        cfg.mineDamage = p[34] ? p[34] : 22; cfg.missiles = p[35] ? p[35] : 3; cfg.mines = p[36] ? p[36] : 2;
        colA = (u16)(p[37] | p[38] << 8) | BIT(15);
        colB = (u16)(p[39] | p[40] << 8) | BIT(15);
    }
    title[24] = 0;
}

static unsigned keys(void)
{
    unsigned k = 0;
    if (kh & (KEY_UP | KEY_Y)) k |= KC_UP;
    if (kh & KEY_DOWN) k |= KC_DOWN;
    if (kh & KEY_LEFT) k |= KC_LEFT;
    if (kh & KEY_RIGHT) k |= KC_RIGHT;
    if (kh & (KEY_A | KEY_L)) k |= KC_GUN;
    if (kd & KEY_X) k |= KC_MSL;
    if (kd & KEY_B) k |= KC_MINE;
    return k;
}

static const char *const NRP_LINES[] = { "UP OR Y: GAS    DOWN: BRAKE", "LEFT RIGHT: STEER", "A OR L: GUN", "X: MISSILE    B: MINE" };
int main(void)
{
    defaultExceptionHandler();
    H = (const NrgHeader *)nr_gamedata;
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    fb = (u16 *)bgGetGfxPtr(bg);
    nrp_init();
    setBackdropColorSub(RGB15(3, 2, 6));
    soundEnable();
    load(); nrp_panel(title, NRP_LINES, 4, "START: RESTART THE RACE");
    cfg.color = colA; cfg.color2 = colB;
    kc_init(&cfg, (u32)(REG_VCOUNT & 15) + 1);
    for (;;) {
        wait_frame();
        if (kc.status && (kd & KEY_START)) { cfg.color = colA; cfg.color2 = colB; kc_init(&cfg, (u32)(REG_VCOUNT & 15) + 1); }
        kc_step(keys());
        kc_draw();
        text(2, KC_H - 12, title, RGB15(20, 18, 12));
    }
}
