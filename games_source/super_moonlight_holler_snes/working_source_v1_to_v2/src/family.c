/* Super Moonlight Holler - the two farmers as a couple: hearts, the Moon Pendant, the wedding,
   a baby to raise (baby -> toddler -> child) who grows up into the farm's own farmhand */
#include <snes.h>
#include <string.h>
#include "game.h"

#define KID_ACT 24          /* actor (and VRAM slot) for the little one */
#define KID_PAL 5           /* sprite palette: villagers on the farm make do with 2..4 */
#define BABY_DAYS 14        /* days of care as a baby, a toddler, a child */
#define TODDLER_DAYS 14
#define CHILD_DAYS 28

fam_t fam;
u16 ui_pad;                 /* which controller drives ui_menu */
extern u16 bowls_full;

static u16 pending;         /* bit 0 wedding, 1 baby born, 2 grew up, 3 farmhand worked, 4 baby on the way */
static u16 worked;
static u16 kid_walk, kid_timer, kid_face, kid_ax, kid_ay;

void family_new(void) {
    memset(&fam, 0, sizeof(fam));
    ui_pad = 0;
    pending = 0;
}

static u16 other_at(u16 a, u16 cx, u16 cy) {
    return act_on[a] && (act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy;
}

static void add_pts(u16 v) {
    u16 f = fam.pts + v;
    fam.pts = f > 250 ? 250 : f;
}

/* ------------------------------------------------------------------ the partner */
static void partner(u16 i) {
    u16 o = 1 - i, item = pl[i].item[pl[i].sel], h = fam.pts / 25;
    say_player = o;             /* '@' is the partner's name */
    if (item == IT_MOON_PENDANT && !fam.married) {
        if (fam.pts < 200) {
            ui_say(MSG_CP_LOW, 0);
        } else {
            u16 yes;
            ui_pad = o;
            yes = ui_yesno(MSG_CP_PROPOSE);
            ui_pad = 0;
            if (yes) {
                inv_remove(i, IT_MOON_PENDANT, 1);
                fam.married = 1;
                ui_say(MSG_CP_YES, 0);
            } else {
                ui_say(MSG_CP_NOTYET, 0);
            }
        }
    } else if (item && item_kind[item] != IK_TOOL && item != IT_MOON_PENDANT) {
        if (fam.gift_today) {
            ui_say(MSG_CP_GIFT_DONE, 0);
        } else {
            say_item = item;
            inv_take(i, pl[i].sel, 1);
            fam.gift_today = 1;
            add_pts(15);
            ui_say(MSG_CP_GIFT, 0);
        }
    } else {
        if (!fam.talk_today) {
            fam.talk_today = 1;
            add_pts(8);
        }
        h = fam.pts / 25;
        ui_say(MSG_CP_TALK0 + (h >= 6 ? 3 : h / 2), 0);
        ui_say_num(MSG_CP_HEARTS, 0, fam.pts / 25);
    }
    say_player = i;
}

/* ------------------------------------------------------------------ the little one */
static void kid_palette(void) {
    u16 *d = &pal_ram[KID_PAL * 16];
    d[0] = 0;
    d[1] = look_fixed[0];
    d[2] = look_skin[fam.skin * 2];
    d[3] = look_skin[fam.skin * 2 + 1];
    d[4] = look_hair[fam.hair * 2];
    d[5] = look_hair[fam.hair * 2 + 1];
    d[6] = look_shirt[fam.shirt * 2];
    d[7] = look_shirt[fam.shirt * 2 + 1];
    d[8] = look_fixed[1];
    d[9] = look_fixed[2];
    d[10] = look_fixed[3];
    d[11] = look_fixed[4];
    d[12] = look_fixed[5];
    d[13] = look_fixed[6];
    d[14] = look_fixed[7];
    d[15] = look_fixed[8];
    pal_dirty |= 1 << KID_PAL;
}

static void kid_gfx(void) {
    u16 f;
    if (fam.stage <= 2) {
        f = (fam.stage == 2 ? 2 : 0) + ((frame_count >> 5) & 1);
        act_fsrc[KID_ACT] = babies_ptr[0] + f * 256;
        act_fbank[KID_ACT] = babies_ptr[1];
        act_attr[KID_ACT] = 0x20 | (7 << 1) | ((fam.stage == 2 && kid_face == D_LEFT) ? 0x40 : 0);
        return;
    }
    {
        static const u8 base[4] = {0, 3, 6, 6};
        u16 sh = fam.style * 2 + fam.skirt;
        f = base[kid_face] + (kid_walk ? ((frame_count >> 3) & 1) + 1 : 0);
        if (fam.stage == 3) {
            act_fsrc[KID_ACT] = kid_tab[sh * 2] + f * 256;
            act_fbank[KID_ACT] = kid_tab[sh * 2 + 1];
        } else {
            act_fsrc[KID_ACT] = farmer_tab[sh * 2] + f * 256;
            act_fbank[KID_ACT] = farmer_tab[sh * 2 + 1];
        }
        act_attr[KID_ACT] = 0x20 | (KID_PAL << 1) | (kid_face == D_LEFT ? 0x40 : 0);
    }
}

/* where the little one is at this time of day (tile), or 0 */
static u16 kid_place(void) {
    u16 b = minutes < 360 ? 0 : (minutes < 720 ? 1 : 2);
    if (!fam.stage) return 0;
    if (fam.stage <= 2) {
        if (area != AREA_FARMHOUSE) return 0;
        if (fam.stage == 1) { kid_ax = 4; kid_ay = 3; }
        else { kid_ax = 6; kid_ay = 9; }
        return 1;
    }
    if (fam.stage == 3) {
        if (b < 2 && weather != 1 && weather != 2 && area == AREA_FARM) { kid_ax = 13; kid_ay = 12; return 1; }
        if ((b == 2 || weather == 1 || weather == 2) && area == AREA_FARMHOUSE) { kid_ax = 6; kid_ay = 9; return 1; }
        return 0;
    }
    /* the farmhand: fields in the morning, town in the afternoon, home at night */
    if (b == 0 && area == AREA_FARM) { kid_ax = 16; kid_ay = 14; return 1; }
    if (b == 1 && area == AREA_TOWN) { kid_ax = 33; kid_ay = 14; return 1; }
    if (b == 2 && area == AREA_FARMHOUSE) { kid_ax = 9; kid_ay = 9; return 1; }
    return 0;
}

u16 family_here(void) {
    return fam.stage >= 3 && kid_place();
}

void family_spawn(void) {
    act_on[KID_ACT] = 0;
    if (!kid_place()) return;
    act_on[KID_ACT] = 1;
    act_x[KID_ACT] = kid_ax * 16 + 8;
    act_y[KID_ACT] = kid_ay * 16 + 14;
    act_slot[KID_ACT] = (KID_ACT & 7) * 2 + (KID_ACT >> 3) * 64;
    act_solid[KID_ACT] = 1;
    kid_face = D_DOWN;
    kid_walk = 0;
    kid_timer = 30;
    if (fam.stage >= 3) kid_palette();
    kid_gfx();
}

void family_frame(void) {
    if (!act_on[KID_ACT]) return;
    if (fam.stage == 1) {
        kid_gfx();
        return;
    }
    if (kid_walk) {
        s16 dx = 0, dy = 0;
        switch (kid_face) {
        case D_DOWN: dy = 1; break;
        case D_UP: dy = -1; break;
        case D_LEFT: dx = -1; break;
        default: dx = 1; break;
        }
        if (fam.stage >= 3 || (frame_count & 3) == 0) {
            if (frame_count & 1) {
                eng_av = KID_ACT;
                eng_ax = dx;
                eng_ay = dy;
                eng_move();
            }
        }
        if (!--kid_walk) kid_timer = 50 + (rnd() & 127);
    } else if (!--kid_timer) {
        s16 ox = (s16)(act_x[KID_ACT] >> 4) - kid_ax;
        s16 oy = (s16)(act_y[KID_ACT] >> 4) - kid_ay;
        u16 d = rnd() & 3;
        if (ox > 2) d = D_LEFT;
        else if (ox < -2) d = D_RIGHT;
        else if (oy > 1) d = D_UP;
        else if (oy < -1) d = D_DOWN;
        kid_face = d;
        if (rnd() & 1) kid_walk = 16 + (rnd() & 15);
        else kid_timer = 40 + (rnd() & 63);
    }
    kid_gfx();
}

static void kid_care(u16 i) {
    u16 labels[3];
    if (fam.stage == 4) {
        ui_say(MSG_HAND_TALK0 + rnd() % 3, 0);
        return;
    }
    labels[0] = W_FEED;
    labels[1] = W_PLAY;
    labels[2] = W_TUCK_IN;
    switch (ui_menu(3, labels, 0)) {
    case 0:
        if (fam.fed) ui_say(MSG_BABY_HAPPY, 0);
        else {
            fam.fed = 1;
            ui_say(MSG_BABY_FED, 0);
        }
        break;
    case 1:
        fam.played = 1;
        if (fam.stage == 3) ui_say(MSG_KID_TALK0 + rnd() % 3, 0);
        else ui_say(MSG_BABY_PLAY, 0);
        break;
    default:
        ui_say((fam.fed && fam.played) ? MSG_BABY_TUCK : MSG_KID_NEEDS, 0);
        break;
    }
    (void)i;
}

/* B pressed facing something: is it family? */
u16 family_interact(u16 i, u16 cx, u16 cy) {
    if (two_player && other_at(1 - i, cx, cy)) {
        partner(i);
        return 1;
    }
    if (other_at(KID_ACT, cx, cy)) {
        kid_care(i);
        return 1;
    }
    return 0;
}

/* going to bed: a married couple may talk about a baby */
void family_bed(u16 i) {
    u16 o = 1 - i, yes, same = pl[0].girl == pl[1].girl;
    if (!two_player || fam.married != 2 || fam.stage || fam.baby_wait) return;
    if (fam.asked) {
        fam.asked--;
        return;
    }
    say_player = o;
    ui_pad = o;
    yes = ui_yesno(same ? MSG_BABY_ADOPT_ASK : MSG_BABY_ASK);
    ui_pad = 0;
    if (yes) {
        fam.baby_wait = 14;
        ui_say(same ? MSG_BABY_ADOPT : MSG_BABY_YES, 0);
        if (!same) pending |= 16;
    } else {
        fam.asked = 3;          /* ask again in a few nights */
        ui_say(MSG_BABY_NO, 0);
    }
    say_player = i;
}

/* the night (after the crops grew) */
void family_new_day(void) {
    u16 i;
    if (two_player && pl[0].on && pl[1].on) add_pts(2);    /* a day's work together */
    fam.talk_today = 0;
    fam.gift_today = 0;
    if (fam.married == 1) {
        fam.married = 2;
        pending |= 1;
    }
    if (fam.baby_wait && !--fam.baby_wait) pending |= 2;
    if (fam.stage >= 1 && fam.stage <= 3) {
        u16 need = fam.stage == 1 ? BABY_DAYS : (fam.stage == 2 ? TODDLER_DAYS : CHILD_DAYS);
        if (fam.fed && fam.played) fam.grow++;
        if (fam.grow >= need) {
            fam.grow = 0;
            fam.stage++;
            pending |= 4;
        }
    }
    fam.fed = 0;
    fam.played = 0;
    if (fam.stage == 4) {
        /* the farmhand waters every crop and fills the pig bowls before you wake */
        extern u16 crop_pos[400];
        extern u16 n_crops;
        worked = n_crops;
        for (i = 0; i < n_crops; i++) farm_g[crop_pos[i]] = MT_TILL_WET;
        pending |= 8;
    }
}

void family_after_pigs(void) {
    if (fam.stage == 4) bowls_full = 2;
}

extern void keyboard_name(u16 pad, u8 *name, u16 title);

static void born(void) {
    u16 a = rnd() & 1;
    fam.stage = 1;
    fam.grow = 0;
    fam.girl = rnd() & 1;
    /* a bit of both of you */
    fam.hair = pl[a].hair;
    fam.skin = (pl[0].skin + pl[1].skin + (rnd() & 1)) >> 1;
    fam.shirt = rnd() % N_SHIRT;
    if (pl[0].girl == fam.girl) fam.style = pl[0].style;
    else if (pl[1].girl == fam.girl) fam.style = pl[1].style;
    else fam.style = fam.girl ? 2 : 0;
    fam.skirt = fam.girl ? (rnd() & 1) : 0;
    memset(fam.name, 0, sizeof(fam.name));
    ui_say(MSG_BABY_BORN, 0);
    keyboard_name(0, fam.name, W_NAME_YOUR_BABY);
    if (!fam.name[0]) {
        fam.name[0] = 'M' - 'A' + 28;   /* "Moon" */
        fam.name[1] = 'o' - 'a' + 2;
        fam.name[2] = 'o' - 'a' + 2;
        fam.name[3] = 'n' - 'a' + 2;
    }
    family_spawn();
}

/* after waking up in the farmhouse */
void family_morning(void) {
    u16 p = pending;
    pending = 0;
    if (p & 1) {
        u16 x = act_x[0], y = act_y[0];
        ui_fade(1);
        world_load(AREA_TOWN, 32 * 16 + 8, 17 * 16, D_UP);
        ui_hud_force();
        ui_hud();
        ui_fade(0);
        ui_say(MSG_WEDDING, 0);
        ui_fade(1);
        world_load(AREA_FARMHOUSE, x, y, D_DOWN);
        ui_fade(0);
    }
    if (p & 16) ui_say(MSG_BABY_SOON, 0);
    if (p & 2) born();
    if (p & 4) ui_say(fam.stage == 2 ? MSG_KID_TODDLER : (fam.stage == 3 ? MSG_KID_CHILD : MSG_KID_HAND), 0);
    if ((p & 8) && fam.stage == 4) ui_say_num(MSG_HAND_WORK, 0, worked);
    if (p & 4) family_spawn();
}
