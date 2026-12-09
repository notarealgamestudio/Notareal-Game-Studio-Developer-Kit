/* Super Moonlight Holler - start-up, title, the day loop */
#include <snes.h>
#include <string.h>
#include "game.h"

player_t pl[2];
u16 gold, day, season, year, minutes, weather, weather_next, frame_count;
u16 tool_lv[8];
u8 friend_pts[NPC_COUNT], talked_today[NPC_COUNT], gifted_today[NPC_COUNT], met[NPC_COUNT];
u16 ship_value, two_player, can_water;
u16 pad_now[2], pad_hit[2];
static u16 seed = 0x1234;
static u16 clock_t;
extern u8 heart_seen[NPC_COUNT];
u8 dbg_cg[128];
u16 dbg_goto, dbg_x, dbg_y, dbg_shop;   /* tests: set dbg_goto = area + 1 to jump there */
void dbg_read_cgram(void) {
    u16 i;
    *(vuint8 *)0x2121 = 0;
    for (i = 0; i < 128; i++) dbg_cg[i] = *(vuint8 *)0x213B;
}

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

static void video_init(void) {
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
        pl[i].item[0] = IT_HOE;
        pl[i].item[1] = IT_WATERING_CAN;
        pl[i].item[2] = IT_AXE;
        pl[i].item[3] = IT_PICKAXE;
        pl[i].item[4] = IT_SCYTHE;
        pl[i].count[0] = pl[i].count[1] = pl[i].count[2] = pl[i].count[3] = pl[i].count[4] = 1;
        pl[i].ch = i ? CH_SAM : CH_REBECCA;
        pl[i].hp = 100;
        pl[i].hp_max = 100;
    }
    pl[0].item[5] = IT_TURNIP_SEEDS;
    pl[0].count[5] = 15;
    pl[1].item[5] = IT_POTATO_SEEDS;
    pl[1].count[5] = 5;
    gold = 500;
    day = 1;
    season = 0;
    year = 1;
    minutes = 0;
    weather = 0;
    weather_next = 0;
    ship_value = 0;
    can_water = 40;
    memset(tool_lv, 0, sizeof(tool_lv));
    memset(friend_pts, 0, sizeof(friend_pts));
    memset(met, 0, sizeof(met));
    memset(talked_today, 0, sizeof(talked_today));
    memset(gifted_today, 0, sizeof(gifted_today));
    memset(heart_seen, 0, NPC_COUNT);
    mine_floor = 0;
    mine_deepest = 0;
    {
        extern u16 moon_crown_got;
        extern u16 arcade_champ;
        moon_crown_got = 0;
        arcade_champ = 0;
    }
    two_player = 0;
    family_new();
    life_new();
    town_new();
    ext_new();
    skills_new();
    extras_new();
    farm_new();
    pigs_new();
}

/* ------------------------------------------------------------------ two players: which controller is which?
   Player 2 must press A on controller 2. If the press arrives on controller 1 instead (common with LAN netplay
   when both devices are mapped to port 1), say so instead of letting one controller drive both farmers. */
static u16 pad_check(void) {
    u16 t = 0, warned = 0;
    ui_clear_box();
    ui_box(2, 8, 28, 7);
    ui_text_at(4, 9, W_P2_PRESS, 0);
    ui_text_at(4, 11, W_P2_SKIP, 0);
    bg3_dirty = 1;
    while (1) {
        wait_frame();
        t++;
        if (pad_hit[1] & (KEY_A | KEY_START)) {
            sfx(SFX_HEART);
            ui_clear_box();
            return 1;
        }
        if ((pad_hit[0] & KEY_A) && t > 20) {
            sfx(SFX_ERROR);
            if (!warned) {
                ui_box(2, 8, 28, 7);
                ui_text_at(4, 9, W_P2_WRONG, 0);
                ui_text_at(4, 10, W_P2_WRONG2, 0);
                ui_text_at(4, 11, W_P2_WRONG3, 0);
                ui_text_at(4, 13, W_P2_SKIP, 0);
                bg3_dirty = 1;
                warned = 1;
            }
        }
        if (pad_hit[0] & KEY_B) {
            ui_clear_box();
            return 0;
        }
    }
}

/* ------------------------------------------------------------------ the four save slots */
extern u16 save_slot, slot_info[4];
extern u8 slot_name[2][10];
u16 slot_peek(u16 s);
void slot_erase(u16 s);

static void put_glyph_arrow(u16 x, u16 y, u16 on) {
    ui_arrow_at(x, y, on);
}

static void clear_slots(void) {
    ui_clear_rect(1, 8, 30, 11);
}

static void slots_draw(u16 sel) {
    u16 s, y, k;
    ui_box(1, 8, 30, 11);
    ui_text_at(3, 8, W_PICK_A_SAVE, 0);
    for (s = 0; s < 4; s++) {
        y = 9 + s * 2;
        put_glyph_arrow(2, y, s == sel);
        ui_num_at(3, y, s + 1, 1, 0);
        k = slot_peek(s);
        if (!k) {
            ui_text_at(5, y, W_EMPTY, 0);
            continue;
        }
        ui_put_str(5, y, slot_name[0], 0);
        if (k == 2) ui_put_str(15, y, slot_name[1], 0);
        ui_text_at(5, y + 1, season_text[slot_info[1] & 3], 0);
        ui_num_at(12, y + 1, slot_info[0], 2, 0);
        ui_text_at(15, y + 1, W_YEAR, 0);
        ui_num_at(20, y + 1, slot_info[2], 2, 0);
        if (k == 2) ui_text_at(24, y + 1, W_CO_OP, 0);
    }
    bg3_dirty = 1;
}

/* returns the slot in the low bits, 0x80 set when the player picked Continue */
static u16 pick_slot(void) {
    u16 sel = 0, labels[3], k;
    for (k = 0; k < 4; k++)
        if (slot_peek(k)) {
            sel = k;
            break;
        }
    while (1) {
        slots_draw(sel);
        ui_busy = 1;
        while (1) {
            wait_frame();
            if (pad_hit[0] & (KEY_UP | KEY_DOWN)) {
                sfx(SFX_MENU_MOVE);
                if (pad_hit[0] & KEY_UP) sel = (sel + 3) & 3;
                else sel = (sel + 1) & 3;
                for (k = 0; k < 4; k++) put_glyph_arrow(2, 9 + k * 2, k == sel);
                bg3_dirty = 1;
            }
            if (pad_hit[0] & (KEY_A | KEY_START)) break;
        }
        sfx(SFX_MENU_OK);
        ui_busy = 0;
        if (!slot_peek(sel)) return sel;
        labels[0] = W_CONTINUE;
        labels[1] = W_NEW_GAME;
        labels[2] = W_BACK;
        k = ui_menu(3, labels, 0);
        if (k == 0) return sel | 0x80;
        if (k == 1) {
            slots_draw(sel);
            if (ui_yesno(MSG_SLOT_ERASE)) {
                slot_erase(sel);
                return sel;
            }
        }
    }
}

/* ------------------------------------------------------------------ title screen */
static u16 title(void) {
    u16 labels[2], has, pick;
    game_new();
    world_load(AREA_MEADOW, 22 * 16, 15 * 16, D_DOWN);
    act_on[SLOT_P1] = 0;
    setScreenOff();
    cam_x = 10 * 16;
    cam_y = 1 * 16;
    eng_redraw();
    ui_clear_box();
    ui_box(3, 3, 26, 5);
    ui_text_at(5, 4, W_TITLE, 0);
    ui_text_at(8, 6, W_TITLE2, 0);
    bg3_dirty = 1;
    setScreenOn();
    ui_fade(0);
    /* press A on the title, then pick one of the four save slots */
    while (!(pad_hit[0] & (KEY_A | KEY_START))) wait_frame();
    (void)has;
    pick = pick_slot();
    save_slot = pick & 3;
    if (pick & 0x80) {
        ui_fade(1);
        game_load(0);
        return 1;
    }
    clear_slots();
    game_new();
    labels[0] = W_1_PLAYER;
    labels[1] = W_2_PLAYERS;
    pick = ui_menu(2, labels, 0);
    creator(0);
    if (pick == 1 && pad_check()) {
        creator(1);
        two_player = 1;
    }
    ui_fade(1);
    return 0;
}

extern u16 ui_busy, cur_set;
extern u8 npc_actor[NPC_COUNT];
extern u8 heart_seen[NPC_COUNT];

int main(void) {
    u16 loaded;
    /* RAM is not cleared at power on: start every variable from a known value */
    seed = 0x1234;
    dbg_goto = 0;
    two_player = 0;
    statue_odds = 10000;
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
    sound_init();
    video_init();
    studio_logo();              /* NOTAREAL Game Studio, before anything else */
    music(MUS_FARM);
    video_init();               /* the logo used the graphics memory: set it up again for the opening */
    intro();
    cur_set = 0xFFFF;           /* the intro overwrote the map graphics: load them again */
    video_init();
    loaded = title();
    ui_fade(1);
    if (loaded) {
        world_load(AREA_FARMHOUSE, 6 * 16 + 8, 7 * 16, D_DOWN);
    } else {
        world_load(AREA_FARM, 10 * 16 + 8, 9 * 16, D_DOWN);
    }
    dbg_read_cgram();
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    ui_hud_force();
    ui_fade(0);
    if (!loaded) ui_say(MSG_WELCOME, 0);
    while (1) {
        /* second controller: press START to join, START+SELECT to leave */
        if (!two_player && (pad_hit[1] & KEY_START)) {
            if (!pl[1].name[0]) {
                u16 kx = act_x[0], ky = act_y[0];
                creator(1);
                act_x[0] = kx;
                act_y[0] = ky;
                hud_dirty = 1;
                ui_hud_force();
            }
            two_player = 1;
            world_safe_spot(act_x[0], act_y[0], ((act_y[0] - 2) >> 4) * 64 + (act_x[0] >> 4));
            player_spawn(1, spawn_x, spawn_y, pl[0].face);
            say_player = 1;
            ui_say(MSG_P2JOIN, 0);
            say_player = 0;
        } else if (two_player && (pad_now[1] & KEY_SELECT) && (pad_hit[1] & KEY_START)) {
            two_player = 0;
            act_on[SLOT_P2] = 0;
            pl[1].on = 0;
            ui_say(MSG_P2LEAVE, 0);
        }
        if (dbg_shop) {
            u16 sh = dbg_shop - 1;
            dbg_shop = 0;
            ui_shop(sh);
        }
        if (dbg_goto) {
            u16 a = dbg_goto - 1;
            dbg_goto = 0;
            world_load(a, dbg_x, dbg_y, D_DOWN);
        }
        player_frame(0);
        if (two_player) player_frame(1);
        npc_frame();
        family_frame();
        if (area == AREA_MINE) mine_frame();
        else pigs_frame();
        life_frame();
        town_frame();
        world_frame();
        ext_frame();
        /* the clock: 10 game minutes every 7 seconds (like Stardew); indoors too */
        if (!ui_busy && ++clock_t >= 42) {
            clock_t = 0;
            minutes++;
            if (!(minutes & 1)) ext_tick();
            if ((minutes % 10) == 0) hud_dirty = 1;
            if (minutes == 180 || minutes == 360 || minutes == 660 || minutes == 840) npc_spawn_area();   /* folks move on */
            if (minutes >= 1200) {
                /* 2am: you pass out where you stand */
                ui_say(MSG_PASSOUT, 0);
                gold = gold > 100 ? gold - 100 : 0;
                new_day();
            }
        }
        cam_follow();
        eng_scroll();
        ui_hud();
        wait_frame();
    }
    return 0;
}

/* ------------------------------------------------------------------ the night */
void new_day(void) {
    u16 shipped = 0;
    u16 i;
    ui_fade(1);
    if (area == AREA_FARM) farm_store();
    farm_new_day();
    pigs_new_day();
    family_new_day();
    family_after_pigs();
    life_new_day();
    extras_new_day();
    town_new_day();
    npc_new_day();
    ext_new_day();
    more_new_day();
    shipped = ship_value;
    add_gold(ship_value);
    ship_value = 0;
    for (i = 0; i < 2; i++) {
        u16 e = pl[i].energy_max;
        if (minutes >= 1200) e = e >> 1;  /* passed out: only half rested */
        pl[i].energy = e;
    }
    can_water = 40 + tool_lv[1] * 20;
    minutes = 0;
    weather = weather_next;
    i = rnd() & 15;
    weather_next = (season == 3) ? (i < 4 ? 3 : 0) : (i < 3 ? 1 : (i == 3 && season == 1 ? 2 : 0));
    day++;
    if (day > 28) {
        day = 1;
        season++;
        if (season > 3) {
            season = 0;
            year++;
        }
    }
    game_save();
    world_load(AREA_FARMHOUSE, 6 * 16 + 8, 7 * 16, D_DOWN);
    ui_fade(0);
    ship_report(shipped);
    if (day == 1) ui_say(MSG_SEASON, 0);
    family_morning();
    ext_morning();
    town_morning();
}
