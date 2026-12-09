/* Lakewood open world ("Explore Town" on the phone) - shared declarations.
 *
 * Banking rules (MBC5, autobank):
 *  - lw_far.c has no #pragma bank, so it lives in bank 0 and may switch ROM banks to read generated data.
 *  - every other lw_*.c file is #pragma bank 255 and only reads its own const data directly.
 *  - text handed to the UI goes through the WRAM buffers ui_name / ui_text (copied with strcpy, which is in bank 0).
 */
#ifndef LW_H
#define LW_H
#include <gb/gb.h>
#include <stdint.h>

#include "lw/gen_gfx.h"
#include "lw/gen_maps.h"

#define SECTION_WORLD 5
#define OUTDOOR(m) ((m) == MAP_LAKEWOOD || (m) == MAP_ATLANTA)
#define IN_ATLANTA(m) ((m) >= MAP_ATLANTA && (m) < MAP_ESTATE)

/* ---- lw_far.c (bank 0) */
void far_copy(uint8_t bank, const void *src, void *dst, uint16_t n) NONBANKED;
uint8_t far_cell(uint8_t mx, uint8_t my) NONBANKED;
void far_map_use(uint8_t map) NONBANKED;
void far_load_gfx(void) NONBANKED;
void far_splash_load(void) NONBANKED;
void far_logo_load(void) NONBANKED;
void far_logo_pals(uint8_t level) NONBANKED;
void logo_run(void) BANKED;
extern uint8_t splash_blank_tile, splash_blank_attr;
extern uint8_t map_w, map_h, map_id, map_doors;
extern uint16_t map_first_door;
extern lw_door_t door_hit;
uint8_t far_door_find(uint8_t mx, uint8_t my) NONBANKED;
extern uint8_t meta_tiles[META_COUNT * 4];
extern uint8_t meta_attrs[META_COUNT * 4];
extern uint8_t meta_flags[META_COUNT];

/* ---- lw_world.c */
void world_enter(void) BANKED;
uint8_t world_frame(uint8_t keys, uint8_t prev) BANKED;
void world_place(uint8_t map, uint8_t mx, uint8_t my) BANKED;
extern uint16_t cam_x, cam_y;
extern uint16_t hero_x, hero_y;
extern uint8_t hero_dir;
uint8_t world_flags_at(uint16_t x, uint16_t y) BANKED;

/* ---- lw_actor.c */
#define DIR_DOWN 0
#define DIR_UP 1
#define DIR_LEFT 2
#define DIR_RIGHT 3
#define ACTORS 14
#define A_NONE 0
#define A_PED 1
#define A_STORY 2
#define A_CAR 3            /* vehicle: speed 0 = parked; drawn 32x16 or 16x32 */
#define A_COP 4
typedef struct {
    uint8_t kind, dir, step, pal, timer, talk, speed;
    uint16_t x, y;
} lw_actor_t;
extern lw_actor_t actors[ACTORS];
void actors_clear(void) BANKED;
lw_actor_t *actor_add(uint8_t kind, uint16_t x, uint16_t y, uint8_t pal, uint8_t talk) BANKED;
void actors_update(void) BANKED;
void actors_draw(uint8_t hero_step) BANKED;
lw_actor_t *actor_near(uint16_t x, uint16_t y, uint8_t reach) BANKED;

/* ---- lw_ui.c */
extern char ui_name[16];
extern char ui_text[320];
void ui_load(void) BANKED;
void ui_hud(void) BANKED;
void ui_hud_msg(void) BANKED;     /* shows ui_text (8 chars) in the HUD for a few seconds */
void ui_hud_tick(void) BANKED;
void ui_dialog(void) BANKED;      /* shows ui_name + ui_text, waits for A */
uint8_t ui_menu(void) BANKED;     /* ui_name = title, ui_text = items separated by '\n'; returns choice or 255 */
void ui_fade(uint8_t in) BANKED;

#define SAY(name, text) do { strcpy(ui_name, name); strcpy(ui_text, text); ui_dialog(); } while (0)
#define MSG(text) do { strcpy(ui_text, text); ui_hud_msg(); } while (0)

/* ---- lw_story.c */
void story_spawn(uint8_t map) BANKED;
uint8_t story_use(uint8_t mx, uint8_t my, uint8_t meta) BANKED;   /* returns a section to switch to, or 0 */
void story_talk(lw_actor_t *a) BANKED;
uint8_t story_door(uint8_t mx, uint8_t my) BANKED;                /* returns a section to switch to, or 0 */
void story_edge(uint8_t mx, uint8_t my) BANKED;

/* ---- lw_save.c: Sessions in cartridge RAM */
typedef struct {
    uint8_t slot, chapter, reality, watched, card;   /* card = last chapter card shown */
    uint8_t probation;           /* minutes of probation left (Dani branch) */
    uint8_t cold_count;          /* counts friendship talks while women are cold */
    int8_t rep[4];               /* HDL, Hierarchy, Ledger Alliance, Tinychat crew */
    uint8_t flags[32];
    uint16_t play_min;
    uint8_t play_sec, play_frames;
    /* v4: the Wallet (Chapter 11) and the market war (Chapter 12) */
    uint16_t coins;              /* coins held */
    uint8_t coin_price;          /* dollars per coin */
    uint8_t mkt[4];              /* faction company share prices: COOP (HDL), HIER, LEDGR, TINY */
    uint8_t mkt_round;
    /* v5 (final edit): shared interiors, items, the calendar, the garden, D&D, arcade */
    uint8_t place_tag;           /* which house / business the shared interior is showing */
    uint8_t back_map, back_x, back_y;   /* the outside door you came in through */
    uint8_t inv[16];             /* item counts (IT_*) */
    uint8_t taken[8];            /* house residents who already gave their item (bit per house) */
    uint8_t day, day_min;        /* day of the week 0 = Monday .. 6 = Sunday; minutes into the day */
    uint8_t garden, garden_min, garden_fert;   /* Mom's backyard planter */
    uint8_t dnd;                 /* D&D campaign progress */
    uint8_t armor;               /* body armour hits left */
    uint8_t gun_on;              /* the pistol is out (A+B shoots instead of punching) */
    uint16_t hi[3];              /* arcade high scores: Space Force III, Pillman, Viper Bros */
    uint8_t claw_wins;
} game_state_t;
typedef struct {
    uint8_t last_slot, text_speed, music, sfx;
} settings_t;
typedef struct {
    uint8_t chapter, hours, minutes, map, reality, watched;
    uint16_t cash;
} slot_info_t;
extern game_state_t gs;
extern settings_t settings;
void sv_init(void) BANKED;
void sv_settings_store(void) BANKED;
uint8_t sv_peek(uint8_t slot, slot_info_t *info) BANKED;
uint8_t sv_save(uint8_t slot) BANKED;
uint8_t sv_load(uint8_t slot) BANKED;
void sv_erase(uint8_t slot) BANKED;
void sv_new_game(uint8_t slot) BANKED;
void sv_autosave(void) BANKED;
void sv_clock(void) BANKED;

/* ---- lw_boot.c / lw_pause.c */
#define SECTION_TITLE 6
#define SECTION_PAUSE 7
void production_run(void) BANKED;
uint8_t title_run(void) BANKED;         /* title + main menu; returns the section to start in */
uint8_t pause_run(uint8_t from) BANKED; /* full-screen pause / phone menu; returns the next section */
void options_menu(void) BANKED;
void ui_bg_text(uint8_t x, uint8_t y, uint8_t attr) BANKED;   /* prints ui_text on the BG */
void ui_bg_clear(uint8_t attr) BANKED;
void ui_win_text(uint8_t x, uint8_t y) BANKED;
void far_load_ui(void) NONBANKED;
void far_picture_load(uint8_t which) NONBANKED;
void far_restore_pal(uint8_t n) NONBANKED;
void far_title_load(void) NONBANKED;
void story_steve(void) BANKED;
void story_journal(void) BANKED;

/* ---- lw_chapter.c */
void chapter_card(uint8_t n) BANKED;
void text_card(uint8_t mood) BANKED;    /* full-screen card showing ui_text ('|' = new line); mood 0 calm, 1 dread */
void nightmare_run(void) BANKED;

/* ---- lw_faction.c */
#define FAC_HDL 0
#define FAC_HIERARCHY 1
#define FAC_LEDGER 2
#define FAC_TINYCHAT 3
void rep_add(uint8_t f, int8_t d) BANKED;
void factions_screen(void) BANKED;
void story_factions_check(void) BANKED;

/* ---- lw_gta.c: traffic, driving, Watched stars, cops, missions */
extern uint8_t gta_driving;     /* 1 + index of the car Austin is driving, or 0 */
void gta_map_changed(void) BANKED;
uint8_t gta_update(uint8_t keys, uint8_t press) BANKED;  /* returns a section to switch to, or 0 */
uint8_t gta_try_enter(void) BANKED;
void gta_crime(uint8_t stars) BANKED;
uint8_t gta_draw_marker(uint8_t slot) BANKED;
uint8_t gta_role(uint8_t talk) BANKED;     /* Script Layer role for a pedestrian */
#define F_M1_ACTIVE 38
#define F_M1_DONE 39
#define F_M2_ACTIVE 40
#define F_M2_DONE 41
#define F_SCRIPT_LAYER 42
#define F_SCRIPT_ON 43
#define F_DANI_MET 44
#define F_DANI_GONE 45        /* she has left the game */
#define F_DANI_NIGHT 46
#define F_DANI_HIT 47         /* ran her over: court, probation, women 25% less friendly */
#define F_DANI_TOLD 48
#define F_ATL_ARRIVED 49
#define F_QM2_SEEN 50
#define F_RHETT_MET 51
#define F_RHETT_STAY 52
#define F_PHONE_TAKEN 53      /* Rhett has Austin's phone: no Phone menu */
#define F_FOOTAGE 54
#define F_LOFT_NIGHT 55
#define F_PHONE_BACK 56
#define F_ESCAPED 57
#define F_CH7_DONE 58
#define F_RHETT_ARRESTED 59
#define F_RHETT_EXPOSED 60
#define F_RHETT_HIER 61
#define F_SENT_LOCATION 62
/* Chapter 8, "Interventions" (lw_ch8.c) */
#define F_TABLE 63            /* sat down at the map table with Ben and Samurai */
#define F_BOARD_DOWN 64       /* tore the red string off the case board */
#define F_BOARD_KEPT 65       /* left it up (can still cut it later) */
#define F_BET_BEN 66          /* tools/bets accepted: Interpretation */
#define F_BET_SAM 67          /* Vanish */
#define F_BET_TEO 68          /* Garage pass */
#define F_BET_PRICE 69        /* Wallet credit */
#define F_BET_TINY 70         /* Rumor app */
#define F_TAIL_ACTIVE 71
#define F_TAIL_STARTED 72
#define F_TAIL_DONE 73
#define F_CH8_DONE 74
#define F_BET_BROKEN 75       /* handed a tool back: that patron remembers */
/* Chapter 9, "Paid Television Actors" (lw_ch9.c) */
#define F_DETECTOR 76         /* Actor Detector installed */
#define F_DETECT_ON 77
#define F_SCAN1 78            /* scans counted up to three */
#define F_SCAN2 79
#define F_SCAN3 80
#define F_BROKE 81            /* broke a script */
#define F_EXTRA1 82           /* the Extra: park, then Quick Mart #2 */
#define F_EXTRA2 83
#define F_ACT_EXPOSED 84
#define F_ACT_RECRUIT 85
#define F_ACT_LEFT 86
#define F_CH9_DONE 87
void ch9_spawn(uint8_t map) BANKED;
void ch9_scan(uint8_t talk) BANKED;
void ch9_break(uint8_t talk) BANKED;
void ch9_extra(void) BANKED;
uint8_t ch9_grave(void) BANKED;
void ch9_unlock(void) BANKED;
/* Chapters 10-13 and the endings (lw_ch10.c, lw_side.c, lw_end.c) */
#define F_REG_GAZE 88         /* the five Registers: which way Austin played each */
#define F_REG_OTHER 89
#define F_REG_REAL 90
#define F_REG_SYMBOL 91
#define F_REG_IMAG 92
#define F_GAZE 93             /* directed a scene: the Gaze */
#define F_SESSION3 94         /* Session Three: on jouissance */
#define F_CH10_DONE 95
#define F_ANALYSTS_GONE 96
#define F_BASQ_HINT 97        /* hidden quest: Mrs. Okafor's painting */
#define F_BASQ_BOUGHT 98
#define F_BASQ_BURNED 99
#define F_BASQ_DONE 100
#define F_BASQ_LEDGER 101     /* Price paid for it */
#define F_ISLAND_INVITE 102
#define F_ANJ_COLD 103        /* Anjali: first meeting went cold (the Dani court case) */
#define F_ANJ1 104
#define F_ANJ2 105
#define F_ANJ3 106
#define F_ANJ_TRUTH 107
#define F_ENDED 108
void ch10_spawn(void) BANKED;
void ch10_vane(void) BANKED;
void ch10_marrow(void) BANKED;
void side_spawn(uint8_t map) BANKED;
void side_sharma_hint(void) BANKED;
uint8_t side_estate_door(void) BANKED;
void side_okafor(void) BANKED;
void side_canvas(void) BANKED;
void side_anjali(void) BANKED;
void end_spawn(void) BANKED;
void end_talk(void) BANKED;
void tinychat_ending(void) BANKED;
void sv_mark_ending(uint8_t bits) BANKED;
uint8_t sv_endings(void) BANKED;
/* Chapters 11-12 (lw_ch11.c) and Region 3 */
#define F_WALLET 109
#define F_TRADED 110
#define F_RICH 111            /* "Bitcoin millionaire": net worth $1000+ at some point */
#define F_SESSION4 112
#define F_REWRITE 113
#define F_CH11_DONE 114
#define F_MARKET_DONE 115
#define F_BETS_DUE 116
#define F_PAID_PRICE 117
#define F_TEO_JOB 118
#define F_CH12_DONE 119
#define F_BLACKSITE 120       /* the JBLM gate opens */
void ch11_unlock(void) BANKED;
void ch11_second(void) BANKED;
void ch11_wallet(void) BANKED;
void ch11_vane(void) BANKED;
void ch11_spawn(uint8_t map) BANKED;
void ch11_guard(uint8_t who) BANKED;
uint8_t ch11_base_gate(void) BANKED;
/* final edit: items (lw_items.c), places (lw_places.c), arcade (lw_arcade_*.c) */
enum { IT_SNACK, IT_MEAL, IT_SEEDS, IT_FERT, IT_CUKE, IT_ARMOR, IT_PISTOL, IT_AMMO, IT_C4, IT_ENERGY, IT_LOTTO,
       IT_CARDS, IT_D20, IT_MEDKIT, IT_LOCKPICK, IT_TOKEN, IT_COUNT };
void item_give(uint8_t it, uint8_t n) BANKED;
uint8_t item_take(uint8_t it) BANKED;
void items_menu(void) BANKED;
uint8_t items_shoot(void) BANKED;
void items_garden(void) BANKED;
void items_minute(void) BANKED;
uint8_t items_sell_cukes(void) BANKED;
void places_spawn(uint8_t map) BANKED;
void places_talk(uint8_t who) BANKED;
uint8_t places_use(uint8_t mx, uint8_t my, uint8_t meta) BANKED;   /* 1 if handled */
void claw_run(void) BANKED;
void dnd_session(void) BANKED;
uint16_t arcade_space(void) BANKED;     /* each returns the score */
uint16_t arcade_pill(void) BANKED;
uint16_t arcade_viper(void) BANKED;
/* lw_arcade.c: shared cabinet plumbing */
extern uint8_t arc_keys, arc_press;
void arc_screen(void) BANKED;
void arc_show(void) BANKED;
void arc_spr(uint8_t n, uint8_t tile, uint8_t prop, uint8_t x, uint8_t y) BANKED;
void arc_done(void) BANKED;
void arc_input(void) BANKED;
uint8_t arc_rand(void) BANKED;
void arc_num(uint16_t v) BANKED;
void arc_hud(void) BANKED;
uint8_t arc_pause(void) BANKED;
void arc_over(uint16_t score, uint8_t game) BANKED;
#define F_VAULT 127
#define F_DND_SAT 126         /* played the Saturday / Sunday session this week */
#define F_DND_SUN 125           /* the Ledger Tower vault has been blown */
#define T_RESIDENT 40          /* talk ids 40..: house residents, clerks and the D&D group (lw_places.c) */
#define T_CLERK 41
#define T_DM 42
#define T_PLAYER 43
#define TALK_BIG 16           /* story actor drawn with the heavyset sprite (Samurai) */
void ch8_spawn(void) BANKED;
void ch8_talk(uint8_t who) BANKED;
void ch8_table(void) BANKED;
uint8_t ch8_tick(void) BANKED;          /* per frame in the world: the tail mission; returns a section or 0 */
void ch8_hotel_exit(void) BANKED;
void ch8_bets_journal(void) BANKED;
void ch8_vanish(void) BANKED;
void ch8_rumor(void) BANKED;
void ch8_cut_string(void) BANKED;
void ch8_busted(void) BANKED;
#define FLAG_CLR(n) (gs.flags[(n) >> 3] &= (uint8_t)~(1 << ((n) & 7)))
extern uint8_t story_dream_ctx;     /* 0 = store hallucination, 1 = THE HOST */
void tinychat_escape(void) BANKED;
extern uint8_t gta_dani_hit;
void story_dani_hit(void) BANKED;

/* ---- lw_case.c */
void case_board(void) BANKED;
void tinychat_run(void) BANKED;

/* ---- daydream.c hallucination mode */
extern uint8_t dream_mode, dream_area, dream_result;
void story_after_dream(void) BANKED;
#define SECTION_RELOAD 8
#define SECTION_REBOOT 9    /* back through the HDL poster and the production card to the title */               /* re-enter the world after a full-screen scene */

/* story flags in gs.flags */
#define F_SESSION1 0
#define F_PAID_VANE 1
#define F_VANE_DEBT 2
#define F_TOLD_DREAMS 3
#define F_SAID_WATCHED 4
#define F_NIGHTMARE 5
#define F_HALLU1 6
#define F_SESSION2 7
#define F_HALLU_WON 8
#define F_TOLD_BOSS 9
#define F_ANAND_CH2 10
#define C_FIRST 16          /* clues 16-21: same line, van, camera, video, ledger, store boss */
#define L_WATCHED 24
#define L_CASTING 25
#define L_VANE 26
#define F_CH3_DONE 27
#define F_TOLD_STEVE 28
#define F_TVROOM 29
#define F_MET_TEO 30
#define F_MET_PRICE 31
#define F_TINY_JOIN 32      /* met the Tinychat crew's offer (joined or not) */
#define F_ISLAND_CARD 33
#define F_CH5_DONE 34
#define F_PRICE_LOAN 35
#define F_TEO_DEAL 36
#define F_TINY_MEMBER 37
#define FLAG(n) (gs.flags[(n) >> 3] & (uint8_t)(1 << ((n) & 7)))
#define FLAG_SET(n) (gs.flags[(n) >> 3] |= (uint8_t)(1 << ((n) & 7)))
void reality_add(int8_t d) BANKED;
extern uint8_t world_reload;
extern uint8_t world_exit_to;   /* story asks the world to reload (e.g. to show a chapter card) */

/* ---- lw_splash.c */
void splash_run(void) BANKED;

/* where the hero comes back to when entering the world */
extern uint8_t world_return_map, world_return_x, world_return_y;
extern uint8_t world_active;   /* set while the player is out in the world (phone apps return there) */
extern uint8_t story_stage;
void world_mark_here(void) BANKED;
#endif
