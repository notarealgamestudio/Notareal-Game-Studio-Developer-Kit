/* Super Moonlight Holler - Clyde's guinea pigs (hutch, feeding, petting, breeding, wild pigs) and the old mill */
#include <snes.h>
#include <string.h>
#include "game.h"

pig_t pigs[MAX_PIGS];
static u8 pig_actor[MAX_PIGS];
static u8 pig_dir[MAX_PIGS], pig_t_[MAX_PIGS], pig_walk[MAX_PIGS];
static u16 fluff_waiting;
u16 bowls_full;
static u8 wild_trust[4];
static u8 wild_actor[4];
static u16 n_wild;
u16 pig_born;

void pigs_new(void) {
    memset(pigs, 0, sizeof(pigs));
    /* Clyde's pair: Biscuit the sow and Peanut the boar */
    pigs[0].on = 1; pigs[0].coat = 0; pigs[0].sex = 0; pigs[0].hearts = 3; pigs[0].name = 0; pigs[0].age = 30;
    pigs[1].on = 1; pigs[1].coat = 1; pigs[1].sex = 1; pigs[1].hearts = 3; pigs[1].name = 1; pigs[1].age = 30;
    fluff_waiting = 0;
    bowls_full = 0;
    pig_born = 0;
    n_wild = 0;
    memset(wild_trust, 0, sizeof(wild_trust));
}

static void pig_gfx(u16 a, u16 coat, u16 dir, u16 walk) {
    u16 facing = dir == D_DOWN ? 0 : (dir == D_UP ? 1 : 2);
    u16 f = (coat * 3 + facing) * 2 + (walk ? ((frame_count >> 3) & 1) : 0);
    act_fsrc[a] = animals_ptr[0] + f * 128;
    act_fbank[a] = animals_ptr[1];
    act_attr[a] = 0x2C | (dir == D_LEFT ? 0x40 : 0);   /* priority 2, palette 6 */
}

static void load_animal_pal(void) {
    eng_src = animals_ptr[2];
    eng_srcb = animals_ptr[3];
    eng_dst = (u16)&pal_ram[6 * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 1 << 6;
}

void pigs_spawn(void) {
    u16 i, k = 0, a;
    memset(pig_actor, 0, sizeof(pig_actor));
    n_wild = 0;
    if (area == AREA_HUTCH) {
        load_animal_pal();
        for (i = 0; i < MAX_PIGS; i++) {
            if (!pigs[i].on) continue;
            a = SLOT_ANIMAL + k++;
            pig_actor[i] = a;
            act_on[a] = 2;
            act_x[a] = (5 + (i % 6)) * 16 + 8;
            act_y[a] = (6 + (i / 6) * 2) * 16 + 8;
            act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
            act_solid[a] = 0;
            pig_dir[i] = rnd() & 3;
            pig_t_[i] = rnd() & 63;
            pig_gfx(a, pigs[i].coat, pig_dir[i], 0);
        }
    } else if (area == AREA_MEADOW) {
        /* wild guinea pigs near the mill */
        load_animal_pal();
        for (i = 0; i < 3; i++) {
            a = SLOT_ANIMAL + i;
            wild_actor[i] = a;
            act_on[a] = 2;
            act_x[a] = (14 + i * 5) * 16 + 8;
            act_y[a] = (20 + (i & 1) * 3) * 16 + 8;
            act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
            act_solid[a] = 0;
            pig_gfx(a, 3 + i, D_DOWN, 0);
        }
        n_wild = 3;
    }
}

void pigs_frame(void) {
    u16 i, a;
    if (area != AREA_HUTCH) {
        /* wild ones hop about */
        for (i = 0; i < n_wild; i++) {
            a = wild_actor[i];
            if ((frame_count & 63) == (i * 20)) {
                eng_av = a;
                eng_ax = (rnd() & 2) ? 4 : -4;
                eng_ay = (rnd() & 2) ? 4 : -4;
                eng_move();
            }
        }
        return;
    }
    for (i = 0; i < MAX_PIGS; i++) {
        a = pig_actor[i];
        if (!a) continue;
        if (pig_walk[i]) {
            s16 dx = 0, dy = 0;
            if (pig_dir[i] == D_LEFT) dx = -1;
            else if (pig_dir[i] == D_RIGHT) dx = 1;
            else if (pig_dir[i] == D_UP) dy = -1;
            else dy = 1;
            eng_av = a;
            eng_ax = dx;
            eng_ay = dy;
            eng_move();
            if (eng_ret || !--pig_walk[i]) {
                pig_walk[i] = 0;
                pig_t_[i] = 30 + (rnd() & 63);
            }
        } else if (!--pig_t_[i]) {
            pig_dir[i] = rnd() & 3;
            pig_walk[i] = 8 + (rnd() & 15);
        }
        pig_gfx(a, pigs[i].coat, pig_dir[i], pig_walk[i]);
    }
}

u16 pig_at(u16 cx, u16 cy) {
    u16 i, a;
    for (i = 0; i < MAX_PIGS; i++) {
        a = pig_actor[i];
        if (a && (act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy) return i;
    }
    for (i = 0; i < n_wild; i++) {
        a = wild_actor[i];
        if (a && (act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy) return 0x80 | i;
    }
    return 0xFF;
}

void pig_pet(u16 p, u16 i) {
    if (i & 0x80) {
        /* a wild guinea pig: bring it treats on three days and it comes home with you */
        u16 w = i & 0x7F, item = pl[p].item[pl[p].sel], k;
        if (item != IT_VEGGIE_TREAT) {
            ui_say(MSG_PIG_SHY, 0);
            return;
        }
        inv_take(p, pl[p].sel, 1);
        if (++wild_trust[w] < 3) {
            ui_say(MSG_PIG_FED, 0);
            return;
        }
        for (k = 0; k < MAX_PIGS; k++)
            if (!pigs[k].on) break;
        if (k == MAX_PIGS) {
            ui_say(MSG_PIG_FULL, 0);
            return;
        }
        pigs[k].on = 1;
        pigs[k].coat = 3 + w;
        pigs[k].sex = rnd() & 1;
        pigs[k].hearts = 1;
        pigs[k].name = (k + 2) & 15;
        pigs[k].age = 10;
        wild_trust[w] = 0;
        ui_say(MSG_PIG_HOME, 0);
        return;
    }
    if (!pigs[i].petted) {
        pigs[i].petted = 1;
        if (pigs[i].hearts < 5) pigs[i].hearts++;
    }
    say_item = 0;
    ui_say_num(MSG_PIG_PET, pig_names[pigs[i].name], pigs[i].hearts);
}

void pigs_hutch(u16 p) {
    u16 labels[3], k;
    if (fluff_waiting) {
        if (inv_add(p, IT_PIG_FLUFF, fluff_waiting)) {
            ui_say_num(MSG_FLUFF, 0, fluff_waiting);
            fluff_waiting = 0;
        }
    }
    ui_say(MSG_HUTCH, 0);
    labels[0] = W_FEED;
    labels[1] = W_BACK;
    k = ui_menu(2, labels, 0);
    if (k == 0) {
        if (bowls_full) {
            ui_say(MSG_PIGFED, 0);
        } else if (inv_count(p, IT_PIG_PELLETS)) {
            inv_remove(p, IT_PIG_PELLETS, 1);
            bowls_full = 1;
            ui_say(MSG_PIGFED, 0);
        } else if (inv_count(p, IT_VEGGIE_TREAT)) {
            inv_remove(p, IT_VEGGIE_TREAT, 1);
            bowls_full = 2;
            ui_say(MSG_PIGFED, 0);
        } else {
            ui_say(MSG_PIGNOFOOD, 0);
        }
    }
}

/* the night in the hutch: fed and petted pigs get happier, happy pigs leave fluff, pairs may have babies */
void pigs_new_day(void) {
    u16 i, sow = 0xFF, boar = 0xFF, n = 0;
    for (i = 0; i < MAX_PIGS; i++) {
        pig_t *g = &pigs[i];
        if (!g->on) continue;
        n++;
        if (g->age < 255) g->age++;
        if (bowls_full) {
            if (bowls_full == 2 && g->hearts < 5) g->hearts++;
        } else if (g->hearts) {
            g->hearts--;
        }
        if (g->hearts >= 3 && bowls_full && g->age > 7) {
            fluff_waiting++;
            if (g->sex == 0 && sow == 0xFF) sow = i;
            if (g->sex == 1 && boar == 0xFF) boar = i;
        }
        g->petted = 0;
    }
    bowls_full = 0;
    if (sow != 0xFF && boar != 0xFF && n < MAX_PIGS && (rnd() & 7) == 0) {
        /* a pup: its coat mixes its parents' (main colour from one, patches from the other) */
        for (i = 0; i < MAX_PIGS; i++)
            if (!pigs[i].on) break;
        pigs[i].on = 1;
        {
            u16 a = pigs[sow].coat, b = pigs[boar].coat;
            u16 c = (rnd() & 1) ? a : b;
            if ((rnd() & 7) == 0) c = rnd() & 7;   /* now and then, something new */
            else if (rnd() & 1) c = (a + b) & 7;
            pigs[i].coat = c;
        }
        pigs[i].sex = rnd() & 1;
        pigs[i].hearts = 2;
        pigs[i].age = 0;
        pigs[i].name = (i + 2) & 15;
        pig_born = i + 1;
    }
}

/* the Old Holler Mill grinds wheat into flour and corn into pig pellets */
void mill_use(u16 p) {
    u16 labels[3], k, w = inv_count(p, IT_WHEAT), c = inv_count(p, IT_CORN);
    ui_say(MSG_MILL, 0);
    if (!w && !c) {
        ui_say(MSG_MILL_NONE, 0);
        return;
    }
    labels[0] = W_WHEAT;
    labels[1] = W_CORN;
    labels[2] = W_BACK;
    k = ui_menu(3, labels, 0);
    if (k == 0 && w) {
        inv_remove(p, IT_WHEAT, w);
        inv_add(p, IT_FLOUR, w);
        say_item = IT_FLOUR;
        ui_say(MSG_MILL_DONE, 0);
    } else if (k == 1 && c) {
        inv_remove(p, IT_CORN, c);
        inv_add(p, IT_PIG_PELLETS, c * 3);
        say_item = IT_PIG_PELLETS;
        ui_say(MSG_MILL_DONE, 0);
    }
}
