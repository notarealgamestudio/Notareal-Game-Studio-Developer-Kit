/* Super Moonlight Holler - shared game state */
#ifndef GAME_H
#define GAME_H
#include <snes.h>
#include "eng.h"
#include "gen.h"
#include "sound_ids.h"

#define INV 24          /* inventory slots per player */
#define FARM_W 64
#define FARM_H 48
#define MAX_PIGS 12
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
#define SLOT_ANIMAL 12  /* 12 .. 23 */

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

/* the couple and their little one (saved) */
typedef struct {
    u8 pts, talk_today, gift_today, married;   /* partner points 0..250 (25 a heart); married 1 = wedding tomorrow, 2 = wed */
    u8 baby_wait, stage, grow, fed, played, asked;  /* stage 0 none 1 baby 2 toddler 3 child 4 farmhand */
    u8 girl, style, skirt, hair, skin, shirt;
    u8 name[10];
} fam_t;
extern fam_t fam;

/* farm life (saved): hens, machines, bundles, forage picked today */
#define MAX_HENS 8
#define MAX_MACH 32
#define COOP_X 33
#define COOP_Y 5
typedef struct { u8 on, hearts, age, petted; } hen_t_;
typedef struct {
    u8 coop_built, coop_hay, eggs, big_eggs;
    hen_t_ hen[MAX_HENS];
    u16 mpos[MAX_MACH];
    u8 mkind[MAX_MACH], min[MAX_MACH], mdays[MAX_MACH];
    u8 bundle[12], bundles_all, carts, bus, pad_;
    u16 quarry_got;
    u8 forage_got[AREA_COUNT];
} life_t;
extern life_t life;
void life_new(void);
void life_spawn(void);
void life_frame(void);
void life_new_day(void);
void life_tree(u16 p, u16 cx, u16 cy, u16 o);
void life_forage_pick(u16 p, u16 cx, u16 cy);
void life_smithy(u16 p, u16 who);
void life_ranch(u16 p);
u16 life_hen_at(u16 cx, u16 cy);
void life_hen_pet(u16 i);
void life_coop_spot(u16 p, u16 arg);
void life_craft(u16 p);
void life_cook(u16 p);
u16 life_place(u16 p, u16 cx, u16 cy);
void life_machine(u16 p, u16 cx, u16 cy);
void life_machine_pickup(u16 p, u16 cx, u16 cy);
void life_bundle(u16 p);
void add_gold(u16 v);
void life_cart(u16 p, u16 arg);
void life_bus(u16 p, u16 arg);
void life_ore(u16 p, u16 cx, u16 cy, u16 o);
void life_quarry_mark(u16 cx, u16 cy);
extern u16 statue_odds;

/* town life (saved) */
#define MAX_TREES 16
typedef struct {
    u8 fest_done, quest_npc, quest_item, quest_days;
    u8 spouse, spouse_of, wed, secret;       /* spouse = villager + 1; wed 1 = wedding tomorrow, 2 = married */
    u8 mail_n, pad_;
    u8 mail[8], mail_item[8];
    u16 dating;
    u16 tpos[MAX_TREES];
    u8 tkind[MAX_TREES], tage[MAX_TREES], tpicked[MAX_TREES];
    u8 blessed, pad2_;          /* days of Brother Amos's blessing left */
} town_t;
void town_almanac(void);

/* skills.c */
#define SK_FARM 0
#define SK_FORAGE 1
#define SK_MINE 2
#define SK_FISH 3
#define SK_COMBAT 4
#define SK_N 5
extern u16 sk_xp[2][SK_N];
extern u8 museum[4];
void skills_new(void);
u16 skill_lv(u16 p, u16 s);
void skill_gain(u16 p, u16 s, u16 xp);
u16 skill_roll(u16 p, u16 s, u16 per);
void skills_show(u16 p);
void library_counter(u16 p);
void geode_crack(u16 p);
void artifact_roll(u16 p, u16 odds);
void arcade(u16 p);
void intro(void);
void studio_logo(void);

/* extras.c */
extern u16 luck, say_num;
void extras_new(void);
void ship_log(u16 item, u16 n);
void ship_report(u16 total);
void extras_new_day(void);
void tv(u16 p);
void board(u16 p);
void farm_stand(u16 p);
extern u16 stand_week;
extern town_t town;
/* ext.c: the Holler Road update (saved as one block) */
#define MAX_CHESTS 8
#define CHEST_SLOTS 12
enum { BUFF_NONE, BUFF_SPEED, BUFF_LUCK, BUFF_FARM, BUFF_FISH, BUFF_MINE, BUFF_FORAGE, BUFF_DEF };
typedef struct {
    u8 buff[2], buff_t[2], speed_t[2], bike[2];
    u8 dating2, letters, gate_open, npc_wed, wed_news, walton_seed;
    u8 jewel[NPC_COUNT];
    u8 arc[NPC_COUNT];          /* bit 0 six-heart asked, 1 said yes, 2 ten-heart scene seen */
    u16 cpos[MAX_CHESTS];
    u8 cstyle[MAX_CHESTS];
    u16 citem[MAX_CHESTS][CHEST_SLOTS];
    u8 ccount[MAX_CHESTS][CHEST_SLOTS];
} ext_t;
extern ext_t ext;
void ext_new(void);
u16 dating_has(u16 n);
void dating_set(u16 n);
u16 ext_skill_bonus(u16 p, u16 s);
u16 ext_defense(u16 p);
void ext_tick(void);
void ext_eat(u16 p, u16 item);
u16 ext_speed(u16 p, u16 sp);
u16 ext_use_item(u16 p, u16 item);
void ext_dismount(u16 p);
void ext_frame(void);
void ext_fish_show(u16 p, u16 stage, u16 fx, u16 fy);
u16 ext_chest_place(u16 p, u16 cx, u16 cy);
u16 ext_chest_open(u16 p, u16 cx, u16 cy);
u16 ext_chest_pickup(u16 p, u16 cx, u16 cy);
u16 ext_walton_has(u16 i);
void ext_area_loaded(void);
u16 ext_letter(u16 p, u16 k, u16 cx, u16 cy);
u16 ext_cook_count(void);
u16 ext_npc_talk(u16 p, u16 n);
u16 ext_npc_arc(u16 p, u16 n);
void ext_new_day(void);
void ext_morning(void);
u16 ext_npc_taken(u16 n);
void ext_unstuck(u16 p);
u16 ui_list(u16 n, u16 *labels);
void ui_clear_rect(u16 x, u16 y, u16 w, u16 h);
void ui_arrow_at(u16 x, u16 y, u16 on);
extern u16 spawn_x, spawn_y;
u16 world_safe_spot(u16 x, u16 y, u16 avoid);

/* more.c: fridge, barn, Walton membership, the three strangers, planted-tree restore */
#define FRIDGE_SLOTS 24
typedef struct {
    u16 fitem[FRIDGE_SLOTS];
    u8 fcount[FRIDGE_SLOTS];
    u16 bitem[FRIDGE_SLOTS];
    u8 bcount[FRIDGE_SLOTS];
    u8 secret;          /* bit0 met Rumi, bit1 met Mani, bit2 met Zoro */
    u8 member, closed, land, austin_msg, pending, news, pad_;
} ext2_t;
extern ext2_t ext2;
void more_new(void);
void more_area_loaded(void);
void more_frame(void);
void more_new_day(void);
void more_morning(void);
void more_fridge(u16 p);
u16 more_kada(u16 p);
u16 more_price(u16 shop, u16 it);
void ui_storage(u16 p, u16 *sitem, u8 *scount, u16 pages, u16 title);
void town_new(void);
u16 fest_today(void);
u8 *town_sched(u16 n, u8 *s);
void town_egg_pick(u16 cx, u16 cy);
void town_frame(void);
u16 town_npc_talk(u16 p, u16 n);
void town_mail(u16 p);
void town_board(u16 p);
void town_fruit(u16 p, u16 cx, u16 cy, u16 o);
u16 town_plant(u16 p, u16 cx, u16 cy);
void town_new_day(void);
void town_morning(void);
extern u16 ui_pad;
void family_new(void);
void family_spawn(void);
void family_frame(void);
u16 family_here(void);
u16 family_interact(u16 i, u16 cx, u16 cy);
void family_bed(u16 i);
void family_new_day(void);
void family_after_pigs(void);
void family_morning(void);
void ui_put_str(u16 x, u16 y, u8 *nm, u16 pal);
extern u16 gold;
extern u16 day;             /* 1..28 */
extern u16 season;          /* 0..3 */
extern u16 year;
extern u16 minutes;         /* since 6:00, 0 .. 1200 (2am) */
extern u16 weather, weather_next; /* 0 sun 1 rain 2 storm 3 snow */
extern u16 area, area_flags;
extern u16 frame_count;
extern u16 tool_lv[8];      /* tool upgrade level per tool */
extern u8 friend_pts[NPC_COUNT];   /* 0..250, 25 = 1 heart */
extern u8 talked_today[NPC_COUNT];
extern u8 gifted_today[NPC_COUNT];
extern u8 met[NPC_COUNT];
extern u16 ship_value;      /* gold the shipping bin will pay tonight */
extern u16 two_player;
extern u16 can_water;       /* watering can water left */

/* farm memory (bank $7F) */
extern u8 farm_g[FARM_W * FARM_H];
extern u8 farm_o[FARM_W * FARM_H];
extern u8 farm_crop[FARM_W * FARM_H];   /* crop index + 1, 0 = none */
extern u8 farm_age[FARM_W * FARM_H];    /* days grown; bit 7 = harvested once (regrowing) */

/* guinea pigs */
typedef struct {
    u8 on, coat, sex, hearts, fed, petted, age, name;
} pig_t;
extern pig_t pigs[MAX_PIGS];

/* world.c */
void world_load(u16 a, u16 x, u16 y, u16 face);
void world_frame(void);
void world_draw(void);
void world_spawn_npcs(void);
u16 spot_at(u16 cx, u16 cy);
u16 door_at(u16 cx, u16 cy);
extern u16 spot_kind, spot_arg;
extern u16 n_warps, n_spots;
extern u8 warps[8 * 32];
extern u8 spots[4 * 48];
extern u8 area_hdr[8];
extern u16 cur_set;
void cam_follow(void);
u16 world_safe_spot(u16 x, u16 y, u16 avoid);
extern u16 spawn_x, spawn_y;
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

/* ui.c */
void ui_init(void);
void ui_hud(void);
void ui_hud_force(void);
void ui_say(u16 text_id, u16 name_id);
void ui_say_num(u16 text_id, u16 name_id, u16 num);
u16 ui_yesno(u16 id);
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
extern u16 say_item, say_player;
void player_palette(u16 i);
void creator(u16 p);
void ui_put_name(u16 x, u16 y, u16 p, u16 pal);
void ui_icon_put(u16 oam, u16 slot, u16 x, u16 y, u16 item);

/* farm.c */
void farm_new(void);
void farm_restore(void);
void farm_store(void);
void farm_new_day(void);
u16 farm_use(u16 p, u16 cx, u16 cy, u16 item);
u16 farm_harvest(u16 p, u16 cx, u16 cy);
void world_debris_tool(u16 p, u16 cx, u16 cy, u16 tool);

/* npc.c */
void npc_spawn_area(void);
void npc_frame(void);
u16 npc_at(u16 cx, u16 cy);
void npc_talk(u16 p, u16 who);
void npc_new_day(void);
extern u8 npc_actor[NPC_COUNT];

/* pigs.c */
void pigs_new(void);
void pigs_spawn(void);
void pigs_frame(void);
void pigs_hutch(u16 p);
void pigs_new_day(void);
void mill_use(u16 p);
u16 pig_at(u16 cx, u16 cy);
void pig_pet(u16 p, u16 i);

/* mine.c */
extern u16 mine_floor, mine_deepest;
void mine_enter(u16 floor);
void mine_frame(void);
u16 mine_rock(u16 p, u16 cx, u16 cy);
void mine_attack(u16 p);
void mine_ladder_check(void);

/* main.c / save.c */
void game_new(void);
u16 game_save(void);
u16 game_load(u16 peek);
void new_day(void);
void wait_frame(void);
/* sound (sound.c) */
extern u16 mus_cur;
void sound_init(void);
void sound_frame(void);
void sfx(u16 id);
void sfx_pan(u16 id, u16 pan);
void music(u16 id);
void music_stop(void);
void music_for_area(u16 a);
u16 rnd(void);
extern u16 pad_now[2], pad_hit[2];
#endif
