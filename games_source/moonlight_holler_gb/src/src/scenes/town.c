#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "probe.h"
#include "game.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/sound.h"
#include "shared/style.h"

static const uint8_t pig_tile[PIGS] = {SP_PIG_A, SP_PIG_B, SP_PIG_C};

/* ====================================================================== sprites */

static uint8_t band[20];
static OAM_item_t *oam;
static uint8_t s_x, s_y, s_t, s_p;

void put(void) BANKED {
    uint8_t a, b;
    OAM_item_t *o = oam++;
    if (s_y > 0 && s_y < 160) {
        a = s_y > 16 ? (uint8_t)((uint8_t)(s_y - 16) >> 3) : 0;
        b = s_y > 9 ? (uint8_t)((uint8_t)(s_y - 9) >> 3) : 0;
        if (band[a] < 10 && band[b] < 10) {
            band[a]++;
            if (b != a) {
                band[b]++;
            }
            o->y = s_y;
            o->x = s_x;
            o->tile = s_t;
            o->prop = s_p;
            return;
        }
    }
    o->y = 0;
}

void wide(void) BANKED {
    uint8_t left = s_t;
    if (s_p & S_FLIPX) {
        s_t++;
        put();
        s_t = left;
    } else {
        put();
        s_t++;
    }
    s_x += 8;
    put();
}

/* a 16x16 person: head palette hp, body palette bp, tiles base.. (head, body, walking body) */
void person(uint8_t sx, uint8_t sy, uint8_t base, uint8_t hp, uint8_t bp, uint8_t flip, uint8_t walk) BANKED {
    s_x = sx;
    s_y = (uint8_t)(sy - 8);
    s_t = base;
    s_p = (uint8_t)(hp | flip);
    wide();
    s_x = sx;
    s_y = sy;
    s_t = walk ? (uint8_t)(base + 4) : (uint8_t)(base + 2);
    s_p = (uint8_t)(bp | flip);
    wide();
}


void draw(void) BANKED {
    uint8_t i, vx = view_x;
    mover_t *m;
    npc_t *n;
    uint8_t walk = (uint8_t)(hmoving && (hstep & 8));
    uint8_t flip = hdir == DIR_LEFT ? S_FLIPX : 0;
    memset(band, 0, sizeof(band));
    fx_sprites();
    oam = &shadow_OAM[SLOT_HERO];
    person((uint8_t)(hx - 4 - vx + 8), (uint8_t)(hy - view_y + 16), active ? SP_P2 : SP_P1, active ? 2 : 0, active ? 3 : 1, flip, walk);
    if (area == AREA_FARM) {
        for (i = 0, m = crows; i < CROWS; i++, m++) {
            s_x = (uint8_t)(m->x + 8 - vx);
            s_y = m->state ? (uint8_t)(m->y + 16) : 0;
            s_t = (m->state == 1 || (m->state == 3 && (frame & 16))) ? SP_CROW : SP_CROW_FLY;
            s_p = (uint8_t)(6 | (m->x < m->tx ? S_FLIPX : 0));
            put();
        }
        for (i = 0, m = hens; i < HENS; i++, m++) {
            s_x = (uint8_t)(m->x + 8 - vx);
            s_y = (uint8_t)(m->y + 16);
            s_t = (m->state & 2) ? SP_CHICKEN_PECK : SP_CHICKEN;
            s_p = (uint8_t)(hen_pal[i] | ((m->state & 1) ? S_FLIPX : 0));
            put();
        }
        for (i = 0, m = pigs; i < PIGS; i++, m++) {
            s_x = (uint8_t)(m->x + 8 - vx);
            s_y = (uint8_t)(m->y + 16);
            s_t = farm_pig_tile(i);
            s_p = (uint8_t)(4 | (m->state ? S_FLIPX : 0));
            wide();
        }
        s_x = (uint8_t)(pigs[bubble_pig].x + 18 - vx);
        s_y = bubble_time ? (uint8_t)(pigs[bubble_pig].y + 7) : 0;
        s_t = SP_BUBBLE;
        s_p = 7;
        put();
        s_x = (uint8_t)(32 - vx);
        s_y = 74;
        s_t = SP_BOWL;
        put();
        for (i = 22; i < SLOT_HUD; i++) {
            shadow_OAM[i].y = 0;
        }
        oam = &shadow_OAM[SLOT_HUD];
        for (i = 0; i < 2; i++) {
            if (crew_hired[i] && crew_cx[i] && hour >= 8 && hour < 17) {
                person((uint8_t)(crew_cx[i] - 4 + 8 - vx), (uint8_t)(crew_cy[i] + 16), npc_base[2 + i], npc_head_pal[2 + i], npc_body_pal[2 + i],
                       0, (uint8_t)((frame & 16) != 0));
            } else {
                shadow_OAM[SLOT_HUD + i * 4].y = 0;
                shadow_OAM[SLOT_HUD + i * 4 + 1].y = 0;
                shadow_OAM[SLOT_HUD + i * 4 + 2].y = 0;
                shadow_OAM[SLOT_HUD + i * 4 + 3].y = 0;
                oam += 4;
            }
        }
        for (i = 0; i < DROPS; i++) {
            s_x = (uint8_t)(drops[i].x + 8 - vx);
            s_y = drops[i].life ? (uint8_t)(drops[i].y + 16) : 0;
            s_t = SP_DROP;
            put();
        }
    } else {
        if (area == AREA_CAVE1 || area == AREA_CAVE2) {
            mine_sprites();
        }
        if (area == AREA_MILL) {
            mill_sprites();
        }
        forage_sprites();
        oam = &shadow_OAM[SLOT_BUDDY];
        for (i = 0, n = npcs; i < nnpc; i++, n++) {
            if (n->x == 255) {
                continue;
            }
            person((uint8_t)(n->x - 4 - vx + 8), (uint8_t)(n->y - view_y + 16), npc_base[n->look], npc_head_pal[n->look],
                   npc_body_pal[n->look], n->dir == DIR_LEFT ? S_FLIPX : 0, (uint8_t)(n->moving && (n->step & 8)));
        }
    }
}
void report(void) BANKED {
    uint8_t i, n = 0;
    for (i = 0; i < CROWS; i++) {
        if (crows[i].state && crows[i].state < 4) {
            n++;
        }
    }
    forge_tick = frame;
    forge_px = hx;
    forge_py = hy;
    forge_health = gp_happy;
    forge_enemies = n;
    forge_shots = shots;
    forge_kills = kills;
    forge_objective = harvested;
}
/* ====================================================================== entering and the frame loop */

void seed(void) BANKED {
    uint8_t i;
    for (i = 0; i < FIELD_PLOTS; i++) {
        plot[i] = P_TILL;
        if (i < 8) {
            plot[i] = P_TILL | P_PLANT | RIPE;
        } else if (i < 16 && (i & 1)) {
            plot[i] = P_TILL | P_PLANT | 1;
        }
    }
    for (i = FIELD_PLOTS; i < PLOTS; i++) {
        plot[i] = 0;
    }
    plot[FIELD_PLOTS] = P_TILL | P_PLANT | RIPE;
    plot[FIELD_PLOTS + 1] = P_TILL | P_PLANT | RIPE;
    plot[FIELD_PLOTS + 2] = P_TILL;
    crops[CUKE] = 2;
    crops[PEPPER] = 1;
    crops[LETTUCE] = 2;
    crops[CORN] = 2;
    crops[HAY] = 3;
    seeds[CUKE] = 6;
    seeds[PEPPER] = 4;
    seeds[LETTUCE] = 6;
    seeds[CORN] = 4;
    seeds[HAY] = 6;
    for (i = 0; i < ITEMS; i++) {
        items[i] = 0;
    }
    gp_happy = 3;
    hen_happy = 3;
    gold = 50;
    earned = 0;
    energy = ENERGY_MAX;
    energy_cap = ENERGY_MAX;
    tool = TOOL_HAND;
    rain = 0;
    weather = WX_SUN;
    memset(xp, 0, sizeof(xp));
    mine_max = 1;
    mine_floor = 1;
    mill_reset();
    help_reset();
    board_roll();
    ribbons = 0;
    fair_day = 0;
    hunger = 40;
    fun = 40;
    asp_tier[0] = asp_tier[1] = asp_tier[2] = 0;
    needs_new_day();
    passout = 0;
    day = 1;
    hour = 8;
    minute = 0;
    minute_tick = 0;
    active = 0;
    harvested = 0;
    shots = 0;
    kills = 0;
    area = AREA_FARM;
    hx = 72;
    hy = 56;
    hdir = DIR_DOWN;
    for (i = 0; i < PIGS; i++) {
        pigs[i].x = pigs[i].tx = (uint8_t)(26 + i * 10);
        pigs[i].y = pigs[i].ty = (uint8_t)(38 + i * 6);
        pigs[i].timer = (uint8_t)(20 + i * 25);
        pigs[i].state = i & 1;
    }
    for (i = 0; i < HENS; i++) {
        hens[i].x = hens[i].tx = (uint8_t)(146 + i * 5);
        hens[i].y = hens[i].ty = (uint8_t)(50 + i * 10);
        hens[i].timer = (uint8_t)(10 + i * 20);
        hens[i].state = 0;
    }
    farm_animals_init();
    mine_new_day();
    ready = 1;
}

void town_enter(void) BANKED {
    DISPLAY_OFF;
    if (!ready) {
        seed();
    }
    frame = 0;
    ui_mode = M_PLAY;
    hud_y = 0;
    rt_scene_enter();
    style_common();
    area_load();
    set_sprite_palette(0, 8, farm_spr_pal);
    light_calc();
    set_light();
    hud_draw();
    move_win(7, 128);
    SHOW_WIN;
    camera_snap();
    move_bkg(view_x, view_y);
    hmoving = 0;
    farm_creatures_reset();
    plots_redraw();
    draw();
    SHOW_SPRITES;
    SHOW_BKG;
    DISPLAY_ON;
    area_music();
    report();
}

#ifdef HOST_TEST
void town_debug_goto(uint8_t id, uint8_t tx, uint8_t ty) {
    go(id, tx, ty, DIR_DOWN);
}
uint8_t town_debug_area(void) {
    return area;
}
void town_debug_state(uint8_t *out) {
    uint8_t i;
    out[0] = area; out[1] = hx; out[2] = hy; out[3] = view_x; out[4] = view_y; out[5] = gold;
    out[6] = day; out[7] = hour; out[8] = ui_mode; out[9] = quest[0]; out[10] = quest[1];
    memcpy(out + 11, crops, 5);
    for (i = 0; i < nnpc && i < 4; i++) {
        out[16 + i * 2] = npcs[i].x;
        out[17 + i * 2] = npcs[i].y;
    }
}
void town_debug_give(uint8_t kind, uint8_t n) {
    crops[kind] = n;
}
void town_debug_time(uint8_t h) {
    hour = h;
    minute = 0;
    minute_tick = 0;
    light_calc();
    set_light();
    hud_dirty |= HD_CLOCK;
}
void town_debug_npc(uint8_t i) {
    if (i < nnpc) {
        hx = (uint8_t)(npcs[i].x - 6);
        hy = npcs[i].y;
        hdir = DIR_RIGHT;
        camera_snap();
    }
}
#endif

uint8_t town_get_day(void) BANKED {
    return day;
}

uint8_t town_get_happy(uint8_t species) BANKED {
    return species == ANIMAL_CHICKEN ? hen_happy : gp_happy;
}

uint8_t play_frame(uint8_t keys, uint8_t pressed) BANKED {
    uint8_t mx, my, r, fx, fy;
    hero_move(keys);
    camera();
    if (check_exits()) {
        return SECTION_TOWN;
    }
    if (passout) {
        passout = 1;
        sleep_now();
        return SECTION_TOWN;
    }
    if (!welcomed) {
        welcomed = 1;
        dialog_open(DLG_WELCOME);
        return SECTION_TOWN;
    }
    if (!(frame & 31)) {
        help_poll();
    }
    mx = hx;
    my = hy;
    if (pressed & J_START) {
        sound_effect();
        menu_request = MENU_MAIN;
        return SECTION_MENU;
    }
    if (pressed & J_B) {
        tool = (uint8_t)(tool + 1 >= TOOLS ? 0 : tool + 1);
        hud_dirty |= HD_TOOLS;
        sound_effect();
    }
    /* the pixel just in front of the hero */
    fx = (uint8_t)(mx + 4);
    fy = (uint8_t)(my + 5);
    if (hdir == DIR_LEFT) fx -= 8; else if (hdir == DIR_RIGHT) fx += 8;
    else if (hdir == DIR_UP) fy -= 8; else fy += 8;
    if (pressed & J_A) {
        r = interact();
        if (r == 255) {
            return SECTION_TOWN;
        }
        if (r) {
            return r;
        }
        if (area == AREA_CAVE1 || area == AREA_CAVE2) {
            mine_action(fx, fy);
        }
        if (area == AREA_MILL) {
            mill_action(fx, fy);
        }
        if (area != AREA_FARM && area != AREA_CAVE1 && area != AREA_CAVE2) {
            forage_action(fx, fy);
        }
        if (tool == TOOL_ROD) {
            fish_action(fx, fy);
        }
        if (area == AREA_FARM) {
            if (!farm_tool(fx, fy) && tool == TOOL_HAND) {
                if (mx < 80 && my >= 16 && my < 76) {
                    feed_pigs();
                } else if (mx >= 128 && my >= 40 && my < 88) {
                    feed_hens();
                }
            }
            spray_wait = 0;
        }
    }
    if (area == AREA_FARM) {
        if ((keys & J_A) && tool == TOOL_CAN) {
            if (spray_wait) {
                spray_wait--;
            } else if (energy) {
                spray((uint8_t)(mx + 4), my, hdir);
                spray_wait = 12;
                if (((shots & 3) == 0) && energy) {
                    energy--;
                    hud_dirty |= HD_ENERGY;
                }
            }
        }
        drops_update();
        if (frame & 1) {
            crows_update(mx, my);
        } else {
            pigs_update();
            hens_update();
            clock_update();
        }
    } else {
        if (area == AREA_CAVE1 || area == AREA_CAVE2) {
            mine_update();
        }
        if (area == AREA_MILL) {
            mill_update();
        }
        fish_update();
        if (frame & 1) {
            npcs_update();
        } else {
            clock_update();
        }
    }
    return SECTION_TOWN;
}

uint8_t town_frame(uint8_t keys, uint8_t prev) BANKED {
    uint8_t pressed = (uint8_t)(keys & ~prev);
    uint8_t next = SECTION_TOWN;
    if (ui_mode == M_TALK) {
        dialog_input(pressed);
    } else if (ui_mode == M_MENU) {
        menu_input(pressed);
    } else {
        next = play_frame(keys, pressed);
        if (next == SECTION_TOWN) {
            if (area == AREA_FARM && (pressed & J_A)) {
                sound_effect();
            } else if (redraws) {
                plot_draw(redraw[--redraws]);
            } else if (!(frame & 1)) {
                hud_update();
            }
        }
    }
    if (pending_section && next == SECTION_TOWN) {
        next = pending_section;
        pending_section = 0;
    }
    sound_music(frame);
    frame++;
    if (ui_mode == M_PLAY && next == SECTION_TOWN) {
        move_bkg(view_x, view_y);
        if (LY_REG < 62 || LY_REG >= 144) {
            draw();
        }
    }
    report();
    return next;
}
