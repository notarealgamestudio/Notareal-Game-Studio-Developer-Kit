#ifndef ICW_H
#define ICW_H
#include <nds.h>
#include "street.h"
// Sound goes through our own shared-memory mailbox (snd.c) instead of libnds's FIFO messages.
void snd_enable(void);
int snd_play_sample(const void *data, int fmt, u32 bytes, int hz, int vol, int pan, int loop, int lp);
int snd_play_psg(int duty, int hz, int vol, int pan);
int snd_play_noise(int hz, int vol, int pan);
void snd_kill(int ch);
void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop);
void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_vol(int ch, int vol);
void snd_pitch(int ch, int hz);
void snd_stop(int ch);
void snd_master(int vol);
void snd_mic_start(void *ring, u32 bytes, int hz);   // ARM7 microphone capture into a RAM ring (power-of-two bytes)
void snd_mic_stop(void);
u32 snd_mic_count(void);
int snd_mic_state(void);
void snd_input(void);
#define soundEnable() snd_enable()
#define soundPlaySample(d, f, n, hz, v, p, l, lp) snd_play_sample((d), (f), (n), (hz), (v), (p), (l), (lp))
#define soundPlayPSG(duty, hz, v, p) snd_play_psg((duty), (hz), (v), (p))
#define soundPlayNoise(hz, v, p) snd_play_noise((hz), (v), (p))
#define soundKill(ch) snd_kill(ch)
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
// Every recorded word goes through RW, so a pool that runs out drops the rest of the list instead of
// writing over whatever lives after the pool (that is what froze the town).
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
extern int night_dim;   // 0 = daylight colours, else a 0..256 dim (see world.c): the whole North Memphis map is drawn under it
static inline void C(int r, int g, int b)
{
    r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b;
    if (night_dim) {
        r = (r * night_dim >> 8) + 10; g = (g * (night_dim - 14) >> 8) + 8; b = ((b * (night_dim + 38)) >> 8) + 20;
        if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    }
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
        int pal = 0;                                  // palette base too: paletted textures (faces, storefronts) need their own
        if (id && glGetColorTableParameterEXT(0, GL_COLOR_TABLE_FORMAT_EXT, &pal) && pal >= 0) REC(0x2B, pal);
    }
}
static inline void PFMT(u32 v) { if (g_rec) REC(0x29, v); else glPolyFmt(v); }
static inline void DIFAMB(u16 dif, u16 amb) { if (g_rec) REC(0x30, dif | ((u32)amb << 16)); else { glMaterialf(GL_DIFFUSE, dif); glMaterialf(GL_AMBIENT, amb); } }
void rec_begin(void);
void rec_pool(u32 *buf, u32 words);   // words = size of buf; NULL = back to the shared pool
#define REC_WORDS(a) ((u32)(sizeof(a) / sizeof((a)[0])))
// the town's display-list pool, shared with the card shop (the town is rebuilt on the way out).
// Measured worst case is South Farm at 9581 words; 16000 leaves room for the open card shop too.
extern u32 town_geom_pool[16000];
const u32 *rec_end(void);
/* Draw one recorded list. A NULL pointer or a list with no commands (list[0] == 0) is skipped: glCallList()
 * sends a DMA whose length is list[0], and on real DS hardware a DMA word count of 0 moves 0x200000 words
 * (GBATEK), which floods the geometry FIFO and locks the 3D engine. Every glCallList() in the game goes
 * through here. */
static inline void dl_draw(const u32 *l) { if (l && l[0]) glCallList(l); }

extern int tMat, tApron, tCrowd, tFloor, tTron;
extern u32 frame;
int load_tex(const void *data, int w, int h, int repeat);
int load_tex_pal(const u16 *px, int w, int h, int repeat);
extern int tex_fail;
void poly(int alpha, int id);
void box(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b);
void draw_scene(void);
void build_arena(void);

// ---- wrestlers
typedef struct {
    float px, py, pz;          // pelvis offset from the standing position (m)
    float body, torso, head;   // body pitch (lying), torso lean, head nod (deg; + = forward)
    float sh[2], roll[2], el[2];   // shoulder forward raise, arm out, elbow bend  [0]=left [1]=right
    float hip[2], hroll[2], kn[2]; // hip forward raise, leg out, knee bend
    float twist, hipy, bank;       // torso twist over the hips, whole-body turn about the pelvis, sideways roll (deg)
} Pose;

typedef struct {
    u16 skin, hair, hair2, top, pants, boots, accent;
    float build;        // width scale: 1 normal, <1 skinny, >1 heavy
    float height;       // overall scale
    u8 hairstyle;       // 0 short, 1 mohawk+long back, 2 long, 3 ponytail
    u8 goatee, overalls, stripes, fem, face2x, vest, sleeveless;   // face2x: 128x128 photo face map
    u8 club;            // private-room outfit: 1 bikini + top, 2 topless (0 normal gear)
    int faceTex;        // cylindrical head texture (0 = none)
    const u32 *dl[24];   // baked body-part display lists (near, far, and the lean street NPC body)
} Look;

enum { HAIR_SHORT, HAIR_MOHAWK, HAIR_LONG, HAIR_PONY, HAIR_BUN, HAIR_BALD, HAIR_MULLET, HAIR_CURLY };

void draw_wrestler(const Look *lk, float x, float z, float yaw, const Pose *p, int polyid);
#ifdef SCENE_TEST
void scene_test(u16 *sub);   // test build only: boot straight into one scene (rooms.c)
#endif
void pose_lerp(Pose *out, const Pose *a, const Pose *b, float t);
/* ground contact: the lowest point of a pose, and the pelvic offset that puts it on a surface (wrestler.c) */
float pose_low(const Look *lk, const Pose *p);
float pose_ground(const Look *lk, const Pose *p, float surface);
void lights_on(void);
int match_run(u16 *subfb, int player, int opp);
enum { MT_SINGLES, MT_NODQ, MT_RUMBLE, MT_CAGE, MT_LMS, MT_COUNT };
extern int match_type;
extern int match_level;   // story chapter (0..7) makes the rival stronger; -1 is a one-off match
extern int match_diff;    // 0 easy, 1 normal, 2 hard: the rival's sharpness and damage, chosen on the match screen
extern const char *const MATCH_TYPE_NAME[MT_COUNT];
void build_look(Look *lk);

// ---- UI text + create-a-wrestler
extern u16 ui_back[256 * 192];
void ui_flip(u16 *dst);
void ui_flip_rows(u16 *dst, int y0, int y1);
/* a 256x192 screen stored as 256 palette entries plus one index byte per pixel (tools/gen_ui_pal.py) */
void blit_pal8(u16 *dst, const void *bin);
void input_scan(void);
u32 keys_down(void);
u32 keys_held(void);   // libnds keys plus the ARM7's X / Y buttons; use this instead of keysHeld()
void touch_get(touchPosition *t);
int text_width(const u8 *font, const char *s);
void draw_text(u16 *fb, const u8 *font, int x, int y, const char *s, u16 col);
void draw_text_c(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col);
void draw_text_fit(u16 *fb, const u8 *font, int cx, int y, const char *s, u16 col, int maxw);
void fill_rect(u16 *fb, int x0, int y0, int x1, int y1, u16 col);
typedef struct { u8 on[4][16]; u8 note[2][16]; u8 tempo, key, used, pad; } Theme;
extern Theme caw_theme;
enum { SFX_HIT, SFX_SLAM, SFX_BELL, SFX_COUNT, SFX_CROWD, SFX_UI, SFX_OK, SFX_COIN, SFX_STEP, SFX_TRICK, SFX_LAND, SFX_BAIL,
       SFX_HIT_LT, SFX_HIT_HV, SFX_HIT_FIN,
       SFX_DOG, SFX_TRAIN, SFX_SHOTFAR, SFX_SIREN, SFX_RAIN, SFX_TAPE, SFX_GUN };   /* street night ambience, the tape stinger and a close gunshot */
void sfx(int kind);
void crowd_react(int level);   // 0 a murmur, 1 a pop, 2 the whole building
void sfx_tick(void);
void bgm_start(int which);
void bgm_stop(void);
int bgm_now(void);   // which song is playing, -1 = none
extern u16 caw_portrait[46 * 46];
void face_to_portrait(const u16 *tex64, u16 *out);
void seq_start(const Theme *t);
void seq_stop(void);
int seq_tick(void);
int seq_step(void);
int theme_used(const Theme *t);
void theme_run(u16 *sub, void (*top)(void));
const Theme *cast_theme(int id);
int keyboard(u16 *fb, char *name, int maxlen, const char *title, void (*top)(void));
#define ICW_SAVE_SLOTS 3
int save_scan_slots(void);
int save_slot_valid(int slot);
int save_slot_read(int slot, void *data, int size);
int save_slot_write(int slot, const void *data, int size);
int save_slot_erase(int slot);
int save_has_media(void);
int save_write(const void *data, int size);
int save_read(void *data, int size);
int caw_slot_summary(int slot, char *name, int name_n, int *day, int *money_out, int *prog);
/* the in-game save screen: slot text for the North Memphis save, saving into a slot, and the slot in play */
int caw_slot_info(int slot, char *name, int name_n, int *day, int *money_out, int *chapter, int *done, int *tapes);
int caw_save_slot(int slot);
int caw_active_slot(void);
int caw_load_slot(int slot);
void caw_new_game_slot(int slot);
int caw_erase_slot(int slot);
int game_save_now(void);
extern int icw_goto_slots;
extern Look caw_look;
extern int caw_fin;
extern char caw_name[20];
void caw_init(void);
void game_save(void);
int match_grade(void);          // the critic's score for the match that just ended, 0..100
char match_grade_letter(void);  // S, A, B, C or D
extern int story_prog[9], story_align[9];   // one slot per story, Viper is slot 8 (packed into the save's prog[0]/align[0] high byte)
/* One flag per story path, set the moment that character's story reaches THE END. It is saved, so the
 * unlocks (the warehouse, the south farm, the new shop signs) stay open after a reset. */
enum { UN_STEVE, UN_REBECCA, UN_AUSTIN, UN_JOE, UN_SQUID, UN_COUNT };
extern int unlocks[UN_COUNT];
int pick_cast(u16 *sub, const char *title, const int *ids, int n, void (*top)(void));
void npc_look(Look *lk, int sex, int skin, int hair, int hairc, int eyes, int beard, int top, int pants, int boots, float height, float build);
void npc_portrait(int sex, int skin, int hair, int hairc, int eyes, int beard, u16 *out);   // 46x46 card, no texture
const u16 *town_portrait(int i);   // the same card for a townsperson, or 0 (rooms.c)
void world_run(u16 *sub, int player);
int north_front_run(u16 *sub);          // North Memphis title screen and opening cutscene (world.c)
void north_intro_play(u16 *sub);
void north_film_play(u16 *sub);         /* the five-beat opening film (world.c) */
int world_exit_pos(int d, int i, float *x, float *z);   // where exit i of district d is (story waypoint)
void world_car_save(u8 out[STREET_SAVE_BYTES]);         // the pickup's spot and heading in the save block (world.c)
void world_car_load(const u8 in[STREET_SAVE_BYTES]);
void studio_run(u16 *sub, int player);   // the TAPE LAB / Crypt Studio music room (studio.c)
void shop_run(u16 *sub, int kind, const char *name);   // enterable shops: 0 counter, 1 record shop + gear; name = the building sign
/* the studio sound bank shared with the block soundtrack, and the street radio (studio.c, phonk.c) */
void studio_boot(void);
const int8_t *studio_drum(int id, int *len_out);
const int8_t *studio_key(int i);
int studio_note_hz(int midi);
const uint8_t *studio_kit_snd(int kit);
const char *studio_track_name(void);
void studio_radio_start(void);
void studio_radio_stop(void);
void studio_radio_tick(void);
void phonk_tick(void);
void phonk_radio(int on);
int phonk_radio_on(void);
void interior_run(u16 *sub, int player);
void story_run(u16 *sub, int player);
void house_run(u16 *sub, int player);
void jabroni_hawk(u16 *sub, int player);   // the whole skater, straight from the main menu
void intro_run(u16 *sub);
/* boot cutscene pieces: the town street (world.c) and the cabinet attract screens (arcade.c) */
void town_intro_begin(int player, int district);
void town_intro_draw(int t, int total);
void town_intro_end(void);
void arcade_demo_begin(int cab);
void arcade_demo_draw(void);
void arcade_demo_end(void);
extern int money;
/* The open world keeps a friendship count for every named wrestler you talk to, and at most one romance.
 * Both go into the save file, so a friendship you make in Ponyville is still there after a reset. */
extern signed char friend_pts[52];   // one slot per person you can befriend; the NpcDef names its slot (51 is Monte)
extern signed char love_pts[4];      // the romance points of the three women of Ponyville (slot 1..3)
extern signed char lover;       // 0 nobody, 1 JANICE, 2 HEMAVATI, 3 MARIAH
extern signed char lover_gift;  // 1 once her present has been paid

/* ---- alcohol (world.c owns it, match.c and caw.c read it)
 * Two drinks make you slower and stronger. Past eight the town swims, the pad fights you and the pickup is
 * a handful. One drink wears off every game hour. */
extern int drinks;
int drunk_level(void);          // 0 sober, 1 slower and stronger, 2 the screen swims
int drink_power(void);          // the damage multiplier for a wrestler who has had a couple

/* ---- work rate: shifts worked and the critic's grades in the ring, 0..10. The town talks about it. */
extern int ring_grade_sum, ring_matches;
int work_rate(void);
/* Gym training: hours on the weights at the LAKEWOOD GYM, 0..10. It is saved and it adds damage in the ring, so a
 * wrestler who trains has an advantage. gym_train() runs one hour and returns the line the room shows. */
extern int train_pts;
const char *gym_train(void);
int cast_fame(int id);          // 0 nobody knows them, 3 a household name
int cast_cash(int id);          // money that comes with the character on a fresh save
extern int start_bonus_paid;    // a starting cash bonus is paid once per save

/* ---- the life sim (world.c owns the state, caw.c saves it, rooms.c and match.c read it)
 * The town runs on a clock. Each person walks to work in the morning and home at night, so the streets change
 * through the day. You can take a job, rent an apartment or a house, fill it from Walton Market, date the
 * people you meet and hold any of the three ICW belts. */
extern int clock_min;            // minutes since midnight, 0..1439
extern int day_no;               // day 1, 2, 3 ... a week is seven days
extern int life_rent_day;        // the day the rent is paid through
extern int job;                  // JOB_NONE or a JOB_ index (rooms.c)
/* Packed home state, kept in one byte so SaveData stays 456 bytes: bit 0 = rented, bits 1-3 = home index
 * (0..HOME_COUNT-1). An old save with apartment == 1 keeps home index 0. */
#define HOME_COUNT 6
extern u8 apartment;
int life_home_id(void);          // 0..HOME_COUNT-1, or -1 when no place is rented
int life_home_room(void);        // the interior room id of that home, or -1
extern u16 owned;                // apartment furniture: one bit per SHOP_ item
extern u8 food_days;             // days the food basket lasts; 0 means the kitchen is empty
void life_say(const char *s);    // a message on the phone
const char *person_name(int id); // a wrestler or one of the three women of Ponyville
/* The town's own people are found by their friendship slot. A partner is stored as that slot, because
 * it is the only number that belongs to one person in the whole town. */
const char *npc_name_at(int fs);
int npc_cast_at(int fs);
int npc_town_look_at(int fs);
int npc_fs_of_cast(int cast);
const u16 *npc_card_at(int fs);
int life_gift(void);             // give the partner the jewelry: 1 if it counted
int family_discount_pct(int room_id);   // 25 when a family member works in that room, else 0
/* ---- THE PALOMINO: the two dancers, what each of them remembers about you, and the numbers she hands
 * out. The club follows GTA V's: a tip raises how much she likes you, a private dance is the way to earn
 * the number, and the number is what lets you ask her out. */
#define CLUB_N 2
extern u8 club_like[CLUB_N];     // 0..10 how much dancer i likes you (saved)
extern u8 club_tips[CLUB_N];     // dollars you have tipped her (saved)
extern u8 club_num;              // bits 0-1 dancer numbers, bit 2 first morning, bit 3 locked partner, bits 4-6 snack days (saved)
int club_dancer_id(int i);       // the cast or town id of dancer i (rooms.c)
int life_take_out(int fs);       // a night out with the person in that friendship slot (sets dating)
int life_partner_home(void);     // the room you wake in with a partner, or -1 for no partner
int life_first_morning(void);    // 1 on the first wake after a relationship starts
void life_first_morning_done(void);
int life_locked(void);           // 1 while Viper has his non-wrestler partner locked in the flat
int life_snack_days(void);       // days since he gave her snacks, 0..6
void life_snack_give(void);      // resets the snack week
void life_unlock(void);          // turns the key and lets her out
const Look *town_look(int i);    // a townsperson's body (rooms.c)
extern signed char dating;       // the friendship slot of the person you are dating, or -1
extern signed char movein;       // the friendship slot of the person who lives with you, or -1
extern signed char belt_holder[3];   // C_CAST id holding each belt, or -1 for vacant
extern u8 player_belts;          // bit 0 ICW World, bit 1 ICW Women's, bit 2 ICW Extreme
enum { BELT_WORLD, BELT_WOMENS, BELT_EXTREME, BELT_COUNT };
extern const char *const BELT_NAME[BELT_COUNT];
/* The entrance taglines: one per wrestler, written from the character's own story and look in cast.c. The match
 * shows it after the name, and a belt holder shows the belt after that. */
const char *ent_line(int id);
int ent_belt_of(int id);        // -1, or the belt this wrestler is holding
enum { JOB_NONE = -1, JOB_MART, JOB_GOODWILL, JOB_GYM, JOB_DINER, JOB_BUFFET, JOB_WALTON,
       JOB_AUTO, JOB_LAUNDRY, JOB_FARM, JOB_PAL, JOB_BELTS, JOB_PAWN, JOB_PIZZA, JOB_COUNT };
extern const char *const JOB_NAME[JOB_COUNT];   // one name per job; each job's rooms hold a HELP WANTED sign
extern const int JOB_PAY[JOB_COUNT];            // dollars for one four hour shift, banked to payday
extern const int JOB_ROOM[JOB_COUNT];           // the main room id (rooms.c) where a shift is worked
extern const int JOB_BLDG[JOB_COUNT];           // main help-wanted building index in that district (reference only)
/* The wage is paid on a payday, not at the end of the shift: seven days for most jobs and fourteen for
 * Goodwill and the Chinese buffet, the two places the owner named as biweekly. */
extern const int JOB_PERIOD[JOB_COUNT];
extern int job_shift_day;                       // the day of the last shift, so a reload cannot work twice
extern int wage_owed;                           // money worked for and not paid yet
extern int job_pay_day;                         // the day the next payday falls on
extern int shifts_done;                         // shifts worked, which is half of the work rate
enum { SHOP_FOOD, SHOP_CONSOLE, SHOP_JEWELRY, SHOP_RUG, SHOP_LAMP, SHOP_POSTER, SHOP_PLANT, SHOP_SOFA,
       SHOP_POSTER_MANY, SHOP_POSTER_BELT, SHOP_CHAIR, SHOP_TABLE, SHOP_CLOCK, SHOP_MIRROR, SHOP_COUNT };
extern const char *const SHOP_NAME[SHOP_COUNT];
extern const char *const SHOP_DESC[SHOP_COUNT];
extern const int SHOP_COST[SHOP_COUNT];
/* 1 for a piece that hangs on a wall (posters, a clock, a mirror) and 0 for one that stands on the floor. */
extern const u8 SHOP_WALL[SHOP_COUNT];
/* The Sims-style move: each bought piece carries an offset from the spot it was given, in half metres, set
 * with ARRANGE in the flat and saved. Wall pieces slide along their wall, floor pieces move anywhere. */
extern signed char deco_dx[SHOP_COUNT], deco_dz[SHOP_COUNT];
int cast_fem(int id);            // 1 for a woman (cast.c)
const char *clock_str(void);     // "MON 09:12"
void life_advance(int minutes);  // move the clock on; charges the rent when a new day starts
void life_new_game(void);        // defaults for a fresh save
typedef struct {
    const char *title, *tag, *help;
    void (*init)(void); void (*cont)(void);
    int (*tick)(u32 kd, u32 kh); void (*draw)(int attract);
    int (*score)(void); void (*hud)(void);
} Arcade;
extern const Arcade ARC[8];
void arcade_free(u16 *sub, int cab, int free);
extern int spirit_bonus, has_handheld, toys;
void room_run(u16 *sub, int player, int id, const char *label);
void arcade_play(int cab);
void camera_reset(void);
const Look *cast_look(int id);
const Look *cast_look_lod(int id);   // the street's version: the cheap half of the body only (half the memory)
/* C_SLOT1 .. C_SLOT12 are the twelve open places for the next wrestlers. Every list, picker page, match and
 * entrance reads the cast by id, so filling a slot's Def in cast.c and its name is all a new wrestler needs. */
enum { C_STEVE, C_AUSTIN, C_CAW, C_VIPER, C_JOE, C_MICHELLE, C_DANNY, C_REBECCA, C_CLIFF, C_REF, C_SQUID, C_VANE, C_THIEF, C_MONTE, C_HEATHER, C_DEX,
       C_SLOT1, C_SLOT2, C_SLOT3, C_SLOT4, C_SLOT5, C_SLOT6, C_SLOT7, C_SLOT8, C_SLOT9, C_SLOT10, C_SLOT11, C_SLOT12, C_COUNT };
const char *cast_name(int id);
const void *cast_portrait(int id);
int cast_fin(int id);
int cast_heel(int id);
extern const char *FIN_NAME[4];
int load_face(const void *bin);
int load_face64(const void *bin);   // a 64x64 painted face: 512 bytes of palette + 64x64 indices
void build_look2(Look *lk, int lodonly);
void build_club_look(Look *dst, const Look *src, int topless);   // private-room dancer: bikini, or topless
extern int wr_lod;
void caw_run(u16 *sub);

#endif
