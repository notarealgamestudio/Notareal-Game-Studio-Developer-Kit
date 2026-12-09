/* Super Moonlight Holler - DIRT ROAD BRAWLER, the Lounge arcade cabinet.
   A one-on-one fighter: walk, jump, punch, kick, block (hold back), and throw a Holler Jolt can.
   Ladder: beat Austin, Hattie, Jesse and Rosa, then the champ, Big Jim.  Versus: Player 1 against Player 2. */
#include <snes.h>
#include <string.h>
#include "game.h"

#define GROUND 190
#define ST_IDLE 0
#define ST_PUNCH 1
#define ST_KICK 2
#define ST_HIT 4
#define ST_DOWN 5
#define F_IDLE 0
#define F_WALK 1
#define F_PUNCH 3
#define F_KICK 4
#define F_BLOCK 5
#define F_HIT 6
#define F_DOWN 7

typedef struct {
    s16 x, h, vh;           /* x, height above the road, upward speed (x2) */
    s16 hp;
    u16 state, t, cool, block, walk, wins;
    u16 pad, ai, lvl;       /* controller, computer-controlled, how tough */
    u16 src, bank, pal;
    u16 keys, hit;          /* this frame's buttons (held / pressed) */
} fighter_t;

static fighter_t fz[2];
static s16 can_x[2], can_h[2], can_v[2];
static u16 can_on[2];
static u16 bars_dirty, round_t;
u16 arcade_champ;
static u16 dead(u16 i);

static void put(u16 x, u16 y, u16 tile, u16 pal) {
    bg3map[y * 32 + x] = tile | (pal << 10) | 0x2000;
}

static void bars(u16 who0, u16 who1) {
    u16 i, k;
    for (i = 0; i < 2; i++) {
        s16 hp = dead(i) ? 0 : fz[i].hp;
        u16 n = (hp * 4) / 5, x0 = i ? 21 : 1;
        for (k = 0; k < 10; k++) {
            u16 cell = i ? 9 - k : k;       /* the right bar drains toward the middle */
            u16 v = n > 8 ? 8 : n;
            put(x0 + cell, 1, UI_BAR0 + v, (u16)hp < 30 ? 3 : 2);
            n -= v;
        }
        for (k = 0; k < 2; k++) put(x0 + (i ? 9 - k : k), 3, fz[i].wins > k ? UI_HEART : UI_HEART0, 0);
    }
    ui_num_at(15, 1, round_t / 60, 2, 0);
    (void)who0;
    (void)who1;
    bg3_dirty = 1;
}

static void label(u16 i, u16 who) {
    /* who < 2: a player's name, else a villager's */
    if (who < 2) ui_put_name(i ? 22 : 1, 2, who, 0);
    else ui_text_at(i ? 22 : 1, 2, npc_name[who - 2], 0);
}

static void setup(u16 i, u16 who, u16 pad, u16 ai, u16 lvl, u16 pal) {
    fighter_t *f = &fz[i];
    memset(f, 0, sizeof(*f));
    f->x = i ? 192 : 64;
    f->hp = 100;
    f->pad = pad;
    f->ai = ai;
    f->lvl = lvl;
    f->pal = pal;
    if (who < 2) {
        u16 sh = pl[who].style * 2 + pl[who].skirt;
        f->src = fight_farm[sh * 2];
        f->bank = fight_farm[sh * 2 + 1];
    } else {
        u16 r = who - 2;            /* roster index here */
        f->src = fight_npc[r * 2];
        f->bank = fight_npc[r * 2 + 1];
    }
    act_on[pal] = 1;
    act_slot[pal] = pal * 2;
    act_solid[pal] = 0;
}

static void draw(u16 i) {
    fighter_t *f = &fz[i], *o = &fz[i ^ 1];
    u16 fr, a = f->pal;
    switch (f->state) {
    case ST_PUNCH: fr = F_PUNCH; break;
    case ST_KICK: fr = F_KICK; break;
    case ST_HIT: fr = F_HIT; break;
    case ST_DOWN: fr = F_DOWN; break;
    default:
        if (f->block) fr = F_BLOCK;
        else if (f->walk) fr = F_WALK + ((frame_count >> 3) & 1);
        else fr = F_IDLE;
    }
    act_x[a] = f->x;
    act_y[a] = GROUND - f->h;
    act_fsrc[a] = f->src + fr * 256;
    act_fbank[a] = f->bank;
    act_attr[a] = 0x20 | (f->pal << 1) | (o->x < f->x ? 0x40 : 0);
}

/* the computer's buttons */
static void think(u16 i) {
    fighter_t *f = &fz[i], *o = &fz[i ^ 1];
    s16 dx = o->x - f->x, ad = dx < 0 ? -dx : dx;
    u16 r = rnd() & 255, toward = dx > 0 ? KEY_RIGHT : KEY_LEFT, away = dx > 0 ? KEY_LEFT : KEY_RIGHT;
    u16 keys = f->keys & (KEY_LEFT | KEY_RIGHT);
    f->hit = 0;
    if (!(r & 7)) {
        /* every few frames, decide what to do */
        keys = 0;
        if ((o->state == ST_PUNCH || o->state == ST_KICK || can_on[i ^ 1]) && (rnd() % 10) < 3 + f->lvl) keys = away;
        else if (ad > 34) {
            keys = toward;
            if (!f->cool && (rnd() % 40) < 1 + f->lvl) f->hit = KEY_Y;
        } else if (ad < 18 && (rnd() & 3) == 0) keys = away;
        if ((rnd() % 50) < 2) f->hit |= KEY_UP;
    }
    if (ad <= 30 && !f->hit && (rnd() % 60) < 3 + f->lvl * 2) f->hit = (rnd() & 1) ? KEY_A : KEY_B;
    f->keys = keys;
}

static void damage(u16 i, u16 dmg) {
    fighter_t *f = &fz[i];
    if (f->state == ST_DOWN) return;
    if (f->block && f->h == 0) {
        dmg = dmg / 4 + 1;
        sfx(SFX_HIT);
    } else {
        sfx(SFX_PUNCH);
        f->state = ST_HIT;
        f->t = 14;
    }
    f->hp -= dmg;
    f->x += fz[i ^ 1].x < f->x ? 6 : -6;
    bars_dirty = 1;
}

static void step(u16 i) {
    fighter_t *f = &fz[i], *o = &fz[i ^ 1];
    s16 dir = o->x > f->x ? 1 : -1;
    u16 keys, hit;
    if (f->ai) think(i);
    else {
        f->keys = pad_now[f->pad];
        f->hit = pad_hit[f->pad];
    }
    keys = f->keys;
    hit = f->hit;
    f->walk = 0;
    f->block = 0;
    if (f->cool) f->cool--;
    /* jumping */
    if (f->h || f->vh) {
        f->h += f->vh >> 1;
        f->vh -= 1;
        if (f->h <= 0) {
            f->h = 0;
            f->vh = 0;
        }
    }
    if (f->state == ST_HIT || f->state == ST_DOWN) {
        if (f->state == ST_HIT && !--f->t) f->state = ST_IDLE;
        return;
    }
    if (f->state == ST_PUNCH || f->state == ST_KICK) {
        u16 active = f->state == ST_PUNCH ? 8 : 12;
        if (f->t == active) {
            s16 d = o->x - f->x, reach = f->state == ST_PUNCH ? 22 : 28;
            if (d < 0) d = -d;
            if (d <= reach && (o->h - f->h) < 20 && (f->h - o->h) < 20) damage(i ^ 1, f->state == ST_PUNCH ? 6 : 9);
        }
        if (!--f->t) f->state = ST_IDLE;
        return;
    }
    /* walking; holding back from the other fighter is blocking */
    if (keys & (KEY_LEFT | KEY_RIGHT)) {
        s16 mv = (keys & KEY_RIGHT) ? 2 : -2;
        if ((mv > 0) != (dir > 0)) {
            mv /= 2;
            f->block = 1;
        }
        f->x += mv;
        f->walk = 1;
    }
    if ((hit & KEY_UP) && !f->h) f->vh = 14;
    if (hit & KEY_A) {
        f->state = ST_PUNCH;
        f->t = 12;
    } else if (hit & KEY_B) {
        f->state = ST_KICK;
        f->t = 18;
    } else if ((hit & KEY_Y) && !f->cool && !can_on[i]) {
        can_on[i] = 1;
        can_x[i] = f->x + dir * 12;
        can_h[i] = f->h + 16;
        can_v[i] = dir * 4;
        f->cool = 90;
    }
}

static void cans(void) {
    u16 i;
    for (i = 0; i < 2; i++) {
        fighter_t *o = &fz[i ^ 1];
        s16 d;
        if (!can_on[i]) {
            oamSetVisible((30 + i) * 4, OBJ_HIDE);
            continue;
        }
        can_x[i] += can_v[i];
        d = can_x[i] - o->x;
        if (d < 0) d = -d;
        if (d < 10 && o->h < 24 && o->state != ST_DOWN) {
            damage(i ^ 1, 12);
            can_on[i] = 0;
        } else if (can_x[i] < 4 || can_x[i] > 252) can_on[i] = 0;
        if (can_on[i]) ui_icon_put(30 + i, 22 + i, can_x[i] - 8, GROUND - can_h[i] - 16, IT_HOLLER_JOLT);
        else oamSetVisible((30 + i) * 4, OBJ_HIDE);
    }
}

/* out of health? (written without a signed compare: the compiler gets those wrong on struct fields) */
static u16 dead(u16 i) {
    u16 h = (u16)fz[i].hp;
    if (!h) return 1;
    if (h & 0x8000) return 1;
    return 0;
}

/* one round; returns the winner (0 or 1) */
static u16 round_go(u16 n, u16 who0, u16 who1) {
    u16 i, w;
    for (i = 0; i < 2; i++) {
        fz[i].x = i ? 192 : 64;
        fz[i].h = fz[i].vh = 0;
        fz[i].hp = 100;
        fz[i].state = ST_IDLE;
        fz[i].cool = 0;
        can_on[i] = 0;
        draw(i);
    }
    round_t = 60 * 60;
    memset(bg3map, 0, 2048);
    label(0, who0);
    label(1, who1);
    bars(who0, who1);
    wait_frame();
    ui_say_num(MSG_ARC_ROUND, 0, n);
    memset(bg3map, 0, 2048);        /* the text box redraws the farm HUD: wipe it for the fight */
    label(0, who0);
    label(1, who1);
    bars(who0, who1);
    while (1) {
        step(0);
        step(1);
        /* no walking through each other, and stay on the screen */
        {
            s16 d = fz[1].x - fz[0].x;
            if (d < 14 && d > -14) {
                if (d >= 0) { fz[0].x -= 1; fz[1].x += 1; }
                else { fz[0].x += 1; fz[1].x -= 1; }
            }
            for (i = 0; i < 2; i++) {
                if (fz[i].x < 16) fz[i].x = 16;
                if (fz[i].x > 240) fz[i].x = 240;
            }
        }
        cans();
        draw(0);
        draw(1);
        if (round_t) round_t--;
        if (bars_dirty || (round_t % 60) == 0) {
            bars_dirty = 0;
            bars(who0, who1);
        }
        wait_frame();
        /* separate tests: this compiler mishandles || between function calls */
        if (dead(0)) break;
        if (dead(1)) break;
        if (!round_t) break;
    }
    if (dead(0)) w = 1;
    else if (dead(1)) w = 0;
    else w = (u16)fz[1].hp > (u16)fz[0].hp ? 1 : 0;     /* time up: more health left wins */
    fz[w ^ 1].state = ST_DOWN;
    if (dead(w ^ 1)) fz[w ^ 1].hp = 0;
    draw(w ^ 1);
    for (i = 0; i < 2; i++) can_on[i] = 0;
    cans();
    fz[w].wins++;
    bars(who0, who1);
    for (i = 0; i < 60; i++) wait_frame();
    return w;
}

/* best of three; returns the winner */
static u16 match(u16 who0, u16 who1) {
    u16 n = 1, w = 0;
    fz[0].wins = fz[1].wins = 0;
    while (fz[0].wins < 2 && fz[1].wins < 2) {
        w = round_go(n++, who0, who1);
        if (fz[0].ai || fz[1].ai) ui_say(w == 0 ? MSG_ARC_YOU : MSG_ARC_THEM, 0);
        else ui_say(w == 0 ? MSG_ARC_P1 : MSG_ARC_P2, 0);
    }
    return fz[0].wins >= 2 ? 0 : 1;
}

void arcade(u16 p) {
    u16 labels[3], n = 0, mode, ax = act_x[0], ay = act_y[0], bx = act_x[1], by = act_y[1], won = 0, r;
    ui_say(MSG_ARC_HI, 0);
    labels[n++] = W_LADDER;
    if (two_player) labels[n++] = W_VERSUS;
    labels[n++] = W_LEAVE;
    mode = ui_menu(n, labels, 0);
    if (mode == n - 1) return;
    if (gold < 25) {
        ui_say(MSG_NOT_ENOUGH, 0);
        return;
    }
    gold -= 25;
    ui_say(MSG_ARC_HOW, 0);
    ui_busy = 1;
    ui_fade(1);
    world_load(AREA_ARCADESTAGE, 64, GROUND, D_RIGHT);
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    for (r = 0; r < 32; r++) act_on[r] = 0;
    if (mode == 1) {
        /* versus: each player on their own controller */
        setup(0, 0, 0, 0, 0, 0);
        setup(1, 1, 1, 0, 0, 1);
        player_palette(0);
        player_palette(1);
        draw(0);
        draw(1);
        ui_fade(0);
        won = match(0, 1);
        ui_say(won ? MSG_ARC_VS_P2 : MSG_ARC_VS_P1, 0);
    } else {
        /* the ladder: you on the left, the next challenger on the right (Big Jim last) */
        u16 other = p ^ 1;
        ui_fade(0);
        for (r = 0; r < ROSTER_N; r++) {
            setup(0, p, p, 0, 0, p);
            setup(1, 2 + r, 0, 1, r, other);
            player_palette(p);
            eng_src = chr_pal_tab[fight_chr[r] * 2];
            eng_srcb = chr_pal_tab[fight_chr[r] * 2 + 1];
            eng_dst = (u16)&pal_ram[other * 16];
            eng_dstb = 0x7E;
            eng_len = 32;
            eng_copy();
            pal_dirty |= 1 << other;
            if (match(p, 2 + fight_who[r]) != 0) {
                ui_say(MSG_ARC_LOST, 0);
                break;
            }
            if (r + 1 < ROSTER_N) ui_say(MSG_ARC_NEXT, 0);
        }
        if (r == ROSTER_N) {
            add_gold(arcade_champ ? 100 : 1000);
            arcade_champ = 1;
            friend_pts[NPC_JIM] = friend_pts[NPC_JIM] > 200 ? 250 : friend_pts[NPC_JIM] + 50;
            ui_say(MSG_ARC_CHAMP, 0);
        }
    }
    for (r = 0; r < 2; r++) oamSetVisible((30 + r) * 4, OBJ_HIDE);
    ui_fade(1);
    memset(bg3map, 0, 2048);
    bg3_dirty = 1;
    world_load(AREA_LOUNGE, ax, ay, D_UP);
    if (two_player) {
        act_x[1] = bx;
        act_y[1] = by;
        player_palette(1);
    }
    player_palette(0);
    ui_busy = 0;
    ui_hud_force();
    ui_fade(0);
    minutes += 60;      /* an hour gone, just like that */
}
