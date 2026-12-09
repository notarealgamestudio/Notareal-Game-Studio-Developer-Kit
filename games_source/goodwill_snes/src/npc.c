/* Goodwill - the people of the plaza: where they are, wandering, talking, gifts, friendship */
#include <snes.h>
#include <string.h>
#include "game.h"

u8 npc_actor[NPC_COUNT];          /* actor index, 0 = not here */
static u8 npc_anchor_x[NPC_COUNT], npc_anchor_y[NPC_COUNT];
static u8 npc_face[NPC_COUNT], npc_timer[NPC_COUNT], npc_walk[NPC_COUNT];
u8 heart_seen[NPC_COUNT];         /* bit n: heart story n told */
static u16 npc_pal_used;

/* the five parts of a day (minutes count from 6am): before 8, 8-noon, lunch 12-12:30, 12:30-4:30, after */
static u16 block(void) {
    if (minutes < 120) return 0;
    if (minutes < 360) return 1;
    if (minutes < 390) return 2;
    if (minutes < 630) return 3;
    return 4;
}

static void load_pal(u16 slot, u16 ch) {
    eng_src = chr_pal_tab[ch * 2];
    eng_srcb = chr_pal_tab[ch * 2 + 1];
    eng_dst = (u16)&pal_ram[slot * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 1 << slot;
}

static void npc_gfx(u16 n) {
    u16 a = npc_actor[n], ch = npc_chr[n], f, face = npc_face[n];
    static const u8 base[4] = {0, 3, 6, 6};
    f = base[face] + (npc_walk[n] ? ((frame_count >> 3) & 1) + 1 : 0);
    act_fsrc[a] = chr_tab[ch * 2] + f * 256;
    act_fbank[a] = chr_tab[ch * 2 + 1];
    act_attr[a] = (act_attr[a] & 0xBF) | (face == D_LEFT ? 0x40 : 0);
}

/* put the villagers who are in this area right now into it */
void npc_spawn_area(void) {
    u16 n, b = block(), k = 0, a, pal = 2, palmax;
    u8 *s;
    palmax = 6;     /* sprite palette 7 belongs to the item icons */
    for (n = 0; n < NPC_COUNT; n++) {
        if (npc_actor[n]) {
            act_on[npc_actor[n]] = 0;
            npc_actor[n] = 0;
        }
    }
    npc_pal_used = 0;
    for (n = 0; n < NPC_COUNT && k < MAX_NPC_ON && pal <= palmax; n++) {
        s = &npc_sched[((n * 7 + (day - 1) % 7) * 5 + b) * 3];   /* same week, every week */
        if (s[0] != area) continue;
        a = SLOT_NPC + k;
        npc_actor[n] = a;
        npc_anchor_x[n] = s[1];
        npc_anchor_y[n] = s[2];
        npc_face[n] = D_DOWN;
        npc_timer[n] = rnd() & 63;
        npc_walk[n] = 0;
        act_on[a] = 1;
        act_x[a] = s[1] * 16 + 8;
        act_y[a] = s[2] * 16 + 14;
        act_slot[a] = (a & 7) * 2 + (a >> 3) * 64;
        act_attr[a] = 0x20 | (pal << 1);
        act_solid[a] = 1;
        load_pal(pal, npc_chr[n]);
        pal++;
        k++;
        npc_gfx(n);
    }
}

/* idle villagers shuffle around their spot now and then */
void npc_frame(void) {
    u16 n, a;
    for (n = 0; n < NPC_COUNT; n++) {
        a = npc_actor[n];
        if (!a) continue;
        if (npc_walk[n]) {
            s16 dx = 0, dy = 0;
            switch (npc_face[n]) {
            case D_DOWN: dy = 1; break;
            case D_UP: dy = -1; break;
            case D_LEFT: dx = -1; break;
            default: dx = 1; break;
            }
            if (frame_count & 1) {
                eng_av = a;
                eng_ax = dx;
                eng_ay = dy;
                eng_move();
            }
            if (!--npc_walk[n]) npc_timer[n] = 60 + (rnd() & 127);
            npc_gfx(n);
        } else if (!--npc_timer[n]) {
            /* pick a direction that keeps them near their spot */
            s16 ox = (s16)(act_x[a] >> 4) - npc_anchor_x[n];
            s16 oy = (s16)(act_y[a] >> 4) - npc_anchor_y[n];
            u16 d = rnd() & 3;
            if (ox > 1) d = D_LEFT;
            else if (ox < -1) d = D_RIGHT;
            else if (oy > 1) d = D_UP;
            else if (oy < -1) d = D_DOWN;
            npc_face[n] = d;
            if (rnd() & 1) npc_walk[n] = 16 + (rnd() & 15);
            else npc_timer[n] = 40 + (rnd() & 63);
            npc_gfx(n);
        }
    }
}

u16 npc_at(u16 cx, u16 cy) {
    u16 n, a;
    for (n = 0; n < NPC_COUNT; n++) {
        a = npc_actor[n];
        if (!a) continue;
        if ((act_x[a] >> 4) == cx && ((act_y[a] - 4) >> 4) == cy) return n;
    }
    return 0xFF;
}

static void add_friend(u16 n, s16 v) {
    s16 f = (s16)friend_pts[n] + v;
    if (f < 0) f = 0;
    if (f > 250) f = 250;
    friend_pts[n] = (u8)f;
}

static u16 in3(u8 *list, u16 item) {
    return list[0] == item || list[1] == item || list[2] == item;
}

void npc_talk(u16 p, u16 n) {
    u16 a = npc_actor[n], item = pl[p].item[pl[p].sel], hearts = friend_pts[n] / 25;
    u16 bday = npc_bday[n * 2] == season && npc_bday[n * 2 + 1] == day;
    if (job_npc_talk(p, n)) return;
    /* turn to face the player */
    if (act_y[p] < act_y[a] - 8) npc_face[n] = D_UP;
    else if (act_y[p] > act_y[a] + 8) npc_face[n] = D_DOWN;
    else npc_face[n] = act_x[p] < act_x[a] ? D_LEFT : D_RIGHT;
    npc_walk[n] = 0;
    npc_timer[n] = 120;
    npc_gfx(n);
    if (!met[n]) {
        met[n] = 1;
        talked_today[n] = 1;
        add_friend(n, 20);
        ui_say(ln_intro[n], npc_name[n]);
        return;
    }
    /* holding a gift? */
    if (item) {
        if (gifted_today[n]) {
            ui_say(MSG_GIFT_DONE, 0);
            return;
        }
        say_item = item;
        if (ui_yesno(MSG_GIVE)) {
            s16 v = 20;
            u16 line = ln_meh[n];
            if (in3(&npc_love[n * 3], item)) { v = 80; line = ln_love[n]; }
            else if (in3(&npc_like[n * 3], item)) { v = 45; line = ln_like[n]; }
            else if (in3(&npc_hate[n * 3], item)) { v = -20; line = ln_hate[n]; }
            if (bday) v = v * 8 > 250 ? 250 : v * 8;
            add_friend(n, v);
            gifted_today[n] = 1;
            inv_take(p, pl[p].sel, 1);
            sfx(v > 0 ? SFX_HEART : SFX_ERROR);
            if (bday && v > 0) ui_say(MSG_BDAY, npc_name[n]);
            ui_say(line, npc_name[n]);
            return;
        }
    }
    if (!talked_today[n]) {
        talked_today[n] = 1;
        add_friend(n, 10);
    }
    /* heart stories, once each, at 2, 4, 6 and 8 hearts */
    {
        u16 k;
        for (k = 0; k < 4; k++) {
            if (hearts >= (k + 1) * 2 && !(heart_seen[n] & (1 << k))) {
                heart_seen[n] |= 1 << k;
                ui_say(ln_hearts[n * 4 + k], npc_name[n]);
                return;
            }
        }
    }
    {
        /* some people have moods: Michelle snaps at you a quarter of the time, Heather can't stop giving tips */
        u16 r = rnd() & 255, k = rnd() % 5;
        if (r < npc_moody[n]) ui_say(ln_alt[n * 5 + k], npc_name[n]);
        else if ((day & 3) == 0) ui_say(ln_season[n * 4 + (season & 3)], npc_name[n]);
        else ui_say(ln_chat[n * 5 + ((day + n) % 5)], npc_name[n]);
    }
}

void npc_new_day(void) {
    u16 n;
    for (n = 0; n < NPC_COUNT; n++) {
        /* a little friendship fades if you never talk (Stardew style, gentler) */
        if (!talked_today[n] && friend_pts[n] > 0 && (rnd() & 3) == 0) friend_pts[n]--;
        talked_today[n] = 0;
        gifted_today[n] = 0;
    }
}
