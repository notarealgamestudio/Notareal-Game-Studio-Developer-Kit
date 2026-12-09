/* Goodwill - start-up, the title, the interview, the day loop */
#include <snes.h>
#include <string.h>
#include "game.h"

player_t pl[2];
u16 gold, day, season, year, minutes, frame_count;
u8 friend_pts[NPC_COUNT], talked_today[NPC_COUNT], gifted_today[NPC_COUNT], met[NPC_COUNT];
u16 two_player;
u16 pad_now[2], pad_hit[2], ui_pad;
static u16 seed = 0x1234;
static u16 clock_t;
extern u8 heart_seen[NPC_COUNT];
u8 dbg_cg[128];
u16 dbg_goto, dbg_x, dbg_y, dbg_mini;
void video_init(void);   /* tests: set dbg_goto = area + 1 to jump there */
void dbg_read_cgram(void) {
    u16 i;
    *(vuint8 *)0x2121 = 0;
    for (i = 0; i < 128; i++) dbg_cg[i] = *(vuint8 *)0x213B;
}

/* deterministic 16-bit xorshift; frame_count stirs it each frame so play is unpredictable */
u16 rnd(void) {
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed;
}

void wait_frame(void) {
    u16 i;
    eng_frame();
    WaitForVBlank();
    sound_frame();
    frame_count++;
    for (i = 0; i < 2; i++) {
        u16 k = padsCurrent(i);
        pad_hit[i] = k & ~pad_now[i];
        pad_now[i] = k;
    }
    seed += frame_count;
}

/* back to the normal screen layout after a minigame or the Mode 7 opening */
void video_reset(void) {
    u16 a;
    m7_stop();
    setScreenOff();
    for (a = 0; a < NACT; a++) act_on[a] = 0;
    video_init();
    cur_set = 0xFFFF;
    pal_dirty = 0xFF;
    REG_TM = 0x17;
}

/* day 1 of the game is a Monday */
u16 weekday(void) {
    return (season * 28 + day - 1) % 7;
}

void video_init(void) {
    setScreenOff();
    eng_init();
    bgSetMapPtr(0, 0x5000, SC_64x32);   /* BG1: overlay */
    bgSetMapPtr(1, 0x5800, SC_64x32);   /* BG2: ground */
    bgSetMapPtr(2, 0x4800, SC_32x32);   /* BG3: text */
    bgSetGfxPtr(0, 0x0000);
    bgSetGfxPtr(1, 0x0000);
    bgSetGfxPtr(2, 0x4000);
    oamInitGfxAttr(0x6000, OBJ_SIZE16_L32);
    setMode(BG_MODE1, BG3_MODE1_PRIORITY_HIGH);
    nmiSet(eng_nmi);
    REG_CGWSEL = 0;
    REG_CGADSUB = 0;
    REG_COLDATA = 0xE0;
    ui_init();
}

void game_new(void) {
    u16 i;
    memset(pl, 0, sizeof(pl));
    for (i = 0; i < 2; i++) {
        pl[i].energy = 200;
        pl[i].energy_max = 200;
        pl[i].hp = 100;
        pl[i].hp_max = 100;
    }
    pl[0].item[0] = IT_PB_AND_J;
    pl[0].count[0] = 2;
    gold = 40;
    day = 1;
    season = 0;
    year = 1;
    minutes = 0;
    memset(friend_pts, 0, sizeof(friend_pts));
    memset(met, 0, sizeof(met));
    memset(talked_today, 0, sizeof(talked_today));
    memset(gifted_today, 0, sizeof(gifted_today));
    memset(heart_seen, 0, NPC_COUNT);
    two_player = 0;
    job_new();
}

/* ------------------------------------------------------------------ the clock */
/* 10 game minutes every 7 seconds, Stardew pace; it keeps running indoors */
void clock_add(u16 mins) {
    u16 before = minutes;
    minutes += mins;
    if ((minutes / 10) != (before / 10)) hud_dirty = 1;
    /* folks move on at the edges of the day's blocks: 8:00, noon, 12:30, 4:30 */
    if ((before < 120 && minutes >= 120) || (before < 360 && minutes >= 360) || (before < 390 && minutes >= 390) ||
        (before < 630 && minutes >= 630)) npc_spawn_area();
}

void clock_tick(void) {
    if (ui_busy) return;
    if (++clock_t < 42) return;
    clock_t = 0;
    clock_add(1);
    if (minutes >= 1200) {
        /* 2am: too tired, you head home and crash */
        ui_say(MSG_PASS_OUT, 0);
        new_day();
    }
}

/* can you take this exit right now? (going home in the middle of your shift: no) */
u16 warp_ok(u16 dest) {
    if (dest == AREA_APARTMENT && job.clocked) {
        ui_say(job.on_lunch ? MSG_LUNCH_LATE : MSG_CLOCK_OUT_EARLY, 0);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ title screen */
static u16 title(void) {
    u16 has, pick;
    game_new();
    has = game_load(1);
    game_new();
    pick = intro_play(has);
    video_reset();
    if (pick == 1) {
        game_load(0);
        return 1;
    }
    game_new();
    world_load(AREA_PLAZA, 40 * 16, 12 * 16, D_DOWN);
    act_on[SLOT_P1] = 0;
    setScreenOff();
    cam_x = 22 * 16;
    cam_y = 0;
    eng_redraw();
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    setScreenOn();
    ui_fade(0);
    creator(0);
    ui_fade(1);
    return 0;
}

extern u16 ui_busy, cur_set;

int main(void) {
    u16 loaded;
    /* RAM is not cleared at power on: start every variable from a known value */
    seed = 0x1234;
    dbg_goto = 0;
    dbg_mini = 0;
    two_player = 0;
    ui_busy = 0;
    ui_pad = 0;
    hud_dirty = 1;
    area = 0;
    cur_set = 0xFFFF;
    frame_count = 0;
    clock_t = 0;
    pad_now[0] = pad_now[1] = 0xFFFF;
    pad_hit[0] = pad_hit[1] = 0;
    memset(npc_actor, 0, NPC_COUNT);
    memset(&job, 0, sizeof(job));
    sound_init();
    video_init();
    loaded = title();
    ui_fade(1);
    if (loaded) {
        world_load(AREA_APARTMENT, (2 + OX_APARTMENT) * 16 + 8, (3 + OY_APARTMENT) * 16 + 14, D_DOWN);
    } else {
        /* the job interview, in Cliff's office */
        minutes = 180;
        world_load(AREA_GOODWILL, 13 * 16 + 8, 5 * 16 + 8, D_UP);
    }
    dbg_read_cgram();
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
    ui_fade(0);
    if (!loaded) interview();
    else ui_say(MSG_ALARM, 0);
    while (1) {
        if (dbg_mini) {
            /* test hook: jump straight into a minigame */
            u16 g = dbg_mini, x = act_x[0], y = act_y[0], a0 = area;
            dbg_mini = 0;
            if (g < 10) racer_play(g - 1);
            else if (g == 10) hockey_play();
            else if (g == 11) claw_play();
            else if (g >= 20 && g < 30) {
                plat_start = g - 20;
                plat_play();
            }
            else intro_play(0);
            mini_end(a0, x, y, D_DOWN);
        }
        if (dbg_goto) {
            u16 a = dbg_goto - 1;
            dbg_goto = 0;
            world_load(a, dbg_x, dbg_y, D_DOWN);
        }
        player_frame(0);
        if (two_player) player_frame(1);
        npc_frame();
        job_frame();
        world_frame();
        clock_tick();
        cam_follow();
        eng_scroll();
        ui_hud();
        wait_frame();
    }
    return 0;
}

/* ------------------------------------------------------------------ the night: bed saves the day */
void new_day(void) {
    u16 i;
    ui_fade(1);
    job_end_of_day();
    npc_new_day();
    for (i = 0; i < 2; i++) {
        u16 e = pl[i].energy_max;
        if (minutes >= 1200) e = e >> 1;  /* stayed out till 2am: only half rested */
        pl[i].energy = e;
    }
    minutes = 0;
    day++;
    if (day > 28) {
        day = 1;
        season++;
        if (season > 3) {
            season = 0;
            year++;
        }
    }
    job_new_day();
    game_save();
    world_load(AREA_APARTMENT, (2 + OX_APARTMENT) * 16 + 8, (3 + OY_APARTMENT) * 16 + 14, D_DOWN);
    ui_fade(0);
    ui_say(MSG_SAVED, 0);
    if (job.hired) {
        if (weekday() >= 5) ui_say(MSG_DAYOFF, 0);
        else ui_say(MSG_ALARM, 0);
    }
}
