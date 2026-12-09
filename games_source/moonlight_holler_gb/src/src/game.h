#ifndef GAME_H
#define GAME_H
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "items.h"
#include "bank.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/music.h"
#include "shared/sound.h"
#include "shared/style.h"

/* ---- the farm ---- */
#define PLOTS 52
#define FIELD_PLOTS 24
#define RIPE 2        /* growth stage 0 (seed), 1 (sprout), 2 (ripe) lives in the low two bits of a plot */
#define P_WET 4
#define P_PLANT 8
#define P_TILL 16
#define P_MOON 32
#define CROWS 3
#define DROPS 4
#define PIGS 3
#define HENS 3

/* crops */
#define CUKE 0
#define PEPPER 1
#define LETTUCE 2
#define CORN 3
#define HAY 4
#define CROPS 5

/* items come from tools/items.py (IT_*, ITEMS) */

/* tools */
#define TOOL_HAND 0
#define TOOL_CAN 1
#define TOOL_HOE 2
#define TOOL_SCYTHE 3
#define TOOL_PICK 4
#define TOOL_ROD 5
#define TOOLS 6

#define ENERGY_MAX 70
#define SKILLS 5
#define SK_FARM 0
#define SK_MINE 1
#define SK_FORAGE 2
#define SK_ANIMAL 3
#define SK_FISH 4
#define MINE_MAX 50
#define WX_SUN 0
#define WX_RAIN 1
#define WX_STORM 2
#define WX_SNOW 3
#define GOLD_MAX 9999
#define FRAMES_PER_MINUTE 20
#define SLOT_HUD 26
#define MENU_MAIN 11
#define MENU_SHOP 12

#define DIR_DOWN 0
#define DIR_UP 1
#define DIR_LEFT 2
#define DIR_RIGHT 3

#define SLOT_HERO 0
#define SLOT_BUDDY 4
#define SLOT_FX 26
#define MAX_NPCS 4
#define MAX_EXITS 6
#define MAX_HOTS 8

/* interface modes inside the town scene */
#define M_PLAY 0
#define M_TALK 1
#define M_MENU 2
#define MENU_BED 1
#define MENU_MILL 2
#define MENU_GIFT 3
#define MENU_CHOICE 4

/* toast messages (ids, because a banked function cannot read the caller's strings) */
#define TOAST_TIRED 0
#define TOAST_NOSEED 1
#define TOAST_GLOW 2
#define TOAST_WHEEK 3
#define TOAST_CLUCK 4
#define TOAST_PICK 5
#define TOAST_SEASON 12
#define TOAST_LEVEL 13
#define TOAST_LADDER 14
#define TOAST_OUCH 15
#define TOAST_SLAIN 16
#define TOAST_NEEDPICK 17
#define TOAST_MUNCH 18
#define TOAST_TREATS 19
#define TOAST_WHIM 20
#define TOAST_TIP 21
#define TOAST_LORE 22

/* hud_dirty bits */
#define HD_TOOLS 1
#define HD_ENERGY 2
#define HD_GOLD 4
#define HD_CLOCK 8
#define HD_SKY 16

typedef struct {
    uint8_t x, y, tx, ty, state, timer;
} mover_t;

typedef struct {
    uint8_t x, y, tx, ty, timer, dir, step, look, role, x0, y0, x1, y1, moving;
} npc_t;

typedef struct {
    uint8_t x, y, life;
    int8_t dx, dy;
} drop_t;

/* ---- game state (kept while you visit menus and minigames) ---- */
extern uint8_t ready;
extern uint8_t frame;
extern uint8_t plot[PLOTS];
extern uint8_t crops[CROPS];
extern uint8_t seeds[CROPS];
extern uint8_t items[ITEMS];
extern uint8_t gp_happy;
extern uint8_t hen_happy;
extern uint16_t gold;
extern uint16_t earned;     /* all the gold you have ever made */
extern uint8_t day;
extern uint8_t hour;
extern uint8_t minute;
extern uint8_t minute_tick;
extern uint8_t night;
extern uint8_t rain;
extern uint8_t weather;
extern uint8_t energy_cap;
extern uint16_t xp[SKILLS];
extern uint8_t mine_floor, mine_max;
extern uint8_t energy;
extern uint8_t tool;
extern uint8_t active;
extern uint8_t harvested;
extern uint8_t shots;
extern uint8_t kills;
extern uint8_t spray_wait;
extern uint8_t quest[2];
extern uint8_t pearl_talks;
extern uint8_t gus_talks;
extern uint8_t passout;
extern uint8_t volume;

/* ---- where we are ---- */
extern uint8_t area;
extern uint8_t aw, ah, aflags;
extern uint8_t solid[128];
extern uint8_t nexit, nhot, nnpc;
extern uint8_t exits[MAX_EXITS][8];
extern uint8_t hots[MAX_HOTS][6];
extern npc_t npcs[MAX_NPCS];
extern palette_color_t pal_day[32];
extern palette_color_t pal_night[32];
extern uint8_t view_x, view_y;
extern uint8_t hx, hy;
extern uint8_t hdir, hstep, hmoving;

/* ---- farm creatures ---- */
extern mover_t crows[CROWS];
extern uint8_t crow_wait;
extern mover_t pigs[PIGS];
extern uint8_t hen_pal[HENS];
extern uint8_t bubble_pig;
extern uint8_t bubble_time;
extern mover_t hens[HENS];
extern mover_t buddy;
extern uint8_t buddy_dir;
extern uint8_t buddy_cool;
extern uint8_t buddy_step;
extern drop_t drops[DROPS];
extern uint8_t redraw[8];
extern uint8_t redraws;

/* ---- window box (dialogue / menus) ---- */
extern uint8_t ui_mode;
extern uint8_t hud_y;
extern uint8_t dlg_first;
extern uint8_t dlg_count;
extern uint8_t dlg_page;
extern uint8_t menu_kind;
extern uint8_t menu_sel;
extern uint8_t menu_msg;
extern uint8_t after_dialog;
extern uint8_t hud_dirty;
extern uint8_t pending_section;   /* a scene change asked for by a dialogue or menu */
extern uint8_t menu_request;      /* which full-screen menu to open (menu.c) */

/* ---- hud.c ---- */
void hud_draw(void) BANKED;
void hud_update(void) BANKED;
void hud_tools(void) BANKED;
void hud_energy(void) BANKED;
void hud_gold(void) BANKED;
void hud_clock(void) BANKED;
void hud_sky(void) BANKED;
void toast(uint8_t id) BANKED;
void toast_item(uint8_t item) BANKED;
void toast_floor(uint8_t floor) BANKED;
void fade_out(void) BANKED;
void fade_in(void) BANKED;
void fade_apply(uint8_t level) BANKED;
void light_calc(void) BANKED;
void set_light(void) BANKED;

/* ---- farm.c ---- */
void plot_cell(uint8_t i, uint8_t *col, uint8_t *row, uint8_t *kind) BANKED;
uint8_t plot_at(uint8_t col, uint8_t row) BANKED;
void plot_draw(uint8_t i) BANKED;
void plots_redraw(void) BANKED;
void plot_mark(uint8_t i) BANKED;
void water_at(uint8_t mx, uint8_t my) BANKED;
uint8_t harvest_at(uint8_t mx, uint8_t my) BANKED;
uint8_t farm_tool(uint8_t px, uint8_t py) BANKED;
uint8_t energy_use(uint8_t n) BANKED;
uint8_t skill_cost(uint8_t base, uint8_t sk) BANKED;
void energy_gain(uint8_t n) BANKED;
void gold_add(uint16_t amount) BANKED;
void farm_new_day(void) BANKED;
void clock_update(void) BANKED;
void spray(uint8_t mx, uint8_t my, uint8_t dir) BANKED;
void drops_update(void) BANKED;
void crows_update(uint8_t mx, uint8_t my) BANKED;
void buddy_update(void) BANKED;
void buddy_pick(void) BANKED;
void pigs_update(void) BANKED;
void hens_update(void) BANKED;
void feed_pigs(void) BANKED;
void feed_hens(void) BANKED;
void flock_refresh(void) BANKED;
void farm_creatures_reset(void) BANKED;
void game_seed(void) BANKED;

/* ---- world.c ---- */
uint8_t npc_blocks(uint16_t x, uint16_t y) BANKED;
uint8_t cell_solid(uint16_t px, uint16_t py) BANKED;
void hero_move(uint8_t keys) BANKED;
void camera_snap(void) BANKED;
void camera(void) BANKED;
void npcs_update(void) BANKED;
void area_load(void) BANKED;
void area_music(void) BANKED;
void go(uint8_t id, uint8_t tx, uint8_t ty, uint8_t dir) BANKED;

/* ---- ui.c ---- */
void box_open(void) BANKED;
void box_close(void) BANKED;
void dialog_open(uint8_t id) BANKED;
void dialog_input(uint8_t pressed) BANKED;
void menu_open(uint8_t kind) BANKED;
void menu_input(uint8_t pressed) BANKED;
void sleep_now(void) BANKED;
uint8_t interact(void) BANKED;
uint8_t check_exits(void) BANKED;

/* ---- mine.c ---- */
extern uint8_t mine_nodes[12];
extern uint8_t mine_cleared[MINE_MAX * 3];
void mine_new_day(void) BANKED;
void mine_generate(void) BANKED;
void mine_draw(void) BANKED;
uint8_t mine_action(uint8_t px, uint8_t py) BANKED;
void mine_update(void) BANKED;
void mine_goto(uint8_t floor) BANKED;
void mine_leave(void) BANKED;
uint8_t mine_area(uint8_t floor) BANKED;
void mine_sprites(void) BANKED;

/* ---- wild.c ---- */
extern uint16_t forage_got;
extern uint8_t fish_state;
void forage_new_day(void) BANKED;
void forage_place(void) BANKED;
void forage_sprites(void) BANKED;
uint8_t forage_action(uint8_t fx, uint8_t fy) BANKED;
uint8_t fish_action(uint8_t fx, uint8_t fy) BANKED;
void fish_update(void) BANKED;
void fish_cancel(void) BANKED;
void toast_buf(char *s) BANKED;

/* ---- fx.c ---- */
void fx_sprites(void) BANKED;

/* ---- events.c ---- */
extern uint8_t bq_e[3], bq_n[3], bq_done, ribbons, fair_day, f_rank, f_score, f_r[3];
void board_roll(void) BANKED;
void board_new_day(void) BANKED;
void board_line(uint8_t i, char *dst) BANKED;
uint16_t board_reward(uint8_t i) BANKED;
uint8_t board_turn(uint8_t i) BANKED;
void fair_name(char *dst) BANKED;
uint8_t fair_today(void) BANKED;
uint8_t fair_run(uint8_t sel) BANKED;

/* ---- upgrade.c ---- */
extern uint8_t tool_lv[TOOLS];
void upgrade_label(char *dst) BANKED;
uint16_t upgrade_cost(void) BANKED;
uint8_t upgrade_try(void) BANKED;

/* ---- needs.c ---- */
extern uint8_t hunger, fun, whim, whim_ok, asp_tier[3];
uint8_t mood_tier(void) BANKED;
void needs_eat(uint8_t e) BANKED;
void needs_fun(uint8_t n) BANKED;
void needs_hour(void) BANKED;
void needs_new_day(void) BANKED;
void whim_done(uint8_t id) BANKED;
void whim_line(char *dst) BANKED;
void asp_line(uint8_t a, char *dst) BANKED;
uint8_t asp_prog(uint8_t a) BANKED;
uint8_t asp_goal(uint8_t a) BANKED;
void asp_check(void) BANKED;
void energy_recalc(void) BANKED;

/* ---- kitchen.c ---- */
extern uint8_t jar_kind, jar_days, jar_pick;
void recipe_line(uint8_t i, uint8_t which, char *dst) BANKED;
uint8_t cook(uint8_t i) BANKED;
void jar_label(char *dst) BANKED;
uint8_t jar_action(void) BANKED;
void kitchen_new_day(void) BANKED;

/* ---- choices.c ---- */
extern uint8_t choice_mask, choice_who;
extern uint16_t story;
uint8_t choice_due(uint8_t who) BANKED;
void choice_line(uint8_t row, char *dst) BANKED;
uint8_t choice_pick(uint8_t sel) BANKED;

/* ---- friends.c ---- */
extern uint8_t friendship[6], talk_mask, gift_mask, event_mask, gift_who, gift_list[CROPS + ITEMS], gift_n;
void friend_name(uint8_t who, char *dst) BANKED;
uint8_t friend_index(uint8_t role) BANKED;
uint8_t lore_count(uint8_t who) BANKED;
uint8_t friend_wants(uint8_t who) BANKED;
extern uint8_t lore_ch[6];
uint8_t friend_talk(uint8_t who) BANKED;
void friends_new_day(void) BANKED;
void gift_build(void) BANKED;
void gift_label(uint8_t idx, char *dst) BANKED;
uint8_t gift_give(uint8_t idx) BANKED;

/* ---- mill.c ---- */
extern uint8_t mill_pig, mill_calm, home_pigs, mill_gift;
extern uint16_t pig_dex, pig_feral;
void mill_name(uint8_t id, char *dst) BANKED;
uint8_t mill_feral_count(void) BANKED;
void mill_arrive(void) BANKED;
void mill_new_day(void) BANKED;
void mill_reset(void) BANKED;
void mill_place(void) BANKED;
void mill_update(void) BANKED;
void mill_sprites(void) BANKED;
uint8_t mill_action(uint8_t fx, uint8_t fy) BANKED;
void mill_choose(uint8_t sel) BANKED;
#define ROSTER_MAX 6
extern uint8_t roster_a[ROSTER_MAX], roster_b[ROSTER_MAX], preg_a, preg_b, preg_days, baby_news;
uint8_t coat_set(uint8_t a, uint8_t b) BANKED;
uint8_t roster_add(uint8_t a, uint8_t b) BANKED;
void roster_name(uint8_t i, char *dst) BANKED;
uint8_t roster_breed(uint8_t p, uint8_t q) BANKED;
void roster_release(uint8_t i) BANKED;
void roster_new_day(void) BANKED;
uint8_t roster_look(uint8_t i) BANKED;
extern uint8_t roster_nm[ROSTER_MAX];
void roster_nick(uint8_t i, char *dst) BANKED;
void roster_rename(uint8_t i, int8_t d) BANKED;
uint8_t farm_pig_tile(uint8_t i) BANKED;
void mill_grind(void) BANKED;

/* ---- calendar.c ---- */
uint8_t cal_dom(void) BANKED;
uint8_t cal_season(void) BANKED;
uint8_t cal_year(void) BANKED;
void cal_weather_roll(void) BANKED;
uint8_t crop_in_season(uint8_t kind) BANKED;
void season_change(void) BANKED;
void tint_apply(palette_color_t *dst, const palette_color_t *src) BANKED;

/* ---- skills ---- */
uint8_t skill_level(uint8_t sk) BANKED;
void skill_xp(uint8_t sk, uint8_t amount) BANKED;
void energy_recalc(void) BANKED;

/* ---- items.c (generated) ---- */
void item_name(uint8_t id, char *dst) BANKED;
uint16_t item_sell(uint8_t id) BANKED;
uint8_t item_energy(uint8_t id) BANKED;

/* ---- crew.c ---- */
extern uint8_t crew_hired[2];
extern uint8_t crew_task[2];
extern uint8_t crew_need[2][3];
extern uint8_t crew_unpaid[2];
extern uint8_t crew_cx[2], crew_cy[2];
extern uint8_t furn;
extern uint8_t crew_fee[2];
extern uint8_t crew_wage[2];
uint8_t crew_can_hire(uint8_t i) BANKED;
uint8_t crew_mood(uint8_t i) BANKED;
void crew_hire(uint8_t i) BANKED;
void crew_hour(void) BANKED;
void crew_new_day(void) BANKED;
void bunk_draw(void) BANKED;
#define MENU_KITCHEN 16
#define MENU_BOARD 17
#define MENU_FAIR 18
#define MENU_HELP 19

/* ---- help.c: the Library guide ---- */
extern uint8_t welcomed, tip_pending, help_mask[4], help_seen[4];
void help_reset(void) BANKED;
void help_unlock(uint8_t id) BANKED;
uint8_t help_count(void) BANKED;
uint8_t help_nth(uint8_t n) BANKED;
uint8_t help_is_new(uint8_t id) BANKED;
void help_mark_seen(uint8_t id) BANKED;
uint8_t help_page_count(uint8_t id) BANKED;
void help_title(uint8_t id, char *dst) BANKED;
void help_line(uint8_t id, uint8_t page, uint8_t line, char *dst) BANKED;
void help_poll(void) BANKED;
uint8_t toast_busy(void) BANKED;
#define MENU_HIRE0 14
#define MENU_HIRE1 15

/* ---- save.c ---- */

/* ---- internal helpers shared between the scene files ---- */
uint8_t hero_fits(uint16_t x, uint16_t y) BANKED;
uint16_t u16(const uint8_t *p) BANKED;
palette_color_t dim(palette_color_t c, uint8_t level) BANKED;
void shoo(mover_t *c) BANKED;
void crow_target(mover_t *c, uint8_t mx, uint8_t my) BANKED;
void talk_npc(npc_t *n) BANKED;
void dialog_show(void) BANKED;
void menu_draw(void) BANKED;
void menu_action(void) BANKED;
void box_clear_line(uint8_t row) BANKED;
void put(void) BANKED;
void wide(void) BANKED;
void person(uint8_t sx, uint8_t sy, uint8_t base, uint8_t hp, uint8_t bp, uint8_t flip, uint8_t walk) BANKED;
void draw(void) BANKED;
void report(void) BANKED;
void seed(void) BANKED;
uint8_t play_frame(uint8_t keys, uint8_t pressed) BANKED;
void hud_sprites(void) BANKED;
void hud_hearts(void) BANKED;
void style_number16(uint8_t x, uint8_t y, uint16_t value, uint8_t digits, uint8_t pal, uint8_t win) BANKED;
void ui_icon(uint8_t x, uint8_t y, uint8_t tile, uint8_t win) BANKED;

#endif
