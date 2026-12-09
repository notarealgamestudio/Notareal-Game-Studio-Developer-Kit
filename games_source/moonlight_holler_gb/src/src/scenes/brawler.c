#pragma bank 255
/* Built with love and passion on retroable.dev */
/* Dirt Road Brawler 2 - the arcade cabinet in the lounge.  This file is the flow around the fights: title,
 * fighter select (with each fighter's move list), the arcade ladder, rounds, "FINISH 'EM", continue, ending.
 * The fighting itself is in brawl_core.c, the joypad and CPU in brawl_input.c, drawing in brawl_gfx.c. */

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "art.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/brawl.h"
#include "scenes/brawl_gen.h"
#include "scenes/scenes.h"
#include "shared/music.h"
#include "shared/sound.h"
#include "shared/style.h"

#define PH_TITLE 0
#define PH_SELECT 1
#define PH_VS 2
#define PH_INTRO 3
#define PH_FIGHT 4
#define PH_KO 5
#define PH_FINISH 6
#define PH_ROUND_END 7
#define PH_CONTINUE 8
#define PH_ENDING 9
#define PH_PAUSE 10

#define MODE_ARCADE 0
#define MODE_VERSUS 1
#define MODE_TRAIN 2

#define phase br_phase
#define wait br_wait
uint8_t br_phase, br_wait; /* global so the emulator tests can see them */
uint8_t br_auto;           /* tests: non-zero makes player 1 a CPU of that level */
static uint8_t gmode, cursor, round_no, timer, tick, ladder, picking, rival_pick;
static uint8_t you_kind, jim_open, finisher_done, result, prev_keys, stage;
static uint16_t score, hiscore;
static uint8_t foe_order[4];

static const char *const kind_name[5] = {"DUKE", "MAE", "BUBBA", "LULU", "BIG JIM"};
static const char *const kind_style[5] = {"All-round farmhand", "Fast high kicker", "Slow but heavy", "Charge fighter",
                                          "The final boss"};
static const char *const kind_moves[5][4] = {
    {"D,DF,F+P Corn Toss", "F,D,DF+P Haymaker", "D,DB,B+K Hay Hook", "D,F,D,F+P SUPER"},
    {"D,DB,B+K Twister", "F,D,DF+K Swallow", "D,DF,F+K Hoof Flurry", "D,F,D,F+K SUPER"},
    {"B,D,F+P Hog Tie", "hold B,F+P Barrel", "D,DF,F+K Belly Bump", "D,F,D,F+P SUPER"},
    {"hold B,F+P Bee Line", "hold D,U+K Kite", "D,DF,F+K Sting", "D,F,D,F+P SUPER"},
    {"D,DF,F+P Jug Toss", "F,D,DF+P Uppercut", "D,DF,F+K Shoulder", "D,F,D,F+P SUPER"}};

/* ---------------- small sound effects (each fades out by itself) ---------------- */
static void sfx_noise(uint8_t env, uint8_t poly, uint8_t hold) {
    NR41_REG = 0x00;
    NR42_REG = env;
    NR43_REG = poly;
    NR44_REG = 0x80;
    sfx_hold[3] = hold;
}

static void sounds(void) {
    uint8_t s = br_sound;
    br_sound = 0;
    if (s & 16) sound_chime();
    if (s & 2) sfx_noise(0xF3, 0x71, 20);
    else if (s & 1) sfx_noise(0xB2, 0x45, 12);
    else if (s & 4) sfx_noise(0x81, 0x22, 8);
    else if (s & 8) sfx_noise(0x41, 0x10, 8);
}

/* ---------------- text ---------------- */
static uint8_t slen(const char *t) {
    uint8_t n = 0;
    while (t[n]) n++;
    return n;
}

static void centre(uint8_t y, const char *t) {
    style_text((uint8_t)((20 - slen(t)) >> 1), y, t, 3, 0);
}

static void clear_row(uint8_t y) {
    uint8_t x;
    for (x = 0; x < 20; x++) style_cell(x, y, BRAWL_T_BLANK, 3, 0);
}

/* a banner in the sky above the fighters, wherever the camera is */
static void banner(uint8_t row, const char *t) {
    uint8_t n = slen(t), i;
    uint8_t x = (uint8_t)((br_cam >> 3) + ((20 - n) >> 1));
    for (i = 0; i < n; i++) {
        style_cell((uint8_t)((x + i) & 31), row, (uint8_t)(128 + style_glyph(t[i])), 3 | 0x08, 0);
    }
}

static void banner_clear(void) {
    const uint8_t *m = brawl_map;
    const uint8_t *a = brawl_attr;
    uint8_t r;
    for (r = 2; r < 7; r++) {
        style_map(0, r, 32, 1, m + r * 32, a + r * 32);
    }
}

static void number5(uint8_t x, uint8_t y, uint16_t v) {
    uint8_t i;
    for (i = 0; i < 5; i++) {
        style_cell((uint8_t)(x + 4 - i), y, (uint8_t)(128 + 53 + v % 10), 3 | 0x08, 0);
        v /= 10;
    }
}

/* ---------------- screens ---------------- */
static void title_screen(void) {
    DISPLAY_OFF;
    gfx_menu_screen();
    centre(1, "DIRT ROAD");
    centre(2, "BRAWLER 2");
    style_text(6, 6, "ARCADE", 3, 0);
    style_text(6, 7, "VERSUS", 3, 0);
    style_text(6, 8, "TRAINING", 3, 0);
    style_text(6, 9, "LEAVE", 3, 0);
    style_text(1, 12, "tap A/B: light", 3, 0);
    style_text(1, 13, "hold A/B: heavy", 3, 0);
    style_text(1, 14, "hold back: block", 3, 0);
    style_text(1, 15, "F,F run  B,B hop", 3, 0);
    style_text(1, 17, "HI", 3, 0);
    number5(4, 17, hiscore);
    bf[0].kind = 0;
    bf[1].kind = 4;
    bf[0].alt = bf[1].alt = 0;
    bf[0].face = 1;
    bf[1].face = 0;
    gfx_set_pals();
    phase = PH_TITLE;
    wait = 0;
    br_train = 0;
    DISPLAY_ON;
}

static void select_screen(uint8_t which) {
    DISPLAY_OFF;
    gfx_menu_screen();
    picking = which;
    centre(0, which ? "PICK A RIVAL" : "PICK A FIGHTER");
    phase = PH_SELECT;
    wait = 1; /* redraw text */
    DISPLAY_ON;
}

static uint8_t kinds_open(void) {
    return jim_open || gmode != MODE_ARCADE ? 5 : 4;
}

static void select_text(void) {
    uint8_t k = cursor, i;
    for (i = 8; i < 18; i++) clear_row(i);
    centre(9, kind_name[k]);
    centre(10, kind_style[k]);
    for (i = 0; i < 4; i++) {
        style_text(0, (uint8_t)(12 + i), kind_moves[k][i], 3, 0);
    }
    style_text(0, 17, "P=A K=B", 3, 0);
    if (k == 4 && !jim_open && gmode == MODE_ARCADE) {
        centre(16, "beat arcade first");
    }
    style_text(1, 4, ">", 3, 0);
    style_text(18, 4, ">", 3, 0);
}

static void vs_screen(void) {
    DISPLAY_OFF;
    gfx_menu_screen();
    centre(1, gmode == MODE_ARCADE ? "ROAD TO THE HOLLER" : (gmode == MODE_TRAIN ? "TRAINING" : "VERSUS"));
    if (gmode == MODE_ARCADE) {
        style_text(6, 2, "FIGHT", 3, 0);
        style_number(12, 2, (uint8_t)(ladder + 1), 1, 3, 0);
        style_text(13, 2, "/4", 3, 0);
    }
    if (gmode == MODE_TRAIN) {
        centre(4, "SELECT: dummy blocks");
    }
    style_text(1, 13, kind_name[bf[0].kind], 3, 0);
    centre(14, "VS");
    style_text((uint8_t)(19 - slen(kind_name[bf[1].kind])), 15, kind_name[bf[1].kind], 3, 0);
    gfx_set_pals();
    bf[0].face = 1;
    bf[1].face = 0;
    bf[0].pose = PO_IDLE0;
    bf[1].pose = PO_IDLE0;
    phase = PH_VS;
    wait = 120;
    DISPLAY_ON;
}

static void setup_fighters(void) {
    bf[0].kind = you_kind;
    bf[0].cpu = 0;
    bf[1].cpu = 1;
    bf[0].alt = 0;
    bf[1].alt = bf[1].kind == bf[0].kind ? 1 : 0;
    stage = 0;
    if (gmode == MODE_ARCADE) {
        stage = ladder == 2 ? 1 : (ladder == 3 ? 2 : 0);
    } else if (gmode == MODE_VERSUS) {
        stage = (uint8_t)(rt_random() % 3);
    }
}

static void round_start(void) {
    DISPLAY_OFF;
    core_reset(round_no);
    in_reset();
    gfx_fight_screen(stage);
    gfx_set_pals();
    gfx_hud(1, 99, 1);
    timer = 99;
    tick = 0;
    finisher_done = 0;
    banner(3, "ROUND");
    {
        uint8_t x = (uint8_t)((br_cam >> 3) + 13);
        style_cell((uint8_t)(x & 31), 3, (uint8_t)(128 + 53 + round_no + 1), 3 | 0x08, 0);
    }
    phase = PH_INTRO;
    wait = 70;
    gfx_fighters();
    DISPLAY_ON;
}

static void match_start(void) {
    round_no = 0;
    setup_fighters();
    round_start();
}

static void arcade_next(void) {
    bf[1].kind = foe_order[ladder];
    vs_screen();
}

static void arcade_begin(void) {
    uint8_t k, n = 0;
    for (k = 0; k < 4; k++) {
        if (k != you_kind) foe_order[n++] = k;
    }
    if (you_kind == 4) {
        /* Big Jim's own road: everyone, Duke last */
        foe_order[0] = 1;
        foe_order[1] = 3;
        foe_order[2] = 2;
        foe_order[3] = 0;
    } else {
        foe_order[3] = 4;
    }
    ladder = 0;
    score = 0;
    arcade_next();
}

static uint8_t cpu_level(void) {
    if (gmode != MODE_ARCADE) return 2;
    return ladder == 3 ? 5 : (uint8_t)(ladder + 2);
}

static void end_round(uint8_t winner) {
    /* winner: 0 you, 1 rival, 2 draw */
    uint8_t i;
    for (i = 0; i < 2; i++) {
        if (bf[i].st != S_KO) {
            bf[i].st = i == winner ? S_WIN : S_FROZEN;
            bf[i].mv = M_NONE;
        }
    }
    result = winner;
    banner_clear();
    if (winner < 2) {
        bf[winner].wins++;
        banner(3, winner ? (gmode == MODE_VERSUS ? "RIVAL WINS" : "YOU LOSE") : "YOU WIN");
        if (winner == 0) {
            uint16_t bonus = (uint16_t)timer * 20 + (uint16_t)bf[0].hp * 10;
            if (bf[0].hp == BF_HP) {
                banner(5, "PERFECT!");
                bonus += 2000;
            }
            score += bonus;
        }
    } else {
        banner(3, "DRAW");
    }
    phase = PH_ROUND_END;
    wait = 150;
}

static void leave_prep(void) {
    gfx_leave();
    if (score > hiscore) hiscore = score;
}

/* ---------------- scene entry ---------------- */
void brawler_enter(void) BANKED {
    DISPLAY_OFF;
    rt_scene_enter();
    HIDE_WIN;
    gfx_enter();
    title_screen();
    cursor = 0;
    prev_keys = 0xFF;
    SHOW_SPRITES;
    SHOW_BKG;
    DISPLAY_ON;
}

static uint8_t pressed_now(uint8_t keys) {
    return (uint8_t)(keys & ~prev_keys);
}

static void p1_input(uint8_t keys) {
    if (br_auto) ai_think(0, br_auto);
    else in_human(0, keys);
}

static void fight_frame(uint8_t keys) {
    uint8_t i;
    p1_input(keys);
    if (gmode == MODE_TRAIN) {
        br_train = (keys & J_SELECT) ? 2 : 1;
        ai_think(1, 0);
        bf[1].meter = BF_METER;
        bf[0].meter = BF_METER; /* training: supers whenever you like */
    } else {
        ai_think(1, cpu_level());
    }
    core_step();
    if (gmode != MODE_TRAIN && !br_hitstop && !br_flash) {
        if (++tick >= 40) {
            tick = 0;
            if (timer) timer--;
        }
    }
    for (i = 0; i < 2; i++) {
        if (bf[i].st == S_KO) {
            phase = PH_KO;
            wait = 80;
            if (i == 1 && gmode != MODE_TRAIN) {
                uint16_t pts = (uint16_t)(BF_HP) * 5;
                score += pts;
            }
            return;
        }
    }
    if (!timer && gmode != MODE_TRAIN) {
        banner(3, "TIME");
        end_round(bf[0].hp > bf[1].hp ? 0 : (bf[1].hp > bf[0].hp ? 1 : 2));
    }
}

uint8_t brawler_frame(uint8_t keys, uint8_t prev) BANKED {
    uint8_t press = pressed_now(keys);
    uint8_t i;
    (void)prev;
    prev_keys = keys;
    switch (phase) {
    case PH_TITLE:
        br_frame++;
        if ((press & J_DOWN) && cursor < 3) cursor++, wait = 0;
        if ((press & J_UP) && cursor) cursor--, wait = 0;
        if (!wait) {
            wait = 1;
            for (i = 0; i < 4; i++) style_text(4, (uint8_t)(6 + i), i == cursor ? ">" : " ", 3, 0);
        }
        bf[0].pose = (br_frame & 32) ? PO_IDLE1 : PO_IDLE0;
        bf[1].pose = (br_frame & 32) ? PO_IDLE0 : PO_IDLE1;
        gfx_fighter_at(0, 128, 104);
        gfx_fighter_at(1, 150, 104);
        if ((press & J_SELECT) || ((press & (J_A | J_START)) && cursor == 3) || (press & J_B)) {
            leave_prep();
            return SECTION_TOWN;
        }
        if (press & (J_A | J_START)) {
            sound_effect();
            gmode = cursor;
            cursor = 0;
            style_hide(0);
            select_screen(0);
        }
        break;
    case PH_SELECT:
        br_frame++;
        if ((press & J_LEFT)) {
            cursor = cursor ? (uint8_t)(cursor - 1) : (uint8_t)(kinds_open() - 1);
            wait = 1;
        }
        if ((press & J_RIGHT)) {
            cursor = (uint8_t)(cursor + 1 >= kinds_open() ? 0 : cursor + 1);
            wait = 1;
        }
        if (wait) {
            wait = 0;
            select_text();
            bf[0].kind = cursor;
            bf[0].alt = picking && cursor == you_kind ? 1 : 0;
            bf[0].face = 1;
            gfx_set_pals();
        }
        {
            static const uint8_t show[6] = {PO_IDLE0, PO_IDLE1, PO_LP, PO_HK, PO_SP1, PO_SP2};
            bf[0].pose = show[(br_frame >> 5) % 6];
        }
        gfx_fighter_at(0, 80, 66);
        style_hide(15);
        if (press & J_SELECT) {
            leave_prep();
            return SECTION_TOWN;
        }
        if (press & J_B) {
            style_hide(0);
            title_screen();
            cursor = gmode;
            break;
        }
        if (press & (J_A | J_START)) {
            sound_effect();
            style_hide(0);
            if (!picking) {
                you_kind = cursor;
                if (gmode == MODE_ARCADE) {
                    arcade_begin();
                } else {
                    cursor = (uint8_t)(you_kind == 0 ? 1 : 0);
                    select_screen(1);
                }
            } else {
                rival_pick = cursor;
                bf[1].kind = rival_pick;
                bf[0].kind = you_kind;
                vs_screen();
            }
        }
        break;
    case PH_VS:
        br_frame++;
        bf[0].pose = (br_frame & 16) ? PO_IDLE1 : PO_IDLE0;
        bf[1].pose = (br_frame & 16) ? PO_IDLE0 : PO_IDLE1;
        gfx_fighter_at(0, 40, 96);
        gfx_fighter_at(1, 120, 96);
        if (!--wait || (press & (J_A | J_START))) {
            style_hide(0);
            match_start();
        }
        break;
    case PH_INTRO:
        core_step();
        gfx_fighters();
        if (wait == 25) {
            banner_clear();
            banner(3, "FIGHT!");
            sound_effect();
        }
        if (!--wait) {
            banner_clear();
            bf[0].st = bf[1].st = S_IDLE;
            phase = PH_FIGHT;
        }
        break;
    case PH_PAUSE:
        if (press & J_SELECT) {
            leave_prep();
            return SECTION_TOWN;
        }
        if (press & J_START) {
            banner_clear();
            phase = PH_FIGHT;
        }
        break;
    case PH_FIGHT:
        if (press & J_START) {
            banner(3, "PAUSE");
            banner(5, "SELECT: QUIT");
            phase = PH_PAUSE;
            break;
        }
        fight_frame(keys);
        gfx_fighters();
        break;
    case PH_KO:
        /* the loser flies, lands; then either the round ends or, if this decides the match, FINISH 'EM */
        p1_input(keys);
        if (gmode != MODE_TRAIN) ai_think(1, cpu_level());
        core_step();
        gfx_fighters();
        if (wait == 79) {
            banner(3, "K.O.!");
        }
        if (wait) wait--;
        {
            uint8_t loser = bf[0].st == S_KO ? 0 : 1;
            uint8_t winner = loser ^ 1;
            if (gmode == MODE_TRAIN) {
                bf[loser].hp = BF_HP;
                if (bf[loser].y == 0) {
                    bf[loser].st = S_DOWN;
                    bf[loser].tmr = 20;
                    phase = PH_FIGHT;
                }
                break;
            }
            if (bf[loser].y == 0 && !wait) {
                if (bf[winner].wins == 1 && !finisher_done && bf[winner].st != S_KO) {
                    /* Mortal Kombat style: the loser gets up dazed and the winner may finish them */
                    banner_clear();
                    banner(3, "FINISH 'EM!");
                    banner(5, "any special");
                    core_force(loser, S_DIZZY);
                    bf[loser].hp = 0;
                    br_finish = 1;
                    finisher_done = 1;
                    phase = PH_FINISH;
                    wait = 210;
                } else {
                    end_round(bf[winner].st == S_KO ? 2 : winner);
                }
            }
        }
        break;
    case PH_FINISH:
        p1_input(keys);
        ai_think(1, 5); /* a CPU winner also tries to finish you */
        core_step();
        gfx_fighters();
        {
            uint8_t loser = bf[0].hp == 0 ? 0 : 1;
            if (br_hoedown == 1) {
                br_hoedown = 2;
                banner_clear();
                banner(3, "HOEDOWN!");
                if (loser == 1) score += 3000;
                wait = 110;
            }
            if (bf[loser].st == S_KO && br_hoedown != 2 && wait > 60) {
                wait = 60; /* plain hit: just knocked out */
            }
            if (!--wait) {
                br_finish = 0;
                if (bf[loser].st != S_KO) {
                    bf[loser].st = S_KO;
                    bf[loser].vy = 0;
                }
                end_round(loser ^ 1);
            }
        }
        break;
    case PH_ROUND_END:
        br_frame++;
        core_step();
        gfx_fighters();
        if (wait == 100 && result == 0) {
            style_text(0, 6, "SCORE", 3, 0);
            number5(6, 6, score);
        }
        if (!--wait || (wait < 100 && (press & (J_A | J_START)))) {
            br_finish = 0;
            if (bf[0].wins >= 2 || bf[1].wins >= 2) {
                uint8_t you_won = bf[0].wins >= 2;
                if (gmode == MODE_ARCADE) {
                    if (you_won) {
                        if (forge_kills < 255) forge_kills++;
                        if (++ladder >= 4) {
                            DISPLAY_OFF;
                            gfx_menu_screen();
                            centre(1, "THE HOLLER IS");
                            centre(2, "YOURS!");
                            centre(13, kind_name[you_kind]);
                            centre(14, "is the champ of");
                            centre(15, "Moonlight Holler");
                            style_text(4, 16, "SCORE", 3, 0);
                            number5(11, 16, score);
                            if (!jim_open) {
                                centre(17, "BIG JIM unlocked");
                            }
                            jim_open = 1;
                            bf[0].kind = you_kind;
                            bf[0].face = 1;
                            gfx_set_pals();
                            phase = PH_ENDING;
                            wait = 255;
                            DISPLAY_ON;
                        } else {
                            arcade_next();
                        }
                    } else {
                        DISPLAY_OFF;
                        gfx_menu_screen();
                        centre(4, "CONTINUE?");
                        centre(7, "A: again");
                        centre(8, "B: give up");
                        phase = PH_CONTINUE;
                        wait = 9;
                        tick = 0;
                        DISPLAY_ON;
                    }
                } else {
                    title_screen();
                    cursor = gmode;
                }
            } else {
                round_no++;
                round_start();
            }
        }
        break;
    case PH_CONTINUE:
        style_number(9, 5, wait, 1, 3, 0);
        if (++tick >= 60) {
            tick = 0;
            if (!wait) {
                if (score > hiscore) hiscore = score;
                title_screen();
                break;
            }
            wait--;
        }
        if (press & (J_A | J_START)) {
            score = score > 1000 ? (uint16_t)(score - 1000) : 0;
            arcade_next();
        } else if (press & J_B) {
            if (score > hiscore) hiscore = score;
            title_screen();
        }
        break;
    case PH_ENDING:
        br_frame++;
        bf[0].pose = (br_frame & 16) ? PO_WIN : PO_IDLE1;
        gfx_fighter_at(0, 80, 98);
        if (wait) wait--;
        if (!wait || (wait < 200 && (press & (J_A | J_START)))) {
            if (score > hiscore) hiscore = score;
            style_hide(0);
            title_screen();
        }
        break;
    }
    if (phase >= PH_INTRO && phase <= PH_ROUND_END) {
        gfx_hud(0, timer, (uint8_t)(br_last_hit ^ 1));
    }
    sounds();
    sound_music(br_frame);
    forge_tick = br_frame;
    forge_enemies = phase == PH_FIGHT ? 1 : 0;
    forge_health = (uint8_t)(bf[0].hp >> 3);
    forge_objective = ladder;
    forge_px = (uint8_t)((bf[0].x >> 4) - br_cam + 8);
    forge_py = (uint8_t)(132 - (bf[0].y >> 4));
    return SECTION_BRAWLER;
}
