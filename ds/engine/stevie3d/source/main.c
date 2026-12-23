// Legend Of Stevie - Nintendo DS prototype: experiments A, B and C plus the first fight loop in one ROM.
//   A: large textured 3D terrain (a 384 x 384 m plateau) with a distant mountain range.
//   B: Ash as a blocky 3D character with a third-person camera, walk/run, jump, climb, glide and collision.
//   C: sector streaming - 16 x 16 sectors of 24 m, drawn at a coarser level of detail with distance, with a live
//      count of sectors, polygons and vertices on the touch screen.
//   Fight: three enemies on one state machine - a quick husk, a slower armoured brute that blocks with a guard, and
//      an archer that keeps its distance and shoots arrows - one sword with a light and a heavy swing that wears out,
//      a shield (Y on the ground), and one chest that opens when a swing reaches it and holds a fresh sword.
// The touch screen is also the benchmark panel: the draw radius and the level of detail change at run time.
// No boot film: the plateau is on screen in the first frame. Nothing in this file needs a data block.
#include <nds.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "font_bin.h"
#include "splash_bin.h"
#include "tex_grass_bin.h"
#include "tex_sand_bin.h"
#include "tex_snow_bin.h"
#include "tex_stone_bin.h"
#include "tex_ash_bin.h"
#include "tex_rock_bin.h"
#include "tex_wood_bin.h"
#include "tex_tree_bin.h"
#include "tex_cloud_bin.h"
#include "tex_sun_bin.h"
#include "tex_moon_bin.h"
#include "tex_face_ash_bin.h"
#include "tex_face_stevie_bin.h"
#include "tex_face_steve_bin.h"
#include "tex_actor_bin.h"
#include "title_bin.h"
#include "ui_bg_bin.h"
#include "icons_bin.h"
#include "music.h"
#include "look_data.h"
#include "cook_data.h"
#include "chem_data.h"
#include "shrine_data.h"
#include "camp_data.h"
#include "region_data.h"
#include "face_data.h"
#include "story_data.h"
#include "../../../shared/mailbox.h"

#define SEC     24.0f                 // metres per sector
#define SECN    12                    // cells per sector side
#define CELL    2.0f                  // metres per cell
#define GRID    16                    // sectors per side
#define SPAN    (GRID * 24)           // metres across the world (384)
#define HNV     (GRID * SECN + 1)     // height samples per side (193)
#define VUNIT   64                    // v16 per metre (1 metre = 1/64 GL unit = 64 v16)
#define SC      (1.0f / 64.0f)        // GL units per metre
#define CSTEP   ((int)(CELL * VUNIT))  // v16 per terrain cell
#define EYE     1.55f
#define VERTS_PER_SEC 614400          // Nintendo DS geometry engine limit, vertices per second

static s16 H[HNV * HNV];              // heights, already in v16
static s16 SIN[512];
static u16 gramp[26];
static int polyCount, vertCount, secCount, grassTex, rockTex, sandTex, snowTex, stoneTex, ashTex, woodTex, treeTex, cloudTex, sunTex, moonTex, texFail, frames, hudFrames;
static int faceAshTex, faceStevieTex, faceSteveTex, actorTex;   // 32x32 face textures for the character models
static int counterShow;                               // top-screen polygon/vertex/FPS overlay (L+R in play)
static int counterHold;                               // frames L+R have been held together
static int msEmu, fps10 = 600, dbgX, dbgY, dbgK;
static volatile int dbgGoalX, dbgGoalZ;      // last goal the beacon/NEXT line pointed at (for the check scripts)
static float hurtT;                   // seconds left of Ash's hit flash; person() is drawn before the combat state
static int blocking;                  // Y on the ground: the shield is up (person() reads it before the state block)
static float parryT;                  // short window after a fresh Y press for a perfect guard

// ---------------------------------------------------------------- the story: Ash, Stevie and old Steve
// Ash and Stevie are brother and sister with the same skin tone; Ash has dark brown hair and Stevie red. Old Man
// Steve never says outright that he is their father, and nothing in the game names their mother. When Ash has done
// all four of his missions Steve is back, only half there, and Stevie becomes playable. Her four missions find the
// things he left behind; after them the ghost has nothing left to say but love.
static int hero;                      // 0 Ash, 1 Stevie
static int stevieUnlocked, stevieAllDone, ghostStage;   // ghostStage 0 none, 1 hints, 2 affirmations
static float ghostX = 8.0f, ghostZ = 16.0f;
// Old Man Steve stands by the fire at the start and hands over the Anbernic Slate. After Ash's four missions he is
// back as the half-there ghost above; the living old man is gone by then.
static float steveX = 2.0f, steveZ = 15.8f;
static int slate;                     // the Anbernic Slate unlocks the map and shrine tabs
static int talkKind;                  // 0 none, 1 ghost, 2 Old Man Steve
static int steveLine;
#define STEVE_OLD_N 8
static const char *const STEVE_OLD[STEVE_OLD_N] =
{
    "OLD MAN STEVE: THE HOLLOW KING DRAINS THE PLATEAU. TAKE THIS SLATE.",
    "STEVE: THE SLATE SHOWS YOUR MAP AND THE SHRINES.",
    "STEVE: FOUR SHRINES SLEEP ON THE PLATEAU. LIGHT THEM.",
    "STEVE: CLIMB THE TOWER AND THE WHOLE MAP OPENS.",
    "STEVE: CLEAR THE CAMPS. THEIR GUARDS SERVE THE HOLLOW KING.",
    "STEVE: THE WILD HORSE WILL CARRY YOU AT A QUARTER.",
    "STEVE: THE THREE GUARDIANS FELL TO THE DARK. RESTORE THEM.",
    "STEVE: WHEN THE TIME COMES, FACE HIM AT THE NORTH RING.",
};
// Story flags: bit0 intro card seen, bit1 midpoint twist done, bit2 Hollow King awake, bit3 Hollow King defeated,
// bit4 ending seen. They save in the upper bits of maxhp/hp (see slot_pack) and old saves load flags 0.
#define SF_INTRO        1
#define SF_MIDPOINT     2
#define SF_HOLLOW_AWAKE 4
#define SF_HOLLOW_DEAD  8
#define SF_ENDING       16
static int storyFlags;
// Cutscenes (WP-7.147): illustrated cards on the bottom screen while the top screen shows an orbit of the plateau.
// Mode 1 is the opening story on a new game; mode 2 is the Hollow King waking. A or a tap turns the page; B or START
// skips the whole scene; SELECT skips and still does its page-cycle job, so a player never feels stuck.
#define CUT_NONE     0
#define CUT_INTRO    1
#define CUT_MIDPOINT 2
static int cutMode, cutPage;
static float cutT;
static int cutPages(int mode) { return mode == CUT_INTRO ? STORY_INTRO_N : (mode == CUT_MIDPOINT ? STORY_MID_N : 0); }
static float endingT;                 // > 0 while the ending pages are on screen
static int endingPage;
static float hollowX = HOLLOW_X, hollowZ = HOLLOW_Z, hollowT, hollowYaw, hollowHurt;
static int hollowState;               // 0 dormant, 1 chase, 2 windup, 3 recover, 4 dead
static int hollowHp;
static float hollowHpMax = HOLLOW_HP_DEF, hollowDmg = HOLLOW_DMG_DEF;
static float hitStop, shakeT;         // combat feel: brief freeze and camera shake on a solid hit
static float sparkX, sparkZ, sparkT;   // hit sparks at the last struck target
static int story_act(void)
{
    if (storyFlags & SF_ENDING) return 3;
    if ((storyFlags & SF_HOLLOW_AWAKE) || (storyFlags & SF_HOLLOW_DEAD)) return 2;
    if ((storyFlags & SF_MIDPOINT) || stevieUnlocked) return 1;
    return 0;
}
// BoTW 02 cooking (cook_data.h): six named wild ingredients and six recipes. Each node is 0 ready in the
// world, 1 picked (in the bag) or 2 used and regrowing; ingT counts the regrow. Dish counts are per recipe.
#define ING_READY 0
#define ING_BAG   1
#define ING_USED  2
static u8 ingState[ING_N], dishCount[REC_N];
static float ingT[ING_N], cookTime = 2.0f, ingRegrow = 60.0f, coldShieldT;
static int dishCap = 3;                 // most dishes of one recipe kept at once (1..4)
static float chemT[6] = { 0.0f, 4.0f, 6.0f, 3.0f, 3.0f, 3.0f };   // live status timers (TUNE rows)
static float chemBurnDps = 4.0f;        // live fire burn damage per second (TUNE row)
static int ing_bag_count(void) { int n = 0; for (int i = 0; i < ING_N; i++) if (ingState[i] == ING_BAG) n++; return n; }
static int dish_total(void) { int n = 0; for (int r = 0; r < REC_N; r++) n += dishCount[r]; return n; }
static int recipe_ready(void)
{
    for (int r = 0; r < REC_N; r++)
        if (dishCount[r] < dishCap && ingState[REC_DEF[r].a] == ING_BAG && ingState[REC_DEF[r].b] == ING_BAG) return r;
    return -1;
}
static int swordElem;                   // 0 none, 1 fire, 2 water, 3 ice, 4 lightning, 5 wind (chem_data.h)
// The wild horse lives near the path east of the spawn. At 25% journey progress it lets Ash mount and ride.
static float horseX = 10.0f, horseZ = 24.0f, horseYaw = 2.2f;
static int horseTamed, riding, horseAnnounced;
static float horsePct = 25.0f, horseSpd = 13.0f;
static u8 explored[GRID * GRID];       // sectors seen, one bit per sector; drawn on the slate map
// ---------------------------------------------------------------- guardian dungeons: grove, desert, memories
// Walk-in guardian dungeons share one structure: an ancient courtyard flattened into the plateau, stone walls with
// one south entrance, two rune gates, three rune stones that open them and a corrupted guardian in the boss room.
// The Greenwild Grove lies on the north-east plateau; the Sunken Desert lies on the south-west plateau. A restored
// guardian gives a heart and progress; Stevie's eight glowing memories are optional finds across the map.
#define DUN_N 3
#define RUNE_N 3
#define G_HP_DEF  240.0f
#define G_DMG_DEF 16.0f
#define D_HP_DEF  320.0f
#define D_DMG_DEF 20.0f
#define S_HP_DEF  400.0f
#define S_DMG_DEF 24.0f
typedef struct { float x0, x1, z0, z1; } WallR;
// One entry per dungeon: footprint, floor height, rune and gate spots, guardian home, name word and palette.
typedef struct
{
    const char *name;       // dungeon name
    const char *gname;      // guardian word: "THE FOREST GUARDIAN", "THE DESERT GUARDIAN"
    float x0, x1, z0, z1, y;
    float runeX[RUNE_N], runeZ[RUNE_N];
    float gateZ[2];         // gate 1 (first room) and gate 2 (boss room)
    float gx, gz;           // guardian home in the boss room
    u16 stone, stone2, trim, gateCol, runeOff, runeOn, heart;
} DunGeo;
static const DunGeo DUN[DUN_N] =
{
    { "GREENWILD GROVE", "FOREST", 100.0f, 140.0f, 88.0f, 132.0f, 8.0f,
      { 106.0f, 106.0f, 134.0f }, { 125.0f, 108.0f, 108.0f }, { 117.0f, 101.0f }, 120.0f, 95.0f,
      RGB15(15, 17, 16) | BIT(15), RGB15(10, 12, 12) | BIT(15), RGB15(7, 20, 9) | BIT(15),
      RGB15(29, 23, 7) | BIT(15), RGB15(31, 14, 4) | BIT(15), RGB15(8, 27, 30) | BIT(15), RGB15(31, 14, 4) | BIT(15) },
    { "SUNKEN DESERT", "DESERT", -140.0f, -100.0f, 88.0f, 132.0f, 8.0f,
      { -134.0f, -134.0f, -106.0f }, { 125.0f, 108.0f, 108.0f }, { 117.0f, 101.0f }, -120.0f, 95.0f,
      RGB15(25, 18, 10) | BIT(15), RGB15(17, 12, 7) | BIT(15), RGB15(29, 23, 11) | BIT(15),
      RGB15(28, 22, 7) | BIT(15), RGB15(31, 16, 4) | BIT(15), RGB15(8, 27, 30) | BIT(15), RGB15(31, 9, 3) | BIT(15) },
    { "STARFALL SPIRE", "STORM", 100.0f, 140.0f, -132.0f, -88.0f, 8.0f,
      { 106.0f, 106.0f, 134.0f }, { -95.0f, -111.0f, -111.0f }, { -103.0f, -119.0f }, 120.0f, -125.0f,
      RGB15(14, 17, 24) | BIT(15), RGB15(9, 11, 16) | BIT(15), RGB15(18, 24, 32) | BIT(15),
      RGB15(24, 26, 10) | BIT(15), RGB15(31, 16, 4) | BIT(15), RGB15(8, 27, 30) | BIT(15), RGB15(20, 14, 31) | BIT(15) },
};
static u8 runeLit[DUN_N][RUNE_N];
static int guardianDone[4];                          // 0 Forest, 1 Desert, 2 Storm restored
static float guardHpMax[DUN_N] = { G_HP_DEF, D_HP_DEF, S_HP_DEF };
static float guardDmgMax[DUN_N] = { G_DMG_DEF, D_DMG_DEF, S_DMG_DEF };
enum { GD_DORMANT, GD_CHASE, GD_WINDUP, GD_RECOVER, GD_STUN, GD_CLEANSED };
typedef struct { float x, z, yaw, anim, hurt, t; int hp, state; } GuardState;
static GuardState guard[DUN_N];
static u8 swHitG[DUN_N], swHitRune[DUN_N][RUNE_N];
#define MEM_N 8
static const float MEM_X[MEM_N] = { -14.0f, 16.0f, -30.0f, 34.0f, -40.0f, 120.0f, -60.0f, 60.0f };
static const float MEM_Z[MEM_N] = {  20.0f, -12.0f, -24.0f, 30.0f,  44.0f,  92.0f,  60.0f, -60.0f };
static u8 memoryMask;
static const char *const MEM_TEXT[MEM_N] =
{
    "MEMORY: TWO CHILDREN RAN IN THE FIELDS",
    "MEMORY: STEVIE CALLED THE SACRED LIGHT",
    "MEMORY: ASH PROMISED TO PROTECT HER",
    "MEMORY: THE ROYAL FAMILY SAW IT COMING",
    "MEMORY: STEVIE TRIED TO WAKE THE LIGHT",
    "MEMORY: THE FOUR GUARDIANS FELL",
    "MEMORY: THE CAPITAL BURNED BEHIND THEM",
    "MEMORY: STEVIE SAVED ASH AND HELD THE DARK",
};
// The five walls of dungeon d: north, west, east and two south pieces beside the 8 m entrance gap.
static void dun_wall(int d, int i, WallR *w)
{
    const DunGeo *g = &DUN[d];
    float cx = (g->x0 + g->x1) * 0.5f;
    if (i == 0) { w->x0 = g->x0; w->x1 = g->x1; w->z0 = g->z0; w->z1 = g->z0 + 2.0f; }
    else if (i == 1) { w->x0 = g->x0; w->x1 = g->x0 + 2.0f; w->z0 = g->z0; w->z1 = g->z1; }
    else if (i == 2) { w->x0 = g->x1 - 2.0f; w->x1 = g->x1; w->z0 = g->z0; w->z1 = g->z1; }
    else if (i == 3) { w->x0 = g->x0; w->x1 = cx - 4.0f; w->z0 = g->z1 - 2.0f; w->z1 = g->z1; }
    else { w->x0 = cx + 4.0f; w->x1 = g->x1; w->z0 = g->z1 - 2.0f; w->z1 = g->z1; }
}
static int dun_near(int d, float x, float z, float pad)
{
    const DunGeo *g = &DUN[d];
    return x > g->x0 - pad && x < g->x1 + pad && z > g->z0 - pad && z < g->z1 + pad;
}
static int gate_open(int d, int g) { return g == 0 ? runeLit[d][0] : (runeLit[d][1] && runeLit[d][2]); }
static int mem_count(void) { int n = 0; for (int i = 0; i < MEM_N; i++) if ((memoryMask >> i) & 1) n++; return n; }
static int latest_memory(void) { for (int i = MEM_N - 1; i >= 0; i--) if ((memoryMask >> i) & 1) return i; return -1; }
static void guardian_reset_state(void)
{
    for (int d = 0; d < DUN_N; d++)
    {
        GuardState *gs = &guard[d];
        gs->x = DUN[d].gx; gs->z = DUN[d].gz; gs->yaw = 0.0f; gs->anim = 0.0f; gs->hurt = 0.0f; gs->t = 0.0f;
        if (guardianDone[d]) { gs->hp = 0; gs->state = GD_CLEANSED; }
        else { gs->hp = (int)(guardHpMax[d] + 0.5f); if (gs->hp < 1) gs->hp = 1; gs->state = GD_DORMANT; }
    }
}
#define ASH_N 4
#define STE_N 4
static const char *const M_ASH[ASH_N] =
{ "OPEN THE CHEST", "CLEAR A SHRINE", "CLIMB THE TOWER", "PUT DOWN ONE OF EACH FOE" };
static const char *const M_STE[STE_N] =
{ "FIND STEVE'S LANTERN", "FIND HIS OLD COAT", "FIND THE LETTER", "TELL STEVE" };
static int ashDone[ASH_N], steDone[STE_N];
typedef struct { float x, z; int found; } Token;
static Token lantern = { -4.0f, 30.0f, 0 }, coat = { -10.0f, 12.0f, 0 }, letter = { -23.0f, -20.0f, 0 };
static int talkOn, talkLine;
// The hints are the whole point: a father's habits, never the word. The mother is never mentioned, once, anywhere.
static const char *const STEVE_HINT[8] =
{
    "STEVE: YOU HOLD THAT SWORD LIKE I TAUGHT",
    "STEVE: THE HOLLOW KING WAS ONCE A KING OF THIS PLATEAU",
    "STEVE: I WAS CLOSER THAN YOU THOUGHT",
    "STEVE: THE FIRE. THE COAT. I LEFT THEM.",
    "STEVE: THE GUARDIANS ARE NOT LOST. WAKE THEM.",
    "STEVE: YOU HAVE MY JAW. HE HAS MY TEMPER",
    "STEVE: I NEVER SAID IT. NOT THEN.",
    "STEVE: GO ON. I WILL BE HERE.",
};
// After Stevie's missions: acceptance, pride and love, and nothing else.
static const char *const STEVE_LOVE[5] =
{
    "STEVE: YOU WERE ALWAYS ENOUGH.",
    "STEVE: I AM PROUD OF WHO YOU BECAME.",
    "STEVE: NOTHING YOU DO COULD LOSE MY LOVE.",
    "STEVE: YOU ARE MY CHILD. ALWAYS.",
    "STEVE: I LOVE YOU. I SHOULD HAVE SAID SO.",
};
#define STEVE_HINT_N 8
#define STEVE_LOVE_N 5

// ------------------------------------------------------------------ BoTW 02 look system
// One preset table (look_data.h) drives 4 times of day x 5 weathers. Sky, horizon, sun/moon, cloud,
// fog colour, ambient tint, fog strength and rainfall all come from the table. Time and weather are
// rows on the game-numbers page and save in the slot, so the look is tunable without a rebuild.
static int lookTimeMode, lookWxMode, lookFogPct = 100;
static float lookDay = 1.0f, lookAnimT, lookWxTimer, lookWxFade = 1.0f;
static int lookWx, lookWxPrev, lookWxCycle;
static float lookFlashT, lookFlash;
static u16 lookSky, lookHorizon, lookSun, lookCloud, lookFog;
static int lookAmbR = 31, lookAmbG = 31, lookAmbB = 31;
static int lookFogEff, lookFogMaxK, lookCloudAmt, lookRainAmt, lookFlashOn;
static float lookFogStart2 = 2304.0f, lookFogEnd2 = 10404.0f, lookFogScale;
static float lookCamX, lookCamY, lookCamZ;
static int lookWetWarned;
static s16 skySin[17], skyCos[17];

static u16 blend15(u16 a, u16 b, int k)
{
    if (k <= 0) return a & 0x7FFF;
    if (k >= 256) return b & 0x7FFF;
    int r = ((a & 31) * (256 - k) + (b & 31) * k) >> 8;
    int g = (((a >> 5) & 31) * (256 - k) + ((b >> 5) & 31) * k) >> 8;
    int bl = (((a >> 10) & 31) * (256 - k) + ((b >> 10) & 31) * k) >> 8;
    return RGB15(r, g, bl);
}
static u16 look_fog_mix2(u16 col, float d2)
{
    if (lookFogEff <= 0 || d2 <= lookFogStart2) return col;
    int k = (int)((d2 - lookFogStart2) * lookFogScale);
    if (k > lookFogMaxK) k = lookFogMaxK;
    if (k <= 0) return col;
    return blend15(col, lookFog, k) | BIT(15);
}
static int look_is_wet(void) { return lookRainAmt > 0; }
static const char *look_time_now(void) { return LOOK_TIME_NAME[((int)lookDay) & 3]; }
static const char *look_wx_now(void) { return LOOK_WX_NAME[lookWx]; }
static void look_apply_now(void);
static void look_set_wx(int w, int announce);
static void look_mode_changed(void);
static void look_update(float dt);
static void look_set_toon(void);

// ------------------------------------------------------------------ helpers
// Face lighting factor only: the ambient tint of the time/weather preset now lives in the hardware toon table
// (look_set_toon), so shade() no longer applies it a second time.
static u16 shade(u16 c, int f)
{
    int r = (c & 31) * f >> 5;
    int g = ((c >> 5) & 31) * f >> 5;
    int b = ((c >> 10) & 31) * f >> 5;
    return RGB15(r, g, b) | BIT(15);
}
static int iv16(float metres) { return (int)(metres * VUNIT); }
static int isn(float radians) { int i = ((int)(radians * 81.48733f)) & 511; return SIN[i]; }   // 512 / 2 pi

// ------------------------------------------------------------------ world shape
static s16 hcalc(int wx, int wz)
{
    int h = 7 * VUNIT;
    int a = (isn(wx * 0.031f) * isn(wz * 0.027f)) >> 12;
    int b = (isn(wx * 0.071f + 1.3f) * isn(wz * 0.063f + 0.4f)) >> 12;
    int c = (isn(wx * 0.19f + 2.1f) * isn(wz * 0.17f)) >> 12;
    h += (4 * VUNIT * a) >> 12;
    h += (2 * VUNIT * b) >> 12;
    h += (5 * VUNIT * c) >> 12;
    int d2 = wx * wx + wz * wz;
    if (d2 < 4900) h = h * (35 + 65 * d2 / 4900) / 100;          // spawn sits in an open bowl
    if (wz < -110) h += (-110 - wz) * 30 * VUNIT / 100;          // northern ridge climbs
    if (wx > 120) h += (wx - 120) * 22 * VUNIT / 100;
    if (h < 10) h = 10;
    if (h > 90 * VUNIT) h = 90 * VUNIT;
    return (s16)h;
}
static float ground(float x, float z)
{
    float fx = (x + SPAN * 0.5f) / CELL, fz = (z + SPAN * 0.5f) / CELL;
    if (fx < 0) fx = 0; if (fx > HNV - 1.001f) fx = HNV - 1.001f;
    if (fz < 0) fz = 0; if (fz > HNV - 1.001f) fz = HNV - 1.001f;
    int ix = (int)fx, iz = (int)fz; float tx = fx - ix, tz = fz - iz;
    float a = H[iz * HNV + ix], b = H[iz * HNV + ix + 1], c = H[(iz + 1) * HNV + ix], d = H[(iz + 1) * HNV + ix + 1];
    return ((a * (1 - tx) + b * tx) * (1 - tz) + (c * (1 - tx) + d * tx) * tz) / VUNIT;
}
static float gslope(float x, float z)
{
    float s = fabsf(ground(x + 0.6f, z) - ground(x - 0.6f, z)) + fabsf(ground(x, z + 0.6f) - ground(x, z - 0.6f));
    return s / 1.2f;
}
// Flatten each dungeon courtyard and blend the ground around it, so the walk in from the plateau is smooth and the
// rooms have one floor height for the walls, gates and the guardian.
static void dungeon_flatten(void)
{
    for (int d = 0; d < DUN_N; d++)
    {
        const DunGeo *g = &DUN[d];
        s16 flat = (s16)iv16(g->y);
        for (int z = 0; z < HNV; z++) for (int x = 0; x < HNV; x++)
        {
            float wx = x * CELL - SPAN * 0.5f, wz = z * CELL - SPAN * 0.5f;
            if (wx < g->x0 - 18.0f || wx > g->x1 + 18.0f || wz < g->z0 - 18.0f || wz > g->z1 + 18.0f) continue;
            float ox = 0.0f, oz = 0.0f;
            if (wx < g->x0) ox = g->x0 - wx; else if (wx > g->x1) ox = wx - g->x1;
            if (wz < g->z0) oz = g->z0 - wz; else if (wz > g->z1) oz = wz - g->z1;
            float out = sqrtf(ox * ox + oz * oz);
            if (out >= 18.0f) continue;
            float k = out > 0.0f ? 1.0f - out / 18.0f : 1.0f;
            float h = (float)H[z * HNV + x];
            H[z * HNV + x] = (s16)(h + ((float)flat - h) * k);
        }
    }
    // The Hollow King's north ring: a flat stone arena at the centre of the plateau.
    {
        s16 flat = (s16)iv16(8.0f);
        for (int z = 0; z < HNV; z++) for (int x = 0; x < HNV; x++)
        {
            float wx = x * CELL - SPAN * 0.5f, wz = z * CELL - SPAN * 0.5f;
            float ox = wx - HOLLOW_X, oz = wz - HOLLOW_Z, out = sqrtf(ox * ox + oz * oz);
            if (out >= 18.0f) continue;
            float k = out > 0.0f ? 1.0f - out / 18.0f : 1.0f;
            float h = (float)H[z * HNV + x];
            H[z * HNV + x] = (s16)(h + ((float)flat - h) * k);
        }
    }
}

// ------------------------------------------------------------------ grass and rock textures (built in RAM, uploaded once)
static unsigned thash(int x, int y, unsigned s)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + s * 2246822519u;
    h ^= h >> 13; h *= 1274126177u; return h ^ (h >> 16);
}
// Seamless tileable value noise: a 64 x 64 tile with `cells` lattice blobs, 0..31.
static int tnoise(int x, int y, int cells, unsigned s)
{
    int gx = x * cells / 64, gy = y * cells / 64;
    int rx = (x * cells) % 64, ry = (y * cells) % 64;
    int gx1 = (gx + 1) % cells, gy1 = (gy + 1) % cells;
    int a = (int)((thash(gx, gy, s) >> 24) & 31);
    int b = (int)((thash(gx1, gy, s) >> 24) & 31);
    int c = (int)((thash(gx, gy1, s) >> 24) & 31);
    int d = (int)((thash(gx1, gy1, s) >> 24) & 31);
    int top = a * (64 - rx) + b * rx;
    int bot = c * (64 - rx) + d * rx;
    return (top * (64 - ry) + bot * ry) >> 12;
}
static int mk_grass(void)
{
    static u16 px[64 * 64] ALIGN(4);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++)
    {
        int n = tnoise(x, y, 8, 11);             // broad lawn patches
        int m = tnoise(x, y, 16, 37);            // small tufts
        unsigned h = thash(x, y, 73);
        int grain = (int)((h >> 24) & 15);
        // Kentucky bluegrass pasture: natural green base, bright blades, a few dry straw flecks.
        int r = 6 + (n >> 3) + (m >> 4) + (grain >> 3);
        int g = 17 + (n >> 1) + (m >> 2) + (grain >> 2);
        int b = 4 + (n >> 4) + (m >> 4);
        if (n > 25 && m > 21) { g += 3; r -= 1; }                // lush clover patches
        if ((h & 31) < 4) { g += 6; r += 3; b += 1; }            // sunlit grass blades
        else if ((h & 31) > 29) { r += 4; g += 1; b += 2; }      // dry straw
        if ((h & 1023) == 7) { r = 22; g = 22; b = 12; }         // rare pale wildflower
        if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; if (g < 3) g = 3;
        px[y * 64 + x] = RGB15(r, g, b) | BIT(15);
    }
    DC_FlushRange(px, sizeof px);
    int id; glGenTextures(1, &id); glBindTexture(0, id);
    if (!glTexImage2D(0, 0, GL_RGBA, 64, 64, 0, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, px))
    { texFail = 1; return 0; }
    return id;
}
static int mk_rock(void)
{
    static u16 px[64 * 64] ALIGN(4);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++)
    {
        int n = tnoise(x, y, 8, 101);
        int m = tnoise(x, y, 16, 211);
        unsigned h = thash(x, y, 307);
        int grain = (int)((h >> 24) & 15);
        // Appalachian limestone/sandstone: warm gray blocks, horizontal bedding and dark cracks.
        int layer = SIN[((y * 24) + (n << 1)) & 511];               // 3 wavy horizontal bands, seamless
        int strata = layer >> 8;                                    // -16..15
        int tone = 14 + (n >> 2) + (m >> 3) + (grain >> 3);
        int r = tone + 1, g = tone, b = tone - 2;
        if (strata > 4) { r += 3; g += 2; b -= 1; }                 // tan sandstone ledges
        else if (strata < -6) { r -= 3; g -= 2; b -= 2; }           // cool shadowed seams
        if (n > 22 && m > 20 && layer > -1200) { g += 3; r -= 1; }  // moss and lichen patches
        if (layer < -3400) { r -= 5; g -= 5; b -= 4; }              // dark bedding cracks
        if (r > 29) r = 29; if (g > 29) g = 29; if (b > 29) b = 29;
        if (r < 3) r = 3; if (g < 3) g = 3; if (b < 3) b = 3;
        px[y * 64 + x] = RGB15(r, g, b) | BIT(15);
    }
    DC_FlushRange(px, sizeof px);
    int id; glGenTextures(1, &id); glBindTexture(0, id);
    if (!glTexImage2D(0, 0, GL_RGBA, 64, 64, 0, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, px))
    { texFail = 1; return 0; }
    return id;
}

// Upload one pre-rendered 16-bit texture from ROM data (WP-7.137). The source is copied to an aligned RAM
// buffer and flushed, so the DS texture upload reads fresh data. Bit 15 of each texel is the alpha bit.
static int load_tex(const void *src, int w, int h)
{
    static u16 buf[64 * 64] ALIGN(4);
    u32 bytes = (u32)w * (u32)h * 2;
    memcpy(buf, src, bytes);
    DC_FlushRange(buf, bytes);
    int id; glGenTextures(1, &id); glBindTexture(0, id);
    if (!glTexImage2D(0, 0, GL_RGBA, w, h, 0, TEXGEN_TEXCOORD | GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T, buf))
    { texFail = 1; return 0; }
    return id;
}

// ------------------------------------------------------------------ boxes, trees, people
static void qbox_sc(float cx, float y0, float cz, float hx, float h, float hz, float s, float c, u16 col)
{
    if (lookFogEff > 0)
    {
        float fdx = cx - lookCamX, fdz = cz - lookCamZ;
        float d2 = fdx * fdx + fdz * fdz;
        if (d2 > lookFogStart2) col = look_fog_mix2(col, d2);
    }
    v16 xs[8], ys[8], zs[8];
    for (int i = 0; i < 8; i++)
    {
        float lx = (i & 1 ? hx : -hx), lz = (i & 2 ? hz : -hz), ly = i & 4 ? h : 0;
        xs[i] = floattov16((cx + lx * c + lz * s) * SC);
        zs[i] = floattov16((cz - lx * s + lz * c) * SC);
        ys[i] = floattov16((y0 + ly) * SC);
    }
    static const u8 Q[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++)
    {
        glColor(shade(col, 31 - f * 2));
        for (int k = 0; k < 4; k++) glVertex3v16(xs[Q[f][k]], ys[Q[f][k]], zs[Q[f][k]]);
        polyCount++; vertCount += 4;
    }
}
static void qbox(float cx, float y0, float cz, float hx, float h, float hz, float yaw, u16 col)
{
    qbox_sc(cx, y0, cz, hx, h, hz, sinf(yaw), cosf(yaw), col);
}
static s16 treeq[4][36][3];                    // four pine sizes, built once
static void build_tree_meshes(void)
{
    for (int t = 0; t < 4; t++)
    {
        float sc = 0.85f + (t + 1) * 0.08f, r = 1.9f * sc, top = 4.6f * sc, mid = 2.2f * sc;
        int v = 0;
        for (int a = 0; a < 6; a++)
        {
            float a0 = a * 1.0472f, a1 = (a + 1) * 1.0472f;
            treeq[t][v][0] = 0; treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = 0; v++;
            treeq[t][v][0] = (s16)iv16(sinf(a0) * r); treeq[t][v][1] = (s16)iv16(mid); treeq[t][v][2] = (s16)iv16(-cosf(a0) * r); v++;
            treeq[t][v][0] = (s16)iv16(sinf(a1) * r); treeq[t][v][1] = (s16)iv16(mid); treeq[t][v][2] = (s16)iv16(-cosf(a1) * r); v++;
        }
        for (int a = 0; a < 6; a++)
        {
            float a0 = a * 1.0472f, a1 = (a + 1) * 1.0472f;
            treeq[t][v][0] = 0; treeq[t][v][1] = (s16)iv16(5.6f * sc); treeq[t][v][2] = 0; v++;
            treeq[t][v][0] = (s16)iv16(sinf(a0) * r * 0.6f); treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = (s16)iv16(-cosf(a0) * r * 0.6f); v++;
            treeq[t][v][0] = (s16)iv16(sinf(a1) * r * 0.6f); treeq[t][v][1] = (s16)iv16(top); treeq[t][v][2] = (s16)iv16(-cosf(a1) * r * 0.6f); v++;
        }
    }
}
static void tree_cones(int x16, int y16, int z16, int t, unsigned k)
{
    u16 leaf = RGB15(4 + (k & 3), 19 + (k & 7), 6) | BIT(15);
    if (lookFogEff > 0)
    {
        float dx = (float)(x16 - (int)(lookCamX * VUNIT)) / VUNIT;
        float dz = (float)(z16 - (int)(lookCamZ * VUNIT)) / VUNIT;
        leaf = look_fog_mix2(leaf, dx * dx + dz * dz);
    }
    glColor(leaf);
    for (int i = 0; i < 18; i++)
    { glVertex3v16((v16)(x16 + treeq[t][i][0]), (v16)(y16 + treeq[t][i][1]), (v16)(z16 + treeq[t][i][2])); if ((i % 3) == 2) { polyCount++; vertCount += 3; } }
    glColor(shade(leaf, 24));
    for (int i = 18; i < 36; i++)
    { glVertex3v16((v16)(x16 + treeq[t][i][0]), (v16)(y16 + treeq[t][i][1]), (v16)(z16 + treeq[t][i][2])); if ((i % 3) == 2) { polyCount++; vertCount += 3; } }
}
// ------------------------------------------------------------------ low-poly character model (about 300 triangles)
// The old box figure is replaced by a 6-12 sided head, torso, limbs, hair, boots and a 32x32 face texture, drawn
// with the DS hardware lights and the toon table so the three light bands give it the cel-shaded DS look.
// DS toon shading multiplies the toon band by the texel colour, so the body binds a 4x4 colour swatch atlas.
enum { SW_SKIN = 0, SW_ASH_TUNIC, SW_ASH_DARK, SW_ASH_HAIR, SW_STEVIE_HAIR, SW_STEVIE_TUNIC, SW_STEVIE_DARK,
       SW_BOOT, SW_PANTS, SW_BELT, SW_ROBE, SW_ROBE_DARK, SW_WHITE_HAIR, SW_LEATHER, SW_HURT, SW_METAL };
static void m_vert(float ox, float oy, float oz, float s, float c, float sc, float lx, float ly, float lz, int sw)
{
    float wx = ox + (lx * c + lz * s) * sc, wz = oz + (-lx * s + lz * c) * sc, wy = oy + ly * sc;
    glTexCoord2t16((sw & 3) * 256 + 128, (sw >> 2) * 256 + 128);     // centre of one 16x16 swatch in the 64x64 atlas
    glVertex3v16(floattov16(wx * SC), floattov16(wy * SC), floattov16(wz * SC));
    vertCount++;
}
// One flat-shaded triangle in character-local metres; the normal is taken from the winding.
static void m_tri(float ox, float oy, float oz, float s, float c, float sc,
                  float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz, int sw)
{
    float nx = (by - ay) * (cz - az) - (bz - az) * (cy - ay);
    float ny = (bz - az) * (cx - ax) - (bx - ax) * (cz - az);
    float nz = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    float nl = sqrtf(nx * nx + ny * ny + nz * nz);
    if (nl < 1e-6f) { nx = 0; ny = 1; nz = 0; } else { nx /= nl; ny /= nl; nz /= nl; }
    float wnx = nx * c + nz * s, wnz = -nx * s + nz * c;
    glNormal(NORMAL_PACK(floattov10(wnx), floattov10(ny), floattov10(wnz)));
    m_vert(ox, oy, oz, s, c, sc, ax, ay, az, sw);
    m_vert(ox, oy, oz, s, c, sc, bx, by, bz, sw);
    m_vert(ox, oy, oz, s, c, sc, cx, cy, cz, sw);
    polyCount++;
}
// A vertical n-sided prism (torso, head, hair, belt) with an optional top cap.
static void m_prism(float ox, float oy, float oz, float s, float c, float sc,
                    float y0, float y1, float r0, float r1, int n, int sw, int cap)
{
    for (int i = 0; i < n; i++)
    {
        float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n;
        float x0 = sinf(a0), z0 = cosf(a0), x1 = sinf(a1), z1 = cosf(a1);
        float A0x = x0 * r0, A0z = z0 * r0, B0x = x1 * r0, B0z = z1 * r0;
        float B1x = x1 * r1, B1z = z1 * r1, A1x = x0 * r1, A1z = z0 * r1;
        m_tri(ox, oy, oz, s, c, sc, A0x, y0, A0z, B0x, y0, B0z, B1x, y1, B1z, sw);
        m_tri(ox, oy, oz, s, c, sc, A0x, y0, A0z, B1x, y1, B1z, A1x, y1, A1z, sw);
        if (cap) m_tri(ox, oy, oz, s, c, sc, 0, y1, 0, A1x, y1, A1z, B1x, y1, B1z, sw);
    }
}
// One n-sided limb segment between two character-local points (legs, arms, boots, ponytail, staff).
static void m_seg(float ox, float oy, float oz, float s, float c, float sc,
                  float ax, float ay, float az, float bx, float by, float bz, float r0, float r1, int n, int sw)
{
    float ux = bx - ax, uy = by - ay, uz = bz - az, l = sqrtf(ux * ux + uy * uy + uz * uz);
    if (l < 1e-5f) return;
    ux /= l; uy /= l; uz /= l;
    float rx = 0, ry = 1, rz = 0;
    if (fabsf(uy) > 0.9f) { rx = 1; ry = 0; }
    float px = uy * rz - uz * ry, py = uz * rx - ux * rz, pz = ux * ry - uy * rx;
    float pl = sqrtf(px * px + py * py + pz * pz); px /= pl; py /= pl; pz /= pl;
    float qx = uy * pz - uz * py, qy = uz * px - ux * pz, qz = ux * py - uy * px;
    for (int i = 0; i < n; i++)
    {
        float a0 = i * 6.2831853f / n, a1 = (i + 1) * 6.2831853f / n;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float d0x = px * c0 + qx * s0, d0y = py * c0 + qy * s0, d0z = pz * c0 + qz * s0;
        float d1x = px * c1 + qx * s1, d1y = py * c1 + qy * s1, d1z = pz * c1 + qz * s1;
        float A0x = ax + d0x * r0, A0y = ay + d0y * r0, A0z = az + d0z * r0;
        float B0x = ax + d1x * r0, B0y = ay + d1y * r0, B0z = az + d1z * r0;
        float B1x = bx + d1x * r1, B1y = by + d1y * r1, B1z = bz + d1z * r1;
        float A1x = bx + d0x * r1, A1y = by + d0y * r1, A1z = bz + d0z * r1;
        m_tri(ox, oy, oz, s, c, sc, A0x, A0y, A0z, B0x, B0y, B0z, B1x, B1y, B1z, sw);
        m_tri(ox, oy, oz, s, c, sc, A0x, A0y, A0z, B1x, B1y, B1z, A1x, A1y, A1z, sw);
    }
}
static int hero_kind(void) { return hero ? 1 : 0; }
static void draw_person(float x, float y, float z, float yaw, float sc, float anim, int glide, int kind)
{
    float s = sinf(yaw), c = cosf(yaw), sw = sinf(anim) * 0.55f;
    int tunic = kind == 1 ? SW_STEVIE_TUNIC : (kind == 2 ? SW_ROBE : SW_ASH_TUNIC);
    int tunic2 = kind == 1 ? SW_STEVIE_DARK : (kind == 2 ? SW_ROBE_DARK : SW_ASH_DARK);
    int hair = kind == 1 ? SW_STEVIE_HAIR : (kind == 2 ? SW_WHITE_HAIR : SW_ASH_HAIR);
    int skin = (kind == 0 && hurtT > 0.0f) ? SW_HURT : SW_SKIN;
    if (kind == 0 && hurtT > 0.0f) tunic = SW_HURT;
    int id = 9;                                              // POLY_ID 9: edge colour 1 (warm ink)
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(id) | POLY_FORMAT_LIGHT0 | POLY_FORMAT_LIGHT1 | POLY_TOON_HIGHLIGHT | POLY_FOG);
    glMaterialf(GL_DIFFUSE, RGB15(31, 31, 31));               // white material: hardware lights pick the toon band
    glMaterialf(GL_AMBIENT, RGB15(11, 11, 14));
    glBindTexture(0, actorTex);
    glBegin(GL_TRIANGLES);
    if (kind == 2)                                          // Old Man Steve: a long robe instead of legs and tunic
    {
        m_prism(x, y, z, s, c, sc, 0.02f, 1.18f, 0.30f, 0.18f, 10, tunic, 1);
        m_prism(x, y, z, s, c, sc, 1.02f, 1.16f, 0.20f, 0.23f, 10, tunic2, 0);
        m_prism(x, y, z, s, c, sc, 1.16f, 1.27f, 0.065f, 0.07f, 6, skin, 0);
        m_prism(x, y, z, s, c, sc, 1.24f, 1.54f, 0.16f, 0.17f, 12, skin, 1);
        m_prism(x, y, z, s, c, sc, 1.46f, 1.62f, 0.195f, 0.05f, 12, hair, 1);
        m_prism(x, y, z, s, c, sc, 1.16f, 1.28f, 0.11f, 0.07f, 8, hair, 0);
        m_seg(x, y, z, s, c, sc, -0.23f, 1.08f, 0.0f, -0.32f, 0.66f, 0.12f, 0.07f, 0.05f, 6, tunic);
        m_seg(x, y, z, s, c, sc,  0.23f, 1.08f, 0.0f,  0.34f, 0.70f, 0.08f, 0.07f, 0.05f, 6, tunic);
        m_seg(x, y, z, s, c, sc,  0.34f, 0.70f, 0.08f,  0.36f, 0.02f, 0.04f, 0.04f, 0.04f, 6, SW_LEATHER);
    }
    else
    {
        // legs and boots, with a walk swing
        for (int k = 0; k < 2; k++)
        {
            float sd = k ? -1.0f : 1.0f, fz = sw * sd * 0.16f;
            m_seg(x, y, z, s, c, sc, sd * 0.115f, 0.10f, fz, sd * 0.115f, 0.62f, 0.0f, 0.078f, 0.098f, 6, SW_PANTS);
            m_seg(x, y, z, s, c, sc, sd * 0.115f, 0.02f, fz, sd * 0.115f, 0.16f, fz, 0.092f, 0.086f, 6, SW_BOOT);
            m_seg(x, y, z, s, c, sc, sd * 0.115f, 0.045f, fz, sd * 0.115f, 0.045f, fz + 0.15f, 0.078f, 0.062f, 6, SW_BOOT);
        }
        // tunic, flared hem, belt and collar
        m_prism(x, y, z, s, c, sc, 0.60f, 1.20f, 0.225f, 0.165f, 10, tunic, 1);
        m_prism(x, y, z, s, c, sc, 0.50f, 0.66f, 0.265f, 0.225f, 10, tunic2, 0);
        m_prism(x, y, z, s, c, sc, 0.78f, 0.86f, 0.236f, 0.232f, 10, SW_BELT, 0);
        m_prism(x, y, z, s, c, sc, 1.08f, 1.20f, 0.19f, 0.215f, 10, tunic2, 0);
        // neck, head, hair cap and back hair (or Stevie's red ponytail)
        m_prism(x, y, z, s, c, sc, 1.16f, 1.27f, 0.065f, 0.07f, 6, skin, 0);
        m_prism(x, y, z, s, c, sc, 1.24f, 1.54f, 0.16f, 0.17f, 12, skin, 1);
        m_prism(x, y, z, s, c, sc, 1.46f, 1.62f, 0.195f, 0.05f, 12, hair, 1);
        m_seg(x, y, z, s, c, sc, 0, 1.46f, -0.13f, 0, 1.24f, -0.18f, 0.16f, 0.11f, 8, hair);
        if (kind == 1) m_seg(x, y, z, s, c, sc, 0, 1.36f, -0.17f, sw * 0.05f, 0.96f, -0.30f, 0.07f, 0.025f, 6, hair);
        // arms: sleeves and arms, or held forward with the shield
        for (int k = 0; k < 2; k++)
        {
            float sd = k ? -1.0f : 1.0f;
            if (kind == 0 && blocking)
            {
                m_seg(x, y, z, s, c, sc, sd * 0.22f, 1.10f, 0.02f, sd * 0.27f, 0.86f, 0.30f, 0.068f, 0.05f, 6, tunic);
                m_seg(x, y, z, s, c, sc, sd * 0.27f, 0.86f, 0.30f, sd * 0.28f, 0.72f, 0.42f, 0.05f, 0.042f, 6, skin);
            }
            else
            {
                m_seg(x, y, z, s, c, sc, sd * 0.235f, 1.10f, 0.0f, sd * 0.30f, 0.92f, -sw * sd * 0.16f, 0.07f, 0.055f, 6, tunic);
                m_seg(x, y, z, s, c, sc, sd * 0.30f, 0.92f, -sw * sd * 0.16f, sd * 0.31f, 0.70f, -sw * sd * 0.28f, 0.055f, 0.044f, 6, skin);
            }
        }
        if (kind == 0 && blocking)                              // the shield quads Ash raises with Y
        {
            m_tri(x, y, z, s, c, sc, -0.28f, 0.36f, 0.40f, 0.28f, 0.36f, 0.40f, 0.28f, 1.04f, 0.40f, SW_METAL);
            m_tri(x, y, z, s, c, sc, -0.28f, 0.36f, 0.40f, 0.28f, 1.04f, 0.40f, -0.28f, 1.04f, 0.40f, SW_METAL);
        }
    }
    if (glide)                                                  // paraglider wing
    {
        m_tri(x, y, z, s, c, sc, -0.95f, 1.72f, -0.10f, 0.95f, 1.72f, -0.10f, 0.0f, 1.95f, 0.35f, SW_LEATHER);
        m_tri(x, y, z, s, c, sc, -0.95f, 1.72f, -0.10f, 0.95f, 1.72f, -0.10f, 0.0f, 1.95f, -0.40f, SW_ROBE_DARK);
        m_seg(x, y, z, s, c, sc, -0.36f, 1.36f, 0.0f, -0.90f, 1.72f, -0.10f, 0.02f, 0.02f, 4, SW_BOOT);
        m_seg(x, y, z, s, c, sc,  0.36f, 1.36f, 0.0f,  0.90f, 1.72f, -0.10f, 0.02f, 0.02f, 4, SW_BOOT);
    }
    glEnd();
    // face texture: a 32x32 card just in front of the head (skin, eyes, brows, mouth, fringe).
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(id));
    glBindTexture(0, kind == 1 ? faceStevieTex : (kind == 2 ? faceSteveTex : faceAshTex));
    glColor(RGB15(31, 31, 31) | BIT(15));
    float fw = 0.148f, fz = 0.168f, yt = 1.51f, yb = 1.255f;
    float X0 = x + (-fw * c + fz * s) * sc, Z0 = z + (fw * s + fz * c) * sc;   // local (-fw, fz)
    float X1 = x + ( fw * c + fz * s) * sc, Z1 = z + (-fw * s + fz * c) * sc;  // local (+fw, fz)
    v16 YT = floattov16((y + yt * sc) * SC), YB = floattov16((y + yb * sc) * SC);
    glBegin(GL_QUADS);
    glTexCoord2t16(0, 0);       glVertex3v16(floattov16(X0 * SC), YT, floattov16(Z0 * SC));
    glTexCoord2t16(1024, 0);    glVertex3v16(floattov16(X1 * SC), YT, floattov16(Z1 * SC));
    glTexCoord2t16(1024, 1024); glVertex3v16(floattov16(X1 * SC), YB, floattov16(Z1 * SC));
    glTexCoord2t16(0, 1024);    glVertex3v16(floattov16(X0 * SC), YB, floattov16(Z0 * SC));
    polyCount++; vertCount += 4;
    glEnd();
    glBindTexture(0, 0);
}
static void person(float x, float y, float z, float yaw, float sc, float anim, int glide)
{
    draw_person(x, y, z, yaw, sc, anim, glide, hero_kind());
}

// ------------------------------------------------------------------ state
static float px, py, pz, vy, yaw, camyaw = 0.35f, campitch = 0.42f;
static float spawnX = 0.0f, spawnZ = 18.0f;      // the level page can move this; Ash comes back here when he goes down
static int onground = 1, gliding, climbing, paused, pauseSel;
static float stamina = 100.0f, anim;
static int radius = 2, coarseLod = 1;   // coarse LOD past the first ring keeps the vertex budget
#ifndef PAGE_START
#define PAGE_START 0                    // test hooks: -DPAGE_START=1 -DSEL_START=16 opens the map on the shrine
#endif
#ifndef SEL_START
#define SEL_START 1
#endif
// Bottom-screen pages. INV is the normal gameplay screen; MAP and SHRINES need the Anbernic Slate; LEVEL, TUNE and
// MISSIONS are the studio's no-code editor pages. SELECT cycles them (before the slate it skips MAP and SHRINES) and
// the touch tabs switch directly.
#define PG_INV      0
#define PG_MAP      1
#define PG_SHRINES  2
#define PG_LEVEL    3
#define PG_TUNE     4
#define PG_MISSIONS 5
#define PG_COOK     6
static int page = PAGE_START, sel = SEL_START;   // and the level-page marker it edits
static int svDirty, svType = -2, svOK;  // a page changed something; the save chip type (-2 = not asked yet)
static float svMsgT;
static const char *svMsg;
static int activeSlot = -1;
typedef struct { int valid, hero, pct, shrines, slate, horse, ending; u32 frames; int memories, guardians; } SlotInfo;
static SlotInfo slotInfo[3];
static int in_menu = 1, menuPage = 0, menuSlot = 0, eraseArm = -1;
static float menuT;
static const char *menuMsg;
static float menuMsgT;
static u32 playFrames;
static void sv_save(void);
static void sv_scan_slots(void);
static void slot_start(int i);
static void slot_clear(int i);
static void page_cycle(void);
static void page_close(void);
static void mission_page(void);
static void cook_page(void);

// ------------------------------------------------------------------ combat: sword, three enemy kinds, chest
// Three enemies share one state machine. The husk is quick and fragile. The armoured brute is slower, has more health
// and raises a shield guard, so light swings bounce off it: hit it from behind, or break the guard with heavy swings.
// The archer stays back and shoots, so Ash must close on it behind his own shield.
#define FOE_N       3
#define FOE_ALL     (FOE_N + CAMP_N * CAMP_GUARDS)
#define FOE_POSTS   3
#define ARROW_N     4
#define PL_N        13                      // Ash and sword numbers: the first rows of the tune page
// Every fight number is a variable with a default, not a #define read at compile time, so the tune page changes the
// game on the spot and the save file keeps the change. The defaults are the second-pass balance from 2026-12-13.
static float lightDmg = 16.0f, heavyDmg = 36.0f;
static float lightReach = 2.6f, heavyReach = 3.3f;
static float lightTime = 0.34f, heavyTime = 0.62f;
static float spinTime = 0.55f;             // spin attack duration (unlocked by all 8 region tokens)
static float wearMax = 30.0f;               // sword swings before it breaks: 1 a light swing, 3 a heavy one
static float chestBonus = 25.0f;
static float walkSpd = 5.0f, runSpd = 9.0f, jumpV = 7.4f;
static float staminaMax = 100.0f, shieldDrain = 6.0f;
static float plDef[PL_N];                   // the defaults, captured at boot for the B key
enum { FOE_HUSK, FOE_BRUTE, FOE_ARCHER };
enum { FOE_PATROL, FOE_ALERT, FOE_CHASE, FOE_WINDUP, FOE_RECOVER, FOE_STUN, FOE_DEAD };

typedef struct
{
    const char *name, *sees, *falls, *wakes, *hits;
    int maxhp, dmg, blocks, ranged;
    // sight m, walk, run, strike m, body, radius, wind-up s, wake s, recover s, ranged stand-off m
    float sight, patrol, chase, strike, scale, rad, wind, wait, rec, keep;
} FoeKind;
static const FoeKind FK_DEF[FOE_N] =
{
    { "HUSK",  "THE HUSK SAW YOU",  "THE HUSK FALLS",  "ANOTHER HUSK WAKES",       "THE HUSK HIT YOU",
      100, 12, 0, 0, 16.0f, 1.5f, 3.6f, 2.9f, 1.00f, 0.55f, 0.45f, 6.0f, 0.60f, 0.0f },
    { "BRUTE", "THE BRUTE SAW YOU", "THE BRUTE FALLS", "THE BRUTE RISES",          "THE BRUTE HIT YOU",
      180, 14, 1, 0, 13.0f, 1.0f, 1.8f, 3.1f, 1.32f, 0.80f, 0.85f, 9.0f, 1.05f, 0.0f },
    { "ARCHER", "THE ARCHER SAW YOU", "THE ARCHER FALLS", "ANOTHER ARCHER STEPS OUT", "THE ARCHER HIT YOU",
      70, 5, 0, 1, 13.5f, 1.2f, 2.6f, 0.0f, 0.95f, 0.50f, 0.95f, 7.0f, 2.20f, 8.5f },
};
static const float POST_DEF[FOE_N][FOE_POSTS][2] =
{
    { { -3.5f, 4.0f }, { 5.0f, -3.0f }, { -8.0f, -9.0f } },     // husk posts
    { { 7.0f, 9.0f }, { -9.0f, 5.0f }, { -1.0f, -9.0f } },      // brute posts, the first one in view of the spawn
    { { -13.0f, 32.0f }, { 14.0f, 30.0f }, { -18.0f, -4.0f } }, // archer posts, the first one out of sight of the spawn
};
static float POST[FOE_N][FOE_POSTS][2];          // copied from POST_DEF, then moved on the level page
static FoeKind FK[FOE_N];                       // live copy of FK_DEF: the tune page edits this one

typedef struct { float x, y, z, vx, vy, vz, t; int live; } Arrow;
static Arrow arrow[ARROW_N];
static int arrowNext;

typedef struct { float x, z, y, yaw, t, anim, hurt, lost, guard, gcd; int hp, state, post, kind, guarding, broke; u8 elem, camp, campSlot; float elemT, burnAcc; } Foe;
static Foe foe[FOE_ALL];
static int kindKilled[FOE_N];            // one of each, for Ash's fourth mission
static u8 campCleared[CAMP_N], campChest[CAMP_N];   // saved in slot byte 83
float campReward = 20.0f;                // max HP per camp chest (TUNE row later; global so the check can read it)
static int swHitCamp[CAMP_N];            // a swing opens each camp chest once
static void foe_post(int i, int p, float *x, float *z)
{
    if (foe[i].camp < CAMP_N)
    {
        const CampDef *c = &CAMP_DEF[foe[i].camp];
        *x = c->x + CAMP_POST[foe[i].campSlot][p][0];
        *z = c->z + CAMP_POST[foe[i].campSlot][p][1];
    }
    else { *x = POST[i][p][0]; *z = POST[i][p][1]; }
}
static void foe_init_all(void)
{
    for (int i = 0; i < FOE_ALL; i++)
    {
        Foe *f = &foe[i];
        f->camp = 255; f->campSlot = 0;
        if (i < FOE_N) { f->kind = i; f->x = POST[i][0][0]; f->z = POST[i][0][1]; }
        else
        {
            int c = (i - FOE_N) / CAMP_GUARDS, g = (i - FOE_N) % CAMP_GUARDS;
            f->camp = (u8)c; f->campSlot = (u8)g; f->kind = CAMP_DEF[c].guard[g];
            f->x = CAMP_DEF[c].x + CAMP_POST[g][0][0]; f->z = CAMP_DEF[c].z + CAMP_POST[g][0][1];
        }
        f->y = ground(f->x, f->z); f->yaw = 3.0f; f->hp = FK[f->kind].maxhp; f->state = FOE_PATROL; f->guard = 100.0f;
        f->guarding = 0; f->broke = 0; f->t = 0.0f; f->post = 0; f->lost = 0.0f; f->hurt = 0.0f; f->anim = 0.0f;
        f->elem = 0; f->elemT = 0.0f; f->burnAcc = 0.0f;
        if (f->camp < CAMP_N && campCleared[f->camp]) { f->state = FOE_DEAD; f->t = 99.0f; f->hp = 0; }
    }
}

#define CHEST_X 3.5f
#define CHEST_Z 10.5f
typedef struct { float x, z, t; int open; } Chest;
static Chest chest = { CHEST_X, CHEST_Z, 0.0f, 0 };

// ---------------------------------------------------------------- BoTW-style landmarks
// The three things Breath of the Wild taught the player to look for, scaled down to one plateau: a campfire (warmth
// and a cooked meal), a shrine (a stamina vessel) and a tower (the map). A cold band above 30 m is the reason to want
// the fire. Each one is a position plus a flag, so the level page can move it and the save file can keep it.
typedef struct { float x, z; int done; } Landmark;
#define FIRE_X   (-9.0f)
#define FIRE_Z   14.0f
#define SHRINE_N 4
#define TOWER_X  (-22.0f)
#define TOWER_Z  (-18.0f)
// Four shrines: the first is the original Breath of the Wild-style pad; the other three spread across the plateau so
// the Anbernic Slate's shrine page has real places to find.
static const float SHRINE_DEF[SHRINE_N][2] =
{
    { 18.0f, -8.0f }, { -34.0f, 28.0f }, { 30.0f, 42.0f }, { -54.0f, -48.0f },
};
static const char *const SHRINE_NAME[SHRINE_N] =
{
    "PLATEAU", "GROVE", "RIDGE", "EAST",
};
static Landmark fire    = { FIRE_X, FIRE_Z, 0 };
static Landmark shrine[SHRINE_N];
// BoTW 02 shrine puzzles (shrine_data.h): three glyphs around each pad, optional element lock, saved progress.
static u8 shrineGlyph[SHRINE_N][SHRINE_GLYPHS];
static u8 swHitGlyph[SHRINE_N][SHRINE_GLYPHS];
static float shrineStamina = 25.0f;     // stamina vessel per cleared shrine (TUNE row)
static int shrineNeed = SHRINE_GLYPHS;  // lit glyphs needed before the pad opens (TUNE row)
// BoTW 02 regions (region_data.h): eight named regions, one token each, spin attack when all tokens are found.
static u8 regionMask, tokenMask;        // discovered regions (slot byte 19), collected tokens (slot byte 25)
static int regionCur = -1;              // current region index, -1 until the first frame
static int spinUnlocked;                // true when all 8 tokens are collected
static int region_at(float x, float z)
{
    int ix = (int)((x + SPAN * 0.5f) / 96.0f);
    if (ix < 0) ix = 0; if (ix > 3) ix = 3;
    int iz = z < 0.0f ? 4 : 0;              // north row 0..3, south row 4..7 (matches REGION_DEF)
    return iz + ix;
}
static int region_count(void) { int n = 0; for (int i = 0; i < REGION_N; i++) if ((regionMask >> i) & 1) n++; return n; }
static int token_count(void) { int n = 0; for (int i = 0; i < REGION_N; i++) if ((tokenMask >> i) & 1) n++; return n; }
static int shrine_glyphs_done(int i)
{
    int n = 0;
    for (int k = 0; k < SHRINE_GLYPHS; k++) if (shrineGlyph[i][k]) n++;
    return n;
}
static int shrine_puzzle_solved(int i)
{
    int n = shrineNeed;
    if (n < 1) n = 1;
    if (n > SHRINE_GLYPHS) n = SHRINE_GLYPHS;
    return shrine_glyphs_done(i) >= n;
}
static Landmark tower   = { TOWER_X, TOWER_Z, 0 };
static float cookT, brewT, coldT;
static int warm;
static char msgBuf[64];
#ifndef START_X
#define START_X 0.0f                     // test hook: -DSTART_X=170 -DSTART_Z=-190 starts in the cold band
#endif
#ifndef START_Z
#define START_Z 18.0f
#endif

static float hp = 100.0f, maxhp = 100.0f, deadT, msgT;
static const char *msg;
static float swT;                       // seconds into the current swing, 0 = no swing
static int swHeavy, swHitChest, swHitHollow, kills;
static int swHit[FOE_ALL];                // a swing hits each target once
static int dur = 30, broken;             // sword swings left (from wearMax at boot), and whether it has broken
static void tune_page(void);
static void tune_input(float dt, u32 kh, u32 kd);
static void level_page(void);
static void level_input(float dt, u32 kh, u32 kd, touchPosition t, int pen);

// ------------------------------------------------------------------ look: preset evaluation and weather clock
static void look_eval(float day, int wx, u16 *sky, u16 *hor, u16 *sun, u16 *cloud, u16 *tint,
                      u8 *fogAmt, u8 *cloudAmt, u8 *rain, u8 *flash)
{
    int t0 = (int)day & 3;
    float fr = day - floorf(day);
    if (fr < 0.0f) fr += 1.0f;
    int k = (int)(fr * 256.0f);
    int t1 = (t0 + 1) & 3;
    const LookPreset *a = &LOOK[t0][wx], *b = &LOOK[t1][wx];
    *sky = blend15(a->sky, b->sky, k);
    *hor = blend15(a->horizon, b->horizon, k);
    *sun = blend15(a->sun, b->sun, k);
    *cloud = blend15(a->cloud, b->cloud, k);
    *tint = blend15(a->tint, b->tint, k);
    *fogAmt = (u8)(a->fogAmt + (((int)b->fogAmt - (int)a->fogAmt) * k) / 256);
    *cloudAmt = (u8)(a->cloudAmt + (((int)b->cloudAmt - (int)a->cloudAmt) * k) / 256);
    *rain = (u8)(((int)a->rain + (int)b->rain) / 2);
    *flash = (u8)(a->flash | b->flash);
}
// Hardware look: the time/weather preset drives the 32-entry toon table (shadow / mid / light bands), the two
// hardware lights, the edge-marking ink colours and the hardware fog colour and density table.
static u16 toon_tab[32];
static void look_set_toon(void)
{
    int ar = lookAmbR, ag = lookAmbG, ab = lookAmbB;
    if (ar < 4) ar = 4; if (ag < 4) ag = 4; if (ab < 4) ab = 4;
    u16 hi = RGB15(ar, ag, ab);
    u16 md = RGB15(ar * 25 / 31, ag * 25 / 31, ab * 25 / 31);
    u16 sh = RGB15(ar * 17 / 31, ag * 17 / 31, ab * 17 / 31);
    for (int i = 0; i < 32; i++) toon_tab[i] = i < 11 ? sh : (i < 22 ? md : hi);
    glSetToonTable(toon_tab);
    glLight(0, RGB15(31 * ar / 31, 29 * ag / 31, 25 * ab / 31), floattov10(-0.35f), floattov10(-0.85f), floattov10(-0.40f));
    glLight(1, RGB15(9 * ar / 31, 11 * ag / 31, 18 * ab / 31), floattov10(0.5f), floattov10(-0.2f), floattov10(0.8f));
    glMaterialf(GL_SPECULAR, RGB15(4, 4, 4));
    glMaterialf(GL_EMISSION, RGB15(1, 1, 2));
    // thin tinted edge marking: dark preset-tinted ink, a warm ink for the player and a violet ink for the boss.
    u16 ink = RGB15(1 + ar * 2 / 31, 1 + ag * 2 / 31, 2 + ab * 2 / 31);
    u16 warm = RGB15(5 + ar / 4, 2 + ag / 6, 1 + ab / 8);
    u16 violet = RGB15(4 + ar / 6, 1 + ag / 8, 6 + ab / 4);
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, ink);
    glSetOutlineColor(1, warm);
    glSetOutlineColor(2, violet);
    // hardware fog: colour comes from the preset lookFog, density table from lookFogEff (0 clear .. 32 storm/haze).
    glFogColor(lookFog & 31, (lookFog >> 5) & 31, (lookFog >> 10) & 31, 31);
    // The DS W-buffer depth is largest at the lens, so fog table index 31 is the nearest polygon and index 0 the
    // horizon. Density is zero for indices above startI (the clear near band) and rises toward the far entries.
    int f = lookFogEff;
    int startI = 2 + f * 14 / 32; if (startI < 2) startI = 2; if (startI > 26) startI = 26;
    for (int i = 0; i < 32; i++)
    {
        int v = i >= startI ? 0 : (startI - i) * 127 / startI; if (v > 127) v = 127;
        glFogDensity(i, v);
    }
}
static void look_apply_now(void)
{
    u16 s0, h0, su0, c0, t0, s1, h1, su1, c1, t1;
    u8 f0, cl0, r0, fl0, f1, cl1, r1, fl1;
    look_eval(lookDay, lookWxPrev, &s0, &h0, &su0, &c0, &t0, &f0, &cl0, &r0, &fl0);
    look_eval(lookDay, lookWx, &s1, &h1, &su1, &c1, &t1, &f1, &cl1, &r1, &fl1);
    int k = (int)(lookWxFade * 256.0f); if (k < 0) k = 0; if (k > 255) k = 255;
    u16 sky = blend15(s0, s1, k), hor = blend15(h0, h1, k), sun = blend15(su0, su1, k);
    u16 cloud = blend15(c0, c1, k), tint = blend15(t0, t1, k);
    int fogAmt = ((int)f0 + (((int)f1 - (int)f0) * k) / 256) * lookFogPct / 100;
    if (fogAmt < 0) fogAmt = 0; if (fogAmt > 32) fogAmt = 32;
    int rain = (int)r0 + (((int)r1 - (int)r0) * k) / 256;
    int cloudAmt = (int)cl0 + (((int)cl1 - (int)cl0) * k) / 256;
    if (lookFlash > 0.0f)
    {
        int fl = (int)(lookFlash * 1250.0f); if (fl < 0) fl = 0; if (fl > 200) fl = 200;
        sky = blend15(sky, RGB15(31, 31, 31), fl);
        hor = blend15(hor, RGB15(31, 31, 31), fl);
        sun = blend15(sun, RGB15(31, 31, 31), fl);
        tint = blend15(tint, RGB15(31, 31, 31), fl);
    }
    lookSky = sky | BIT(15); lookHorizon = hor | BIT(15); lookSun = sun | BIT(15); lookCloud = cloud | BIT(15);
    lookFog = blend15(hor, sky, 48) | BIT(15);
    lookAmbR = tint & 31; lookAmbG = (tint >> 5) & 31; lookAmbB = (tint >> 10) & 31;
    lookFogEff = fogAmt;
    lookCloudAmt = cloudAmt; lookRainAmt = rain; lookFlashOn = fl1;
    float start = 54.0f - fogAmt * 1.0f; if (start < 16.0f) start = 16.0f;
    float end = 108.0f - fogAmt * 1.0f; if (end < start + 24.0f) end = start + 24.0f;
    lookFogStart2 = start * start; lookFogEnd2 = end * end;
    lookFogMaxK = fogAmt * 8; if (lookFogMaxK > 255) lookFogMaxK = 255;
    lookFogScale = (float)lookFogMaxK / (lookFogEnd2 - lookFogStart2);
    look_set_toon();
    if (!look_is_wet()) lookWetWarned = 0;
}
static void look_set_wx(int w, int announce)
{
    if (w < 0) w = 0; if (w > 4) w = 4;
    if (w == lookWx) return;
    lookWxPrev = lookWx; lookWx = w; lookWxFade = 0.0f;
    if (announce)
    {
        if (w == 0) { msg = "THE SKY CLEARS"; msgT = 2.8f; }
        else if (w == 1) { msg = "CLOUDS ROLL IN OVER THE HILLS"; msgT = 2.8f; }
        else if (w == 2) { msg = "RAIN FALLS - WET SLOPES COST MORE STAMINA"; msgT = 3.4f; }
        else if (w == 3) { msg = "A STORM BUILDS - LIGHTNING OVER THE RIDGE"; msgT = 3.4f; }
        else { msg = "WARM MIST SETTLES IN THE HOLLOWS"; msgT = 2.8f; }
    }
}
static void look_mode_changed(void)
{
    if (lookTimeMode >= 1 && lookTimeMode <= 4) lookDay = (float)(lookTimeMode - 1);
    if (lookWxMode >= 1 && lookWxMode <= 5) look_set_wx(lookWxMode - 1, 1);
    else lookWxTimer = 0.0f;
    look_apply_now();
    svDirty = 1;
}
static void look_update(float dt)
{
    lookAnimT += dt;
    if (lookTimeMode == 0)
    {
        lookDay += dt / 60.0f;                         // four minutes for a full dawn-day-sunset-night turn
        if (lookDay >= 4.0f) lookDay -= 4.0f;
    }
    lookWxTimer += dt;
    if (lookWxMode == 0)
    {
        if (lookWxTimer > 45.0f)
        {
            static const u8 cyc[16] = { 0, 1, 2, 0, 3, 1, 4, 2, 0, 1, 2, 3, 0, 4, 1, 0 };
            lookWxTimer = 0.0f;
            look_set_wx(cyc[lookWxCycle & 15], 1);
            lookWxCycle++;
        }
    }
    else
    {
        int want = lookWxMode - 1;
        if (want != lookWx) look_set_wx(want, 1);
    }
    if (lookWxFade < 1.0f) { lookWxFade += dt / 2.0f; if (lookWxFade > 1.0f) lookWxFade = 1.0f; }
    if (lookFlash > 0.0f) { lookFlash -= dt; if (lookFlash < 0.0f) lookFlash = 0.0f; }
    if (lookWx == 3)
    {
        lookFlashT += dt;
        if (lookFlashT > 5.5f) { lookFlashT = 0.0f; lookFlash = 0.16f; }
    }
    else lookFlashT = 0.0f;
    look_apply_now();
}

static float sw_angle(void)
{
    if (swT <= 0.0f) return 0.0f;
    if (swHeavy == 2)                              // spin attack: one full turn around Ash
    {
        float k = swT / spinTime;
        if (k > 1.0f) k = 1.0f;
        return k * 6.2831853f;
    }
    float k = swT / (swHeavy ? heavyTime : lightTime);
    if (k > 1.0f) k = 1.0f;
    k = k * k * (3.0f - 2.0f * k);                 // ease in and out, no per-frame trigonometry table needed
    return -1.3f + 3.2f * k;
}
static void start_swing(int heavy)
{
    if (swT > 0.0f || hp <= 0.0f || blocking || broken) return;
    float cost = heavy == 2 ? 35.0f : (heavy ? 20.0f : 4.0f);
    if (stamina < cost) return;
    stamina -= cost;
    dur -= heavy == 2 ? 2 : (heavy ? 3 : 1);   // the sword wears out; a broken one swings no more
    if (dur <= 0) { dur = 0; broken = 1; }
    // a small aim assist: the swing turns Ash toward the nearest live enemy inside 4 m, so the pad alone can land a hit
    float best = 16.0f; int bi = -1;
    for (int i = 0; i < FOE_ALL; i++)
    {
        if (foe[i].state == FOE_DEAD) continue;
        float dx = foe[i].x - px, dz = foe[i].z - pz, d2 = dx * dx + dz * dz;
        if (d2 < best) { best = d2; bi = i; }
    }
    if (bi >= 0) yaw = atan2f(foe[bi].x - px, -(foe[bi].z - pz));
    else
    {
        int bgl = -1, bgs = -1; float bgld = 9.0f;   // an unlit shrine glyph within 3 m
        for (int s = 0; s < SHRINE_N; s++)
        {
            if (shrine[s].done) continue;
            for (int g = 0; g < SHRINE_GLYPHS; g++)
            {
                if (shrineGlyph[s][g]) continue;
                float gx = shrine[s].x + SHRINE_PUZ[s].g[g].ox - px, gz = shrine[s].z + SHRINE_PUZ[s].g[g].oz - pz;
                float d2 = gx * gx + gz * gz;
                if (d2 < bgld) { bgld = d2; bgs = s; bgl = g; }
            }
        }
        float bd = 9.0f; int br = -1, bdun = 0;   // an unlit rune stone within 3 m
        for (int d = 0; d < DUN_N; d++) for (int i = 0; i < RUNE_N; i++)
        {
            if (runeLit[d][i]) continue;
            float dx = DUN[d].runeX[i] - px, dz = DUN[d].runeZ[i] - pz, d2 = dx * dx + dz * dz;
            if (d2 < bd) { bd = d2; br = i; bdun = d; }
        }
        int bg = -1; float bgd = 16.0f;
        for (int d = 0; d < DUN_N; d++)
        {
            if (guard[d].state == GD_CLEANSED) continue;
            float dx = guard[d].x - px, dz = guard[d].z - pz, d2 = dx * dx + dz * dz;
            if (d2 < bgd) { bgd = d2; bg = d; }
        }
        int bh = -1; float bhd = 16.0f;
        if ((storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD) && hollowState != 4)
        {
            float dx = hollowX - px, dz = hollowZ - pz, d2 = dx * dx + dz * dz;
            if (d2 < bhd) { bhd = d2; bh = 1; }
        }
        if (bh >= 0) yaw = atan2f(hollowX - px, -(hollowZ - pz));
        else if (bgl >= 0) yaw = atan2f(shrine[bgs].x + SHRINE_PUZ[bgs].g[bgl].ox - px,
                                   -(shrine[bgs].z + SHRINE_PUZ[bgs].g[bgl].oz - pz));
        else if (br >= 0) yaw = atan2f(DUN[bdun].runeX[br] - px, -(DUN[bdun].runeZ[br] - pz));
        else if (bg >= 0) yaw = atan2f(guard[bg].x - px, -(guard[bg].z - pz));
        else
        {
            int bc = -1; float bcd = 9.0f;
            for (int c = 0; c < CAMP_N; c++)
            {
                if (!campCleared[c] || campChest[c]) continue;
                float dx = CAMP_DEF[c].x + CAMP_CHEST_X - px, dz = CAMP_DEF[c].z + CAMP_CHEST_Z - pz, d2 = dx * dx + dz * dz;
                if (d2 < bcd) { bcd = d2; bc = c; }
            }
            if (bc >= 0) yaw = atan2f(CAMP_DEF[bc].x + CAMP_CHEST_X - px, -(CAMP_DEF[bc].z + CAMP_CHEST_Z - pz));
            else if (!chest.open)
            {
                float dx = chest.x - px, dz = chest.z - pz;
                if (dx * dx + dz * dz < 9.0f) yaw = atan2f(dx, -dz);
            }
        }
    }
    swHeavy = heavy; swT = 0.0001f; swHitChest = 0; swHitHollow = 0;
    for (int i = 0; i < FOE_ALL; i++) swHit[i] = 0;
    for (int c = 0; c < CAMP_N; c++) swHitCamp[c] = 0;
    for (int d = 0; d < DUN_N; d++)
    {
        swHitG[d] = 0;
        for (int i = 0; i < RUNE_N; i++) swHitRune[d][i] = 0;
    }
    for (int s = 0; s < SHRINE_N; s++) for (int g = 0; g < SHRINE_GLYPHS; g++) swHitGlyph[s][g] = 0;
}
// Elemental chemistry (chem_data.h): a foe carries one element status; a sword hit looks up how the carried
// element (or plain rain wetness) reacts with the sword's element. The reaction table decides damage, radius
// and the status left behind, so new combos are a data edit.
static void foe_kill_check(int i)
{
    Foe *f = &foe[i];
    if (f->hp > 0 || f->state == FOE_DEAD) return;
    f->hp = 0; f->state = FOE_DEAD; f->t = 0.0f; f->guarding = 0;
    f->elem = 0; f->elemT = 0.0f; f->burnAcc = 0.0f;
    kills++; kindKilled[f->kind] = 1; msg = FK[f->kind].falls; msgT = 2.6f;
}
static void chem_status(int i, int elem, float t)
{
    if (elem <= ELEM_NONE) { foe[i].elem = 0; foe[i].elemT = 0.0f; foe[i].burnAcc = 0.0f; return; }
    foe[i].elem = (u8)elem; foe[i].elemT = t;
}
static void chem_apply(int i, int elem)
{
    Foe *f = &foe[i];
    if (f->state == FOE_DEAD || elem <= ELEM_NONE) return;
    int cur = f->elemT > 0.0f ? f->elem : (look_is_wet() ? ELEM_WATER : ELEM_NONE);
    const ChemReact *rx = &CHEM_REACT[cur][elem];
    if (rx->kind == RX_NONE)
    {
        chem_status(i, elem, chemT[elem]);
        static const char *const VERB[6] = { "", "IGNITES", "IS SOAKED", "IS CHILLED", "IS SHOCKED", "IS BLOWN" };
        sprintf(msgBuf, "%s %s", FK[f->kind].name, VERB[elem]); msg = msgBuf; msgT = 1.6f;
        return;
    }
    sprintf(msgBuf, "%s", rx->name); msg = msgBuf; msgT = 2.8f;
    float r = rx->radius > 0 ? (float)rx->radius : 2.5f;
    switch (rx->kind)
    {
    case RX_STEAM:
    case RX_CHAIN:
        f->hp -= rx->dmg;
        for (int j = 0; j < FOE_ALL; j++)
        {
            if (j == i || foe[j].state == FOE_DEAD) continue;
            float ddx = foe[j].x - f->x, ddz = foe[j].z - f->z;
            if (ddx * ddx + ddz * ddz <= r * r) foe[j].hp -= rx->dmg / 2;
        }
        break;
    case RX_SPREAD:
        for (int j = 0; j < FOE_ALL; j++)
        {
            if (foe[j].state == FOE_DEAD) continue;
            float ddx = foe[j].x - f->x, ddz = foe[j].z - f->z;
            if (j == i || ddx * ddx + ddz * ddz <= r * r)
            {
                foe[j].hp -= rx->dmg;
                if (rx->elem > 0) chem_status(j, rx->elem, (float)rx->elemT);
            }
        }
        break;
    case RX_FREEZE:
    case RX_SHATTER:
    case RX_MELT:
    case RX_BLOWOUT:
        f->hp -= rx->dmg;
        if (rx->kind == RX_BLOWOUT && f->hp > 0)
        {
            float bx = f->x - px, bz = f->z - pz, bd = sqrtf(bx * bx + bz * bz);
            if (bd > 0.01f) { f->x += bx / bd * 3.0f; f->z += bz / bd * 3.0f; }
        }
        break;
    }
    if (rx->elem > 0) chem_status(i, rx->elem, (float)rx->elemT); else chem_status(i, 0, 0.0f);
    for (int j = 0; j < FOE_ALL; j++) foe_kill_check(j);
}
static void hit_foe(int i, int heavy)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    float dx = f->x - px, dz = f->z - pz, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.01f) { dx = sinf(yaw); dz = -cosf(yaw); d = 1.0f; }
    int blocked = k->blocks && f->guarding && f->state != FOE_STUN;
    int dmg = (int)(heavy ? heavyDmg : lightDmg);
    if (f->elem == ELEM_ICE && f->elemT > 0.0f) dmg = dmg * 3 / 2;   // frozen foes take extra sword damage
    f->hp -= blocked ? dmg * 25 / 100 : dmg;
    f->hurt = 0.16f;
    hitStop = 0.05f; shakeT = 0.12f; sparkX = f->x; sparkZ = f->z; sparkT = 0.18f;
    if (blocked)
    {
        f->guard -= heavy ? 56.0f : 30.0f;         // a guard wears down, then it breaks and the brute is open
        f->gcd = 0.0f;
        if (f->guard <= 0.0f)
        {
            f->guard = 0.0f; f->guarding = 0; f->broke = 1;
            f->state = FOE_STUN; f->t = 1.3f;
            msg = "GUARD BROKEN - STRIKE NOW"; msgT = 2.4f;
        }
        else { msg = heavy ? "BLOCKED - SWING AGAIN" : "BLOCKED"; msgT = 0.9f; }
    }
    else
    {
        float kb = (heavy ? 1.8f : 0.5f) / k->scale;    // the brute is heavy: it barely moves
        f->x += dx / d * kb; f->z += dz / d * kb;
        if (f->hp > 0) { f->state = FOE_STUN; f->t = heavy ? 0.65f : 0.40f; msg = heavy ? "HEAVY HIT" : "HIT"; msgT = 0.9f; }
        if (swordElem > ELEM_NONE) chem_apply(i, swordElem);
    }
    foe_kill_check(i);
}
static void hurt_ash(float dmg, float kx, float kz, const char *who)
{
    if (hp <= 0.0f) return;
    float dd = sqrtf(kx * kx + kz * kz);
    // the shield is a broad round shield: it covers the front and both shoulders (about 220 degrees) and only the
    // back is open, so one raised shield can hold against three enemies that stand around him. The arms pay stamina.
    if (blocking && dd > 0.01f && (-kx / dd) * sinf(yaw) - (-kz / dd) * cosf(yaw) > -0.35f)
    {
        if (parryT > 0.0f)                          // a fresh Y press turns the block into a perfect guard
        {
            parryT = 0.0f; hurtT = 0.10f;
            stamina += 18.0f; if (stamina > staminaMax) stamina = staminaMax;
            for (int i = 0; i < FOE_ALL; i++)
            {
                if (foe[i].state == FOE_DEAD) continue;
                float fx = foe[i].x - px, fz = foe[i].z - pz;
                if (fx * fx + fz * fz < 4.4f * 4.4f)
                { foe[i].state = FOE_STUN; foe[i].t = 0.9f; foe[i].guarding = 0; foe[i].broke = 1; msgT = 2.2f; }
            }
            for (int d = 0; d < DUN_N; d++)
            {
                GuardState *gs = &guard[d];
                if (gs->state == GD_CLEANSED || gs->state == GD_DORMANT) continue;
                float gx = gs->x - px, gz = gs->z - pz;
                if (gx * gx + gz * gz < 6.0f * 6.0f) { gs->state = GD_STUN; gs->t = 1.0f; }
            }
            msg = "PERFECT GUARD - ATTACKER STUNNED"; msgT = 2.2f;
            return;
        }
        if (stamina > 2.0f)
        {
            stamina -= dmg * 0.6f + 2.5f;             // a block is cheap enough that three enemies cannot drain the shield dry
            if (stamina < 0.0f) stamina = 0.0f;
            hurtT = 0.12f;
            px += kx / dd * 0.10f; pz += kz / dd * 0.10f;
            msg = "SHIELD BLOCKED THE BLOW"; msgT = 1.2f;
            return;
        }
    }
    hp -= dmg; hurtT = 0.40f;
    float d = sqrtf(kx * kx + kz * kz);
    if (d > 0.01f) { px += kx / d * 0.45f; pz += kz / d * 0.45f; }
    if (hp <= 0.0f) { hp = 0.0f; deadT = 2.0f; msg = "ASH IS DOWN"; msgT = 2.5f; }
    else { msg = who; msgT = 1.4f; }
}
static void open_chest(void)
{
    if (chest.open) return;
    chest.open = 1; chest.t = 0.001f;
    maxhp += chestBonus; hp = maxhp;
    msg = "CHEST OPEN: MAX HP +25"; msgT = 3.5f;
}
// A broken sword is replaced at the chest, so the loop never leaves Ash unarmed.
static void take_sword(void)
{
    float dx = chest.x - px, dz = chest.z - pz;
    if (!broken || dx * dx + dz * dz > 3.0f * 3.0f) return;
    dur = (int)wearMax; broken = 0;
    msg = "A FRESH SWORD FROM THE CHEST"; msgT = 2.6f;
}
// A solid rectangle against the player: nearest-point push out, or the smallest side when the centre is inside.
static void collide_rect(float x0, float x1, float z0, float z1)
{
    float r = 0.45f, nx = px, nz = pz;
    if (px < x0) nx = x0; else if (px > x1) nx = x1;
    if (pz < z0) nz = z0; else if (pz > z1) nz = z1;
    float dx = px - nx, dz = pz - nz, d2 = dx * dx + dz * dz;
    if (d2 >= r * r) return;
    if (d2 > 1e-6f) { float d = sqrtf(d2); px = nx + dx / d * r; pz = nz + dz / d * r; return; }
    float l = px - x0, rr = x1 - px, t = pz - z0, b = z1 - pz, m = l;
    int ax = 0;
    if (rr < m) { m = rr; ax = 1; }
    if (t < m) { m = t; ax = 2; }
    if (b < m) { ax = 3; }
    if (ax == 0) px = x0 - r; else if (ax == 1) px = x1 + r; else if (ax == 2) pz = z0 - r; else pz = z1 + r;
}
static void light_rune(int d, int i)
{
    if (runeLit[d][i]) return;
    runeLit[d][i] = 1; svDirty = 1;
    if (i == 0) { msg = "RUNE 1 LIT - THE FIRST GATE OPENS"; msgT = 3.0f; }
    else if (gate_open(d, 1)) { msg = "BOTH RUNES LIT - THE INNER GATE OPENS"; msgT = 3.2f; }
    else { sprintf(msgBuf, "RUNE %d LIT", i + 1); msg = msgBuf; msgT = 2.2f; }
}
// Light one shrine glyph with the sword. A glyph with an element requirement refuses any other sword.
static void light_glyph(int s, int g)
{
    if (shrine[s].done || shrineGlyph[s][g]) return;
    int req = SHRINE_PUZ[s].g[g].req;
    if (req != ELEM_NONE && swordElem != req)
    {
        sprintf(msgBuf, "GLYPH NEEDS %s SWORD", CHEM_NAME[req]); msg = msgBuf; msgT = 2.2f;
        return;
    }
    shrineGlyph[s][g] = 1; svDirty = 1;
    if (shrine_puzzle_solved(s)) { strcpy(msgBuf, "SHRINE PUZZLE SOLVED - STEP ON THE PAD"); msg = msgBuf; msgT = 3.2f; }
    else { sprintf(msgBuf, "SHRINE %d GLYPH %d/%d LIT", s + 1, shrine_glyphs_done(s), shrineNeed); msg = msgBuf; msgT = 2.2f; }
}
static void hit_guardian(int d, int heavy)
{
    GuardState *gs = &guard[d];
    if (gs->state == GD_CLEANSED) return;
    if (gs->state == GD_DORMANT)
    {
        gs->state = GD_CHASE; gs->t = 0.0f;
        sprintf(msgBuf, "THE %s GUARDIAN AWAKENS", DUN[d].gname); msg = msgBuf; msgT = 3.0f;
    }
    int dmg = (int)(heavy ? heavyDmg : lightDmg);
    gs->hp -= dmg; gs->hurt = 0.18f;
    hitStop = 0.06f; shakeT = 0.16f; sparkX = gs->x; sparkZ = gs->z; sparkT = 0.20f;
    if (gs->hp <= 0)
    {
        gs->hp = 0; gs->state = GD_CLEANSED; guardianDone[d] = 1;
        maxhp += 25.0f; hp = maxhp; stamina = staminaMax;
        if (d == 0)
        {
            memoryMask |= (u8)(1 << 5);          // the restored grove wakes the memory of the guardians' fall
            msg = "GUARDIAN RESTORED: HEART +25, A MEMORY";
        }
        else { sprintf(msgBuf, "%s GUARDIAN RESTORED: HEART +25", DUN[d].gname); msg = msgBuf; }
        msgT = 5.0f;
        svDirty = 1;
        return;
    }
    gs->state = GD_STUN; gs->t = heavy ? 0.55f : 0.25f;
    if (heavy) sprintf(msgBuf, "%s GUARDIAN STAGGERED", DUN[d].gname);
    else sprintf(msgBuf, "HIT THE %s GUARDIAN", DUN[d].gname);
    msg = msgBuf; msgT = 1.0f;
}
// Guardian d: wakes when Ash steps into its boss room, walks him down, slams the ground, and answers the sword with
// a stagger. Below half health it is faster and its slam comes sooner. At zero the dungeon is restored.
static void guardian_update(int d, float dt)
{
    GuardState *gs = &guard[d];
    const DunGeo *g = &DUN[d];
    if (gs->hurt > 0.0f) gs->hurt -= dt;
    if (gs->state == GD_CLEANSED) return;
    if (!dun_near(d, px, pz, 2.0f)) return;      // only the dungeon Ash stands in wakes its guardian
    int inBoss = (px > g->x0 + 2.0f && px < g->x1 - 2.0f && pz > g->z0 + 2.0f && pz < g->gateZ[1] - 0.5f);
    if (gs->state == GD_DORMANT)
    {
        if (inBoss && hp > 0.0f)
        {
            gs->state = GD_CHASE; gs->t = 0.0f;
            sprintf(msgBuf, "THE %s GUARDIAN AWAKENS", g->gname); msg = msgBuf; msgT = 3.6f;
        }
        return;
    }
    float dx = px - gs->x, dz = pz - gs->z, dd = sqrtf(dx * dx + dz * dz);
    if (dd < 0.001f) dd = 0.001f;
    int enraged = gs->hp * 2 < (int)guardHpMax[d];
    float spd = enraged ? 3.1f : 2.2f, wind = enraged ? 0.65f : 0.9f;
    gs->yaw = atan2f(dx, -dz);
    switch (gs->state)
    {
    case GD_CHASE:
        if (hp > 0.0f && dd > 2.8f) { gs->x += dx / dd * spd * dt; gs->z += dz / dd * spd * dt; gs->anim += dt * 4.0f; }
        if (hp > 0.0f && dd < (enraged ? 4.2f : 3.6f)) { gs->state = GD_WINDUP; gs->t = wind; }
        break;
    case GD_WINDUP:
        gs->t -= dt;
        if (gs->t <= 0.0f)
        {
            if (hp > 0.0f && dd < 4.6f)
            {
                sprintf(msgBuf, "THE %s GUARDIAN SLAMS YOU", g->gname);
                hurt_ash(guardDmgMax[d], dx, dz, msgBuf);
            }
            else if (hp > 0.0f) { sprintf(msgBuf, "THE %s GUARDIAN SLAMS THE GROUND", g->gname); msg = msgBuf; msgT = 1.8f; }
            gs->state = GD_RECOVER; gs->t = enraged ? 0.75f : 1.1f;
        }
        break;
    case GD_RECOVER:
        gs->t -= dt; if (gs->t <= 0.0f) gs->state = GD_CHASE; break;
    case GD_STUN:
        gs->t -= dt; if (gs->t <= 0.0f) gs->state = GD_CHASE; break;
    }
    if (gs->x < g->x0 + 4.0f) gs->x = g->x0 + 4.0f;
    if (gs->x > g->x1 - 4.0f) gs->x = g->x1 - 4.0f;
    if (gs->z < g->z0 + 4.0f) gs->z = g->z0 + 4.0f;
    if (gs->z > g->gateZ[1] - 2.2f) gs->z = g->gateZ[1] - 2.2f;
}
// The field rules of the plateau. A fire within 3.2 m is warmth: a meal heals and refills stamina (once every 20 s,
// like a cooking pot), and it holds off the cold. The shrine hands out one stamina vessel. The tower trades 40 stamina
// for the map, which is the climb in a game with no climbing gear. Going down keeps every flag: they are progress.
static void landmarks_update(float dt)
{
    if (cookT > 0.0f) cookT -= dt;
    if (brewT > 0.0f) brewT -= dt;
    if (coldShieldT > 0.0f) { coldShieldT -= dt; if (coldShieldT < 0.0f) coldShieldT = 0.0f; }
    // Regions: entering a region shows its name and marks it discovered; each region has one token.
    {
        int r = region_at(px, pz);
        if (r != regionCur)
        {
            regionCur = r;
            int fresh = !((regionMask >> r) & 1);
            if (fresh) { regionMask |= (u8)(1 << r); svDirty = 1; }
            sprintf(msgBuf, "REGION: %s%s", REGION_DEF[r].name, fresh ? " - DISCOVERED" : "");
            msg = msgBuf; msgT = 2.8f;
        }
        for (int i = 0; i < REGION_N; i++)
        {
            if ((tokenMask >> i) & 1) continue;
            float tx = REGION_DEF[i].tx - px, tz = REGION_DEF[i].tz - pz;
            if (tx * tx + tz * tz >= 1.8f * 1.8f) continue;
            tokenMask |= (u8)(1 << i); svDirty = 1;
            int n = token_count();
            if (tokenMask == 0xFF && !spinUnlocked)
            {
                spinUnlocked = 1;
                sprintf(msgBuf, "TOKEN %d/8 - SPIN ATTACK UNLOCKED (HOLD A)", n);
            }
            else sprintf(msgBuf, "REGION TOKEN %d/8: %s", n, REGION_DEF[i].name);
            msg = msgBuf; msgT = 3.4f;
        }
    }
    for (int i = 0; i < ING_N; i++) if (ingState[i] == ING_USED)
    {
        ingT[i] += dt;
        if (ingT[i] >= ingRegrow) { ingState[i] = ING_READY; ingT[i] = 0.0f; svDirty = 1; }
    }
    float fx = fire.x - px, fz = fire.z - pz;
    warm = (fx * fx + fz * fz < 3.2f * 3.2f);
    if (warm && brewT <= 0.0f)
    {
        int r = recipe_ready();
        if (r >= 0)
        {
            const RecipeDef *q = &REC_DEF[r];
            ingState[q->a] = ING_USED; ingState[q->b] = ING_USED; ingT[q->a] = 0.0f; ingT[q->b] = 0.0f;
            dishCount[r]++; brewT = cookTime; svDirty = 1;
            sprintf(msgBuf, "COOKED %s", q->name); msg = msgBuf; msgT = 2.8f;
        }
    }
    if (hp > 0.0f && dish_total() > 0 && hp * 100.0f < maxhp * 35.0f)
    {
        int r = 0; while (r < REC_N && dishCount[r] == 0) r++;
        if (r < REC_N)
        {
            const RecipeDef *q = &REC_DEF[r];
            dishCount[r]--; hp += q->heal; if (hp > maxhp) hp = maxhp;
            stamina += q->stam; if (stamina > staminaMax) stamina = staminaMax;
            if (q->hearts) { maxhp += 10.0f * q->hearts; hp += 10.0f * q->hearts; if (hp > maxhp) hp = maxhp; }
            if (q->cold > coldShieldT) coldShieldT = q->cold;
            svDirty = 1;
            if (q->cold) sprintf(msgBuf, "ATE %s: COLD GUARD %dS", q->name, q->cold);
            else if (q->hearts) sprintf(msgBuf, "ATE %s: HP +%d HEART +%d", q->name, q->heal, q->hearts);
            else sprintf(msgBuf, "ATE %s: HP +%d STAM +%d", q->name, q->heal, q->stam);
            msg = msgBuf; msgT = 3.0f;
        }
    }
    if (warm && cookT <= 0.0f && (hp < maxhp || stamina < staminaMax - 1.0f))
    {
        cookT = 20.0f;
        hp += 25.0f; if (hp > maxhp) hp = maxhp;
        stamina = staminaMax;
        svDirty = 1;
        msg = "THE CAMPFIRE HEALS YOU: STAMINA FULL"; msgT = 2.8f;
    }
    for (int i = 0; i < SHRINE_N; i++)
    {
        float sx = shrine[i].x - px, sz = shrine[i].z - pz;
        if (shrine[i].done || sx * sx + sz * sz >= 2.2f * 2.2f) continue;
        if (!shrine_puzzle_solved(i))
        {
            sprintf(msgBuf, "SHRINE %d SEALED - LIGHT ITS GLYPHS", i + 1); msg = msgBuf; msgT = 2.4f;
            continue;
        }
        shrine[i].done = 1;
        staminaMax += shrineStamina; stamina = staminaMax;   // one stamina vessel per shrine, as BoTW gives orbs
        sprintf(msgBuf, "SHRINE %d CLEARED: STAMINA +%d", i + 1, (int)(shrineStamina + 0.5f));
        msg = msgBuf; msgT = 3.2f;
        svDirty = 1;
    }
    float tx = tower.x - px, tz = tower.z - pz;
    if (!tower.done && tx * tx + tz * tz < 2.6f * 2.6f && stamina > 40.0f)
    {
        tower.done = 1; stamina -= 40.0f;
        for (int i = 0; i < GRID * GRID; i++) explored[i] = 1;   // the tower reveals the whole plateau map
        msg = "TOWER CLIMBED: THE MAP IS REVEALED"; msgT = 3.2f;
        svDirty = 1;
    }
    if (py > 30.0f && !warm && coldShieldT <= 0.0f)       // the cold band, held off by a warm dish or the fire
    {
        coldT += dt;
        if (coldT > 3.0f) { coldT = 0.0f; hurt_ash(4.0f, 0.0f, 0.0f, "THE COLD BITES"); }
    }
    else coldT = 0.0f;
}
// The Hollow King: the main villain. He wakes at the midpoint, waits in the north ring, chases Ash, slams the
// ground and answers the sword. At zero health the ending starts and the plateau becomes peaceful.
static void hit_hollow(int heavy)
{
    if (hollowState == 4 || !(storyFlags & SF_HOLLOW_AWAKE)) return;
    if (hollowState == 0) { hollowState = 1; hollowT = 0.0f; }
    int dmg = (int)(heavy ? heavyDmg : lightDmg);
    if (heavy == 2) dmg = (int)(lightDmg * 1.5f);
    hollowHp -= dmg; hollowHurt = 0.18f; hitStop = 0.06f; shakeT = 0.18f;
    sparkX = hollowX; sparkZ = hollowZ; sparkT = 0.20f;
    if (hollowHp <= 0)
    {
        hollowHp = 0; hollowState = 4;
        storyFlags |= SF_HOLLOW_DEAD | SF_ENDING;
        endingT = 0.01f; endingPage = 0;
        maxhp += 25.0f; hp = maxhp; stamina = staminaMax;
        msg = "THE HOLLOW KING FALLS - THE PLATEAU SINGS AGAIN"; msgT = 5.0f;
        svDirty = 1;
        return;
    }
    sprintf(msgBuf, "%s HIT - %d HP", HOLLOW_NAME, hollowHp); msg = msgBuf; msgT = 1.0f;
}
static void hollow_update(float dt)
{
    if (hollowHurt > 0.0f) hollowHurt -= dt;
    if (hollowState == 4 || !(storyFlags & SF_HOLLOW_AWAKE)) return;
    float dx = px - hollowX, dz = pz - hollowZ, dd = sqrtf(dx * dx + dz * dz);
    if (hollowState == 0)
    {
        if (dd < 14.0f && hp > 0.0f)
        {
            hollowState = 1; hollowT = 0.0f;
            sprintf(msgBuf, "%s RISES", HOLLOW_NAME); msg = msgBuf; msgT = 4.0f;
        }
        return;
    }
    if (dd > 42.0f) { hollowState = 0; return; }
    hollowYaw = atan2f(dx, -dz);
    switch (hollowState)
    {
    case 1:
        if (dd > 3.2f) { hollowX += dx / dd * 2.4f * dt; hollowZ += dz / dd * 2.4f * dt; }
        hollowT += dt;
        if (dd < 4.2f && hollowT > 1.2f) { hollowState = 2; hollowT = 0.8f; }
        break;
    case 2:
        hollowT -= dt;
        if (hollowT <= 0.0f)
        {
            if (dd < 5.0f && hp > 0.0f)
            {
                sprintf(msgBuf, "%s STRIKES", HOLLOW_NAME);
                hurt_ash(hollowDmg, dx, dz, msgBuf);
            }
            else { sprintf(msgBuf, "%s STRIKES THE GROUND", HOLLOW_NAME); msg = msgBuf; msgT = 1.8f; }
            hollowState = 3; hollowT = 1.0f;
        }
        break;
    case 3:
        hollowT -= dt;
        if (hollowT <= 0.0f) { hollowState = 1; hollowT = 0.0f; }
        break;
    }
    // keep him inside the north ring
    float ox = hollowX - HOLLOW_X, oz = hollowZ - HOLLOW_Z, od = sqrtf(ox * ox + oz * oz);
    if (od > 12.0f) { hollowX = HOLLOW_X + ox / od * 12.0f; hollowZ = HOLLOW_Z + oz / od * 12.0f; }
}
// The mission the player is on. Ash's four read the world's own flags, so they cannot drift from it. Stevie's four are
// finds. The panel always shows the next one, so a player never has to guess.
static const char *mission_now(void)
{
    if (hero == 1)
    {
        if (!steDone[0]) return "NEXT: FIND STEVE'S LANTERN";
        if (!steDone[1]) return "NEXT: FIND HIS OLD COAT";
        if (!steDone[2]) return "NEXT: FIND THE LETTER";
        if (!steDone[3]) return "NEXT: TELL STEVE";
        if (!guardianDone[0]) return "NEXT: RESTORE THE FOREST GUARDIAN";
        if (!guardianDone[1]) return "NEXT: RESTORE THE DESERT GUARDIAN";
        if (!guardianDone[2]) return "NEXT: RESTORE THE STORM GUARDIAN";
        if (token_count() < REGION_N) return "NEXT: FIND THE EIGHT REGION TOKENS";
        if (!stevieAllDone) return "NEXT: HELP STEVIE REMEMBER";
        if (!(storyFlags & SF_HOLLOW_DEAD)) return "NEXT: FACE THE HOLLOW KING";
        return "STEVIE: ALL DONE - THE PLATEAU IS AT PEACE";
    }
    if (!slate && ghostStage == 0) return "NEXT: TALK TO OLD MAN STEVE";
    if (!ashDone[0]) return "NEXT: OPEN THE CHEST";
    if (!ashDone[1]) return "NEXT: CLEAR A SHRINE";
    if (!ashDone[2]) return "NEXT: CLIMB THE TOWER";
    if (!ashDone[3]) return "NEXT: PUT DOWN ONE OF EACH FOE";
    if (!guardianDone[0]) return "NEXT: RESTORE THE FOREST GUARDIAN";
    if (!guardianDone[1]) return "NEXT: RESTORE THE DESERT GUARDIAN";
    if (!guardianDone[2]) return "NEXT: RESTORE THE STORM GUARDIAN";
    if (token_count() < REGION_N) return "NEXT: FIND THE EIGHT REGION TOKENS";
    if (!stevieAllDone) return "NEXT: HELP STEVIE REMEMBER";
    if (!(storyFlags & SF_HOLLOW_DEAD)) return "NEXT: FACE THE HOLLOW KING";
    return "ALL DONE - THE PLATEAU IS AT PEACE";
}
// The gold objective beacon and map marker read this: the next thing mission_now asks for.
static int mission_target(float *tx, float *tz, const char **label)
{
    if (hero == 1)
    {
        if (!steDone[0]) { *tx = lantern.x; *tz = lantern.z; *label = "LANTERN"; return 1; }
        if (!steDone[1]) { *tx = coat.x; *tz = coat.z; *label = "COAT"; return 1; }
        if (!steDone[2]) { *tx = letter.x; *tz = letter.z; *label = "LETTER"; return 1; }
        if (!steDone[3]) { *tx = ghostX; *tz = ghostZ; *label = "STEVE"; return 1; }
    }
    else
    {
        if (!slate && ghostStage == 0) { *tx = steveX; *tz = steveZ; dbgGoalX = (int)(steveX + 0.5f); dbgGoalZ = (int)(steveZ + 0.5f); *label = "STEVE"; return 1; }
        if (!chest.open) { *tx = chest.x; *tz = chest.z; dbgGoalX = (int)(chest.x + 0.5f); dbgGoalZ = (int)(chest.z + 0.5f); *label = "CHEST"; return 1; }
        if (!ashDone[1])
        {
            float best = 1e9f; int bi = -1;
            for (int i = 0; i < SHRINE_N; i++) if (!shrine[i].done)
            {
                float dx = shrine[i].x - px, dz = shrine[i].z - pz, d2 = dx * dx + dz * dz;
                if (d2 < best) { best = d2; bi = i; }
            }
            if (bi >= 0) { *tx = shrine[bi].x; *tz = shrine[bi].z; *label = SHRINE_NAME[bi]; return 1; }
        }
        if (!tower.done) { *tx = tower.x; *tz = tower.z; *label = "TOWER"; return 1; }
        if (!ashDone[3])
        {
            for (int k = 0; k < FOE_N; k++) if (!kindKilled[k])
            {
                *tx = foe[k].state == FOE_DEAD ? POST[k][0][0] : foe[k].x;
                *tz = foe[k].state == FOE_DEAD ? POST[k][0][1] : foe[k].z;
                *label = FK[k].name; return 1;
            }
        }
    }
    for (int d = 0; d < DUN_N; d++) if (!guardianDone[d])
    {
        *tx = (DUN[d].x0 + DUN[d].x1) * 0.5f; *tz = DUN[d].z1 + 4.0f; *label = DUN[d].name; return 1;
    }
    if (token_count() < REGION_N)
    {
        for (int i = 0; i < REGION_N; i++) if (!((tokenMask >> i) & 1))
        { *tx = REGION_DEF[i].tx; *tz = REGION_DEF[i].tz; *label = "REGION TOKEN"; return 1; }
    }
    if (!stevieAllDone) { *tx = ghostX; *tz = ghostZ; *label = "STEVIE"; return 1; }
    if (!(storyFlags & SF_HOLLOW_DEAD)) { *tx = HOLLOW_X; *tz = HOLLOW_Z; *label = HOLLOW_NAME; return 1; }
    *tx = spawnX; *tz = spawnZ; *label = "SPAWN"; return 0;
}
// Journey progress out of 100: slate 5, chest 8, four shrines 4 each, tower 8, three foe kinds 3 each, Stevie's
// unlock 8, her four missions 6 each, her last ghost stage 4, each restored guardian 5 (10 for the two) and eight
// memories 1 each. The wild horse asks for the first quarter of this.
static int game_percent(void)
{
    int p = 0;
    if (slate) p += 5;
    if (chest.open) p += 8;
    for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done) p += 4;
    if (tower.done) p += 8;
    for (int i = 0; i < FOE_N; i++) if (kindKilled[i]) p += 3;
    if (stevieUnlocked) p += 8;
    for (int i = 0; i < STE_N; i++) if (steDone[i]) p += 6;
    if (stevieAllDone) p += 4;
    for (int d = 0; d < DUN_N; d++) if (guardianDone[d]) p += 5;
    p += mem_count();
    if (p > 100) p = 100;
    return p;
}
// Mark the sectors around the player as explored: the Anbernic Slate map draws only these.
static void explore_update(void)
{
    int sx = (int)((px + SPAN * 0.5f) / SEC), sz = (int)((pz + SPAN * 0.5f) / SEC);
    if (sx < 0) sx = 0; if (sx >= GRID) sx = GRID - 1;
    if (sz < 0) sz = 0; if (sz >= GRID) sz = GRID - 1;
    int changed = 0;
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++)
    {
        int x = sx + dx, z = sz + dz;
        if (x < 0 || z < 0 || x >= GRID || z >= GRID) continue;
        if (!explored[z * GRID + x]) { explored[z * GRID + x] = 1; changed = 1; }
    }
    if (changed) svDirty = 1;
}
// End a cutscene (last page reached or skipped). The plateau camera returns to the gameplay framing, the opening
// cutscene sets its seen flag, and the intro message starts its own five seconds once play resumes.
static void cut_end(void)
{
    int wasIntro = cutMode == CUT_INTRO;
    cutMode = CUT_NONE; cutPage = 0; cutT = 0.0f;
    camyaw = 0.35f; campitch = 0.42f;
    if (!(storyFlags & SF_INTRO)) { storyFlags |= SF_INTRO; svDirty = 1; }
    if (wasIntro) { msg = "TALK TO OLD MAN STEVE - PRESS A"; msgT = 5.0f; }
}
static void story_update(float dt)
{
    ashDone[0] = chest.open;
    ashDone[1] = 0;
    for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done) ashDone[1] = 1;
    ashDone[2] = tower.done;
    ashDone[3] = kindKilled[0] && kindKilled[1] && kindKilled[2];
    if (!stevieUnlocked && ashDone[0] && ashDone[1] && ashDone[2] && ashDone[3])
    {
        stevieUnlocked = 1; ghostStage = 1; talkLine = 0;
        if (!slate) slate = 1;                        // the slate must never be lost when the living old man leaves
        if (!(storyFlags & SF_MIDPOINT))
        {
            storyFlags |= SF_MIDPOINT | SF_HOLLOW_AWAKE;
            hollowState = 0; hollowHp = (int)(hollowHpMax + 0.5f);
            msg = "THE HOLLOW KING WAKES - THE SKY DARKENS"; msgT = 5.0f;
            cutMode = CUT_MIDPOINT; cutPage = 0; cutT = 0.0f;
        }
        else { msg = "STEVE IS BACK. STEVIE CAN WALK HERE NOW"; msgT = 4.5f; }
        svDirty = 1;
    }
    if (hero == 1)
    {
        float dx = lantern.x - px, dz = lantern.z - pz;
        if (!steDone[0] && dx * dx + dz * dz < 2.2f * 2.2f)
        { lantern.found = 1; steDone[0] = 1; msg = "HIS LANTERN. HE SAT UP HERE TO WATCH"; msgT = 3.4f; svDirty = 1; }
        dx = coat.x - px; dz = coat.z - pz;
        if (!steDone[1] && dx * dx + dz * dz < 2.2f * 2.2f)
        { coat.found = 1; steDone[1] = 1; msg = "HIS COAT. IT STILL SMELLS OF THE FIRE"; msgT = 3.4f; svDirty = 1; }
        dx = letter.x - px; dz = letter.z - pz;
        if (!steDone[2] && dx * dx + dz * dz < 2.2f * 2.2f)
        { letter.found = 1; steDone[2] = 1; msg = "A LETTER: FOR MY GIRL, WHEN SHE IS READY"; msgT = 4.5f; svDirty = 1; }
        dx = ghostX - px; dz = ghostZ - pz;
        if (!steDone[3] && steDone[0] && steDone[1] && steDone[2] && dx * dx + dz * dz < 3.5f * 3.5f)
        {
            steDone[3] = 1; stevieAllDone = 1; ghostStage = 2; talkLine = 0;
            msg = "STEVE HAS ONLY LOVE LEFT TO GIVE"; msgT = 4.5f;
            svDirty = 1;
        }
    }
    for (int i = 0; i < ING_N; i++)
    {
        if (ingState[i] != ING_READY) continue;
        float hx = ING_DEF[i].x - px, hz = ING_DEF[i].z - pz;
        if (hx * hx + hz * hz < 1.7f * 1.7f)
        {
            ingState[i] = ING_BAG; ingT[i] = 0.0f; svDirty = 1;
            sprintf(msgBuf, "PICKED %s", ING_DEF[i].name); msg = msgBuf; msgT = 2.2f;
        }
    }
    for (int i = 0; i < CHEM_N; i++)
    {
        if (swordElem == CHEM_NODE_DEF[i].elem) continue;
        float cx = CHEM_NODE_DEF[i].x - px, cz = CHEM_NODE_DEF[i].z - pz;
        if (cx * cx + cz * cz < 1.6f * 1.6f)
        {
            swordElem = CHEM_NODE_DEF[i].elem; svDirty = 1;
            sprintf(msgBuf, "SWORD CHARGED: %s", CHEM_NAME[swordElem]); msg = msgBuf; msgT = 2.6f;
        }
    }
    for (int i = 0; i < MEM_N; i++)
    {
        if ((memoryMask >> i) & 1) continue;
        float mx = MEM_X[i] - px, mz = MEM_Z[i] - pz;
        if (mx * mx + mz * mz < 1.9f * 1.9f)
        {
            memoryMask |= (u8)(1 << i); svDirty = 1;
            msg = MEM_TEXT[i]; msgT = 5.0f;
        }
    }
    if (!horseTamed && !horseAnnounced && game_percent() >= (int)horsePct)
    {
        horseAnnounced = 1;
        msg = "THE WILD HORSE WILL CARRY YOU NOW"; msgT = 3.4f;
    }
    {
        float gx = ghostX - px, gz = ghostZ - pz, ox = steveX - px, oz = steveZ - pz;
        int ghostNear = ghostStage > 0 && !riding && gx * gx + gz * gz < 3.5f * 3.5f;
        int steveNear = ghostStage == 0 && !riding && ox * ox + oz * oz < 3.5f * 3.5f && hp > 0.0f;
        talkOn = (ghostNear || steveNear) ? 1 : 0;
        talkKind = ghostNear ? 1 : (steveNear ? 2 : 0);
    }
    hollow_update(dt);
}
static const char *foe_state(int i)
{
    const Foe *f = &foe[i];
    if (FK[f->kind].blocks && f->state != FOE_DEAD)
    {
        if (f->broke && f->state == FOE_STUN) return "OPEN";
        if (f->guarding) return "GUARD";
    }
    switch (f->state)
    {
    case FOE_PATROL:  return "PATROL";
    case FOE_ALERT:   return "ALERT";
    case FOE_CHASE:   return "CHASE";
    case FOE_WINDUP:  return "ATTACK";
    case FOE_RECOVER: return "RECOVER";
    case FOE_STUN:    return "STUNNED";
    default:          return "DEAD";
    }
}
// The archer's arrow: a straight shot at 15 m/s with a slight drop, blocked by the shield like any other blow.
static void spawn_arrow(int i)
{
    Foe *f = &foe[i];
    float dx = px - f->x, dz = pz - f->z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.2f) return;
    Arrow *a = &arrow[arrowNext]; arrowNext = (arrowNext + 1) % ARROW_N;
    a->x = f->x + dx / d * 0.5f; a->z = f->z + dz / d * 0.5f; a->y = f->y + 1.15f;
    a->vx = dx / d * 15.0f; a->vz = dz / d * 15.0f; a->t = 1.6f; a->live = 1;
    // aim at Ash's chest, so a still target is hit and a moving one can still be missed
    a->vy = ((py + 0.9f) - a->y) / (d / 15.0f);
}
static void arrow_update(float dt)
{
    for (int i = 0; i < ARROW_N; i++)
    {
        Arrow *a = &arrow[i];
        if (!a->live) continue;
        a->x += a->vx * dt; a->z += a->vz * dt; a->y += a->vy * dt; a->t -= dt;
        float dx = a->x - px, dz = a->z - pz;
        if (dx * dx + dz * dz < 0.36f && fabsf(a->y - (py + 0.9f)) < 0.9f)
        { a->live = 0; hurt_ash((float)FK[FOE_ARCHER].dmg, a->vx, a->vz, FK[FOE_ARCHER].hits); continue; }
        if (a->t <= 0.0f || a->y < ground(a->x, a->z)) a->live = 0;
    }
}
static void foe_update(int i, float dt)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    if (f->camp < CAMP_N && f->state != FOE_DEAD)
    {
        float cdx = CAMP_DEF[f->camp].x - px, cdz = CAMP_DEF[f->camp].z - pz;
        if (cdx * cdx + cdz * cdz > 40.0f * 40.0f) return;   // far camp guards cost nothing
    }
    if (f->hurt > 0.0f) f->hurt -= dt;
    if (f->state == FOE_DEAD)
    {
        if (f->camp < CAMP_N && campCleared[f->camp]) return;     // a cleared camp stays cleared
        f->t += dt;
        if (f->t > 1.0f) f->y -= dt * 1.5f;                       // sinks into the ground, then wakes again
        if (f->t > k->wait)
        {
            foe_post(i, 0, &f->x, &f->z); f->y = ground(f->x, f->z);
            f->hp = k->maxhp; f->state = FOE_PATROL; f->t = 0.0f; f->post = 0; f->lost = 0.0f;
            f->guard = 100.0f; f->guarding = 0; f->broke = 0; f->gcd = 0.0f;
            f->elem = 0; f->elemT = 0.0f; f->burnAcc = 0.0f;
            msg = k->wakes; msgT = 2.0f;
        }
        return;
    }
    f->y = ground(f->x, f->z);
    if (f->elemT > 0.0f)
    {
        f->elemT -= dt;
        if (f->elemT <= 0.0f) { f->elemT = 0.0f; f->elem = 0; f->burnAcc = 0.0f; }
    }
    if (f->elem == ELEM_FIRE && f->elemT > 0.0f)
    {
        f->burnAcc += dt * chemBurnDps;
        while (f->burnAcc >= 1.0f) { f->burnAcc -= 1.0f; f->hp -= 1; }
        if (f->hp <= 0) { foe_kill_check(i); return; }
    }
    if (f->elem == ELEM_ICE && f->elemT > 0.0f) return;   // frozen solid: no move, no attack until it thaws
    float dx = px - f->x, dz = pz - f->z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.001f) d = 0.001f;
    float dot = (dx * sinf(f->yaw) - dz * cosf(f->yaw)) / d;
    // the brute is slow and hard to look away from: a wider cone than the husk, so it still comes for Ash
    int sees = hp > 0.0f && d < k->sight && (d < 4.0f || dot > (k->blocks ? -0.35f : 0.15f));
    if (sees) f->lost = 0.0f; else f->lost += dt;

    switch (f->state)
    {
    case FOE_PATROL:
    {
        float tx, tz; foe_post(i, f->post, &tx, &tz);
        float ax = tx - f->x, az = tz - f->z;
        float ad = sqrtf(ax * ax + az * az);
        if (ad < 0.7f) f->post = (f->post + 1) % FOE_POSTS;
        else
        {
            f->yaw = atan2f(ax, -az);
            float mv = k->patrol * dt;
            f->x += ax / ad * mv; f->z += az / ad * mv;
            f->anim += dt * 5.0f;
        }
        if (sees) { f->state = FOE_ALERT; f->t = 0.35f; msg = k->sees; msgT = 1.8f; }
        break;
    }
    case FOE_ALERT:
        f->yaw = atan2f(dx, -dz);
        f->t -= dt;
        if (f->t <= 0.0f) f->state = FOE_CHASE;
        break;
    case FOE_CHASE:
        f->yaw = atan2f(dx, -dz);
        if (k->ranged)
        {
            // the archer closes only until its stand-off distance, and backs away if Ash gets close
            float mv = k->chase * dt;
            if (d > k->keep + 1.0f) { f->x += dx / d * mv; f->z += dz / d * mv; f->anim += dt * 7.0f; }
            else if (d < k->keep - 2.0f) { f->x -= dx / d * mv; f->z -= dz / d * mv; f->anim += dt * 7.0f; }
            if (d < k->keep + 2.5f) { f->state = FOE_WINDUP; f->t = k->wind; }
            else if (f->lost > 3.0f) f->state = FOE_PATROL;
            break;
        }
        if (d > 2.0f)
        {
            float mv = k->chase * dt;
            f->x += dx / d * mv; f->z += dz / d * mv;
            f->anim += dt * (k->chase > 3.0f ? 9.0f : 6.0f);
        }
        if (d < 2.1f) { f->state = FOE_WINDUP; f->t = k->wind; }
        else if (f->lost > 2.0f) f->state = FOE_PATROL;
        break;
    case FOE_WINDUP:
        f->t -= dt;
        if (f->t <= 0.0f)
        {
            if (hp > 0.0f)
            {
                if (k->ranged) spawn_arrow(i);
                else if (d < k->strike) hurt_ash((float)k->dmg, dx, dz, k->hits);
            }
            f->state = FOE_RECOVER; f->t = k->rec;               // each kind rests for its own time, from the table
        }
        break;
    case FOE_RECOVER:
        f->t -= dt;
        if (f->t <= 0.0f) f->state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    case FOE_STUN:
        f->t -= dt;
        if (f->t <= 0.0f) f->state = sees ? FOE_CHASE : FOE_PATROL;
        break;
    }
    // guard: only the brute. It raises the shield at close range while it faces Ash, and the guard wears down.
    if (k->blocks)
    {
        f->gcd += dt;
        if (f->guard < 100.0f && f->gcd > 1.4f)
        {
            f->guard += dt * 55.0f;
            if (f->guard > 100.0f) f->guard = 100.0f;
        }
        if (f->guard > 25.0f) f->broke = 0;
        f->guarding = (f->guard > 0.0f && d < 3.6f && dot > 0.30f &&
                       (f->state == FOE_CHASE || f->state == FOE_ALERT || f->state == FOE_WINDUP));
    }
    if (f->x < -SPAN * 0.5f + 2) f->x = -SPAN * 0.5f + 2;
    if (f->x >  SPAN * 0.5f - 2) f->x =  SPAN * 0.5f - 2;
    if (f->z < -SPAN * 0.5f + 2) f->z = -SPAN * 0.5f + 2;
    if (f->z >  SPAN * 0.5f - 2) f->z =  SPAN * 0.5f - 2;
}
static void combat_update(float dt)
{
    if (hurtT > 0.0f) hurtT -= dt;
    if (parryT > 0.0f) parryT -= dt;
    if (msgT > 0.0f) msgT -= dt;
    arrow_update(dt);
    if (swT > 0.0f)
    {
        swT += dt;
        float a0 = swHeavy == 2 ? 0.12f : (swHeavy ? 0.20f : 0.07f);
        float a1 = swHeavy == 2 ? 0.42f : (swHeavy ? 0.40f : 0.18f);
        float reach = swHeavy == 2 ? 3.6f : (swHeavy ? heavyReach : lightReach);
        float minDot = swHeavy == 2 ? -1.01f : (swHeavy ? 0.30f : 0.62f);
        if (swT >= a0 && swT <= a1)
        {
            for (int i = 0; i < FOE_ALL; i++)
            {
                if (swHit[i] || foe[i].state == FOE_DEAD) continue;
                float rx = foe[i].x - px, rz = foe[i].z - pz, d = sqrtf(rx * rx + rz * rz);
                if (d >= reach) continue;
                float dot = d > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / d : 1.0f;
                if (dot > minDot) { hit_foe(i, swHeavy == 2 ? 1 : swHeavy); swHit[i] = 1; }
            }
            for (int s = 0; s < SHRINE_N; s++)
            {
                if (shrine[s].done) continue;
                for (int g = 0; g < SHRINE_GLYPHS; g++)
                {
                    if (shrineGlyph[s][g] || swHitGlyph[s][g]) continue;
                    float rx = shrine[s].x + SHRINE_PUZ[s].g[g].ox - px, rz = shrine[s].z + SHRINE_PUZ[s].g[g].oz - pz;
                    float dd = sqrtf(rx * rx + rz * rz);
                    if (dd >= reach + 0.5f) continue;
                    float dot = dd > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / dd : 1.0f;
                    if (dot > (swHeavy == 2 ? -1.01f : (swHeavy ? 0.10f : 0.35f))) { light_glyph(s, g); swHitGlyph[s][g] = 1; }
                }
            }
            for (int d = 0; d < DUN_N; d++) for (int i = 0; i < RUNE_N; i++)
            {
                if (runeLit[d][i] || swHitRune[d][i]) continue;
                float rx = DUN[d].runeX[i] - px, rz = DUN[d].runeZ[i] - pz, dd = sqrtf(rx * rx + rz * rz);
                if (dd >= reach + 0.4f) continue;
                float dot = dd > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / dd : 1.0f;
                if (dot > (swHeavy == 2 ? -1.01f : (swHeavy ? 0.10f : 0.35f))) { light_rune(d, i); swHitRune[d][i] = 1; }
            }
            for (int d = 0; d < DUN_N; d++)
            {
                GuardState *gs = &guard[d];
                if (swHitG[d] || gs->state == GD_CLEANSED) continue;
                float rx = gs->x - px, rz = gs->z - pz, dd = sqrtf(rx * rx + rz * rz);
                if (dd < reach + 2.0f)
                {
                    float dot = dd > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / dd : 1.0f;
                    if (dot > (swHeavy == 2 ? -1.01f : (swHeavy ? 0.10f : 0.35f))) { hit_guardian(d, swHeavy == 2 ? 1 : swHeavy); swHitG[d] = 1; }
                }
            }
            if (!swHitHollow && (storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD) && hollowState != 4)
            {
                float rx = hollowX - px, rz = hollowZ - pz, dd = sqrtf(rx * rx + rz * rz);
                if (dd < reach + 2.2f)
                {
                    float dot = dd > 0.01f ? (rx * sinf(yaw) - rz * cosf(yaw)) / dd : 1.0f;
                    if (dot > (swHeavy == 2 ? -1.01f : (swHeavy ? 0.10f : 0.35f))) { hit_hollow(swHeavy == 2 ? 1 : swHeavy); swHitHollow = 1; }
                }
            }
            if (!swHitChest && !chest.open)
            {
                float rx = chest.x - px, rz = chest.z - pz;
                if (rx * rx + rz * rz < 2.6f * 2.6f) { open_chest(); swHitChest = 1; }
            }
            for (int c = 0; c < CAMP_N; c++)
            {
                if (swHitCamp[c]) continue;
                float rx = CAMP_DEF[c].x + CAMP_CHEST_X - px, rz = CAMP_DEF[c].z + CAMP_CHEST_Z - pz;
                if (rx * rx + rz * rz >= 2.6f * 2.6f) continue;
                if (campCleared[c] && !campChest[c])
                {
                    campChest[c] = 1; maxhp += campReward; hp = maxhp; svDirty = 1;
                    sprintf(msgBuf, "%s CHEST: MAX HP +%d", CAMP_DEF[c].name, (int)(campReward + 0.5f));
                    msg = msgBuf; msgT = 3.2f;
                }
                else if (!campCleared[c]) { strcpy(msgBuf, "CAMP CHEST IS LOCKED - CLEAR THE CAMP"); msg = msgBuf; msgT = 2.0f; }
                swHitCamp[c] = 1;
            }
        }
        if (swT > (swHeavy == 2 ? spinTime : (swHeavy ? heavyTime : lightTime))) swT = 0.0f;
    }
    for (int c = 0; c < CAMP_N; c++) if (!campCleared[c])
    {
        float cdx = CAMP_DEF[c].x - px, cdz = CAMP_DEF[c].z - pz;
        if (cdx * cdx + cdz * cdz < CAMP_WAKE * CAMP_WAKE)
        {
            int woke = 0;
            for (int g = 0; g < CAMP_GUARDS; g++)
            {
                Foe *f = &foe[FOE_N + c * CAMP_GUARDS + g];
                if (f->state == FOE_PATROL) { f->state = FOE_ALERT; f->t = 0.35f; f->lost = 0.0f; woke = 1; }
            }
            if (woke) { sprintf(msgBuf, "%s ALERT - GUARDS WAKE", CAMP_DEF[c].name); msg = msgBuf; msgT = 2.4f; }
        }
    }
    for (int i = 0; i < FOE_ALL; i++) foe_update(i, dt);
    for (int c = 0; c < CAMP_N; c++) if (!campCleared[c])
    {
        int all = 1;
        for (int g = 0; g < CAMP_GUARDS; g++) if (foe[FOE_N + c * CAMP_GUARDS + g].state != FOE_DEAD) all = 0;
        if (all)
        {
            campCleared[c] = 1; svDirty = 1;
            sprintf(msgBuf, "%s CLEARED - OPEN ITS CHEST", CAMP_DEF[c].name); msg = msgBuf; msgT = 3.2f;
        }
    }
    for (int d = 0; d < DUN_N; d++) guardian_update(d, dt);
    if (chest.open && chest.t < 1.0f) { chest.t += dt * 2.0f; if (chest.t > 1.0f) chest.t = 1.0f; }
}

// ------------------------------------------------------------------ mountains: a two-ridge ring that follows the camera
#define MNT 64
static s16 msx[2][MNT + 1], msz[2][MNT + 1], mpeak[2][MNT + 1], msin[MNT + 1], mcos[MNT + 1];
static void mk_mountains(void)
{
    for (int i = 0; i <= MNT; i++)
    {
        float a = i * 6.2831853f / MNT;
        msin[i] = (s16)(sinf(a) * 4096.0f); mcos[i] = (s16)(cosf(a) * 4096.0f);
        // Rolling Appalachian foothills: low front ridge, softer taller ridge behind it.
        mpeak[0][i] = (s16)iv16(2.0f + 1.0f * sinf(a * 2.0f + 0.4f) + 0.6f * sinf(a * 5.0f + 1.7f));
        mpeak[1][i] = (s16)iv16(4.0f + 1.5f * sinf(a * 2.0f + 2.4f) + 1.0f * sinf(a * 4.0f + 0.8f) + 0.5f * sinf(a * 7.0f + 1.1f));
        if (mpeak[0][i] < iv16(0)) mpeak[0][i] = 0;
        for (int r = 0; r < 2; r++)
        {
            float rad = r ? 480.0f : 380.0f;
            msx[r][i] = (s16)floattov16(sinf(a) * rad * SC);
            msz[r][i] = (s16)floattov16(-cosf(a) * rad * SC);
        }
    }
}
static float cam_sx, cam_sz;    // camera world position, for culling to the 20 m far plane
static int near_p(float x, float z, float r) { float dx = x - px, dz = z - pz; return dx * dx + dz * dz <= r * r; }
static int near_box(float x0, float x1, float z0, float z1, float r)
{
    float dx = px < x0 ? x0 - px : (px > x1 ? px - x1 : 0.0f);
    float dz = pz < z0 ? z0 - pz : (pz > z1 ? pz - z1 : 0.0f);
    return dx * dx + dz * dz <= r * r;
}
static void draw_mountains(void)
{
    int cy = (int)(cosf(camyaw) * 4096.0f), sy = (int)(sinf(camyaw) * 4096.0f), og = iv16(py);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1) | POLY_TOON_HIGHLIGHT | POLY_FOG);
    glBegin(GL_QUADS);
    for (int r = 1; r >= 0; r--)
    {
        // Foothill colours: wooded green-gray toes and pale limestone crests, hazed toward the preset horizon.
        u16 footBase = r ? (RGB15(21, 25, 25) | BIT(15)) : (RGB15(19, 23, 17) | BIT(15));
        u16 crestBase = r ? (RGB15(29, 31, 31) | BIT(15)) : (RGB15(28, 28, 27) | BIT(15));
        int haze = 60 + lookFogEff * 2;
        u16 foot = blend15(shade(footBase, 30), lookFog, haze) | BIT(15);
        u16 crest = blend15(shade(crestBase, 30), lookFog, haze - 20) | BIT(15);
        int vtile = r ? iv16(24.0f) : iv16(18.0f);
        for (int i = 0; i < MNT; i++)
        {
            int facing = (mcos[i] * cy + msin[i] * sy) >> 12;      // cos(a - camyaw) * 4096
            if (facing < -1400) continue;                          // behind the camera
            // Two rock tiles per segment, wrapped every four segments (8 tiles = 8192 t16, seamless).
            int u0 = (i & 3) * 2048, u1 = u0 + 2048;
            int v0 = 0, v1a = (mpeak[r][i] + iv16(90.0f)) * 1024 / vtile;
            int v1b = (mpeak[r][i + 1] + iv16(90.0f)) * 1024 / vtile;
            if (v1a > 30000) v1a = 30000;
            if (v1b > 30000) v1b = 30000;
            glTexCoord2t16(u0, v0); glColor(foot);
            glVertex3v16(msx[r][i], iv16(-90) - og, msz[r][i]);
            glTexCoord2t16(u1, v0); glColor(foot);
            glVertex3v16(msx[r][i + 1], iv16(-90) - og, msz[r][i + 1]);
            glTexCoord2t16(u1, v1b); glColor(crest);
            glVertex3v16(msx[r][i + 1], mpeak[r][i + 1] - og, msz[r][i + 1]);
            glTexCoord2t16(u0, v1a); glColor(crest);
            glVertex3v16(msx[r][i], mpeak[r][i] - og, msz[r][i]);
            polyCount++; vertCount += 4;
        }
    }
    glEnd();
}

// ------------------------------------------------------------------ terrain
// Pick the pre-rendered terrain tile for a sector: desert sand, ashen wilds, Starfall stone, high snow,
// dungeon stone, or the default bluegrass pasture.
static int terrain_tex_for(float wx, float wz)
{
    for (int d = 0; d < DUN_N; d++) if (dun_near(d, wx, wz, 4.0f)) return stoneTex;
    if (ground(wx, wz) > 30.0f) return snowTex;
    int r = region_at(wx, wz);
    if (r == 0) return sandTex;
    if (r == 4) return ashTex;
    if (r == 7) return stoneTex;
    return grassTex;
}
// Tint for a textured terrain sector: grass keeps the height ramp, while sand, ash, stone and snow use
// neutral tints so the pre-rendered tile colours show through instead of turning green.
static u16 terrain_tint(int tex, int lvl)
{
    if (tex == sandTex) return RGB15(31, 27, 18) | BIT(15);
    if (tex == ashTex) return RGB15(20, 20, 22) | BIT(15);
    if (tex == stoneTex) return RGB15(26, 26, 24) | BIT(15);
    if (tex == snowTex) return RGB15(30, 31, 31) | BIT(15);
    if (tex == woodTex) return RGB15(26, 20, 14) | BIT(15);
    return gramp[lvl];
}
static void draw_terrain(void)
{
    int py16 = iv16(py);
    int psx = (int)((px + SPAN * 0.5f) / 24.0f), psz = (int)((pz + SPAN * 0.5f) / 24.0f);
    if (psx < 0) psx = 0; if (psx > GRID - 1) psx = GRID - 1;
    if (psz < 0) psz = 0; if (psz > GRID - 1) psz = GRID - 1;
    secCount = 0;
    int csx = (int)((cam_sx + SPAN * 0.5f) / 24.0f), csz = (int)((cam_sz + SPAN * 0.5f) / 24.0f);
    if (csx < 0) csx = 0; if (csx > GRID - 1) csx = GRID - 1;
    if (csz < 0) csz = 0; if (csz > GRID - 1) csz = GRID - 1;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_BACK | POLY_ID(1) | POLY_FOG);
    // The far plane clips at 20 m from the camera: only the 3x3 sectors around the camera can be seen.
    for (int sz = csz - 1; sz <= csz + 1; sz++)
    for (int sx = csx - 1; sx <= csx + 1; sx++)
    {
        if (sx < 0 || sz < 0 || sx >= GRID || sz >= GRID) continue;
        int ddx = sx - psx, ddz = sz - psz;
        int d = (ddx < 0 ? -ddx : ddx) > (ddz < 0 ? -ddz : ddz) ? (ddx < 0 ? -ddx : ddx) : (ddz < 0 ? -ddz : ddz);
        int stride = (d <= 1 && !coarseLod) ? 1 : 2;
        int bx = iv16(sx * 24.0f - SPAN * 0.5f) - iv16(px);
        int bz = iv16(sz * 24.0f - SPAN * 0.5f) - iv16(pz);
        int dcx = sx * 24 + 12 - (int)(px + SPAN * 0.5f), dcz = sz * 24 + 12 - (int)(pz + SPAN * 0.5f);
        float d2 = (float)(dcx * dcx + dcz * dcz);               // metres squared, no square root needed
        secCount++;
        int tex = terrain_tex_for(sx * 24.0f - SPAN * 0.5f + 12.0f, sz * 24.0f - SPAN * 0.5f + 12.0f);
        glBindTexture(0, tex);
        glBegin(GL_QUADS);
        for (int j = 0; j < SECN; j += stride)
        for (int i = 0; i < SECN; i += stride)
        {
            int hx = sx * SECN + i, hz = sz * SECN + j, w = stride * 2;
            s16 h00 = H[hz * HNV + hx], h10 = H[hz * HNV + hx + w];
            s16 h01 = H[(hz + w) * HNV + hx], h11 = H[(hz + w) * HNV + hx + w];
            int slope = (h00 > h11 ? h00 - h11 : h11 - h00) + (h10 > h01 ? h10 - h01 : h01 - h10);
            int avg = (h00 + h10 + h01 + h11) >> 2, lvl = avg >> 9;   // 2 m of height per colour step
            if (lvl < 0) lvl = 0; if (lvl > 24) lvl = 24;
            int f = 31 - (slope > 120 ? 8 : slope * 8 / 120);
            u16 col = look_fog_mix2(shade(terrain_tint(tex, lvl), f), d2);
            glColor(col);
            v16 x0 = bx + i * CSTEP, x1 = bx + (i + w) * CSTEP, z0 = bz + j * CSTEP, z1 = bz + (j + w) * CSTEP;   // 2 m cells
            // One 64 px grass tile every eight 2 m cells (16 m), aligned on the world grid.
            int gu = (sx * SECN + i) & 7, gv = (sz * SECN + j) & 7;
            s16 u0 = (s16)(gu * 128), u1 = (s16)(u0 + w * 128);
            s16 v0 = (s16)(gv * 128), v1 = (s16)(v0 + w * 128);
            glTexCoord2t16(u0, v0); glVertex3v16(x0, h00 - py16, z0);
            glTexCoord2t16(u0, v1); glVertex3v16(x0, h01 - py16, z1);
            glTexCoord2t16(u1, v1); glVertex3v16(x1, h11 - py16, z1);
            glTexCoord2t16(u1, v0); glVertex3v16(x1, h10 - py16, z0);
            polyCount++; vertCount += 4;
        }
        glEnd();
    }
}

// ------------------------------------------------------------------ trees and ruins, pre-built at start
#define MAXT 720
static s16 tx[MAXT], tz[MAXT], ty[MAXT];
static u8 tsc[MAXT]; static unsigned tseed[MAXT]; static int ntree;
typedef struct { float x, z, r; } Pillar;
static const Pillar PILL_DEF[4] = { { -14, 26, 1.2f }, { 16, 20, 1.4f }, { 2, 61, 1.0f }, { -30, 44, 1.6f } };
static Pillar PILL[4];                           // copied from PILL_DEF, then moved on the level page
static unsigned hsh(int a, int b, int c)
{
    unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u + (unsigned)c * 2246822519u;
    h ^= h >> 13; h *= 1274126177u; return h ^ (h >> 16);
}
static void build_trees(void)
{
    ntree = 0;
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++) for (int k = 0; k < 3 && ntree < MAXT; k++)
    {
        unsigned h = hsh(sx, sz, k);
        float x = sx * 24.0f - SPAN * 0.5f + 1.5f + ((h >> 8) & 255) / 255.0f * 21.0f;
        float z = sz * 24.0f - SPAN * 0.5f + 1.5f + ((h >> 16) & 255) / 255.0f * 21.0f;
        if (gslope(x, z) > 0.9f || x * x + z * z < 120.0f) continue;
        { float ax = x - HOLLOW_X, az = z - HOLLOW_Z; if (ax * ax + az * az < 15.0f * 15.0f) continue; }
        int inDun = 0;
        for (int d = 0; d < DUN_N; d++) if (dun_near(d, x, z, 6.0f)) inDun = 1;
        if (inDun) continue;
        tx[ntree] = (s16)iv16(x); tz[ntree] = (s16)iv16(z); ty[ntree] = (s16)iv16(ground(x, z));
        tsc[ntree] = (u8)(((h >> 4) & 3) + 1); tseed[ntree] = h; ntree++;
    }
}
static void draw_trees(void)
{
    int px16 = iv16(px), pz16 = iv16(pz), rng = 24;
    int cx16 = iv16(cam_sx), cz16 = iv16(cam_sz);
    float rx = cosf(camyaw), rz = sinf(camyaw);
    glBindTexture(0, treeTex);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(2) | POLY_FOG);
    glBegin(GL_QUADS);
    for (int i = 0; i < ntree; i++)
    {
        int dx = tx[i] - px16, dz = tz[i] - pz16;
        int ddx = tx[i] - cx16, ddz = tz[i] - cz16;
        if (ddx * ddx + ddz * ddz > (rng * VUNIT) * (rng * VUNIT)) continue;
        float wx = (float)dx / VUNIT, wz = (float)dz / VUNIT, wy = (float)(ty[i] - iv16(py)) / VUNIT;
        float sc = 0.80f + (float)(tsc[i] - 1) * 0.12f;
        float hw = 2.15f * sc, h = 5.4f * sc;
        float x0 = wx - rx * hw, z0 = wz - rz * hw, x1 = wx + rx * hw, z1 = wz + rz * hw;
        float y0 = wy, y1 = wy + h;
        float d2 = (float)(ddx * ddx + ddz * ddz) / (float)(VUNIT * VUNIT);
        u16 col = look_fog_mix2(RGB15(31, 31, 31) | BIT(15), d2);
        glColor(col);
        glTexCoord2t16(0, 0);       glVertex3v16(floattov16(x0 * SC), floattov16(y1 * SC), floattov16(z0 * SC));
        glTexCoord2t16(2048, 0);    glVertex3v16(floattov16(x1 * SC), floattov16(y1 * SC), floattov16(z1 * SC));
        glTexCoord2t16(2048, 2048); glVertex3v16(floattov16(x1 * SC), floattov16(y0 * SC), floattov16(z1 * SC));
        glTexCoord2t16(0, 2048);    glVertex3v16(floattov16(x0 * SC), floattov16(y0 * SC), floattov16(z0 * SC));
        polyCount++; vertCount += 4;
    }
    glEnd();
}

static s16 ring6[6][2];
static void build_ring(void)
{
    for (int a = 0; a < 6; a++)
    { ring6[a][0] = (s16)(cosf(a * 1.0472f) * 4096.0f); ring6[a][1] = (s16)(sinf(a * 1.0472f) * 4096.0f); }
}
// ------------------------------------------------------------------ the husk, its club, the chest and Ash's sword
static void draw_chest(void)
{
    if (!near_p(chest.x, chest.z, 26.0f)) return;
    float cx = chest.x - px, cz = chest.z - pz, cy = ground(chest.x, chest.z) - py;
    u16 wood = RGB15(16, 9, 4) | BIT(15), trim = RGB15(26, 20, 6) | BIT(15);
    qbox_sc(cx, cy, cz, 0.45f, 0.52f, 0.32f, 0.0f, 1.0f, wood);                  // body
    qbox_sc(cx, cy + 0.52f, cz, 0.47f, 0.07f, 0.34f, 0.0f, 1.0f, trim);          // rim
    if (chest.t < 0.05f) qbox_sc(cx, cy + 0.59f, cz, 0.46f, 0.06f, 0.33f, 0.0f, 1.0f, wood);   // closed lid
    else
    {
        float k = chest.t;
        qbox_sc(cx, cy + 0.62f + 0.28f * k, cz + 0.30f, 0.46f, 0.62f * k + 0.05f, 0.05f, 0.0f, 1.0f, wood);  // lid stands up
        qbox_sc(cx, cy + 0.92f, cz, 0.34f, 0.05f, 0.24f, 0.0f, 1.0f, trim);       // light inside
    }
}
static void barquad(float x0, float z0, float x1, float z1, float top, float bot, u16 col)
{
    glColor(col);
    glVertex3v16(floattov16(x0 * SC), floattov16(top * SC), floattov16(z0 * SC));
    glVertex3v16(floattov16(x0 * SC), floattov16(bot * SC), floattov16(z0 * SC));
    glVertex3v16(floattov16(x1 * SC), floattov16(bot * SC), floattov16(z1 * SC));
    glVertex3v16(floattov16(x1 * SC), floattov16(top * SC), floattov16(z1 * SC));
    polyCount++; vertCount += 4;
}
static void draw_foe(int i)
{
    Foe *f = &foe[i]; const FoeKind *k = &FK[f->kind];
    if (f->state == FOE_DEAD && f->t > 3.2f) return;
    if (!near_p(f->x, f->z, 26.0f)) return;
    float sc = k->scale, fx = f->x - px, fz = f->z - pz, fy = f->y - py;
    float s = sinf(f->yaw), c = cosf(f->yaw), bob = sinf(f->anim * 2.0f) * 0.05f * sc;
    int brute = (f->kind == FOE_BRUTE);
    u16 hide = brute ? RGB15(14, 16, 20) | BIT(15) : RGB15(11, 8, 6) | BIT(15);
    u16 rag  = brute ? RGB15(19, 8, 8) | BIT(15)   : RGB15(19, 10, 6) | BIT(15);
    u16 skin = brute ? RGB15(17, 18, 13) | BIT(15) : RGB15(13, 19, 9) | BIT(15);
    u16 eye  = brute ? RGB15(31, 22, 4) | BIT(15)  : RGB15(31, 8, 4) | BIT(15);
    u16 iron = RGB15(20, 21, 24) | BIT(15), wood = RGB15(12, 8, 4) | BIT(15);
    if (f->hurt > 0.0f) { hide = shade(hide, 27); rag = shade(rag, 27); skin = shade(skin, 27); iron = shade(iron, 27); }
    if (f->elemT > 0.0f)
    {
        u16 tint = CHEM_COL[f->elem];
        hide = blend15(hide, tint, 120) | BIT(15); rag = blend15(rag, tint, 120) | BIT(15); skin = blend15(skin, tint, 120) | BIT(15);
    }
    // legs, spaced across the facing direction
    qbox_sc(fx + c * 0.17f * sc, fy, fz - s * 0.17f * sc, 0.11f * sc, 0.55f * sc, 0.12f * sc, s, c, hide);
    qbox_sc(fx - c * 0.17f * sc, fy, fz + s * 0.17f * sc, 0.11f * sc, 0.55f * sc, 0.12f * sc, s, c, hide);
    // body, head, two eyes, two horns
    qbox_sc(fx, fy + 0.48f * sc + bob, fz, 0.30f * sc, 0.72f * sc, 0.24f * sc, s, c, rag);
    qbox_sc(fx + s * 0.06f * sc, fy + 1.28f * sc + bob, fz - c * 0.06f * sc, 0.19f * sc, 0.26f * sc, 0.19f * sc, s, c, skin);
    qbox_sc(fx + c * 0.09f * sc + s * 0.19f * sc, fy + 1.36f * sc + bob, fz - s * 0.09f * sc - c * 0.19f * sc, 0.045f * sc, 0.05f * sc, 0.03f * sc, s, c, eye);
    qbox_sc(fx - c * 0.09f * sc + s * 0.19f * sc, fy + 1.36f * sc + bob, fz + s * 0.09f * sc - c * 0.19f * sc, 0.045f * sc, 0.05f * sc, 0.03f * sc, s, c, eye);
    qbox_sc(fx + c * 0.12f * sc, fy + 1.54f * sc + bob, fz - s * 0.12f * sc, 0.04f * sc, 0.14f * sc, 0.04f * sc, s, c, hide);
    qbox_sc(fx - c * 0.12f * sc, fy + 1.54f * sc + bob, fz + s * 0.12f * sc, 0.04f * sc, 0.14f * sc, 0.04f * sc, s, c, hide);
    if (brute)
    {
        // iron plate on the chest, a plate on each shoulder, and a hammer
        qbox_sc(fx + s * 0.24f * sc, fy + 0.50f * sc + bob, fz - c * 0.24f * sc, 0.30f * sc, 0.60f * sc, 0.04f * sc, s, c, iron);
        qbox_sc(fx + c * 0.30f * sc, fy + 1.10f * sc + bob, fz - s * 0.30f * sc, 0.10f * sc, 0.16f * sc, 0.14f * sc, s, c, iron);
        qbox_sc(fx - c * 0.30f * sc, fy + 1.10f * sc + bob, fz + s * 0.30f * sc, 0.10f * sc, 0.16f * sc, 0.14f * sc, s, c, iron);
        float ha = f->yaw + (f->state == FOE_WINDUP ? -1.2f : (f->state == FOE_RECOVER ? 0.8f : 0.0f));
        float hs = sinf(ha), hc = cosf(ha);
        qbox_sc(fx + hs * 0.68f, fy + 1.0f + bob, fz - hc * 0.68f, 0.06f, 0.06f, 0.28f, hs, -hc, wood);
        qbox_sc(fx + hs * 1.00f, fy + 1.0f + bob, fz - hc * 1.00f, 0.17f, 0.17f, 0.17f, hs, -hc, iron);
        // shield guard: a plate held in front while it blocks
        if (f->guarding)
            qbox_sc(fx + s * 0.56f * sc, fy + 0.30f * sc + bob, fz - c * 0.56f * sc, 0.36f * sc, 0.78f * sc, 0.05f * sc, s, c, iron);
    }
    else if (k->ranged)
    {
        // a bow held out front, drawn back in the wind-up, plus one arrow in the hand
        float bend = (f->state == FOE_WINDUP) ? 0.0f : 0.20f;
        qbox_sc(fx + s * 0.40f * sc, fy + 0.75f * sc + bob, fz - c * 0.40f * sc, 0.035f * sc, 0.62f * sc, 0.035f * sc, s, c, wood);
        qbox_sc(fx + c * 0.14f * sc + s * (0.40f - bend) * sc, fy + 0.98f * sc + bob, fz - s * 0.14f * sc - c * (0.40f - bend) * sc, 0.30f * sc, 0.02f * sc, 0.02f * sc, s, c, wood);
        if (f->state == FOE_WINDUP)
            qbox_sc(fx + s * 0.55f * sc, fy + 1.02f * sc + bob, fz - c * 0.55f * sc, 0.012f * sc, 0.012f * sc, 0.34f * sc, s, c, iron);
    }
    else
    {
        // club: raised in the wind-up, down in the recovery
        float ca = f->yaw + (f->state == FOE_WINDUP ? -1.1f : (f->state == FOE_RECOVER ? 0.7f : 0.0f));
        float cs = sinf(ca), cc = cosf(ca);
        qbox_sc(fx + cs * 0.55f, fy + 0.95f + bob, fz - cc * 0.55f, 0.05f, 0.05f, 0.26f, cs, -cc, wood);
        qbox_sc(fx + cs * 0.85f, fy + 0.95f + bob, fz - cc * 0.85f, 0.10f, 0.10f, 0.14f, cs, -cc, hide);
    }
    // health bar over its head, turned to face the camera; the brute also shows how much guard is left
    if (f->state != FOE_DEAD)
    {
        float bw = 0.62f * sc, ux = cosf(camyaw), uz = sinf(camyaw);
        float top = fy + 1.88f * sc, bot = top - 0.11f;
        float x0 = fx - ux * bw, z0 = fz - uz * bw, x1 = fx + ux * bw, z1 = fz + uz * bw;
        barquad(x0, z0, x1, z1, top, bot, RGB15(3, 3, 4) | BIT(15));
        float kk = (float)f->hp / (float)k->maxhp;
        float ex = x0 + (x1 - x0) * 0.96f * kk, ez = z0 + (z1 - z0) * 0.96f * kk;
        barquad(x0, z0, ex, ez, top - 0.02f, bot + 0.02f, brute ? RGB15(22, 27, 31) | BIT(15)
            : (k->ranged ? RGB15(11, 24, 13) | BIT(15) : RGB15(29, 7, 5) | BIT(15)));
        if (k->blocks && f->guard < 99.5f)
        {
            float gt = bot - 0.03f, gb = gt - 0.06f, g = f->guard / 100.0f;
            barquad(x0, z0, x1, z1, gt, gb, RGB15(3, 3, 4) | BIT(15));
            float gx = x0 + (x1 - x0) * 0.96f * g, gz = z0 + (z1 - z0) * 0.96f * g;
            barquad(x0, z0, gx, gz, gt - 0.01f, gb + 0.01f, RGB15(12, 26, 28) | BIT(15));
        }
    }
}
static void draw_sword(void)
{
    float a = yaw + sw_angle(), s = sinf(a), c = cosf(a);
    float hand = 0.36f, blade = 0.45f, y = 0.95f;
    u16 steel = RGB15(26, 27, 29) | BIT(15), grip = RGB15(10, 6, 4) | BIT(15), gold = RGB15(26, 20, 8) | BIT(15);
    if (swordElem > ELEM_NONE) steel = blend15(steel, CHEM_COL[swordElem], 140) | BIT(15);
    qbox_sc(s * hand, y, -c * hand, 0.05f, 0.05f, 0.05f, s, -c, grip);                              // hand and grip
    qbox_sc(s * (hand + 0.06f), y - 0.01f, -c * (hand + 0.06f), 0.14f, 0.04f, 0.04f, s, -c, gold);  // guard
    qbox_sc(s * (hand + 0.06f + blade), y, -c * (hand + 0.06f + blade), 0.045f, 0.05f, blade, s, -c, steel);
}
static void draw_arrows(void)
{
    for (int i = 0; i < ARROW_N; i++)
    {
        Arrow *a = &arrow[i];
        if (!a->live) continue;
        if (!near_p(a->x, a->z, 26.0f)) continue;
        float ay = atan2f(a->vx, -a->vz), s = sinf(ay), c = cosf(ay);
        qbox_sc(a->x - px, a->y - py, a->z - pz, 0.012f, 0.012f, 0.30f, s, -c, RGB15(24, 20, 12) | BIT(15));
    }
}

static void draw_fire(void)
{
    if (!near_p(fire.x, fire.z, 26.0f)) return;
    float cx = fire.x - px, cz = fire.z - pz, cy = ground(fire.x, fire.z) - py;
    u16 log = RGB15(9, 5, 3) | BIT(15);
    qbox_sc(cx, cy + 0.02f, cz, 0.55f, 0.11f, 0.13f, 0.5f, 0.866f, log);
    qbox_sc(cx, cy + 0.02f, cz, 0.13f, 0.11f, 0.55f, 0.866f, 0.5f, log);
    int fl = (frames >> 1) & 3;
    qbox_sc(cx, cy + 0.12f, cz, 0.18f + fl * 0.02f, 0.34f + fl * 0.07f, 0.18f, 0.0f, 1.0f,
            fl > 1 ? RGB15(31, 20, 4) | BIT(15) : RGB15(31, 28, 12) | BIT(15));
    qbox_sc(cx, cy + 0.10f, cz, 0.30f, 0.10f, 0.30f, 0.0f, 1.0f, RGB15(31, 10, 2) | BIT(15));
}
static void draw_shrine(void)
{
    u16 stone = RGB15(16, 17, 18) | BIT(15), stone2 = RGB15(11, 12, 13) | BIT(15);
    for (int i = 0; i < SHRINE_N; i++)
    {
        float cx = shrine[i].x - px, cz = shrine[i].z - pz;
        if (cx * cx + cz * cz > 30.0f * 30.0f) continue;
        float cy = ground(shrine[i].x, shrine[i].z) - py;
        u16 glow = shrine[i].done ? (RGB15(8, 26, 30) | BIT(15)) : (RGB15(31, 16, 4) | BIT(15));
        qbox_sc(cx, cy, cz, 1.60f, 0.25f, 1.60f, 0.0f, 1.0f, stone2);              // base slab
        qbox_sc(cx, cy + 0.25f, cz, 1.15f, 0.35f, 1.15f, 0.0f, 1.0f, stone);       // the pad to stand on
        qbox_sc(cx, cy + 0.60f, cz, 0.22f, 1.30f, 0.22f, 0.0f, 1.0f, stone);       // pedestal
        qbox_sc(cx, cy + 1.90f, cz, 0.34f, 0.20f, 0.34f, 0.0f, 1.0f, glow);       // orange until cleared, teal after
        for (int g = 0; g < SHRINE_GLYPHS; g++) if (!shrine[i].done)
        {
            // Two crossed quads per glyph keep the draw cheap (a full box set here pushed frames over one VBlank).
            float wx = shrine[i].x + SHRINE_PUZ[i].g[g].ox, wz = shrine[i].z + SHRINE_PUZ[i].g[g].oz;
            float gx = wx - px, gz = wz - pz;
            if (gx * gx + gz * gz > 30.0f * 30.0f) continue;
            float gy = ground(wx, wz) - py;
            int lit = shrineGlyph[i][g], req = SHRINE_PUZ[i].g[g].req;
            u16 gc = lit ? (RGB15(8, 26, 30) | BIT(15)) : (req ? CHEM_COL[req] : (RGB15(31, 16, 4) | BIT(15)));
            float hw = 0.34f, y0 = gy + 0.30f, y1 = gy + 1.25f;
            v16 ax = floattov16((gx - hw) * SC), bx = floattov16((gx + hw) * SC), zz = floattov16(gz * SC);
            v16 x1 = floattov16(gx * SC), za = floattov16((gz - hw) * SC), zb = floattov16((gz + hw) * SC);
            v16 yb = floattov16(y0 * SC), yt = floattov16(y1 * SC);
            glColor(gc);
            glVertex3v16(ax, yb, zz); glVertex3v16(bx, yb, zz); glVertex3v16(bx, yt, zz); glVertex3v16(ax, yt, zz); polyCount++; vertCount += 4;
            glVertex3v16(x1, yb, za); glVertex3v16(x1, yb, zb); glVertex3v16(x1, yt, zb); glVertex3v16(x1, yt, za); polyCount++; vertCount += 4;
            if (lit) qbox_sc(gx, gy, gz, 0.38f, 0.05f, 0.38f, 0.0f, 1.0f, shade(gc, 20));
        }
    }
}
static void draw_tower(void)
{
    if (!near_p(tower.x, tower.z, 26.0f)) return;
    float cx = tower.x - px, cz = tower.z - pz, cy = ground(tower.x, tower.z) - py;
    u16 stone = RGB15(13, 14, 16) | BIT(15), band = RGB15(19, 20, 22) | BIT(15);
    u16 light = tower.done ? (RGB15(31, 22, 6) | BIT(15)) : (RGB15(12, 9, 6) | BIT(15));
    qbox_sc(cx, cy, cz, 1.25f, 0.60f, 1.25f, 0.0f, 1.0f, stone);
    qbox_sc(cx, cy + 0.60f, cz, 0.75f, 12.0f, 0.75f, 0.0f, 1.0f, stone);
    for (int i = 0; i < 4; i++) qbox_sc(cx, cy + 1.60f + i * 2.9f, cz, 0.85f, 0.22f, 0.85f, 0.0f, 1.0f, band);
    qbox_sc(cx, cy + 12.60f, cz, 0.90f, 0.70f, 0.90f, 0.0f, 1.0f, light);
}
// The things Steve left behind. They are only missions for Stevie; for Ash they are just things in the grass.
static void draw_tokens(void)
{
    if (near_p(lantern.x, lantern.z, 26.0f))
    {
        float cx = lantern.x - px, cz = lantern.z - pz, cy = ground(lantern.x, lantern.z) - py;
        qbox_sc(cx, cy, cz, 0.07f, 1.05f, 0.07f, 0.0f, 1.0f, RGB15(9, 7, 5) | BIT(15));
        qbox_sc(cx, cy + 1.05f, cz, 0.16f, 0.24f, 0.16f, 0.0f, 1.0f,
                lantern.found ? (RGB15(12, 12, 10) | BIT(15)) : (RGB15(31, 26, 10) | BIT(15)));
    }
    if (near_p(coat.x, coat.z, 26.0f))
    {
        float cx = coat.x - px, cz = coat.z - pz, cy = ground(coat.x, coat.z) - py;
        qbox_sc(cx, cy + 0.04f, cz, 0.42f, 0.12f, 0.30f, 0.30f, 0.953f,
                coat.found ? (RGB15(12, 9, 7) | BIT(15)) : (RGB15(21, 12, 8) | BIT(15)));
    }
    if (near_p(letter.x, letter.z, 26.0f))
    {
        float cx = letter.x - px, cz = letter.z - pz, cy = ground(letter.x, letter.z) - py;
        qbox_sc(cx, cy + 0.02f, cz, 0.20f, 0.03f, 0.14f, 0.20f, 0.98f,
                letter.found ? (RGB15(14, 13, 11) | BIT(15)) : (RGB15(29, 27, 22) | BIT(15)));
    }
}
// Steve is only half there: drawn in its own polygon batch at low alpha, and it bobs, so it reads as a ghost.
static void draw_steve(void)
{
    float cx = ghostX - px, cz = ghostZ - pz, cy = ground(ghostX, ghostZ) - py;
    float bob = sinf(frames * 0.06f) * 0.10f;
    u16 pale = RGB15(22, 27, 31) | BIT(15), robe = RGB15(16, 21, 26) | BIT(15);
    qbox_sc(cx, cy + 0.02f + bob, cz, 0.30f, 0.22f, 0.20f, 0.0f, 1.0f, robe);          // robe hem
    qbox_sc(cx, cy + 0.62f + bob, cz, 0.26f, 0.90f, 0.18f, 0.0f, 1.0f, robe);          // robe
    qbox_sc(cx - 0.19f, cy + 0.80f + bob, cz, 0.07f, 0.50f, 0.09f, 0.0f, 1.0f, robe);  // arms
    qbox_sc(cx + 0.19f, cy + 0.80f + bob, cz, 0.07f, 0.50f, 0.09f, 0.0f, 1.0f, robe);
    qbox_sc(cx, cy + 1.18f + bob, cz, 0.14f, 0.24f, 0.14f, 0.0f, 1.0f, pale);          // head
    qbox_sc(cx, cy + 1.44f + bob, cz, 0.24f, 0.04f, 0.24f, 0.0f, 1.0f, robe);          // hat brim
    qbox_sc(cx, cy + 1.52f + bob, cz, 0.12f, 0.14f, 0.12f, 0.0f, 1.0f, robe);          // hat
}
// The living Old Man Steve who hands over the Anbernic Slate at the start.
static void draw_old_man(void)
{
    if (ghostStage > 0 || hp <= 0.0f) return;
    if (!near_p(steveX, steveZ, 26.0f)) return;
    draw_person(steveX - px, ground(steveX, steveZ) - py, steveZ - pz, 0.0f, 1.0f, 0.0f, 0, 2);
}
// The wild/ridable horse. Riding draws it at the player origin; otherwise it stands where it was left.
static void draw_horse(void)
{
    float hx = riding ? 0.0f : horseX - px, hz = riding ? 0.0f : horseZ - pz;
    if (!riding && !near_p(horseX, horseZ, 26.0f)) return;
    float hy = riding ? 0.0f : ground(horseX, horseZ) - py;
    float hyaw = riding ? yaw : horseYaw;
    float s = sinf(hyaw), c = cosf(hyaw), fx = s, fz = -c, sx = c, sz = -s;
    u16 coat = horseTamed ? (RGB15(12, 8, 5) | BIT(15)) : (RGB15(17, 11, 6) | BIT(15));
    u16 dark = RGB15(7, 5, 3) | BIT(15), mane = RGB15(5, 4, 3) | BIT(15);
    u16 saddle = RGB15(21, 6, 5) | BIT(15);
    qbox_sc(hx + sx * 0.24f + fx * 0.55f, hy, hz + sz * 0.24f + fz * 0.55f, 0.09f, 0.72f, 0.10f, s, c, dark);
    qbox_sc(hx - sx * 0.24f + fx * 0.55f, hy, hz - sz * 0.24f + fz * 0.55f, 0.09f, 0.72f, 0.10f, s, c, dark);
    qbox_sc(hx + sx * 0.24f - fx * 0.55f, hy, hz + sz * 0.24f - fz * 0.55f, 0.09f, 0.72f, 0.10f, s, c, dark);
    qbox_sc(hx - sx * 0.24f - fx * 0.55f, hy, hz - sz * 0.24f - fz * 0.55f, 0.09f, 0.72f, 0.10f, s, c, dark);
    qbox_sc(hx, hy + 0.80f, hz, 0.34f, 0.62f, 0.95f, s, c, coat);
    qbox_sc(hx + fx * 0.78f, hy + 1.15f, hz + fz * 0.78f, 0.20f, 0.78f, 0.22f, s, c, coat);
    qbox_sc(hx + fx * 1.00f, hy + 1.72f, hz + fz * 1.00f, 0.20f, 0.32f, 0.34f, s, c, coat);
    qbox_sc(hx + fx * 0.95f + sx * 0.12f, hy + 2.02f, hz + fz * 0.95f + sz * 0.12f, 0.04f, 0.10f, 0.04f, s, c, coat);
    qbox_sc(hx + fx * 0.95f - sx * 0.12f, hy + 2.02f, hz + fz * 0.95f - sz * 0.12f, 0.04f, 0.10f, 0.04f, s, c, coat);
    qbox_sc(hx + fx * 0.70f, hy + 1.38f, hz + fz * 0.70f, 0.10f, 0.45f, 0.10f, s, c, mane);
    qbox_sc(hx - fx * 1.02f, hy + 0.72f, hz - fz * 1.02f, 0.07f, 0.55f, 0.07f, s, c, mane);
    if (horseTamed) qbox_sc(hx, hy + 1.34f, hz, 0.36f, 0.10f, 0.45f, s, c, saddle);
}
static void draw_chem_nodes(void)
{
    for (int i = 0; i < CHEM_N; i++)
    {
        float cx = CHEM_NODE_DEF[i].x - px, cz = CHEM_NODE_DEF[i].z - pz;
        if (cx * cx + cz * cz > 30.0f * 30.0f) continue;
        float cy = ground(CHEM_NODE_DEF[i].x, CHEM_NODE_DEF[i].z) - py;
        float bob = 0.12f * sinf(lookAnimT * 2.2f + i);
        u16 col = CHEM_COL[CHEM_NODE_DEF[i].elem];
        int active = (swordElem == CHEM_NODE_DEF[i].elem);
        u16 stone = RGB15(13, 14, 16) | BIT(15);
        qbox_sc(cx, cy, cz, 0.34f, 0.26f, 0.34f, 0.0f, 1.0f, RGB15(9, 10, 12) | BIT(15));            // stone base
        qbox_sc(cx, cy + 0.26f, cz, 0.10f, 0.80f, 0.10f, 0.0f, 1.0f, stone);                        // tall pillar
        qbox_sc(cx, cy + 1.06f + bob, cz, 0.20f, 0.38f, 0.20f, 0.5f, 0.866f, col);                  // floating crystal
        qbox_sc(cx, cy + 1.44f + bob, cz, 0.11f, 0.14f, 0.11f, 0.9f, 0.436f, shade(col, 31));        // bright tip
        if (active) qbox_sc(cx, cy + 1.02f, cz, 0.30f, 0.05f, 0.30f, 0.0f, 1.0f, shade(col, 24));   // ring when charged
    }
}
static void draw_ingredients(void)
{
    for (int i = 0; i < ING_N; i++)
    {
        if (ingState[i] != ING_READY) continue;
        float cx = ING_DEF[i].x - px, cz = ING_DEF[i].z - pz;
        if (cx * cx + cz * cz > 30.0f * 30.0f) continue;
        float cy = ground(ING_DEF[i].x, ING_DEF[i].z) - py;
        u16 col = ING_DEF[i].col;
        qbox_sc(cx, cy, cz, 0.16f, 0.12f, 0.16f, 0.0f, 1.0f, RGB15(4, 19, 6) | BIT(15));
        qbox_sc(cx, cy + 0.10f, cz, 0.04f, 0.20f, 0.04f, 0.5f, 0.866f, RGB15(11, 28, 8) | BIT(15));
        qbox_sc(cx, cy + 0.22f, cz, 0.12f, 0.14f, 0.12f, 0.7f, 0.714f, col);
        qbox_sc(cx + 0.06f, cy + 0.13f, cz, 0.04f, 0.09f, 0.04f, 0.9f, 0.436f, col);
    }
}
// World-space axis-aligned box: corners in metres, drawn relative to the player like every other prop.
static void wbox(float x0, float x1, float z0, float z1, float y0, float y1, u16 col)
{
    float cx = (x0 + x1) * 0.5f - px, cz = (z0 + z1) * 0.5f - pz;
    qbox_sc(cx, y0 - py, cz, (x1 - x0) * 0.5f, y1 - y0, (z1 - z0) * 0.5f, 0.0f, 1.0f, col);
}
// One guardian dungeon: floor slab, walls, entrance arch, two rune gates, three rune stones and its heart light.
// The grove is mossy grey stone; the Sunken Desert is warm sandstone with sand ridges and flanking pyramids.
static void draw_dungeon(int d)
{
    const DunGeo *g = &DUN[d];
    if (!near_box(g->x0, g->x1, g->z0, g->z1, 30.0f)) return;
    float cxw = (g->x0 + g->x1) * 0.5f, y = g->y;
    u16 stone = g->stone, stone2 = g->stone2, trim = g->trim, gateCol = g->gateCol,
        cyan = g->runeOn, runeOff = g->runeOff, heart = g->heart;
    wbox(g->x0, g->x1, g->z0, g->z1, y - 0.06f, y + 0.04f, stone2);                    // floor slab
    for (int i = 0; i < 4; i++)                                                        // room tiles
    {
        float tz = g->z0 + 4.0f + i * 10.5f;
        wbox(cxw - 16.0f, cxw - 12.0f, tz, tz + 0.5f, y + 0.04f, y + 0.06f, stone);
        wbox(cxw + 12.0f, cxw + 16.0f, tz, tz + 0.5f, y + 0.04f, y + 0.06f, stone);
    }
    if (d == 1)
    {
        for (int i = 0; i < 3; i++)                                                   // wind-blown sand ridges
            wbox(g->x0 + 6.0f + i * 9.0f, g->x0 + 11.0f + i * 9.0f, 112.0f + (i & 1) * 5.0f,
                 112.6f + (i & 1) * 5.0f, y + 0.04f, y + 0.10f, trim);
        for (int k = 0; k < 2; k++)                                                   // two pyramids flank the way in
        {
            float pxx = cxw + (k ? 14.0f : -14.0f), pzz = g->z1 + 7.0f;
            wbox(pxx - 3.0f, pxx + 3.0f, pzz - 3.0f, pzz + 3.0f, y - 0.5f, y + 1.0f, stone2);
            wbox(pxx - 2.0f, pxx + 2.0f, pzz - 2.0f, pzz + 2.0f, y + 1.0f, y + 2.6f, stone);
            wbox(pxx - 1.0f, pxx + 1.0f, pzz - 1.0f, pzz + 1.0f, y + 2.6f, y + 4.0f, trim);
            wbox(pxx - 0.3f, pxx + 0.3f, pzz - 0.3f, pzz + 0.3f, y + 4.0f, y + 4.8f, gateCol);
        }
    }
    if (d == 2)
    {
        for (int k = 0; k < 2; k++)                                                   // crystal pylons flank the gate
        {
            float pxx = cxw + (k ? 15.0f : -15.0f), pzz = g->z1 + 6.0f;
            wbox(pxx - 1.1f, pxx + 1.1f, pzz - 1.1f, pzz + 1.1f, y, y + 3.2f, stone);
            wbox(pxx - 0.4f, pxx + 0.4f, pzz - 0.4f, pzz + 0.4f, y + 3.2f, y + 5.2f, gateCol);
        }
        for (int i = 0; i < 3; i++)
            wbox(g->x0 + 7.0f + i * 9.0f, g->x0 + 7.8f + i * 9.0f, -115.0f + i * 4.0f,
                 -114.4f + i * 4.0f, y, y + 2.4f, trim);
    }
    for (int i = 0; i < 5; i++)
    {
        WallR w; dun_wall(d, i, &w);
        wbox(w.x0, w.x1, w.z0, w.z1, y, y + 5.0f, stone);
        wbox(w.x0 - 0.08f, w.x1 + 0.08f, w.z0 - 0.08f, w.z1 + 0.08f, y + 5.0f, y + 5.4f, trim);
        for (int k = 0; k < 3; k++)                                                   // streaks down the face
        {
            float sx = w.x0 + (w.x1 - w.x0) * (0.2f + k * 0.3f);
            float sz = w.z0 + (w.z1 - w.z0) * (0.2f + k * 0.3f);
            wbox(sx, sx + (w.x1 - w.x0 > w.z1 - w.z0 ? 1.2f : (w.x1 - w.x0)),
                 sz, sz + (w.x1 - w.x0 > w.z1 - w.z0 ? (w.z1 - w.z0) : 1.2f),
                 y + 3.4f, y + 4.6f, trim);
        }
    }
    // corner stones and the arch over the entrance gap
    for (int i = 0; i < 4; i++)
    {
        float cxx = (i & 1) ? g->x1 - 1.2f : g->x0 + 1.2f, czz = (i & 2) ? g->z1 - 1.2f : g->z0 + 1.2f;
        wbox(cxx - 1.1f, cxx + 1.1f, czz - 1.1f, czz + 1.1f, y, y + 6.3f, stone);
        wbox(cxx - 1.2f, cxx + 1.2f, czz - 1.2f, czz + 1.2f, y + 6.3f, y +6.7f, trim);
    }
    wbox(cxw - 6.4f, cxw - 4.6f, g->z1 - 1.6f, g->z1 + 0.6f, y, y + 5.8f, stone);
    wbox(cxw + 4.6f, cxw + 6.4f, g->z1 - 1.6f, g->z1 + 0.6f, y, y + 5.8f, stone);
    wbox(cxw - 7.0f, cxw + 7.0f, g->z1 - 1.2f, g->z1 + 0.4f, y + 5.0f, y + 6.2f, stone);
    wbox(cxw - 6.6f, cxw + 6.6f, g->z1 - 1.4f, g->z1 + 0.6f, y + 6.2f, y + 6.6f, trim);
    wbox(cxw - 1.0f, cxw + 1.0f, g->z1 - 1.3f, g->z1 - 0.5f, y + 5.2f, y + 6.0f,
         guardianDone[d] ? cyan : heart);                                             // the dungeon's heart light
    for (int gi = 0; gi < 2; gi++)
    {
        float gz = g->gateZ[gi];
        for (int b = 0; b < 9; b++)
        {
            float bx = cxw - 16.0f + b * 4.0f;
            if (gate_open(d, gi))
                wbox(bx - 0.38f, bx + 0.38f, gz - 0.38f, gz + 0.38f, y, y + 0.38f, shade(cyan, 15));   // retracted
            else
                wbox(bx - 0.38f, bx + 0.38f, gz - 0.38f, gz + 0.38f, y, y + 3.6f, gateCol);    // closed
        }
        if (!gate_open(d, gi)) wbox(g->x0 + 2.0f, g->x1 - 2.0f, gz - 0.22f, gz + 0.22f, y + 3.45f, y + 4.05f, stone);
    }
    for (int i = 0; i < RUNE_N; i++)
    {
        float cx = g->runeX[i] - px, cz = g->runeZ[i] - pz;
        u16 c = runeLit[d][i] ? cyan : runeOff;
        qbox_sc(cx, y - py, cz, 0.55f, 0.45f, 0.55f, 0.0f, 1.0f, stone);
        qbox_sc(cx, y + 0.45f - py, cz, 0.30f, 1.15f, 0.30f, 0.0f, 1.0f, c);
        qbox_sc(cx, y + 1.60f - py, cz, 0.42f, 0.22f, 0.42f, 0.0f, 1.0f, c);
    }
}
// A guardian: a huge stone machine with a burning core; a calm bloom once restored. The Forest Guardian is mossy
// grey stone; the Desert Guardian is sandstone with gold trim and a sun-fire core.
static void draw_guardian(int d)
{
    const GuardState *gs = &guard[d];
    float cx = gs->x - px, cz = gs->z - pz;
    if (!near_p(gs->x, gs->z, 30.0f)) return;
    float cy = DUN[d].y - py;
    u16 bark, moss, stone;
    if (d == 0) { bark = RGB15(11, 9, 6) | BIT(15); moss = RGB15(6, 19, 8) | BIT(15); stone = RGB15(15, 16, 15) | BIT(15); }
    else if (d == 1) { bark = RGB15(21, 15, 8) | BIT(15); moss = RGB15(29, 22, 8) | BIT(15); stone = RGB15(26, 19, 10) | BIT(15); }
    else { bark = RGB15(9, 12, 18) | BIT(15); moss = RGB15(16, 23, 31) | BIT(15); stone = RGB15(19, 23, 30) | BIT(15); }
    u16 core = guardianDone[d] ? (RGB15(8, 26, 30) | BIT(15))
             : (d == 0 ? (RGB15(31, 10, 3) | BIT(15)) : (d == 1 ? (RGB15(31, 14, 3) | BIT(15)) : (RGB15(22, 18, 31) | BIT(15))));
    if (gs->hurt > 0.0f) { bark = shade(bark, 27); moss = shade(moss, 27); stone = shade(stone, 27); }
    if (gs->state == GD_CLEANSED)
    {
        qbox_sc(cx, cy, cz, 1.3f, 0.5f, 1.3f, 0.0f, 1.0f, stone);
        qbox_sc(cx, cy + 0.5f, cz, 0.75f, 1.6f, 0.75f, 0.0f, 1.0f, bark);
        qbox_sc(cx, cy + 2.1f, cz, 1.25f, 0.5f, 1.25f, 0.0f, 1.0f, moss);
        qbox_sc(cx, cy + 2.6f, cz, 0.45f, 0.55f, 0.45f, 0.0f, 1.0f, core);
        return;
    }
    float s = sinf(gs->yaw), c = cosf(gs->yaw), bob = sinf(gs->anim * 2.0f) * 0.08f;
    qbox_sc(cx + c * 0.65f, cy, cz - s * 0.65f, 0.34f, 1.5f, 0.36f, s, c, bark);
    qbox_sc(cx - c * 0.65f, cy, cz + s * 0.65f, 0.34f, 1.5f, 0.36f, s, c, bark);
    qbox_sc(cx, cy + 1.4f + bob, cz, 1.25f, 2.2f, 0.95f, s, c, bark);
    qbox_sc(cx + s * 0.95f, cy + 1.6f + bob, cz - c * 0.95f, 0.42f, 1.5f, 0.9f, s, c, stone);
    qbox_sc(cx + c * 1.25f, cy + 2.9f + bob, cz - s * 1.25f, 0.42f, 0.62f, 0.62f, s, c, stone);
    qbox_sc(cx - c * 1.25f, cy + 2.9f + bob, cz + s * 1.25f, 0.42f, 0.62f, 0.62f, s, c, stone);
    qbox_sc(cx + s * 0.35f, cy + 3.55f + bob, cz - c * 0.35f, 0.62f, 0.75f, 0.62f, s, c, stone);
    qbox_sc(cx + s * 0.65f, cy + 3.75f + bob, cz - c * 0.65f, 0.34f, 0.34f, 0.34f, s, c, core);
    qbox_sc(cx, cy + 3.6f + bob, cz, 1.35f, 0.2f, 1.05f, s, c, moss);
    qbox_sc(cx, cy + 4.3f + bob, cz, 1.0f, 0.28f, 0.9f, s, c, moss);
    if (d == 1 || d == 2) qbox_sc(cx, cy + 4.75f + bob, cz, 0.55f, 0.30f, 0.55f, s, c, core);   // the desert / storm crown
    float arm = (gs->state == GD_WINDUP) ? 1.3f : (gs->state == GD_STUN ? -0.5f : 0.3f);
    for (int k = -1; k <= 1; k += 2)
    {
        float ax = cx + c * 1.25f * k * 1.15f + s * 0.2f, az = cz - s * 1.25f * k * 1.15f - c * 0.2f;
        qbox_sc(ax, cy + (1.4f + arm * 0.6f) + bob, az, 0.32f, 1.2f, 0.32f, s, c, bark);
        qbox_sc(ax + s * 0.3f, cy + (0.8f + arm * 1.4f) + bob, az - c * 0.3f, 0.48f, 0.5f, 0.48f, s, c, stone);
    }
    qbox_sc(cx, cy, cz, 1.45f, 0.28f, 1.2f, s, c, moss);
    {
        float bw = 2.2f, ux = cosf(camyaw), uz = sinf(camyaw);
        float top = cy + 5.6f, bot = top - 0.28f;
        float x0 = cx - ux * bw, z0 = cz - uz * bw, x1 = cx + ux * bw, z1 = cz + uz * bw;
        barquad(x0, z0, x1, z1, top, bot, RGB15(3, 3, 4) | BIT(15));
        float k = (float)gs->hp / (guardHpMax[d] > 1.0f ? guardHpMax[d] : 1.0f);
        if (k < 0.0f) k = 0.0f; if (k > 1.0f) k = 1.0f;
        float ex = x0 + (x1 - x0) * 0.96f * k, ez = z0 + (z1 - z0) * 0.96f * k;
        barquad(x0, z0, ex, ez, top - 0.04f, bot + 0.04f, RGB15(29, 9, 5) | BIT(15));
    }
}
// Stevie's memories: small glowing wisps that bob above the grass until Ash walks up to them.
static void draw_memories(void)
{
    for (int i = 0; i < MEM_N; i++)
    {
        if ((memoryMask >> i) & 1) continue;
        float cx = MEM_X[i] - px, cz = MEM_Z[i] - pz;
        if (cx * cx + cz * cz > 30.0f * 30.0f) continue;
        float cy = ground(MEM_X[i], MEM_Z[i]) - py;
        float bob = sinf(frames * 0.07f + i) * 0.12f;
        u16 glow = RGB15(30, 27, 12) | BIT(15), core = RGB15(9, 27, 30) | BIT(15);
        qbox_sc(cx, cy + 0.35f + bob, cz, 0.14f, 0.30f, 0.14f, 0.0f, 1.0f, core);
        qbox_sc(cx, cy + 0.65f + bob, cz, 0.24f, 0.16f, 0.24f, 0.0f, 1.0f, glow);
        qbox_sc(cx, cy + 0.02f, cz, 0.30f, 0.05f, 0.30f, 0.0f, 1.0f, shade(core, 14));
    }
}
static void draw_beacon(void)
{
    float tx, tz; const char *label;
    if (!mission_target(&tx, &tz, &label)) return;
    float dx = tx - px, dz = tz - pz;
    if (dx * dx + dz * dz > 26.0f * 26.0f) return;
    float gy = ground(tx, tz) - py;
    float pulse = 0.82f + 0.18f * sinf(frames * 0.12f);
    u16 gold = RGB15(31, 26, 8) | BIT(15), base = shade(gold, 14);
    qbox_sc(dx, gy + 0.15f, dz, 0.22f, 10.0f * pulse, 0.22f, 0.0f, 1.0f, gold);
    qbox_sc(dx, gy + 0.15f, dz, 0.60f, 0.22f, 0.60f, 0.0f, 1.0f, base);
    qbox_sc(dx, gy + 10.3f * pulse, dz, 0.46f, 0.18f, 0.46f, 0.0f, 1.0f, gold);
}
static void draw_region_tokens(void)
{
    for (int i = 0; i < REGION_N; i++)
    {
        if ((tokenMask >> i) & 1) continue;
        float wx = REGION_DEF[i].tx, wz = REGION_DEF[i].tz;
        float cx = wx - px, cz = wz - pz;
        if (cx * cx + cz * cz > 26.0f * 26.0f) continue;
        float cy = ground(wx, wz) - py + 0.85f + 0.12f * sinf(frames * 0.08f + i);
        u16 col = RGB15(31, 26, 8) | BIT(15);
        float hw = 0.22f, y0 = cy - 0.28f, y1 = cy + 0.28f;
        v16 ax = floattov16((cx - hw) * SC), bx = floattov16((cx + hw) * SC), zz = floattov16(cz * SC);
        v16 x1 = floattov16(cx * SC), za = floattov16((cz - hw) * SC), zb = floattov16((cz + hw) * SC);
        v16 yb = floattov16(y0 * SC), yt = floattov16(y1 * SC);
        glColor(col);
        glVertex3v16(ax, yb, zz); glVertex3v16(bx, yb, zz); glVertex3v16(bx, yt, zz); glVertex3v16(ax, yt, zz); polyCount++; vertCount += 4;
        glVertex3v16(x1, yb, za); glVertex3v16(x1, yb, zb); glVertex3v16(x1, yt, zb); glVertex3v16(x1, yt, za); polyCount++; vertCount += 4;
    }
}
static void draw_camps(void)
{
    u16 cloth = RGB15(18, 14, 10) | BIT(15), dark = RGB15(10, 8, 6) | BIT(15);
    u16 wood = RGB15(16, 9, 4) | BIT(15), trim = RGB15(26, 20, 6) | BIT(15);
    for (int c = 0; c < CAMP_N; c++)
    {
        float cx = CAMP_DEF[c].x - px, cz = CAMP_DEF[c].z - pz;
        if (cx * cx + cz * cz > 26.0f * 26.0f) continue;
        // tent: one body box and one sloped roof box
        float tx = CAMP_DEF[c].x + CAMP_TENT_X, tz = CAMP_DEF[c].z + CAMP_TENT_Z;
        float ty = ground(tx, tz) - py;
        qbox_sc(tx - px, ty + 0.45f, tz - pz, 0.75f, 0.90f, 1.10f, 0.0f, 1.0f, cloth);
        qbox_sc(tx - px, ty + 1.00f, tz - pz, 0.95f, 0.08f, 1.25f, 0.5f, 0.866f, dark);
        // camp fire: one log box and one flame box
        float fx = CAMP_DEF[c].x + CAMP_FIRE_X, fz = CAMP_DEF[c].z + CAMP_FIRE_Z;
        float fy = ground(fx, fz) - py;
        qbox_sc(fx - px, fy + 0.04f, fz - pz, 0.42f, 0.12f, 0.42f, 0.5f, 0.866f, RGB15(9, 5, 3) | BIT(15));
        int fl = (frames >> 1) & 3;
        qbox_sc(fx - px, fy + 0.14f, fz - pz, 0.18f + fl * 0.02f, 0.32f + fl * 0.06f, 0.18f, 0.0f, 1.0f,
                fl > 1 ? RGB15(31, 20, 4) | BIT(15) : RGB15(31, 28, 12) | BIT(15));
        // reward chest: body and lid (lid stands up once opened)
        float chx = CAMP_DEF[c].x + CAMP_CHEST_X, chz = CAMP_DEF[c].z + CAMP_CHEST_Z;
        float chy = ground(chx, chz) - py;
        qbox_sc(chx - px, chy + 0.24f, chz - pz, 0.42f, 0.48f, 0.30f, 0.0f, 1.0f, wood);
        if (!campChest[c]) qbox_sc(chx - px, chy + 0.52f, chz - pz, 0.44f, 0.08f, 0.32f, 0.0f, 1.0f, trim);
        else qbox_sc(chx - px, chy + 0.72f, chz + 0.20f - pz, 0.42f, 0.42f, 0.06f, 0.0f, 1.0f, trim);
    }
}
static void draw_ruins_and_player(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3) | POLY_TOON_HIGHLIGHT | POLY_FOG);
    glBegin(GL_TRIANGLES);
    glColor(RGB15(16, 16, 14) | BIT(15));
    for (int i = 0; i < 4; i++)
    {
        if (!near_p(PILL[i].x, PILL[i].z, 26.0f)) continue;
        const Pillar *p = &PILL[i]; float gy = ground(p->x, p->z);
        int bx = iv16(p->x - px), bz = iv16(p->z - pz), rr = (int)(p->r * VUNIT);
        for (int a = 0; a < 6; a++)
        {
            int b = (a + 1) % 6;
            int x0 = bx + (int)((long)ring6[a][0] * rr / 4096), z0 = bz + (int)((long)ring6[a][1] * rr / 4096);
            int x1 = bx + (int)((long)ring6[b][0] * rr / 4096), z1 = bz + (int)((long)ring6[b][1] * rr / 4096);
            glVertex3v16(x0, iv16(gy + 7.0f) - iv16(py), z0);
            glVertex3v16(x0, iv16(gy) - iv16(py), z0);
            glVertex3v16(x1, iv16(gy) - iv16(py), z1);
            polyCount++; vertCount += 3;
            glVertex3v16(x0, iv16(gy + 7.0f) - iv16(py), z0);
            glVertex3v16(x1, iv16(gy) - iv16(py), z1);
            glVertex3v16(x1, iv16(gy + 7.0f) - iv16(py), z1);
            polyCount++; vertCount += 3;
        }
    }
    glEnd();
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; i++)
    {
        if (!near_p(PILL[i].x, PILL[i].z, 26.0f)) continue;
        qbox_sc(PILL[i].x - px, ground(PILL[i].x, PILL[i].z) + 6.9f - py, PILL[i].z - pz, PILL[i].r * 1.2f, 0.35f, PILL[i].r * 1.2f, 0.2955f, 0.9553f, RGB15(14, 15, 16) | BIT(15));
    }
    draw_beacon();
    draw_chest();
    draw_camps();
    draw_tokens();
    draw_region_tokens();
    draw_ingredients();
    draw_chem_nodes();
    draw_memories();
    for (int d = 0; d < DUN_N; d++) { draw_dungeon(d); draw_guardian(d); }
    draw_fire();
    draw_shrine();
    draw_tower();
    draw_horse();
    for (int i = 0; i < FOE_ALL; i++) draw_foe(i);
    draw_arrows();
    if (!riding) draw_sword();
    glEnd();
    draw_old_man();
    if (riding) draw_person(0.0f, 0.95f, 0.0f, yaw, 1.0f, anim, 0, hero_kind());
    else draw_person(0.0f, 0.0f, 0.0f, yaw, 1.0f, anim, gliding, hero_kind());
    if (ghostStage > 0)
    {
        glPolyFmt(POLY_ALPHA(13) | POLY_CULL_NONE | POLY_ID(6));
        glBegin(GL_QUADS);
        draw_steve();
        glEnd();
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
}

// ------------------------------------------------------------------ touch screen
static u16 botb[256 * 192], *botv, *fbp;
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fbp[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px2(i, j, c); }
static void text(int x, int y, const char *s, u16 c)
{
    for (; *s; s++, x += 6)
    {
        int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch <= 32 || ch > 127) continue;
        const u8 *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++)
            if (g[j * 8 + i]) { int X = x + i, Y = y + j; if ((unsigned)X < 256 && (unsigned)Y < 192) fbp[Y * 256 + X] = c; }
    }
}
static void text_c(int y, const char *s, u16 c) { int x = (256 - (int)strlen(s) * 6) / 2; if (x < 0) x = 0; text(x, y, s, c); }
static void frame_rect(int x, int y, int w, int h, u16 c)
{
    rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c);
    rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c);
}
// Pixel face art from face_data.h: draw each run of one palette colour as one solid rect.
static void draw_face(int who, int x, int y, int sc)
{
    if (who < 0 || who >= FACE_N) return;
    const FaceDef *f = &FACE_DEF[who];
    rect(x, y, FACE_W * sc, FACE_H * sc, RGB15(4, 6, 9) | BIT(15));
    for (int r = 0; r < FACE_H; r++)
    {
        const char *row = f->rows[r];
        for (int c = 0; c < FACE_W; )
        {
            char ch = row[c];
            if (ch < '0' || ch > '7') { c++; continue; }
            int c2 = c + 1;
            while (c2 < FACE_W && row[c2] == ch) c2++;
            rect(x + c * sc, y + r * sc, (c2 - c) * sc, sc, f->pal[ch - '0']);
            c = c2;
        }
    }
}
static void text_wrap(int x, int y, const char *s, u16 c, int maxc)
{
    char line[64]; int ln = 0; const char *p = s;
    while (*p)
    {
        while (*p == ' ') p++;
        const char *w = p; while (*p && *p != ' ') p++;
        int wl = (int)(p - w);
        if (ln > 0 && ln + 1 + wl > maxc) { line[ln] = 0; text(x, y, line, c); y += 10; ln = 0; }
        if (ln > 0) line[ln++] = ' ';
        for (int i = 0; i < wl && ln < 62; i++) line[ln++] = w[i];
    }
    if (ln > 0) { line[ln] = 0; text(x, y, line, c); }
}
static int explored_pct(void)
{
    int n = 0;
    for (int i = 0; i < GRID * GRID; i++) if (explored[i]) n++;
    return n * 100 / (GRID * GRID);
}
#define TAB_N 7
static const int TAB_X[TAB_N] = { 3, 34, 65, 102, 143, 178, 214 };
static const int TAB_W[TAB_N] = { 28, 28, 34, 38, 32, 34, 38 };
static const char *const TAB_NAME[TAB_N] = { "INV", "MAP", "SHRN", "LEVEL", "TUNE", "STORY", "COOK" };
// Pre-rendered bottom-screen background (WP-7.137): dark navy/purple panel with a gold frame.
static void draw_ui_bg(void)
{
    fbp = botb;
    for (int i = 0; i < 256 * 192; i++)
        botb[i] = (u16)(ui_bg_bin[i * 2] | (ui_bg_bin[i * 2 + 1] << 8));
}
// Pre-rendered 16x16 icon (WP-7.137), drawn at 12x12 or 16x16 with transparent texels skipped and
// each row run of one colour drawn as one rect.
static void draw_icon(int idx, int x, int y, int size)
{
    if (idx < 0 || idx >= 16) return;
    const u8 *p = icons_bin + idx * 16 * 16 * 2;
    for (int j = 0; j < size; j++)
    {
        int sy = (j * 16) / size;
        int i = 0;
        while (i < size)
        {
            int sx = (i * 16) / size;
            u16 v = (u16)(p[(sy * 16 + sx) * 2] | (p[(sy * 16 + sx) * 2 + 1] << 8));
            if (!(v & 0x8000)) { i++; continue; }
            int k = i + 1;
            while (k < size)
            {
                int sx2 = (k * 16) / size;
                u16 v2 = (u16)(p[(sy * 16 + sx2) * 2] | (p[(sy * 16 + sx2) * 2 + 1] << 8));
                if (!(v2 & 0x8000) || v2 != v) break;
                k++;
            }
            rect(x + i, y + j, k - i, 1, v);
            i = k;
        }
    }
}
static void tab_bar(int active)
{
    char b[32];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              line = RGB15(7, 9, 8) | BIT(15);
    draw_ui_bg();
    rect(0, 0, 256, 26, bg);
    text(4, 2, "LEGEND OF STEVIE", gold);
    if (activeSlot >= 0) sprintf(b, "SLOT %d  %d%%", activeSlot + 1, game_percent());
    else sprintf(b, "%d%%", game_percent());
    text(252 - (int)strlen(b) * 6, 2, b, wh);
    rect(0, 11, 256, 1, line);
    for (int i = 0; i < TAB_N; i++)
    {
        int locked = (i == PG_MAP || i == PG_SHRINES) && !slate;
        int sel = (i == active);
        u16 col = locked ? RGB15(8, 9, 10) | BIT(15) : (sel ? gold : wh);
        rect(TAB_X[i], 13, TAB_W[i], 11, sel ? RGB15(15, 15, 8) | BIT(15) : RGB15(5, 7, 6) | BIT(15));
        if (sel) frame_rect(TAB_X[i], 13, TAB_W[i], 11, gold);
        text(TAB_X[i] + 3, 15, TAB_NAME[i], col);
    }
}
static void draw_title(void)
{
    const u16 gold = RGB15(28, 22, 8) | BIT(15), gr = RGB15(18, 20, 24) | BIT(15);
    fbp = botb;
    for (int i = 0; i < 256 * 192; i++)
        botb[i] = (u16)(title_bin[i * 2] | (title_bin[i * 2 + 1] << 8));   // pre-rendered plateau title art (WP-7.137)
    draw_face(FACE_ASH, 18, 120, 2); frame_rect(17, 119, FACE_W * 2 + 2, FACE_H * 2 + 2, gold);
    draw_face(FACE_STEVIE, 206, 120, 2); frame_rect(205, 119, FACE_W * 2 + 2, FACE_H * 2 + 2, gold);
    text_c(160, "LEGEND OF STEVIE", gold);
    text_c(172, "AWAKENING PLATEAU", RGB15(28, 28, 30) | BIT(15));
    text_c(184, "A / START / TAP TO BEGIN", gr);
}
static void draw_slots(void)
{
    char b[64];
    const u16 bg = RGB15(2, 3, 6) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              wh = RGB15(28, 28, 30) | BIT(15), gr = RGB15(16, 17, 19) | BIT(15),
              grn = RGB15(12, 26, 12) | BIT(15);
    fbp = botb; rect(0, 0, 256, 192, bg);
    text_c(14, "NOTAREAL GAME STUDIO", gr);
    text_c(46, "LEGEND OF STEVIE", gold);
    text_c(62, "AWAKENING PLATEAU", wh);
    text_c(84, "SELECT A SAVE SLOT", wh);
    for (int i = 0; i < 3; i++)
    {
        int y = 102 + i * 27, sel = (i == menuSlot);
        rect(16, y, 224, 24, sel ? RGB15(12, 13, 9) | BIT(15) : RGB15(5, 7, 6) | BIT(15));
        frame_rect(16, y, 224, 24, sel ? gold : gr);
        int who = (slotInfo[i].valid && slotInfo[i].hero) ? FACE_STEVIE : FACE_ASH;
        draw_face(who, 22, y + 4, 1);
        frame_rect(21, y + 3, FACE_W + 2, FACE_H + 2, sel ? gold : gr);
        if (!slotInfo[i].valid)
        {
            sprintf(b, "SLOT %d   NEW GAME", i + 1);
            text(44, y + 3, b, sel ? gold : wh);
            text(44, y + 13, "EMPTY SLOT", gr);
        }
        else
        {
            sprintf(b, "SLOT %d   %s   %d%%", i + 1, slotInfo[i].hero ? "STEVIE" : "ASH", slotInfo[i].pct);
            text(44, y + 3, b, sel ? gold : wh);
            sprintf(b, "SHRINES %d/%d  MEM %d/%d  %s", slotInfo[i].shrines, SHRINE_N, slotInfo[i].memories, MEM_N,
                    slotInfo[i].ending ? "PEACE" : (slotInfo[i].horse ? "HORSE" : (slotInfo[i].slate ? "SLATE" : "NO SLATE")));
            text(44, y + 13, b, grn);
        }
    }
    if (menuMsg && menuMsgT > 0.0f) text_c(182, menuMsg, gold);
    else if (slotInfo[menuSlot].valid) text_c(182, "A LOAD  X ERASE  UP/DOWN PICK", gr);
    else text_c(182, "A START NEW GAME  UP/DOWN PICK", gr);
}
static void draw_item_row(int y, const char *label, const char *val, u16 labelCol, u16 valCol, int iconIdx)
{
    draw_icon(iconIdx, 8, y, 12);
    text(22, y, label, labelCol);
    int w = (int)strlen(val) * 6; text(154 - w, y, val, valCol);
}
static void inv_page(void)
{
    char b[64];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              grn = RGB15(12, 26, 12) | BIT(15), red = RGB15(28, 8, 8) | BIT(15),
              cyan = RGB15(8, 26, 30) | BIT(15), brown = RGB15(18, 11, 6) | BIT(15);
    tab_bar(PG_INV);
    frame_rect(4, 29, 160, 139, gr);
    text(8, 33, "INVENTORY", gold);
    sprintf(b, "%d/%d", dur, (int)wearMax); draw_item_row(44, "SWORD", b, wh, broken ? red : wh, 0);
    draw_item_row(57, "SHIELD", parryT > 0.0f ? "PARRY" : (blocking ? "UP" : "READY"), wh, parryT > 0.0f ? gold : wh, 1);
    draw_item_row(70, "PARAGLIDER", "READY", wh, wh, 2);
    draw_item_row(83, "ANBERNIC SLATE", slate ? "OWNED" : "NOT YET", slate ? gold : gr, slate ? grn : gr, 3);
    {
        int pct = game_percent(), need = (int)horsePct;
        const char *hs = horseTamed ? "TAMED" : (pct >= need ? "READY" : "LOCKED");
        draw_item_row(96, "HORSE", hs, wh, horseTamed ? grn : (pct >= need ? gold : gr), 4);
    }
    sprintf(b, "x%d", ing_bag_count()); draw_item_row(109, "INGREDIENTS", b, wh, wh, 5);
    sprintf(b, "x%d", dish_total()); draw_item_row(122, "DISHES", b, wh, wh, 11);
    {
        int shr = 0; for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done) shr++;
        sprintf(b, "%d/%d", shr, SHRINE_N); draw_item_row(135, "VESSELS", b, wh, shr ? cyan : gr, 6);
    }
    if (!stevieUnlocked) strcpy(b, "LOCKED");
    else sprintf(b, "%d/3", lantern.found + coat.found + letter.found);
    draw_item_row(148, "TOKENS", b, wh, stevieUnlocked ? gold : gr, 9);
    if (warm)
    {
        int r = recipe_ready();
        if (r >= 0) { sprintf(b, "CAMPFIRE: %s", REC_DEF[r].name); text(10, 158, b, gold); }
        else text(10, 158, "CAMPFIRE NEEDS A RECIPE PAIR", gold);
    }
    else text(10, 158, "DISHES AUTO-EAT AT LOW HP", gr);
    frame_rect(170, 29, 82, 139, gr);
    text(174, 33, hero ? "STEVIE" : "ASH", hero ? (RGB15(28, 10, 8) | BIT(15)) : wh);
    sprintf(b, "HP %d/%d", (int)(hp + 0.5f), (int)(maxhp + 0.5f)); text(174, 46, b, wh);
    rect(174, 56, 74, 6, RGB15(4, 4, 6) | BIT(15));
    rect(174, 56, (int)(74 * hp / maxhp), 6, hp > maxhp * 0.3f ? grn : red);
    sprintf(b, "STAM %d", (int)(stamina + 0.5f)); text(174, 68, b, wh);
    rect(174, 78, 74, 6, RGB15(4, 4, 6) | BIT(15));
    rect(174, 78, (int)(74 * stamina / staminaMax), 6, stamina > staminaMax * 0.25f ? grn : red);
    sprintf(b, "JOURNEY %d%%", game_percent()); text(174, 90, b, gold);
    rect(174, 100, 74, 6, RGB15(4, 4, 6) | BIT(15));
    rect(174, 100, (int)(74 * game_percent() / 100), 6, gold);
    sprintf(b, "MAP %d%%", explored_pct()); text(174, 112, b, gr);
    sprintf(b, "X %d Z %d", (int)px, (int)pz); text(174, 124, b, gr);
    sprintf(b, "%s %s", look_time_now(), look_wx_now());
    text(174, 138, b, look_is_wet() ? (RGB15(8, 26, 30) | BIT(15)) : gold);
    if (coldShieldT > 0.0f) { sprintf(b, "COLD %dS", (int)(coldShieldT + 0.5f)); text(174, 150, b, cyan); }
    if (swordElem > ELEM_NONE) { sprintf(b, "SWORD %s", CHEM_SHORT[swordElem]); text(174, 158, b, CHEM_COL[swordElem]); }
    {
        const char *line = (msg && msgT > 0.0f) ? msg : mission_now();
        text(4, 171, line, (msg && msgT > 0.0f) ? gold : (mission_now()[0] == 'N' ? wh : gold));
        // Where to go (WP-7.147): a gold arrow and distance to the current goal, turned to face the camera view.
        float gtx, gtz; const char *glab;
        if (mission_target(&gtx, &gtz, &glab))
        {
            float gdx = gtx - px, gdz = gtz - pz, gd = sqrtf(gdx * gdx + gdz * gdz);
            if (gd < 0.05f) gd = 0.05f;
            float ffx = sinf(camyaw), ffz = -cosf(camyaw), rrx = cosf(camyaw), rrz = sinf(camyaw);
            float rf = (gdx * ffx + gdz * ffz) / gd, rr = (gdx * rrx + gdz * rrz) / gd;
            int ax = 240, ay = 173;
            for (int k = 0; k < 4; k++)
                rect(ax + (int)(rr * k * 1.8f) - 1, ay - (int)(rf * k * 1.8f) - 1, 2, 2, gold);
            rect(ax + (int)(rr * 8.0f) - 2, ay - (int)(rf * 8.0f) - 2, 4, 4, gold);
            char gb[12]; sprintf(gb, "%dM", (int)(gd + 0.5f));
            text(252 - (int)strlen(gb) * 6, 180, gb, gold);
        }
    }
    if (riding) text(4, 181, "A DISMOUNT  X GALLOP  B JUMP", gr);
    else if (slate) text(4, 181, "Y SHIELD  SELECT TABS  START PAUSE", gr);
    else text(4, 181, "TALK TO OLD MAN STEVE: PRESS A", gr);
}
static u16 terrain_col(float h)
{
    if (h > 42.0f) return RGB15(20, 19, 16) | BIT(15);
    if (h > 30.0f) return RGB15(28, 29, 20) | BIT(15);
    if (h > 22.0f) return RGB15(24, 28, 14) | BIT(15);
    if (h > 14.0f) return RGB15(18, 25, 10) | BIT(15);
    return RGB15(12, 20, 8) | BIT(15);
}
static int wmap_x(float wx) { int v = 8 + (int)((wx + SPAN * 0.5f) * 128.0f / SPAN); if (v < 8) v = 8; if (v > 134) v = 134; return v; }
static int wmap_y(float wz) { int v = 42 + (int)((wz + SPAN * 0.5f) * 128.0f / SPAN); if (v < 42) v = 42; if (v > 168) v = 168; return v; }
static void map_draw_terrain(void)
{
    rect(6, 40, 132, 132, RGB15(8, 10, 9) | BIT(15));
    for (int sz = 0; sz < GRID; sz++) for (int sx = 0; sx < GRID; sx++)
    {
        int x = 8 + sx * 8, y = 42 + sz * 8;
        if (explored[sz * GRID + sx])
        {
            float cx = sx * SEC - SPAN * 0.5f + SEC * 0.5f, cz = sz * SEC - SPAN * 0.5f + SEC * 0.5f;
            u16 c = terrain_col(ground(cx, cz));
            for (int d = 0; d < DUN_N; d++) if (dun_near(d, cx, cz, 6.0f))
                c = d == 0 ? (RGB15(11, 14, 12) | BIT(15)) : (d == 1 ? (RGB15(26, 20, 10) | BIT(15)) : (RGB15(15, 20, 29) | BIT(15)));
            rect(x, y, 7, 7, c);
            rect(x, y, 7, 1, shade(c, 36));
        }
        else rect(x, y, 7, 7, RGB15(3, 4, 6) | BIT(15));
    }
}
static void map_marker(float wx, float wz, u16 c)
{
    int x = wmap_x(wx), y = wmap_y(wz);
    rect(x - 2, y - 2, 5, 5, c);
    rect(x - 1, y - 1, 3, 3, RGB15(2, 2, 4) | BIT(15));
}
static int warpSel;
static const char *warp_get(int idx, float *x, float *z)
{
    static char wb[32]; int n = 0;
    if (idx == n++) { *x = spawnX; *z = spawnZ; return "SPAWN"; }
    for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done)
    {
        if (idx == n++) { *x = shrine[i].x; *z = shrine[i].z; sprintf(wb, "SHRINE %d", i + 1); return wb; }
    }
    if (tower.done)
    {
        if (idx == n++) { *x = tower.x; *z = tower.z; return "TOWER"; }
    }
    for (int d = 0; d < DUN_N; d++) if (guardianDone[d])
    {
        if (idx == n++)
        {
            *x = (DUN[d].x0 + DUN[d].x1) * 0.5f; *z = DUN[d].z1 + 4.0f;
            sprintf(wb, "%s GATE", DUN[d].gname); return wb;
        }
    }
    return NULL;
}
static int warp_count(void) { float x, z; int n = 0; while (warp_get(n, &x, &z)) n++; return n; }
static void map_input(u32 kd)
{
    int n = warp_count(); if (n < 1) n = 1;
    if (warpSel >= n) warpSel = 0;
    if (kd & (KEY_X | KEY_R)) warpSel = (warpSel + 1) % n;
    if (kd & KEY_L) warpSel = (warpSel + n - 1) % n;
    if (kd & KEY_A)
    {
        float x, z; const char *nm = warp_get(warpSel, &x, &z);
        if (nm)
        {
            px = x; pz = z; py = ground(px, pz); vy = 0.0f; onground = 1;
            riding = 0; swT = 0.0f; blocking = 0; gliding = 0;
            sprintf(msgBuf, "WARPED TO %s", nm); msg = msgBuf; msgT = 2.8f;
            page = PG_INV;
        }
    }
}
static void map_page(void)
{
    char b[64];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              cyan = RGB15(8, 26, 30) | BIT(15), orange = RGB15(31, 16, 4) | BIT(15);
    tab_bar(PG_MAP);
    text(4, 29, "MAP - EXPLORED AREAS", gold);
    sprintf(b, "%d%%", explored_pct()); text(252 - (int)strlen(b) * 6, 29, b, wh);
    map_draw_terrain();
    for (int i = 1; i < 4; i++) rect(8 + i * 32, 42, 1, 128, gr);
    rect(8, 106, 128, 1, gr);
    for (int i = 0; i < REGION_N; i++) if (!((tokenMask >> i) & 1)) map_marker(REGION_DEF[i].tx, REGION_DEF[i].tz, gold);
    map_marker(fire.x, fire.z, orange);
    map_marker(tower.x, tower.z, gold);
    for (int i = 0; i < SHRINE_N; i++) map_marker(shrine[i].x, shrine[i].z, shrine[i].done ? cyan : orange);
    map_marker(horseX, horseZ, RGB15(18, 12, 7) | BIT(15));
    map_marker(120.0f, 134.0f, guardianDone[0] ? cyan : (RGB15(11, 24, 13) | BIT(15)));     // Greenwild Grove entrance
    map_marker(-120.0f, 134.0f, guardianDone[1] ? cyan : (RGB15(30, 25, 11) | BIT(15)));    // Sunken Desert entrance
    map_marker(120.0f, -84.0f, guardianDone[2] ? cyan : (RGB15(15, 20, 29) | BIT(15)));     // Starfall Spire entrance
    {
        float tx, tz; const char *tl; mission_target(&tx, &tz, &tl);
        int mx = wmap_x(tx), my = wmap_y(tz);
        u16 oc = ((hudFrames >> 3) & 1) ? gold : wh;
        rect(mx - 4, my - 4, 9, 1, oc); rect(mx - 4, my + 4, 9, 1, oc);
        rect(mx - 4, my - 4, 1, 9, oc); rect(mx + 4, my - 4, 1, 9, oc);
    }
    {
        float wx, wz; const char *wn = warp_get(warpSel, &wx, &wz);
        if (wn)
        {
            int x = wmap_x(wx), y = wmap_y(wz);
            u16 wc = ((hudFrames >> 2) & 1) ? gold : wh;
            frame_rect(x - 5, y - 5, 11, 11, wc);
        }
    }
    {
        int x = wmap_x(px), y = wmap_y(pz);
        rect(x - 2, y - 2, 5, 5, cyan);
        rect(x - 1, y - 1, 3, 3, wh);
        rect(x - 4, y, 9, 1, cyan); rect(x, y - 4, 1, 9, cyan);
    }
    text(144, 42, regionCur >= 0 ? REGION_DEF[regionCur].name : "UNKNOWN", gold);
    sprintf(b, "REGIONS %d/%d", region_count(), REGION_N); text(144, 52, b, wh);
    sprintf(b, "TOKENS %d/%d", token_count(), REGION_N); text(144, 62, b, token_count() == REGION_N ? cyan : wh);
    sprintf(b, "X %d Z %d", (int)px, (int)pz); text(144, 72, b, wh);
    sprintf(b, "Y %d", (int)py); text(144, 82, b, gr);
    {
        u16 cols[8] = { cyan, RGB15(18, 12, 7) | BIT(15), orange, gold, RGB15(7, 18, 8) | BIT(15),
                        RGB15(11, 24, 13) | BIT(15), RGB15(30, 25, 11) | BIT(15), RGB15(15, 20, 29) | BIT(15) };
        const char *labs[8] = { "YOU", "HORSE", "SHRINE/CAMP", "TOWER", "EXPLORED", "GROVE", "DESERT", "STORM" };
        for (int i = 0; i < 8; i++) { rect(144, 94 + i * 8, 6, 6, cols[i]); text(154, 93 + i * 8, labs[i], gr); }
    }
    {
        float wx, wz; const char *wn = warp_get(warpSel, &wx, &wz);
        sprintf(b, "WARP: %s", wn ? wn : "NONE"); text(144, 160, b, gold);
    }
    text(144, 170, "X NEXT L PREV A GO", gr);
    {
        const char *line = (msg && msgT > 0.0f) ? msg : mission_now();
        text(4, 179, line, gold);
    }
}
static void shrines_page(void)
{
    char b[64];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              cyan = RGB15(8, 26, 30) | BIT(15), orange = RGB15(31, 16, 4) | BIT(15);
    int cleared = 0; for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done) cleared++;
    tab_bar(PG_SHRINES);
    text(4, 29, "SHRINE LOCATIONS", gold);
    sprintf(b, "%d/%d CLEARED", cleared, SHRINE_N); text(252 - (int)strlen(b) * 6, 29, b, wh);
    map_draw_terrain();
    for (int i = 0; i < SHRINE_N; i++) map_marker(shrine[i].x, shrine[i].z, shrine[i].done ? cyan : orange);
    {
        int x = wmap_x(px), y = wmap_y(pz);
        rect(x - 2, y - 2, 5, 5, cyan);
        rect(x - 1, y - 1, 3, 3, wh);
    }
    text(144, 42, "ANBERNIC SLATE", gold);
    for (int i = 0; i < SHRINE_N; i++)
    {
        int y = 48 + i * 24, done = shrine[i].done;
        rect(146, y + 2, 5, 5, done ? cyan : orange);
        sprintf(b, "SHRINE %d %s", i + 1, SHRINE_NAME[i]); text(154, y, b, done ? cyan : wh);
        if (done) text(154, y + 10, "CLEARED", cyan);
        else
        {
            float dx = shrine[i].x - px, dz = shrine[i].z - pz;
            int d = (int)(sqrtf(dx * dx + dz * dz) + 0.5f);
            const char *dir = fabsf(dz) > fabsf(dx) ? (dz < 0 ? "N" : "S") : (dx > 0 ? "E" : "W");
            sprintf(b, "OPEN %dM %s G%d/%d", d, dir, shrine_glyphs_done(i), shrineNeed); text(154, y + 10, b, gr);
        }
    }
    sprintf(b, "FOREST: %s", guardianDone[0] ? "RESTORED" : "CORRUPTED");
    text(144, 136, b, guardianDone[0] ? cyan : orange);
    sprintf(b, "DESERT: %s", guardianDone[1] ? "RESTORED" : "CORRUPTED");
    text(144, 146, b, guardianDone[1] ? cyan : orange);
    sprintf(b, "STORM: %s", guardianDone[2] ? "RESTORED" : "CORRUPTED");
    text(144, 156, b, guardianDone[2] ? cyan : orange);
    sprintf(b, "MEMORIES %d/%d", mem_count(), MEM_N); text(144, 166, b, gold);
    {
        const char *line = (msg && msgT > 0.0f) ? msg : mission_now();
        text(4, 176, line, gold);
    }
    text(4, 185, "SELECT TABS  MAP: FAST TRAVEL", gr);
}
// The cookbook: the six recipes on the left (name, effect, pair, dishes held) and the six wild ingredients on
// the right with their state. A recipe is highlighted gold when its pair is in the bag and the cook stand has
// room; the campfire cooks the highlighted recipe. Every value comes from cook_data.h.
static void cook_page(void)
{
    char b[48], eb[16];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              grn = RGB15(12, 26, 12) | BIT(15), red = RGB15(28, 10, 8) | BIT(15);
    tab_bar(PG_COOK);
    frame_rect(4, 29, 170, 139, gr);
    text(8, 33, "COOKBOOK", gold);
    sprintf(b, "DISHES %d/%d", dish_total(), dishCap * REC_N);
    text(166 - (int)strlen(b) * 6, 33, b, wh);
    int ready = recipe_ready();
    for (int r = 0; r < REC_N; r++)
    {
        const RecipeDef *q = &REC_DEF[r];
        int y = 45 + r * 20;
        int have = (ingState[q->a] == ING_BAG && ingState[q->b] == ING_BAG);
        int can = have && dishCount[r] < dishCap;
        rect(6, y - 1, 166, 19, can ? (RGB15(13, 12, 6) | BIT(15)) : (RGB15(5, 6, 8) | BIT(15)));
        if (r == ready) rect(6, y - 1, 2, 19, gold);
        text(9, y, q->name, can ? gold : (dishCount[r] > 0 ? wh : gr));
        sprintf(eb, "HP%d", q->heal);
        if (q->stam) sprintf(eb + strlen(eb), " ST%d", q->stam);
        if (q->hearts) sprintf(eb + strlen(eb), " H%d", q->hearts);
        if (q->cold) sprintf(eb + strlen(eb), " C%d", q->cold);
        text(172 - (int)strlen(eb) * 6, y, eb, can ? wh : gr);
        sprintf(b, "%s + %s", ING_DEF[q->a].name, ING_DEF[q->b].name);
        text(9, y + 9, b, have ? grn : gr);
        sprintf(b, "x%d", dishCount[r]);
        text(172 - (int)strlen(b) * 6, y + 9, b, dishCount[r] > 0 ? wh : gr);
    }
    frame_rect(176, 29, 76, 139, gr);
    text(180, 33, "WILD FINDS", gold);
    for (int i = 0; i < ING_N; i++)
    {
        int y = 45 + i * 20;
        u16 nc = ingState[i] == ING_BAG ? gold : (ingState[i] == ING_READY ? ING_DEF[i].col : gr);
        text(180, y, ING_DEF[i].name, nc);
        if (ingState[i] == ING_READY) text(180, y + 9, "READY IN WILD", grn);
        else if (ingState[i] == ING_BAG) text(180, y + 9, "IN BAG", gold);
        else
        {
            float rem = ingRegrow - ingT[i]; if (rem < 0.0f) rem = 0.0f;
            sprintf(b, "REGROW %dS", (int)(rem + 0.5f));
            text(180, y + 9, b, red);
        }
    }
    {
        const char *line = (msg && msgT > 0.0f) ? msg : "CAMPFIRE COOKS ANY RECIPE PAIR IN THE BAG";
        text(4, 175, line, (msg && msgT > 0.0f) ? gold : gr);
    }
}
static void ui_overlays(void)
{
    if (endingT > 0.0f)
    {
        fbp = botb;
        for (int i = 0; i < 256 * 192; i++)
        {
            u16 v = (u16)(title_bin[i * 2] | (title_bin[i * 2 + 1] << 8));
            int r = (v & 31) >> 1, g = ((v >> 5) & 31) >> 1, b = ((v >> 10) & 31) >> 1;
            botb[i] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
        }
        rect(8, 20, 240, 152, RGB15(2, 3, 7) | BIT(15));
        frame_rect(8, 20, 240, 152, RGB15(28, 22, 8) | BIT(15));
        text(14, 25, "THE HOLLOW KING IS GONE", RGB15(28, 22, 8) | BIT(15));
        {
            char pb[16]; sprintf(pb, "%d / %d", endingPage + 1, STORY_ENDING_N);
            text(238 - (int)strlen(pb) * 6, 25, pb, RGB15(15, 16, 18) | BIT(15));
        }
        int pg = endingPage; if (pg < 0) pg = 0; if (pg >= STORY_ENDING_N) pg = STORY_ENDING_N - 1;
        text_wrap(24, 56, STORY_ENDING[pg], RGB15(28, 28, 30) | BIT(15), 34);
        text(20, 140, "THE PLATEAU REMEMBERS", RGB15(12, 26, 12) | BIT(15));
        text(20, 160, endingPage + 1 >= STORY_ENDING_N ? "A / TAP: RETURN TO THE PLATEAU" : "A / TAP: NEXT",
             RGB15(28, 22, 8) | BIT(15));
        return;
    }
    if ((storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD) && hollowState != 0 && hollowState != 4 && page == PG_INV)
    {
        rect(48, 24, 160, 20, RGB15(4, 3, 8) | BIT(15));
        frame_rect(48, 24, 160, 20, RGB15(28, 22, 8) | BIT(15));
        text(54, 27, HOLLOW_NAME, RGB15(28, 22, 8) | BIT(15));
        int w = hollowHpMax > 0 ? (int)(120.0f * (float)hollowHp / hollowHpMax + 0.5f) : 0;
        if (w < 0) w = 0; if (w > 120) w = 120;
        rect(64, 38, 120, 4, RGB15(12, 4, 16) | BIT(15));
        rect(64, 38, w, 4, RGB15(28, 8, 10) | BIT(15));
    }
    if (talkOn && page == PG_INV)
    {
        rect(4, 116, 248, 70, RGB15(5, 8, 11) | BIT(15));
        frame_rect(4, 116, 248, 70, RGB15(20, 26, 30) | BIT(15));
        const char *line;
        if (talkKind == 1)
            line = ghostStage == 2 ? STEVE_LOVE[talkLine % STEVE_LOVE_N] : STEVE_HINT[talkLine % STEVE_HINT_N];
        else
            line = STEVE_OLD[steveLine % STEVE_OLD_N];
        draw_face(talkKind == 1 ? FACE_STEVIE : FACE_STEVE, 10, 123, 2);
        frame_rect(9, 122, FACE_W * 2 + 2, FACE_H * 2 + 2, RGB15(20, 26, 30) | BIT(15));
        text_wrap(48, 123, line, RGB15(22, 28, 31) | BIT(15), 32);
        text(8, 170, talkKind == 1 ? "A NEXT" : (slate ? "A NEXT" : "A TAKE THE ANBERNIC SLATE"),
             RGB15(28, 22, 8) | BIT(15));
    }
    if (paused)
    {
        rect(38, 56, 180, 84, RGB15(4, 6, 9) | BIT(15));
        frame_rect(38, 56, 180, 84, RGB15(28, 22, 8) | BIT(15));
        text_c(64, "PAUSED", RGB15(28, 22, 8) | BIT(15));
        if (pauseSel == 0) rect(46, 78, 164, 16, RGB15(24, 20, 5) | BIT(15));
        text_c(82, "RESUME", pauseSel == 0 ? RGB15(31, 31, 31) | BIT(15) : RGB15(18, 19, 22) | BIT(15));
        if (pauseSel == 1) rect(46, 98, 164, 16, RGB15(24, 20, 5) | BIT(15));
        text_c(102, "RETURN TO MENU", pauseSel == 1 ? RGB15(31, 31, 31) | BIT(15) : RGB15(18, 19, 22) | BIT(15));
        text_c(120, "A: SELECT  START: RESUME  TAP A ROW", RGB15(22, 24, 28) | BIT(15));
        text_c(130, "B: SAVE + MENU", RGB15(15, 16, 18) | BIT(15));
    }
}
// Illustrated cutscene card (WP-7.147): the pre-rendered plateau art dimmed behind a gold-framed dark panel, a
// heading, the wrapped story sentence, an optional pixel face and the page number. A/tap turns the page.
static void draw_cutscene(void)
{
    const u16 gold = RGB15(28, 22, 8) | BIT(15), gr = RGB15(15, 16, 18) | BIT(15), pale = RGB15(22, 28, 31) | BIT(15);
    int n = cutPages(cutMode);
    int pg = cutPage; if (pg < 0) pg = 0; if (pg >= n) pg = n - 1;
    const char *head, *body; int face = -1;
    if (cutMode == CUT_INTRO) { head = STORY_INTRO_HEAD[pg]; body = STORY_INTRO[pg]; face = STORY_INTRO_FACE[pg]; }
    else { head = STORY_MID_HEAD[pg]; body = STORY_MID[pg]; }
    fbp = botb;
    for (int i = 0; i < 256 * 192; i++)
    {
        u16 v = (u16)(title_bin[i * 2] | (title_bin[i * 2 + 1] << 8));
        int r = (v & 31) >> 1, g = ((v >> 5) & 31) >> 1, b = ((v >> 10) & 31) >> 1;
        botb[i] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
    }
    rect(8, 20, 240, 152, RGB15(2, 3, 7) | BIT(15));
    frame_rect(8, 20, 240, 152, gold);
    text(14, 25, "LEGEND OF STEVIE", gold);
    { char pb[16]; sprintf(pb, "%d / %d", pg + 1, n); text(238 - (int)strlen(pb) * 6, 25, pb, gr); }
    text(20, 42, head, gold);
    int tx = 20, ty = 64, maxc = 34;
    if (face >= 0)
    {
        draw_face(face, 16, 58, 3);
        frame_rect(15, 57, FACE_W * 3 + 2, FACE_H * 3 + 2, gold);
        tx = 76; maxc = 27;
    }
    text_wrap(tx, ty, body, pale, maxc);
    for (int i = 0; i < n; i++) rect(108 + i * 8, 160, 5, 3, i == pg ? gold : gr);
    text(20, 160, pg + 1 >= n ? "A / TAP: BEGIN" : "A / TAP: NEXT", gold);
    text(150, 160, "B / START: SKIP", gr);
}
static void hud(void)
{
    if (in_menu) { if (menuPage == 0) draw_title(); else draw_slots(); return; }
    if (page == PG_LEVEL) level_page();
    else if (page == PG_TUNE) tune_page();
    else if (page == PG_MISSIONS) mission_page();
    else if (page == PG_COOK) cook_page();
    else if (page == PG_MAP) map_page();
    else if (page == PG_SHRINES) shrines_page();
    else inv_page();
    ui_overlays();
    if (cutMode) draw_cutscene();
}

// ------------------------------------------------------------------ game step
static void menu_input(float dt, u32 kh, u32 kd, touchPosition t, int penNew)
{
    (void)kh;
    if (menuMsgT > 0.0f) menuMsgT -= dt;
    menuT += dt;
    if (menuPage == 0)
    {
        camyaw += dt * 0.15f;                 // slow turn of the plateau behind the title
        if (menuT > 0.45f || (kd & (KEY_START | KEY_A)) || penNew) { menuPage = 1; menuT = 0.0f; }
        return;
    }
    if (kd & KEY_UP) { menuSlot = (menuSlot + 2) % 3; eraseArm = -1; }
    if (kd & KEY_DOWN) { menuSlot = (menuSlot + 1) % 3; eraseArm = -1; }
    if (kd & KEY_X)
    {
        if (slotInfo[menuSlot].valid)
        {
            if (eraseArm == menuSlot)
            { slot_clear(menuSlot); menuMsg = "SLOT ERASED"; menuMsgT = 2.2f; eraseArm = -1; }
            else { eraseArm = menuSlot; menuMsg = "PRESS X AGAIN TO ERASE"; menuMsgT = 2.4f; }
        }
        else { menuMsg = "SLOT IS ALREADY EMPTY"; menuMsgT = 1.6f; }
    }
    if (kd & (KEY_A | KEY_START)) { slot_start(menuSlot); return; }
    if (penNew)
    {
        for (int i = 0; i < 3; i++)
        {
            int y = 102 + i * 27;
            if (t.px >= 16 && t.px <= 240 && t.py >= y && t.py < y + 24)
            { menuSlot = i; slot_start(menuSlot); return; }
        }
    }
}
static void tabs_touch(touchPosition t, int penNew)
{
    if (!penNew || t.py < 13 || t.py > 24) return;
    for (int i = 0; i < TAB_N; i++)
    {
        if (t.px < TAB_X[i] || t.px >= TAB_X[i] + TAB_W[i]) continue;
        if ((i == PG_MAP || i == PG_SHRINES) && !slate)
        { msg = "TALK TO OLD MAN STEVE FOR THE SLATE"; msgT = 2.6f; return; }
        if (page != i)
        {
            if (svDirty && activeSlot >= 0) sv_save();
            page = i; blocking = 0; swT = 0.0f;
        }
        return;
    }
}
static void step(float dt)
{
    // libnds's ARM9 key word cannot be trusted for X, Y or TOUCH on this build: it can report them as held with
    // nothing pressed. Take the ten plain buttons from libnds and X, Y and the pen from the custom ARM7 mailbox.
    scanKeys(); u32 kh = keysHeld() & 0x03FFu, kd = keysDown() & 0x03FFu;
    Mailbox *mb = MAILBOX;
    int mbok = (mb->magic == MB_MAGIC_ARM7 && mb->frame7);
    static u32 kxWas;
    u32 kx = mbok ? (u32)(mb->keyxy & (KEY_X | KEY_Y)) : 0;
    kh |= kx; kd |= (kx & ~kxWas); kxWas = kx;
    // Touch (WP-7.147): fill touchPosition in its real libnds field order (rawx, rawy, px, py). The old
    // initializer swapped them, so the raw values landed in px/py and every tap failed the 256 x 192 test.
    // On hardware the first frame of a touch has no valid spot yet, so a tap fires on the first frame with a
    // valid spot, or on release if the pen was lifted before one arrived.
    static touchPosition tapPos;
    static int penWas, penFired, penSeen, drag, lx = -1, ly = -1;
    static int aWas; static float aHold;
    touchPosition t = tapPos;
    int pen = 0, penNew = 0;
    if (mbok && mb->keyxy != 0xFFFF && (mb->keyxy & KEY_TOUCH) && mb->rawx && mb->rawy && mb->px < 256 && mb->py < 192)
    {
        t.rawx = mb->rawx; t.rawy = mb->rawy; t.px = mb->px; t.py = mb->py; t.z1 = t.z2 = 0;
        tapPos = t; penSeen = 1; pen = 1; penWas = 1;
        if (!penFired) { penFired = 1; penNew = 1; }
    }
    else if (mbok && mb->keyxy != 0xFFFF && (mb->keyxy & KEY_TOUCH))
    {
        penWas = 1;                             // pen down, position not valid yet: hold, do not fire
    }
    else
    {
        if (penWas && !penFired && penSeen) { penNew = 1; t = tapPos; }
        penWas = 0; penFired = 0; penSeen = 0;
    }
    dbgX = t.px; dbgY = t.py; dbgK = kh | (penNew ? KEY_TOUCH : 0);
    if (svMsgT > 0.0f) svMsgT -= dt;
    look_update(dt);

    if (in_menu) { menu_input(dt, kh, kd, t, penNew); return; }
    if (cutMode)
    {
        cutT += dt;
        camyaw = 0.35f + cutT * 0.09f;        // slow orbit of the plateau behind the story cards
        campitch = 0.30f;
        if (penNew || (kd & (KEY_A | KEY_RIGHT)))
        {
            cutPage++;
            if (cutPage >= cutPages(cutMode)) cut_end();
            else cutT = 0.0f;
        }
        else if (kd & (KEY_B | KEY_START | KEY_SELECT)) cut_end();
        if (cutMode || !(kd & KEY_SELECT)) return;
        // SELECT skipped the scene and now turns the page as usual.
    }
    if (hitStop > 0.0f) { hitStop -= dt; return; }
    if (shakeT > 0.0f) shakeT -= dt;
    if (sparkT > 0.0f) sparkT -= dt;
    if (endingT > 0.0f)
    {
        endingT += dt;
        if ((kd & (KEY_A | KEY_START)) || penNew)
        {
            endingPage++;
            if (endingPage >= STORY_ENDING_N) { endingT = 0.0f; storyFlags |= SF_ENDING; svDirty = 1; }
        }
        return;
    }
    { int chord = (kh & (KEY_L | KEY_R)) == (KEY_L | KEY_R); if (chord && !counterHold) counterShow = !counterShow; counterHold = chord; }
    if (kd & KEY_SELECT) { page_cycle(); blocking = 0; swT = 0.0f; }
    if (page <= PG_SHRINES || page == PG_COOK)
    {
        tabs_touch(t, penNew);
        if (page <= PG_SHRINES && penNew) drag = 1;
        if (pen)
        {
            if (drag && page == PG_INV && t.py > 27 && lx >= 0)
            { camyaw += (t.px - lx) * 0.012f; campitch -= (t.py - ly) * 0.008f; }
            lx = t.px; ly = t.py;
        }
        else lx = ly = -1;
    }
    else if (penNew && (page == PG_TUNE || page == PG_MISSIONS) && t.py <= 15) page_close();
    if (kd & KEY_START)
    {
        if (!paused) { if (svDirty && activeSlot >= 0) sv_save(); paused = 1; pauseSel = 0; }
        else paused = 0;
        blocking = 0;
    }
    if (paused)
    {
        if (kd & (KEY_UP | KEY_DOWN)) pauseSel ^= 1;
        if (penNew && t.px >= 46 && t.px <= 210)
        {
            if (t.py >= 78 && t.py < 94) { pauseSel = 0; kd |= KEY_A; }
            else if (t.py >= 98 && t.py < 114) { pauseSel = 1; kd |= KEY_A; }
        }
        if (kd & KEY_A) { if (pauseSel == 0) paused = 0; else kd |= KEY_B; }
        if (kd & KEY_B)
        {
            if (activeSlot >= 0) sv_save();
            paused = 0; in_menu = 1; menuPage = 1; menuT = 0.0f;
            sv_scan_slots();
            menuSlot = activeSlot >= 0 ? activeSlot : 0;
            talkOn = 0; talkKind = 0; msg = 0; msgT = 0.0f; swT = 0.0f; blocking = 0;
        }
        return;
    }
    {
        float nd = 1e9f;                        // the boss track comes in when an enemy is on Ash
        for (int i = 0; i < FOE_ALL; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = foe[i].x - px, ddz = foe[i].z - pz, dd = ddx * ddx + ddz * ddz;
            if (dd < nd) nd = dd;
        }
        for (int d = 0; d < DUN_N; d++)
        {
            GuardState *gs = &guard[d];
            if (gs->state == GD_DORMANT || gs->state == GD_CLEANSED) continue;
            float ddx = gs->x - px, ddz = gs->z - pz, dd = ddx * ddx + ddz * ddz;
            if (dd < nd) nd = dd;
        }
        music_fight(nd < 9.0f * 9.0f);
    }

    if (hp <= 0.0f)                                   // down: no control for a moment, then back at the start
    {
        deadT -= dt; anim += dt * 2.0f;
        if (swT > 0.0f) swT = 0.0f;
        riding = 0;
        combat_update(dt);
        if (deadT <= 0.0f)
        { px = spawnX; pz = spawnZ; py = ground(px, pz); vy = 0; onground = 1; hp = maxhp; stamina = staminaMax;
          dur = (int)wearMax; broken = 0; guardian_reset_state(); }
        return;
    }
    if (page == PG_LEVEL)
    {
        level_input(dt, kh, kd, t, pen);
        combat_update(dt);                        // the fight keeps running, so a moved post or prop is seen at once
        landmarks_update(dt);                     // and so does a shrine or a tower Ash was just put beside
        story_update(dt);
        explore_update();
        return;
    }
    if (page == PG_TUNE)
    {
        tune_input(dt, kh, kd);
        combat_update(dt);                        // a changed number is in the fight on the next swing
        return;
    }
    if (page == PG_MAP)
    {
        blocking = 0; parryT = 0.0f;
        map_input(kd);
        return;
    }
    if (page == PG_SHRINES || page == PG_MISSIONS || page == PG_COOK)
    {
        blocking = 0;
        return;
    }

    // Y is the shield on the ground and the paraglider in the air. Riding uses A to dismount and X to gallop.
    if ((kd & KEY_Y) && !riding && onground && hp > 0.0f && swT <= 0.0f) parryT = 0.22f;
    blocking = (!riding && (kh & KEY_Y) && onground && swT <= 0.0f && hp > 0.0f && stamina > 2.0f) ? 1 : 0;
    if (blocking) { stamina -= shieldDrain * dt; if (stamina < 0.0f) stamina = 0.0f; }
    {
        float hdx = px - horseX, hdz = pz - horseZ;
        int nearHorse = (hdx * hdx + hdz * hdz < 3.6f * 3.6f);
        int canHorse = nearHorse && (horseTamed || game_percent() >= (int)horsePct);
        if (riding)
        {
            if (kd & KEY_A)
            {
                riding = 0; horseYaw = yaw;
                horseX = px - sinf(yaw) * 1.2f; horseZ = pz + cosf(yaw) * 1.2f;
                blocking = 0; msg = "DISMOUNTED"; msgT = 1.4f;
            }
            aWas = (kh & KEY_A) ? 1 : 0; aHold = 0.0f;
        }
        else if (talkOn)
        {
            if (kd & KEY_A)
            {
                if (talkKind == 2)
                {
                    if (!slate)
                    {
                        slate = 1; steveLine = 1; svDirty = 1;
                        msg = "ANBERNIC SLATE RECEIVED - PRESS SELECT"; msgT = 4.2f;
                    }
                    else steveLine = (steveLine + 1) % STEVE_OLD_N;
                }
                else talkLine++;
            }
            aWas = (kh & KEY_A) ? 1 : 0; aHold = 0.0f;   // never start a sword swing out of a talk
        }
        else if (canHorse && (kd & KEY_A))
        {
            if (!horseTamed) { horseTamed = 1; svDirty = 1; msg = "HORSE TAMED - YOU CAN RIDE NOW"; msgT = 3.2f; }
            else { msg = "MOUNTED"; msgT = 1.4f; }
            riding = 1; horseX = px; horseZ = pz; horseYaw = yaw; blocking = 0; swT = 0.0f;
            aWas = (kh & KEY_A) ? 1 : 0; aHold = 0.0f;
        }
        else
        {
            if ((kh & KEY_A) && !talkOn) { if (!aWas) aHold = 0.0f; aHold += dt; }
            else { if (aWas && !talkOn) start_swing(spinUnlocked && aHold >= 0.55f ? 2 : (aHold >= 0.26f)); aHold = 0.0f; }
            aWas = (kh & KEY_A) ? 1 : 0;
        }
    }

    if (kh & KEY_L) camyaw -= 0.045f;
    if (kh & KEY_R) camyaw += 0.045f;
    if (campitch < 0.06f) campitch = 0.06f;
    if (campitch > 1.1f) campitch = 1.1f;

    float fx = sinf(camyaw), fz = -cosf(camyaw), rx = cosf(camyaw), rz = sinf(camyaw);
    float mf = 0, mr = 0;
    if (kh & KEY_UP) mf += 1;
    if (kh & KEY_DOWN) mf -= 1;
    if (kh & KEY_RIGHT) mr += 1;
    if (kh & KEY_LEFT) mr -= 1;
    int moving = (mf != 0 || mr != 0);
    float len = sqrtf(mf * mf + mr * mr); if (len > 0) { mf /= len; mr /= len; }
    float slope = gslope(px, pz);
    climbing = (!riding) && moving && slope > 1.2f && stamina > 1.0f;
    float speed;
    if (riding) speed = (kh & KEY_X) ? horseSpd * 1.35f : horseSpd * 0.8f;
    else speed = (kh & KEY_X) ? runSpd : walkSpd;
    if (!riding && swT > 0.0f) speed *= 0.35f;
    if (blocking) speed *= 0.35f;
    if (riding) { if (slope > 1.4f) speed *= 0.8f; }
    else if (climbing)
    {
        if (look_is_wet())
        {
            speed *= 0.40f; stamina -= 26.0f * dt;                 // rain makes the hands slip and costs more
            if (!lookWetWarned) { msg = "THE WET SLOPE SLIPS - CLIMBING COSTS MORE"; msgT = 3.2f; lookWetWarned = 1; }
        }
        else { speed *= 0.55f; stamina -= 18.0f * dt; }
    }
    else if (slope > 1.4f) speed *= 0.6f;
    float dx = (fx * mf + rx * mr) * speed * dt, dz = (fz * mf + rz * mr) * speed * dt;
    px += dx; pz += dz;
    if (px < -SPAN * 0.5f + 2) px = -SPAN * 0.5f + 2;
    if (px > SPAN * 0.5f - 2) px = SPAN * 0.5f - 2;
    if (pz < -SPAN * 0.5f + 2) pz = -SPAN * 0.5f + 2;
    if (pz > SPAN * 0.5f - 2) pz = SPAN * 0.5f - 2;
    for (int i = 0; i < 4; i++)
    {
        float ddx = px - PILL[i].x, ddz = pz - PILL[i].z, d = sqrtf(ddx * ddx + ddz * ddz), rr = PILL[i].r + 0.4f;
        if (d < rr && d > 0.001f) { px = PILL[i].x + ddx / d * rr; pz = PILL[i].z + ddz / d * rr; }
    }
    for (int d = 0; d < DUN_N; d++)
    {
        if (!dun_near(d, px, pz, 8.0f)) continue;
        const DunGeo *g = &DUN[d];
        for (int i = 0; i < 5; i++) { WallR w; dun_wall(d, i, &w); collide_rect(w.x0, w.x1, w.z0, w.z1); }
        if (!gate_open(d, 0)) collide_rect(g->x0 + 2.0f, g->x1 - 2.0f, g->gateZ[0] - 1.0f, g->gateZ[0] + 1.0f);
        if (!gate_open(d, 1)) collide_rect(g->x0 + 2.0f, g->x1 - 2.0f, g->gateZ[1] - 1.0f, g->gateZ[1] + 1.0f);
        GuardState *gs = &guard[d];
        if (gs->state != GD_CLEANSED)
        {
            float ddx = px - gs->x, ddz = pz - gs->z, dd = sqrtf(ddx * ddx + ddz * ddz), rr = 1.9f;
            if (dd < rr && dd > 0.001f) { px = gs->x + ddx / dd * rr; pz = gs->z + ddz / dd * rr; }
        }
    }
    {
        for (int i = 0; i < FOE_ALL; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = px - foe[i].x, ddz = pz - foe[i].z, d = sqrtf(ddx * ddx + ddz * ddz), rr = FK[foe[i].kind].rad + 0.35f;
            if (d < rr && d > 0.001f) { px = foe[i].x + ddx / d * rr; pz = foe[i].z + ddz / d * rr; }
        }
        float ddx = px - chest.x, ddz = pz - chest.z, d = sqrtf(ddx * ddx + ddz * ddz), rr = 0.62f + 0.35f;
        if (d < rr && d > 0.001f) { px = chest.x + ddx / d * rr; pz = chest.z + ddz / d * rr; }
        if ((storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD) && hollowState != 4)
        {
            float hdx = px - hollowX, hdz = pz - hollowZ, hd = sqrtf(hdx * hdx + hdz * hdz), hr = 1.5f;
            if (hd < hr && hd > 0.001f) { px = hollowX + hdx / hd * hr; pz = hollowZ + hdz / hd * hr; }
        }
    }
    if (riding) { horseX = px; horseZ = pz; horseYaw = yaw; }
    take_sword();
    landmarks_update(dt);
    story_update(dt);
    explore_update();
    playFrames++;
    if (onground) py = ground(px, pz);
    if (moving)
    {
        anim += dt * (riding ? speed * 1.2f : (speed > 6.0f ? 13.0f : 8.0f));
        if (swT <= 0.0f) yaw = atan2f(dx, -dz);
    }

    if ((kd & KEY_B) && onground) { vy = jumpV * (riding ? 0.9f : 1.0f); onground = 0; }
    gliding = (!riding && !onground && (kh & KEY_Y) && stamina > 1.0f && vy < 2.0f);
    if (gliding) { vy -= 2.4f * dt; stamina -= 7.0f * dt; if (vy < -2.4f) vy = -2.4f; }
    else vy -= 22.0f * dt;
    py += vy * dt;
    float gy = ground(px, pz);
    if (py <= gy) { py = gy; vy = 0; onground = 1; } else onground = 0;
    if (onground && !climbing && stamina < staminaMax) { stamina += 22.0f * dt; if (stamina > staminaMax) stamina = staminaMax; }
    if (blocking)
    {
        float best = 1e9f, tx = px, tz = pz; int have = 0;
        for (int i = 0; i < FOE_ALL; i++)
        {
            if (foe[i].state == FOE_DEAD) continue;
            float ddx = foe[i].x - px, ddz = foe[i].z - pz, dd = ddx * ddx + ddz * ddz;
            if (dd >= best) continue;
            best = dd; tx = foe[i].x; tz = foe[i].z; have = 1;
        }
        if (!have)
            for (int i = 0; i < ARROW_N; i++)
            {
                Arrow *a = &arrow[i];
                if (!a->live) continue;
                float ddx = a->x - px, ddz = a->z - pz, dd = ddx * ddx + ddz * ddz;
                if (dd >= best) continue;
                best = dd; tx = a->x; tz = a->z; have = 1;
            }
        if (have) yaw = atan2f(tx - px, -(tz - pz));
    }
    combat_update(dt);
}

// ------------------------------------------------------------------ look layers: sky, clouds, weather
// Far layer: a camera-centred sky ring with a horizon-to-zenith gradient, a sun or moon disc and
// slowly drifting cloud billboards. Drawn before the mountains so depth hides the lower edge.
static void draw_sky(void)
{
    const float R = 505.0f;                         // inside the +/-512 m s16 vertex limit, outside the 480 m ridge
    u16 hor = lookHorizon, mid = blend15(lookHorizon, lookSky, 128) | BIT(15), top = lookSky;
    if ((storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD))
    {
        hor = blend15(hor, RGB15(18, 4, 20), 96) | BIT(15);
        mid = blend15(mid, RGB15(10, 3, 16), 128) | BIT(15);
        top = blend15(top, RGB15(5, 2, 12), 128) | BIT(15);
    }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
    glBegin(GL_QUADS);
    for (int i = 0; i < 16; i++)
    {
        int yb = iv16(lookCamY - 200.0f), ym = iv16(lookCamY + 16.0f), yt = iv16(lookCamY + 260.0f);
        float x0 = lookCamX + (float)skySin[i] * R / 4096.0f, z0 = lookCamZ - (float)skyCos[i] * R / 4096.0f;
        float x1 = lookCamX + (float)skySin[i + 1] * R / 4096.0f, z1 = lookCamZ - (float)skyCos[i + 1] * R / 4096.0f;
        v16 bx0 = floattov16(x0 * SC), bz0 = floattov16(z0 * SC), bx1 = floattov16(x1 * SC), bz1 = floattov16(z1 * SC);
        glColor(hor); glVertex3v16(bx0, yb, bz0); glVertex3v16(bx1, yb, bz1);
        glColor(mid); glVertex3v16(bx1, ym, bz1); glVertex3v16(bx0, ym, bz0);
        polyCount++; vertCount += 4;
        glColor(mid); glVertex3v16(bx0, ym, bz0); glVertex3v16(bx1, ym, bz1);
        glColor(top); glVertex3v16(bx1, yt, bz1); glVertex3v16(bx0, yt, bz0);
        polyCount++; vertCount += 4;
    }
    glEnd();
    // sun by day, moon at night: one pre-rendered sprite billboard low in the visible sky band
    float el = lookDay < 3.0f ? (-0.006f + 0.012f * sinf(lookDay * 1.5708f)) : 0.002f;
    float az = lookDay < 3.0f ? (-0.15f + lookDay * 0.20f) : 0.05f;
    float dx = sinf(az) * cosf(el) * 490.0f, dz = -cosf(az) * cosf(el) * 490.0f, dy = sinf(el) * 490.0f;
    float len = sqrtf(dx * dx + dz * dz); if (len < 0.01f) len = 0.01f;
    float rxv = -dz / len, rzv = dx / len;
    float sx = lookCamX + dx, sy = lookCamY + dy, sz = lookCamZ + dz;
    int isSun = lookDay < 3.0f;
    float sz2 = isSun ? 24.0f : 20.0f;
    glBindTexture(0, isSun ? sunTex : moonTex);
    glBegin(GL_QUADS);
    glColor(RGB15(31, 31, 31) | BIT(15));
    glTexCoord2t16(0, 0);       glVertex3v16(floattov16((sx - rxv * sz2) * SC), floattov16((sy + sz2) * SC), floattov16((sz - rzv * sz2) * SC));
    glTexCoord2t16(1024, 0);    glVertex3v16(floattov16((sx + rxv * sz2) * SC), floattov16((sy + sz2) * SC), floattov16((sz + rzv * sz2) * SC));
    glTexCoord2t16(1024, 1024); glVertex3v16(floattov16((sx + rxv * sz2) * SC), floattov16((sy - sz2) * SC), floattov16((sz + rzv * sz2) * SC));
    glTexCoord2t16(0, 1024);    glVertex3v16(floattov16((sx - rxv * sz2) * SC), floattov16((sy - sz2) * SC), floattov16((sz - rzv * sz2) * SC));
    polyCount++; vertCount += 4;
    glEnd();
}

static void draw_clouds(void)
{
    if (lookCloudAmt <= 2) return;
    int n = (lookCloudAmt * 5 + 15) / 31; if (n < 1) n = 1; if (n > 5) n = 5;
    float rx = cosf(camyaw), rz = sinf(camyaw);
    glBindTexture(0, cloudTex);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
    glBegin(GL_QUADS);
    for (int i = 0; i < n; i++)
    {
        float ang = 0.50f + lookAnimT * 0.008f + i * 0.34f;
        float s = sinf(ang), c = cosf(ang);
        float rad = 430.0f + (i & 1) * 25.0f;
        float cx = lookCamX + s * rad, cz = lookCamZ - c * rad;
        float cy = lookCamY + 2.0f + (i % 3) * 3.0f;
        float w = 26.0f + (i & 1) * 12.0f, h = w * 0.55f;
        u16 col = blend15(RGB15(31, 31, 31) | BIT(15), lookHorizon, 36) | BIT(15);
        glColor(col);
        glTexCoord2t16(0, 0);       glVertex3v16(floattov16((cx - rx * w) * SC), floattov16((cy + h) * SC), floattov16((cz - rz * w) * SC));
        glTexCoord2t16(2048, 0);    glVertex3v16(floattov16((cx + rx * w) * SC), floattov16((cy + h) * SC), floattov16((cz + rz * w) * SC));
        glTexCoord2t16(2048, 2048); glVertex3v16(floattov16((cx + rx * w) * SC), floattov16((cy - h) * SC), floattov16((cz + rz * w) * SC));
        glTexCoord2t16(0, 2048);    glVertex3v16(floattov16((cx - rx * w) * SC), floattov16((cy - h) * SC), floattov16((cz - rz * w) * SC));
        polyCount++; vertCount += 4;
    }
    glEnd();
}

static void draw_weather_particles(void)
{
    if (lookRainAmt > 0)
    {
        int n = lookRainAmt > 1 ? 24 : 14;
        float fx = sinf(camyaw), fz = -cosf(camyaw), rx = cosf(camyaw), rz = sinf(camyaw);
        glPolyFmt(POLY_ALPHA(17) | POLY_CULL_NONE | POLY_ID(0));
        glBegin(GL_QUADS);
        for (int i = 0; i < n; i++)
        {
            float side = ((float)((hsh(i, 17, 3) >> 8) & 255) / 255.0f - 0.5f) * 16.0f;
            float depth = 1.5f + ((float)((hsh(i, 29, 5) >> 8) & 255) / 255.0f) * 11.0f;
            float spd = 17.0f + (i & 3) * 4.0f;
            float ph = fmodf(lookAnimT * spd + ((float)(hsh(i, 3, 41) & 255) / 255.0f) * 9.0f, 9.0f);
            float yTop = 7.5f - ph, yBot = yTop - 1.05f;
            float x = fx * depth + rx * side + fx * (ph * 0.08f);
            float z = fz * depth + rz * side + fz * (ph * 0.08f);
            float wx = rx * 0.035f, wz = rz * 0.035f;
            u16 col = lookFlash > 0.0f ? (RGB15(31, 31, 31) | BIT(15))
                                       : (blend15(RGB15(18, 22, 31), lookFog, 70) | BIT(15));
            glColor(col);
            glVertex3v16(floattov16((x - wx) * SC), floattov16(yTop * SC), floattov16((z - wz) * SC));
            glVertex3v16(floattov16((x + wx) * SC), floattov16(yTop * SC), floattov16((z + wz) * SC));
            glVertex3v16(floattov16((x + wx * 1.8f) * SC), floattov16(yBot * SC), floattov16((z + wz * 1.8f) * SC));
            glVertex3v16(floattov16((x - wx * 1.8f) * SC), floattov16(yBot * SC), floattov16((z - wz * 1.8f) * SC));
            polyCount++; vertCount += 4;
        }
        glEnd();
    }
    else
    {
        // drifting pollen and dust in the near layer: the "breath" of clear weather
        float rx = cosf(camyaw), rz = sinf(camyaw);
        glPolyFmt(POLY_ALPHA(20) | POLY_CULL_NONE | POLY_ID(0));
        glBegin(GL_QUADS);
        for (int i = 0; i < 9; i++)
        {
            float a = i * 0.7f + lookAnimT * 0.11f;
            float d = 2.5f + (i % 4) * 2.2f;
            float x = sinf(a) * d + sinf(lookAnimT * 0.7f + i) * 0.5f;
            float z = cosf(a * 1.3f) * d + cosf(lookAnimT * 0.5f + i * 2.0f) * 0.5f;
            float y = 0.8f + (i % 5) * 0.55f + sinf(lookAnimT * 0.9f + i * 1.7f) * 0.25f;
            float sz = 0.035f + (i % 3) * 0.012f;
            u16 col = lookWx == 4 ? lookFog : (blend15(lookSun, RGB15(31, 31, 31), 60) | BIT(15));
            glColor(col);
            glVertex3v16(floattov16((x - rx * sz) * SC), floattov16((y - sz) * SC), floattov16((z - rz * sz) * SC));
            glVertex3v16(floattov16((x + rx * sz) * SC), floattov16((y - sz) * SC), floattov16((z + rz * sz) * SC));
            glVertex3v16(floattov16((x + rx * sz) * SC), floattov16((y + sz) * SC), floattov16((z + rz * sz) * SC));
            glVertex3v16(floattov16((x - rx * sz) * SC), floattov16((y + sz) * SC), floattov16((z - rz * sz) * SC));
            polyCount++; vertCount += 4;
        }
        glEnd();
    }
}

// The Hollow King: a tall dark robed figure with a gold crown, red eyes and a ring of blight on the ground.
static void draw_hollow(void)
{
    if (!(storyFlags & SF_HOLLOW_AWAKE) || (storyFlags & SF_HOLLOW_DEAD) || hollowState == 4) return;
    if (!near_p(hollowX, hollowZ, 34.0f)) return;
    float cx = hollowX - px, cz = hollowZ - pz, cy = ground(hollowX, hollowZ) - py;
    float bob = sinf(frames * 0.08f) * 0.14f;
    u16 robe = RGB15(8, 4, 14) | BIT(15), robe2 = RGB15(14, 7, 22) | BIT(15),
        crown = RGB15(28, 22, 6) | BIT(15), eye = RGB15(31, 6, 6) | BIT(15),
        blight = RGB15(18, 6, 26) | BIT(15);
    if (hollowHurt > 0.0f) { robe = RGB15(26, 20, 28) | BIT(15); robe2 = RGB15(31, 26, 31) | BIT(15); }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(20) | POLY_FOG);
    glBegin(GL_QUADS);
    for (int i = 0; i < 8; i++)
    {
        float a = i * 0.785f;
        qbox_sc(cx + cosf(a) * 1.8f, cy + 0.04f, cz + sinf(a) * 1.8f, 0.34f, 0.08f, 0.34f, 0.0f, 1.0f, blight);
    }
    qbox_sc(cx, cy + 1.0f + bob, cz, 0.90f, 1.55f, 0.70f, 0.0f, 1.0f, robe);
    qbox_sc(cx, cy + 1.85f + bob, cz, 1.25f, 0.35f, 0.80f, 0.0f, 1.0f, robe2);
    qbox_sc(cx, cy + 2.30f + bob, cz, 0.55f, 0.55f, 0.55f, 0.0f, 1.0f, robe2);
    qbox_sc(cx, cy + 2.68f + bob, cz, 0.62f, 0.18f, 0.62f, 0.0f, 1.0f, crown);
    qbox_sc(cx - 0.22f, cy + 2.88f + bob, cz, 0.12f, 0.28f, 0.12f, 0.0f, 1.0f, crown);
    qbox_sc(cx, cy + 2.98f + bob, cz, 0.12f, 0.38f, 0.12f, 0.0f, 1.0f, crown);
    qbox_sc(cx + 0.22f, cy + 2.88f + bob, cz, 0.12f, 0.28f, 0.12f, 0.0f, 1.0f, crown);
    qbox_sc(cx - 0.14f, cy + 2.34f + bob, cz - 0.30f, 0.10f, 0.08f, 0.04f, 0.0f, 1.0f, eye);
    qbox_sc(cx + 0.14f, cy + 2.34f + bob, cz - 0.30f, 0.10f, 0.08f, 0.04f, 0.0f, 1.0f, eye);
    qbox_sc(cx - 0.75f, cy + 1.50f + bob, cz, 0.25f, 0.90f, 0.25f, 0.0f, 1.0f, robe);
    qbox_sc(cx + 0.75f, cy + 1.50f + bob, cz, 0.25f, 0.90f, 0.25f, 0.0f, 1.0f, robe);
    glEnd();
}

// Hit sparks: six small bright quads around the last struck target, fading with sparkT.
static void draw_sparks(void)
{
    if (sparkT <= 0.0f) return;
    float k = sparkT / 0.20f; if (k > 1.0f) k = 1.0f;
    float cx = sparkX - px, cz = sparkZ - pz, cy = ground(sparkX, sparkZ) - py + 1.1f;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    for (int i = 0; i < 6; i++)
    {
        float a = i * 1.047f + frames * 0.1f;
        float r = 0.25f + (1.0f - k) * 0.8f;
        float x = cx + cosf(a) * r, z = cz + sinf(a) * r, y = cy + sinf(a * 2.0f) * 0.3f;
        float sz = 0.06f + k * 0.06f;
        u16 col = (i & 1) ? (RGB15(31, 28, 12) | BIT(15)) : (RGB15(31, 18, 4) | BIT(15));
        glColor(col);
        glVertex3v16(floattov16((x - sz) * SC), floattov16((y - sz) * SC), floattov16((z - sz) * SC));
        glVertex3v16(floattov16((x + sz) * SC), floattov16((y - sz) * SC), floattov16((z + sz) * SC));
        glVertex3v16(floattov16((x + sz) * SC), floattov16((y + sz) * SC), floattov16((z + sz) * SC));
        glVertex3v16(floattov16((x - sz) * SC), floattov16((y + sz) * SC), floattov16((z - sz) * SC));
        polyCount++; vertCount += 4;
    }
    glEnd();
}

// ------------------------------------------------------------------ top-screen counter overlay (device test)
// Hold L+R in play to toggle a polygon / vertex / FPS readout on the top screen. It is drawn as 8x8 OAM sprites
// built from font.bin with a black drop shadow, so it sits over the 3D view without touching the bottom screen.
static int ovInit, ovActive;
static void overlay_init(void)
{
    oamInit(&oamMain, SpriteMapping_1D_32, false);
    for (int i = 0; i < 96; i++)
    {
        const u8 *g = font_bin + i * 64;
        vu32 *dst = (vu32 *)((u8 *)SPRITE_GFX + i * 32);
        for (int j = 0; j < 8; j++)
        {
            u32 row = 0;
            for (int k = 0; k < 8; k++) if (g[j * 8 + k]) row |= (u32)1 << (k * 4);
            dst[j] = row;
        }
    }
    ((vu32 *)SPRITE_PALETTE)[0] = 0x7FFF0000u;      // palette 0: colour 1 = white
    ((vu32 *)SPRITE_PALETTE)[8] = 0x00000000u;      // palette 1: colour 1 = black (drop shadow)
    for (int i = 0; i < 64; i++) oamSetHidden(&oamMain, i, true);
    oamUpdate(&oamMain);
    ovInit = 1; ovActive = 0;
}
static void overlay_draw(void)
{
    if (!ovInit) return;
    char buf[24];
    sprintf(buf, "P%04d V%04d F%02d", polyCount, vertCount, fps10 / 10);
    int used = 0;
    for (int i = 0; buf[i] && used + 2 <= 64; i++)
    {
        int ch = (unsigned char)buf[i]; if (ch < 32 || ch > 127) ch = 32;
        const void *gfx = (const void *)(SPRITE_GFX + (ch - 32) * 16);
        int x = 3 + i * 7, y = 2;
        oamSet(&oamMain, used++, x + 1, y + 1, 0, 1, SpriteSize_8x8, SpriteColorFormat_16Color, gfx, -1, false, false, false, false, false);
        oamSet(&oamMain, used++, x, y, 0, 0, SpriteSize_8x8, SpriteColorFormat_16Color, gfx, -1, false, false, false, false, false);
    }
    for (int i = used; i < ovActive; i++) oamSetHidden(&oamMain, i, true);
    ovActive = used;
    oamUpdate(&oamMain);
}
static void overlay_hide(void)
{
    if (!ovInit || ovActive == 0) return;
    for (int i = 0; i < ovActive; i++) oamSetHidden(&oamMain, i, true);
    ovActive = 0;
    oamUpdate(&oamMain);
}

// ------------------------------------------------------------------ render
static void render(void)
{
    polyCount = vertCount = 0;
    glClearColor(lookHorizon & 31, (lookHorizon >> 5) & 31, (lookHorizon >> 10) & 31, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    float cp = cosf(campitch), sp = sinf(campitch), dist = cutMode ? 8.0f : (riding ? 8.4f : 6.5f);
    float eyeH = EYE + (riding ? 1.05f : 0.0f);
    float ex = px - sinf(camyaw) * dist * cp, ez = pz + cosf(camyaw) * dist * cp;
    float ey = py + eyeH + dist * sp + 1.1f;
    // Inside a dungeon the camera must stay within the room: pull it in along the line to Ash, never past him.
    for (int d = 0; d < DUN_N; d++)
    {
        const DunGeo *g = &DUN[d];
        if (!(px > g->x0 + 2.0f && px < g->x1 - 2.0f && pz > g->z0 + 2.0f && pz < g->z1 - 2.0f)) continue;
        float xlo = g->x0 + 2.6f, xhi = g->x1 - 2.6f, zlo = g->z0 + 3.0f, zhi = g->z1 - 2.4f;
        if (pz < g->gateZ[1] - 1.05f) { zlo = g->z0 + 3.0f; zhi = g->gateZ[1] - 1.4f; }
        else if (pz > g->gateZ[1] + 1.05f && pz < g->gateZ[0] - 1.05f) { zlo = g->gateZ[1] + 1.5f; zhi = g->gateZ[0] - 1.5f; }
        else if (pz > g->gateZ[0] + 1.05f) { zlo = g->gateZ[0] + 1.5f; zhi = g->z1 - 2.4f; }
        float ox = ex - px, oz = ez - pz, t = 1.0f;
        if (ox > 0.001f && px + ox > xhi) t = fminf(t, (xhi - px) / ox);
        if (ox < -0.001f && px + ox < xlo) t = fminf(t, (xlo - px) / ox);
        if (oz > 0.001f && pz + oz > zhi) t = fminf(t, (zhi - pz) / oz);
        if (oz < -0.001f && pz + oz < zlo) t = fminf(t, (zlo - pz) / oz);
        if (t < 0.10f) t = 0.10f;
        if (t < 1.0f)
        {
            ex = px + ox * t; ez = pz + oz * t;
            ey = py + eyeH + (dist * sp + 1.1f) * (0.40f + 0.60f * t);
        }
        break;
    }
    float cg = ground(ex, ez) + 1.3f;   if (ey < cg) ey = cg;      // never let a hill swallow the camera
    if (shakeT > 0.0f)
    {
        float k = shakeT * 8.0f;
        ex += sinf(frames * 2.3f) * 0.10f * k;
        ey += cosf(frames * 3.1f) * 0.08f * k;
    }

    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(70, 256.0f / 192.0f, 0.012f, 20.0f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    // The world is drawn relative to Ash (x/z minus his position, y minus his height), so the camera sits at
    // its offset from him and looks at the origin. Absolute world coordinates would overflow 20.12 fixed point.
    gluLookAt((ex - px) * SC, (ey - py) * SC, (ez - pz) * SC, 0.0f, eyeH * SC, 0.0f, 0.0f, 1.0f, 0.0f);

    cam_sx = ex; cam_sz = ez;
    lookCamX = ex - px; lookCamY = ey - py; lookCamZ = ez - pz;
    glBindTexture(0, 0);
    draw_sky();
    draw_clouds();
    glBindTexture(0, rockTex);
    draw_mountains();
    draw_terrain();
    glBindTexture(0, 0);
    draw_trees();
    glBindTexture(0, 0);
    draw_hollow();
    draw_sparks();
    draw_ruins_and_player();
    draw_weather_particles();
    glFlush(0);
}

// ------------------------------------------------------------------ level page
// SELECT swaps the bottom screen to a top-down map. The pad, or the stylus, moves one marker at a time: the spawn
// point, the nine patrol posts, the chest and the four stone props. Each move writes the same value the game reads
// every frame, so the 3D view behind the page changes at once and the enemies walk to their new posts.
// 0 spawn, 1..9 posts, 10 chest, 11..14 props
#define SEL_N (1 + FOE_N * FOE_POSTS + 1 + 4 + 10)  // 15 fire, 16 shrine 1, 17 tower, 18-21 story, 22-24 shrines 2-4
#define MAP_X 6
#define MAP_Y 14
#define MAP_W 168
#define MAP_H 168
#define MAP_SPAN 120.0f                          // the map shows 120 m around Ash, not the whole 384 m world
static int map_rawx(float wx) { return MAP_X + (int)((wx - px + MAP_SPAN * 0.5f) * ((float)MAP_W / MAP_SPAN)); }
static int map_rawy(float wz) { return MAP_Y + (int)((wz - pz + MAP_SPAN * 0.5f) * ((float)MAP_H / MAP_SPAN)); }
// a marker outside the window stays on the edge, so it can still be picked and pulled back in
static int map_sx(float wx) { int v = map_rawx(wx); return v < MAP_X ? MAP_X : (v > MAP_X + MAP_W - 1 ? MAP_X + MAP_W - 1 : v); }
static int map_sy(float wz) { int v = map_rawy(wz); return v < MAP_Y ? MAP_Y : (v > MAP_Y + MAP_H - 1 ? MAP_Y + MAP_H - 1 : v); }
static float map_wx(int sx) { return px - MAP_SPAN * 0.5f + (sx - MAP_X) * (MAP_SPAN / (float)MAP_W); }
static float map_wz(int sy) { return pz - MAP_SPAN * 0.5f + (sy - MAP_Y) * (MAP_SPAN / (float)MAP_H); }
static void marker_get(int s, float *x, float *z)
{
    if (s <= 0) { *x = spawnX; *z = spawnZ; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; *x = POST[i][p][0]; *z = POST[i][p][1]; return; }
    if (s == FOE_N * FOE_POSTS + 1) { *x = chest.x; *z = chest.z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { *x = PILL[k].x; *z = PILL[k].z; return; }
    if (k == 4) { *x = fire.x;   *z = fire.z;   return; }
    if (k == 5) { *x = shrine[0].x; *z = shrine[0].z; return; }
    if (k == 6) { *x = tower.x;  *z = tower.z;  return; }
    if (k == 7) { *x = lantern.x; *z = lantern.z; return; }
    if (k == 8) { *x = coat.x;    *z = coat.z;    return; }
    if (k == 9) { *x = letter.x;  *z = letter.z;  return; }
    if (k == 10) { *x = ghostX; *z = ghostZ; return; }
    { int si = k - 10; *x = shrine[si].x; *z = shrine[si].z; return; }
}
static void marker_set(int s, float x, float z)
{
    svDirty = 1;                                  // the save file keeps the new place
    if (x < -SPAN * 0.5f + 3) x = -SPAN * 0.5f + 3;
    if (x >  SPAN * 0.5f - 3) x =  SPAN * 0.5f - 3;
    if (z < -SPAN * 0.5f + 3) z = -SPAN * 0.5f + 3;
    if (z >  SPAN * 0.5f - 3) z =  SPAN * 0.5f - 3;
    if (s <= 0) { spawnX = x; spawnZ = z; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; POST[i][p][0] = x; POST[i][p][1] = z; return; }
    if (s == FOE_N * FOE_POSTS + 1) { chest.x = x; chest.z = z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { PILL[k].x = x; PILL[k].z = z; return; }
    if (k == 4) { fire.x = x;   fire.z = z;   return; }
    if (k == 5) { shrine[0].x = x; shrine[0].z = z; return; }
    if (k == 6) { tower.x = x;  tower.z = z;  return; }
    if (k == 7) { lantern.x = x; lantern.z = z; return; }
    if (k == 8) { coat.x = x;    coat.z = z;    return; }
    if (k == 9) { letter.x = x;  letter.z = z;  return; }
    if (k == 10) { ghostX = x; ghostZ = z; return; }
    { int si = k - 10; shrine[si].x = x; shrine[si].z = z; return; }
}
// The map and the tune page are the editor; a save file is what makes an edit stick. Closing a page writes the save
// when a page changed anything.
static void page_close(void) { if (svDirty && activeSlot >= 0) sv_save(); page = PG_INV; }
static void page_cycle(void)
{
    int next;
    if (!slate) next = (page == PG_INV || page < PG_LEVEL) ? PG_LEVEL : (page + 1) % (PG_COOK + 1);
    else next = (page + 1) % (PG_COOK + 1);
    if (!slate && (next == PG_MAP || next == PG_SHRINES)) next = PG_LEVEL;
    if (page != PG_INV && svDirty && activeSlot >= 0) sv_save();
    page = next;
}
static void marker_reset(int s)
{
    if (s <= 0) { spawnX = 0.0f; spawnZ = 18.0f; return; }
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS, p = (s - 1) % FOE_POSTS; POST[i][p][0] = POST_DEF[i][p][0]; POST[i][p][1] = POST_DEF[i][p][1]; return; }
    if (s == FOE_N * FOE_POSTS + 1) { chest.x = CHEST_X; chest.z = CHEST_Z; return; }
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k < 4) { PILL[k] = PILL_DEF[k]; return; }
    if (k == 4) { fire.x = FIRE_X;     fire.z = FIRE_Z;     return; }
    if (k == 5) { shrine[0].x = SHRINE_DEF[0][0]; shrine[0].z = SHRINE_DEF[0][1]; return; }
    if (k == 6) { tower.x = TOWER_X;   tower.z = TOWER_Z;   return; }
    if (k == 7) { lantern.x = -4.0f;  lantern.z = 30.0f;   return; }
    if (k == 8) { coat.x = -10.0f;    coat.z = 12.0f;      return; }
    if (k == 9) { letter.x = -23.0f;  letter.z = -20.0f;   return; }
    if (k == 10) { ghostX = 8.0f; ghostZ = 16.0f; return; }
    { int si = k - 10; shrine[si].x = SHRINE_DEF[si][0]; shrine[si].z = SHRINE_DEF[si][1]; return; }
}
static const char *marker_label(int s)
{
    if (s <= 0) return "SPAWN POINT";
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS; return i == 0 ? "HUSK POST" : (i == 1 ? "BRUTE POST" : "ARCHER POST"); }
    if (s == FOE_N * FOE_POSTS + 1) return "CHEST";
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return "CAMPFIRE";
    if (k == 5) return "SHRINE 1 PLATEAU";
    if (k == 6) return "TOWER";
    if (k == 7) return "STEVE'S LANTERN";
    if (k == 8) return "STEVE'S OLD COAT";
    if (k == 9) return "THE LETTER";
    if (k == 10) return "STEVE'S GHOST";
    if (k >= 11 && k <= 13) return k == 11 ? "SHRINE 2 GROVE" : (k == 12 ? "SHRINE 3 RIDGE" : "SHRINE 4 EAST");
    return "PROP";
}
static const char *marker_sub(int s, char *b)
{
    if (s <= 0) return "ASH RESPAWN";
    if (s <= FOE_N * FOE_POSTS) { sprintf(b, "%d OF %d", (s - 1) % FOE_POSTS + 1, FOE_POSTS); return b; }
    if (s == FOE_N * FOE_POSTS + 1) return "SWING OPENS";
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return "COOKS A MEAL";
    if (k == 5 || (k >= 11 && k <= 13))
    {
        int si = k == 5 ? 0 : k - 10;
        return shrine[si].done ? "STAMINA TAKEN" : "STAMINA +25";
    }
    if (k == 6) return tower.done ? "MAP REVEALED" : "CLIMB IT";
    if (k == 7) return lantern.found ? "FOUND" : "STEVIE ONLY";
    if (k == 8) return coat.found ? "FOUND" : "STEVIE ONLY";
    if (k == 9) return letter.found ? "FOUND" : "STEVIE ONLY";
    if (k == 10) return ghostStage == 0 ? "NOT HERE YET" : (ghostStage == 2 ? "ONLY LOVE LEFT" : "HALF THERE");
    sprintf(b, "%d OF 4", k + 1); return b;
}
static u16 marker_col(int s)
{
    if (s <= 0) return RGB15(28, 28, 30) | BIT(15);
    if (s <= FOE_N * FOE_POSTS)
    { int i = (s - 1) / FOE_POSTS; return i == 0 ? RGB15(29, 7, 5) | BIT(15) : (i == 1 ? RGB15(30, 24, 10) | BIT(15) : RGB15(11, 24, 13) | BIT(15)); }
    if (s == FOE_N * FOE_POSTS + 1) return RGB15(26, 20, 6) | BIT(15);
    int k = s - (FOE_N * FOE_POSTS + 2);
    if (k == 4) return RGB15(31, 14, 4) | BIT(15);
    if (k == 5 || (k >= 11 && k <= 13)) return RGB15(8, 26, 30) | BIT(15);
    if (k == 6) return RGB15(28, 22, 8) | BIT(15);
    if (k == 7) return RGB15(31, 26, 10) | BIT(15);
    if (k == 8) return RGB15(21, 12, 8) | BIT(15);
    if (k == 9) return RGB15(29, 27, 22) | BIT(15);
    if (k == 10) return RGB15(20, 26, 30) | BIT(15);
    return RGB15(17, 18, 20) | BIT(15);
}
static void level_page(void)
{
    char b[40];
    float mx, mz;
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              line = RGB15(5, 9, 7) | BIT(15);
    fbp = botb; draw_ui_bg();
    text(6, 3, "LEVEL MAP - 120 M - SELECT CLOSES", gold);
    rect(MAP_X - 1, MAP_Y - 1, MAP_W + 2, MAP_H + 2, RGB15(8, 10, 9) | BIT(15));
    rect(MAP_X, MAP_Y, MAP_W, MAP_H, RGB15(3, 6, 4) | BIT(15));
    for (int i = 0; i <= GRID; i++)
    {
        int gx = map_rawx(-SPAN * 0.5f + i * SEC), gz = map_rawy(-SPAN * 0.5f + i * SEC);
        if (gx >= MAP_X && gx < MAP_X + MAP_W) rect(gx, MAP_Y, 1, MAP_H, line);
        if (gz >= MAP_Y && gz < MAP_Y + MAP_H) rect(MAP_X, gz, MAP_W, 1, line);
    }
    for (int i = 0; i < 4; i++) rect(map_sx(PILL[i].x) - 2, map_sy(PILL[i].z) - 2, 5, 5, RGB15(17, 18, 20) | BIT(15));
    rect(map_sx(chest.x) - 3, map_sy(chest.z) - 2, 6, 5, RGB15(26, 20, 6) | BIT(15));
    rect(map_sx(fire.x) - 2, map_sy(fire.z) - 2, 5, 5, RGB15(31, 14, 4) | BIT(15));
    for (int i = 0; i < SHRINE_N; i++)
        rect(map_sx(shrine[i].x) - 2, map_sy(shrine[i].z) - 2, 5, 5,
             shrine[i].done ? marker_col(16) : (RGB15(31, 16, 4) | BIT(15)));
    rect(map_sx(tower.x) - 2, map_sy(tower.z) - 2, 5, 5, marker_col(17));
    rect(map_sx(lantern.x) - 1, map_sy(lantern.z) - 1, 3, 3, marker_col(18));
    rect(map_sx(coat.x) - 1, map_sy(coat.z) - 1, 3, 3, marker_col(19));
    rect(map_sx(letter.x) - 1, map_sy(letter.z) - 1, 3, 3, marker_col(20));
    if (ghostStage > 0) rect(map_sx(ghostX) - 2, map_sy(ghostZ) - 2, 5, 5, marker_col(21));
    for (int i = 0; i < FOE_N; i++) for (int p = 0; p < FOE_POSTS; p++)
    {
        int x = map_sx(POST[i][p][0]), y = map_sy(POST[i][p][1]);
        u16 c = marker_col(1 + i * FOE_POSTS + p);
        rect(x - 2, y - 2, 5, 5, c);
        rect(x - 1, y - 1, 1, 1, RGB15(2, 2, 4) | BIT(15));
        if (foe[i].state != FOE_DEAD && foe[i].post == p)
        { rect(x - 4, y - 4, 9, 1, c); rect(x - 4, y + 4, 9, 1, c); rect(x - 4, y - 4, 1, 9, c); rect(x + 4, y - 4, 1, 9, c); }
    }
    for (int i = 0; i < FOE_N; i++)
    {
        int x = map_sx(foe[i].x), y = map_sy(foe[i].z);
        u16 c = marker_col(1 + i * FOE_POSTS);
        rect(x - 3, y - 3, 7, 1, c); rect(x - 3, y + 3, 7, 1, c); rect(x - 3, y - 3, 1, 7, c); rect(x + 3, y - 3, 1, 7, c);
    }
    {
        int x = map_sx(spawnX), y = map_sy(spawnZ);
        rect(x - 4, y - 4, 9, 1, wh); rect(x - 4, y + 4, 9, 1, wh); rect(x - 4, y - 4, 1, 9, wh); rect(x + 4, y - 4, 1, 9, wh);
    }
    rect(map_sx(px) - 1, map_sy(pz) - 1, 3, 3, RGB15(8, 26, 28) | BIT(15));
    marker_get(sel, &mx, &mz);
    {
        int x = map_sx(mx), y = map_sy(mz);
        u16 c = ((hudFrames >> 3) & 1) ? wh : gold;
        rect(x - 5, y - 5, 11, 1, c); rect(x - 5, y + 5, 11, 1, c);
        rect(x - 5, y - 5, 1, 11, c); rect(x + 5, y - 5, 1, 11, c);
    }
    text(180, 14, marker_label(sel), gold);
    text(180, 24, marker_sub(sel, b), wh);
    sprintf(b, "X %d  Z %d", (int)(mx + (mx < 0 ? -0.5f : 0.5f)), (int)(mz + (mz < 0 ? -0.5f : 0.5f))); text(180, 40, b, wh);
    sprintf(b, "H %d M", (int)(ground(mx, mz) + 0.5f)); text(180, 50, b, gr);
    {
        const u16 lc[6] = { wh, marker_col(1), marker_col(4), marker_col(7), marker_col(10), marker_col(11) };
        const char *ln[6] = { "SPAWN", "HUSK", "BRUTE", "ARCHER", "CHEST", "PROP" };
        for (int i = 0; i < 6; i++) { rect(180, 67 + i * 10, 6, 6, lc[i]); text(190, 66 + i * 10, ln[i], gr); }
    }
    rect(180, 130, 72, 14, RGB15(7, 9, 8) | BIT(15));
    rect(180, 130, 72, 1, gr); rect(180, 143, 72, 1, gr); rect(180, 130, 1, 14, gr); rect(251, 130, 1, 14, gr);
    sprintf(b, "RADIUS %d", radius); text(186, 133, b, wh);
    rect(180, 146, 72, 14, RGB15(7, 9, 8) | BIT(15));
    rect(180, 146, 72, 1, gr); rect(180, 159, 72, 1, gr); rect(180, 146, 1, 14, gr); rect(251, 146, 1, 14, gr);
    text(186, 149, "CLOSE", wh);
    text(180, 164, "L/R PICK", gr);
    text(180, 173, "X RADIUS", gr);
    text(180, 182, "A GO  B BACK", gr);
    text(6, 183, "120 M VIEW  SECTOR 24 M  LINES", gr);
}
static void level_input(float dt, u32 kh, u32 kd, touchPosition t, int pen)
{
    static int pPen, pDrag;
    float x, z, mx = 0.0f, mz = 0.0f;
    if (kd & KEY_L) sel = (sel + SEL_N - 1) % SEL_N;
    if (kd & KEY_R) sel = (sel + 1) % SEL_N;
    if (kd & KEY_X) { radius++; if (radius > 4) { radius = 1; coarseLod ^= 1; } }
    if (kd & KEY_B) marker_reset(sel);
    if (kd & KEY_A)
    {
        marker_get(sel, &x, &z);
        px = x; pz = z + 2.2f;                  // stand just south of the marker, close enough for a sword swing
        if (px < -SPAN * 0.5f + 2) px = -SPAN * 0.5f + 2;
        if (px >  SPAN * 0.5f - 2) px =  SPAN * 0.5f - 2;
        if (pz < -SPAN * 0.5f + 2) pz = -SPAN * 0.5f + 2;
        if (pz >  SPAN * 0.5f - 2) pz =  SPAN * 0.5f - 2;
        py = ground(px, pz); vy = 0; onground = 1;
        yaw = atan2f(x - px, -(z - pz));
    }
    if (kh & KEY_LEFT) mx -= 1;
    if (kh & KEY_RIGHT) mx += 1;
    if (kh & KEY_UP) mz -= 1;
    if (kh & KEY_DOWN) mz += 1;
    if (mx != 0.0f || mz != 0.0f)
    {
        marker_get(sel, &x, &z);
        marker_set(sel, x + mx * 26.0f * dt, z + mz * 26.0f * dt);
    }
    if (pen && !pPen)
    {
        if (t.px >= 180 && t.px <= 252 && t.py >= 130 && t.py <= 143)
        { radius++; if (radius > 4) { radius = 1; coarseLod ^= 1; } }
        else if (t.px >= 180 && t.px <= 252 && t.py >= 146 && t.py <= 159) page_close();
        else if (t.px >= MAP_X && t.px < MAP_X + MAP_W && t.py >= MAP_Y && t.py < MAP_Y + MAP_H)
        {
            int best = -1, bd = 12 * 12;         // a tap picks the marker under the pen, then the pen drags it
            for (int s = 0; s < SEL_N; s++)
            {
                marker_get(s, &x, &z);
                int dx = map_sx(x) - t.px, dy = map_sy(z) - t.py, d = dx * dx + dy * dy;
                if (d < bd) { bd = d; best = s; }
            }
            if (best >= 0) { sel = best; pDrag = 1; }
        }
    }
    if (pen && pDrag && t.px >= MAP_X && t.px < MAP_X + MAP_W && t.py >= MAP_Y && t.py < MAP_Y + MAP_H)
        marker_set(sel, map_wx(t.px), map_wz(t.py));
    if (!pen) pDrag = 0;
    pPen = pen;
}

// ------------------------------------------------------------------ missions page
// The story on one screen: Ash's four missions, Stevie's four, and what Steve has become. Every row reads the same
// flag the world writes, so nothing here can disagree with the play state.
static void mission_page(void)
{
    char b[64];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              grn = RGB15(12, 26, 12) | BIT(15), pale = RGB15(22, 28, 31) | BIT(15),
              red = RGB15(28, 10, 8) | BIT(15);
    fbp = botb; draw_ui_bg();
    int act = story_act();
    text(6, 4, STORY_ACT[act], gold);
    frame_rect(200, 1, 52, 12, gold); text(214, 3, "CLOSE", wh);
    sprintf(b, "PLAYING: %s", hero ? "STEVIE" : "ASH"); text(6, 17, b, wh);
    sprintf(b, "VILLAIN: %s", HOLLOW_NAME);
    text(6, 27, b, (storyFlags & SF_HOLLOW_DEAD) ? grn : ((storyFlags & SF_HOLLOW_AWAKE) ? red : gr));
    sprintf(b, "STATE: %s", (storyFlags & SF_HOLLOW_DEAD) ? "DEFEATED - PEACE" : ((storyFlags & SF_HOLLOW_AWAKE) ? "AWAKENED - NORTH RING" : "DORMANT"));
    text(6, 37, b, (storyFlags & SF_HOLLOW_DEAD) ? grn : ((storyFlags & SF_HOLLOW_AWAKE) ? gold : gr));
    text(6, 50, "ASH", gold);
    for (int i = 0; i < ASH_N; i++)
    {
        text(14, 60 + i * 10, M_ASH[i], ashDone[i] ? grn : wh);
        text(208, 60 + i * 10, ashDone[i] ? "DONE" : "OPEN", ashDone[i] ? grn : gr);
    }
    text(6, 102, "STEVIE", red);
    if (!stevieUnlocked) text(14, 112, "LOCKED - FINISH ASH'S FOUR", gr);
    else for (int i = 0; i < STE_N; i++)
    {
        text(14, 112 + i * 10, M_STE[i], steDone[i] ? grn : wh);
        text(208, 112 + i * 10, steDone[i] ? "DONE" : "OPEN", steDone[i] ? grn : gr);
    }
    {
        int gdn = 0;
        for (int i = 0; i < 4; i++) if (guardianDone[i]) gdn++;
        sprintf(b, "GUARDIANS %d/%d  MEM %d/%d  TOKENS %d/%d", gdn, DUN_N, mem_count(), MEM_N, token_count(), REGION_N);
        text(6, 153, b, gold);
        int lm = latest_memory();
        if (lm >= 0) text(6, 163, MEM_TEXT[lm], pale);
        else text(6, 163, "EIGHT MEMORIES WAIT ON THE PLATEAU", gr);
    }
    text(6, 174, mission_now(), pale);
    text(6, 184, "SELECT CLOSES  -  TABS OPEN THIS PAGE", gr);
}

// ------------------------------------------------------------------ fight numbers page
// Every number the fight uses is on this page: Ash and the sword first, then all twelve numbers of the husk, the
// brute and the archer. UP/DOWN picks a row, LEFT/RIGHT changes the value (hold it for faster), B puts one row back,
// SELECT closes and writes the save. The page edits the same variables the fight reads, so a new number is in the
// next swing and nothing is copied on close. This is the studio's no-code rule for the engine: the game's numbers
// are a page, not a source file.
#define TUNE_FIGHT_N (PL_N + FOE_N * 12)
#define TUNE_HERO      (TUNE_FIGHT_N + MUS_N)   // 0 plays Ash, 1 plays Stevie once she is unlocked
#define TUNE_HORSE_PCT (TUNE_HERO + 1)          // journey % at which the wild horse lets you ride
#define TUNE_HORSE_SPD (TUNE_HERO + 2)          // horse riding speed
#define TUNE_G_HP      (TUNE_HERO + 3)          // Forest Guardian maximum health
#define TUNE_G_DMG     (TUNE_HERO + 4)          // Forest Guardian slam damage
#define TUNE_D_HP      (TUNE_HERO + 5)          // Desert Guardian maximum health
#define TUNE_D_DMG     (TUNE_HERO + 6)          // Desert Guardian slam damage
#define TUNE_S_HP      (TUNE_HERO + 7)          // Storm Guardian maximum health
#define TUNE_S_DMG     (TUNE_HERO + 8)          // Storm Guardian slam damage
#define TUNE_SKY_TIME  (TUNE_HERO + 9)          // 0 auto, 1 dawn, 2 day, 3 sunset, 4 night
#define TUNE_WEATHER   (TUNE_HERO + 10)         // 0 auto, 1 clear, 2 cloudy, 3 rain, 4 storm, 5 haze
#define TUNE_FOG       (TUNE_HERO + 11)         // distance haze percent
#define TUNE_SHRINE_STAM (TUNE_HERO + 12)       // stamina vessel per cleared shrine
#define TUNE_SHRINE_NEED (TUNE_HERO + 13)       // lit glyphs needed to open a shrine pad
#define TUNE_COOK_TIME (TUNE_HERO + 14)         // seconds to cook one dish
#define TUNE_REGROW    (TUNE_HERO + 15)         // seconds for a used ingredient to regrow
#define TUNE_DISH_CAP  (TUNE_HERO + 16)         // most dishes of one recipe kept at once
#define TUNE_CHEM_FIRE (TUNE_HERO + 17)         // fire status seconds
#define TUNE_CHEM_WATER (TUNE_HERO + 18)        // water status seconds
#define TUNE_CHEM_ICE  (TUNE_HERO + 19)         // ice status seconds
#define TUNE_CHEM_SHOCK (TUNE_HERO + 20)        // lightning status seconds
#define TUNE_CHEM_WIND (TUNE_HERO + 21)         // wind status seconds
#define TUNE_BURN_RATE (TUNE_HERO + 22)         // fire burn damage per second
#define TUNE_CAMP_REWARD (TUNE_HERO + 23)       // max HP from each camp chest
#define TUNE_HOLLOW_HP (TUNE_HERO + 24)         // Hollow King maximum health
#define TUNE_HOLLOW_DMG (TUNE_HERO + 25)        // Hollow King slam damage
#define TUNE_N         (TUNE_FIGHT_N + MUS_N + 26)   // fight, music, hero, horse, guardians, look, shrines, story
#define TUNE_ROWS    11
#ifndef TUNE_START
#define TUNE_START   0                      // test hook: -DTUNE_START=48 opens the page at the music rows
#endif
// Music rows: on/off, track, tempo, four volumes. They share the page with the fight numbers, so one page carries
// every number the game has.
static const float MUS_LO[MUS_N] = { 0, 0, 60, 0, 0, 0, 0, 0 };
static const float MUS_HI[MUS_N] = { 1, 2, 220, 127, 127, 127, 127, 127 };
static const float MUS_ST[MUS_N] = { 1, 1, 5, 8, 8, 8, 8, 8 };
static float musDef[MUS_N];
typedef struct { const char *name; float lo, hi, step; } PlField;
static const PlField PLF[PL_N] =
{
    { "LIGHT DAMAGE",  1, 99, 1 }, { "HEAVY DAMAGE", 1, 199, 1 },
    { "LIGHT REACH", 0.5f, 6, 0.5f }, { "HEAVY REACH", 0.5f, 6, 0.5f },
    { "LIGHT TIME", 0.1f, 2, 0.05f }, { "HEAVY TIME", 0.1f, 2, 0.05f },
    { "SWORD WEAR",    1, 200, 1 }, { "CHEST HEALTH", 0, 100, 5 },
    { "WALK SPEED",    1, 20, 1 }, { "RUN SPEED", 1, 30, 1 }, { "JUMP", 1, 20, 1 },
    { "STAMINA MAX",  10, 200, 10 }, { "SHIELD DRAIN", 0, 30, 1 },
};
typedef struct { int off; int isInt; float lo, hi, step; } FoeField;
static const FoeField FKF[12] =
{
    { offsetof(FoeKind, maxhp),  1,  10, 999,  10 },
    { offsetof(FoeKind, dmg),    1,   1, 99,   1 },
    { offsetof(FoeKind, sight),  0,   2, 40,   1 },
    { offsetof(FoeKind, patrol), 0,   0, 8,    0.5f },
    { offsetof(FoeKind, chase),  0, 0.5f, 14,  0.5f },
    { offsetof(FoeKind, strike), 0,   1, 6,    0.5f },
    { offsetof(FoeKind, scale),  0, 0.6f, 2.5f, 0.1f },
    { offsetof(FoeKind, rad),    0, 0.2f, 2,   0.1f },
    { offsetof(FoeKind, wind),   0, 0.1f, 3,   0.1f },
    { offsetof(FoeKind, wait),   0,   2, 30,   1 },
    { offsetof(FoeKind, rec),    0, 0.2f, 5,   0.2f },
    { offsetof(FoeKind, keep),   0,   0, 20,   1 },
};
static const char *const FKF_NAME[12] =
{
    "HP", "DAMAGE", "SIGHT", "PATROL", "CHASE", "STRIKE",
    "BODY", "RADIUS", "WIND-UP", "WAKE", "RECOVER", "KEEP",
};
static int tsel = TUNE_START, ttop = TUNE_START;

static float *pl_ptr(int i)
{
    static float *const P[PL_N] =
    {
        &lightDmg, &heavyDmg, &lightReach, &heavyReach, &lightTime, &heavyTime, &wearMax,
        &chestBonus, &walkSpd, &runSpd, &jumpV, &staminaMax, &shieldDrain,
    };
    return P[i];
}
static int tune_foe(int i) { return (i - PL_N) / 12; }
static int tune_field(int i) { return (i - PL_N) % 12; }
static float tune_get(int i)
{
    if (i == TUNE_SKY_TIME) return (float)lookTimeMode;
    if (i == TUNE_WEATHER) return (float)lookWxMode;
    if (i == TUNE_FOG) return (float)lookFogPct;
    if (i == TUNE_SHRINE_STAM) return shrineStamina;
    if (i == TUNE_SHRINE_NEED) return (float)shrineNeed;
    if (i == TUNE_COOK_TIME) return cookTime;
    if (i == TUNE_REGROW) return ingRegrow;
    if (i == TUNE_DISH_CAP) return (float)dishCap;
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) return chemT[1 + (i - TUNE_CHEM_FIRE)];
    if (i == TUNE_BURN_RATE) return chemBurnDps;
    if (i == TUNE_CAMP_REWARD) return campReward;
    if (i == TUNE_HERO) return (float)hero;
    if (i == TUNE_HORSE_PCT) return horsePct;
    if (i == TUNE_HORSE_SPD) return horseSpd;
    if (i == TUNE_G_HP) return guardHpMax[0];
    if (i == TUNE_G_DMG) return guardDmgMax[0];
    if (i == TUNE_D_HP) return guardHpMax[1];
    if (i == TUNE_D_DMG) return guardDmgMax[1];
    if (i == TUNE_S_HP) return guardHpMax[2];
    if (i == TUNE_S_DMG) return guardDmgMax[2];
    if (i == TUNE_HOLLOW_HP) return hollowHpMax;
    if (i == TUNE_HOLLOW_DMG) return hollowDmg;
    if (i >= TUNE_FIGHT_N) return music_get(i - TUNE_FIGHT_N);
    if (i < PL_N) return *pl_ptr(i);
    const FoeField *q = &FKF[tune_field(i)];
    char *b = (char *)&FK[tune_foe(i)] + q->off;
    return q->isInt ? (float)*(int *)b : *(float *)b;
}
static float tune_def(int i)
{
    if (i == TUNE_SKY_TIME) return 0.0f;
    if (i == TUNE_WEATHER) return 0.0f;
    if (i == TUNE_FOG) return 100.0f;
    if (i == TUNE_SHRINE_STAM) return 25.0f;
    if (i == TUNE_SHRINE_NEED) return (float)SHRINE_GLYPHS;
    if (i == TUNE_COOK_TIME) return 2.0f;
    if (i == TUNE_REGROW) return 60.0f;
    if (i == TUNE_DISH_CAP) return 3.0f;
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) return i == TUNE_CHEM_WATER ? 6.0f : (i == TUNE_CHEM_FIRE ? 4.0f : 3.0f);
    if (i == TUNE_BURN_RATE) return 4.0f;
    if (i == TUNE_CAMP_REWARD) return 20.0f;
    if (i == TUNE_HERO) return 0.0f;
    if (i == TUNE_HORSE_PCT) return 25.0f;
    if (i == TUNE_HORSE_SPD) return 13.0f;
    if (i == TUNE_G_HP) return G_HP_DEF;
    if (i == TUNE_G_DMG) return G_DMG_DEF;
    if (i == TUNE_D_HP) return D_HP_DEF;
    if (i == TUNE_D_DMG) return D_DMG_DEF;
    if (i == TUNE_S_HP) return S_HP_DEF;
    if (i == TUNE_S_DMG) return S_DMG_DEF;
    if (i == TUNE_HOLLOW_HP) return HOLLOW_HP_DEF;
    if (i == TUNE_HOLLOW_DMG) return HOLLOW_DMG_DEF;
    if (i >= TUNE_FIGHT_N) return musDef[i - TUNE_FIGHT_N];
    if (i < PL_N) return plDef[i];
    const FoeField *q = &FKF[tune_field(i)];
    const char *b = (const char *)&FK_DEF[tune_foe(i)] + q->off;
    return q->isInt ? (float)*(const int *)b : *(const float *)b;
}
static float tune_lo(int i)
{
    if (i == TUNE_SKY_TIME || i == TUNE_WEATHER) return 0.0f;
    if (i == TUNE_FOG) return 10.0f;
    if (i == TUNE_SHRINE_STAM) return 5.0f;
    if (i == TUNE_SHRINE_NEED) return 1.0f;
    if (i == TUNE_COOK_TIME) return 0.5f;
    if (i == TUNE_REGROW) return 10.0f;
    if (i == TUNE_DISH_CAP) return 1.0f;
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) return 1.0f;
    if (i == TUNE_BURN_RATE) return 1.0f;
    if (i == TUNE_CAMP_REWARD) return 5.0f;
    if (i == TUNE_HERO) return 0.0f;
    if (i == TUNE_HORSE_PCT) return 0.0f;
    if (i == TUNE_HORSE_SPD) return 4.0f;
    if (i == TUNE_G_HP || i == TUNE_D_HP || i == TUNE_S_HP) return 10.0f;
    if (i == TUNE_G_DMG || i == TUNE_D_DMG || i == TUNE_S_DMG) return 1.0f;
    if (i == TUNE_HOLLOW_HP) return 100.0f;
    if (i == TUNE_HOLLOW_DMG) return 5.0f;
    if (i >= TUNE_FIGHT_N) return MUS_LO[i - TUNE_FIGHT_N];
    return i < PL_N ? PLF[i].lo : FKF[tune_field(i)].lo;
}
static float tune_hi(int i)
{
    if (i == TUNE_SKY_TIME) return 4.0f;
    if (i == TUNE_WEATHER) return 5.0f;
    if (i == TUNE_FOG) return 150.0f;
    if (i == TUNE_SHRINE_STAM) return 100.0f;
    if (i == TUNE_SHRINE_NEED) return (float)SHRINE_GLYPHS;
    if (i == TUNE_COOK_TIME) return 4.0f;
    if (i == TUNE_REGROW) return 80.0f;
    if (i == TUNE_DISH_CAP) return 4.0f;
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) return 8.0f;
    if (i == TUNE_BURN_RATE) return 8.0f;
    if (i == TUNE_CAMP_REWARD) return 40.0f;
    if (i == TUNE_HERO) return 1.0f;
    if (i == TUNE_HORSE_PCT) return 100.0f;
    if (i == TUNE_HORSE_SPD) return 30.0f;
    if (i == TUNE_G_HP || i == TUNE_D_HP || i == TUNE_S_HP) return 999.0f;
    if (i == TUNE_G_DMG || i == TUNE_D_DMG || i == TUNE_S_DMG) return 60.0f;
    if (i == TUNE_HOLLOW_HP) return 600.0f;
    if (i == TUNE_HOLLOW_DMG) return 40.0f;
    if (i >= TUNE_FIGHT_N) return MUS_HI[i - TUNE_FIGHT_N];
    return i < PL_N ? PLF[i].hi : FKF[tune_field(i)].hi;
}
static float tune_step(int i)
{
    if (i == TUNE_SKY_TIME || i == TUNE_WEATHER) return 1.0f;
    if (i == TUNE_FOG) return 5.0f;
    if (i == TUNE_SHRINE_STAM) return 5.0f;
    if (i == TUNE_SHRINE_NEED) return 1.0f;
    if (i == TUNE_COOK_TIME) return 0.5f;
    if (i == TUNE_REGROW) return 10.0f;
    if (i == TUNE_DISH_CAP) return 1.0f;
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) return 1.0f;
    if (i == TUNE_BURN_RATE) return 1.0f;
    if (i == TUNE_CAMP_REWARD) return 5.0f;
    if (i == TUNE_HERO) return 1.0f;
    if (i == TUNE_HORSE_PCT) return 5.0f;
    if (i == TUNE_HORSE_SPD) return 1.0f;
    if (i == TUNE_G_HP || i == TUNE_D_HP || i == TUNE_S_HP) return 10.0f;
    if (i == TUNE_G_DMG || i == TUNE_D_DMG || i == TUNE_S_DMG) return 1.0f;
    if (i == TUNE_HOLLOW_HP) return 50.0f;
    if (i == TUNE_HOLLOW_DMG) return 5.0f;
    if (i >= TUNE_FIGHT_N) return MUS_ST[i - TUNE_FIGHT_N];
    return i < PL_N ? PLF[i].step : FKF[tune_field(i)].step;
}
static void tune_set(int i, float v)
{
    float lo = tune_lo(i), hi = tune_hi(i), st = tune_step(i);
    float n = (v - lo) / st;                    // snap to the step, so 0.05 steps do not drift or print 30.000001
    v = lo + (float)(int)(n < 0 ? n - 0.5f : n + 0.5f) * st;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    if (i == TUNE_SKY_TIME || i == TUNE_WEATHER || i == TUNE_FOG)
    {
        if (i == TUNE_SKY_TIME) lookTimeMode = (int)(v + 0.5f);
        else if (i == TUNE_WEATHER) lookWxMode = (int)(v + 0.5f);
        else lookFogPct = (int)(v + 0.5f);
        look_mode_changed();
        return;
    }
    if (i == TUNE_SHRINE_STAM) { shrineStamina = v; svDirty = 1; return; }
    if (i == TUNE_SHRINE_NEED) { shrineNeed = (int)(v + 0.5f); if (shrineNeed < 1) shrineNeed = 1; if (shrineNeed > SHRINE_GLYPHS) shrineNeed = SHRINE_GLYPHS; svDirty = 1; return; }
    if (i == TUNE_COOK_TIME) { cookTime = v; svDirty = 1; return; }
    if (i == TUNE_REGROW) { ingRegrow = v; svDirty = 1; return; }
    if (i == TUNE_DISH_CAP) { dishCap = (int)(v + 0.5f); if (dishCap < 1) dishCap = 1; if (dishCap > 4) dishCap = 4; svDirty = 1; return; }
    if (i >= TUNE_CHEM_FIRE && i <= TUNE_CHEM_WIND) { chemT[1 + (i - TUNE_CHEM_FIRE)] = v; svDirty = 1; return; }
    if (i == TUNE_BURN_RATE) { chemBurnDps = v; svDirty = 1; return; }
    if (i == TUNE_CAMP_REWARD) { campReward = v; svDirty = 1; return; }
    if (i == TUNE_HERO)
    {
        int h = v >= 1.0f;
        if (h && !stevieUnlocked) { h = 0; msg = "STEVIE UNLOCKS WHEN ASH FINISHES"; msgT = 3.0f; }
        else if (h != hero) { msg = h ? "STEVIE TAKES THE ROAD" : "ASH TAKES THE ROAD"; msgT = 2.6f; }
        hero = h; talkLine = 0; svDirty = 1;
        return;
    }
    if (i == TUNE_HORSE_PCT)
    {
        horsePct = v;
        if (!horseTamed && game_percent() >= (int)horsePct && !horseAnnounced)
        { horseAnnounced = 1; msg = "THE WILD HORSE WILL CARRY YOU NOW"; msgT = 3.2f; }
        svDirty = 1; return;
    }
    if (i == TUNE_HORSE_SPD) { horseSpd = v; svDirty = 1; return; }
    if (i == TUNE_G_HP || i == TUNE_D_HP || i == TUNE_S_HP)
    {
        int d = (i == TUNE_G_HP) ? 0 : (i == TUNE_D_HP ? 1 : 2);
        GuardState *gs = &guard[d];
        guardHpMax[d] = v;
        if (gs->state == GD_DORMANT) { gs->hp = (int)(guardHpMax[d] + 0.5f); if (gs->hp < 1) gs->hp = 1; }
        else if (gs->state != GD_CLEANSED && gs->hp > (int)guardHpMax[d]) gs->hp = (int)guardHpMax[d];
        svDirty = 1; return;
    }
    if (i == TUNE_G_DMG || i == TUNE_D_DMG || i == TUNE_S_DMG)
    { guardDmgMax[i == TUNE_G_DMG ? 0 : (i == TUNE_D_DMG ? 1 : 2)] = v; svDirty = 1; return; }
    if (i == TUNE_HOLLOW_HP)
    {
        hollowHpMax = v;
        if (hollowState == 0 || hollowState == 4) hollowHp = (int)(v + 0.5f);
        if (hollowHp > (int)(v + 0.5f)) hollowHp = (int)(v + 0.5f);
        svDirty = 1; return;
    }
    if (i == TUNE_HOLLOW_DMG) { hollowDmg = v; svDirty = 1; return; }
    if (i >= TUNE_FIGHT_N) { music_set(i - TUNE_FIGHT_N, v); svDirty = 1; return; }
    if (i < PL_N) *pl_ptr(i) = v;
    else
    {
        int f = tune_foe(i);
        const FoeField *q = &FKF[tune_field(i)];
        char *b = (char *)&FK[f] + q->off;
        if (q->isInt) *(int *)b = (int)(v + 0.5f); else *(float *)b = v;
        if (foe[f].hp > FK[f].maxhp) foe[f].hp = FK[f].maxhp;
    }
    if (stamina > staminaMax) stamina = staminaMax;
    if (dur > (int)wearMax) dur = (int)wearMax;
    svDirty = 1;
}
static void tune_nudge(int i, int dir) { tune_set(i, tune_get(i) + dir * tune_step(i)); }
static const char *tune_label(int i)
{
    static char b[32];
    if (i == TUNE_SKY_TIME) return "SKY TIME 0 AUTO";
    if (i == TUNE_WEATHER) return "WEATHER 0 AUTO";
    if (i == TUNE_FOG) return "FOG AMOUNT %";
    if (i == TUNE_SHRINE_STAM) return "SHRINE STAMINA +";
    if (i == TUNE_SHRINE_NEED) return "SHRINE GLYPHS NEEDED";
    if (i == TUNE_COOK_TIME) return "COOK TIME SEC";
    if (i == TUNE_REGROW) return "REGROW TIME SEC";
    if (i == TUNE_DISH_CAP) return "DISH CAP PER RECIPE";
    if (i == TUNE_CHEM_FIRE) return "FIRE STATUS SEC";
    if (i == TUNE_CHEM_WATER) return "WATER STATUS SEC";
    if (i == TUNE_CHEM_ICE) return "ICE STATUS SEC";
    if (i == TUNE_CHEM_SHOCK) return "SHOCK STATUS SEC";
    if (i == TUNE_CHEM_WIND) return "WIND STATUS SEC";
    if (i == TUNE_BURN_RATE) return "BURN DAMAGE PER SEC";
    if (i == TUNE_CAMP_REWARD) return "CAMP CHEST MAX HP";
    if (i == TUNE_HOLLOW_HP) return "HOLLOW KING HP";
    if (i == TUNE_HOLLOW_DMG) return "HOLLOW KING DAMAGE";
    if (i == TUNE_HERO) return "HERO 0 ASH 1 STEVIE";
    if (i == TUNE_HORSE_PCT) return "HORSE UNLOCK %";
    if (i == TUNE_HORSE_SPD) return "HORSE SPEED";
    if (i == TUNE_G_HP) return "FOREST GUARDIAN HP";
    if (i == TUNE_G_DMG) return "FOREST GUARDIAN DAMAGE";
    if (i == TUNE_D_HP) return "DESERT GUARDIAN HP";
    if (i == TUNE_D_DMG) return "DESERT GUARDIAN DAMAGE";
    if (i == TUNE_S_HP) return "STORM GUARDIAN HP";
    if (i == TUNE_S_DMG) return "STORM GUARDIAN DAMAGE";
    if (i >= TUNE_FIGHT_N) return music_row(i - TUNE_FIGHT_N);
    if (i < PL_N) return PLF[i].name;
    sprintf(b, "%s %s", FK_DEF[tune_foe(i)].name, FKF_NAME[tune_field(i)]);
    return b;
}
static void tune_value(char *b, int i)
{
    if (i == TUNE_SKY_TIME)
    {
        static const char *const nm[5] = { "AUTO", "DAWN", "DAY", "SUNSET", "NIGHT" };
        strcpy(b, nm[lookTimeMode]); return;
    }
    if (i == TUNE_WEATHER)
    {
        static const char *const nm[6] = { "AUTO", "CLEAR", "CLOUDY", "RAIN", "STORM", "HAZE" };
        strcpy(b, nm[lookWxMode]); return;
    }
    if (i == TUNE_FOG) { sprintf(b, "%d%%", lookFogPct); return; }
    float v = tune_get(i), st = tune_step(i);
    if (st >= 1.0f) sprintf(b, "%d", (int)(v + (v < 0 ? -0.5f : 0.5f)));
    else if (st >= 0.1f) sprintf(b, "%.1f", v);
    else sprintf(b, "%.2f", v);
}
static void tune_input(float dt, u32 kh, u32 kd)
{
    static int tdir, vdirWas; static float thold, tacc, vhold, vacc;
    int vdir = (kh & KEY_UP) ? -1 : ((kh & KEY_DOWN) ? 1 : 0);
    if (vdir == 0) { vdirWas = 0; vhold = 0.0f; vacc = 0.0f; }
    else if (vdir != vdirWas)
    {
        vdirWas = vdir; vhold = 0.0f; vacc = 0.0f;
        tsel += vdir; if (tsel < 0) tsel = TUNE_N - 1; if (tsel >= TUNE_N) tsel = 0;
    }
    else
    {
        vhold += dt;
        if (vhold > 0.35f)
        {
            vacc += dt;
            while (vacc > 0.05f)
            {
                vacc -= 0.05f;
                tsel += vdir; if (tsel < 0) tsel = TUNE_N - 1; if (tsel >= TUNE_N) tsel = 0;
            }
        }
    }
    if (kd & KEY_B)
    {
        tune_set(tsel, tune_def(tsel));
        if (tsel >= PL_N && tsel < TUNE_FIGHT_N) foe[tune_foe(tsel)].hp = FK[tune_foe(tsel)].maxhp;
    }
    int dir = (kh & KEY_LEFT) ? -1 : ((kh & KEY_RIGHT) ? 1 : 0);
    if (dir == 0) { tdir = 0; thold = 0.0f; tacc = 0.0f; }
    else if (dir != tdir) { tdir = dir; thold = 0.0f; tacc = 0.0f; tune_nudge(tsel, dir); }
    else
    {
        thold += dt;
        if (thold > 0.40f)
        {
            tacc += dt;
            while (tacc > 0.06f) { tacc -= 0.06f; tune_nudge(tsel, dir); }
        }
    }
    if (tsel < ttop) ttop = tsel;
    if (tsel >= ttop + TUNE_ROWS) ttop = tsel - TUNE_ROWS + 1;
    if (ttop > TUNE_N - TUNE_ROWS) ttop = TUNE_N - TUNE_ROWS;
    if (ttop < 0) ttop = 0;
}
static void tune_page(void)
{
    char b[40];
    const u16 bg = RGB15(2, 2, 4) | BIT(15), wh = RGB15(28, 28, 30) | BIT(15),
              gr = RGB15(15, 16, 18) | BIT(15), gold = RGB15(28, 22, 8) | BIT(15),
              red = RGB15(28, 8, 8) | BIT(15), bar = RGB15(9, 12, 9) | BIT(15);
    fbp = botb; draw_ui_bg();
    text(6, 3, "GAME NUMBERS - SELECT SAVES", gold);
    frame_rect(200, 1, 52, 12, gold); text(214, 3, "CLOSE", wh);
    text(6, 13, "UP/DOWN PICK  LEFT/RIGHT CHANGE  B DEFAULT", gr);
    for (int r = 0; r < TUNE_ROWS; r++)
    {
        int i = ttop + r;
        if (i >= TUNE_N) break;
        int y = 25 + r * 12;
        if (i == tsel)
        {
            rect(2, y - 2, 252, 11, RGB15(11, 13, 9) | BIT(15));
            rect(2, y - 2, 2, 11, gold);
        }
        text(8, y, tune_label(i), i == tsel ? wh : gr);
        tune_value(b, i);
        text(200, y, b, i == tsel ? gold : wh);
    }
    rect(246, 25, 3, TUNE_ROWS * 12 - 2, bar);
    {
        int h = (TUNE_ROWS * 12 - 2) * TUNE_ROWS / TUNE_N;
        int y = 25 + (TUNE_ROWS * 12 - 2 - h) * ttop / (TUNE_N - TUNE_ROWS > 0 ? TUNE_N - TUNE_ROWS : 1);
        rect(246, y, 3, h < 3 ? 3 : h, wh);
    }
    if (svType > 0) { sprintf(b, "CHIP %d SLOT %d SAVES", svType, activeSlot + 1); text(6, 162, b, gr); }
    else { sprintf(b, "NO CHIP - SLOTS WORK THIS RUN ONLY"); text(6, 162, b, red); }
    if (svMsg && svMsgT > 0.0f) text(6, 172, svMsg, gold);
    else
    {
        sprintf(b, "%s BAR %d STEP %d  MUSIC %s", music_track_name(), music_bar(), music_step(), music_playing() ? "ON" : "OFF");
        text(6, 172, b, gr);
    }
    sprintf(b, "ROW %d OF %d", tsel + 1, TUNE_N);
    text(6, 182, b, gr);
}

// ------------------------------------------------------------------ save file: shared settings + three slots
// The cartridge EEPROM holds a shared settings record (layout, numbers, landmarks, horse settings) and three 96-byte
// save slots. A 512-byte (4 Kbit) chip holds all 224 + 3 x 96 = 512 bytes; a 64 Kbit chip uses 128-byte aligned pages
// at 1024, 1152 and 1280. Each record has its magic and checksum, so a blank or damaged save is ignored. When the
// emulator has no chip, the same slots live in RAM for the current run (menu save/load still works, power-off does not).
// An old single-record STV4 save is read once and moved into slot 1 in the new format.
#define SV_SET_MAGIC  0x35535453u      // "STS5"
#define SV_SLOT_MAGIC 0x36544C53u      // "SLT6" (story flags + boss numbers)
#define SV_SLOT_MAGIC_OLD 0x35544C53u  // "SLT5" (old saves still load)
#define SV_SET        224
#define SV_SLOT       96
#define SV_SLOTS      3
#define SV_MAGIC_OLD  0x34565453u      // "STV4"
static u8 ramSet[SV_SET];
static int ramSetOK;
static u8 ramSlot[SV_SLOTS][SV_SLOT];
static int ramSlotOK[SV_SLOTS];

typedef struct
{
    u32 magic, crc;
    float spawn[2];
    float post[FOE_N][FOE_POSTS][2];
    float pill[4][2];
    float chestx, chestz;
    float pl[PL_N];
    float fk[FOE_N][12];
    float mus[MUS_N];
    float land[3][3];
    float story[26];
} OldSave;

static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
static void w16b(u8 *p, u16 v) { p[0] = (u8)(v & 255); p[1] = (u8)(v >> 8); }
static void ws16b(u8 *p, int v) { if (v < -32768) v = -32768; if (v > 32767) v = 32767; w16b(p, (u16)(s16)v); }
static void w32b(u8 *p, u32 v) { p[0] = v & 255; p[1] = (v >> 8) & 255; p[2] = (v >> 16) & 255; p[3] = (v >> 24) & 255; }
static u16 r16b(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static int rs16b(const u8 *p) { return (s16)r16b(p); }
static u32 r32b(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static int f2scale(float v, int mul) { return (int)(v * (float)mul + (v < 0 ? -0.5f : 0.5f)); }
static float dm2f(int v) { return (float)v / 10.0f; }
static u32 sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }
static u32 sv_slot_addr(int i, int t) { return (t == 2 || t == 3) ? (u32)(1024 + i * 128) : (u32)(SV_SET + i * SV_SLOT); }
static void chip_read(int t, u32 addr, u8 *buf, u32 len)
{
    u32 unit = sv_unit(t), n = ((len + unit - 1) / unit) * unit;
    memset(buf, 0, n);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(addr + a, buf + a, unit, t);
}
static int chip_write(int t, u32 addr, const u8 *buf, u32 len, int erase)
{
    u32 unit = sv_unit(t), n = ((len + unit - 1) / unit) * unit;
    u8 tmp[256], back[256];
    if (n > sizeof tmp) return 0;
    memset(tmp, 0, sizeof tmp); memcpy(tmp, buf, len);
    if (erase && t == 3) { cardEepromSectorErase(0); for (int i = 0; i < 3; i++) swiWaitForVBlank(); }
    for (u32 a = 0; a < n; a += unit) cardWriteEeprom(addr + a, tmp + a, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(back, 0, sizeof back);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(addr + a, back + a, unit, t);
    return memcmp(back, tmp, n) == 0;
}
static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x53, 0x54, 0x56, 0x31, 0xA5, 0x5A, 0x11, 0x22 };
    static u8 w[256], back[256];
    u32 unit = sv_unit(t), at = (t == 1 ? 512u : 8192u) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8);
    memset(back, 0, sizeof back);
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return memcmp(back, pat, 8) ? 0 : t;
}
static int sv_type(void)
{
    if (svType != -2) return svType;
    svType = cardEepromGetType();
    if (svType > 0) return svType;
    svType = -1;
    if (sv_probe(2)) { svType = 2; return svType; }
    if (sv_probe(1)) { svType = 1; return svType; }
    return svType;
}

static void settings_pack(u8 *buf)
{
    int p;
    memset(buf, 0, SV_SET);
    w32b(buf, SV_SET_MAGIC);
    w16b(buf + 8, 1);
    buf[10] = (u8)(activeSlot < 0 ? 0 : activeSlot);
    ws16b(buf + 12, f2scale(spawnX, 10)); ws16b(buf + 14, f2scale(spawnZ, 10));
    p = 16;
    for (int f = 0; f < FOE_N; f++) for (int q = 0; q < FOE_POSTS; q++)
    { ws16b(buf + p, f2scale(POST[f][q][0], 10)); ws16b(buf + p + 2, f2scale(POST[f][q][1], 10)); p += 4; }
    for (int i = 0; i < 4; i++)
    { ws16b(buf + p, f2scale(PILL[i].x, 10)); ws16b(buf + p + 2, f2scale(PILL[i].z, 10)); p += 4; }
    ws16b(buf + 68, f2scale(chest.x, 10)); ws16b(buf + 70, f2scale(chest.z, 10));
    p = 72;
    for (int i = 0; i < PL_N; i++) { ws16b(buf + p, f2scale(*pl_ptr(i), 100)); p += 2; }
    for (int f = 0; f < FOE_N; f++) for (int k = 0; k < 12; k++)
    { ws16b(buf + p, f2scale(tune_get(PL_N + f * 12 + k), 10)); p += 2; }
    for (int i = 0; i < MUS_N; i++)
    { ws16b(buf + p, (int)(music_get(i) + (music_get(i) < 0 ? -0.5f : 0.5f))); p += 2; }
    ws16b(buf + 186, f2scale(horsePct, 10)); ws16b(buf + 188, f2scale(horseSpd, 100));
    ws16b(buf + 190, f2scale(fire.x, 10)); ws16b(buf + 192, f2scale(fire.z, 10));
    ws16b(buf + 194, f2scale(tower.x, 10)); ws16b(buf + 196, f2scale(tower.z, 10));
    p = 198;
    for (int i = 0; i < SHRINE_N; i++)
    { ws16b(buf + p, f2scale(shrine[i].x, 10)); ws16b(buf + p + 2, f2scale(shrine[i].z, 10)); p += 4; }
    ws16b(buf + 214, f2scale(guardHpMax[0], 10)); ws16b(buf + 216, f2scale(guardDmgMax[0], 10));
    ws16b(buf + 218, f2scale(guardHpMax[1], 10)); ws16b(buf + 220, f2scale(guardDmgMax[1], 10));
    ws16b(buf + 222, f2scale(guardHpMax[2], 10)); buf[11] = (u8)(int)(guardDmgMax[2] + 0.5f);
    w32b(buf + 4, sv_crc(buf + 8, SV_SET - 8));
}
static int settings_unpack(const u8 *buf)
{
    if (r32b(buf) != SV_SET_MAGIC || r32b(buf + 4) != sv_crc(buf + 8, SV_SET - 8)) return 0;
    activeSlot = buf[10]; if (activeSlot > 2) activeSlot = 0;
    spawnX = dm2f(rs16b(buf + 12)); spawnZ = dm2f(rs16b(buf + 14));
    int p = 16;
    for (int f = 0; f < FOE_N; f++) for (int q = 0; q < FOE_POSTS; q++)
    { POST[f][q][0] = dm2f(rs16b(buf + p)); POST[f][q][1] = dm2f(rs16b(buf + p + 2)); p += 4; }
    for (int i = 0; i < 4; i++)
    { PILL[i].x = dm2f(rs16b(buf + p)); PILL[i].z = dm2f(rs16b(buf + p + 2)); p += 4; }
    chest.x = dm2f(rs16b(buf + 68)); chest.z = dm2f(rs16b(buf + 70));
    p = 72;
    for (int i = 0; i < PL_N; i++) { *pl_ptr(i) = (float)rs16b(buf + p) / 100.0f; p += 2; }
    if (*pl_ptr(11) < 10.0f) *pl_ptr(11) = 10.0f;
    for (int f = 0; f < FOE_N; f++) for (int k = 0; k < 12; k++)
    {
        const FoeField *q = &FKF[k];
        char *b = (char *)&FK[f] + q->off;
        float v = (float)rs16b(buf + p) / 10.0f; p += 2;
        if (q->isInt) *(int *)b = (int)(v + 0.5f); else *(float *)b = v;
    }
    for (int i = 0; i < MUS_N; i++) { music_set(i, (float)rs16b(buf + p)); p += 2; }
    horsePct = (float)rs16b(buf + 186) / 10.0f; horseSpd = (float)rs16b(buf + 188) / 100.0f;
    if (horseSpd < 4.0f) horseSpd = 4.0f;
    fire.x = dm2f(rs16b(buf + 190)); fire.z = dm2f(rs16b(buf + 192));
    tower.x = dm2f(rs16b(buf + 194)); tower.z = dm2f(rs16b(buf + 196));
    p = 198;
    for (int i = 0; i < SHRINE_N; i++)
    { shrine[i].x = dm2f(rs16b(buf + p)); shrine[i].z = dm2f(rs16b(buf + p + 2)); p += 4; }
    guardHpMax[0] = (float)rs16b(buf + 214) / 10.0f; if (guardHpMax[0] < 1.0f) guardHpMax[0] = G_HP_DEF;
    guardDmgMax[0] = (float)rs16b(buf + 216) / 10.0f; if (guardDmgMax[0] < 1.0f) guardDmgMax[0] = G_DMG_DEF;
    guardHpMax[1] = (float)rs16b(buf + 218) / 10.0f; if (guardHpMax[1] < 1.0f) guardHpMax[1] = D_HP_DEF;
    guardDmgMax[1] = (float)rs16b(buf + 220) / 10.0f; if (guardDmgMax[1] < 1.0f) guardDmgMax[1] = D_DMG_DEF;
    guardHpMax[2] = (float)rs16b(buf + 222) / 10.0f; if (guardHpMax[2] < 1.0f) guardHpMax[2] = S_HP_DEF;
    guardDmgMax[2] = buf[11] > 0 ? (float)buf[11] : S_DMG_DEF; if (guardDmgMax[2] > 60.0f) guardDmgMax[2] = 60.0f;
    svDirty = 0;
    return 1;
}
static int slot_ok(const u8 *buf)
{
    u32 m = r32b(buf);
    return (m == SV_SLOT_MAGIC || m == SV_SLOT_MAGIC_OLD) && (u16)(sv_crc(buf + 8, SV_SLOT - 8) & 0xFFFFu) == r16b(buf + 4);
}
static u32 tune_pack_slot(void)
{
    int cook = (int)((cookTime - 0.5f) / 0.5f + 0.5f); if (cook < 0) cook = 0; if (cook > 7) cook = 7;
    int regrow = (int)((ingRegrow - 10.0f) / 10.0f + 0.5f); if (regrow < 0) regrow = 0; if (regrow > 7) regrow = 7;
    int dish = dishCap - 1; if (dish < 0) dish = 0; if (dish > 3) dish = 3;
    u32 p = (u32)cook | ((u32)regrow << 3) | ((u32)dish << 6);
    int sh = 8;
    for (int e = 1; e <= 5; e++)
    {
        int c = (int)(chemT[e] - 1.0f + 0.5f); if (c < 0) c = 0; if (c > 7) c = 7;
        p |= (u32)c << sh; sh += 3;
    }
    int burn = (int)(chemBurnDps - 1.0f + 0.5f); if (burn < 0) burn = 0; if (burn > 7) burn = 7;
    p |= (u32)burn << 23;
    int camp = (int)((campReward - 5.0f) / 5.0f + 0.5f); if (camp < 0) camp = 0; if (camp > 7) camp = 7;
    p |= (u32)camp << 26;
    p |= 1u << 31;                       // flag: new TUNE values present (old saves load defaults)
    return p;
}
static void slot_pack(u8 *buf)
{
    memset(buf, 0, SV_SLOT);
    w32b(buf, SV_SLOT_MAGIC);
    w32b(buf + 8, playFrames);
    int stamIdx = (int)(shrineStamina / 5.0f + 0.5f);      // 5..100 in steps of 5 -> 1..20 (0 = default 25)
    if (stamIdx < 1) stamIdx = 5; if (stamIdx > 20) stamIdx = 20;
    int needCode = shrineNeed == 1 ? 1 : (shrineNeed == 2 ? 2 : 0);   // 0 = 3 glyphs (old saves load 3)
    u8 f0 = (u8)((hero ? 1 : 0) | (stevieUnlocked ? 2 : 0) | (stevieAllDone ? 4 : 0) |
                 ((ghostStage & 3) << 3) | (slate ? 32 : 0) | (horseTamed ? 64 : 0) | ((stamIdx & 1) << 7));
    u8 f1 = (u8)((ashDone[0] ? 1 : 0) | (ashDone[1] ? 2 : 0) | (ashDone[2] ? 4 : 0) | (ashDone[3] ? 8 : 0) |
                 (chest.open ? 16 : 0) | (tower.done ? 32 : 0) | ((needCode & 3) << 6));
    u8 f2x = 0; (void)f2x;
    u8 f2 = (u8)((steDone[0] ? 1 : 0) | (steDone[1] ? 2 : 0) | (steDone[2] ? 4 : 0) | (steDone[3] ? 8 : 0) |
                 (lantern.found ? 16 : 0) | (coat.found ? 32 : 0) | (letter.found ? 64 : 0) | (((stamIdx >> 1) & 1) << 7));
    u8 f3 = (u8)((kindKilled[0] ? 1 : 0) | (kindKilled[1] ? 2 : 0) | (kindKilled[2] ? 4 : 0));
    f3 |= (u8)((swordElem & 7) << 3);              // bits 3-5: sword element, bits 6-7: shrine stamina bits 2-3
    f3 |= (u8)(((stamIdx >> 2) & 3) << 6);
    u8 f4 = 0; for (int i = 0; i < SHRINE_N; i++) if (shrine[i].done) f4 |= (u8)(1 << i);
    for (int g = 0; g < SHRINE_GLYPHS; g++) if (shrineGlyph[0][g]) f4 |= (u8)(1 << (4 + g));   // bits 4-6: shrine 1 glyphs
    f4 |= (u8)(((stamIdx >> 4) & 1) << 7);
    buf[12] = f0; buf[13] = f1; buf[14] = f2; buf[15] = f3; buf[16] = f4; buf[17] = memoryMask;
    buf[18] = (u8)dur; buf[19] = regionMask;
    {
        int hpCode = (int)((hollowHpMax - 100.0f) / 50.0f + 0.5f); if (hpCode < 0) hpCode = 0; if (hpCode > 10) hpCode = 10;
        int dmgCode = (int)((hollowDmg - 5.0f) / 5.0f + 0.5f); if (dmgCode < 0) dmgCode = 0; if (dmgCode > 7) dmgCode = 7;
        u16 mh = (u16)(f2scale(maxhp, 10) & 0x0FFF) | (u16)((storyFlags & 0x0F) << 12);
        u16 hh = (u16)(f2scale(hp, 10) & 0x0FFF) | (u16)(((storyFlags >> 4) & 1) << 12) | (u16)(dmgCode << 13);
        w16b(buf + 20, mh); w16b(buf + 22, hh);
    }
    buf[24] = 0; buf[25] = tokenMask;      // byte 24: packed new TUNE values (see tune_pack_slot)
    ws16b(buf + 26, f2scale(ghostX, 10)); ws16b(buf + 28, f2scale(ghostZ, 10));
    ws16b(buf + 30, f2scale(lantern.x, 10)); ws16b(buf + 32, f2scale(lantern.z, 10));
    ws16b(buf + 34, f2scale(coat.x, 10)); ws16b(buf + 36, f2scale(coat.z, 10));
    ws16b(buf + 38, f2scale(letter.x, 10)); ws16b(buf + 40, f2scale(letter.z, 10));
    ws16b(buf + 42, f2scale(horseX, 10)); ws16b(buf + 44, f2scale(horseZ, 10));
    ws16b(buf + 46, f2scale(horseYaw, 100));
    for (int i = 0; i < GRID * GRID; i++) if (explored[i]) buf[48 + i / 8] |= (u8)(1 << (i % 8));
    buf[80] = (u8)((guardianDone[0] ? 1 : 0) | (guardianDone[1] ? 2 : 0) | (guardianDone[2] ? 4 : 0) | (guardianDone[3] ? 8 : 0));
    for (int c = 0; c < CAMP_N; c++) if (campCleared[c]) buf[80] |= (u8)(1 << (4 + c));   // byte 80 bits 4-6: camp cleared
    buf[81] = (u8)((runeLit[0][0] ? 1 : 0) | (runeLit[0][1] ? 2 : 0) | (runeLit[0][2] ? 4 : 0));
    if (campChest[0]) buf[81] |= (u8)(1 << 6);                    // byte 81 bits 6-7: camp chest 1-2
    if (campChest[1]) buf[81] |= (u8)(1 << 7);
    buf[84] = (u8)((runeLit[1][0] ? 1 : 0) | (runeLit[1][1] ? 2 : 0) | (runeLit[1][2] ? 4 : 0));
    if (campChest[2]) buf[84] |= (u8)(1 << 6);                    // byte 84 bit 6: camp chest 3
    buf[85] = (u8)((runeLit[2][0] ? 1 : 0) | (runeLit[2][1] ? 2 : 0) | (runeLit[2][2] ? 4 : 0));
    for (int g = 0; g < SHRINE_GLYPHS; g++)
    {
        if (shrineGlyph[1][g]) buf[81] |= (u8)(1 << (3 + g));     // shrine 2 glyphs
        if (shrineGlyph[2][g]) buf[84] |= (u8)(1 << (3 + g));     // shrine 3 glyphs
        if (shrineGlyph[3][g]) buf[85] |= (u8)(1 << (3 + g));     // shrine 4 glyphs
    }
    {
        int hpCode = (int)((hollowHpMax - 100.0f) / 50.0f + 0.5f); if (hpCode < 0) hpCode = 0; if (hpCode > 10) hpCode = 10;
        w16b(buf + 82, (u16)(f2scale(staminaMax, 10) & 0x07FF) | (u16)(hpCode << 11));
    }
    u32 tp = tune_pack_slot();
    buf[24] = (u8)(tp & 0xFF);
    buf[80] |= (u8)(((tp >> 23) & 1) << 7);
    buf[84] |= (u8)(((tp >> 24) & 1) << 7);
    buf[85] |= (u8)(((tp >> 25) & 3) << 6);
    buf[86] = (u8)((lookTimeMode & 7) | (((tp >> 8) & 0x1F) << 3));
    buf[87] = (u8)((lookWxMode & 7) | (((tp >> 13) & 0x1F) << 3));
    buf[88] = (u8)lookFogPct;
    buf[89] = (u8)((lookWx & 7) | (((tp >> 18) & 0x1F) << 3));
    w16b(buf + 90, (u16)(lookDay * 1000.0f + 500.0f));
    buf[91] |= (u8)(((tp >> 29) & 7) << 5);
    {
        u32 ingPack = 0;                       // bytes 92-95: 6 ingredient states (2 bits) + 6 dish counts (3 bits)
        for (int i = 0; i < ING_N; i++) ingPack |= (u32)(ingState[i] & 3) << (i * 2);
        for (int r = 0; r < REC_N; r++) ingPack |= (u32)(dishCount[r] & 7) << (12 + r * 3);
        ingPack |= ((tp >> 27) & 3) << 30;     // bits 30-31: two more new TUNE bits
        w32b(buf + 92, ingPack);
    }
    w16b(buf + 4, (u16)(sv_crc(buf + 8, SV_SLOT - 8) & 0xFFFFu));
}
static void slot_summary(int i, const u8 *buf)
{
    SlotInfo *si = &slotInfo[i];
    memset(si, 0, sizeof *si);
    if (!slot_ok(buf)) return;
    u8 f0 = buf[12], f1 = buf[13], f2 = buf[14], f3 = buf[15], f4 = buf[16], mem = buf[17], gdn = buf[80];
    si->valid = 1; si->hero = f0 & 1; si->slate = (f0 >> 5) & 1; si->horse = (f0 >> 6) & 1;
    si->ending = (r32b(buf) == SV_SLOT_MAGIC) && ((r16b(buf + 22) >> 12) & 1);
    si->frames = r32b(buf + 8);
    int p = 0;
    if (si->slate) p += 5;
    if (f1 & 16) p += 8;
    for (int k = 0; k < SHRINE_N; k++) if ((f4 >> k) & 1) { p += 4; si->shrines++; }
    if (f1 & 32) p += 8;
    for (int k = 0; k < FOE_N; k++) if ((f3 >> k) & 1) p += 3;
    if ((f0 >> 1) & 1) p += 8;
    for (int k = 0; k < STE_N; k++) if ((f2 >> k) & 1) p += 6;
    if ((f0 >> 2) & 1) p += 4;
    for (int d = 0; d < DUN_N; d++) if ((gdn >> d) & 1) { p += 5; si->guardians++; }
    for (int k = 0; k < MEM_N; k++) if ((mem >> k) & 1) { p++; si->memories++; }
    if (p > 100) p = 100;
    si->pct = p;
}
static void slot_unpack(const u8 *buf)
{
    int newFmt = r32b(buf) == SV_SLOT_MAGIC;
    playFrames = r32b(buf + 8);
    u8 f0 = buf[12], f1 = buf[13], f2 = buf[14], f3 = buf[15], f4 = buf[16];
    hero = f0 & 1;
    stevieUnlocked = (f0 >> 1) & 1; stevieAllDone = (f0 >> 2) & 1;
    ghostStage = (f0 >> 3) & 3; slate = (f0 >> 5) & 1; horseTamed = (f0 >> 6) & 1;
    {
        int code = (f1 >> 6) & 3;
        shrineNeed = code == 1 ? 1 : (code == 2 ? 2 : SHRINE_GLYPHS);
        int stamIdx = ((f0 >> 7) & 1) | (((f2 >> 7) & 1) << 1) | (((f3 >> 6) & 3) << 2) | (((f4 >> 7) & 1) << 4);
        shrineStamina = stamIdx >= 1 && stamIdx <= 20 ? 5.0f * (float)stamIdx : 25.0f;
    }
    for (int s = 0; s < SHRINE_N; s++) for (int g = 0; g < SHRINE_GLYPHS; g++) shrineGlyph[s][g] = 0;
    for (int g = 0; g < SHRINE_GLYPHS; g++)
    {
        if ((f4 >> (4 + g)) & 1) shrineGlyph[0][g] = 1;
        if ((buf[81] >> (3 + g)) & 1) shrineGlyph[1][g] = 1;
        if ((buf[84] >> (3 + g)) & 1) shrineGlyph[2][g] = 1;
        if ((buf[85] >> (3 + g)) & 1) shrineGlyph[3][g] = 1;
    }
    for (int i = 0; i < ASH_N; i++) ashDone[i] = (f1 >> i) & 1;
    chest.open = (f1 >> 4) & 1; chest.t = chest.open ? 1.0f : 0.0f;
    tower.done = (f1 >> 5) & 1;
    for (int i = 0; i < STE_N; i++) steDone[i] = (f2 >> i) & 1;
    lantern.found = (f2 >> 4) & 1; coat.found = (f2 >> 5) & 1; letter.found = (f2 >> 6) & 1;
    for (int i = 0; i < FOE_N; i++) kindKilled[i] = (f3 >> i) & 1;
    swordElem = (f3 >> 3) & 7; if (swordElem > ELEM_WIND) swordElem = ELEM_NONE;
    {
        u32 ingPack = r32b(buf + 92);
        for (int i = 0; i < ING_N; i++)
        {
            ingState[i] = (u8)((ingPack >> (i * 2)) & 3);
            if (ingState[i] > ING_USED) ingState[i] = ING_READY;
            ingT[i] = 0.0f;
        }
        for (int r = 0; r < REC_N; r++) dishCount[r] = (u8)((ingPack >> (12 + r * 3)) & 7);
    }
    coldShieldT = 0.0f;
    for (int i = 0; i < SHRINE_N; i++) shrine[i].done = (f4 >> i) & 1;
    memoryMask = buf[17];
    for (int i = 0; i < 4; i++) guardianDone[i] = (buf[80] >> i) & 1;
    for (int c = 0; c < CAMP_N; c++) campCleared[c] = (buf[80] >> (4 + c)) & 1;
    campChest[0] = (buf[81] >> 6) & 1; campChest[1] = (buf[81] >> 7) & 1; campChest[2] = (buf[84] >> 6) & 1;
    for (int i = 0; i < RUNE_N; i++) runeLit[0][i] = (buf[81] >> i) & 1;
    for (int i = 0; i < RUNE_N; i++) runeLit[1][i] = (buf[84] >> i) & 1;
    for (int i = 0; i < RUNE_N; i++) runeLit[2][i] = (buf[85] >> i) & 1;
    lookTimeMode = buf[86] & 7; if (lookTimeMode > 4) lookTimeMode = 0;
    lookWxMode = buf[87] & 7; if (lookWxMode > 5) lookWxMode = 0;
    lookFogPct = buf[88]; if (lookFogPct < 10) lookFogPct = 100; if (lookFogPct > 150) lookFogPct = 150;
    lookWx = buf[89] & 7; if (lookWx > 4) lookWx = 0;
    lookWxPrev = lookWx; lookWxFade = 1.0f;
    lookDay = ((float)(r16b(buf + 90) & 0x1FFF) - 500.0f) / 1000.0f;
    if (lookDay < -0.01f || lookDay >= 4.0f) lookDay = 1.0f;
    {
        u32 tp = (u32)buf[24] | (((u32)(buf[86] >> 3) & 0x1F) << 8) | (((u32)(buf[87] >> 3) & 0x1F) << 13) |
                 (((u32)(buf[89] >> 3) & 0x1F) << 18) | (((u32)(buf[80] >> 7) & 1) << 23) |
                 (((u32)(buf[84] >> 7) & 1) << 24) | (((u32)(buf[85] >> 6) & 3) << 25) |
                 (((r32b(buf + 92) >> 30) & 3) << 27) | (((u32)(buf[91] >> 5) & 7) << 29);
        if (tp & (1u << 31))
        {
            cookTime = 0.5f + 0.5f * (float)(tp & 7);
            ingRegrow = 10.0f + 10.0f * (float)((tp >> 3) & 7);
            dishCap = 1 + (int)((tp >> 6) & 3);
            for (int e = 1; e <= 5; e++) chemT[e] = 1.0f + (float)((tp >> (8 + (e - 1) * 3)) & 7);
            chemBurnDps = 1.0f + (float)((tp >> 23) & 7);
            campReward = 5.0f + 5.0f * (float)((tp >> 26) & 7);
        }
        else
        {
            cookTime = 2.0f; ingRegrow = 60.0f; dishCap = 3;
            chemT[1] = 4.0f; chemT[2] = 6.0f; chemT[3] = 3.0f; chemT[4] = 3.0f; chemT[5] = 3.0f;
            chemBurnDps = 4.0f; campReward = 20.0f;
        }
    }
    lookFlashT = 0.0f; lookFlash = 0.0f; lookWetWarned = 0;
    dur = (int)buf[18]; regionMask = buf[19]; tokenMask = buf[25]; spinUnlocked = (tokenMask == 0xFF); regionCur = -1;
    maxhp = (float)(rs16b(buf + 20) & 0x0FFF) / 10.0f;
    hp = (float)(rs16b(buf + 22) & 0x0FFF) / 10.0f;
    storyFlags = 0; hollowHpMax = HOLLOW_HP_DEF; hollowDmg = HOLLOW_DMG_DEF;
    if (newFmt)
    {
        storyFlags = ((rs16b(buf + 20) >> 12) & 0x0F) | (((rs16b(buf + 22) >> 12) & 1) << 4);
        hollowHpMax = 100.0f + 50.0f * (float)((rs16b(buf + 82) >> 11) & 0x0F);
        if (hollowHpMax > 600.0f) hollowHpMax = 600.0f;
        hollowDmg = 5.0f + 5.0f * (float)((rs16b(buf + 22) >> 13) & 7);
        if (hollowDmg > 40.0f) hollowDmg = 40.0f;
    }
    else if (stevieUnlocked) storyFlags |= SF_MIDPOINT | SF_HOLLOW_AWAKE;
    if (maxhp < 25.0f) maxhp = 100.0f;
    if (hp > maxhp) hp = maxhp;
    if (hp <= 0.0f) hp = maxhp;
    ghostX = dm2f(rs16b(buf + 26)); ghostZ = dm2f(rs16b(buf + 28));
    lantern.x = dm2f(rs16b(buf + 30)); lantern.z = dm2f(rs16b(buf + 32));
    coat.x = dm2f(rs16b(buf + 34)); coat.z = dm2f(rs16b(buf + 36));
    letter.x = dm2f(rs16b(buf + 38)); letter.z = dm2f(rs16b(buf + 40));
    horseX = dm2f(rs16b(buf + 42)); horseZ = dm2f(rs16b(buf + 44));
    horseYaw = (float)rs16b(buf + 46) / 100.0f;
    for (int i = 0; i < GRID * GRID; i++) explored[i] = (u8)((buf[48 + i / 8] >> (i % 8)) & 1);
    staminaMax = (float)(rs16b(buf + 82) & 0x07FF) / 10.0f;
    if (staminaMax < 10.0f) staminaMax = 10.0f;
    hollowX = HOLLOW_X; hollowZ = HOLLOW_Z; hollowT = 0.0f; hollowYaw = 0.0f; hollowHurt = 0.0f;
    hollowHp = (int)(hollowHpMax + 0.5f);
    hollowState = ((storyFlags & SF_HOLLOW_AWAKE) && !(storyFlags & SF_HOLLOW_DEAD)) ? 0 : 4;
    endingT = 0.0f; endingPage = 0; cutMode = CUT_NONE; cutPage = 0; cutT = 0.0f;
    hitStop = 0.0f; shakeT = 0.0f;
    broken = (dur <= 0);
    riding = 0; talkOn = 0; talkKind = 0; talkLine = 0; steveLine = slate ? 1 : 0;
    if (ghostStage == 0 && stevieUnlocked) ghostStage = 1;
    horseAnnounced = horseTamed || game_percent() >= (int)horsePct;
    guardian_reset_state();
}
static void reset_game_state(void)
{
    storyFlags = 0; cutMode = CUT_NONE; cutPage = 0; cutT = 0.0f; endingT = 0.0f; endingPage = 0;
    hollowX = HOLLOW_X; hollowZ = HOLLOW_Z; hollowT = 0.0f; hollowYaw = 0.0f; hollowHurt = 0.0f;
    hollowHpMax = HOLLOW_HP_DEF; hollowDmg = HOLLOW_DMG_DEF; hollowHp = (int)hollowHpMax; hollowState = 0;
    hitStop = 0.0f; shakeT = 0.0f;
    hero = 0; stevieUnlocked = 0; stevieAllDone = 0; ghostStage = 0;
    ghostX = 8.0f; ghostZ = 16.0f;
    lantern.x = -4.0f; lantern.z = 30.0f; lantern.found = 0;
    coat.x = -10.0f; coat.z = 12.0f; coat.found = 0;
    letter.x = -23.0f; letter.z = -20.0f; letter.found = 0;
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 0;
    for (int i = 0; i < STE_N; i++) steDone[i] = 0;
    for (int i = 0; i < FOE_N; i++) kindKilled[i] = 0;
    swordElem = ELEM_NONE;
    chest.open = 0; chest.t = 0.0f;
    for (int c = 0; c < CAMP_N; c++) { campCleared[c] = 0; campChest[c] = 0; }
    regionMask = 0; tokenMask = 0; regionCur = -1; spinUnlocked = 0;
    tower.done = 0;
    for (int i = 0; i < SHRINE_N; i++) shrine[i].done = 0;
    for (int s = 0; s < SHRINE_N; s++) for (int g = 0; g < SHRINE_GLYPHS; g++) shrineGlyph[s][g] = 0;
    shrineStamina = 25.0f; shrineNeed = SHRINE_GLYPHS;
    cookTime = 2.0f; ingRegrow = 60.0f; dishCap = 3;
    chemT[1] = 4.0f; chemT[2] = 6.0f; chemT[3] = 3.0f; chemT[4] = 3.0f; chemT[5] = 3.0f;
    chemBurnDps = 4.0f; campReward = 20.0f;
    memoryMask = 0;
    for (int i = 0; i < 4; i++) guardianDone[i] = 0;
    for (int d = 0; d < DUN_N; d++) for (int i = 0; i < RUNE_N; i++) runeLit[d][i] = 0;
    guardian_reset_state();
    slate = 0; talkOn = 0; talkKind = 0; talkLine = 0; steveLine = 0;
    horseTamed = 0; riding = 0; horseAnnounced = 0;
    horseX = 10.0f; horseZ = 24.0f; horseYaw = 2.2f;
    for (int i = 0; i < ING_N; i++) { ingState[i] = ING_READY; ingT[i] = 0.0f; }
    for (int r = 0; r < REC_N; r++) dishCount[r] = 0;
    coldShieldT = 0.0f;
    memset(explored, 0, sizeof explored);
    playFrames = 0;
    maxhp = 100.0f; hp = maxhp;
    staminaMax = *pl_ptr(11); if (staminaMax < 10.0f) staminaMax = 10.0f;
    stamina = staminaMax;
    dur = (int)wearMax; broken = 0;
    kills = 0; deadT = 0; paused = 0; blocking = 0; swT = 0.0f; gliding = 0; climbing = 0; onground = 1; vy = 0.0f;
    parryT = 0.0f; cookT = 0.0f; brewT = 0.0f;
    lookTimeMode = 0; lookWxMode = 0; lookFogPct = 100;
    lookDay = 1.0f; lookWx = 0; lookWxPrev = 0; lookWxFade = 1.0f;
    lookFlashT = 0.0f; lookFlash = 0.0f; lookAnimT = 0.0f; lookWetWarned = 0;
    msg = "TALK TO OLD MAN STEVE - PRESS A"; msgT = 5.0f;
}
static void sv_scan_slots(void)
{
    int t = svType;
    for (int i = 0; i < SV_SLOTS; i++)
    {
        int got = 0;
        if (t > 0)
        {
            static u8 buf[256];
            chip_read(t, sv_slot_addr(i, t), buf, SV_SLOT);
            if (slot_ok(buf)) { memcpy(ramSlot[i], buf, SV_SLOT); ramSlotOK[i] = 1; got = 1; }
        }
        if (!got && ramSlotOK[i]) got = 1;
        if (got) slot_summary(i, ramSlot[i]);
        else memset(&slotInfo[i], 0, sizeof slotInfo[i]);
    }
}
static void sv_read_settings(void)
{
    int t = sv_type();
    static u8 buf[512];
    if (t > 0)
    {
        chip_read(t, 0, buf, SV_SET);
        if (settings_unpack(buf)) { svOK = 1; return; }
        memset(buf, 0, sizeof buf);
        chip_read(t, 0, buf, (u32)sizeof(OldSave));
        OldSave *old = (OldSave *)buf;
        if (old->magic == SV_MAGIC_OLD && old->crc == sv_crc((u8 *)old + 8, sizeof *old - 8))
        {
            spawnX = old->spawn[0]; spawnZ = old->spawn[1];
            memcpy(POST, old->post, sizeof POST);
            memcpy(PILL, old->pill, sizeof PILL);
            chest.x = old->chestx; chest.z = old->chestz;
            for (int i = 0; i < PL_N; i++) *pl_ptr(i) = old->pl[i];
            for (int f = 0; f < FOE_N; f++) for (int k = 0; k < 12; k++)
            {
                const FoeField *q = &FKF[k];
                char *b = (char *)&FK[f] + q->off;
                if (q->isInt) *(int *)b = (int)(old->fk[f][k] + 0.5f); else *(float *)b = old->fk[f][k];
            }
            for (int i = 0; i < MUS_N; i++) music_set(i, old->mus[i]);
            fire.x = old->land[0][0]; fire.z = old->land[0][1];
            shrine[0].x = old->land[1][0]; shrine[0].z = old->land[1][1]; shrine[0].done = (int)old->land[1][2] != 0;
            for (int i = 1; i < SHRINE_N; i++)
            { shrine[i].x = SHRINE_DEF[i][0]; shrine[i].z = SHRINE_DEF[i][1]; shrine[i].done = 0; }
            tower.x = old->land[2][0]; tower.z = old->land[2][1]; tower.done = (int)old->land[2][2] != 0;
            const float *st = old->story;
            stevieUnlocked = (int)st[1]; stevieAllDone = (int)st[2]; hero = (stevieUnlocked && (int)st[0]) ? 1 : 0;
            for (int i = 0; i < ASH_N; i++) ashDone[i] = (int)st[3 + i];
            for (int i = 0; i < STE_N; i++) steDone[i] = (int)st[7 + i];
            for (int i = 0; i < FOE_N; i++) kindKilled[i] = (int)st[11 + i];
            lantern.found = (int)st[14]; coat.found = (int)st[15]; letter.found = (int)st[16];
            ghostX = st[17]; ghostZ = st[18]; ghostStage = (int)st[19];
            lantern.x = st[20]; lantern.z = st[21]; coat.x = st[22]; coat.z = st[23];
            letter.x = st[24]; letter.z = st[25];
            chest.open = ashDone[0]; chest.t = chest.open ? 1.0f : 0.0f;
            slate = 0; horseTamed = 0; riding = 0; horseX = 10.0f; horseZ = 24.0f; horseYaw = 2.2f;
            swordElem = ELEM_NONE;
            for (int i = 0; i < ING_N; i++) { ingState[i] = ING_READY; ingT[i] = 0.0f; }
            for (int r = 0; r < REC_N; r++) dishCount[r] = 0;
            coldShieldT = 0.0f;
            memset(explored, 0, sizeof explored);
            memoryMask = 0;
            for (int i = 0; i < 4; i++) guardianDone[i] = 0;
            for (int d = 0; d < DUN_N; d++) for (int i = 0; i < RUNE_N; i++) runeLit[d][i] = 0;
            guardian_reset_state();
            maxhp = 100.0f + (chest.open ? chestBonus : 0.0f); hp = maxhp;
            staminaMax = *pl_ptr(11); if (staminaMax < 10.0f) staminaMax = 10.0f; stamina = staminaMax;
            dur = (int)wearMax; broken = 0; playFrames = 0;
            if (ghostStage == 0 && stevieUnlocked) ghostStage = 1;
            activeSlot = 0;
            u8 sb[SV_SLOT];
            slot_pack(sb);
            memcpy(ramSlot[0], sb, SV_SLOT); ramSlotOK[0] = 1;
            slot_summary(0, sb);
            sv_save();
            svOK = 1;
            return;
        }
    }
    else if (ramSetOK) settings_unpack(ramSet);
}
static void sv_save(void)
{
    static char sMsg[40];
    u8 sbuf[SV_SET], lbuf[SV_SLOT];
    settings_pack(sbuf);
    memcpy(ramSet, sbuf, SV_SET); ramSetOK = 1;
    if (activeSlot < 0 || activeSlot >= SV_SLOTS) { svDirty = 0; return; }
    slot_pack(lbuf);
    memcpy(ramSlot[activeSlot], lbuf, SV_SLOT); ramSlotOK[activeSlot] = 1;
    slot_summary(activeSlot, lbuf);
    svDirty = 0;
    int t = sv_type();
    if (t <= 0)
    { svOK = 0; svMsg = "SAVED IN THIS RUN - NO CHIP"; svMsgT = 2.8f; return; }
    int ok;
    if (t == 3) { cardEepromSectorErase(0); for (int i = 0; i < 3; i++) swiWaitForVBlank(); }
    ok = chip_write(t, 0, sbuf, SV_SET, 0);
    if (ok) ok = chip_write(t, sv_slot_addr(activeSlot, t), lbuf, SV_SLOT, 0);
    if (!ok) { svOK = 0; svMsg = "THE CHIP DID NOT KEEP IT"; svMsgT = 3.0f; return; }
    svOK = 1;
    sprintf(sMsg, "SAVED TO SLOT %d", activeSlot + 1);
    svMsg = sMsg; svMsgT = 2.6f;
}
static void apply_story_test(void)
{
#ifndef STORY_TEST
#define STORY_TEST 0
#endif
#if STORY_TEST == 1
    stevieUnlocked = 1; stevieAllDone = 1; hero = 1; ghostStage = 2;
    ghostX = START_X + 1.6f; ghostZ = START_Z - 1.6f;
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
    for (int i = 0; i < STE_N; i++) steDone[i] = 1;
#elif STORY_TEST == 2
    stevieUnlocked = 1; ghostStage = 1; hero = 0;
    ghostX = START_X + 1.6f; ghostZ = START_Z - 1.6f;
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
#elif STORY_TEST == 4
    stevieUnlocked = 1; hero = 1; ghostStage = 1;
    for (int i = 0; i < ASH_N; i++) ashDone[i] = 1;
#elif STORY_TEST == 3
    chest.open = 1; tower.done = 1;
    for (int i = 0; i < FOE_N; i++) kindKilled[i] = 1;
#endif
}
static void slot_start(int i)
{
    static u8 buf[256];
    int valid = 0;
    if (i < 0 || i >= SV_SLOTS) i = 0;
    if (svType > 0)
    {
        chip_read(svType, sv_slot_addr(i, svType), buf, SV_SLOT);
        if (slot_ok(buf)) { memcpy(ramSlot[i], buf, SV_SLOT); ramSlotOK[i] = 1; valid = 1; }
    }
    if (!valid && ramSlotOK[i]) { memcpy(buf, ramSlot[i], SV_SLOT); valid = 1; }
    if (valid) slot_unpack(buf);
    else reset_game_state();
    apply_story_test();
    guardian_reset_state();
    activeSlot = i;
    if (steveLine == 0 && slate) steveLine = 1;
    px = spawnX; pz = spawnZ; py = ground(px, pz); vy = 0.0f; onground = 1;
    riding = 0; talkOn = 0; talkKind = 0;
    if (stamina > staminaMax) stamina = staminaMax;
    for (int k = 0; k < ARROW_N; k++) arrow[k].live = 0;
    foe_init_all();
    explore_update();
    story_update(0.0f);
    svDirty = 0;
    page = PG_INV; sel = SEL_START; paused = 0; blocking = 0; swT = 0.0f;
    gliding = 0; climbing = 0; onground = 1; vy = 0.0f; parryT = 0.0f; cookT = 0.0f; brewT = 0.0f; coldShieldT = 0.0f;
    camyaw = 0.35f; campitch = 0.42f; deadT = 0; hurtT = 0.0f;
    look_apply_now();
    in_menu = 0; menuPage = 1; menuT = 0.0f; hudFrames = 0;
    // A new game opens with the story cutscene (WP-7.147); loading a save goes straight back into the world.
    if (!valid && !(storyFlags & SF_INTRO))
    {
        cutMode = CUT_INTRO; cutPage = 0; cutT = 0.0f;
        camyaw = 0.35f; campitch = 0.42f;
    }
}
static void slot_clear(int i)
{
    if (i < 0 || i >= SV_SLOTS) return;
    memset(ramSlot[i], 0, SV_SLOT); ramSlotOK[i] = 0;
    memset(&slotInfo[i], 0, sizeof slotInfo[i]);
    int t = svType;
    if (t > 0)
    {
        u8 z[SV_SLOT]; memset(z, 0, sizeof z);
        if (t == 3) { cardEepromSectorErase(0); for (int k = 0; k < 3; k++) swiWaitForVBlank(); }
        chip_write(t, sv_slot_addr(i, t), z, SV_SLOT, 0);
        if (t == 3)
        {
            u8 sbuf[SV_SET]; settings_pack(sbuf);
            chip_write(t, 0, sbuf, SV_SET, 0);
        }
    }
    if (activeSlot == i) activeSlot = -1;
}

static void tune_defaults(void)
{
    memcpy(FK, FK_DEF, sizeof FK);
    for (int i = 0; i < PL_N; i++) plDef[i] = *pl_ptr(i);
    for (int i = 0; i < MUS_N; i++) musDef[i] = music_get(i);
}

// ------------------------------------------------------------------ setup
static void layout_defaults(void)
{
    memcpy(POST, POST_DEF, sizeof POST);
    memcpy(PILL, PILL_DEF, sizeof PILL);
    spawnX = START_X; spawnZ = START_Z;
    chest.x = CHEST_X; chest.z = CHEST_Z;
    fire.x = FIRE_X;   fire.z = FIRE_Z;   fire.done = 0;
    for (int i = 0; i < SHRINE_N; i++)
    { shrine[i].x = SHRINE_DEF[i][0]; shrine[i].z = SHRINE_DEF[i][1]; shrine[i].done = 0; }
    tower.x = TOWER_X;  tower.z = TOWER_Z;  tower.done = 0;
}
static void setup_world(void)
{
    layout_defaults();
    tune_defaults();
    svType = -2; svOK = 0; svDirty = 0; svMsg = 0; svMsgT = 0.0f;
    sv_read_settings();                           // shared settings, or an old STV4 record moved into slot 1
    reset_game_state();
    sv_scan_slots();
    menuSlot = (activeSlot >= 0 && activeSlot < SV_SLOTS) ? activeSlot : 0;
    in_menu = 1; menuPage = 0; menuT = 0.0f; hudFrames = 0;
    px = spawnX; pz = spawnZ; py = ground(px, pz);
    foe_init_all();
    for (int i = 0; i < ARROW_N; i++) arrow[i].live = 0;
    explore_update(); svDirty = 0;
    for (int i = 0; i < 512; i++) SIN[i] = (s16)(sinf(i * 6.2831853f / 512.0f) * 4096.0f);
    for (int z = 0; z < HNV; z++) for (int x = 0; x < HNV; x++)
        H[z * HNV + x] = hcalc((int)(x * CELL - SPAN * 0.5f), (int)(z * CELL - SPAN * 0.5f));
    dungeon_flatten();
    for (int i = 0; i < 25; i++)
    {
        int t = i; u16 c;
        if (t < 6) c = RGB15(25 + t / 2, 30 + (t > 2), 20 + t / 2);        // rich bluegrass valley
        else if (t < 13) c = RGB15(28, 31, 23 + (t - 6) / 2);               // sunlit pasture
        else if (t < 18) c = RGB15(26 - (t - 13) / 2, 28 - (t - 13) / 2, 22); // upland grass and moss
        else c = RGB15(24 - (t - 18) / 2, 25 - (t - 18) / 2, 22);           // limestone ridge
        gramp[i] = c | BIT(15);
    }
    for (int i = 0; i <= 16; i++)
    {
        float a = i * 6.2831853f / 16.0f;
        skySin[i] = (s16)(sinf(a) * 4096.0f); skyCos[i] = (s16)(cosf(a) * 4096.0f);
    }
    mk_mountains();
    build_tree_meshes();
    build_ring();
    build_trees();
    look_apply_now();
}

int main(void)
{
    defaultExceptionHandler();
    powerOn(POWER_ALL_2D | POWER_3D_CORE);
    lcdMainOnTop();
    videoSetMode(MODE_0_3D | DISPLAY_SPR_ACTIVE);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankE(VRAM_E_MAIN_SPRITE);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    botv = bgGetGfxPtr(bg);
    glInit();
    // DS look hardware: toon table shading (GL_TOON_HIGHLIGHT off), thin tinted edge marking, hardware fog.
    // No GL_ANTIALIAS: on this GPU it conflicts with edge marking and costs fill rate; the ink edges stay crisp.
    glEnable(GL_TEXTURE_2D | GL_OUTLINE | GL_FOG);
    glDisable(GL_TOON_HIGHLIGHT);
    glFogShift(4); glFogOffset(50);
    glViewport(0, 0, 255, 191);
    overlay_init();

    setup_world();
    music_init();
    grassTex = load_tex(tex_grass_bin, 64, 64);
    rockTex = load_tex(tex_rock_bin, 64, 64);
    sandTex = load_tex(tex_sand_bin, 64, 64);
    snowTex = load_tex(tex_snow_bin, 64, 64);
    stoneTex = load_tex(tex_stone_bin, 64, 64);
    ashTex = load_tex(tex_ash_bin, 64, 64);
    woodTex = load_tex(tex_wood_bin, 64, 64);
    treeTex = load_tex(tex_tree_bin, 64, 64);
    cloudTex = load_tex(tex_cloud_bin, 64, 64);
    sunTex = load_tex(tex_sun_bin, 32, 32);
    moonTex = load_tex(tex_moon_bin, 32, 32);
    faceAshTex = load_tex(tex_face_ash_bin, 32, 32);
    faceStevieTex = load_tex(tex_face_stevie_bin, 32, 32);
    faceSteveTex = load_tex(tex_face_steve_bin, 32, 32);
    actorTex = load_tex(tex_actor_bin, 64, 64);
    dur = (int)wearMax; stamina = staminaMax;      // the save file may have changed both
    px = spawnX; pz = spawnZ; py = ground(px, pz);
    foe_init_all();
    timerStart(2, ClockDivider_1024, 0, NULL);
    u16 lastT = TIMER2_DATA; u32 ticks = 0;

    for (;;)
    {
        if ((hudFrames & 7) == 0 || cutMode)
        {
            hud();
            dmaCopy(botb, botv, sizeof botb);      // 10 Hz in play, every frame during a cutscene
        }
        hudFrames++;
        step(1.0f / 60.0f);
        // Some cartridges and emulators do not answer the save probe on the very first frame. Ask again a second in,
        // then twice more, and load what the chip holds before the player has had time to change anything.
        if ((frames == 60 || frames == 180 || frames == 400) && svType <= 0 && in_menu)
        {
            svType = -2;
            if (sv_type() > 0) { sv_read_settings(); sv_scan_slots(); }
        }
        render();
        if (counterShow) overlay_draw(); else overlay_hide();
        u16 now = TIMER2_DATA; ticks += (u16)(now - lastT); lastT = now;
        msEmu = ticks * 1000 / 32768; ticks = 0;
        // The music runs on the measured frame time, not on the 1/60 s the game logic uses: a frame the DS cannot
        // finish in 16 ms must not slow the track down. A hitch is capped so the pattern cannot jump.
        {
            float mdt = msEmu > 0 ? (float)msEmu / 1000.0f : 1.0f / 60.0f;
            if (mdt > 0.10f) mdt = 0.10f;
            music_tick(mdt);
        }
        if (frames > 20 && msEmu > 0) fps10 = 10000 / msEmu;
        frames++;
        swiWaitForVBlank();
    }
}
