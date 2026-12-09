#pragma bank 255
#include "game.h"

/* ---- game state (kept while you visit the minigames) ---- */
uint8_t ready;
uint8_t frame;
uint8_t plot[PLOTS];
uint8_t crops[CROPS];
uint8_t seeds[CROPS];
uint8_t items[ITEMS];
uint8_t gp_happy;
uint8_t hen_happy;
uint16_t gold;
uint16_t earned;
uint8_t rain;
uint8_t weather;
uint8_t energy_cap = ENERGY_MAX;
uint16_t xp[SKILLS];
uint8_t mine_floor = 1, mine_max = 1;
uint8_t energy;
uint8_t tool;
uint8_t passout;
uint8_t volume = 4;
uint8_t pending_section;
uint8_t menu_request;
uint8_t day;
uint8_t hour;
uint8_t minute;
uint8_t minute_tick;
uint8_t night;
uint8_t active;
uint8_t harvested;
uint8_t shots;
uint8_t kills;
uint8_t spray_wait;
uint8_t quest[2];
uint8_t pearl_talks;
uint8_t gus_talks;

/* ---- where we are ---- */
uint8_t area;
uint8_t aw, ah, aflags;
uint8_t solid[128];
uint8_t nexit, nhot, nnpc;
uint8_t exits[MAX_EXITS][8];
uint8_t hots[MAX_HOTS][6];
npc_t npcs[MAX_NPCS];
palette_color_t pal_day[32];
palette_color_t pal_night[32];
uint8_t view_x, view_y;
uint8_t hx, hy;
uint8_t hdir, hstep, hmoving;

/* ---- farm creatures ---- */
mover_t crows[CROWS];
uint8_t crow_wait;
mover_t pigs[PIGS];
uint8_t hen_pal[HENS];
uint8_t bubble_pig;
uint8_t bubble_time;
mover_t hens[HENS];
mover_t buddy;
uint8_t buddy_dir;
uint8_t buddy_cool;
uint8_t buddy_step;
drop_t drops[DROPS];

/* ---- window box (dialogue / menus) ---- */
uint8_t ui_mode;
uint8_t hud_y;
uint8_t dlg_first;
uint8_t dlg_count;
uint8_t dlg_page;
uint8_t menu_kind;
uint8_t menu_sel;
uint8_t menu_msg;
uint8_t after_dialog;


uint8_t hud_dirty;
