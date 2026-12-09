/* Super Moonlight Holler - the two farmers: walking, tools, talking, carrying things */
#include <snes.h>
#include "game.h"

static const s16 dir_dx[4] = {0, 0, -1, 1};
static u16 bump[2];

/* a doorway right there, or one more step on (past the flower beds by a front door) */
static u16 door_near(u16 cx, u16 cy) {
    if (door_at(cx, cy)) return 1;
    if (!cy) return 0;
    return door_at(cx, cy - 1);
}
static const s16 dir_dy[4] = {1, -1, 0, 0};
/* frame index for (face, step): down 0-2, up 3-5, side 6-8 */
static const u8 face_base[4] = {0, 3, 6, 6};

void player_spawn(u16 i, u16 x, u16 y, u16 face) {
    player_t *p = &pl[i];
    p->on = 1;
    p->face = face;
    p->busy = 0;
    act_on[i] = 1;
    act_x[i] = x;
    act_y[i] = y;
    act_slot[i] = i * 2;            /* slot k: tile (k%8)*2 + (k/8)*64 */
    act_attr[i] = 0x20 | (i << 1);  /* priority 2, palette i */
    act_solid[i] = 0;               /* players never block each other (or a doorway) */
    player_palette(i);
    player_frame_gfx(i);
}

/* the farmer's colours: skin, hair and shirt picked in the creator, the rest fixed */
void player_palette(u16 i) {
    player_t *p = &pl[i];
    u16 *d = &pal_ram[i * 16];
    d[0] = 0;
    d[1] = look_fixed[0];
    d[2] = look_skin[p->skin * 2];
    d[3] = look_skin[p->skin * 2 + 1];
    d[4] = look_hair[p->hair * 2];
    d[5] = look_hair[p->hair * 2 + 1];
    d[6] = look_shirt[p->shirt * 2];
    d[7] = look_shirt[p->shirt * 2 + 1];
    d[8] = look_fixed[1];
    d[9] = look_fixed[2];
    d[10] = look_fixed[3];
    d[11] = look_fixed[4];
    d[12] = look_fixed[5];
    d[13] = look_fixed[6];
    d[14] = look_fixed[7];
    d[15] = look_fixed[8];
    pal_dirty |= 1 << i;
}

void player_frame_gfx(u16 i) {
    player_t *p = &pl[i];
    u16 f;
    if (p->busy) f = 9 + (p->face == D_UP ? 1 : (p->face >= D_LEFT ? 2 : 0));
    else f = face_base[p->face] + (p->step ? ((p->anim >> 3) & 1) + 1 : 0);
    {
        u16 sh = p->style * 2 + p->skirt;
        act_fsrc[i] = farmer_tab[sh * 2] + f * 256;
        act_fbank[i] = farmer_tab[sh * 2 + 1];
    }
    act_attr[i] = (act_attr[i] & 0xBF) | (p->face == D_LEFT ? 0x40 : 0);
}

/* ------------------------------------------------------------------ inventory */
u16 inv_add(u16 pi, u16 item, u16 n) {
    player_t *p = &pl[pi];
    u16 i;
    for (i = 0; i < INV; i++) {
        if (p->item[i] == item && p->count[i] + n <= 99) {
            p->count[i] += n;
            hud_dirty = 1;
            return 1;
        }
    }
    for (i = 0; i < INV; i++) {
        if (!p->item[i]) {
            p->item[i] = item;
            p->count[i] = n;
            hud_dirty = 1;
            return 1;
        }
    }
    return 0;
}

void inv_take(u16 pi, u16 slot, u16 n) {
    player_t *p = &pl[pi];
    if (p->count[slot] > n) p->count[slot] -= n;
    else {
        p->count[slot] = 0;
        p->item[slot] = 0;
    }
    hud_dirty = 1;
}

u16 inv_count(u16 pi, u16 item) {
    u16 i, n = 0;
    for (i = 0; i < INV; i++)
        if (pl[pi].item[i] == item) n += pl[pi].count[i];
    return n;
}

void inv_remove(u16 pi, u16 item, u16 n) {
    u16 i;
    for (i = 0; i < INV && n; i++) {
        if (pl[pi].item[i] == item) {
            u16 k = pl[pi].count[i] < n ? pl[pi].count[i] : n;
            inv_take(pi, i, k);
            n -= k;
        }
    }
}

void use_energy(u16 pi, u16 n) {
    if (pl[pi].energy > n) pl[pi].energy -= n;
    else pl[pi].energy = 0;
    hud_dirty = 1;
}

/* ------------------------------------------------------------------ the cell in front */
static u16 front_x, front_y;

static void front(u16 i) {
    s16 x = (s16)act_x[i] + dir_dx[pl[i].face] * 12;
    s16 y = (s16)act_y[i] - 4 + dir_dy[pl[i].face] * 12;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    front_x = (u16)x >> 4;
    front_y = (u16)y >> 4;
}

static void interact(u16 i) {
    u16 who, item = pl[i].item[pl[i].sel];
    front(i);
    say_player = i;
    who = npc_at(front_x, front_y);
    if (who != 0xFF) {
        npc_talk(i, who);
        return;
    }
    if (family_interact(i, front_x, front_y)) return;
    if (area == AREA_COOP) {
        who = life_hen_at(front_x, front_y);
        if (who != 0xFF) {
            life_hen_pet(who);
            return;
        }
    }
    /* forage, machines, and putting machines down */
    eng_ax = front_x;
    eng_ay = front_y;
    eng_ocell_get();
    if (eng_ret && (eng_av >> 4) == 7) {
        sfx(SFX_PICKUP);
        life_forage_pick(i, front_x, front_y);
        return;
    }
    if (eng_ret && (eng_av >> 4) == 10) {
        life_machine(i, front_x, front_y);
        return;
    }
    if (eng_ret && (eng_av >> 4) == 12) {
        ui_say(MSG_SAPLING, 0);
        return;
    }
    if (eng_ret && (eng_av >> 4) == 13) {
        sfx(SFX_PICKUP);
        town_egg_pick(front_x, front_y);
        return;
    }
    if (eng_ret && (eng_av >> 4) == 14) {
        sfx(SFX_HARVEST);
        town_fruit(i, front_x, front_y, eng_ret);
        return;
    }
    if (life_place(i, front_x, front_y)) return;
    if (ext_chest_place(i, front_x, front_y)) return;
    if (ext_use_item(i, item)) return;
    if (town_plant(i, front_x, front_y)) return;
    who = pig_at(front_x, front_y);
    if (who != 0xFF) {
        sfx(SFX_GUINEAPIG);
        pig_pet(i, who);
        return;
    }
    if (spot_at(front_x, front_y)) {
        switch (spot_kind) {
        case SP_SIGN: ui_say(sign_text[spot_arg], 0); break;
        case SP_BED:
            if (ui_yesno(MSG_SLEEP)) {
                sfx(SFX_SLEEP);
                family_bed(i);
                new_day();
            }
            break;
        case SP_BIN:
            if (item && item_sell[item] && item_kind[item] != IK_TOOL) {
                u16 n = pl[i].count[pl[i].sel];
                {
                    u16 v = ship_value + item_sell[item] * n;
                    ship_value = v < ship_value ? 65535 : v;
                }
                ship_log(item, n);
                inv_take(i, pl[i].sel, n);
                sfx(SFX_SHIP);
                ui_say(MSG_BIN_ADD, 0);
            } else {
                ui_say(MSG_BIN, 0);
            }
            break;
        case SP_SHOP: {
            /* the shopkeeper stands behind the counter: buy or chat */
            u16 who2 = npc_at(front_x, front_y - 1);
            if (who2 == 0xFF) who2 = npc_at(front_x - 1, front_y - 1);
            if (who2 == 0xFF) who2 = npc_at(front_x + 1, front_y - 1);
            if (who2 != 0xFF && spot_arg == 4) {
                life_smithy(i, who2);
            } else if (who2 != 0xFF) {
                u16 labels[3];
                labels[0] = W_BUY;
                labels[1] = W_TALK;
                labels[2] = W_LEAVE;
                switch (ui_menu(3, labels, 0)) {
                case 0: ui_shop(spot_arg); break;
                case 1: npc_talk(i, who2); break;
                }
            } else {
                ui_shop(spot_arg);
            }
            break;
        }
        case SP_MAIL: town_mail(i); break;
        case SP_TV: tv(i); break;
        case SP_FRIDGE: more_fridge(i); break;
        case SP_HUTCH: pigs_hutch(i); break;
        case SP_MILL: mill_use(i); break;
        case SP_ARCADE: arcade(i); break;
        case SP_BOARD: board(i); break;
        case SP_BUNDLE: life_bundle(i); break;
        case SP_RANCH: life_ranch(i); break;
        case SP_COOP: life_coop_spot(i, spot_arg); break;
        case SP_CART: life_cart(i, spot_arg); break;
        case SP_BUS: life_bus(i, spot_arg); break;
        case SP_STAND: farm_stand(i); break;
        case SP_LETTER: ext_letter(i, spot_arg, front_x, front_y); break;
        case SP_WELL: ui_say(MSG_WELL, 0); break;
        case SP_STOVE: life_cook(i); break;
        case SP_COUNTER: library_counter(i); break;
        case SP_MINE:
            ui_say(MSG_MINE_ENTER, 0);
            mine_enter(0);
            act_x[0] = 9 * 16 + 8;
            act_y[0] = 11 * 16 + 12;
            break;
        }
        return;
    }
    /* harvest crops and forage */
    if (area_flags & F_FARM) {
        if (farm_harvest(i, front_x, front_y)) {
            sfx(SFX_HARVEST);
            return;
        }
    }
    /* eat food you are holding */
    if (item && item_energy[item] && (item_kind[item] == IK_FOOD || item_kind[item] == IK_CROP ||
                                      item_kind[item] == IK_FORAGE || item_kind[item] == IK_FISH ||
                                      item_kind[item] == IK_ANIMAL)) {
        if (ui_yesno(item_name[item])) {
            u16 e = pl[i].energy + item_energy[item];
            sfx(SFX_EAT);
            pl[i].energy = e > pl[i].energy_max ? pl[i].energy_max : e;
            inv_take(i, pl[i].sel, 1);
            ext_eat(i, item);
        }
    }
}

static void tool_sound(u16 item) {
    if (item == IT_HOE) sfx(SFX_HOE);
    else if (item == IT_WATERING_CAN) sfx(SFX_WATER);
    else if (item == IT_AXE) sfx(SFX_AXE);
    else if (item == IT_PICKAXE) sfx(SFX_PICK);
    else if (item == IT_SWORD || item == IT_SCYTHE) sfx(SFX_CAST);
    else if (item_kind[item] == IK_SEED) sfx(SFX_PLANT);
}

static void use_item(u16 i) {
    u16 item = pl[i].item[pl[i].sel];
    /* A at the bed works like B */
    front(i);
    if (spot_at(front_x, front_y)) {
        if (spot_kind == SP_BED) {
            interact(i);
            return;
        }
    }
    if (!item) return;
    if (item_kind[item] != IK_TOOL && item_kind[item] != IK_SEED) {
        interact(i);
        return;
    }
    if (pl[i].energy < 2 && item_kind[item] == IK_TOOL) {
        ui_say(MSG_TIRED, 0);
        return;
    }
    front(i);
    pl[i].busy = 14;
    tool_sound(item);
    if (item == IT_FISHING_ROD) {
        extern u16 fish_go(u16 p);
        u16 g;
        eng_ax = front_x;
        eng_ay = front_y;
        eng_cell_get();
        g = eng_av;
        if (g & 2) {
            ext_dismount(i);
            fish_go(i);
            ext_fish_show(i, 0, 0, 0);
        }
        pl[i].busy = 0;
        return;
    }
    if (item == IT_SWORD) {
        if (area == AREA_MINE) mine_attack(i);
        return;
    }
    if (item == IT_PICKAXE && mine_rock(i, front_x, front_y)) {
        use_energy(i, 2);
        return;
    }
    if (item_kind[item] == IK_TOOL) use_energy(i, 2);
    if (area_flags & F_FARM) {
        if (item == IT_HOE || item == IT_WATERING_CAN) {
            /* upgraded: a row of 3, 5 or 7 tiles */
            u16 n = 1 + 2 * tool_lv[item - 1], k, any = 0;
            s16 x = front_x, y = front_y;
            for (k = 0; k < n; k++) {
                if (x < 0 || y < 0) break;
                if (farm_use(i, x, y, item)) any = 1;
                else if (k) break;
                x += dir_dx[pl[i].face];
                y += dir_dy[pl[i].face];
            }
            if (any) return;
        } else if (farm_use(i, front_x, front_y, item)) return;
    }
    world_debris_tool(i, front_x, front_y, item);
}

void player_frame(u16 i) {
    player_t *p = &pl[i];
    u16 k = pad_now[i], hit = pad_hit[i];
    s16 dx = 0, dy = 0;
    if (!p->on) return;
    if ((frame_count & 15) == (i << 3)) ext_unstuck(i);
    if (p->busy) {
        p->busy--;
        player_frame_gfx(i);
        return;
    }
    if (k & KEY_LEFT) { dx = -1; p->face = D_LEFT; }
    else if (k & KEY_RIGHT) { dx = 1; p->face = D_RIGHT; }
    if (k & KEY_UP) { dy = -1; if (!dx) p->face = D_UP; }
    else if (k & KEY_DOWN) { dy = 1; if (!dx) p->face = D_DOWN; }
    if (dx || dy) {
        /* 1.5 pixels a frame; a little faster when running with R held */
        u16 sp = (frame_count & 1) ? 2 : 1;
        if (k & KEY_R) sp++;
        sp = ext_speed(i, sp);
        p->step = 1;
        p->anim++;
        /* in two-player mode, nobody walks off the screen */
        if (two_player) {
            u16 o = i ^ 1;
            s16 ndx = (s16)act_x[i] + dx * sp - (s16)act_x[o];
            s16 ndy = (s16)act_y[i] + dy * sp - (s16)act_y[o];
            if (ndx > 224 || ndx < -224) dx = 0;
            if (ndy > 176 || ndy < -176) dy = 0;
        }
        {
            u16 ox = act_x[i], oy = act_y[i], bed;
            eng_av = i;
            eng_ax = dx * sp;
            eng_ay = dy * sp;
            eng_move();
            u16 still = 0;
            if (act_y[i] == oy) still = 1;
            if (dx) still = 0;
            if (!dy) still = 0;
            if (still) {
                /* bumped into something walking up or down: slide over into a doorway beside us */
                u16 cx = act_x[i] >> 4, cy = (act_y[i] - 2) >> 4, ny = dy < 0 ? cy - 1 : cy + 1, sub = act_x[i] & 15;
                s16 slide = 0;
                /* (nested tests: this compiler mishandles && and || around function calls) */
                if (door_near(cx, ny)) {
                    /* the doorway is straight ahead but we're clipping its edge: centre up */
                    if (sub < 7) slide = 1;
                    else if (sub > 9) slide = -1;
                } else {
                    if (cx) {
                        if (door_near(cx - 1, ny)) {
                            if (sub < 12) slide = -1;
                        }
                    }
                    if (!slide) {
                        if (door_near(cx + 1, ny)) {
                            if (sub > 4) slide = 1;
                        }
                    }
                }
                if (slide) {
                    eng_av = i;
                    eng_ax = slide;
                    eng_ay = 0;
                    eng_move();
                }
                /* walking into the bed: lie down (like pressing B at it) */
                bed = 0;
                if (spot_at(cx, ny)) {
                    if (spot_kind == SP_BED) bed = 1;
                }
                if (bed) {
                    if (++bump[i] == 20) interact(i);
                } else bump[i] = 0;
            } else if (dx && !dy && act_x[i] == ox) {
                u16 cx = act_x[i] >> 4, cy = (act_y[i] - 2) >> 4;
                u16 bx = cx + 1;
                if (dx < 0) bx = cx - 1;
                bed = 0;
                if (spot_at(bx, cy)) {
                    if (spot_kind == SP_BED) bed = 1;
                }
                if (bed) {
                    if (++bump[i] == 20) interact(i);
                } else bump[i] = 0;
            } else bump[i] = 0;
        }
    } else {
        p->step = 0;
        bump[i] = 0;
    }
    if (hit & KEY_Y) {
        /* next item */
        u16 n = 0;
        do {
            p->sel = (p->sel + 1) % INV;
        } while (!p->item[p->sel] && ++n < INV);
        hud_dirty = 1;
    }
    if (hit & KEY_L) {
        u16 n = 0;
        do {
            p->sel = p->sel ? p->sel - 1 : INV - 1;
        } while (!p->item[p->sel] && ++n < INV);
        hud_dirty = 1;
    }
    ui_pad = i;     /* menus answer to whoever opened them */
    if (hit & KEY_A) use_item(i);
    else if (hit & KEY_B) interact(i);
    else if (hit & KEY_X) ui_bag(i);
    else if (hit & KEY_START) {
        u16 labels[4];
        labels[0] = W_CRAFT;
        labels[1] = W_SKILLS;
        labels[2] = W_SAVE;
        labels[3] = W_BACK;
        switch (ui_menu(4, labels, 0)) {
        case 0: life_craft(i); break;
        case 1: skills_show(i); break;
        case 2:
            game_save();
            ui_say(MSG_SAVED, 0);
            break;
        }
    }
    ui_pad = 0;
    player_frame_gfx(i);
}
