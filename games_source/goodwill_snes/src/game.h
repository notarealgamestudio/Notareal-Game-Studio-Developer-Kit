/* Goodwill - shared game state */
#ifndef GAME_H
#define GAME_H
#include <snes.h>
#include "eng.h"
#include "gen.h"
#include "sound_ids.h"

#define INV 24          /* bag slots */
#define MAX_NPC_ON 10

/* facing (same order as the map tools) */
#define D_DOWN 0
#define D_UP 1
#define D_LEFT 2
#define D_RIGHT 3

/* sprite VRAM slots (actor index = slot) */
#define SLOT_P1 0
#define SLOT_P2 1
#define SLOT_NPC 2      /* 2 .. 11 */
#define SLOT_ANIMAL 12  /* 12 .. 23: customers and props */

typedef struct {
    u16 item[INV];
    u8 count[INV];
    u8 sel;             /* held slot */
    u8 energy, energy_max;
    u8 face, anim, step, busy, on, ch;
    u16 tool_t;
    u8 hp, hp_max, hurt, pad_;
    u8 name[10];        /* font codes + 1, 0 ends */
    u8 girl, style, skirt, hair, skin, shirt;
} player_t;
extern player_t pl[2];

/* the job (saved) */
#define ROLE_DONATIONS 0
#define ROLE_SORTER 1
#define ROLE_PRICER 2
#define ROLE_WARES 3
#define ROLE_CASHIER 4
#define ROLE_N 5
typedef struct {
    u8 hired, role, days_worked, good_days;     /* good_days: days with a good rating (30 unlocks the storefront) */
    u8 clocked, on_lunch, lunch_done, late;     /* today */
    u16 done_today, mistakes_today;             /* items processed / errors today */
    u16 week_minutes, rating;                   /* minutes on the clock this week; running rating 0-1000 */
    u16 wage;                                   /* dollars per hour */
    u8 store_rented, store_open, rares, clock_out_done;
    u16 lifetime_items;
    u8 arcade_best[4];                          /* hockey: best goal margin, claw wins, ... */
    u8 toys, plat_unlocked, plat_stage, plat_done;   /* brainrot toys found (bits), the unlockable cabinet */
    u16 race_best;                              /* best Cruisin the Planet time, tenths of a second */
} job_t;
extern job_t job;

/* main.c */
extern u16 gold;            /* dollars */
extern u16 day;             /* 1..28 */
extern u16 season;          /* 0..3 */
extern u16 year;
extern u16 minutes;         /* since 6:00 */
extern u16 area, area_flags;
extern u16 frame_count;
extern u8 friend_pts[NPC_COUNT];
extern u8 talked_today[NPC_COUNT];
extern u8 gifted_today[NPC_COUNT];
extern u8 met[NPC_COUNT];
extern u16 two_player;
extern u16 pad_now[2], pad_hit[2];
extern u16 ui_pad;
u16 rnd(void);
void wait_frame(void);
void game_new(void);
u16 game_save(void);
u16 game_load(u16 peek);
void new_day(void);
u16 warp_ok(u16 dest);
u16 weekday(void);          /* 0 Mon .. 6 Sun */
void clock_tick(void);
void clock_add(u16 mins);

/* world.c */
void world_load(u16 a, u16 x, u16 y, u16 face);
void world_frame(void);
u16 spot_at(u16 cx, u16 cy);
u16 door_at(u16 cx, u16 cy);
extern u16 spot_kind, spot_arg;
extern u16 n_warps, n_spots;
extern u8 warps[8 * 32];
extern u8 spots[4 * 48];
extern u8 area_hdr[8];
extern u16 cur_set;
void cam_follow(void);
void set_cell(u16 x, u16 y, u16 mt, u16 overlay);

/* player.c */
void player_frame(u16 i);
void player_frame_gfx(u16 i);
u16 inv_add(u16 p, u16 item, u16 n);
void inv_take(u16 p, u16 slot, u16 n);
u16 inv_count(u16 p, u16 item);
void inv_remove(u16 p, u16 item, u16 n);
void player_spawn(u16 i, u16 x, u16 y, u16 face);
void use_energy(u16 p, u16 n);
void player_palette(u16 i);

/* ui.c */
void ui_init(void);
void ui_hud(void);
void ui_hud_force(void);
void ui_say(u16 text_id, u16 name_id);
void ui_say_num(u16 text_id, u16 name_id, u16 num);
u16 ui_menu(u16 n, u16 *labels, u16 title);
u16 ui_yesno(u16 text_id);
void ui_shop(u16 shop);
void ui_bag(u16 p);
void ui_clear_box(void);
void ui_box(u16 x, u16 y, u16 w, u16 h);
void ui_text_at(u16 x, u16 y, u16 text_id, u16 pal);
void ui_num_at(u16 x, u16 y, u16 v, u16 digits, u16 pal);
void ui_wait_frames(u16 n);
void ui_fade(u16 out);
void ui_icons(void);
extern u16 ui_busy;
extern u16 hud_dirty;
u16 text_load(u16 id);
extern u8 text_buf[400];
extern u16 say_item, say_player, say_num;
void creator(u16 p);
void ui_put_name(u16 x, u16 y, u16 p, u16 pal);
void ui_put_str(u16 x, u16 y, u8 *nm, u16 pal);
void ui_icon_put(u16 oam, u16 slot, u16 x, u16 y, u16 item);
void ui_icon_show(u16 oam, u16 slot, u16 x, u16 y, u16 item);
void icons_hide(u16 from, u16 to);
void clear_rect(u16 x, u16 y, u16 w, u16 h);
void ui_put(u16 x, u16 y, u16 tile, u16 pal);
void ui_price_at(u16 x, u16 y, u16 cents, u16 pal);
extern u16 bg3_dirty;

/* npc.c */
void npc_spawn_area(void);
void npc_frame(void);
u16 npc_at(u16 cx, u16 cy);
void npc_talk(u16 p, u16 who);
void npc_new_day(void);
extern u8 npc_actor[NPC_COUNT];

/* job.c: the interview, the time clock, the stations */
void job_new(void);
void interview(void);
void job_clock(u16 p);
void job_station(u16 p, u16 st);
u16 job_npc_talk(u16 p, u16 n);
void job_frame(void);
void job_new_day(void);
void job_end_of_day(void);
u16 role_word(u16 r);

/* plaza.c: food, counters, booths, the storefront */
void plaza_spawn(void);
void plaza_counter(u16 p, u16 shop);
void plaza_booth(u16 p, u16 b);
void plaza_rent(u16 p);
void eat_item(u16 p, u16 slot);

/* arcade.c: the arcade corner and what the minigames share */
void arcade_play(u16 p, u16 game);
void toys_check(u16 p, u16 item);
void mini_begin(void);
void mini_end(u16 a, u16 x, u16 y, u16 face);
void m7_scene(u16 si);
void mini_sprites(void);
void spr(s16 x, s16 y, u16 t, u16 a, u16 big);
s16 mul88(s16 a, s16 b);
s16 muldiv(s16 a, s16 b, s16 c);
s16 sdiv(s16 a, s16 c);
s16 sin8(u16 a);
s16 cos8(u16 a);
u16 angle_to(s16 dx, s16 dy);
s16 iabs(s16 v);
extern u16 m7_on, m7_cx, m7_cy, m7_ang, sky_x, sky_y, m7_split;
void m7_facade(void);
void m7_start(void);
void m7_stop(void);
void spr_begin(void);
void spr_end(void);
void mini_vclear(void);
/* main.c */
void video_reset(void);
/* racer.c, hockey.c, plat.c, intro.c */
void racer_play(u16 course);
extern u16 racer_place, racer_time;
void hockey_play(void);
void claw_play(void);
extern u16 claw_won;
extern u16 hockey_you, hockey_cpu;
void plat_play(void);
extern u16 plat_start;
u16 intro_play(u16 has_save);

/* sound.c */
extern u16 mus_cur;
void sound_init(void);
void sound_frame(void);
void sfx(u16 id);
void sfx_pan(u16 id, u16 pan);
void music(u16 id);
void music_stop(void);
void music_for_area(u16 a);
#endif
