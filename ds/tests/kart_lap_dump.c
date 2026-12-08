/* Host harness for the SNES kart race logic: compiles snes/kart/src/main.c against a stand-in snes.h and plays the
 * race rules on this machine, so the lap counting, the handling model and the items are checked without a 65816.
 *   cc -std=gnu99 -O1 -I ds/tests/host -o kart_lap_dump ds/tests/kart_lap_dump.c && ./kart_lap_dump
 * Nothing here talks to a SNES: the PPU writes land in host_reg and the OAM buffer, and the whole engine still
 * compiles, so this also catches a syntax error anywhere in the file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

/* ---------------- the bits of <snes.h> main.c uses ---------------- */
static unsigned char host_reg[256];
static unsigned char oamMemory[544];
static unsigned short host_pad;
static void (*host_step_hook)(void);
static void host_oam_update(void) { if (host_step_hook) host_step_hook(); }
#define WaitForVBlank() ((void)0)
#define oamUpdate() host_oam_update()
#define padsCurrent(p) ((void)(p), host_pad)
#define dmaCopyVram(a, b, c) ((void)(a), (void)(b), (void)(c))
#define dmaCopyCGram(a, b, c) ((void)(a), (void)(b), (void)(c))
#define setBrightness(b) ((void)(b))
#define bgSetScroll(a, b, c) ((void)(a), (void)(b), (void)(c))
#define bgSetEnable(a) ((void)(a))
#define bgSetDisable(a) ((void)(a))
#define setScreenOn() ((void)0)
#define setMode7(a) ((void)(a))
#define bgInitMapTileSet7(a, b, c, d, e) ((void)(a), (void)(b), (void)(c), (void)(d), (void)(e))
#define oamInit() ((void)0)
#define oamInitGfxAttr(a, b) ((void)(a), (void)(b))
#define consoleInit() ((void)0)
#define setMode(a, b) ((void)(a), (void)(b))
#define bgSetGfxPtr(a, b) ((void)(a), (void)(b))
#define bgSetMapPtr(a, b, c) ((void)(a), (void)(b), (void)(c))
#define REG_BGMODE (host_reg[0x30])
#define BG_MODE1 1
#define BG3_MODE1_PRIORITY_HIGH 0
#define OBJ_SIZE8_L32 0
#define SC_32x32 0
#define KEY_A 0x0080
#define KEY_B 0x8000
#define KEY_Y 0x4000
#define KEY_START 0x1000
#define KEY_LEFT 0x0200
#define KEY_RIGHT 0x0100
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef int s32;
typedef unsigned int u32;

/* ---------------- the engine, on this machine ---------------- */
#define HOSTTEST 1
#define main kart_rom_main
#include "../../snes/kart/src/main.c"
#undef main

/* the ROM's data sections; the race logic carries its own tables, so nothing here is read except wp_data/surf_map,
   which the harness fills with a synthetic circuit before the race starts */
char nr_font[16], nr_font_end[16], nr_logo_tiles[16], nr_logo_tiles_end[16], nr_logo_map[16], nr_logo_pal[16];
char gnd_tiles[16], gnd_tiles_end[16], gnd_map[16], gnd_pal[16], spr_tiles[16], spr_tiles_end[16];
char surf_map[16384], wp_data[384];
char tm_tab[8], haze_rg[8], haze_b[8], mt_ptr[512], mt_bank[256];

static int fails;
static void chk(int c, const char *what, ...)
{
    va_list ap;
    printf("%s ", c ? "PASS" : "FAIL");
    va_start(ap, what); vprintf(what, ap); va_end(ap);
    printf("\n");
    if (!c) fails++;
}

/* ------------------------------------------------------------------ a synthetic circuit */
#define CX 512
#define CY 512
#define RING 300
static int want_dump;
static void build_circuit(void)
{
    int i, tx, ty;
    for (i = 0; i < 64; i++) {
        double a = 2 * M_PI * i / 64;
        int x = (int)(CX + RING * cos(a)), y = (int)(CY + RING * sin(a));
        /* the tangent, and the normal the asset script writes: N = (-ty, tx) * 127, the same convention as the ROM */
        int nx = (int)(-cos(a) * 127), ny = (int)(-sin(a) * 127);
        wp_data[i * 6] = x & 255; wp_data[i * 6 + 1] = (x >> 8) & 255;
        wp_data[i * 6 + 2] = y & 255; wp_data[i * 6 + 3] = (y >> 8) & 255;
        wp_data[i * 6 + 4] = (char)nx; wp_data[i * 6 + 5] = (char)ny;
    }
    /* 128x128 tiles of 8x8 px: the ring is road, everything else is grass */
    memset(surf_map, 4, sizeof surf_map);
    for (ty = 0; ty < 128; ty++) for (tx = 0; tx < 128; tx++) {
        double dx = tx * 8 + 4 - CX, dy = ty * 8 + 4 - CY, d = sqrt(dx * dx + dy * dy);
        if (d > RING - 26 && d < RING + 26) surf_map[(ty << 7) + tx] = 1;
    }
}
static s16 PX(void) { return (s16)((u16)X[0] >> 4); }
static s16 PY(void) { return (s16)((u16)Y[0] >> 4); }
/* the heading that points along the track at waypoint w: movement is (sn(h), -cs(h)), the track direction (WNY, -WNX) */
static u16 wp_heading(u16 w)
{
    double h = atan2((double)WNY[w], (double)WNX[w]);
    return (u16)((long)lround(h * 32768.0 / M_PI)) & 0xFFFF;
}
/* a kart parked on the road at (x, y) facing h */
static void park(s16 x, s16 y, u16 h, s16 sp)
{
    X[0] = (s16)(x * 16); Y[0] = (s16)(y * 16); H[0] = h; SP[0] = sp; DRIFT[0] = 0; STEER[0] = 0; SV[0] = 1;
}
static void sim(int steps, void (*fn)(void))
{
    int k;
    for (k = 0; k < steps; k++) { if (fn) fn(); race_step(host_pad, 0); }
}
/* the bot the python emulator test uses: aim at the karts own next waypoint target */
static void autopilot(void)
{
    s16 dx, dy, cr, dt, l;
    if (l1(TX[0] - PX(), TY[0] - PY()) < 10) wp_advance(0);     /* the gate, exactly as the game takes it */
    dx = TX[0] - PX(); dy = TY[0] - PY();
    cr = mul7(dx, cs(H[0])) + mul7(dy, sn(H[0]));
    dt = mul7(dx, sn(H[0])) - mul7(dy, cs(H[0]));
    l = l1(dx, dy); if (l < 1) l = 1;
    host_pad = KEY_B;
    if (dt < 0) host_pad |= KEY_RIGHT;
    else { if ((cr * 3) > l) host_pad |= KEY_RIGHT; else if ((cr * 3) < -l) host_pad |= KEY_LEFT; }
}

int main(int argc, char **argv)
{
    u16 k;
    want_dump = argc > 1;
    build_circuit();
    surf = (rp)&surf_map; cache_wps();

    /* ---- 0. the circuit loads and the grid sits on the road ---- */
    chk(WX[0] == (s16)(CX + RING) || WX[0] > 0, "the waypoint table loads (wp0 at %d,%d)", WX[0], WY[0]);
    start_angle = (u8)(wp_heading(0) >> 8);      /* the ROM patches the circuit's start heading at $800D */
    clear_race();
    chk(cfg_laps == 3, "a bare engine runs the default three laps");
    chk(surface(X[0], Y[0]) != 4, "the starting grid is on the road");

    /* ---- 1. a race: the grid crossing does not count, three full laps do ---- */
    sim(300, autopilot);
    chk(LAPS[0] == 0, "the grid crossing at the start does not count as a lap");
    chk(WPC[0] > 16, "the kart takes the checkpoints in order (WPC %d after 300 steps)", WPC[0]);
    {
        int steps = 0, laps_ok = 1, last = LAPS[0];
        while (steps < 60 * 400 && !FIN[0]) {
            sim(1, autopilot); steps++;
            if (LAPS[0] < last || LAPS[0] > last + 1) laps_ok = 0;
            last = LAPS[0];
        }
        chk(laps_ok, "laps are counted one at a time, never skipped or wound back");
        chk(FIN[0] == 1 && LAPS[0] == 3, "three laps to finish, and LAPS stops at exactly 3 (LAPS %d, WPC %d)", LAPS[0], WPC[0]);
        chk(racet > 600, "the race takes a realistic number of steps (%d)", racet);
            chk(last_lap == 1, "the FINAL LAP call comes up on the last lap");
        { int rivals = 0; for (k = 1; k < racers; k++) if (WPC[k] > 12) rivals++;
          chk(rivals >= 1, "the rivals drive the circuit too (%d of %d took checkpoints)", rivals, racers - 1); }
        { int more = 0; while (nfin < racers && more < 8000) { sim(1, autopilot); more++; }
          chk(nfin == racers, "every rival counts its laps and finishes too (%d of %d)", nfin, racers); }
    }

    /* ---- 2. the start/finish line: direction and checkpoints both matter ---- */
    clear_race();
    LAPS[0] = 0; WDONE[0] = 63; STARTED[0] = 1; WPN[0] = 0;
    park(WX[0], WY[0] - 40, wp_heading(0), 20);                  /* behind the line, facing it */
    for (k = 0; k < 2; k++) chk(wp_reached(0) == 0, "40 units behind the line is not a gate pass");
    park(WX[0], WY[0] + 6, wp_heading(0), 20);                   /* just over it, facing forwards */
    for (k = 0; k < 30; k++) wp_check(0);
    chk(LAPS[0] == 1, "forwards over the line with every checkpoint taken counts the lap");
    clear_race();
    LAPS[0] = 0; WDONE[0] = 63; STARTED[0] = 1; WPN[0] = 0;
    park(WX[0], WY[0] + 6, (u16)(wp_heading(0) + 0x8000), 20);   /* facing back up the track, driving away from the line */
    for (k = 0; k < 30; k++) wp_check(0);
    chk(LAPS[0] == 0, "crossing the line the wrong way round does not count a lap");
    clear_race();
    LAPS[0] = 0; WDONE[0] = 63; STARTED[0] = 1; WPN[0] = 0;
    park(WX[0], WY[0] + 6, wp_heading(0), -8);                   /* nose forwards, reversing over the line */
    for (k = 0; k < 30; k++) wp_check(0);
    chk(LAPS[0] == 0, "reversing over the line does not count a lap");
    clear_race();
    LAPS[0] = 0; WDONE[0] = 0; STARTED[0] = 1; WPN[0] = 0;
    park(WX[0], WY[0] + 6, wp_heading(0), 20);                   /* cut the course, then crossed the line */
    for (k = 0; k < 30; k++) wp_check(0);
    chk(LAPS[0] == 0, "a lap cut short does not count (the checkpoints must be in order)");
    clear_race();
    LAPS[0] = 0; WDONE[0] = 63; STARTED[0] = 0; WPN[0] = 0;
    park(WX[0], WY[0] + 6, wp_heading(0), 20);                   /* the very first pass of the line */
    for (k = 0; k < 30; k++) wp_check(0);
    chk(LAPS[0] == 0 && STARTED[0] == 1, "the first pass over the line starts the race, it is not a lap");

    /* ---- 3. a gate that is not the next one in order is ignored, so a cut cannot skip checkpoints ---- */
    clear_race();
    LAPS[0] = 1; WDONE[0] = 10; STARTED[0] = 1; WPN[0] = 30;
    park(WX[10], WY[10], wp_heading(10), 30);
    wp_check(0);
    chk(WPN[0] == 30, "a kart sitting on waypoint 10 is not credited with the checkpoints it skipped");
    park(WX[30], WY[30], wp_heading(30), 30);
    wp_check(0);
    chk(WPN[0] == 31, "the gate it is waiting for is taken when it really gets there");

    /* ---- 4. handling: tighter lock at speed, a slide at speed, grass drags, power is a curve ---- */
    {
        s16 hh, slow, fast;
        clear_race(); topspd = 70;
        park((s16)WX[20], (s16)WY[20], wp_heading(20), 10);
        hh = (s16)H[0]; for (k = 0; k < 6; k++) kart_step(0, 2, 1, 0);
        slow = (s16)(H[0] - hh);
        park((s16)WX[20], (s16)WY[20], wp_heading(20), 66);
        hh = (s16)H[0]; for (k = 0; k < 6; k++) kart_step(0, 2, 1, 0);
        fast = (s16)(H[0] - hh);
        chk(slow > 400 && fast < slow, "steering gets tighter with speed (%d at 10, %d at 66)", slow, fast);
        chk(fast > 250, "and it still turns at top speed (%d per 6 steps)", fast);
        park((s16)WX[20], (s16)WY[20], wp_heading(20), 66);
        for (k = 0; k < 10; k++) kart_step(0, 2, 1, 0);
        chk(DRIFT[0] > 200, "a hard turn at speed slides the kart (drift %d)", DRIFT[0]);
        for (k = 0; k < 20; k++) kart_step(0, 0, 1, 0);
        chk(DRIFT[0] > -60 && DRIFT[0] < 60, "driving straight pulls the kart back in line (drift %d)", DRIFT[0]);
        park(40, 40, 0, 60);                                   /* out on the grass */
        chk(surface(X[0], Y[0]) == 4, "the harness grass is grass");
        { s16 sp0 = SP[0]; kart_step(0, 0, 0, 0);
          chk(SP[0] > 20 && SP[0] < sp0, "the grass drags the kart down instead of stopping it (%d -> %d)", sp0, SP[0]);
          chk(PX() != 40 || PY() != 40, "and the kart still moves while it is on the grass"); }
        park((s16)(CX + RING), CY, 0x8000, 5);                 /* on the road, pointing along it */
        kart_step(0, 0, 1, 0); { s16 low = SP[0] - 5;
          SP[0] = 60; kart_step(0, 0, 1, 0);
          chk(low > SP[0] - 60, "off the line the kart pulls harder than it does near top speed (%d vs %d)", low, SP[0] - 60); }
    }

    /* ---- 5. the items: each one does what its name on the HUD says ---- */
    {
        clear_race();
        HELD[0] = ITEM_BOOST; use_item(0);
        chk(BOOST[0] > 0 && HELD[0] == 0, "BOOST gives a burst and is used up");
        chk(msg_t > 0 && !strcmp(msg, ITEM_SAY[ITEM_BOOST]), "using an item says so on screen (\"%s\")", msg);
        HELD[0] = ITEM_SHIELD; use_item(0);
        chk(SHLD[0] == cfg_shield, "SHIELD protects for the configured number of steps");
        spin_out(0); chk(SPIN[0] == 0, "a shield stops a spin-out");
        SHLD[0] = 0; spin_out(0); chk(SPIN[0] > 0, "without a shield the same hit spins the kart out");
        HELD[0] = ITEM_SEEKER; use_item(0);
        chk(shl[0] > 0, "SEEKER puts a homing shell on the track");
        HELD[0] = ITEM_MINE; use_item(0);
        chk(mnl[0] == cfg_mine, "MINE drops a mine that lasts the configured seconds");
        HELD[0] = ITEM_GREASE; use_item(0);
        chk(mnty[1] == 1, "GREASE drops a slick, drawn differently from a mine");
        HELD[0] = ITEM_TRIPLE; use_item(0);
        chk(shl[0] > 0 && shl[1] > 0 && shl[2] > 0, "TRIPLE puts three shells on the track");
        { int n = 0; for (k = 1; k < 8; k++) if (ITEM_NAME[k][0] && ITEM_SAY[k][0]) n++;
          chk(n == 7, "all seven items have a HUD name and a call-out (%d of 7)", n); }
    }

    /* ---- 6. the HUD: the held item's name is spelled out under its icon ---- */
    clear_race(); hud_init(); hud_item_tag(ITEM_SEEKER);
    chk(oamMemory[((HS + 23) << 2) + 2] == (u8)(FONT0 + 'S') && oamMemory[((HS + 24) << 2) + 2] == (u8)(FONT0 + 'E'),
        "the HUD spells the held item's name beside the icon");
    chk(oamMemory[((HS + 23) << 2) + 1] == 22, "the name sits under the icon, not over the screen");
    hud_item_tag(0);
    chk(oamMemory[((HS + 23) << 2) + 1] == 240, "with no item held the name is hidden");
    clear_race(); LAPS[0] = 2; hud_init(); hud_update();
    chk(oamMemory[((HS + 3) << 2) + 2] == (u8)(FONT0 + '3'), "the lap display shows lap 3 while LAPS is 2");

    if (want_dump) printf("steps=%d racet=%d wpc=%d\n", tick, racet, WPC[0]);
    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
