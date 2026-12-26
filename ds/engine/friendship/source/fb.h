// Friendship Bracelets (DS) - engine header. The 3D renderer, the character rig, the bitmap text layer and
// the sound/input mailbox wrappers come from the ICW town engine (ds/icw_source/source/icw.h); the life-sim
// rules (game.c), the data tables (fs_data.h from ds/kit/nrlife_data.js), the menus (screens.c) and the
// multi-district world (world.c) are written for Friendship Bracelets.
#ifndef FB_H
#define FB_H
#include <nds.h>

// ---- sound (ds/engine/arm7 mailbox, snd.c)
void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop);
void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_vol(int ch, int vol);
void snd_pitch(int ch, int hz);
void snd_stop(int ch);
void snd_enable(void);
int snd_play_sample(const void *data, int fmt, u32 bytes, int hz, int vol, int pan, int loop, int lp);
int snd_play_psg(int duty, int hz, int vol, int pan);
int snd_play_noise(int hz, int vol, int pan);
void snd_kill(int ch);
void snd_master(int vol);
void snd_input(void);
#include <math.h>

// World units are metres; DS vertices top out near +/-8, so geometry is scaled by 1/4.
#define SC 0.25f
#define MAT_Y 1.2f
#define HALF 3.0f

// Display-list recorder: while g_rec is set, the draw helpers append packed GPU commands instead of
// sending them, so static geometry is converted from floats once and replayed with glCallList().
extern u32 *g_rec;
extern u32 g_reclen;
extern u32 g_room;      // words left in the pool for the list being recorded
extern u8 g_trunc;      // a word did not fit: the list is dropped, never written past the pool
static inline void RW(u32 w) { if (g_rec) { if (g_reclen < g_room) g_rec[g_reclen++] = w; else g_trunc = 1; } }
static inline void REC(u32 cmd, u32 p) { RW(cmd); RW(p); }
static inline void V(float x, float y, float z)
{
    v16 X = floattov16(x * SC), Y = floattov16(y * SC), Z = floattov16(z * SC);
    if (g_rec) { RW(0x23); RW((u16)X | ((u32)(u16)Y << 16)); RW((u16)Z); }
    else glVertex3v16(X, Y, Z);
}
static inline void T(int u, int v)
{
    if (g_rec) REC(0x22, (u16)inttot16(u) | ((u32)(u16)inttot16(v) << 16));
    else glTexCoord2t16(inttot16(u), inttot16(v));
}
static inline void C(int r, int g, int b)
{
    r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b;
    if (g_rec) REC(0x20, RGB15(r >> 3, g >> 3, b >> 3));
    else glColor3b(r, g, b);
}
static inline void NRM(u32 n) { if (g_rec) REC(0x21, n); else glNormal(n); }
static inline void BEGIN(int type) { if (g_rec) REC(0x40, type); else glBegin(type); }
static inline void END(void) { if (g_rec) RW(0x41); else glEnd(); }
static inline void BIND(int id)
{
    glBindTexture(0, id);
    if (g_rec) {
        REC(0x2A, glGetTexParameter());
        int pal = 0;
        if (id && glGetColorTableParameterEXT(0, GL_COLOR_TABLE_FORMAT_EXT, &pal) && pal >= 0) REC(0x2B, pal);
    }
}
static inline void PFMT(u32 v) { if (g_rec) REC(0x29, v); else glPolyFmt(v); }
static inline void DIFAMB(u16 dif, u16 amb) { if (g_rec) REC(0x30, dif | ((u32)amb << 16)); else { glMaterialf(GL_DIFFUSE, dif); glMaterialf(GL_AMBIENT, amb); } }
void rec_begin(void);
void rec_pool(u32 *buf, u32 words);   // words = size of buf; NULL = back to the shared character pool
#define REC_WORDS(a) ((u32)(sizeof(a) / sizeof((a)[0])))
void rec_pool_reset(u32 *buf);        // reuse a pool from the start (used when a district or a look is rebuilt)
extern u32 town_geom_pool[48000];     // static district geometry pool
extern u32 bench_pool[4096];          // designer preview pool
extern u32 preview_pool[9000];        // creator preview pool
const u32 *rec_end(void);

extern u32 frame;
int load_tex(const void *data, int w, int h, int repeat);
int load_tex_pal(const u16 *px, int w, int h, int repeat);
void free_tex(int id);
extern int tex_fail;
void poly(int alpha, int id);
void box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b);

// ---- data tables (generated: fs_data.h / fs_data.c)
#define FB_SK_N 7
enum { SK_BEADING, SK_WIREWORK, SK_GEMOLOGY, SK_METALWORKING, SK_DESIGN, SK_BUSINESS, SK_SOCIAL };
enum { CK_BEAD, CK_LETTER, CK_CORD, CK_CHARM, CK_STONE, CK_METAL };
enum { SH_RING, SH_STRAND, SH_DROP, SH_BAND };
enum { HAIR_SHORT, HAIR_PONY, HAIR_LONG, HAIR_BUN, HAIR_CURLY, HAIR_BOB, HAIR_BRAIDS, HAIR_TWIN, HAIR_WAVY, HAIR_PIXIE, HAIR_MOHAWK, HAIR_BALD };
enum { OUT_CASUAL, OUT_DRESS, OUT_SKIRT, OUT_HOODIE, OUT_ELEGANT, OUT_COZY };
enum { MK_NONE, MK_NATURAL, MK_BOLD, MK_GLITTER, MK_SMOKY };
enum { PR_NONE, PR_BLDG, PR_NPC, PR_SOUTH, PR_EAST, PR_EVENT };

typedef struct { const char *n; u8 r, g, b; } FbColor;
typedef struct { const char *id, *n, *music, *about; u8 open, b0, bn, gx, gy; u8 r, g, b; } FbDistrict;
typedef struct { const char *id, *n, *kind; u8 dist, row; float x, z, w, d, h, doorx, doorz; u8 r, g, b, rr, rg, rb; } FbBldg;
typedef struct { const char *id, *n, *about, *secret, *goal; u8 circle, home, workB, hangB, birthday, major, female, skin, hair, hairc, eyes, shirt, pants, teaches;
                 u8 styles[3], ns; const char *mats[2]; u8 cols[2], traits[3]; const char *voice[3]; } FbNpc;
typedef struct { const char *id, *n; u8 kind, tier, r, g, b, letter; u16 cents; u32 st; u16 shops; } FbComp;
typedef struct { const char *id, *n; u8 tier, shape, s0, s1, need[FB_SK_N]; u16 labor, base100; u32 tags; } FbType;
typedef struct { const char *n; u8 s, p, level; } FbPattern;
typedef struct { const char *id, *n; u8 q; u16 cents; } FbClasp;
typedef struct { const char *n; u16 cents; } FbDecor;
typedef struct { const char *id, *n, *about; u8 stage, cap, req_ch, req_rep; u16 rent, traffic, req_money; const char *setup[12]; u8 nsetup; } FbVenue;
typedef struct { const char *id, *n, *about, *perk; u8 home, skill, styles[4], ns; } FbCircle;
typedef struct { const char *id, *n, *effect; u16 cost; s8 needs; } FbUpgrade;
typedef struct { const char *n; u8 cap; s8 req; } FbHomeType;
typedef struct { const char *id, *n, *kind, *at; u8 wd, from, to; s8 circle; } FbWeekly;
typedef struct { const char *n, *theme, *kind; u8 season, day; } FbSeasonal;
typedef struct { const char *id, *n; u8 count; s8 type; u16 b0, b1; u8 days, q, rep; u32 circles; } FbCommKind;
typedef struct { const char *id, *n, *about; u8 skill, themes[2]; } FbRival;
typedef struct { const char *shop, *n, *skill; u8 pay, mins, en, xp; } FbJob;
typedef struct { const char *n, *goal; } FbChapter;
typedef struct { const char *id, *n, *about; } FbEnding;

// ---- characters (body.c from ICW wrestler.c, chars.c face painter and look builder)
typedef struct {
    float px, py, pz;          // pelvis offset from the standing position (m)
    float body, torso, head;   // body pitch (lying), torso lean, head nod (deg; + = forward)
    float sh[2], roll[2], el[2];   // shoulder forward raise, arm out, elbow bend  [0]=left [1]=right
    float hip[2], hroll[2], kn[2]; // hip forward raise, leg out, knee bend
    float twist, hipy, bank;       // torso twist over the hips, whole-body turn about the pelvis, sideways roll (deg)
} Pose;
typedef struct {
    u16 skin, hair, hair2, top, pants, boots, accent, eyes;
    float build;        // width scale: 1 normal, <1 skinny, >1 heavy
    float height;       // overall scale
    u8 hairstyle;       // HAIR_* hair style
    u8 fem, outfit, makeup, glasses, nails, earrings;   // creator look fields: outfit (OUT_*), makeup (MK_*), nails/earrings colour index+1 (0 none)
    u8 goatee, overalls, stripes, face2x, vest, sleeveless, club;
    u8 longLashes;      // cute face style
    u8 accessory;       // town people: 1 hair bow, 2 bright cap (0 none)
    u16 wrist1, wrist2; // gifted bracelet on the right wrist (0 = none)
    int faceTex;        // cylindrical head texture (0 = none)
    int matTex;         // 16x16 cel material atlas: 2x2 px colour blocks addressed by mat_col()
    const u32 *dl[24];  // baked body-part display lists (near, far, lean street)
} Look;
void draw_wrestler(const Look *lk, float x, float z, float yaw, const Pose *p, int polyid);
void lights_on(void);
void build_look(Look *lk);
void build_look2(Look *lk, int lodonly);
extern int wr_lod;
float pose_low(const Look *lk, const Pose *p);
float pose_ground(const Look *lk, const Pose *p, float surface);
typedef struct {
    u8 female, skin, hair, hairc, eyes, makeup, glasses, nails, earrings, outfit, shirt, pants, shoes, seed;
    u8 accent, accessory;   // accent colour index+1 (0 = same as shirt); accessory 1 bow, 2 cap
    float height, build;
    u16 wrist1, wrist2;
} FbLookSpec;
void fb_look_build(Look *lk, const FbLookSpec *s);
void fb_npc_look_with_rel(int i, Look *lk);
void fb_preview_look(Look *lk, const FbLookSpec *s);
void fb_chars_reset(void);
void fb_player_look_refresh(void);
extern Look fb_player_look;
extern int fb_face_slots;      // textured faces uploaded since the last district reset (debug)

// ---- UI text and input (ui.c from ICW)
extern u16 ui_back[256 * 192];
extern u16 *fb_sub;
void ui_flip(u16 *dst);
void ui_flip_rows(u16 *dst, int y0, int y1);
void blit_pal8(u16 *dst, const void *bin);
void input_scan(void);
u32 keys_down(void);
u32 keys_held(void);
void touch_get(touchPosition *t);
int text_width(const u8 *font, const char *s);
void draw_text(u16 *fb, const u8 *font, int x, int y, const char *s, u16 col);
void draw_text_c(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col);
void draw_text_fit(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col, int maxw);
void fill_rect(u16 *fb, int x0, int y0, int x1, int y1, u16 col);
int keyboard(u16 *fb, char *name, int maxlen, void (*top)(void));
enum { SFX_HIT, SFX_SLAM, SFX_BELL, SFX_COUNT, SFX_CROWD, SFX_UI, SFX_OK, SFX_COIN, SFX_STEP, SFX_TRICK, SFX_LAND, SFX_BAIL,
       SFX_HIT_LT, SFX_HIT_HV, SFX_HIT_FIN, SFX_HAPPY, SFX_SAD, SFX_CRAFT, SFX_CASH };
void sfx(int kind);
void sfx_tick(void);

// ---- music (music.c sample sequencer: lo-fi bedroom pop / hyperpop, one song per district)
void fb_music_boot(void);
void fb_music(int tune);
void fb_music_tick(void);
extern int fb_music_tune;

// ---- table sizes (must match the generated fs_data.h; the exporter repeats them as plain defines)
#define FB_DISTRICT_N 8
#define FB_BLDG_N 54
#define FB_NPC_N 52
#define FB_COMP_N 305
#define FB_TYPE_N 28
#define FB_PATTERN_N 150
#define FB_STYLE_N 33
#define FB_COLOR_N 16
#define FB_CIRCLE_N 8
#define FB_CLASP_N 5
#define FB_DECOR_N 22
#define FB_VENUE_N 6
#define FB_UPGRADE_N 8
#define FB_HOMETYPE_N 4
#define FB_WEEKLY_N 9
#define FB_SEASONAL_N 13
#define FB_COMMKIND_N 7
#define FB_RIVAL_N 6
#define FB_JOB_N 5
#define FB_CHAPTER_N 8
#define FB_ENDING_N 8
#define FB_START_INV_N 13
#define FB_HO_HAIR_N 7
#define FB_HO_HAIRCOL_N 8
#define FB_HO_BUILD_N 6
#define FB_HO_OUTFIT_N 5

// ---- life-sim state and rules (game.c)
#define FB_MAX_SLOTS 32
#define FB_MAX_DESIGNS 12
#define FB_MAX_OFFERS 3
#define FB_MAX_STAFF 4
#define FB_OFFER_NONE 255
#define FB_EV_MAX 8
#define FB_FLAG_COLLAB 1u
#define FB_FLAG_EXHIBIT 2u
#define FB_FLAG_NICO 4u
#define FB_FLAG_SHOW_ENDING 8u
typedef struct { u8 quality, hasRare, orig, cx; char grade[12]; char pat[20]; char word[8]; u32 styles; u16 cost_c, fair_c, labor; } FbEval;
typedef struct { u8 slots[FB_MAX_SLOTS]; u8 len, type, clasp, stock, made_d, pat_i; u16 cord; char name[18]; u16 made_min; } FbDesign;
typedef struct { float fam, like, trust, shared, tension, score; u8 stage, met, chat, hang, gifts, lessons, c_chat, c_hang, worn, flags, gift_n; u16 last, ask_day, last_lesson, last_buy; } FbRel;
typedef struct { u8 kind, client, count, type, minq, style, rep, live; u16 pay, due, id; } FbOffer;
typedef struct { char name[16]; u8 skill, lvl, salary; } FbStaff;
typedef struct { u8 comp; u16 price, qty, used; } FbStock;
typedef struct { const char *n; u8 kind; u8 from, to; s8 circle; u8 weekly; const char *at; const char *theme; u8 idx; } FbEvt;
typedef struct {
    u16 day, min;
    s32 money_c, earned_c;
    u16 rep_c;
    u8 energy, chapter, venue, trend, district, ending, discovered, circles;
    u16 xp[FB_SK_N];
    char hero_name[16];
    u8 hero_skin, hero_hair, hero_hairc, hero_eyes, hero_makeup, hero_nails, hero_earrings, hero_glasses, hero_outfit, hero_build, hero_height, hero_shirt, hero_pants, hero_shoes;
    float px, pz, yaw;
    u16 inv[FB_COMP_N];
    FbDesign designs[FB_MAX_DESIGNS];
    u8 ndesigns, next_design;
    FbRel rel[FB_NPC_N];
    u8 learned[20];                       // 150 pattern bits
    u16 prices[FB_MAX_DESIGNS];           // asking price per design, cents (0 = fair)
    u16 done_comm, contests, contest_wins, gifts, handmade, rare_used, exhibitions, taught, hangouts, gatherings, collections, boutique_days, sales_count;
    u16 venue_day[6];
    u16 style_xp[24];
    FbOffer offers[FB_MAX_OFFERS], active[FB_MAX_OFFERS];
    u8 noffers, nactive;
    u32 setup; u16 home; u8 nstaff; FbStaff staff[FB_MAX_STAFF];
    u32 flags; u16 last_host;
    u8 trend_wd;
    u8 rivals_met; u8 rival_respect[6]; u16 rival_last[6];
    u8 shop_used[FB_COMP_N];               // bought today per component (transient, for the daily stock cap)
    u16 last_offer_id;
    char msg[96]; u16 msg_t;
} FbState;
extern FbState G;
extern const char *const fb_district_music[8];

void fb_game_new(void);
void fb_msg(const char *fmt, ...);
u32 fb_rnd(void);
u32 fb_hash(const char *s);
int fb_day_rnd(const char *key, u32 day, u32 *state);
int fb_level(int skill);
void fb_add_xp(int skill, int v);
int fb_weekday(void);
int fb_hour(void);
int fb_season(void);
int fb_dom(void);
int fb_mins_of_day(void);
void fb_advance(int mins);
void fb_spend(int mins, int en);
void fb_eat(void);
void fb_sleep(void);
void fb_new_day(void);

// designs
int fb_type_find(const char *id);
const FbType *fb_hero_type(void);
int fb_design_new(int type);
void fb_design_name(FbDesign *d);
void fb_detect(const FbDesign *d, char *pat, int patsz, char *word, int wsz);
int fb_eval(const FbDesign *d, FbEval *ev);
FbEval fb_design_eval(const FbDesign *d);
int fb_design_cost_total(const FbDesign *d, FbEval *ev);
int fb_can_make_type(const FbType *t);
int fb_skill_for(const FbType *t);
int fb_can_craft(const FbDesign *d, char *why, int wsz);
int fb_craft(FbDesign *d, int qty);
int fb_apply_pattern(FbDesign *d, int pat);
int fb_pattern_known(int pat);
u16 fb_design_price(const FbDesign *d);
void fb_design_remove_at(int idx);
int fb_design_first_empty_slot(const FbDesign *d);

// shops, gathering, time
int fb_shop_stock(int bldg, FbStock *out, int max);
int fb_buy(int bldg, int comp, int qty, char *msg, int msz);
int fb_sell_comp(int comp, int qty, char *msg, int msz);
int fb_gather(int bldg, char *msg, int msz);
int fb_shop_kind_of_bldg(int bldg);     // 1 if the building sells parts

// people
FbRel *fb_rel(int npc);
void fb_rel_bump(int npc, float fam, float like, float trust, float shared, float tension);
const char *fb_stage_name(int stage);
int fb_stage_of(int npc);
int fb_npc_place(int npc, int *bldg_out);   // returns district index, -1 at home; *bldg_out = building or -1
float fb_taste(int npc, const FbDesign *d, int *level_out);
const char *fb_line(int npc, int kind);     // 0 chat, 1 circle, 2 remember
int fb_talk(int npc, int kind, char *msg, int msz);
int fb_gift(int npc, int design, char *msg, int msz);
int fb_sell_to_friend(int npc, int design, char *msg, int msz);
int fb_major_beat(int npc, char *msg, int msz);

// business
const FbVenue *fb_venue(void);
int fb_venue_req(const FbVenue *v, char *why, int wsz);
int fb_upgrade_venue(int venue, char *msg, int msz);
int fb_decorate(int item, char *msg, int msz);
int fb_hire(char *msg, int msz);
float fb_decor_score(void);
int fb_open_shop(char *msg, int msz);
int fb_work_shift(int bldg, char *msg, int msz);
int fb_job_for_bldg(int bldg);
int fb_offer_gen(void);
int fb_accept_offer(int i, char *msg, int msz);
void fb_decline_offer(int i);
int fb_offer_matches(const FbOffer *o);
int fb_deliver_offer(int i, char *msg, int msz);
int fb_contest(int design, const char *theme, char *msg, int msz);
int fb_attend_event(const FbEvt *e, char *msg, int msz);
int fb_buy_upgrade(int item, char *msg, int msz);
int fb_host(int *npcs, int n, char *msg, int msz);
const FbHomeType *fb_home_type(void);
int fb_rival_collab(int rival, char *msg, int msz);
int fb_events_today(FbEvt *out, int max);
int fb_simulate_day(int hours, int present, int *sales, int *walk, s32 *rev_c);

// story
int fb_collection_style(void);              // style index with 5+ designs, or -1
int fb_signature_style(void);               // style index with most style xp >= 5, or -1
int fb_friends_at(int stage);
void fb_check_story(void);
void fb_ending_compute(void);
int fb_exhibit(char *msg, int msz);

// save (versioned, backup copy)
int fb_save(void);
int fb_save_exists(void);
int fb_load(void);
void fb_save_note(const char *s);
extern char fb_save_status[48];

// ---- screens (screens.c)
void screens_creator(void);
void screens_phone(void);
void screens_shop(int bldg);
void screens_building(int bldg);
void screens_npc(int npc);
void screens_npc_gift(int npc, int sell);
void screens_bench(void);
void screens_bench_open(void);
void screens_story(void);
void screens_map(void);
void screens_events(void);
void screens_ending(void);
void screens_help(void);
int fbu_list(const char *title, const char *const *items, const char *const *subs, int n, int *sel_io);
int fbu_end(void);
void fbu_pick_reset(void);
int fbu_picked(void);

// ---- world (world.c)
void square_begin(void);
void world_enter(int district, float x, float z, float yaw);
void world_boot(void);
void world_run(void);
void title_top(void);
void creator_top(const FbLookSpec *s, int spin);
void bench_top(const FbDesign *d, int spin);
void world_set_district(int d);
void world_travel(int district);
int world_district(void);
void world_place_player(int bldg);
extern int fb_clock_min, fb_day_no;

// ---- visual effects (fx.c)
#include "fx.h"
#endif
