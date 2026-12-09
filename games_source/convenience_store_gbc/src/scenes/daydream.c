/* Built with love and passion on retroable.dev */
#pragma bank 255

#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "lw/lw.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"
#include "lw/gen_music.h"
#include "shared/style.h"
#include "ldv/ldv_play.h"

#define PARTY_MAX 60

static const char *const area_names[4] = {"AREA 1 FOREST", "AREA 2 CAVE", "AREA 3 SNOW", "AREA 4 CASTLE"};
static const uint8_t boss_figs[4] = {FIG_BOSS, FIG_GOLEM, FIG_WYRM, FIG_KING};

static uint8_t area;
/* hallucination mode (Chapter 2+): the boss steps out of the phone; no running, no exit until it ends */
uint8_t dream_mode;
uint8_t dream_area;
uint8_t dream_result;      /* 1 = Austin won, 2 = Austin fell */
static uint8_t dream_end;
static uint8_t boss;
static uint8_t foe_hp;
static uint8_t party_hp;
static uint8_t mp;
static uint8_t potions;
static uint8_t cursor;
static uint8_t enemy_turn;
static uint8_t spark;
static uint8_t frame;
static rt_actor_t *foe;

static void report(void) {
    forge_tick++;
    forge_px = 24;
    forge_py = (uint8_t)(104 + cursor * 8);
    forge_health = 3;
    forge_enemies = rt_count(RT_ENEMY);
    forge_shots = 0;
    forge_kills = rt_stats.kills;
    forge_objective = area;
}

static void say(const char *text) {
    style_text(1, 16, text, 18);
}

static void draw_stats(void) {
    uint8_t i;
    for (i = 0; i < 4; i++) {
        set_bkg_tile_xy(2, (uint8_t)(11 + i), i == cursor ? T_M_CURSOR : FONT_TILE);
    }
    style_number(15, 12, party_hp, 3);
    style_number(15, 13, mp, 3);
    style_number(15, 14, foe_hp, 3);
}

static void new_foe(void) {
    style_pals(2, 3, area_pal + area * 12, 5, boss_pal + area * 4);
    foe_hp = boss ? (uint8_t)(40 + area * 15) : (uint8_t)(16 + area * 6);
    if (!foe) {
        foe = rt_spawn_actor(RT_ENEMY, 128, 72, FIG_SLIME);
    }
    style_text(1, 15, (dream_mode && story_dream_ctx == 1) ? "THE HOST     " : area_names[area], 13);
    style_text(15, 15, boss ? "BOSS" : "", 4);
    draw_stats();
}

static void hit_foe(uint8_t damage) {
    spark = 12;
    sound_chime();
    if (foe_hp > damage) {
        foe_hp -= damage;
        enemy_turn = 40;
        return;
    }
    foe_hp = 0;
    if (rt_stats.kills < 255) {
        rt_stats.kills++;
    }
    if (!boss) {
        boss = 1;
        say("SLIME DOWN. BOSS");
    } else if (dream_mode) {
        dream_result = 1;
        dream_end = 120;
        say("IT FADES OUT");
        return;
    } else {
        boss = 0;
        say("BOSS DEFEATED");
        if (++area == 4) {
            area = 0;
            life_add(50);
            say("ALL 4 BOSSES. WIN");
        }
    }
    new_foe();
}

static void choose(void) {
    if (cursor == 0) {
        say("FIGHT - HIT");
        hit_foe((uint8_t)(5 + (rt_random() & 3) + life.fitness / 6));
    } else if (cursor == 1) {
        if (potions) {
            potions--;
            party_hp = party_hp + 25 > PARTY_MAX ? PARTY_MAX : party_hp + 25;
            say("ITEM - POTION");
            enemy_turn = 40;
        } else {
            say("NO ITEMS LEFT");
        }
    } else if (cursor == 2) {
        if (dream_mode) {
            say("THERE IS NO EXIT");
        } else if (boss) {
            say("CANT RUN FROM BOSS");
        } else {
            boss = 1;
            say("RAN. BOSS AHEAD");
            new_foe();
        }
    } else if (mp >= 5) {
        mp -= 5;
        say("SKILLS - FIRE");
        hit_foe((uint8_t)(12 + (rt_random() & 7)));
    } else {
        say("NO MP LEFT");
    }
    draw_stats();
}

static void foe_attacks(void) {
    uint8_t damage = (uint8_t)(3 + area * 2 + (rt_random() & 3) + (boss ? 3 : 0));
    if (party_hp > damage) {
        party_hp -= damage;
        say("FOE STRIKES");
    } else if (dream_mode) {
        party_hp = 0;
        dream_result = 2;
        dream_end = 120;
        say("YOU WAKE UP");
    } else {
        party_hp = PARTY_MAX;
        mp = 20;
        potions = 3;
        say("PARTY FELL. RETRY");
        new_foe();
    }
    draw_stats();
}

static void draw_all(void) {
    uint8_t slot = 0;
    uint8_t i;
    for (i = 0; i < 4; i++) {
        slot = style_fig(slot, (uint8_t)(24 + (i & 1) * 16), (uint8_t)(48 + i * 14), FIG_HERO4, i, i);
    }
    if (foe && !(spark & 2)) {
        slot = style_fig(slot, foe->x, foe->y, boss ? boss_figs[area] : FIG_SLIME, boss ? 5 : 4, boss ? 5 : 4);
    }
    if (spark) {
        spark--;
        slot = style_icon(slot, (uint8_t)(foe->x + 2), (uint8_t)(foe->y - 6), ICON_SPARK, 6);
    }
    style_hide(slot);
}

static uint8_t ldv_done;

void daydream_enter(void) BANKED {
    /* from the phone: the full Last Daydream V RPG. The story's hallucinations (dream_mode) keep the
     * scripted one-on-one boss fight below. */
    if (!dream_mode) {
        ldv_play();
        ldv_done = 1;
        return;
    }
    sound_song(SONG_TITLE);
    life_init();
    rt_scene_enter();
    style_screen(dream_map, dream_attr, dream_bg_pal, dream_spr_pal);
    foe = 0;
    boss = 0;
    party_hp = PARTY_MAX;
    mp = 20;
    potions = 3;
    cursor = 0;
    enemy_turn = 0;
    spark = 0;
    frame = 0;
    dream_end = 0;
    if (dream_mode) {
        boss = 1;
        area = dream_area & 3;
        dream_result = 0;
    }
    new_foe();
    say(dream_mode ? "THIS IS NOT A GAME" : "A SLIME APPEARS");
    draw_all();
    report();
}

uint8_t daydream_frame(uint8_t keys, uint8_t prev) BANKED {
    (void)prev;
    if (ldv_done) {
        ldv_done = 0;
        return SECTION_TOWN;
    }
    rt_frame_begin(keys);
    if (dream_end) {
        if (--dream_end == 0) {
            dream_mode = 0;
            rt_frame_end();
            return SECTION_TOWN;
        }
    } else if (rt_pressed(RT_B)) {
        if (!dream_mode) {
            return SECTION_TOWN;
        }
        say("THERE IS NO EXIT");
    } else if (enemy_turn) {
        if (--enemy_turn == 0) {
            foe_attacks();
        }
    } else {
        if (rt_pressed(RT_UP)) {
            cursor = (uint8_t)((cursor - 1) & 3);
            draw_stats();
        }
        if (rt_pressed(RT_DOWN)) {
            cursor = (uint8_t)((cursor + 1) & 3);
            draw_stats();
        }
        if (rt_pressed(RT_A)) {
            choose();
        }
    }
    if (rt_pressed(RT_A)) {
        sound_effect();
    }
    sound_music(frame);
    frame++;
    rt_frame_end();
    draw_all();
    report();
    return SECTION_DAYDREAM;
}
