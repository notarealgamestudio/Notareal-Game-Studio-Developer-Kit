// Building interiors: one data-driven room engine for every shop, office, barn and house in the world.
// Layouts echo the earlier games (the Quick Mart, the Goodwill floor and back room, Shawn's, the farm).
#include "icw.h"
#include "econ.h"
#include "dances.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#pragma GCC optimize("Os")   // the rooms hold the club, the flat and the shop lists; size keeps the ROM inside EWRAM

int room_open_id = -1;   /* probe hook: interior id open right now, -1 on the street */
/* The belt gallery is ICW legacy kept in the room engine; these are the three belt names it shows. */
const char *const BELT_NAME[BELT_COUNT] = { "ICW WORLD TITLE", "ICW WOMEN'S TITLE", "ICW EXTREME TITLE" };

#include "font_ui_bin.h"
#include "font_big_bin.h"
/* the owner's three belt paintings, cut and scaled by tools/gen_belt_art.py */
#include "belt_world_bin.h"
#include "belt_womens_bin.h"
#include "belt_extreme_bin.h"

int spirit_bonus, has_handheld, toys;
static int room_disc;               // family discount percent for the room being played (0 or 25)

/* ---- the life sim tables. icw.h declares them and world.c reads them, so the shop list, the shift pay and the
 * apartment never disagree with each other. The rent and the clock live in world.c. */
const char *const SHOP_NAME[SHOP_COUNT] = { "FOOD BASKET", "GAME CONSOLE", "JEWELRY", "RUG", "LAMP", "ICW POSTER", "PLANT", "SOFA",
                                           "LUCHADOR POSTER", "BELT POSTER", "ARMCHAIR", "COFFEE TABLE", "WALL CLOCK", "MIRROR" };
const char *const SHOP_DESC[SHOP_COUNT] = {
    "Groceries for the week.", "A NOTAREAL POCKET console for the living room.", "A gold chain and a ring. Loud.",
    "A rug with a wrestling ring on it.", "A floor lamp. Warm light.", "An ICW poster, signed by nobody.",
    "A ficus. It will probably live.", "A long green sofa. Room for two.",
    "MANY at the top of the rope, mask and all. Goes on the wall.", "Three gold belts on black velvet. Goes on the wall.",
    "A deep red armchair. One careful owner.", "A low table for the papers and the coffee.",
    "A wall clock that keeps good time. Goes on the wall.", "A mirror over the dresser. Goes on the wall." };
const int SHOP_COST[SHOP_COUNT] = { 20, 120, 200, 40, 30, 25, 35, 150, 30, 35, 90, 70, 45, 55 };
/* 1: hangs on a wall. 0: stands on the floor. The flat places wall pieces on the four walls and floor pieces
 * in the open floor, so every buy has a place to go the moment you face it. */
const u8 SHOP_WALL[SHOP_COUNT] = { 0, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1 };
const char *const JOB_NAME[JOB_COUNT] = { "QUICK MART CREW", "GOODWILL CREW", "GYM STAFF", "DINER STAFF", "BUFFET CREW", "WALTON MARKET CREW",
                                          "GARAGE HAND", "LAUNDRY CREW", "FARM HAND", "CLUB STAFF", "BELT SHOP HAND", "PAWN SHOP CLERK", "PIZZA CREW" };
const int JOB_PAY[JOB_COUNT] = { 40, 35, 45, 30, 38, 42, 48, 32, 34, 36, 46, 38, 34 };
const int JOB_ROOM[JOB_COUNT] = { 0, 3, 17, 18, 7, 1, 21, 26, 12, 13, 14, 25, 8 };
const int JOB_BLDG[JOB_COUNT] = { 3, 3, 4, 5, 7, 5, 1, 3, 1, 0, 1, 4, 5 };  // main help-wanted building index in that district (reference only)
/* Payday every seven days, except Goodwill, the Chinese buffet and Hemavati's belts, which pay every fourteen. */
const int JOB_PERIOD[JOB_COUNT] = { 7, 14, 7, 7, 14, 7, 7, 7, 7, 7, 14, 7, 7 };
int job_shift_day = -1;                             // one shift a day, then the town lets you rest (saved)
int wage_owed;                                      // banked wages, paid on the payday (saved)
int job_pay_day = -1;                               // the day of the next payday (saved)
int shifts_done;                                    // shifts worked; half of the work rate (saved)

typedef struct { float x0, z0, x1, z1, y0, y1; u8 r, g, b; } Prop;
enum { U_LOOK, U_ARCADE, U_BUY, U_JOB, U_SHIFT, U_SHOP, U_BED, U_BELT, U_GIFT, U_DRINK,
       U_MEAL, U_TIP, U_LAP, U_CALL, U_TRAIN, U_SNACK, U_HOMELAP, U_SELL_CROWD };      // a table with a cutscene; the three club actions; the weights; Viper's kitchen; the partner's private dance; selling dubs to a live crowd
enum { B_SLUSHIE, B_HANDHELD, B_PLATE, B_SLICE, B_TOY, B_HOTDOG };
typedef struct { float x, z; u8 type, arg; const char *label, *msg; } Use;
typedef struct { u8 cast; float x, z; const char *name; const char *lines[3]; } RNpc;      // cast >= 100: generic townsperson
typedef struct { const char *name; float w, d; u8 fl[3], wl[3]; const Prop *p; int np; const Use *u; int nu; const RNpc *n; int nn; int bgm; } Room;
#define N_(a) (int)(sizeof a / sizeof a[0])
#define CAB(x, z, r, g, b) { x - 0.45f, z - 0.4f, x + 0.45f, z + 0.4f, 0, 1.9f, 30, 30, 40 }, { x - 0.36f, z + 0.4f, x + 0.36f, z + 0.44f, 1.1f, 1.7f, r, g, b }

// ---- Quick Mart (Convenience Store): counter by the door, coolers on the back wall, the slushie machine
static const Prop P_QM[] = {
    { -5.8f, -4.3f, 5.8f, -3.7f, 0, 2.2f, 200, 210, 220 }, { -5.6f, -3.7f, 5.6f, -3.66f, 0.2f, 2.0f, 110, 190, 240 },
    { -4.5f, -2.2f, -3.9f, 1.6f, 0, 1.5f, 210, 60, 60 }, { -2.3f, -2.2f, -1.7f, 1.6f, 0, 1.5f, 240, 200, 60 }, { -0.1f, -2.2f, 0.5f, 1.6f, 0, 1.5f, 60, 160, 90 },
    { 2.4f, 1.6f, 5.6f, 2.5f, 0, 1.0f, 200, 40, 44 }, { 2.4f, 1.6f, 5.6f, 2.5f, 1.0f, 1.05f, 230, 230, 230 }, { 4.6f, 1.8f, 5.2f, 2.3f, 1.05f, 1.4f, 50, 50, 60 },
    { 2.6f, -3.4f, 3.6f, -2.7f, 0, 1.7f, 60, 90, 200 }, { 2.7f, -2.7f, 3.0f, -2.66f, 0.9f, 1.5f, 240, 60, 80 }, { 3.2f, -2.7f, 3.5f, -2.66f, 0.9f, 1.5f, 60, 120, 255 },
    { 4.2f, -3.4f, 5.4f, -2.8f, 0, 1.0f, 190, 190, 200 }, { 4.3f, -3.3f, 5.3f, -2.9f, 1.0f, 1.12f, 190, 90, 50 },
    { -5.6f, 3.2f, -5.1f, 3.7f, 0, 0.5f, 240, 220, 60 }, { -5.4f, 3.4f, -5.34f, 3.46f, 0.5f, 1.5f, 160, 130, 90 },
};
static const Use U_QM[] = { { -3.6f, -2.2f, U_DRINK, 0, "THE COOLER", "Beer, $4. A couple make you slower and stronger. More than eight and the room swims." },
    { 3.1f, -2.2f, U_BUY, B_SLUSHIE, "SLUSHIE MACHINE", "Blue raspberry. $2. Starts your next match fired up." },
    { 4.8f, -2.3f, U_BUY, B_HOTDOG, "HOT DOG ROLLER", "Two-for-one roller dogs. $1. They've been turning since Tuesday." },
    { -0.4f, -2.6f, U_SHIFT, JOB_MART, "THE REGISTER", "Clock in for a four hour shift." },
    { -4.6f, 2.4f, U_JOB, JOB_MART, "HELP WANTED", "The sign says WEEKENDS AND EVENINGS. The manager will take anyone with a pulse and a name tag." },
    { -5.3f, 2.8f, U_LOOK, 0, "MOP BUCKET", "Austin's mop bucket. The water has seen things." } };
static const RNpc N_QM[] = { { 101, 4.0f, 2.9f, "NIGHT CLERK", { "Welcome to Quick Mart. Don't mind the empty register.", "A guy in a white mask cleaned us out. Took the quarters, too.", "Austin says he's handling it. In a wrestling ring. Sure." } } };

// ---- Walton Market: long aisles, checkout lanes, the floor buffer
static const Prop P_WM[] = {
    { -7.0f, -4.5f, -6.4f, 2.0f, 0, 1.8f, 60, 100, 200 }, { -4.6f, -4.5f, -4.0f, 2.0f, 0, 1.8f, 230, 230, 235 }, { -2.2f, -4.5f, -1.6f, 2.0f, 0, 1.8f, 60, 100, 200 },
    { 0.2f, -4.5f, 0.8f, 2.0f, 0, 1.8f, 230, 230, 235 }, { 2.6f, -4.5f, 3.2f, 2.0f, 0, 1.8f, 60, 100, 200 },
    { 5.0f, -5.6f, 7.6f, -4.9f, 0, 1.0f, 40, 40, 50 }, { 5.3f, -4.9f, 5.9f, -4.86f, 1.0f, 1.5f, 120, 220, 255 }, { 6.5f, -4.9f, 7.1f, -4.86f, 1.0f, 1.5f, 255, 120, 220 },
    { -5.0f, 3.4f, -4.4f, 5.0f, 0, 0.9f, 90, 90, 100 }, { -2.6f, 3.4f, -2.0f, 5.0f, 0, 0.9f, 90, 90, 100 }, { 2.0f, 3.4f, 2.6f, 5.0f, 0, 0.9f, 90, 90, 100 },
    { 5.6f, 2.0f, 6.5f, 2.9f, 0, 0.2f, 60, 110, 200 }, { 6.0f, 2.1f, 6.1f, 2.2f, 0.2f, 1.1f, 150, 150, 160 },
};
static const Use U_WM[] = { { 6.0f, -4.2f, U_BUY, B_HANDHELD, "ELECTRONICS", "The NOTAREAL POCKET handheld. $60. Every arcade game, anywhere. Open it from the START menu." },
    { 1.2f, 3.9f, U_SHOP, 0, "THE FURNITURE AISLE", "Food, a console, jewelry and things for the walls. A: browse the aisle." },
    { 6.0f, 3.3f, U_LOOK, 0, "FLOOR BUFFER", "Monte's buffer. A sticker on the handle reads ASSOCIATE OF THE MONTH (SELF-AWARDED)." },
    { 4.2f, 3.9f, U_SHIFT, JOB_WALTON, "THE CHECKOUT", "Clock in for a four hour shift. Walton pays every Friday." },
    { -3.5f, 4.0f, U_JOB, JOB_WALTON, "HELP WANTED", "A sign by the carts: WALTON MARKET CREW. Carts, shelves, and a name tag." } };
static const RNpc N_WM[] = { { 102, 1.4f, 4.2f, "CASHIER", { "Did you find everything okay? Nobody ever does.", "Monte's a legend in Georgia. He's out on the floor now, talking to folk.", "The floor buffer is his. Do not touch the floor buffer." } } };

// ---- Dr. Vane's office: the couch, HER chair, the bookshelves, the eye painting
static const Prop P_VO[] = {
    { -3.6f, -3.2f, -1.0f, -2.6f, 0, 2.2f, 90, 60, 40 }, { -3.5f, -2.6f, -1.1f, -2.56f, 0.2f, 2.0f, 150, 60, 60 },
    { 1.2f, -3.19f, 2.8f, -3.14f, 1.1f, 2.1f, 220, 200, 120 }, { 1.4f, -3.14f, 2.6f, -3.12f, 1.25f, 1.95f, 240, 240, 240 }, { 1.8f, -3.12f, 2.2f, -3.10f, 1.45f, 1.75f, 60, 120, 200 },
    { -3.4f, 0.2f, -2.4f, 2.4f, 0, 0.5f, 110, 40, 60 }, { -3.6f, 0.2f, -3.4f, 2.4f, 0, 1.0f, 110, 40, 60 },
    { 1.6f, 0.6f, 2.6f, 1.6f, 0, 0.5f, 40, 40, 48 }, { 2.6f, 0.6f, 2.8f, 1.6f, 0, 1.2f, 40, 40, 48 },
    { -0.6f, 0.8f, 0.6f, 1.6f, 0, 0.45f, 120, 90, 60 }, { -0.2f, 1.0f, 0.1f, 1.3f, 0.45f, 0.6f, 240, 240, 230 },
};
static const Use U_VO[] = { { 2.0f, -2.5f, U_LOOK, 0, "THE PAINTING", "A single eye, staring. The little brass plate says: CECI N'EST PAS MOI." },
    { -2.9f, 1.3f, U_LOOK, 0, "THE COUCH", "The couch. Not the chair. The chair is hers." } };
static const RNpc N_VO[] = { { C_VANE, 1.4f, 1.1f, "DR. VANE", { "Sit. The couch, not the chair.", "Everyone in this town is a character. I merely give them arcs.", "Tell me who you are when nobody's watching. Take your time. The cameras will wait." } } };

// ---- Goodwill: sales floor with racks, the register, the back room with donation bins and the pricing table
static const Prop P_GW[] = {
    { -7.0f, -1.8f, -6.4f, 3.0f, 0, 1.5f, 200, 80, 80 }, { -5.0f, -1.8f, -4.4f, 3.0f, 0, 1.5f, 80, 140, 200 }, { -3.0f, -1.8f, -2.4f, 3.0f, 0, 1.5f, 220, 190, 80 },
    { -1.0f, -1.8f, -0.4f, 3.0f, 0, 1.5f, 120, 180, 120 }, { 1.0f, -1.8f, 1.6f, 3.0f, 0, 1.5f, 180, 110, 190 },
    { 3.6f, 2.6f, 7.2f, 3.5f, 0, 1.0f, 30, 80, 170 }, { 3.6f, 2.6f, 7.2f, 3.5f, 1.0f, 1.05f, 230, 230, 230 }, { 6.2f, 2.8f, 6.8f, 3.3f, 1.05f, 1.4f, 50, 50, 60 },
    { 3.4f, -1.6f, 7.4f, -1.0f, 0, 1.9f, 150, 120, 90 }, { 3.6f, -1.0f, 4.0f, -0.96f, 1.0f, 1.5f, 250, 230, 140 }, { 4.6f, -1.0f, 5.0f, -0.96f, 1.0f, 1.6f, 250, 180, 100 }, { 5.8f, -1.0f, 6.2f, -0.96f, 1.0f, 1.45f, 180, 220, 250 },
    { -8.0f, -2.6f, -1.0f, -2.4f, 0, 2.6f, 190, 186, 176 }, { 1.0f, -2.6f, 8.0f, -2.4f, 0, 2.6f, 190, 186, 176 },          // wall to the back room (gap = doorway)
    { -7.4f, -5.4f, -5.8f, -4.0f, 0, 1.0f, 40, 90, 180 }, { -5.2f, -5.4f, -3.6f, -4.0f, 0, 1.0f, 40, 90, 180 }, { -3.0f, -5.4f, -1.4f, -4.0f, 0, 1.0f, 40, 90, 180 },
    { 2.0f, -5.2f, 5.6f, -4.2f, 0, 0.9f, 160, 130, 90 }, { 2.4f, -5.0f, 2.9f, -4.5f, 0.9f, 1.3f, 230, 60, 60 }, { 3.6f, -5.0f, 4.2f, -4.5f, 0.9f, 1.2f, 250, 250, 240 },
    { 6.4f, -5.6f, 7.6f, -3.6f, 0, 2.0f, 110, 110, 120 },
};
static const Use U_GW[] = { { 4.2f, -3.6f, U_LOOK, 0, "PRICING TABLE", "A lamp shaped like a goose. Michelle priced it at $40. Rebecca re-priced it at $4." },
    { -4.4f, -3.4f, U_LOOK, 0, "DONATION BINS", "Somebody donated a box of wrestling tapes. And one left shoe." },
    { 4.4f, -3.6f, U_SHIFT, JOB_GOODWILL, "THE REGISTER", "Clock in for a four hour shift." },
    { -6.6f, 3.4f, U_JOB, JOB_GOODWILL, "HELP WANTED", "Sorting, pricing, the baler. Cliff says the last hire quit over a lamp." },
    { 7.0f, -3.0f, U_LOOK, 0, "BALER", "The cardboard baler from the job. It still jams." } };
static const RNpc N_GW[] = { { C_CLIFF, 5.4f, 4.3f, "CLIFF", { "Welcome to Goodwill! Are you here for the job interview? No? Are you sure?", "I manage this store AND a wrestling company. I get the paperwork mixed up constantly.", "Last week I put a title match on the half-off rack." } },
    { C_MICHELLE, 5.0f, 2.0f, "MICHELLE", { "Returns are ten to four. It's four-oh-one.", "Don't touch the lamps.", "...Fine. Have a nice day. Don't make it weird." } },
    { C_HEATHER, -1.8f, 3.8f, "HEATHER", { "Hey! Tip: the back room has the good stuff before it gets priced.", "Shawn's next door has air hockey. I'm undefeated. Mostly.", "Cody's in the back. His girlfriend called again. He's NOT cheating. He can barely work the baler." } },
    { 100, 0.2f, -4.6f, "CODY", { "Oh hey. I'm sorting. This box is all left shoes.", "If my girlfriend calls, I'm here. I'm always here.", "" } } };

// ---- Binmart
static const Prop P_BM[] = {
    { -5.2f, -3.2f, -2.8f, -1.2f, 0, 0.9f, 40, 110, 200 }, { -1.2f, -3.2f, 1.2f, -1.2f, 0, 0.9f, 40, 110, 200 }, { 2.8f, -3.2f, 5.2f, -1.2f, 0, 0.9f, 40, 110, 200 },
    { -5.2f, 0.4f, -2.8f, 2.4f, 0, 0.9f, 40, 110, 200 }, { -1.2f, 0.4f, 1.2f, 2.4f, 0, 0.9f, 40, 110, 200 }, { 2.8f, 0.4f, 5.2f, 2.4f, 0, 0.9f, 240, 200, 40 },
    { -5.0f, -3.0f, -3.0f, -1.4f, 0.9f, 1.0f, 200, 120, 90 }, { -1.0f, -3.0f, 1.0f, -1.4f, 0.9f, 1.05f, 120, 200, 140 }, { 3.0f, 0.6f, 5.0f, 2.2f, 0.9f, 1.02f, 220, 220, 230 },
};
static const Use U_BM[] = { { 0, -0.6f, U_LOOK, 0, "THE BINS", "You dig. You find a phone case, a single glove, and a cartridge labelled HOUNDS. It's just the sticker." },
    { 4.0f, 3.0f, U_BUY, B_TOY, "FIVE DOLLAR BIN", "A mystery toy. $5. Could be a Triple T. Could be a sock." } };
static const RNpc N_BM[] = { { 103, -3.8f, 3.2f, "SHOPPER", { "Friday is five-dollar day. Saturday it's three. I can wait.", "I once found a guinea pig cage in here. No guinea pig. Probably.", "" } } };

// ---- Little Acorns daycare
static const Prop P_DC[] = {
    { -4.2f, -3.0f, -3.4f, -2.2f, 0, 0.4f, 230, 60, 60 }, { -3.2f, -3.0f, -2.4f, -2.2f, 0, 0.4f, 60, 120, 230 }, { -3.7f, -3.0f, -2.9f, -2.2f, 0.4f, 0.8f, 240, 210, 60 },
    { 1.0f, -3.2f, 4.2f, -2.6f, 0, 1.2f, 120, 190, 120 }, { -1.6f, -0.6f, 1.6f, 1.6f, 0, 0.03f, 240, 150, 180 },
    { 2.6f, 0.4f, 3.1f, 0.9f, 0, 0.4f, 250, 250, 250 }, { 3.4f, 0.4f, 3.9f, 0.9f, 0, 0.4f, 250, 250, 250 }, { 2.9f, 1.2f, 3.6f, 1.9f, 0, 0.5f, 200, 160, 110 },
};
static const Use U_DC[] = { { 2.6f, -2.2f, U_LOOK, 0, "CUBBIES", "Tiny coats. Tiny shoes. One tiny championship belt made of paper plates." } };
static const RNpc N_DC[] = { { 104, -0.4f, -1.6f, "MS. JUNE", { "Shh. It's nap time. Mostly.", "The kids play wrestling at recess. Everybody wants to be the farmer. Nobody wants to be the snake.", "" } } };

// ---- Shawn's flea market: booths, the toy table, air hockey, the claw machine, two cabinets
static const Prop P_SH[] = {
    { -6.4f, -4.4f, -3.6f, -3.4f, 0, 0.9f, 150, 110, 70 }, { -6.0f, -4.2f, -5.6f, -3.8f, 0.9f, 1.3f, 190, 130, 70 }, { -5.2f, -4.2f, -4.8f, -3.8f, 0.9f, 1.25f, 250, 245, 230 }, { -4.4f, -4.2f, -4.0f, -3.8f, 0.9f, 1.3f, 120, 124, 140 },
    { -6.4f, -1.4f, -3.6f, -0.4f, 0, 0.9f, 150, 110, 70 }, { -6.0f, -1.2f, -4.0f, -0.6f, 0.9f, 1.0f, 90, 60, 150 },
    { -1.5f, -0.2f, 1.5f, 1.4f, 0, 0.8f, 40, 40, 60 }, { -1.45f, -0.15f, 1.45f, 1.35f, 0.8f, 0.84f, 230, 240, 255 }, { -0.05f, -0.15f, 0.05f, 1.35f, 0.84f, 0.86f, 255, 60, 60 },
    { 5.0f, 1.6f, 6.2f, 2.8f, 0, 2.4f, 230, 60, 120 }, { 5.1f, 1.7f, 6.1f, 2.7f, 1.0f, 2.2f, 120, 200, 255 },
    CAB(3.0f, -4.2f, 90, 140, 240), CAB(5.0f, -4.2f, 255, 220, 240),
};
static const Use U_SH[] = { { 0, 2.1f, U_ARCADE, 7, "AIR HOCKEY", "A buck a game. First to seven." }, { 3.0f, -3.2f, U_ARCADE, 4, "CRUISIN' THE PLANET", "A buck a play." },
    { 5.0f, -3.2f, U_ARCADE, 6, "TRIPLE T'S CARVED QUEST", "A buck a play." }, { -5.0f, -3.0f, U_BUY, B_TOY, "TOY TABLE", "Triple T, Ballerina Cappuccina and Brodo figures. $5 each." },
    { 5.6f, 3.4f, U_LOOK, 0, "CLAW MACHINE", "The claw closes on a plush frog, lifts it one inch, and lets go. As is tradition." },
    { -5.0f, 0.2f, U_BUY, B_HANDHELD, "ELECTRONICS BOOTH", "A NOTAREAL POCKET handheld. $60. Every arcade game in your pocket. Open it from the START menu." } };
static const RNpc N_SH[] = { { 102, -2.6f, -2.4f, "SHAWN", { "Welcome to Shawn's. Everything's for sale. Even the table. Especially the table.", "Collect all six of them little Italian toys and I'll tell you a secret. The secret is I'm out of toys.", "Air hockey's a dollar. The puck's original. The paddles are from a different game." } } };

// ---- Hong Kong Buffet
static const Prop P_BF[] = {
    { -4.0f, -2.0f, 4.0f, -1.2f, 0, 0.9f, 190, 190, 200 }, { -3.8f, -1.9f, -2.4f, -1.3f, 0.9f, 1.0f, 230, 120, 40 }, { -2.0f, -1.9f, -0.6f, -1.3f, 0.9f, 1.0f, 240, 220, 150 },
    { -0.2f, -1.9f, 1.2f, -1.3f, 0.9f, 1.0f, 120, 170, 80 }, { 1.6f, -1.9f, 3.0f, -1.3f, 0.9f, 1.0f, 200, 60, 50 }, { -4.0f, -2.0f, 4.0f, -1.9f, 1.3f, 1.4f, 200, 220, 240 },
    { -5.6f, 0.8f, -4.0f, 2.8f, 0, 0.75f, 130, 40, 40 }, { 4.0f, 0.8f, 5.6f, 2.8f, 0, 0.75f, 130, 40, 40 }, { 4.4f, -4.2f, 5.6f, -3.4f, 0.6f, 1.6f, 60, 150, 220 },
};
static const RNpc N_BF[] = { { 103, -4.8f, 0.2f, "MRS. LIN", { "Sit anywhere. Wrestlers eat double, pay single. House rule.", "The big one from Boston cleared the crab rangoon twice. Very polite about it.", "" } } };
/* The buffet hires a crew: the counter where you clock in, and the sign by the door. It pays every two weeks. */
static const Use U_BFJOB[] = { { 0, -3.6f, U_MEAL, 8, "THE BUFFET LINE", "All you can eat, $8. Sit down and a plate comes to the table." },
    { 4.6f, -2.8f, U_LOOK, 0, "FISH TANK", "One enormous goldfish. He has seen every match. He is unimpressed." },
    { 4.4f, 2.6f, U_SHIFT, JOB_BUFFET, "THE COUNTER", "Clock in for a four hour shift. Payday is every two weeks here." },
    { -4.6f, 3.0f, U_JOB, JOB_BUFFET, "HELP WANTED", "Trays, the steam table, and the crab rangoon count. Ask at the counter." } };

// ---- Papa G's Pizza
static const Prop P_PZ[] = {
    { -4.0f, -1.6f, 4.0f, -0.9f, 0, 1.0f, 30, 120, 60 }, { -4.0f, -1.6f, 4.0f, -0.9f, 1.0f, 1.05f, 240, 240, 230 }, { -3.6f, -3.2f, -1.6f, -2.2f, 0, 1.6f, 110, 110, 120 }, { -3.4f, -2.2f, -1.8f, -2.16f, 0.6f, 1.2f, 255, 140, 40 },
    { 2.6f, 0.8f, 4.0f, 2.2f, 0, 0.75f, 170, 40, 40 }, { -4.0f, 0.8f, -2.6f, 2.2f, 0, 0.75f, 170, 40, 40 }, { 1.0f, -1.5f, 1.8f, -1.0f, 1.05f, 1.15f, 240, 200, 120 },
};
static const Use U_PZ[] = { { 1.4f, -0.4f, U_BUY, B_SLICE, "SLICE COUNTER", "Pepperoni slice. $3. Hot. Fast. A little bit of spirit." },
    { 0.6f, 1.6f, U_MEAL, 10, "A BOOTH", "A whole pizza at the table, $10. Sit down and it comes to you." },
    { -1.6f, 0.4f, U_JOB, JOB_PIZZA, "HELP WANTED", "A note by the till: PIZZA CREW. Dough, oven, and thirty minutes or else." },
    { -0.4f, 0.4f, U_SHIFT, JOB_PIZZA, "THE OVEN", "Clock in for a four hour shift." } };
static const RNpc N_PZ[] = { { 101, -1.0f, -2.2f, "PIZZA GUY", { "Thirty minutes or it's still thirty minutes.", "Delivery to the arena again? Who keeps ordering under the name 'Not The Thief'?", "" } } };

// ---- The Moonlight Holler barn: hay bales, the Harvest Brawl ring posts, guinea pigs, the Dirt Road Brawler cabinet
static const Prop P_BN[] = {
    { -6.4f, -5.2f, -4.4f, -3.8f, 0, 1.0f, 220, 190, 90 }, { -4.2f, -5.2f, -2.4f, -3.8f, 0, 1.0f, 210, 180, 80 }, { -5.6f, -5.0f, -3.4f, -4.0f, 1.0f, 1.9f, 225, 195, 95 },
    { -2.0f, -1.6f, 2.0f, 2.0f, 0, 0.35f, 214, 214, 206 }, { -2.1f, -1.7f, -1.9f, -1.5f, 0, 1.5f, 170, 172, 184 }, { 1.9f, -1.7f, 2.1f, -1.5f, 0, 1.5f, 170, 172, 184 },
    { -2.1f, 1.9f, -1.9f, 2.1f, 0, 1.5f, 170, 172, 184 }, { 1.9f, 1.9f, 2.1f, 2.1f, 0, 1.5f, 170, 172, 184 },
    { 4.2f, 1.2f, 6.4f, 2.6f, 0, 0.7f, 150, 110, 70 }, { 4.3f, 1.3f, 6.3f, 2.5f, 0.7f, 0.75f, 230, 210, 150 }, { 4.6f, 1.6f, 4.9f, 1.9f, 0.75f, 0.92f, 250, 250, 250 }, { 5.4f, 1.9f, 5.7f, 2.2f, 0.75f, 0.92f, 200, 140, 80 }, { 5.9f, 1.5f, 6.2f, 1.8f, 0.75f, 0.92f, 90, 70, 60 },
    { 3.6f, -5.0f, 6.2f, -3.4f, 0.4f, 1.6f, 40, 130, 60 }, { 3.8f, -5.2f, 4.6f, -4.4f, 0, 0.8f, 30, 30, 30 }, { 5.2f, -5.2f, 6.4f, -4.0f, 0, 1.2f, 30, 30, 30 },
    CAB(-6.0f, 1.0f, 255, 200, 120),
};
static const Use U_BN[] = { { 5.2f, 3.2f, U_LOOK, 0, "GUINEA PIGS", "Three guinea pigs. They squeak at you with total confidence. Front-row seats for every Harvest Brawl." },
    { -6.0f, 2.0f, U_ARCADE, 5, "DIRT ROAD BRAWLER", "Steve keeps the old cabinet in the barn. A buck a play." }, { 0, 2.8f, U_LOOK, 0, "THE BARN RING", "The Harvest Brawl ring, set up between the hay bales." },
    { 4.8f, -2.8f, U_LOOK, 0, "THE TRACTOR", "It starts on the third try. Every time. Exactly the third." } };
static const RNpc N_BN[] = { { C_STEVE, -3.0f, 2.6f, "STEVE", { "Welcome to Moonlight Holler. Mind the guinea pigs. They run the place.", "Corn came in at half this year. Wrestling pays the feed bill.", "The windmill out back still turns. Some days that's enough." } } };

// ---- The farmhouse
static const Prop P_FH[] = {
    { -4.0f, -3.2f, -1.0f, -2.5f, 0, 0.95f, 200, 190, 170 }, { -3.6f, -3.1f, -2.8f, -2.6f, 0.95f, 1.0f, 40, 40, 44 }, { -1.8f, -3.1f, -1.2f, -2.6f, 0.95f, 1.5f, 190, 190, 200 },
    { -1.0f, -0.6f, 1.0f, 0.8f, 0, 0.75f, 150, 110, 70 }, { 2.4f, -3.0f, 4.0f, -1.0f, 0, 0.5f, 90, 110, 160 }, { 2.4f, -3.0f, 4.0f, -2.6f, 0.5f, 0.75f, 240, 240, 240 },
    { 2.6f, 1.2f, 4.0f, 2.2f, 0, 0.5f, 50, 44, 40 }, { 2.8f, 1.3f, 3.8f, 1.5f, 0.5f, 1.3f, 24, 24, 28 }, { 2.9f, 1.5f, 3.7f, 1.52f, 0.6f, 1.2f, 100, 200, 120 }, { 1.9f, 1.5f, 2.3f, 1.9f, 0, 0.12f, 190, 190, 200 },
    { -4.0f, 1.0f, -3.2f, 2.8f, 0, 0.5f, 110, 60, 50 },
};
static const Use U_FH[] = { { 2.1f, 2.4f, U_LOOK, 0, "THE OLD CONSOLE", "Super Moonlight Holler, paused on the farm screen. Two controllers. Two players. Always." },
    { -2.2f, -2.0f, U_LOOK, 0, "KITCHEN", "A feed bill on the fridge, held up by a magnet shaped like a guinea pig. PAID is written across it in marker." } };
static const RNpc N_FH[] = { { C_REBECCA, -0.2f, 1.6f, "REBECCA", { "Hey. Coffee's on. It's always on.", "I work Goodwill mornings, the farm evenings, and the ring on weekends. I sleep in the truck.", "Steve says I'm the common woman. I told him there's nothing common about a woman who can castrate a hog." } } };

// ---- Steve and Rebecca's trailer (the South Farm): brown wood, white trim, the garden out the window
static const Prop P_TR[] = {
    { -3.8f, -3.0f, -1.2f, -2.4f, 0, 0.7f, 200, 176, 140 }, { -3.6f, -2.9f, -2.8f, -2.5f, 0.7f, 0.8f, 244, 244, 236 },
    { -1.0f, 0.4f, 1.0f, 1.0f, 0, 0.45f, 120, 78, 58 }, { -0.9f, 0.45f, 0.9f, 1.5f, 0.45f, 1.1f, 150, 60, 56 },
    { 2.2f, -2.8f, 3.6f, -1.1f, 0, 0.55f, 170, 158, 176 }, { 2.2f, -2.9f, 3.6f, -2.6f, 0.55f, 0.78f, 244, 240, 240 },
    { -3.6f, 1.4f, -2.2f, 2.4f, 0, 0.75f, 130, 96, 64 }, { -3.2f, 1.6f, -2.6f, 2.2f, 0.75f, 0.78f, 190, 160, 120 },
    { 2.2f, 1.2f, 3.6f, 2.4f, 0, 1.8f, 176, 172, 164 }, { 2.3f, 1.3f, 3.5f, 1.36f, 0.4f, 1.6f, 206, 228, 238 },
};
static const Use U_TR[] = { { -2.6f, 1.9f, U_LOOK, 0, "THE KITCHEN WINDOW", "The garden is right outside. Tomatoes, peppers, and one sunflower with an attitude." },
    { 1.9f, 1.8f, U_LOOK, 0, "THE PHOTO", "Steve and Rebecca at the county fair, 1994. Both holding corn. Neither smiling." } };
static const RNpc N_TR[] = { { C_STEVE, -1.2f, 2.0f, "STEVE", { "Welcome home. Well. Our home. Mind the step, it's the only one we have.", "Rebecca runs the garden and the hens. I run the corn and the coffee.", "Don't tell the arena we're happy. They'll book us against each other." } },
    { C_REBECCA, 1.6f, 0.4f, "REBECCA", { "Coffee's on. Sit down. You're not a guest, you're family.", "That bracelet shop in the plaza pays for the feed now. Funny how it worked out.", "The hens are out back. They run the yard. We just live here." } } };

// ---- the chicken coop
static const Prop P_CK[] = {
    { -4.0f, -3.0f, -2.2f, -1.8f, 0, 0.9f, 150, 108, 70 }, { -3.8f, -2.8f, -2.4f, -2.0f, 0.9f, 1.0f, 220, 196, 120 },
    { -1.8f, -3.0f, 0.0f, -1.8f, 0, 0.9f, 150, 108, 70 }, { 0.4f, -3.0f, 2.2f, -1.8f, 0, 0.9f, 150, 108, 70 }, { 2.6f, -3.0f, 4.4f, -1.8f, 0, 0.9f, 150, 108, 70 },
    { -4.0f, 0.8f, -2.4f, 0.2f, 0, 0.5f, 120, 96, 60 }, { 0.4f, 0.8f, 2.8f, 0.5f, 0, 0.5f, 120, 96, 60 },
    { 2.0f, 0.8f, 3.6f, 0.6f, 0, 1.0f, 60, 80, 140 }, { 2.4f, 1.6f, 3.2f, 2.4f, 0, 0.6f, 200, 190, 160 },
};
static const Use U_CK[] = { { -3.1f, -2.0f, U_LOOK, 0, "THE NEST BOXES", "Four warm eggs, still a little muddy. Best eggs in the county." },
    { 3.0f, 0.4f, U_LOOK, 0, "THE FEED BIN", "A sack of layer pellets. Somebody drew a little hen on it in marker." },
    { -0.8f, 1.4f, U_JOB, JOB_FARM, "HELP WANTED", "A note pinned to the gate: FARM HAND. Hens, eggs and one rooster with opinions." },
    { 0.8f, 1.4f, U_SHIFT, JOB_FARM, "THE EGG TABLE", "Clock in for a four hour shift." } };
static const RNpc N_CK[] = { { 104, 0.4f, 1.6f, "FARMHAND", { "Close the gate behind you. Hens don't understand doors.", "The rooster is in a mood. He is always in a mood.", "" } } };

// ---- BinMart after Rebecca's story: Friendship Bracelets
static const Prop P_JM[] = {
    { -5.2f, -3.2f, -2.8f, -1.2f, 0, 0.9f, 224, 170, 196 }, { -1.2f, -3.2f, 1.2f, -1.2f, 0, 0.9f, 224, 170, 196 }, { 2.8f, -3.2f, 5.2f, -1.2f, 0, 0.9f, 224, 170, 196 },
    { -5.0f, -3.1f, -3.0f, -1.4f, 0.9f, 1.0f, 250, 240, 220 }, { -1.0f, -3.1f, 1.0f, -1.4f, 0.9f, 1.0f, 250, 234, 226 }, { 3.0f, -3.1f, 5.0f, -1.4f, 0.9f, 1.0f, 244, 240, 250 },
    { -4.6f, -2.8f, -4.2f, -2.2f, 1.0f, 1.12f, 220, 40, 80 }, { -3.6f, -2.9f, -3.2f, -2.1f, 1.0f, 1.1f, 40, 110, 200 }, { 0.0f, -2.9f, 0.5f, -2.1f, 1.0f, 1.15f, 240, 200, 40 },
    { 3.6f, -2.8f, 4.0f, -2.2f, 1.0f, 1.1f, 60, 160, 90 }, { 4.4f, -2.9f, 4.8f, -2.1f, 1.0f, 1.12f, 150, 80, 200 },
    { -1.6f, 2.2f, 2.4f, 3.0f, 0, 1.0f, 206, 166, 188 }, { -1.4f, 3.0f, 2.2f, 3.05f, 1.0f, 1.05f, 240, 228, 234 },
};
static const Use U_JM[] = { { -3.9f, -1.8f, U_LOOK, 0, "THE BRACELET CASE", "Rebecca ties every one by hand. This week's colours: lake blue, corn gold, hen white." },
    { 0.4f, 2.6f, U_LOOK, 0, "THE TILL", "The old BinMart drawer. Inside: a sales book and a photo of Steve holding a very large tomato." } };
static const RNpc N_JM[] = { { C_REBECCA, -0.4f, 2.2f, "REBECCA", { "Welcome to Friendship Bracelets! Used to be BinMart. I bought it.", "It's not much yet. A case, a till, and a name I picked myself.", "Steve does the books. He's bad at it. The hens are worse." } },
    { 103, -4.2f, 1.2f, "SHOPPER", { "I came in for paper plates. I left with a bracelet and a life plan.", "Rebecca tied it while I waited. It's got my dog's name in it.", "" } } };

// ---- the HDL office: Dr. Vane's room after Austin's story
static const Use U_HO[] = { { 2.0f, -2.5f, U_LOOK, 0, "THE PAINTING", "A single eye, staring. The brass plate still says CECI N'EST PAS MOI." },
    { -2.9f, 1.3f, U_LOOK, 0, "THE COUCH", "The couch sits where it always sat. The clients still use it." },
    { 0.2f, -2.2f, U_LOOK, 0, "THE HDL DESK", "The new plaque reads HINDU DEFENSE LEAGUE. The files are named after people now, not camera angles." } };

// ---- Ponyville, the next town over ------------------------------------------------------------------
// ---- THE PALOMINO: the stage, the pole, the bar and the booths (Mariah dances here on Saturdays)
static const Prop P_PAL[] = {
    { -6.0f, -4.9f, 6.0f, -3.4f, 0, 1.0f, 120, 70, 40 }, { -5.8f, -3.4f, 5.8f, -3.3f, 1.0f, 1.06f, 230, 220, 200 },
    { -5.6f, -4.9f, -4.2f, -4.5f, 1.06f, 1.5f, 240, 200, 60 }, { -3.6f, -4.9f, -2.2f, -4.5f, 1.06f, 1.5f, 60, 190, 100 },
    { -1.6f, -4.9f, -0.2f, -4.5f, 1.06f, 1.5f, 200, 80, 200 }, { 0.4f, -4.9f, 1.8f, -4.5f, 1.06f, 1.5f, 240, 120, 40 },
    { -5.4f, 1.8f, -1.2f, 4.6f, 0, 0.45f, 90, 30, 60 }, { -3.4f, 0.45f, -3.2f, 4.1f, 0, 3.4f, 210, 190, 120 },
    { -1.4f, 0.45f, -1.3f, 4.0f, 0.45f, 0.5f, 240, 220, 140 },
    { 2.0f, 1.4f, 3.2f, 2.6f, 0, 0.75f, 90, 40, 60 }, { 4.0f, 1.4f, 5.2f, 2.6f, 0, 0.75f, 90, 40, 60 },
    { 2.4f, -0.6f, 3.6f, 0.6f, 0, 0.75f, 90, 40, 60 }, { 4.0f, -2.6f, 5.6f, -1.0f, 0, 1.6f, 40, 30, 50 },
    { 4.2f, -2.4f, 5.4f, -1.2f, 1.6f, 1.68f, 250, 40, 90 },
    /* the private room: a red velvet curtain with a gold valance and a pink sign, right of the door,
     * so the $40 dance has a door you can see instead of an empty patch of floor */
    { 1.30f, 5.26f, 2.00f, 5.40f, 0, 2.30f, 150, 16, 38 }, { 2.80f, 5.26f, 3.50f, 5.40f, 0, 2.30f, 150, 16, 38 },
    { 2.00f, 5.30f, 2.80f, 5.40f, 0, 2.30f, 40, 8, 14 }, { 1.24f, 5.22f, 3.56f, 5.42f, 2.30f, 2.56f, 224, 184, 74 },
    { 1.95f, 5.18f, 2.85f, 5.24f, 2.58f, 2.84f, 250, 70, 150 }, { 1.70f, 4.92f, 3.10f, 5.28f, 0, 0.02f, 110, 30, 44 },
};
static const Use U_PAL[] = { { -3.3f, 4.0f, U_TIP, 0, "THE STAGE", "Ronda and Mariah take turns on the pole. A tip goes a long way in this room." },
    { 0.9f, 0.8f, U_JOB, JOB_PAL, "HELP WANTED", "A card by the coat check: CLUB STAFF. Bar, booths, and a clean shirt." },
    { -0.9f, 0.8f, U_SHIFT, JOB_PAL, "THE COAT CHECK", "Clock in for a four hour shift." },
    { 4.6f, -2.0f, U_LOOK, 0, "THE JUKEBOX", "Every song on it is about trucks or heartbreak. Two of them are about both." },
    { 0, -3.6f, U_DRINK, 0, "THE BAR", "Bottles in a row, and a framed photo of Mariah in her ring gear with the ICW belt. A beer is $4." },
    { 2.4f, 4.2f, U_LAP, 0, "THE PRIVATE ROOM", "A red velvet curtain right of the door. Choose RONDA or MARIAH. A lap dance is $40." },
    { -0.4f, -1.6f, U_SELL_CROWD, 0, "THE CROWD", "Sell your dubs to the bar crowd. A live room pays a bonus and the FEAR climbs." },
    { -4.6f, 3.4f, U_CALL, 0, "THE PAYPHONE", "A phone on the wall. The numbers you have collected are written above it." } };
static const RNpc N_PAL[] = { { 101, 0.6f, -3.0f, "BARTENDER", { "Stage door's past the stage. Mariah's out front between numbers.", "No, the pole doesn't come with a cover charge. The cover charge comes with the pole.", "The belt behind me is a copy. The real one's at the arena." } },
    { C_SLOT12, -2.95f, 2.35f, "RONDA", { "You came to watch, or you came to tip? There is a difference, and I remember it.", "The private room is the red curtain right of the door. Pick me or Mariah there.", "Forty dollars a song. Tip the stage first and a girl remembers your name." } },
    { 107, -2.05f, 2.65f, "MARIAH", { "Saturday night is my number. The rest of the week I am just the girl with the pole.", "The bar keeps a photo of me in my ring gear. I won that belt for one night.", "Want a dance from me? Pick MARIAH at the red curtain right of the door. $40 a song." } },
    { 126, 1.6f, -1.4f, "PATRON", { "The stage is the only church open on a Saturday night.", "I tipped Ronda. She remembered my name. That is worth forty dollars.", "Every song on the jukebox sounds better after the third beer." } },
    { 127, -4.8f, 0.4f, "TONYA", { "I come for the music and stay for the drama.", "Watch the stage when the bass drops. Ronda owns that pole.", "If you see a man in a suit, he is not a regular. Count your money." } },
    { 128, -0.6f, -2.8f, "DEE", { "I only dance when the bassline drops. Watch the floor.", "Mariah's number is the one the crowd waits for.", "Buy a dub from the right people and the whole room moves." } } };

// ---- CRYSTAL PALACE: the North Memphis night club. Live show every night: jook, Miami bounce and
// reggaeton on the floor, a bar in the corner, and a crowd that buys tapes when the room is hot.
static const Prop P_CLUB[] = {
    /* stage deck with neon panels and speakers, north wall */
    { -5.8f, -5.4f, 1.6f, -3.6f, 0, 0.65f, 70, 24, 60 }, { -5.6f, -5.36f, 1.4f, -3.64f, 0.65f, 0.70f, 160, 40, 120 },
    { -5.6f, -5.48f, -1.8f, -5.34f, 0.70f, 2.7f, 30, 12, 42 }, { -1.5f, -5.48f, 1.3f, -5.34f, 0.70f, 2.7f, 30, 12, 42 },
    { -5.4f, -5.32f, -2.0f, -5.28f, 1.9f, 2.3f, 240, 60, 170 }, { -1.3f, -5.32f, 1.1f, -5.28f, 1.9f, 2.3f, 60, 190, 230 },
    { -5.7f, -3.3f, -4.8f, -2.4f, 0, 1.5f, 18, 16, 22 }, { 0.4f, -3.3f, 1.3f, -2.4f, 0, 1.5f, 18, 16, 22 },
    /* bar and back shelf, east wall */
    { 3.6f, -4.8f, 6.4f, -1.6f, 0, 1.1f, 54, 26, 36 }, { 3.55f, -4.85f, 6.45f, -1.55f, 1.1f, 1.18f, 220, 190, 120 },
    { 3.8f, -4.6f, 6.2f, -4.3f, 1.18f, 1.9f, 60, 40, 50 }, { 4.0f, -4.58f, 4.4f, -4.34f, 1.9f, 2.3f, 250, 80, 110 }, { 5.6f, -4.58f, 6.0f, -4.34f, 1.9f, 2.3f, 80, 220, 160 },
    /* booths */
    { 1.9f, 1.5f, 3.1f, 2.4f, 0, 0.75f, 90, 40, 60 }, { 1.6f, 1.2f, 1.9f, 2.7f, 0, 0.9f, 150, 20, 40 }, { 3.1f, 1.2f, 3.4f, 2.7f, 0, 0.9f, 150, 20, 40 },
    { 4.2f, 1.5f, 5.4f, 2.4f, 0, 0.75f, 90, 40, 60 }, { 3.9f, 1.2f, 4.2f, 2.7f, 0, 0.9f, 150, 20, 40 }, { 5.4f, 1.2f, 5.7f, 2.7f, 0, 0.9f, 150, 20, 40 },
    /* dance-floor edge lights and disco ball on a pole */
    { -6.3f, -2.0f, -6.15f, 4.8f, 0, 0.18f, 240, 60, 170 }, { 2.2f, -2.4f, 2.35f, 2.6f, 0, 0.18f, 60, 180, 230 },
    { -0.05f, 3.8f, 0.05f, 3.9f, 0, 2.9f, 180, 170, 110 }, { -0.2f, 3.72f, 0.2f, 4.0f, 2.9f, 3.2f, 230, 220, 150 },
};
static const Use U_CLUB[] = { { 0.7f, -2.3f, U_LOOK, 0, "THE STAGE", "The DJ runs the whole show from the deck. Jook, bounce and reggaeton all night." },
    { 4.9f, -0.9f, U_DRINK, 0, "THE BAR", "Cheap beer and a cash box. A beer is $4." },
    { 0.6f, 1.2f, U_SELL_CROWD, 0, "THE CROWD", "The floor is packed. Sell your dubs to the crowd: live shows pay a bonus and the FEAR climbs." },
    { -5.8f, 4.4f, U_CALL, 0, "THE PAYPHONE", "A phone on the wall by the door." } };
static const RNpc N_CLUB[] = { { 120, 2.2f, -2.2f, "DJ SOUND", { "The deck is mine all night. Jook, bounce, reggaeton - I keep it moving.", "When the crowd is hot the whole block hears it.", "Request a line: something slow with a hard bassline." } },
    { 121, -4.4f, -1.2f, "SHANICE", { "This beat is Miami all day. Watch my knees.", "My girls and I bounce until the lights come on.", "The bar is slow. The floor is not." } },
    { 122, -3.0f, 0.4f, "TERRELL", { "Jook is a Memphis language. Your feet do the talking.", "Buck jump, two-step, dip - I can do it all night.", "My uncle danced this same floor before the club had a roof." } },
    { 123, -1.2f, -0.8f, "MALIK", { "Reggaeton gets the whole room moving. Hips don't lie.", "Slow it down, then drop it. That is the perreo.", "Play the right record and even the wall starts dancing." } },
    { 124, -1.8f, 1.8f, "TIFF", { "I came to dance, not to sit. Move over.", "Bounce beat, knees bent, hands on the floor. Easy.", "The DJ knows my song. He plays it every time I walk in." } },
    { 125, -3.9f, 2.6f, "PAPI", { "The floor is a church and the bassline is the sermon.", "Jook, bounce, reggaeton - the Palace plays them all.", "Buy a dub from the man on the floor. The whole room buys after that." } } };

// ---- HEMAVATI'S BELTS: the workbench, the leather, the display case (she makes the ICW championship)
static const Prop P_BLT[] = {
    { -4.6f, -3.6f, 4.6f, -2.4f, 0, 1.0f, 130, 96, 60 }, { -4.4f, -2.4f, 4.4f, -2.3f, 1.0f, 1.06f, 210, 180, 130 },
    { -4.0f, -3.4f, -3.2f, -2.8f, 1.06f, 1.4f, 230, 210, 170 }, { -2.2f, -3.4f, -1.0f, -2.8f, 1.06f, 1.2f, 40, 40, 46 },
    { 0.6f, -3.4f, 1.8f, -2.8f, 1.06f, 1.15f, 160, 110, 70 }, { 2.6f, -3.4f, 4.0f, -2.8f, 1.06f, 1.3f, 220, 60, 70 },
    { -4.6f, 0.4f, -3.0f, 1.8f, 0, 1.6f, 40, 30, 24 }, { -4.4f, 0.6f, -3.2f, 1.6f, 0.6f, 1.5f, 240, 200, 70 },
    { 1.0f, 0.2f, 4.4f, 1.2f, 0, 1.4f, 60, 46, 34 }, { 1.2f, 0.3f, 4.2f, 1.1f, 0.5f, 1.35f, 250, 220, 100 },
    { 1.4f, 0.4f, 2.4f, 1.0f, 0.7f, 1.1f, 200, 40, 50 }, { 2.6f, 0.4f, 3.6f, 1.0f, 0.7f, 1.1f, 40, 80, 170 },
};
static const Use U_BLT[] = { { 0, -2.9f, U_LOOK, 0, "THE WORKBENCH", "A half-finished belt: gold plates on leather, the tool marks still warm. This is the belt the ICW champion wears." },
    { 2.7f, 1.9f, U_BELT, 0, "THE DISPLAY CASE", "Three championship belts under the glass. A: look at each one." },
    { -1.4f, 1.6f, U_JOB, JOB_BELTS, "HELP WANTED", "A neat sign: BELT SHOP HAND. Rivets, leather and an eye for gold." },
    { -0.2f, 1.6f, U_SHIFT, JOB_BELTS, "THE BENCH", "Clock in for a four hour shift. Payday is every two weeks here." } };
static const RNpc N_BLT[] = { { 100, -1.4f, 1.6f, "APPRENTICE", { "Hemavati's out front. I'm on rivets. Do not touch the rivets.", "She's made every belt this company ever had. Including the one that got stolen.", "The gold is real. The leather is realer." } } };

// ---- JANICE'S HOUSE: the superfan's front room, every wall covered in ICW
static const Prop P_JAN[] = {
    { -4.6f, 2.0f, 4.6f, 3.6f, 0, 0.7f, 150, 40, 60 }, { -4.4f, 2.1f, 4.4f, 3.5f, 0.7f, 0.95f, 190, 60, 80 },
    { -3.6f, 2.1f, -2.6f, 2.5f, 0.95f, 1.35f, 220, 190, 110 }, { -0.4f, 2.1f, 0.6f, 2.5f, 0.95f, 1.35f, 220, 190, 110 }, { 2.8f, 2.1f, 3.8f, 2.5f, 0.95f, 1.35f, 220, 190, 110 },
    { -1.6f, 0.4f, 1.6f, 1.6f, 0, 0.45f, 120, 90, 60 }, { -1.2f, 0.45f, 1.2f, 1.5f, 0.45f, 0.5f, 190, 160, 120 },
    { 2.6f, -3.4f, 4.6f, -1.4f, 0, 0.6f, 50, 46, 50 }, { 2.7f, -3.3f, 4.5f, -1.5f, 0.6f, 1.5f, 30, 80, 140 },
    { -4.6f, -3.6f, 0.4f, -2.9f, 0, 2.4f, 60, 40, 30 }, { -4.4f, -2.9f, 0.2f, -2.86f, 0.8f, 2.2f, 240, 220, 140 },
    { -4.0f, -2.86f, -3.2f, -2.8f, 1.0f, 1.6f, 250, 210, 80 }, { -2.6f, -2.86f, -1.8f, -2.8f, 1.0f, 1.6f, 250, 210, 80 },
    { -0.6f, -2.86f, 0.2f, -2.8f, 1.0f, 1.6f, 250, 210, 80 },
};
static const Use U_JAN[] = { { -3.6f, -2.4f, U_LOOK, 0, "THE BELT WALL", "Three belts under glass, all signed. One says TO JANICE, THE ONLY FAN WHO NEVER ASKED FOR ANYTHING BUT A PICTURE." },
    { 3.5f, -2.6f, U_LOOK, 0, "THE TELEVISION", "Every ICW show since 1994, taped and labelled. The labels are in her handwriting. The shows are all there." },
    { 0, 1.0f, U_LOOK, 0, "THE COFFEE TABLE", "A stack of programmes, a pen for autographs, and one photograph face down." } };
static const RNpc N_JAN[] = { { 102, -0.8f, 2.6f, "HOUSEKEEPER", { "She's out front waving at cars again. Lovely woman. Huge fan.", "Mind the carpet. The carpet is newer than the arena.", "" } } };

// ---- YOUR APARTMENT (room 16): the bed, the window and the kitchen are always there. Everything else comes out
// of the Walton Market furniture aisle, one bit of `owned` at a time, so the flat grows as you spend.
static Prop aprops[40];
static Use auses[14];      // base 4 + one for each furniture use + the partner dance; 11 is the maximum
static int apt_np, apt_nu;
/* Where a bought piece has been moved to, in half metres. A wall piece slides along its wall only, so a poster
 * never floats in the middle of the room; a floor piece goes anywhere on the floor. */
#define DECO_SHIFT(item) do { float ox = deco_dx[item] * 0.5f, oz = SHOP_WALL[item] ? 0.0f : deco_dz[item] * 0.5f; for (int k = k0; k < n; k++) { aprops[k].x0 += ox; aprops[k].x1 += ox; aprops[k].z0 += oz; aprops[k].z1 += oz; } } while (0)
static void apt_fill(void)
{
    int n = 0, m = 0;
    aprops[n++] = (Prop){ -4.2f, -3.4f, -2.2f, -1.6f, 0, 0.5f, 120, 90, 62 };           // bed frame
    aprops[n++] = (Prop){ -4.1f, -3.3f, -2.3f, -1.7f, 0.5f, 0.72f, 236, 232, 224 };      // mattress
    aprops[n++] = (Prop){ -4.0f, -3.3f, -2.4f, -2.9f, 0.72f, 0.86f, 250, 250, 250 };     // pillow
    aprops[n++] = (Prop){ 2.2f, 1.0f, 4.4f, 1.9f, 0, 0.95f, 190, 160, 120 };             // kitchen counter
    aprops[n++] = (Prop){ 2.4f, 1.1f, 3.0f, 1.8f, 0.95f, 1.02f, 60, 60, 66 };            // stove top
    aprops[n++] = (Prop){ 2.4f, -3.4f, 4.2f, -2.8f, 0, 1.0f, 150, 110, 80 };              // dresser
    aprops[n++] = (Prop){ -0.4f, -3.9f, 1.8f, -3.86f, 0.9f, 1.7f, 40, 40, 46 };          // the window
    aprops[n++] = (Prop){ -0.2f, -3.86f, 1.6f, -3.84f, 0.98f, 1.62f, 160, 210, 240 };
    aprops[n++] = (Prop){ 3.0f, -3.9f, 3.6f, -3.85f, 1.9f, 2.2f, 40, 44, 52 };            // the wall light
    aprops[n++] = (Prop){ -4.6f, 0.0f, -4.1f, 0.7f, 0.55f, 1.85f, 132, 38, 38 };          // the punching bag
    aprops[n++] = (Prop){ -4.6f, 1.85f, -4.1f, 0.7f, 1.9f, 2.2f, 80, 80, 90 };
    if (owned & (1u << SHOP_RUG)) { int k0 = n; aprops[n++] = (Prop){ -2.6f, -0.8f, 1.6f, 2.2f, 0, 0.02f, 150, 40, 60 }; DECO_SHIFT(SHOP_RUG); }
    if (owned & (1u << SHOP_SOFA)) {
        int k0 = n;
        aprops[n++] = (Prop){ -2.2f, 1.8f, 1.4f, 2.9f, 0, 0.5f, 40, 90, 60 };
        aprops[n++] = (Prop){ -2.3f, 2.7f, 1.5f, 3.0f, 0.5f, 0.95f, 52, 110, 74 };
        DECO_SHIFT(SHOP_SOFA);
    }
    if (owned & (1u << SHOP_LAMP)) {
        int k0 = n;
        aprops[n++] = (Prop){ 3.4f, -0.2f, 3.7f, 0.1f, 0, 1.5f, 60, 60, 68 };
        aprops[n++] = (Prop){ 3.1f, -0.5f, 4.0f, 0.4f, 1.5f, 1.85f, 250, 226, 150 };
        DECO_SHIFT(SHOP_LAMP);
    }
    /* ---- the floor: more furniture for the same open space, each piece with its own corner */
    if (owned & (1u << SHOP_CHAIR)) {
        int k0 = n;
        aprops[n++] = (Prop){ 1.8f, 1.6f, 3.0f, 2.8f, 0, 0.45f, 120, 30, 44 };
        aprops[n++] = (Prop){ 1.9f, 2.6f, 2.9f, 2.9f, 0.45f, 0.95f, 150, 40, 56 };
        DECO_SHIFT(SHOP_CHAIR);
    }
    if (owned & (1u << SHOP_TABLE)) {
        int k0 = n;
        aprops[n++] = (Prop){ -0.6f, 0.3f, 0.8f, 1.2f, 0.42f, 0.5f, 150, 110, 70 };
        aprops[n++] = (Prop){ -0.4f, 0.5f, 0.6f, 1.0f, 0.5f, 0.54f, 210, 180, 130 };
        DECO_SHIFT(SHOP_TABLE);
    }
    if (owned & (1u << SHOP_PLANT)) {
        int k0 = n;
        aprops[n++] = (Prop){ -4.6f, 2.2f, -3.9f, 2.9f, 0, 0.45f, 170, 120, 84 };
        aprops[n++] = (Prop){ -4.5f, 2.3f, -4.0f, 2.8f, 0.45f, 1.4f, 60, 130, 66 };
        DECO_SHIFT(SHOP_PLANT);
    }
    /* ---- the walls: every wall piece hangs on a wall, each in its own place, so facing a wall is how you
     * see what you bought. The back wall holds the three posters and the clock; the mirror is on the side wall. */
    /* each wall piece is a dark frame with the art inside it, so a poster reads as a poster and not as a
     * coloured rectangle on the plaster */
    if (owned & (1u << SHOP_POSTER)) {
        int k0 = n;
        aprops[n++] = (Prop){ -1.8f, -3.9f, 0.2f, -3.86f, 1.15f, 2.05f, 40, 32, 26 };
        aprops[n++] = (Prop){ -1.7f, -3.86f, 0.1f, -3.84f, 1.25f, 1.95f, 190, 40, 58 };
        aprops[n++] = (Prop){ -1.7f, -3.84f, 0.1f, -3.83f, 1.55f, 1.70f, 240, 226, 200 };
        DECO_SHIFT(SHOP_POSTER);
    }
    if (owned & (1u << SHOP_POSTER_MANY)) {
        int k0 = n;
        aprops[n++] = (Prop){ -4.6f, -3.9f, -3.0f, -3.86f, 1.1f, 2.05f, 40, 30, 28 };
        aprops[n++] = (Prop){ -4.5f, -3.86f, -3.1f, -3.84f, 1.2f, 1.95f, 214, 176, 52 };
        aprops[n++] = (Prop){ -4.5f, -3.84f, -3.1f, -3.83f, 1.45f, 1.70f, 190, 30, 44 };   /* the mask band */
        DECO_SHIFT(SHOP_POSTER_MANY);
    }
    if (owned & (1u << SHOP_POSTER_BELT)) {
        int k0 = n;
        aprops[n++] = (Prop){ 1.0f, -3.9f, 3.0f, -3.86f, 1.1f, 2.05f, 40, 32, 26 };
        aprops[n++] = (Prop){ 1.1f, -3.86f, 2.9f, -3.84f, 1.2f, 1.95f, 30, 26, 34 };
        aprops[n++] = (Prop){ 1.3f, -3.84f, 2.7f, -3.83f, 1.55f, 1.70f, 236, 200, 80 };   /* the gold */
        DECO_SHIFT(SHOP_POSTER_BELT);
    }
    if (owned & (1u << SHOP_CLOCK)) {
        int k0 = n;
        aprops[n++] = (Prop){ 3.5f, -3.9f, 4.1f, -3.86f, 2.1f, 2.6f, 40, 34, 30 };
        aprops[n++] = (Prop){ 3.56f, -3.86f, 4.04f, -3.84f, 2.16f, 2.54f, 240, 238, 230 };
        aprops[n++] = (Prop){ 3.78f, -3.84f, 3.82f, -3.83f, 2.20f, 2.44f, 40, 40, 46 };  /* the hands */
        DECO_SHIFT(SHOP_CLOCK);
    }
    if (owned & (1u << SHOP_MIRROR)) {
        int k0 = n;
        aprops[n++] = (Prop){ 4.85f, -1.3f, 4.9f, 0.5f, 0.95f, 2.25f, 50, 40, 30 };
        aprops[n++] = (Prop){ 4.83f, -1.2f, 4.86f, 0.4f, 1.05f, 2.15f, 200, 214, 226 };
        DECO_SHIFT(SHOP_MIRROR);
    }
    if (owned & (1u << SHOP_CONSOLE)) { int k0 = n; aprops[n++] = (Prop){ 3.9f, -2.7f, 4.3f, -2.0f, 1.0f, 1.12f, 40, 40, 48 }; DECO_SHIFT(SHOP_CONSOLE); }
    if (owned & (1u << SHOP_JEWELRY)) { int k0 = n; aprops[n++] = (Prop){ 3.0f, -2.6f, 3.8f, -2.2f, 1.0f, 1.12f, 240, 200, 70 }; DECO_SHIFT(SHOP_JEWELRY); }
    if (owned & (1u << SHOP_FOOD)) { int k0 = n; aprops[n++] = (Prop){ 2.6f, 1.2f, 3.4f, 1.7f, 1.02f, 1.18f, 200, 160, 90 }; DECO_SHIFT(SHOP_FOOD); }
    auses[m++] = (Use){ -3.2f, -1.2f, U_BED, 0, "THE BED", "Sleep until seven in the morning." };
    auses[m++] = (Use){ -1.0f, -3.5f, U_LOOK, 0, "THE WINDOW", "Lakewood's main road, the buses, the ring truck going by. It is not much of a view. It is yours." };
    auses[m++] = (Use){ -3.5f, 0.3f, U_TRAIN, 0, "THE PUNCHING BAG", "A heavy bag in the corner. Work it for an hour to train at home, once a day." };
    if (life_locked())
        auses[m++] = (Use){ 3.6f, 1.6f, U_SNACK, 0, "THE KITCHEN", "A: GIVE HER SNACKS $5    X: UNLOCK THE DOOR" };
    else
        auses[m++] = (Use){ 3.6f, 1.6f, U_LOOK, 0, "THE KITCHEN", owned & (1u << SHOP_FOOD) ? "The basket from Walton Market. Bread, eggs, coffee." : "A counter, a stove and nothing in either of them." };
    if (owned & (1u << SHOP_CONSOLE)) auses[m++] = (Use){ 3.6f, -2.2f, U_LOOK, 0, "THE CONSOLE", "Your NOTAREAL POCKET on the shelf. Start it from the START menu, like always." };
    if (owned & (1u << SHOP_JEWELRY)) auses[m++] = (Use){ 3.3f, -2.4f, U_GIFT, 0, "THE JEWELRY", "Gold on the dresser. Give it to the person you are seeing." };
    if (dating >= 0) auses[m++] = (Use){ -1.6f, 0.4f, U_HOMELAP, 0, "THE BEDROOM", "Ask your partner for a private dance. No curtain, no bouncer, no bill." };
    if (owned & (1u << SHOP_POSTER_MANY)) auses[m++] = (Use){ -3.8f, -3.3f, U_LOOK, 0, "THE LUCHADOR POSTER", "MANY at the top of the rope, mask and all. The frame is cheap. The pose is not." };
    if (owned & (1u << SHOP_POSTER_BELT)) auses[m++] = (Use){ 2.0f, -3.3f, U_LOOK, 0, "THE BELT POSTER", "Three gold belts on black velvet. You have held one of them, or you will." };
    if (owned & (1u << SHOP_CLOCK)) auses[m++] = (Use){ 3.8f, -3.4f, U_LOOK, 0, "THE CLOCK", "It keeps good time. It is the only thing in the flat that does." };
    if (owned & (1u << SHOP_MIRROR)) auses[m++] = (Use){ 4.4f, -0.4f, U_LOOK, 0, "THE MIRROR", "You, from the waist up. The flat behind you. It is starting to look like somebody lives here." };
    apt_np = n; apt_nu = m;
}

// ---- LAKEWOOD GYM (room 17): the weights, the benches, the mat, and a job behind the desk
static const Prop P_GYM[] = {
    { -5.8f, -4.4f, -3.4f, -3.2f, 0, 1.4f, 60, 64, 74 }, { -5.6f, -4.2f, -3.6f, -3.4f, 1.4f, 1.5f, 170, 172, 184 },
    { -2.6f, -3.0f, 0.6f, -2.2f, 0, 0.45f, 40, 44, 54 }, { -2.6f, -3.0f, -2.2f, -2.2f, 0.45f, 0.55f, 120, 40, 44 },
    { 2.2f, -4.4f, 5.8f, -3.8f, 0, 1.9f, 40, 44, 54 }, { 2.4f, -3.8f, 5.6f, -3.76f, 0.3f, 1.8f, 180, 200, 220 },
    { 3.2f, -1.6f, 4.2f, 0.8f, 0, 0.25f, 60, 60, 70 }, { 3.2f, -1.6f, 4.2f, -1.3f, 0.25f, 1.2f, 90, 90, 100 },
    { -6.0f, 0.4f, -5.2f, 2.8f, 0, 1.8f, 150, 150, 160 }, { -2.4f, -1.0f, 2.4f, 2.6f, 0, 0.05f, 120, 90, 90 },
};
static const Use U_GYM[] = { { -2.0f, -1.8f, U_SHIFT, JOB_GYM, "THE FRONT DESK", "Clock in for a four hour shift." },
    { 5.2f, 3.4f, U_JOB, JOB_GYM, "HELP WANTED", "Towels, the front desk, and re-racking what the big fella leaves out. He always leaves it out." },
    { 0, 0.6f, U_LOOK, 0, "THE MAT", "A real mat, not carpet. Somebody practises arm drags here at five in the morning." },
    { -4.4f, -2.4f, U_TRAIN, 0, "THE BENCH", "An hour under the bar. Each hour makes your blows land harder in the ring. One a day." } };
static const RNpc N_GYM[] = { { 103, 3.8f, 2.8f, "TRAINER", { "You lift like somebody who has only ever bumped. Give it six weeks.", "The big Boston fella benches the whole rack. Then he apologises to it.", "Front desk hires. Ask the desk, not me. I just break people for a living." } } };

// ---- THE CROSSROADS DINER (room 18): counter, stools, booths, pie case, and a second job
static const Prop P_DIN[] = {
    { -4.4f, -1.4f, 4.4f, -0.6f, 0, 0.95f, 210, 60, 60 }, { -4.2f, -1.3f, 4.2f, -0.7f, 0.95f, 1.02f, 240, 236, 228 },
    { -3.0f, -0.4f, -2.4f, 0.4f, 0, 0.7f, 150, 40, 44 }, { -1.4f, -0.4f, -0.8f, 0.4f, 0, 0.7f, 150, 40, 44 },
    { 0.2f, -0.4f, 0.8f, 0.4f, 0, 0.7f, 150, 40, 44 }, { 1.8f, -0.4f, 2.4f, 0.4f, 0, 0.7f, 150, 40, 44 },
    { -4.6f, 1.8f, -1.6f, 3.0f, 0, 0.75f, 130, 60, 60 }, { 1.6f, 1.8f, 4.6f, 3.0f, 0, 0.75f, 130, 60, 60 },
    { 2.6f, -3.8f, 4.6f, -2.8f, 0, 0.6f, 40, 44, 54 }, { 2.7f, -3.7f, 4.5f, -2.9f, 0.6f, 0.64f, 220, 230, 240 },
    { 3.0f, -3.6f, 3.6f, -3.1f, 0.64f, 1.0f, 240, 200, 120 }, { -5.4f, -3.8f, -3.0f, -2.6f, 0, 1.9f, 60, 62, 70 },
    { -5.2f, -2.6f, -3.2f, -2.56f, 0.6f, 1.7f, 40, 40, 44 },
};
static const Use U_DIN[] = { { -0.6f, -1.0f, U_SHIFT, JOB_DINER, "THE COUNTER", "Clock in for a four hour shift." },
    { 0, 2.4f, U_MEAL, 12, "A TABLE", "Sit down and order. $12, and the coffee comes without asking." },
    { 4.2f, 3.6f, U_JOB, JOB_DINER, "HELP WANTED", "Counter and coffee. Tips are cash. So is everything else in this town." },
    { 3.6f, -3.2f, U_LOOK, 0, "THE PIE CASE", "Coconut cream, cherry, and one lemon meringue with a hand-written card that says MINE." } };
static const RNpc N_DIN[] = { { 104, 3.2f, -3.4f, "COOK", { "Order at the counter. Sit where you like. Tip like it matters.", "Route 9 used to be the only road out. Now there is one east and one west. Town got bigger overnight.", "The wrestlers eat here Mondays. All of them. Bring a bigger pan." } } };

/* ---- A MOTEL ROOM (room 19) and A HOUSE (room 20)
 * Both used to point at other people's rooms: the motel and the house on Maple St opened on Steve and
 * Rebecca's trailer and on their farmhouse, so their home stood in four places at once. These two plain
 * rooms have their own furniture and their own tenant, and the trailer belongs to Steve and Rebecca alone. */
static const Prop P_MO[] = {
    { -4.2f, -3.4f, -1.4f, -1.8f, 0, 0.55f, 140, 116, 92 }, { -4.1f, -3.3f, -1.5f, -1.9f, 0.55f, 0.78f, 238, 234, 226 },
    { -4.0f, -3.2f, -2.8f, -2.6f, 0.78f, 0.9f, 248, 248, 248 },
    { 1.2f, -3.4f, 3.4f, -2.6f, 0, 0.75f, 150, 116, 78 }, { 1.4f, -3.2f, 3.2f, -2.8f, 0.75f, 0.8f, 60, 60, 66 },
    { -1.0f, 1.6f, 1.4f, 2.4f, 0, 0.5f, 120, 96, 70 }, { -0.8f, 1.8f, 1.2f, 2.2f, 0.5f, 0.56f, 180, 176, 190 },
    { 3.4f, 1.8f, 4.4f, 2.6f, 0, 1.6f, 60, 62, 72 }, { 3.5f, 2.0f, 4.3f, 2.4f, 0.8f, 1.5f, 120, 190, 220 },
    { -4.6f, 0.2f, -4.2f, 2.2f, 0, 1.9f, 120, 90, 60 },
};
static const Use U_MO[] = { { -2.6f, -2.0f, U_BED, 0, "THE BED", "A motel bed with a card on the pillow: THANK YOU FOR STAYING IN LAKEWOOD. Sleep until seven." },
    { 2.2f, -2.4f, U_LOOK, 0, "THE WRITING DESK", "A guest book open at last April. Somebody wrote the room was quiet, then somebody else wrote that was a lie." },
    { 3.9f, 2.2f, U_LOOK, 0, "THE WINDOW", "The lot, the ice machine, one car with a cover on it. The curtain does not quite close." } };
static const RNpc N_MO[] = { { 105, -2.0f, 0.8f, "HOUSEKEEPER", { "Checking out? Checkout is at eleven. It is always at eleven.", "You are the wrestler. Half the town says you are the reason the lot is full.", "" } } };
static const Prop P_HS[] = {
    { -4.4f, -3.4f, -1.6f, -2.0f, 0, 0.5f, 120, 90, 62 }, { -4.3f, -3.3f, -1.7f, -2.1f, 0.5f, 0.72f, 236, 232, 224 },
    { -0.6f, 1.4f, 2.0f, 2.6f, 0, 0.45f, 120, 96, 70 }, { 2.6f, 1.6f, 4.2f, 2.6f, 0, 0.85f, 40, 44, 54 }, { 2.7f, 1.8f, 4.1f, 2.4f, 0.85f, 1.5f, 120, 170, 210 },
    { 2.4f, -3.4f, 4.4f, -2.6f, 0, 0.95f, 150, 120, 84 }, { -1.6f, -3.9f, 0.6f, -3.85f, 1.0f, 2.0f, 60, 80, 140 },
    { -3.0f, 2.6f, -1.0f, 2.7f, 0, 1.1f, 60, 130, 70 },
};
static const Use U_HS[] = { { -2.0f, -2.6f, U_LOOK, 0, "THE KITCHEN", "A kettle, two mugs, and a rota on the fridge with everybody's shifts written on it." },
    { 3.2f, 1.6f, U_LOOK, 0, "THE SHELF", "Photographs, a school trophy and a fishing rod that has not been used since the lake went quiet." } };
static const RNpc N_HS[] = { { 106, -2.2f, 0.6f, "TENANT", { "You must be the wrestler. The whole street watches the show, one way or another.", "This is a house, not a museum. Sit down if you want. The kettle is on.", "" } } };

/* ---- THE AUTO SHOP (room 21) --------------------------------------------------------------------
 * A working bay, not an office: two-post lift with a car still up on it, a red tool wall, tyres in
 * the corner and drums of oil by the bench. The cues are the ones a real body shop has outside and in. */
static const Prop P_AUTO[] = {
    { -6.2f, -4.9f, -2.0f, -4.6f, 0, 2.8f, 60, 64, 72 }, { -6.0f, -4.59f, -2.2f, -4.56f, 0.2f, 2.6f, 150, 154, 160 },
    { -1.6f, -4.8f, -1.2f, -1.4f, 0, 2.2f, 190, 60, 40 }, { 0.8f, -4.8f, 1.2f, -1.4f, 0, 2.2f, 190, 60, 40 },
    { -1.4f, -3.6f, 1.4f, -1.6f, 0.55f, 1.25f, 150, 40, 36 }, { -1.2f, -3.4f, 1.2f, -1.8f, 1.25f, 1.7f, 100, 140, 180 },
    { 3.8f, -4.9f, 6.4f, -4.5f, 0, 2.0f, 110, 30, 30 },
    { 4.0f, -4.5f, 4.4f, -4.44f, 0.5f, 1.6f, 190, 190, 200 }, { 5.0f, -4.5f, 5.4f, -4.44f, 0.5f, 1.6f, 190, 190, 200 },
    { 6.0f, -4.5f, 6.2f, -4.44f, 1.1f, 1.5f, 200, 170, 60 },
    { 3.4f, 0.8f, 4.6f, 2.0f, 0, 0.75f, 40, 40, 44 }, { 3.4f, 0.8f, 4.6f, 2.0f, 0.75f, 1.5f, 40, 40, 44 },
    { -6.2f, 1.6f, -5.4f, 2.4f, 0, 0.95f, 180, 60, 40 }, { -4.4f, 2.4f, -2.6f, 3.4f, 0, 0.95f, 110, 80, 50 },
};
static const Use U_AUTO[] = { { 0, 0.4f, U_LOOK, 0, "THE LIFT", "A two-post lift, older than the building. The car on it has been up there since Tuesday." },
    { 4.6f, -3.9f, U_LOOK, 0, "THE TOOL WALL", "Every spanner in the county, and two that are not." },
    { -3.4f, 2.9f, U_LOOK, 0, "THE BENCH", "An estimate pad, a cold coffee and a radio that only gets the country station." },
    { -1.0f, 2.6f, U_JOB, JOB_AUTO, "HELP WANTED", "A clipboard by the bay: GARAGE HAND. Oil, tyres and somebody else's radio." },
    { 1.0f, 2.6f, U_SHIFT, JOB_AUTO, "THE TICKET DESK", "Clock in for a four hour shift." } };
static const RNpc N_AUTO[] = { { 100, 5.6f, 2.8f, "MECHANIC", { "Mind the lift. Mind the car on the lift.", "Bring it in before nine and I will look at it. After nine I am under it.", "That one has been up since Tuesday. It is not a joke. It is a schedule." } } };

/* ---- STORAGE UNIT (room 22): one roll-up door, boxes, a mattress and a padlock ------------------ */
static const Prop P_STOR[] = {
    { -3.0f, -3.9f, 3.0f, -3.6f, 0, 2.6f, 150, 152, 156 },
    { -2.8f, -3.6f, 2.8f, -3.56f, 0.5f, 0.56f, 120, 122, 128 }, { -2.8f, -3.6f, 2.8f, -3.56f, 1.3f, 1.36f, 120, 122, 128 },
    { -4.4f, -3.4f, -2.4f, -2.0f, 0, 0.9f, 150, 120, 84 }, { -4.4f, -3.4f, -2.4f, -2.0f, 0.9f, 1.8f, 160, 130, 90 },
    { 2.6f, -3.6f, 4.4f, -1.6f, 0, 0.35f, 220, 218, 210 },
    { -4.6f, 0.4f, -3.6f, 2.6f, 0, 1.8f, 110, 112, 120 }, { -4.6f, 0.4f, -3.6f, 2.6f, 0.9f, 0.96f, 130, 132, 140 },
    { -0.2f, 1.2f, 0.2f, 1.4f, 2.6f, 2.7f, 255, 240, 180 },
    { 0.2f, 3.0f, 0.6f, 3.2f, 1.0f, 1.25f, 200, 170, 60 },
};
static const Use U_STOR[] = { { 0, -2.8f, U_LOOK, 0, "THE UNIT DOOR", "Number twelve. The corrugated door goes up with a noise the whole yard can hear." },
    { -3.4f, -1.2f, U_LOOK, 0, "THE BOXES", "Somebody's whole house, in cardboard, labelled by room. The kitchen one is heavy." },
    { 3.6f, -0.4f, U_LOOK, 0, "THE MATTRESS", "A mattress on its end, still in the plastic. Somebody paid for eleven months of it." } };
static const RNpc N_STOR[] = { { 100, -1.0f, 1.8f, "WATCHMAN", { "Twelve units. Eleven locks. One key.", "Sign in, sign out. The book is by the light.", "Nobody has opened number twelve in a year. I still check it twice a night." } } };

/* ---- THE HAUL YARD (room 23): chain-link, a flatbed, pallets and crates ------------------------- */
static const Prop P_HAUL[] = {
    { -6.8f, -4.6f, 6.8f, -4.5f, 0, 1.9f, 150, 150, 156 },
    { -6.8f, -4.6f, -6.7f, -4.5f, 1.9f, 2.0f, 160, 160, 166 }, { 6.7f, -4.6f, 6.8f, -4.5f, 1.9f, 2.0f, 160, 160, 166 },
    { -5.0f, -2.6f, 1.0f, -0.8f, 0, 0.8f, 90, 90, 100 }, { -5.0f, -2.6f, 1.0f, -0.8f, 0.8f, 0.9f, 150, 120, 80 },
    { -4.4f, -2.4f, -3.4f, -1.0f, 0, 0.4f, 40, 40, 44 }, { 0.0f, -2.4f, 1.0f, -1.0f, 0, 0.4f, 40, 40, 44 },
    { 3.0f, 0.6f, 5.0f, 2.2f, 0, 0.25f, 150, 110, 70 }, { 3.0f, 0.6f, 5.0f, 2.2f, 0.25f, 0.5f, 160, 118, 76 },
    { -2.2f, 2.4f, 0.4f, 3.6f, 0, 1.0f, 150, 120, 84 }, { 5.6f, -2.0f, 6.4f, -1.2f, 0, 0.6f, 180, 60, 40 },
};
static const Use U_HAUL[] = { { -2.0f, -1.8f, U_LOOK, 0, "THE FLATBED", "Ramps down, chains loose. It goes out at six with whatever the plaza cannot store." },
    { -0.8f, 3.0f, U_LOOK, 0, "THE CRATES", "Stencilled GOODWILL - FRAGILE - DO NOT STACK. It is stacked." },
    { 5.9f, 1.4f, U_LOOK, 0, "THE OIL CANS", "Three cans by the fence. Two are empty. The third has been empty since spring." } };
static const RNpc N_HAUL[] = { { 100, -4.2f, 2.8f, "YARD HAND", { "Yard's open, everything's heavy.", "The truck leaves at six. If it is not on the bed by six, it waits a week.", "I have loaded that flatbed nine hundred times. It still leans left." } } };

/* ---- BAIT AND TACKLE (room 24): rod rack, lure board, minnow tank, ice chest --------------------- */
static const Prop P_BAIT[] = {
    { -4.8f, -3.9f, -4.4f, 1.6f, 0, 2.0f, 90, 66, 44 },
    { -4.4f, -3.6f, -4.3f, 1.2f, 1.2f, 1.26f, 200, 190, 160 }, { -4.4f, -3.6f, -4.3f, 1.2f, 0.6f, 0.66f, 200, 190, 160 },
    { -0.8f, -3.9f, 2.8f, -3.86f, 0.8f, 2.2f, 230, 220, 200 },
    { -0.4f, -3.86f, -0.1f, -3.82f, 1.2f, 1.5f, 220, 60, 50 }, { 0.6f, -3.86f, 0.9f, -3.82f, 1.4f, 1.7f, 60, 160, 90 }, { 1.6f, -3.86f, 1.9f, -3.82f, 1.0f, 1.3f, 240, 200, 60 },
    { -4.6f, 1.4f, -2.6f, 2.6f, 0, 0.9f, 60, 110, 150 }, { -4.6f, 1.4f, -2.6f, 2.6f, 0.9f, 0.96f, 120, 180, 210 },
    { 3.0f, 1.6f, 4.6f, 2.8f, 0, 0.8f, 230, 230, 230 }, { 3.0f, 1.6f, 4.6f, 2.8f, 0.8f, 0.88f, 190, 190, 196 },
    { 1.0f, 1.2f, 2.8f, 2.2f, 0, 0.95f, 110, 80, 50 },
    { 3.2f, -3.9f, 4.6f, -3.86f, 1.3f, 2.1f, 40, 40, 46 },
};
static const Use U_BAIT[] = { { -3.6f, 2.0f, U_LOOK, 0, "THE MINNOW TANK", "It bubbles and the minnows go round. They have no idea what is coming and neither do you." },
    { -4.2f, -1.0f, U_LOOK, 0, "THE ROD RACK", "Six rods, all older than you, all for sale, none of them cheap." },
    { 3.9f, -3.2f, U_LOOK, 0, "THE WEIGHT BOARD", "The catch board, in marker: the fish, the weight, the date and one obvious lie." } };
static const RNpc N_BAIT[] = { { 102, -1.6f, 2.6f, "BAIT MAN", { "Bait's in the tank, ice is in the chest, and the creek is up.", "A licence is nine dollars. Not being asked for one is priceless.", "The board is honest except the bottom line. The bottom line is my brother's." } } };

/* ---- PAWN AND PAWN (room 25): glass cases, a guitar, the three brass balls ---------------------- */
static const Prop P_PAWN[] = {
    { -4.6f, -2.0f, -0.8f, -1.2f, 0, 0.95f, 60, 50, 30 }, { -4.6f, -2.0f, -0.8f, -1.2f, 0.95f, 1.0f, 200, 210, 220 },
    { 0.4f, -2.0f, 4.2f, -1.2f, 0, 0.95f, 60, 50, 30 }, { 0.4f, -2.0f, 4.2f, -1.2f, 0.95f, 1.0f, 200, 210, 220 },
    { -4.8f, -4.4f, -4.76f, 1.0f, 1.0f, 2.4f, 150, 90, 50 }, { -4.7f, 0.9f, -4.66f, 2.6f, 1.7f, 1.8f, 80, 50, 30 },
    { -0.6f, -4.44f, -0.2f, -4.36f, 2.4f, 2.7f, 220, 180, 70 }, { 0.6f, -4.44f, 1.0f, -4.36f, 2.4f, 2.7f, 220, 180, 70 },
    { 3.2f, -4.4f, 5.6f, -3.8f, 0.4f, 1.6f, 40, 50, 60 }, { 3.4f, -3.8f, 4.2f, -3.76f, 0.9f, 1.4f, 60, 120, 150 },
    { -5.4f, 2.4f, -3.8f, 3.8f, 0, 1.2f, 60, 60, 66 }, { 2.6f, -4.4f, 5.4f, -4.36f, 1.6f, 2.6f, 40, 44, 52 },
    { 3.0f, -4.36f, 3.1f, -4.3f, 1.6f, 2.6f, 170, 170, 180 }, { 4.0f, -4.36f, 4.1f, -4.3f, 1.6f, 2.6f, 170, 170, 180 },
};
static const Use U_PAWN[] = { { -2.6f, -0.6f, U_LOOK, 0, "THE GLASS CASES", "Rings, watches, a medal, and a wrestling belt buckle that is not for sale and never will be." },
    { 0, -3.2f, U_LOOK, 0, "THE THREE BALLS", "Three brass balls on an iron bracket. The oldest sign in retail and the least honest." },
    { 3.2f, 2.4f, U_LOOK, 0, "THE GUITAR", "A guitar on the wall with one string and a price tag. Nobody has taken it down in a year." },
    { -1.2f, 1.0f, U_JOB, JOB_PAWN, "HELP WANTED", "A handwritten card: PAWN SHOP CLERK. Buy low, sell fair, ask nothing." },
    { 0.8f, 1.0f, U_SHIFT, JOB_PAWN, "THE COUNTER", "Clock in for a four hour shift." } };
static const RNpc N_PAWN[] = { { 100, 1.0f, 2.8f, "PAWN BROKER", { "Buying and selling. Mostly selling.", "If it is in the case it has a story. If it has a story it costs more.", "I do not ask where things come from. I ask what you want for them." } } };

/* ---- WASH AND DRY (room 26): washers, dryers, a folding table and a change machine -------------- */
static const Prop P_LAUN[] = {
    { -5.8f, -4.6f, -4.8f, -3.8f, 0, 1.1f, 236, 238, 242 }, { -3.4f, -4.6f, -2.4f, -3.8f, 0, 1.1f, 236, 238, 242 },
    { -1.0f, -4.6f, 0.0f, -3.8f, 0, 1.1f, 236, 238, 242 }, { 1.4f, -4.6f, 2.4f, -3.8f, 0, 1.1f, 236, 238, 242 },
    { -5.8f, -3.8f, -4.8f, -3.76f, 0.3f, 0.85f, 90, 130, 170 }, { -3.4f, -3.8f, -2.4f, -3.76f, 0.3f, 0.85f, 90, 130, 170 },
    { -1.0f, -3.8f, 0.0f, -3.76f, 0.3f, 0.85f, 90, 130, 170 }, { 1.4f, -3.8f, 2.4f, -3.76f, 0.3f, 0.85f, 90, 130, 170 },
    { 4.6f, -3.0f, 5.4f, -1.4f, 0, 1.2f, 226, 230, 236 }, { 4.6f, -0.8f, 5.4f, 0.8f, 0, 1.2f, 226, 230, 236 }, { 4.6f, 1.4f, 5.4f, 3.0f, 0, 1.2f, 226, 230, 236 },
    { -3.0f, 1.4f, 1.0f, 2.4f, 0, 0.9f, 200, 206, 214 },
    { -6.4f, -1.0f, -5.6f, 0.2f, 0, 1.6f, 190, 60, 50 }, { -6.4f, -1.0f, -5.6f, 0.2f, 1.0f, 1.2f, 220, 200, 120 },
    { 2.0f, 2.4f, 3.2f, 3.4f, 0, 1.0f, 150, 150, 160 },
};
static const Use U_LAUN[] = { { -3.2f, -3.2f, U_LOOK, 0, "THE WASHERS", "Four front-loaders, all running, all with somebody's week going round inside." },
    { -1.0f, 1.9f, U_LOOK, 0, "THE FOLDING TABLE", "A stainless table, a basket and a stack of towels somebody will forget." },
    { -6.0f, -0.4f, U_LOOK, 0, "THE CHANGE MACHINE", "A dollar in, four quarters out. The sign says NO REFUNDS and means it." },
    { 1.2f, 0.4f, U_JOB, JOB_LAUNDRY, "HELP WANTED", "A card on the wall: LAUNDRY CREW. Quarters, folding and lost socks." },
    { 2.4f, 0.4f, U_SHIFT, JOB_LAUNDRY, "THE CHANGE DESK", "Clock in for a four hour shift." } };
static const RNpc N_LAUN[] = { { 100, 0.0f, 3.6f, "ATTENDANT", { "Machines take quarters. The dryer takes more quarters.", "Wash and dry is two words and thirty minutes. The thirty minutes is optimistic.", "If you find a sock, it is not yours any more. That is the rule." } } };

/* ---- THE HAY SHED (room 27) and THE SILO SHED (room 28) ---------------------------------------- */
static const Prop P_HAYS[] = {
    { -6.4f, -5.4f, -3.4f, -4.2f, 0, 1.2f, 210, 180, 90 }, { -6.4f, -5.4f, -3.4f, -4.2f, 1.2f, 2.2f, 200, 172, 84 },
    { -2.8f, -5.4f, 0.2f, -4.2f, 0, 1.2f, 200, 170, 84 },
    { 2.0f, 1.6f, 4.0f, 2.8f, 0, 0.8f, 190, 170, 130 },
    { -6.6f, 2.6f, -6.5f, 2.7f, 0, 1.8f, 120, 90, 56 }, { -6.7f, 2.2f, -6.4f, 2.7f, 1.7f, 1.9f, 150, 150, 156 },
    { 5.0f, 1.0f, 5.4f, 4.0f, 0, 3.0f, 120, 90, 56 }, { 5.0f, -1.4f, 6.4f, 0.2f, 0, 0.9f, 40, 40, 44 },
};
static const Use U_HAYS[] = { { -4.8f, -3.6f, U_LOOK, 0, "THE HAY", "Three stacks, and a winter in each one. Smells like the inside of a barn should." },
    { 3.0f, 3.3f, U_LOOK, 0, "THE FEED SACKS", "Feed and seed, stacked by the door for a morning that comes earlier than you think." },
    { -1.0f, 1.2f, U_JOB, JOB_FARM, "HELP WANTED", "A chalked notice: FARM HAND. Hay up, hay down, and a winter in every stack." },
    { 0.8f, 1.2f, U_SHIFT, JOB_FARM, "THE CLIPBOARD", "Clock in for a four hour shift." } };
static const RNpc N_HAYS[] = { { 100, -4.8f, 3.4f, "FARMHAND", { "Hay goes up, hay comes down. That is the whole job.", "Do not sit on the stack. Everybody sits on the stack. It collapses.", "The far field keeps the winter. This barn keeps the far field." } } };
static const Prop P_SILO[] = {
    { -4.6f, -3.9f, -1.6f, -1.0f, 0, 2.2f, 170, 170, 176 }, { -4.6f, -3.9f, -1.6f, -1.0f, 2.2f, 2.4f, 140, 140, 148 },
    { -1.0f, -3.4f, 3.0f, -2.6f, 0, 0.9f, 150, 150, 158 },
    { 1.0f, 1.4f, 3.4f, 2.6f, 0, 0.9f, 190, 170, 130 },
    { 3.4f, -3.9f, 3.7f, -1.0f, 0, 2.8f, 120, 120, 128 },
    { -4.8f, 1.4f, -2.8f, 2.6f, 0, 1.6f, 110, 80, 50 },
};
static const Use U_SILO[] = { { -3.0f, -0.4f, U_LOOK, 0, "THE GRAIN BIN", "Galvanised, cold to the touch, and still half full from a year that went right." },
    { 2.2f, 3.3f, U_LOOK, 0, "THE SACKS", "Sacks of feed with the mill's stamp on them. One is open and the scoop is still in it." },
    { -0.6f, 0.6f, U_JOB, JOB_FARM, "HELP WANTED", "A paper by the auger: FARM HAND. Grain in, grain out, mind the auger." },
    { 0.6f, 0.6f, U_SHIFT, JOB_FARM, "THE GRAIN LOG", "Clock in for a four hour shift." } };
static const RNpc N_SILO[] = { { 102, 0.0f, 2.6f, "FARMHAND", { "Mind the auger. It bites.", "Grain in, grain out. The silo does not care what kind of year it was.", "Steve built the ladder wrong in '96 and we have all climbed it wrong since." } } };

static Room ROOMS[31] = {
    { "QUICK MART", 12, 9, { 220, 220, 210 }, { 230, 226, 216 }, P_QM, N_(P_QM), U_QM, N_(U_QM), N_QM, N_(N_QM), 2 },
    { "WALTON MARKET", 16, 12, { 200, 204, 210 }, { 196, 200, 214 }, P_WM, N_(P_WM), U_WM, N_(U_WM), N_WM, N_(N_WM), 2 },
    { "DR. VANE'S OFFICE", 8, 7, { 90, 60, 50 }, { 150, 140, 150 }, P_VO, N_(P_VO), U_VO, N_(U_VO), N_VO, N_(N_VO), 3 },
    { "GOODWILL", 16, 12, { 190, 180, 160 }, { 200, 196, 186 }, P_GW, N_(P_GW), U_GW, N_(U_GW), N_GW, N_(N_GW), 2 },
    { "BINMART", 12, 9, { 150, 150, 156 }, { 190, 190, 196 }, P_BM, N_(P_BM), U_BM, N_(U_BM), N_BM, N_(N_BM), 2 },
    { "LITTLE ACORNS DAYCARE", 10, 8, { 240, 220, 170 }, { 230, 220, 190 }, P_DC, N_(P_DC), U_DC, N_(U_DC), N_DC, N_(N_DC), 3 },
    { "SHAWN'S FLEA MARKET", 14, 10, { 120, 100, 90 }, { 120, 90, 70 }, P_SH, N_(P_SH), U_SH, N_(U_SH), N_SH, N_(N_SH), 2 },
    { "HONG KONG BUFFET", 12, 9, { 150, 60, 50 }, { 210, 190, 150 }, P_BF, N_(P_BF), U_BFJOB, N_(U_BFJOB), N_BF, N_(N_BF), 3 },
    { "PAPA G'S PIZZA", 9, 7, { 200, 190, 170 }, { 220, 210, 190 }, P_PZ, N_(P_PZ), U_PZ, N_(U_PZ), N_PZ, N_(N_PZ), 2 },
    { "THE BARN", 14, 12, { 150, 120, 80 }, { 150, 44, 40 }, P_BN, N_(P_BN), U_BN, N_(U_BN), N_BN, N_(N_BN), 3 },
    { "THE FARMHOUSE", 9, 7, { 170, 130, 90 }, { 236, 230, 210 }, P_FH, N_(P_FH), U_FH, N_(U_FH), N_FH, N_(N_FH), 3 },
    { "STEVE & REBECCA'S TRAILER", 9, 7, { 150, 112, 80 }, { 214, 206, 194 }, P_TR, N_(P_TR), U_TR, N_(U_TR), N_TR, N_(N_TR), 3 },
    { "THE CHICKEN COOP", 10, 8, { 150, 120, 84 }, { 170, 150, 120 }, P_CK, N_(P_CK), U_CK, N_(U_CK), N_CK, N_(N_CK), 3 },
    { "THE PALOMINO", 14, 11, { 70, 20, 50 }, { 40, 16, 36 }, P_PAL, N_(P_PAL), U_PAL, N_(U_PAL), N_PAL, N_(N_PAL), 3 },
    { "HEMAVATI'S BELTS", 10, 8, { 160, 130, 90 }, { 214, 180, 120 }, P_BLT, N_(P_BLT), U_BLT, N_(U_BLT), N_BLT, N_(N_BLT), 2 },
    { "JANICE'S HOUSE", 12, 9, { 220, 190, 150 }, { 240, 226, 200 }, P_JAN, N_(P_JAN), U_JAN, N_(U_JAN), N_JAN, N_(N_JAN), 2 },
    { "YOUR APARTMENT", 10, 8, { 190, 160, 130 }, { 232, 222, 206 }, aprops, 0, auses, 0, NULL, 0, 3 },
    { "LAKEWOOD GYM", 14, 10, { 70, 74, 84 }, { 120, 124, 134 }, P_GYM, N_(P_GYM), U_GYM, N_(U_GYM), N_GYM, N_(N_GYM), 2 },
    { "THE CROSSROADS DINER", 12, 9, { 220, 200, 170 }, { 180, 70, 60 }, P_DIN, N_(P_DIN), U_DIN, N_(U_DIN), N_DIN, N_(N_DIN), 2 },
    { "THE MOTEL ROOM", 10, 8, { 170, 150, 120 }, { 220, 206, 184 }, P_MO, N_(P_MO), U_MO, N_(U_MO), N_MO, N_(N_MO), 3 },
    { "A HOUSE", 10, 8, { 190, 170, 140 }, { 228, 218, 200 }, P_HS, N_(P_HS), U_HS, N_(U_HS), N_HS, N_(N_HS), 3 },
    { "THE AUTO SHOP", 14, 10, { 96, 96, 100 }, { 60, 62, 70 }, P_AUTO, N_(P_AUTO), U_AUTO, N_(U_AUTO), N_AUTO, N_(N_AUTO), 2 },
    { "STORAGE UNIT", 10, 8, { 150, 152, 156 }, { 60, 74, 96 }, P_STOR, N_(P_STOR), U_STOR, N_(U_STOR), N_STOR, N_(N_STOR), 2 },
    { "THE HAUL YARD", 14, 10, { 170, 150, 116 }, { 190, 190, 196 }, P_HAUL, N_(P_HAUL), U_HAUL, N_(U_HAUL), N_HAUL, N_(N_HAUL), 3 },
    { "BAIT AND TACKLE", 10, 8, { 120, 92, 60 }, { 60, 80, 56 }, P_BAIT, N_(P_BAIT), U_BAIT, N_(U_BAIT), N_BAIT, N_(N_BAIT), 3 },
    { "PAWN AND PAWN", 12, 9, { 90, 80, 62 }, { 40, 60, 48 }, P_PAWN, N_(P_PAWN), U_PAWN, N_(U_PAWN), N_PAWN, N_(N_PAWN), 2 },
    { "WASH AND DRY", 14, 10, { 200, 210, 220 }, { 80, 140, 190 }, P_LAUN, N_(P_LAUN), U_LAUN, N_(U_LAUN), N_LAUN, N_(N_LAUN), 2 },
    { "THE HAY SHED", 14, 12, { 150, 120, 80 }, { 90, 66, 44 }, P_HAYS, N_(P_HAYS), U_HAYS, N_(U_HAYS), N_HAYS, N_(N_HAYS), 3 },
    { "THE SILO SHED", 10, 8, { 170, 170, 176 }, { 120, 120, 128 }, P_SILO, N_(P_SILO), U_SILO, N_(U_SILO), N_SILO, N_(N_SILO), 3 },
    { "YOUR HOUSE", 12, 10, { 200, 180, 150 }, { 236, 224, 204 }, aprops, 0, auses, 0, NULL, 0, 3 },
    { "CRYSTAL PALACE", 14, 11, { 60, 22, 70 }, { 150, 40, 110 }, P_CLUB, N_(P_CLUB), U_CLUB, N_(U_CLUB), N_CLUB, N_(N_CLUB), 1 },
};

// Two rooms change with a finished story. They are whole records, so the name, the props and the people
// always agree with the sign on the building.
static const Room R_JEWEL = { "FRIENDSHIP BRACELETS", 12, 9, { 236, 196, 210 }, { 224, 190, 202 }, P_JM, N_(P_JM), U_JM, N_(U_JM), N_JM, N_(N_JM), 2 };
static const Room R_HDL = { "HDL OFFICE", 8, 7, { 96, 108, 116 }, { 160, 176, 182 }, P_VO, N_(P_VO), U_HO, N_(U_HO), N_VO, N_(N_VO), 3 };
static int is_home_room(int id) { return id == 16 || id == 29; }   // 16 YOUR APARTMENT, 29 YOUR HOUSE
static const Room *room_for(int id)
{
    if (id == 2 && unlocks[UN_AUSTIN]) return &R_HDL;
    if (id == 4 && unlocks[UN_REBECCA]) return &R_JEWEL;
    if (is_home_room(id)) { apt_fill(); ROOMS[id].np = apt_np; ROOMS[id].nu = apt_nu; return &ROOMS[id]; }
    return &ROOMS[id];
}

static u32 rpool[9000];
static const u32 *dl_room;
static void build(const Room *r)
{
    float w = r->w / 2, d = r->d / 2;
    rec_pool(rpool, REC_WORDS(rpool));
    rec_begin();
    poly(31, 0);
    BIND(0);
    BEGIN(GL_QUADS);
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {                // checkered floor
        int a = (i + j) & 1;
        C(r->fl[0] - a * 14, r->fl[1] - a * 14, r->fl[2] - a * 14);
        float x0 = -w + i * r->w / 4, z0 = -d + j * r->d / 4;
        V(x0, 0, z0); V(x0 + r->w / 4, 0, z0); V(x0 + r->w / 4, 0, z0 + r->d / 4); V(x0, 0, z0 + r->d / 4);
    }
    END();
    box(-w, 0, -d - 0.2f, w, 3.0f, -d, r->wl[0], r->wl[1], r->wl[2]);
    box(-w - 0.2f, 0, -d, -w, 3.0f, d, r->wl[0] * 5 / 6, r->wl[1] * 5 / 6, r->wl[2] * 5 / 6);
    box(w, 0, -d, w + 0.2f, 3.0f, d, r->wl[0] * 5 / 6, r->wl[1] * 5 / 6, r->wl[2] * 5 / 6);
    box(-w, 0, -d, w, 0.12f, -d + 0.05f, 40, 40, 46);
    box(-1.0f, 0, d - 0.1f, 1.0f, 0.02f, d + 0.3f, 240, 220, 80);            // doormat: the way out
    for (int i = 0; i < r->np; i++) { const Prop *p = &r->p[i]; box(p->x0, p->y0, p->z0, p->x1, p->y1, p->z1, p->r, p->g, p->b); }
    dl_room = rec_end();
    rec_pool(NULL, 0);
}

/* ---- the twelve town looks ---------------------------------------------------------------------
 * One table feeds the body and the portrait card, so a person looks the same in the street, in the
 * date scene and in the morning scene. 5, 6 and 7 are the three women of the block (JANICE, HEMAVATI,
 * MARIAH); 8 to 11 are the older and younger faces the crowd needed once every person could be met. */
typedef struct { u8 sex, skin, hair, hairc, eyes, beard, top, pants, boots; float h, b; } TownLook;
/* North Memphis is a majority Black neighborhood: the block's people are Black, with dark skin tones,
 * natural hair and 90s street clothes. (The old table was the Lakewood wrestling town's mostly white cast.) */
static const TownLook TL[12] = {
    { 0, 7, HAIR_SHORT, 0, 1, 1, 3, 2, 4, 0.94f, 0.90f },   /* young man, dark tone, green tee */
    { 1, 6, HAIR_LONG, 0, 1, 0, 0, 2, 5, 0.97f, 0.93f },    /* woman, red top */
    { 0, 7, HAIR_BALD, 0, 0, 2, 1, 2, 4, 1.00f, 1.00f },    /* older man, blue */
    { 1, 8, HAIR_CURLY, 0, 1, 0, 6, 4, 5, 1.03f, 1.05f },   /* woman, gold top */
    { 0, 6, HAIR_SHORT, 0, 4, 1, 3, 1, 4, 1.06f, 1.11f },   /* tall man, green tee */
    { 1, 7, HAIR_PONY, 0, 1, 0, 5, 1, 5, 0.93f, 0.90f },    /* JANICE */
    { 1, 8, HAIR_BUN, 0, 1, 0, 2, 4, 5, 0.90f, 0.93f },     /* HEMAVATI */
    { 1, 6, HAIR_LONG, 1, 1, 0, 8, 4, 4, 0.94f, 0.95f },    /* MARIAH */
    { 1, 7, HAIR_BUN, 0, 1, 0, 4, 2, 4, 0.92f, 0.88f },     /* an older woman */
    { 0, 8, HAIR_SHORT, 0, 1, 3, 5, 2, 4, 0.95f, 1.03f },   /* an older man */
    { 1, 7, HAIR_CURLY, 0, 1, 0, 0, 4, 5, 0.96f, 0.92f },   /* a younger woman */
    { 0, 6, HAIR_MULLET, 0, 1, 2, 6, 4, 4, 0.98f, 1.00f },  /* a younger man */
};
static Look town[12];
const Look *town_look(int i)
{
    static int ready;
    if (!ready) {
        ready = 1;
        for (int k = 0; k < 12; k++) {
            const TownLook *t = &TL[k];
            npc_look(&town[k], t->sex, t->skin, t->hair, t->hairc, t->eyes, t->beard, t->top, t->pants, t->boots, t->h, t->b);
        }
    }
    if (i < 0) i = 0;
    return &town[i % 12];
}
/* The 46x46 portrait card for any townsperson, painted with the same face painter as their body. */
const u16 *town_portrait(int i)
{
    static u16 buf[46 * 46];
    static int built = -1;
    if (i < 0) i = 0;
    i %= 12;
    if (built != i) {
        built = i;
        const TownLook *t = &TL[i];
        npc_portrait(t->sex, t->skin, t->hair, t->hairc, t->eyes, t->beard, buf);
    }
    return buf;
}

static void wrap2(u16 *fb, int x, int y, int w, const char *s, u16 col)
{
    char line[80]; int ll = 0, cx = 0; char word[48]; int wl = 0;
    for (int i = 0;; i++) {
        char ch = s[i];
        if (ch == ' ' || ch == 0) {
            word[wl] = 0;
            int ww = text_width(font_ui_bin, word) + 4;
            if (cx + ww > w && ll) { line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col); y += 13; ll = 0; cx = 0; }
            for (int k = 0; k < wl; k++) line[ll++] = word[k];
            line[ll++] = ' '; cx += ww; wl = 0;
            if (ch == 0) break;
        } else if (wl < 47) word[wl++] = ch;
    }
    line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col);
}

/* ---- the belt wall: the owner's three paintings, one at a time, with the name and the champion ---- */
static void belt_gallery(u16 *sub)
{
    static const void *const ART[BELT_COUNT] = { belt_world_bin, belt_womens_bin, belt_extreme_bin };
    int sel = 0;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4, 3, 6 + y / 30));
        fill_rect(fb, 0, 0, 256, 22, RGB15(11, 8, 4)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "HEMAVATI'S BELTS", RGB15(31, 26, 8));
        const u16 *art = (const u16 *)ART[sel];
        int ax = (256 - 208) / 2, ay = 40;
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 208; x++) {
                u16 px = art[y * 208 + x];
                if (px) fb[(ay + y) * 256 + ax + x] = px | BIT(15);     // 0 is the black backdrop: let the room show through
            }
        draw_text_c(fb, font_big_bin, 128, 111, BELT_NAME[sel], RGB15(31, 24, 8));
        char b[48];
        if (belt_holder[sel] >= 0) sprintf(b, "CHAMPION: %s", cast_name(belt_holder[sel])); else strcpy(b, "VACANT");
        draw_text_c(fb, font_ui_bin, 128, 130, b, RGB15(26, 27, 31));
        draw_text_c(fb, font_ui_bin, 128, 146, "THE GOLD IS REAL. THE STORIES ARE BETTER.", RGB15(17, 19, 24));
        draw_text_c(fb, font_ui_bin, 128, 175, "LEFT / RIGHT: NEXT BELT    B: STEP BACK", RGB15(22, 23, 28));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan();
            u32 k = keys_down();
            if (k & (KEY_A | KEY_B | KEY_START)) return;
            if (k & (KEY_LEFT | KEY_UP)) { sel = (sel + BELT_COUNT - 1) % BELT_COUNT; sfx(SFX_UI); break; }
            if (k & (KEY_RIGHT | KEY_DOWN)) { sel = (sel + 1) % BELT_COUNT; sfx(SFX_UI); break; }
        }
    }
}

static const char *shop_buy(int i)
{
    static char b[96];
    if (owned & (1u << i)) return "You already have one of those.";
    int cost = SHOP_COST[i] * (100 - room_disc) / 100;
    if (money < cost) return "You can't afford that. A shift or two would fix it.";
    money -= cost; owned |= (u16)(1u << i); sfx(SFX_COIN); game_save();
    if (i == SHOP_FOOD) food_days = 7;                  /* the basket lasts a week, then the kitchen is empty */
    if (!apartment) { sprintf(b, "%s. It goes into storage until you rent a place.", SHOP_NAME[i]); return b; }
    sprintf(b, "%s is yours. It's in your home now.", SHOP_NAME[i]);
    return b;
}

/* One beer from the cooler or the bar: $4, and the effects are world.c's (`drinks`). */
static const char *drink_one(void)
{
    static char b[96];
    int cost = 4 * (100 - room_disc) / 100;
    if (money < cost) return "Four dollars. You have less than that.";
    money -= cost; drinks++; game_save(); sfx(SFX_COIN);
    if (drinks > 8) sprintf(b, "That is %d. The room is starting to swim and the pickup will fight you.", drinks);
    else if (drinks >= 2) sprintf(b, "That is %d. You feel slower and a lot stronger.", drinks);
    else sprintf(b, "That is %d. Cold, and the night is young.", drinks);
    return b;
}

static const char *shop_sell(int i)
{
    static char b[96];
    if (!(owned & (1u << i))) return "You do not own that.";
    int back = SHOP_COST[i] / 2;
    owned &= (u16)~BIT(i); money += back; sfx(SFX_COIN);
    if (i == SHOP_FOOD) food_days = 0;               /* the basket goes with it */
    game_save();
    sprintf(b, "%s sold for $%d.", SHOP_NAME[i], back);
    return b;
}

static const char *buy(int item)
{
    static const int COST[6] = { 2, 60, 8, 3, 5, 1 };
    if (item == B_HANDHELD && has_handheld) return "You already own one. Open it from the START menu.";
    int cost = COST[item] * (100 - room_disc) / 100;
    if (money < cost) return "You can't afford that.";
    money -= cost; sfx(SFX_COIN);
    switch (item) {
    case B_SLUSHIE: spirit_bonus += 25; return "Brain freeze. Worth it. (+spirit next match)";
    case B_HANDHELD: has_handheld = 1; game_save(); return "It's yours! Press START outside to play any arcade game.";
    case B_PLATE: spirit_bonus += 50; return "Three plates later, you feel unstoppable. (+spirit next match)";
    case B_SLICE: spirit_bonus += 15; return "Hot. Fast. (+spirit next match)";
    case B_HOTDOG: spirit_bonus += 8; return "Bold choice. (+a little spirit)";
    default: {
        static const char *T[6] = { "You got a TRIPLE T figure!", "You got a BALLERINA CAPPUCCINA!", "You got a BARONE BRODO figure!", "You got a golden TRIPLE T!", "You got a tiny soup ladle!", "You got the full set! Shawn nods with respect." };
        if (toys < 6) toys++;
        return T[toys - 1];
    } }
}

/* ---- THE PALOMINO, built on GTA V's Vanilla Unicorn --------------------------------------------
 * The loop is the one Rockstar built. Tip the girl on stage and she remembers it. Pay for a private
 * dance and you can flirt (safe) or touch (worth more, and the bouncer may see you); three catches and
 * you are out on the pavement. Fill her bar and she may write her number down. The number is what lets
 * you call her after seven and ask her out, and a night out ends with her as your partner, which is the
 * person you wake up next to the next morning. */
static const int DANCER[CLUB_N] = { C_SLOT12, 107 };     // RONDA, who wrestles and dances here; MARIAH
int club_dancer_id(int i) { return DANCER[i]; }
static const char *dancer_name(int i) { return person_name(DANCER[i]); }
static const u16 *dancer_card(int i) { return DANCER[i] < 100 ? cast_portrait(DANCER[i]) : town_portrait(DANCER[i] - 100); }
static const Look *dancer_look(int i) { return DANCER[i] < 100 ? cast_look(DANCER[i]) : town_look(DANCER[i] - 100); }

/* The dancer in her private-room outfit: a bikini, and once topless is set, no top. Each person gets two
 * cached looks (bikini and topless), both baked once, so the street and ring looks never change and the
 * display-list pool never grows again when the top goes off or comes back on. */
static const Look *club_look(const Look *src, int topless)
{
    static Look cache[4][2]; static const Look *csrc[4]; static int next;
    int slot = -1, st = topless ? 1 : 0;
    for (int i = 0; i < 4; i++) if (csrc[i] == src) { slot = i; break; }
    if (slot < 0) { slot = next++ & 3; csrc[slot] = src; memset(cache[slot], 0, sizeof cache[slot]); }
    if (!cache[slot][0].club) build_club_look(&cache[slot][0], src, 0);
    if (st && !cache[slot][1].club) {
        cache[slot][1] = cache[slot][0];                  /* same body: only the torso is rebuilt bare */
        build_club_look(&cache[slot][1], &cache[slot][0], 1);
    }
    return &cache[slot][st];
}
static char lap_out[160];

static void ellipse_fill(u16 *fb, int cx, int cy, int rx, int ry, u16 col)
{
    for (int y = -ry; y <= ry; y++) {
        float k = 1.0f - (float)(y * y) / (float)(ry * ry + 1);
        int w = (int)(rx * sqrtf(k > 0 ? k : 0));
        fill_rect(fb, cx - w, cy + y, cx + w + 1, cy + y + 1, col);
    }
}
/* the dancer's opinion of you, drawn as a bar: the same meter the private dance fills */
static void like_bar(u16 *fb, int x, int y, int w, int v, int max)
{
    fill_rect(fb, x, y, x + w, y + 8, RGB15(4, 3, 5));
    fill_rect(fb, x + 1, y + 1, x + w - 1, y + 7, RGB15(9, 3, 8));
    int f = (w - 2) * (v > max ? max : v) / max;
    if (f > 0) fill_rect(fb, x + 1, y + 1, x + 1 + f, y + 7, RGB15(31, 6 + v, 18));
    draw_text(fb, font_ui_bin, x + w + 5, y - 1, "LIKE", RGB15(26, 18, 22));
}

/* ---- a meal at a table: you sit down, the plate arrives, you eat ---------------------------------
 * The cutscene runs on the bottom screen while the room stays on top: the table, the window, the
 * waiter walking in with the tray, then the plate set down in front of you with the steam still on it. */
static const char *meal_order(u16 *sub, const char *where, int price)
{
    static char out[96];
    static const char *const BEAT[3] = {
        "You sit down by the window. The menu is one page, and the coffee comes without asking.",
        "Your food is on the way. The kitchen door swings, and the plate rides out on a tray.",
        "The plate lands in front of you, still steaming. You eat it while it is hot.",
    };
    price = price * (100 - room_disc) / 100;
    if (money < price) return "A table here costs money you do not have.";
    money -= price; spirit_bonus += price * 3;
    int beat = 0, t = 0;
    while (1) {
        frame++; input_scan();
        u32 kd = keys_down();
        if (kd & KEY_B) break;
        if (kd & (KEY_A | KEY_START)) { if (beat < 2) { beat++; t = 0; } else break; }
        t++;
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(11, 7, 4 + y / 44));
        fill_rect(fb, 0, 0, 256, 22, RGB15(4, 4, 8)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, where, RGB15(31, 27, 10));
        wrap2(fb, 10, 28, 236, BEAT[beat], RGB15(31, 31, 31));
        fill_rect(fb, 20, 78, 88, 124, RGB15(30, 24, 14)); fill_rect(fb, 24, 82, 84, 120, RGB15(12, 17, 24));
        fill_rect(fb, 26, 98, 82, 100, RGB15(26, 24, 28));                                  /* the window bar */
        fill_rect(fb, 172, 80, 238, 118, RGB15(30, 22, 8)); fill_rect(fb, 176, 84, 234, 114, RGB15(15, 9, 6));
        if (beat == 1) {                                                                   /* the waiter */
            int x = 300 - t * 6; if (x < 150) x = 150;
            fill_rect(fb, x + 4, 96, x + 28, 116, RGB15(230, 230, 224));                    /* his shirt */
            fill_rect(fb, x + 6, 116, x + 26, 150, RGB15(20, 22, 30));
            ellipse_fill(fb, x + 16, 88, 10, 11, RGB15(22, 15, 11));                      /* the head */
            fill_rect(fb, x - 2, 118, x + 34, 121, RGB15(28, 24, 16));                    /* the tray */
            ellipse_fill(fb, x + 16, 114, 10, 4, RGB15(30, 30, 30));                      /* the plate */
            ellipse_fill(fb, x + 16, 113, 6, 3, RGB15(28, 18, 8));
        }
        fill_rect(fb, 0, 146, 256, 192, RGB15(18, 10, 7)); fill_rect(fb, 0, 146, 256, 151, RGB15(30, 18, 11));
        if (beat >= 2) {                                                                   /* the plate at your place */
            ellipse_fill(fb, 120, 168, 46, 14, RGB15(23, 23, 25));
            ellipse_fill(fb, 120, 163, 40, 13, RGB15(30, 30, 30));
            ellipse_fill(fb, 120, 162, 28, 9, RGB15(20, 12, 6));
            ellipse_fill(fb, 110, 160, 8, 4, RGB15(26, 18, 8)); ellipse_fill(fb, 130, 165, 8, 4, RGB15(30, 20, 10));
            for (int k = 0; k < 3; k++) { int sx = 106 + k * 13; fill_rect(fb, sx, 140 - k * 3, sx + 2, 146, RGB15(26, 26, 30)); }
            ellipse_fill(fb, 192, 164, 13, 6, RGB15(26, 26, 30)); fill_rect(fb, 179, 166, 206, 170, RGB15(20, 20, 24));
        }
        fill_rect(fb, 0, 178, 256, 192, 0);
        draw_text(fb, font_ui_bin, 6, 180, "A: NEXT   B: GET UP", RGB15(26, 24, 14));
        { char b[24]; sprintf(b, "$%d", price); draw_text(fb, font_ui_bin, 220, 180, b, RGB15(31, 27, 8)); }
        ui_flip(sub);
    }
    game_save(); sfx(SFX_OK);
    sprintf(out, "%s, $%d, and the plate goes back clean. You feel ready for anything.", where, price);
    return out;
}

/* ---- the stage: tip her ------------------------------------------------------------------------ */
static const char *club_tip_run(u16 *sub)
{
    static char out[112];
    static const int COST[3] = { 5, 20, 50 };
    int who = 0, amt = 1;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(9 + y / 40, 2, 7 + y / 50));
        fill_rect(fb, 0, 0, 256, 22, RGB15(14, 3, 11)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "THE STAGE", RGB15(31, 26, 10));
        const u16 *pp = dancer_card(who);
        if (pp) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(32 + y) * 256 + 12 + x] = pp[y * 46 + x] | BIT(15);
        draw_text(fb, font_big_bin, 66, 32, dancer_name(who), RGB15(31, 22, 24));
        like_bar(fb, 66, 50, 140, club_like[who], 10);
        { char b[32]; sprintf(b, "TIPPED  $%d", club_tips[who]); draw_text(fb, font_ui_bin, 66, 62, b, RGB15(28, 20, 22)); }
        { char b[32]; sprintf(b, "CASH  $%d", money); draw_text(fb, font_ui_bin, 66, 74, b, RGB15(31, 27, 8)); }
        for (int i = 0; i < 3; i++) {
            int y = 92 + i * 17; char b[20]; int cost = COST[i] * (100 - room_disc) / 100;
            sprintf(b, "TIP $%d", cost);
            if (i == amt) fill_rect(fb, 10, y - 2, 116, y + 13, RGB15(26, 8, 14));
            draw_text(fb, font_big_bin, 16, y, b, money >= cost ? RGB15(31, 31, 31) : RGB15(15, 10, 10));
        }
        draw_text(fb, font_ui_bin, 6, 140, "The red curtain by the door is the PRIVATE ROOM.", RGB15(24, 18, 24));
        draw_text(fb, font_ui_bin, 6, 152, "A tap on the stage goes a long way here.", RGB15(22, 18, 22));
        draw_text(fb, font_ui_bin, 6, 164, "LEFT/RIGHT: WHO   UP/DOWN: HOW MUCH", RGB15(24, 18, 20));
        draw_text(fb, font_ui_bin, 6, 176, "A: TIP   B: BACK", RGB15(28, 26, 12));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan();
            u32 k = keys_down();
            if (k & KEY_B) return "You keep your wallet shut.";
            if (k & (KEY_LEFT | KEY_RIGHT)) { who = (who + 1) % CLUB_N; sfx(SFX_UI); break; }
            if (k & (KEY_UP | KEY_DOWN)) { amt = (amt + ((k & KEY_UP) ? 2 : 1)) % 3; sfx(SFX_UI); break; }
            if (k & KEY_A) {
                int base = COST[amt], cost = base * (100 - room_disc) / 100;
                if (money < cost) { sfx(SFX_BELL); break; }
                money -= cost; sfx(SFX_COIN);
                int ti = club_tips[who] + cost; club_tips[who] = (u8)(ti > 240 ? 240 : ti);
                int st = base >= 50 ? 3 : base >= 20 ? 2 : 1;
                int li = club_like[who] + st; club_like[who] = (u8)(li > 10 ? 10 : li);
                game_save();
                sprintf(out, "%s takes the $%d, leans off the pole and looks right at you. She will remember that.", dancer_name(who), cost);
                return out;
            }
        }
    }
}

/* ---- the private room: the lap dance, and the number -------------------------------------------- */
/* Built on GTA V's Vanilla Unicorn private dance: $40 for one song. Hold A to flirt (safe, slow) and
 * hold X to touch (fast, and the LIKE bar fills faster), switching between them for a small bonus.
 * The bouncer walks past a gap in the curtain and watches through it; touching while he watches gets
 * you caught. Three catches and you are thrown out. The LIKE bar sits in the lower-right corner and
 * carries over between visits. At the end of the song a full bar offers GO WITH HER or a DOUBLE
 * DANCE (both dancers, $40), and an unfilled bar offers another dance for $40. Leaving with a full
 * bar gets her number. She dances in a bikini; on the third move she slips her top off. */
#define LAP_MOVES 6
#define LAP_MOVE_F 200
static const char *const LAP_NAME[LAP_MOVES] = { "SLOW SWAY", "LOOK BACK", "CHAIR DIP", "CLOSE SWAY", "SPIN", "FINAL DIP" };
static const char *const LAP_LINE[LAP_MOVES] = {
    "She finds the beat and sways on the spot.",
    "She turns away and looks over her shoulder.",
    "She bends low, hair sweeping the floor.",
    "She steps close enough to hear her breathe.",
    "A quick spin, then she catches your eye.",
    "One last slow dip while the song runs out.",
};
static const int LAP_CAM[LAP_MOVES] = { 0, 1, 2, 3, 0, 2 };
static const float LAP_X[LAP_MOVES] = { 0.0f, 0.12f, -0.10f, 0.0f, 0.0f, 0.08f };
static const float LAP_Z[LAP_MOVES] = { 1.45f, 1.45f, 1.15f, 0.78f, 1.25f, 1.35f };

static void lap_pose(int m, float k, Pose *p)
{
    memset(p, 0, sizeof *p);
    p->py = -MAT_Y;
    float ph = frame * 0.055f, s = sinf(ph), c = cosf(ph);
    switch (m) {
    case 0:   /* slow sway: weight rolls hip to hip, arms up in her hair */
        p->torso = 6 + 5 * s; p->head = -6; p->twist = 16 * s; p->hipy = 14 * s; p->bank = 5 * s;
        p->sh[0] = 150 + 16 * s; p->sh[1] = 150 - 16 * s; p->el[0] = p->el[1] = 58;
        p->roll[0] = p->roll[1] = 24;
        p->hip[0] = 10 + 18 * s; p->hip[1] = 10 - 18 * s;
        p->hroll[0] = 6 + 6 * s; p->hroll[1] = 6 - 6 * s;
        p->kn[0] = 26 - 10 * s; p->kn[1] = 26 + 10 * s;
        p->py = -MAT_Y - 0.04f * fabsf(s);
        break;
    case 1:   /* look back: back to the room, one hand at her hip, one in her hair */
        p->torso = -6 + 4 * s; p->head = -14 - 6 * s; p->twist = -20 + 10 * s; p->hipy = 8 * s;
        p->sh[0] = 26 + 8 * s; p->sh[1] = 150 + 10 * s;
        p->roll[0] = 46; p->roll[1] = 20; p->el[0] = 96; p->el[1] = 70;
        p->hip[0] = 12 + 10 * s; p->hip[1] = 12 - 10 * s; p->kn[0] = p->kn[1] = 22;
        p->py = -MAT_Y - 0.02f * fabsf(s);
        break;
    case 2:   /* chair dip: knees bend, she leans back and sweeps the floor */
        p->torso = -26 - 6 * c; p->head = 10; p->bank = 7 * s; p->twist = 10 * s;
        p->sh[0] = 62 + 14 * s; p->sh[1] = 62 - 14 * s;
        p->roll[0] = p->roll[1] = 56; p->el[0] = p->el[1] = 24;
        p->hip[0] = 34 + 8 * s; p->hip[1] = 34 - 8 * s; p->hroll[0] = p->hroll[1] = 10;
        p->kn[0] = p->kn[1] = 52;
        p->py = -MAT_Y - 0.20f - 0.05f * c;
        break;
    case 3:   /* close sway: she is right in front of you, hands at your shoulders */
        p->torso = 12 + 4 * s; p->head = -6; p->twist = 10 * s; p->hipy = 10 * s;
        p->sh[0] = 80 + 8 * s; p->sh[1] = 80 - 8 * s; p->el[0] = p->el[1] = 30;
        p->roll[0] = p->roll[1] = 26;
        p->hip[0] = 10 + 14 * s; p->hip[1] = 10 - 14 * s;
        p->kn[0] = 22 - 8 * s; p->kn[1] = 22 + 8 * s;
        p->py = -MAT_Y - 0.03f * fabsf(s);
        break;
    case 4:   /* spin: arms out, around on her heel and back to face you */
        p->torso = 4; p->head = -4; p->bank = 4 * s;
        p->sh[0] = 88 + 8 * s; p->sh[1] = 88 - 8 * s;
        p->roll[0] = p->roll[1] = 74; p->el[0] = p->el[1] = 14;
        p->hip[0] = 8 + 10 * s; p->hip[1] = 8 - 10 * s; p->kn[0] = p->kn[1] = 18;
        p->py = -MAT_Y - 0.05f * fabsf(s);
        break;
    default:  /* final dip: one arm high, one out, the last pose of the song */
        p->torso = -30 + 6 * (1 - k); p->head = 12; p->bank = -8;
        p->sh[0] = 132 + 8 * s; p->sh[1] = 70 - 6 * s;
        p->roll[0] = 30; p->roll[1] = 58; p->el[0] = 64; p->el[1] = 28;
        p->hip[0] = 14; p->hip[1] = 34; p->hroll[1] = 8;
        p->kn[0] = 20; p->kn[1] = 46;
        p->py = -MAT_Y - 0.14f * k;
        break;
    }
}

static float lap_yaw(int m, float k)
{
    if (m == 1) return 330.0f + 8.0f * sinf(frame * 0.055f);
    if (m == 4) { float e = k * k * (3.0f - 2.0f * k); return 180.0f + 360.0f * e; }
    return 180.0f;
}

/* mirror a pose left-to-right for the second dancer in a double dance */
static void lap_mirror(Pose *p)
{
    float t;
    t = p->sh[0]; p->sh[0] = p->sh[1]; p->sh[1] = t;
    t = p->roll[0]; p->roll[0] = p->roll[1]; p->roll[1] = t;
    t = p->el[0]; p->el[0] = p->el[1]; p->el[1] = t;
    t = p->hip[0]; p->hip[0] = p->hip[1]; p->hip[1] = t;
    t = p->hroll[0]; p->hroll[0] = p->hroll[1]; p->hroll[1] = t;
    t = p->kn[0]; p->kn[0] = p->kn[1]; p->kn[1] = t;
    p->twist = -p->twist; p->hipy = -p->hipy; p->bank = -p->bank;
}

static const char *club_lap_run(u16 *sub, int player)
{
    char *out = lap_out;
    int who = 0;
    int lap_cost = 40 * (100 - room_disc) / 100;
    char pick_msg[64]; pick_msg[0] = 0;
    (void)player;
    while (1) {                                                  /* pick her and pay */
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(8 + y / 40, 2, 6 + y / 50));
        fill_rect(fb, 0, 0, 256, 22, RGB15(14, 3, 11)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "THE PRIVATE ROOM", RGB15(31, 26, 10));
        const u16 *pp = dancer_card(who);
        if (pp) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(36 + y) * 256 + 14 + x] = pp[y * 46 + x] | BIT(15);
        draw_text(fb, font_big_bin, 68, 36, dancer_name(who), RGB15(31, 22, 24));
        like_bar(fb, 68, 54, 140, club_like[who], 10);
        { char lb[32]; sprintf(lb, "LAP DANCE  $%d", lap_cost); draw_text(fb, font_ui_bin, 68, 68, lb, money >= lap_cost ? RGB15(31, 27, 8) : RGB15(15, 10, 10)); }
        /* both dancers are on screen by name, so nobody pays for one and wonders where the other was */
        draw_text(fb, font_ui_bin, 12, 88, "RONDA", who == 0 ? RGB15(31, 26, 10) : RGB15(16, 12, 18));
        draw_text(fb, font_ui_bin, 70, 88, "MARIAH", who == 1 ? RGB15(31, 26, 10) : RGB15(16, 12, 18));
        draw_text(fb, font_ui_bin, 140, 88, "LEFT/RIGHT: SWAP", RGB15(22, 18, 22));
        draw_text(fb, font_ui_bin, 12, 100, "One private lap dance. No refunds.", RGB15(26, 24, 26));
        draw_text(fb, font_ui_bin, 12, 112, "Hold A to FLIRT (safe). Hold X to TOUCH.", RGB15(22, 20, 24));
        draw_text(fb, font_ui_bin, 12, 124, "Touch fills LIKE faster. Watch the curtain", RGB15(22, 20, 24));
        draw_text(fb, font_ui_bin, 12, 136, "gap: the bouncer throws you out on the", RGB15(22, 20, 24));
        draw_text(fb, font_ui_bin, 12, 148, "third catch. Fill LIKE to leave with her.", RGB15(22, 20, 24));
        if (pick_msg[0]) draw_text(fb, font_ui_bin, 6, 162, pick_msg, RGB15(31, 10, 10));
        { char lb[48]; if (money >= lap_cost) sprintf(lb, "A: PAY $%d   B: BACK", lap_cost); else sprintf(lb, "A: PAY (NEED $%d MORE)  B: BACK", lap_cost - money); draw_text(fb, font_ui_bin, 6, 176, lb, RGB15(28, 26, 12)); }
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan();
            u32 k = keys_down();
            if (k & KEY_B) return "You let the curtain fall shut.";
            if (k & (KEY_LEFT | KEY_RIGHT)) { who = (who + 1) % CLUB_N; pick_msg[0] = 0; sfx(SFX_UI); break; }
            if (k & KEY_A) {
                if (money < lap_cost) { sfx(SFX_BELL); sprintf(pick_msg, "NOT ENOUGH CASH. YOU NEED $%d MORE.", lap_cost - money); break; }
                money -= lap_cost; game_save();
                goto dance;
            }
        }
    }
dance:;
    int who2 = (who + 1) % CLUB_N;
    float fill = club_like[who] * 10.0f;
    if (fill > 100.0f) fill = 100.0f;
    int caught = 0, dbl = 0;
    while (1) {                                                  /* one song; loops for another or a double dance */
        int move_i = 0, t = 0, blend = 16, msg_t = 0, warn = 0;
        int bt = 0, last_act = 0, since_switch = 100, touch_seen = 0, over = 0, full_said = 0, top_off = 0;
        char msg[80]; msg[0] = 0;
        const Look *lk = dancer_look(who), *lk2 = dancer_look(who2);
        Pose p, p0; memset(&p, 0, sizeof p); lap_pose(0, 0, &p); p0 = p;
        float curyaw = 180, p0yaw = 180, curx = LAP_X[0], curz = LAP_Z[0], p0x = curx, p0z = curz;
        glClearColor(4, 1, 6, 31);
        while (!over) {
            frame++; input_scan();
            u32 kd = keys_down(), kh = keys_held();
            if (kd & KEY_B) { over = 2; break; }
            int touch = (kh & KEY_X) != 0;
            int flirt = !touch && (kh & KEY_A) != 0;
            int act = touch ? 2 : (flirt ? 1 : 0);
            int phase = bt < 210 ? 0 : bt < 250 ? 1 : bt < 320 ? 2 : 3;   /* away, walking past, watching, moving on */
            /* flirting is safe; touching fills faster; switching between them adds a small bonus */
            if (act) {
                if (act != last_act) {
                    if (last_act && since_switch >= 10) { fill += 2.0f; if (fill > 100.0f) fill = 100.0f; }
                    if (last_act) since_switch = 0;
                    last_act = act;
                }
                since_switch++;
                fill += act == 2 ? 0.22f : 0.085f;
                if (fill > 100.0f) fill = 100.0f;
            }
            if (touch && phase == 2) {
                touch_seen++;
                if (touch_seen >= 10) {
                    caught++; warn = 90; bt = 0; touch_seen = 0; since_switch = 100; last_act = 0;
                    sfx(SFX_BELL);
                    if (caught >= 3) { over = 3; break; }
                    sprintf(msg, "He caught you touching! Warning %d of 3.", caught);
                    msg_t = 90;
                }
            } else touch_seen = 0;
            if (warn > 0) warn--;
            if (msg_t > 0) msg_t--;
            if (!full_said && fill >= 100.0f) {
                full_said = 1; sfx(SFX_OK);
                strcpy(msg, "LIKE is full. She leans close and smiles.");
                msg_t = 90;
            }
            if (!top_off && move_i >= 2) {                 /* third move: the top comes off */
                top_off = 1; sfx(SFX_OK);
                strcpy(msg, "She slips her top off and drops it by the pole.");
                msg_t = 110;
            }
            bt++;
            if (bt >= 370) bt = 0;
            t++;
            if (t >= LAP_MOVE_F) {
                if (move_i + 1 >= LAP_MOVES) { over = 1; break; }
                t = 0; move_i++;
                p0 = p; p0yaw = curyaw; p0x = curx; p0z = curz;
                if (move_i == 5) { curyaw -= 360.0f; p0yaw = curyaw; }
                blend = 0;
            }
            /* smooth entry into the new move */
            float k = (float)t / (float)(LAP_MOVE_F - 1);
            Pose target; lap_pose(move_i, k, &target);
            float tyaw = lap_yaw(move_i, k), tx = LAP_X[move_i], tz = LAP_Z[move_i];
            if (blend < 16) {
                blend++;
                float b = (float)blend / 16.0f;
                pose_lerp(&p, &p0, &target, b);
                curyaw = p0yaw + (tyaw - p0yaw) * b;
                curx = p0x + (tx - p0x) * b;
                curz = p0z + (tz - p0z) * b;
            } else { p = target; curyaw = tyaw; curx = tx; curz = tz; }

            /* the 3D room, with a camera cut for every move */
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            int cam = dbl ? 0 : LAP_CAM[move_i];
            float ex, ey, ez, ty = 1.05f, tzz = 1.25f;
            if (cam == 0) { ex = 0.30f * sinf(frame * 0.012f); ey = 1.55f; ez = -2.45f; }
            else if (cam == 1) { ex = 0.95f; ey = 1.35f; ez = -1.85f; tzz = 1.30f; }
            else if (cam == 2) { ex = 1.55f; ey = 0.95f; ez = -1.05f; ty = 1.00f; }
            else { ex = 0.0f; ey = 1.38f; ez = -1.50f; ty = 1.12f; tzz = 1.00f; }
            gluLookAt(ex * SC, ey * SC, ez * SC, 0, ty * SC, tzz * SC, 0, 1, 0);
            box(-3, 0, -1.6f, 3, 0.05f, 3, 38, 10, 16);                         /* floor */
            box(-3, 0, 2.4f, 3, 3.0f, 2.6f, 64, 12, 30);                        /* back wall */
            box(-3, 0, 2.2f, -2.5f, 3.0f, 2.4f, 92, 20, 40); box(2.5f, 0, 2.2f, 3, 3.0f, 2.4f, 92, 20, 40);
            for (int i = 0; i < 5; i++) {                                       /* velvet curtains along the back wall */
                float cx = -2.2f + i * 0.92f;
                box(cx, 0.08f, 2.26f, cx + 0.58f, 2.65f, 2.40f, 96, 16, 40);
            }
            box(-2.30f, 0.30f, 2.245f, -1.96f, 2.35f, 2.255f, 126, 92, 68);    /* the gap in the curtain */
            box(-1.55f, 0.05f, 1.95f, -1.45f, 3.0f, 2.05f, 198, 168, 96);       /* brass pole */
            box(-1.7f, 0.05f, 1.8f, -1.3f, 0.12f, 2.2f, 120, 100, 60);
            box(1.9f, 0, 0.3f, 2.95f, 0.42f, 2.1f, 70, 18, 34);                 /* the couch */
            box(2.75f, 0.42f, 0.3f, 2.95f, 0.95f, 2.1f, 84, 22, 40);
            box(dbl ? -1.75f : -0.7f, 0.052f, curz - 0.5f, 0.7f, 0.058f, curz + 0.5f, 110, 34, 52);   /* light pool */
            lights_on();
            draw_wrestler(club_look(lk, top_off), curx, curz, curyaw, &p, 4);
            if (dbl) {                                                          /* second dancer on the right */
                Pose p2 = p; lap_mirror(&p2);
                float y2 = 360.0f - curyaw;
                draw_wrestler(club_look(lk2, top_off), curx - 1.00f, curz + 0.12f, y2, &p2, 5);
            }
            if (phase > 0) {                                                    /* the bouncer walking past the gap */
                float bx0;
                if (phase == 1) bx0 = -3.05f + 0.90f * (float)(bt - 210) / 40.0f;
                else if (phase == 2) bx0 = -2.15f + 0.04f * sinf(frame * 0.12f);
                else bx0 = -2.15f - 0.90f * (float)(bt - 320) / 50.0f;
                box(bx0 - 0.18f, 0.0f, 1.55f, bx0 + 0.18f, 1.42f, 1.85f, 22, 22, 28);
                box(bx0 - 0.14f, 1.42f, 1.59f, bx0 + 0.14f, 1.76f, 1.81f, 44, 32, 28);
                if (phase == 2) box(bx0 - 0.05f, 1.61f, 1.55f, bx0 + 0.02f, 1.66f, 1.58f, 232, 212, 164);   /* his eye at the gap */
            }
            glFlush(0);

            /* the HUD: move, bouncer status, LIKE bar in the lower-right corner */
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(7 + y / 50, 1, 4 + y / 60));
            fill_rect(fb, 0, 0, 256, 22, RGB15(14, 2, 8)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
            { char h[48]; sprintf(h, "LAP DANCE  %s", dancer_name(who)); draw_text(fb, font_big_bin, 8, 3, h, RGB15(31, 24, 26)); }
            if (dbl) draw_text(fb, font_ui_bin, 210, 8, "DOUBLE", RGB15(31, 27, 10));
            { char h[40]; sprintf(h, "%d/%d  %s", move_i + 1, LAP_MOVES, LAP_NAME[move_i]); draw_text(fb, font_big_bin, 8, 28, h, RGB15(31, 27, 10)); }
            { int total = LAP_MOVES * LAP_MOVE_F, prog = move_i * LAP_MOVE_F + t;
              if (prog > total) prog = total;
              fill_rect(fb, 8, 44, 248, 49, RGB15(4, 2, 4));
              if (prog > 0) fill_rect(fb, 8, 44, 8 + 240 * prog / total, 49, RGB15(28, 22, 8)); }
            if (warn > 0) draw_text(fb, font_ui_bin, 8, 56, "HE SAW YOU! WATCH THE GAP", RGB15(31, 8, 8));
            else if (phase == 0) draw_text(fb, font_ui_bin, 8, 56, "BOUNCER: AWAY", RGB15(20, 26, 20));
            else if (phase == 1) draw_text(fb, font_ui_bin, 8, 56, "BOUNCER: WALKING PAST", RGB15(31, 24, 8));
            else if (phase == 2) draw_text(fb, font_ui_bin, 8, 56, "BOUNCER: WATCHING THE GAP", RGB15(31, 8, 8));
            else draw_text(fb, font_ui_bin, 8, 56, "BOUNCER: MOVING ON", RGB15(24, 24, 26));
            { char b[24]; sprintf(b, "CAUGHT %d/3", caught); draw_text(fb, font_ui_bin, 186, 56, b, caught ? RGB15(31, 10, 10) : RGB15(24, 20, 24)); }
            wrap2(fb, 10, 70, 236, msg_t > 0 ? msg : LAP_LINE[move_i], RGB15(31, 30, 28));
            draw_text(fb, font_ui_bin, 8, 108, "HOLD A: FLIRT (SAFE)", RGB15(22, 28, 20));
            draw_text(fb, font_ui_bin, 8, 120, "HOLD X: TOUCH (FAST)", RGB15(31, 18, 24));
            draw_text(fb, font_ui_bin, 8, 134, "Switch A / X for a bonus.", RGB15(24, 22, 26));
            draw_text(fb, font_ui_bin, 8, 150, "B: STOP THE SONG", RGB15(24, 22, 26));
            { int pct = (int)(fill + 0.5f); if (pct > 100) pct = 100;
              draw_text(fb, font_ui_bin, 172, 98, "LIKE", RGB15(31, 24, 26));
              fill_rect(fb, 164, 112, 250, 134, RGB15(3, 1, 3));
              fill_rect(fb, 165, 113, 249, 133, RGB15(13, 4, 10));
              int fw = 84 * pct / 100;
              if (fw > 0) fill_rect(fb, 165, 113, 165 + fw, 133, RGB15(31, 7, 17));
              if (fw > 2) fill_rect(fb, 165, 113, 165 + fw, 117, RGB15(31, 17, 22));
              { char b[12]; sprintf(b, "%d%%", pct); draw_text(fb, font_ui_bin, 212, 137, b, RGB15(31, 27, 20)); } }
            ui_flip(sub);
        }

        /* save what the song earned */
        if (fill > 100.0f) fill = 100.0f;
        { int nl = (int)(fill + 0.5f) / 10; if (nl > 10) nl = 10; club_like[who] = (u8)nl; }
        if (dbl) { int li = club_like[who2] + 2; club_like[who2] = (u8)(li > 10 ? 10 : li); }
        game_save();
        if (over == 3) return "The bouncer has your arm. You are on the pavement before you can say a word.";

        /* the end-of-song choice screen, like GTA V's private room */
        for (;;) {
            int full = fill >= 100.0f;
            int pct = (int)(fill + 0.5f); if (pct > 100) pct = 100;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(8 + y / 50, 2, 5 + y / 60));
            fill_rect(fb, 0, 0, 256, 22, RGB15(14, 2, 8)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
            draw_text(fb, font_big_bin, 8, 3, full ? "THE LIKE BAR IS FULL" : "THE SONG ENDED", RGB15(31, 24, 26));
            draw_text(fb, font_big_bin, 8, 32, dancer_name(who), RGB15(31, 22, 24));
            { char b[40]; sprintf(b, "LIKE %d%%   CAUGHT %d/3", pct, caught); draw_text(fb, font_ui_bin, 8, 48, b, RGB15(28, 24, 26)); }
            if (full) {
                wrap2(fb, 10, 66, 236, "She leans in close. \"So, do you want to get out of here?\"", RGB15(31, 31, 31));
                draw_text(fb, font_big_bin, 12, 104, "A: GO WITH HER", RGB15(31, 26, 10));
                { char b[32]; sprintf(b, "X: DOUBLE DANCE  $%d", lap_cost); draw_text(fb, font_big_bin, 12, 126, b, money >= lap_cost ? RGB15(31, 24, 26) : RGB15(16, 12, 12));
                  if (money < lap_cost) { char nb[32]; sprintf(nb, "you need $%d", lap_cost); draw_text(fb, font_ui_bin, 24, 142, nb, RGB15(26, 12, 12)); } }
                draw_text(fb, font_big_bin, 12, 156, "B: LEAVE THE ROOM", RGB15(24, 22, 26));
            } else {
                wrap2(fb, 10, 66, 236, "The song ends and the LIKE bar is not full yet. \"Another dance?\"", RGB15(31, 31, 31));
                { char b[32]; sprintf(b, "A: ANOTHER DANCE  $%d", lap_cost); draw_text(fb, font_big_bin, 12, 112, b, money >= lap_cost ? RGB15(31, 26, 10) : RGB15(16, 12, 12));
                  if (money < lap_cost) { char nb[32]; sprintf(nb, "you need $%d", lap_cost); draw_text(fb, font_ui_bin, 24, 128, nb, RGB15(26, 12, 12)); } }
                draw_text(fb, font_big_bin, 12, 148, "B: LEAVE THE ROOM", RGB15(24, 22, 26));
            }
            draw_text(fb, font_ui_bin, 6, 178, "The curtain stays shut while the song plays.", RGB15(20, 18, 22));
            ui_flip(sub);
            int acted = 0;
            while (!acted) {
                swiWaitForVBlank(); input_scan();
                u32 k = keys_down();
                if (k & KEY_B) {
                    if (full) {
                        if (!((club_num >> who) & 1)) {
                            club_num |= (u8)BIT(who); game_save(); sfx(SFX_OK);
                            sprintf(out, "%s writes her number on a napkin and folds it into your hand. CALL HER after seven.", dancer_name(who));
                        } else {
                            sprintf(out, "%s kisses your cheek and tells you to call her after seven.", dancer_name(who));
                        }
                        return out;
                    }
                    sprintf(out, "%s finishes the song, takes her tips and goes back out front. The LIKE bar was not full.", dancer_name(who));
                    return out;
                }
                if (k & KEY_A) {
                    if (full) {
                        int fs = npc_fs_of_cast(DANCER[who]);
                        if (!((club_num >> who) & 1)) club_num |= (u8)BIT(who);
                        game_save();
                        if (life_take_out(fs)) {
                            sprintf(out, "%s takes your arm and leads you out of the Palomino. The night belongs to the two of you.", dancer_name(who));
                            return out;
                        }
                        acted = 1;              /* backed out of the date: stay on the choice screen */
                    } else {
                        if (money < lap_cost) { sfx(SFX_BELL); continue; }
                        money -= lap_cost; game_save(); dbl = 0; acted = 2;
                    }
                }
                if ((k & KEY_X) && full) {
                    if (money < lap_cost) { sfx(SFX_BELL); continue; }
                    money -= lap_cost; game_save(); dbl = 1; acted = 2;
                }
            }
            if (acted == 2) break;          /* next song */
        }
    }
}

/* ---- the partner's private dance at home: the club dance without the bouncer, the rules or the bill ---- */
static const Look *partner_look(int fs)
{
    int cast = npc_cast_at(fs);
    if (cast >= 0 && cast < 100) return cast_look(cast);
    int ti = npc_town_look_at(fs);
    return ti >= 0 ? town_look(ti) : NULL;
}
static const char *home_lap_run(u16 *sub, int player, int fs)
{
    char *out = lap_out;
    (void)player;
    if (fs < 0) return "There is nobody here to dance for you.";
    const Look *lk = partner_look(fs);
    if (!lk) return "She is not here right now.";
    const char *nm = npc_name_at(fs);
    float fill = 0;
    int move_i = 0, t = 0, blend = 16, msg_t = 0, full_said = 0, over = 0, top_off = 0;
    char msg[80]; msg[0] = 0;
    Pose p, p0; memset(&p, 0, sizeof p); lap_pose(0, 0, &p); p0 = p;
    float curyaw = 180, p0yaw = 180, curx = LAP_X[0], curz = LAP_Z[0], p0x = curx, p0z = curz;
    glClearColor(4, 1, 6, 31);
    while (!over) {
        frame++; input_scan();
        u32 kd = keys_down(), kh = keys_held();
        if (kd & KEY_B) break;
        int touch = (kh & KEY_X) != 0;
        int flirt = !touch && (kh & KEY_A) != 0;
        int act = touch ? 2 : (flirt ? 1 : 0);
        if (act) {
            fill += act == 2 ? 0.22f : 0.085f;
            if (fill > 100.0f) fill = 100.0f;
        }
        if (msg_t > 0) msg_t--;
        if (!full_said && fill >= 100.0f) {
            full_said = 1; sfx(SFX_OK);
            strcpy(msg, "She leans close and smiles. No rules here.");
            msg_t = 90;
        }
        if (!top_off && move_i >= 2) {
            top_off = 1; sfx(SFX_OK);
            strcpy(msg, "She slips her top off and tosses it on the bed.");
            msg_t = 110;
        }
        t++;
        if (t >= LAP_MOVE_F) {
            if (move_i + 1 >= LAP_MOVES) { over = 1; break; }
            t = 0; move_i++;
            p0 = p; p0yaw = curyaw; p0x = curx; p0z = curz;
            if (move_i == 5) { curyaw -= 360.0f; p0yaw = curyaw; }
            blend = 0;
        }
        float k = (float)t / (float)(LAP_MOVE_F - 1);
        Pose target; lap_pose(move_i, k, &target);
        float tyaw = lap_yaw(move_i, k), tx = LAP_X[move_i], tz = LAP_Z[move_i];
        if (blend < 16) {
            blend++;
            float b = (float)blend / 16.0f;
            pose_lerp(&p, &p0, &target, b);
            curyaw = p0yaw + (tyaw - p0yaw) * b;
            curx = p0x + (tx - p0x) * b;
            curz = p0z + (tz - p0z) * b;
        } else { p = target; curyaw = tyaw; curx = tx; curz = tz; }
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        int cam = LAP_CAM[move_i];
        float ex, ey, ez, ty = 1.05f, tzz = 1.25f;
        if (cam == 0) { ex = 0.30f * sinf(frame * 0.012f); ey = 1.55f; ez = -2.45f; }
        else if (cam == 1) { ex = 0.95f; ey = 1.35f; ez = -1.85f; tzz = 1.30f; }
        else if (cam == 2) { ex = 1.55f; ey = 0.95f; ez = -1.05f; ty = 1.00f; }
        else { ex = 0.0f; ey = 1.38f; ez = -1.50f; ty = 1.12f; tzz = 1.00f; }
        gluLookAt(ex * SC, ey * SC, ez * SC, 0, ty * SC, tzz * SC, 0, 1, 0);
        /* your flat, not the club: warm walls, a bed, a lamp, no pole and no bouncer */
        box(-3, 0, -1.6f, 3, 0.05f, 3, 42, 28, 24);
        box(-3, 0, 2.4f, 3, 3.0f, 2.6f, 78, 58, 48);
        box(-3, 0, 2.2f, -2.5f, 3.0f, 2.4f, 96, 74, 60); box(2.5f, 0, 2.2f, 3, 3.0f, 2.4f, 96, 74, 60);
        box(-2.8f, 0.05f, 1.2f, -1.4f, 0.55f, 2.35f, 120, 90, 62);          /* bed */
        box(-2.7f, 0.55f, 1.3f, -1.5f, 0.72f, 2.25f, 236, 232, 224);
        box(-2.6f, 0.72f, 1.4f, -1.9f, 0.86f, 1.8f, 250, 250, 250);
        box(1.9f, 0, 0.3f, 2.95f, 0.42f, 2.1f, 70, 90, 74);                 /* sofa */
        box(2.75f, 0.42f, 0.3f, 2.95f, 0.95f, 2.1f, 84, 110, 88);
        box(2.0f, 0.0f, -1.2f, 2.2f, 1.5f, -1.0f, 60, 60, 68);              /* lamp */
        box(1.8f, 1.5f, -1.4f, 2.4f, 1.85f, -0.8f, 250, 226, 150);
        box(-0.7f, 0.052f, curz - 0.5f, 0.7f, 0.058f, curz + 0.5f, 110, 70, 52);
        lights_on();
        draw_wrestler(club_look(lk, top_off), curx, curz, curyaw, &p, 4);
        glFlush(0);
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(8 + y / 50, 4, 4 + y / 60));
        fill_rect(fb, 0, 0, 256, 22, RGB15(16, 8, 8)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        { char h[48]; sprintf(h, "PRIVATE DANCE  %s", nm); draw_text(fb, font_big_bin, 8, 3, h, RGB15(31, 24, 26)); }
        { char h[40]; sprintf(h, "%d/%d  %s", move_i + 1, LAP_MOVES, LAP_NAME[move_i]); draw_text(fb, font_big_bin, 8, 28, h, RGB15(31, 27, 10)); }
        { int total = LAP_MOVES * LAP_MOVE_F, prog = move_i * LAP_MOVE_F + t;
          if (prog > total) prog = total;
          fill_rect(fb, 8, 44, 248, 49, RGB15(4, 2, 4));
          if (prog > 0) fill_rect(fb, 8, 44, 8 + 240 * prog / total, 49, RGB15(28, 22, 8)); }
        draw_text(fb, font_ui_bin, 8, 56, "NO BOUNCER. NO RULES. NO BILL.", RGB15(24, 26, 20));
        wrap2(fb, 10, 70, 236, msg_t > 0 ? msg : LAP_LINE[move_i], RGB15(31, 30, 28));
        draw_text(fb, font_ui_bin, 8, 108, "HOLD A: FLIRT", RGB15(22, 28, 20));
        draw_text(fb, font_ui_bin, 8, 120, "HOLD X: TOUCH", RGB15(31, 18, 24));
        draw_text(fb, font_ui_bin, 8, 134, "No bouncer. No catch. No money.", RGB15(24, 22, 26));
        draw_text(fb, font_ui_bin, 8, 150, "B: STOP THE SONG", RGB15(24, 22, 26));
        { int pct = (int)(fill + 0.5f); if (pct > 100) pct = 100;
          draw_text(fb, font_ui_bin, 172, 98, "LIKE", RGB15(31, 24, 26));
          fill_rect(fb, 164, 112, 250, 134, RGB15(3, 1, 3));
          fill_rect(fb, 165, 113, 249, 133, RGB15(13, 4, 10));
          int fw = 84 * pct / 100;
          if (fw > 0) fill_rect(fb, 165, 113, 165 + fw, 133, RGB15(31, 7, 17));
          if (fw > 2) fill_rect(fb, 165, 113, 165 + fw, 117, RGB15(31, 17, 22));
          { char b[12]; sprintf(b, "%d%%", pct); draw_text(fb, font_ui_bin, 212, 137, b, RGB15(31, 27, 20)); } }
        ui_flip(sub);
    }
    if (fill >= 100.0f) {
        sfx(SFX_OK);
        sprintf(out, "%s finishes the song close enough to kiss. No curtain. No bouncer. No bill.", nm);
    } else {
        sprintf(out, "%s finishes the song and smiles. \"Again?\"", nm);
    }
    return out;
}

/* ---- the payphone: call a number and ask her out ------------------------------------------------ */
static const char *club_call_run(u16 *sub)
{
    static char out[112];
    if (!(club_num & 3)) return "The payphone is cold. You do not have a number to call yet.";
    int who = (club_num & 1) ? 0 : 1;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(7, 4, 8 + y / 44));
        fill_rect(fb, 0, 0, 256, 22, RGB15(10, 6, 12)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "THE PAYPHONE", RGB15(31, 26, 10));
        const u16 *pp = dancer_card(who);
        if (pp) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(40 + y) * 256 + 14 + x] = pp[y * 46 + x] | BIT(15);
        draw_text(fb, font_big_bin, 68, 40, dancer_name(who), RGB15(31, 22, 24));
        like_bar(fb, 68, 58, 140, club_like[who], 10);
        draw_text(fb, font_ui_bin, 68, 74, clock_min >= 17 * 60 ? "She should be up by now." : "She works until seven.", RGB15(24, 22, 26));
        draw_text(fb, font_ui_bin, 12, 104, "A number is not a date. Ask, and she decides.", RGB15(26, 24, 26));
        draw_text(fb, font_ui_bin, 6, 164, "LEFT/RIGHT: WHO", RGB15(24, 18, 20));
        draw_text(fb, font_ui_bin, 6, 176, "A: CALL   B: HANG UP", RGB15(28, 26, 12));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan();
            u32 k = keys_down();
            if (k & KEY_B) return "You put the phone back on the hook.";
            if (k & (KEY_LEFT | KEY_RIGHT)) {
                int n = who;
                do { n = (n + 1) % CLUB_N; } while (!(((club_num & 3) >> n) & 1) && n != who);
                who = n; sfx(SFX_UI); break;
            }
            if (k & KEY_A) {
                if (clock_min < 17 * 60) return "She is working. She says call after seven and hangs up.";
                if (dating == (signed char)npc_fs_of_cast(DANCER[who])) return "You are already seeing her. Take her out in person instead.";
                if (life_take_out(npc_fs_of_cast(DANCER[who]))) {
                    sprintf(out, "%s meets you at the corner and takes your arm. The night belongs to the two of you.", dancer_name(who));
                    return out;
                }
                return "She says another time, and means it kindly.";
            }
        }
    }
}

/* ---- the first morning: the morning after a relationship begins --------------------------------
 * Four illustrated beats on the bottom screen, advanced with A. The top screen stays on the room.
 * Later mornings use the short wake_scene below. */
static void morning_after_scene(u16 *sub, int player, int partner, const char *where)
{
    static const char *const MB[4] = {
        "Sunlight through the blinds. Two cups, two sets of clothes, and one very good reason to stay in bed.",
        "%s is awake first, in your shirt, hair a mess. \"You talk in your sleep,\" comes the voice. \"It was cute.\"",
        "You stay in bed a while longer. Last night was not a dream. The day can wait its turn.",
        "Coffee, later. A coat by the door. \"Tonight?\" The answer is yes before the door is even open.",
    };
    const u16 *pp = npc_card_at(partner);
    const u16 *my = cast_portrait(player);
    const char *nm = npc_name_at(partner);
    char buf[200];
    int beat = 0;
    while (1) {
        frame++; input_scan();
        u32 kd = keys_down();
        if (kd & KEY_B) return;
        if (kd & (KEY_A | KEY_START)) { if (beat < 3) { beat++; sfx(SFX_UI); } else return; }
        if (beat == 1) snprintf(buf, sizeof buf, MB[beat], nm);
        else snprintf(buf, sizeof buf, "%s", MB[beat]);
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(10 + y / 14, 6 + y / 22, 10 + y / 26));
        fill_rect(fb, 0, 0, 256, 22, RGB15(10, 4, 9)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "THE MORNING AFTER", RGB15(31, 27, 10));
        /* the window and the blinds */
        fill_rect(fb, 16, 28, 92, 66, RGB15(20, 13, 10));
        for (int k = 0; k < 4; k++) {
            int yy = 31 + k * 8;
            fill_rect(fb, 18, yy, 90, yy + 4, RGB15(31, 27, 15));
            fill_rect(fb, 18, yy + 4, 90, yy + 8, RGB15(16, 10, 7));
        }
        fill_rect(fb, 24, 29, 26, 65, RGB15(12, 8, 6)); fill_rect(fb, 82, 29, 84, 65, RGB15(12, 8, 6));
        /* warm shafts sliding across the wall */
        for (int k = 0; k < 3; k++) {
            int x = 100 + k * 46 + (int)(sinf((frame + k * 37) * 0.012f) * 4);
            fill_rect(fb, x, 28, x + 18, 104, RGB15(24, 18, 11));
        }
        if (where) { int w = text_width(font_ui_bin, where); fill_rect(fb, 248 - w, 25, 254, 37, RGB15(10, 5, 9)); draw_text(fb, font_ui_bin, 250 - w, 27, where, RGB15(30, 26, 20)); }
        /* the bed and the two of you in it */
        fill_rect(fb, 0, 100, 256, 112, RGB15(30, 24, 18));
        ellipse_fill(fb, 52, 100, 38, 13, RGB15(31, 29, 31));
        ellipse_fill(fb, 204, 100, 38, 13, RGB15(31, 29, 31));
        if (pp) { int bob = (int)(sinf(frame * 0.045f) * 1.0f); for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(64 + y + bob) * 256 + 29 + x] = pp[y * 46 + x] | BIT(15); }
        if (my) { int bob = (int)(sinf(frame * 0.05f + 1.7f) * 1.0f); for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(64 + y + bob) * 256 + 181 + x] = my[y * 46 + x] | BIT(15); }
        fill_rect(fb, 4, 112, 252, 132, RGB15(25, 18, 33)); fill_rect(fb, 4, 112, 252, 116, RGB15(31, 24, 38));
        if (beat >= 1) {                                  /* the clothes, where they landed */
            fill_rect(fb, 108, 120, 128, 126, RGB15(150, 42, 48)); fill_rect(fb, 128, 114, 135, 124, RGB15(150, 42, 48));
            fill_rect(fb, 142, 122, 166, 126, RGB15(46, 52, 86));
        }
        if (beat >= 2) {                                  /* two cups on the bedside table */
            fill_rect(fb, 6, 112, 24, 115, RGB15(40, 28, 20));
            fill_rect(fb, 8, 104, 15, 112, RGB15(29, 28, 26)); fill_rect(fb, 17, 104, 24, 112, RGB15(29, 28, 26));
            for (int k = 0; k < 2; k++) { int sx = 10 + k * 9 + (int)(sinf((frame + k * 21) * 0.08f) * 2); int sy = 98 - (int)(fabsf(sinf((frame + k * 13) * 0.06f)) * 4); fill_rect(fb, sx, sy, sx + 2, sy + 5, RGB15(28, 25, 30)); }
        }
        /* the words */
        fill_rect(fb, 4, 136, 252, 176, RGB15(2, 2, 4)); fill_rect(fb, 4, 136, 252, 137, RGB15(29, 23, 7));
        wrap2(fb, 12, 140, 232, buf, RGB15(31, 31, 31));
        draw_text_c(fb, font_ui_bin, 128, 180, beat < 3 ? "A: NEXT   B: SKIP" : "A: GET UP", RGB15(26, 24, 30));
        ui_flip(sub);
        swiWaitForVBlank();
    }
}

/* ---- the morning: you wake up next to your partner ---------------------------------------------- */
static void wake_scene(u16 *sub, int player, int partner, const char *where)
{
    const u16 *pp = npc_card_at(partner);
    const u16 *my = cast_portrait(player);
    while (1) {
        frame++; input_scan();
        u32 kd = keys_down();
        if (kd & (KEY_A | KEY_B | KEY_START)) return;
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(7, 6, 12 + y / 40));
        fill_rect(fb, 0, 0, 256, 22, RGB15(6, 5, 10)); fill_rect(fb, 0, 22, 256, 23, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 3, "MORNING", RGB15(31, 27, 10));
        draw_text_c(fb, font_ui_bin, 128, 26, where, RGB15(24, 24, 30));
        /* the lamp, the headboard and the bed */
        fill_rect(fb, 20, 44, 44, 62, RGB15(30, 26, 14)); fill_rect(fb, 22, 46, 42, 60, RGB15(31, 30, 22));
        fill_rect(fb, 30, 62, 32, 88, RGB15(24, 20, 12));
        fill_rect(fb, 0, 88, 256, 102, RGB15(31, 26, 20));              /* headboard */
        fill_rect(fb, 6, 102, 250, 176, RGB15(21, 16, 27));             /* the bed and the blanket */
        fill_rect(fb, 6, 102, 250, 106, RGB15(27, 20, 31));
        ellipse_fill(fb, 74, 110, 34, 12, RGB15(30, 28, 31));           /* the pillows */
        ellipse_fill(fb, 182, 110, 34, 12, RGB15(30, 28, 31));
        if (pp) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(78 + y) * 256 + 51 + x] = pp[y * 46 + x] | BIT(15);
        if (my) for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(78 + y) * 256 + 159 + x] = my[y * 46 + x] | BIT(15);
        { char b[64]; sprintf(b, "%s", npc_name_at(partner)); draw_text_c(fb, font_big_bin, 74, 128, b, RGB15(31, 22, 24)); }
        draw_text_c(fb, font_ui_bin, 182, 128, "YOU", RGB15(28, 28, 34));
        { char b[96]; sprintf(b, "You wake up beside %s. Neither of you moves for a while.", npc_name_at(partner)); wrap2(fb, 12, 146, 232, b, RGB15(31, 31, 31)); }
        draw_text_c(fb, font_ui_bin, 128, 180, "A: GET UP", RGB15(26, 24, 30));
        ui_flip(sub);
    }
}

/* Test hook: `make DEFINES=-DSCENE_TEST=n` boots straight into one scene, so a screenshot can be taken
 * without walking the town to the door. 1 meal, 2 the stage tips, 3 the private dance, 4 the morning. */
#ifdef SCENE_TEST
void scene_test(u16 *sub)
{
#if SCENE_TEST == 1
    meal_order(sub, "THE CROSSROADS DINER", 12);
#elif SCENE_TEST == 2
    club_tip_run(sub);
#elif SCENE_TEST == 3
    money = 200;                        // test build: enough to pay for the dance
    club_lap_run(sub, C_STEVE);
#elif SCENE_TEST == 4
    wake_scene(sub, C_STEVE, C_SLOT12, "YOUR PLACE");
#elif SCENE_TEST == 5
    morning_after_scene(sub, C_STEVE, C_SLOT12, "YOUR PLACE");
#elif SCENE_TEST == 6
    dating = 26; apartment = 1; home_lap_run(sub, C_STEVE, 26);
#endif
}
#endif

/* Live rooms buy every dub you carry at the district price plus a live-show bonus, and every
 * show night pushes FEAR up, marks the venue and gives a rumour about the next master. */
static int live_venue_index(const char *label)
{
    if (label && strstr(label, "PALOMINO")) return 1;
    if (label && strstr(label, "JUKE")) return 2;
    return 0;                                                        /* Crystal Palace */
}
static void club_show_overlay(u16 *sub, const char *label, int played)
{
    char b[64];
    for (int t = 0; t < 150; t++) {
        if (t > 10) { input_scan(); if (keys_down() & (KEY_A | KEY_B | KEY_START)) break; }
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(5 + y / 64, 2 + y / 96, 8 + y / 22));
        for (int k = 0; k < 5; k++) {                                  /* sweeping stage beams */
            int x = 128 + (int)(sinf((t + k * 23) * 0.055f) * 86.0f);
            for (int y = 26; y < 132; y += 2) {
                int hw = (y - 26) / 9;
                if (hw > 0) fill_rect(fb, x - hw, y, x + hw, y + 2, k & 1 ? RGB15(19, 7, 22) : RGB15(21, 13, 5));
            }
        }
        fill_rect(fb, 0, 0, 256, 24, RGB15(3, 2, 6)); fill_rect(fb, 0, 24, 256, 26, RGB15(31, 24, 8));
        draw_text(fb, font_ui_bin, 8, 7, "LIVE STAGE", RGB15(31, 12, 18));
        snprintf(b, sizeof b, "SHOWS %d/3", ((street_club_shows() & 1) ? 1 : 0) + ((street_club_shows() & 2) ? 1 : 0) + ((street_club_shows() & 4) ? 1 : 0));
        draw_text(fb, font_ui_bin, 196, 7, b, RGB15(22, 23, 28));
        draw_text_c(fb, font_big_bin, 128, 34, played ? "ENCORE NIGHT" : "SHOW NIGHT", RGB15(31, 26, 8));
        draw_text_fit(fb, font_ui_bin, 128, 58, label ? label : "THE CLUB", RGB15(31, 31, 31), 230);
        fill_rect(fb, 28, 78, 228, 88, RGB15(9, 7, 12));
        int w = t * 200 / 90; if (w > 200) w = 200;
        if (w > 2) fill_rect(fb, 29, 79, 29 + w - 1, 87, RGB15(31, 16 + (t >> 4), 8));
        draw_text_c(fb, font_ui_bin, 128, 94, t < 45 ? "THE CROWD IS LISTENING..." : "THE WHOLE FLOOR IS MOVING.", RGB15(24, 25, 31));
        for (int k = 0; k < 16; k++) {                                 /* bouncing crowd silhouettes */
            int x = 12 + k * 15, h = 10 + ((t * (3 + (k & 3)) + k * 11) % 18);
            fill_rect(fb, x, 158 - h, x + 9, 160, k & 1 ? RGB15(16, 9, 20) : RGB15(12, 8, 16));
            fill_rect(fb, x + 2, 148 - h, x + 7, 154 - h, RGB15(22, 15, 12));
        }
        fill_rect(fb, 0, 160, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 160, 256, 162, RGB15(31, 24, 8));
        draw_text_c(fb, font_ui_bin, 128, 170, t < 90 ? "A: SKIP THE SET" : (played ? "THE HOUSE ALREADY KNOWS YOUR NAME." : "THE HOUSE WILL REMEMBER THIS."), RGB15(31, 26, 8));
        ui_flip(sub); swiWaitForVBlank();
    }
    crowd_react(2); sfx(SFX_CROWD);
}
static const char *club_show_night(const char *label)
{
    static char msg[176];
    int venue = live_venue_index(label);
    int dist = street_district(); if (dist < 0 || dist >= EC_DIST) dist = 0;
    int n = 0, cash = 0, val = 0;
    for (int guard = 0; guard < 64; guard++) { int c = econ_sell_kind(dist, 1, &val); if (c < 0) break; cash += c; n++; }
    for (int guard = 0; guard < 64; guard++) { int c = econ_sell_kind(dist, 0, &val); if (c < 0) break; cash += c; n++; }
    int bonus = cash * (pimp_suit ? 40 : 25) / 100;
    int door = 30;                                    /* the club pays a door cut even for a dry set */
    money += cash + bonus + door;
    const char *lead = street_club_show_complete(venue);
    if (n) snprintf(msg, sizeof msg, "SHOW PAID $%d: %d DUBS $%d, BONUS $%d, DOOR $30. %s", cash + bonus + door, n, cash, bonus, lead);
    else snprintf(msg, sizeof msg, "DRY SET PAID $30 DOOR CUT. %s", lead);
    sfx(SFX_COIN); game_save();
    return msg;
}

void room_run(u16 *sub, int player, int id, const char *label)
{
    room_open_id = id;
    const char *title0 = label;
    room_disc = family_discount_pct(id);
    /* the flat: the person who moved in is standing in it, with a line for the hour */
    static RNpc pn[1];
    static char pline[96];
    Room rcopy;
    const Room *r = room_for(id);
    if (is_home_room(id) && movein >= 0) {
        int h = clock_min / 60;
        const char *nm = npc_name_at(movein);
        if (life_locked()) snprintf(pline, sizeof pline, "%s waits by the locked door. \"Did you bring snacks?\"", nm);
        else if (h < 10) snprintf(pline, sizeof pline, "%s is at the table with two cups. \"You are late. Sit down.\"", nm);
        else if (h < 18) snprintf(pline, sizeof pline, "%s is folding washing on the sofa. \"The flat looks good. We did that.\"", nm);
        else snprintf(pline, sizeof pline, "%s has the lamp on and dinner going. \"Long day. Sit. Eat.\"", nm);
        pn[0] = (RNpc){ (u8)(npc_cast_at(movein) < 0 ? 100 : npc_cast_at(movein)), 1.4f, -0.8f, nm, { pline, "", "" } };
        rcopy = *r; rcopy.n = pn; rcopy.nn = 1; r = &rcopy;
    }
    build(r);
    const Look *me = cast_look(player);
    float w = r->w / 2, d = r->d / 2;
    float px = 0, pz = d - 0.8f, pyaw = 180, walk = 0, speed = 0;
#ifdef ROOM_AT_BENCH
    px = -4.4f; pz = -2.9f;                        // test hook: standing at the gym bench
#endif
#ifdef ROOM_AT_BED
    px = -3.2f; pz = -1.2f;                        // test hook: standing at the flat's bed
#endif
#ifdef ROOM_AT_KITCHEN
    px = 3.6f; pz = 1.6f;                          // test hook: standing at the flat's kitchen
#endif
#ifdef ROOM_AT_USE
    if (ROOM_AT_USE >= 0 && ROOM_AT_USE < r->nu) { px = r->u[ROOM_AT_USE].x; pz = r->u[ROOM_AT_USE].z; }   // test hook: at a use marker
#endif
    const char *note = NULL, *note_title = NULL;
#ifdef MEAL_TEST
    note_title = "A TABLE";
    note = meal_order(sub, r->name, 12);
#endif
#ifdef CLUB_TEST
    note_title = "THE PRIVATE ROOM";
    note = club_lap_run(sub, player);
#endif
#ifdef CLUB_TIP_TEST
    note_title = "THE STAGE";
    note = club_tip_run(sub);
#endif
#ifdef WAKE_TEST
    wake_scene(sub, player, WAKE_TEST, "YOUR PLACE");
#endif
    int talk = -1, line = 0, redraw = 1, shop = -1;
    /* ARRANGE: the Sims 4's build mode, cut down to what a DS can show. SELECT in the flat picks a piece you own;
     * the pad slides it on a half-metre grid, L and R pick another piece, A keeps the new place and B puts it back. */
    int arr = -1, arr_ox = 0, arr_oz = 0;
#ifdef ROOM_ARRANGE
    arr = ROOM_ARRANGE; arr_ox = deco_dx[arr]; arr_oz = deco_dz[arr];   // test hook: ARRANGE is already open
#endif
#ifdef ROOM_SHOP
    shop = 0;                                       // test hook: the furniture aisle is already open
#endif
    glClearColor(2, 2, 4, 31);
    bgm_start(r->bgm);
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        if (arr < 0 && shop < 0 && talk < 0 && !note && is_home_room(id) && (kd & KEY_SELECT)) {
            int i = 0; while (i < SHOP_COUNT && !(owned >> i & 1)) i++;
            if (i < SHOP_COUNT) { arr = i; arr_ox = deco_dx[i]; arr_oz = deco_dz[i]; sfx(SFX_UI); redraw = 1; kd = 0; }
        }
        if (arr >= 0) {
            int moved = 0;
            if (kd & KEY_LEFT) { deco_dx[arr]--; moved = 1; }
            if (kd & KEY_RIGHT) { deco_dx[arr]++; moved = 1; }
            if (kd & KEY_UP) { if (!SHOP_WALL[arr]) deco_dz[arr]--; moved = 1; }
            if (kd & KEY_DOWN) { if (!SHOP_WALL[arr]) deco_dz[arr]++; moved = 1; }
            if (deco_dx[arr] > 8) deco_dx[arr] = 8; if (deco_dx[arr] < -8) deco_dx[arr] = -8;
            if (deco_dz[arr] > 6) deco_dz[arr] = 6; if (deco_dz[arr] < -6) deco_dz[arr] = -6;
            if (moved) { room_for(id); build(r); redraw = 1; sfx(SFX_UI); }
            if (kd & (KEY_L | KEY_R)) {
                int step = (kd & KEY_R) ? 1 : SHOP_COUNT - 1;
                for (int i = 0; i < SHOP_COUNT; i++) { arr = (arr + step) % SHOP_COUNT; if (owned >> arr & 1) break; }
                arr_ox = deco_dx[arr]; arr_oz = deco_dz[arr]; redraw = 1; sfx(SFX_UI);
            }
            if (kd & KEY_A) { arr = -1; game_save(); sfx(SFX_OK); redraw = 1; }
            else if (kd & (KEY_B | KEY_START)) {
                deco_dx[arr] = (signed char)arr_ox; deco_dz[arr] = (signed char)arr_oz;
                room_for(id); build(r); arr = -1; redraw = 1;
            }
            kd = 0; kh = 0;
        }
        float dx = 0, dz = 0;
        if (talk < 0 && !note && arr < 0) { if (kh & KEY_LEFT) dx -= 1; if (kh & KEY_RIGHT) dx += 1; if (kh & KEY_UP) dz -= 1; if (kh & KEY_DOWN) dz += 1; }
        speed = 0;
        if (dx || dz) {
            float l = sqrtf(dx * dx + dz * dz), sp = (kh & KEY_R) ? 0.075f : 0.045f;   /* R runs; B is not a run key */
            for (int axis = 0; axis < 2; axis++) {
                float nx = px + (axis == 0 ? dx / l * sp : 0), nz = pz + (axis == 1 ? dz / l * sp : 0);
                int ok = nx > -w + 0.35f && nx < w - 0.35f && nz > -d + 0.35f && nz < d + 0.4f;
                for (int i = 0; i < r->np && ok; i++) { const Prop *p = &r->p[i]; if (p->y0 < 0.9f && p->y1 > 0.15f && nx > p->x0 - 0.3f && nx < p->x1 + 0.3f && nz > p->z0 - 0.3f && nz < p->z1 + 0.3f) ok = 0; }
                for (int i = 0; i < r->nn && ok; i++) {
                    if (r->n[i].cast == player) continue;
                    float ex = r->n[i].x - nx, ez = r->n[i].z - nz, ox = r->n[i].x - px, oz = r->n[i].z - pz;
                    /* a step that keeps or gains distance is always allowed: you can never be trapped against a person,
                     * which happened here when somebody stood in the middle of the flat */
                    if (ex * ex + ez * ez < 0.3f && ex * ex + ez * ez < ox * ox + oz * oz) ok = 0;
                }
                if (ok) { px = nx; pz = nz; }
            }
            float ty = atan2f(dx, dz) * 57.3f, dd = ty - pyaw; while (dd > 180) dd -= 360; while (dd < -180) dd += 360;
            pyaw += dd * 0.3f; speed = sp; walk += 0.2f;
            if ((frame & 7) == 0) redraw = 1;
        }
        if (pz > d + 0.2f) break;                                            // out the door
        int near_n = -1, near_u = -1;
        for (int i = 0; i < r->nn; i++) { if (r->n[i].cast == player) continue; float ex = r->n[i].x - px, ez = r->n[i].z - pz; if (ex * ex + ez * ez < 2.2f) near_n = i; }
        { float best = 1.5f; near_u = -1;
          for (int i = 0; i < r->nu; i++) { float ex = r->u[i].x - px, ez = r->u[i].z - pz, d2 = ex * ex + ez * ez; if (d2 < best) { best = d2; near_u = i; } } }   // nearest marker wins when two stand close together
        if (shop >= 0) {                                    // the Walton Market furniture aisle
            if (kd & KEY_UP) { shop = (shop + SHOP_COUNT - 1) % SHOP_COUNT; note = NULL; sfx(SFX_UI); redraw = 1; }
            else if (kd & KEY_DOWN) { shop = (shop + 1) % SHOP_COUNT; note = NULL; sfx(SFX_UI); redraw = 1; }
            else if (kd & KEY_LEFT) { shop = shop >= 4 ? shop - 4 : shop; note = NULL; redraw = 1; }
            else if (kd & KEY_RIGHT) { shop = shop + 4 < SHOP_COUNT ? shop + 4 : shop; note = NULL; redraw = 1; }
            else if (kd & KEY_A) { note_title = "WALTON MARKET"; note = shop_buy(shop); redraw = 1; }
            else if (kd & KEY_X) { note_title = "WALTON MARKET"; note = shop_sell(shop); redraw = 1; }
            else if ((kd & KEY_B) || (kd & KEY_START)) { shop = -1; note = NULL; sfx(SFX_UI); redraw = 1; }
        } else if (life_locked() && near_u >= 0 && r->u[near_u].type == U_SNACK && (kd & KEY_X)) {
            life_unlock(); game_save(); sfx(SFX_OK);
            r = room_for(id); rcopy = *r;
            if (is_home_room(id) && movein >= 0) {
                const char *nm = npc_name_at(movein);
                snprintf(pline, sizeof pline, "%s blinks at the open door. \"You let me out.\"", nm);
                pn[0] = (RNpc){ (u8)(npc_cast_at(movein) < 0 ? 100 : npc_cast_at(movein)), 1.4f, -0.8f, nm, { pline, "", "" } };
                rcopy.n = pn; rcopy.nn = 1; r = &rcopy;
            }
            note_title = "THE KITCHEN"; note = "You turn the key. The door opens and she can go out again."; redraw = 1; kd = 0;
        } else if (kd & KEY_B) {
            if (note) { note = NULL; redraw = 1; }        /* B puts the note away and ends a conversation, as in the town */
            else if (talk >= 0) { talk = -1; redraw = 1; }
        } else if (kd & KEY_A) {
            redraw = 1;
            if (note) { note = NULL; }
            else if (talk >= 0) { line++; if (line >= 3 || !r->n[talk].lines[line][0]) talk = -1; }
            else if (near_u >= 0) {
                const Use *u = &r->u[near_u];
                if (u->type == U_ARCADE) { bgm_stop(); arcade_free(sub, u->arg, 0); bgm_start(r->bgm); glClearColor(2, 2, 4, 31); redraw = 1; }
                else if (u->type == U_BUY) { note_title = u->label; note = buy(u->arg); }
                else if (u->type == U_SHOP) { note = NULL; shop = 0; }
                else if (u->type == U_BELT) { bgm_stop(); belt_gallery(sub); bgm_start(r->bgm); glClearColor(2, 2, 4, 31); redraw = 1; }
                else if (u->type == U_JOB) {
                    note_title = u->label;
                    if (job == u->arg) note = "You already work here. The counter is where you clock in.";
                    else { job = u->arg; game_save(); sfx(SFX_COIN); note = "You're hired. Four hours a shift, paid on payday. Ask at the counter."; }
                }
                else if (u->type == U_SHIFT) {
                    note_title = u->label;
                    if (job != u->arg) note = "They don't know you here. Ask about the job first.";
                    else if (job_shift_day == day_no) note = "You've done a shift today. Come back tomorrow.";
                    else {
                        static char pay[96];
                        /* The wage is banked, not paid: it arrives on the payday. A good work rate adds a
                         * little to every shift, so the town can see the difference and so can your bank. */
                        int earned = JOB_PAY[job] + work_rate() / 2;
                        job_shift_day = day_no; shifts_done++;
                        wage_owed += earned;
                        if (job_pay_day < day_no) job_pay_day = day_no + JOB_PERIOD[job] - 1;
                        life_advance(240); sfx(SFX_OK); game_save();
                        sprintf(pay, "Four hours gone. $%d banked. Payday is day %d.", earned, job_pay_day);
                        note = pay;
                    }
                }
                else if (u->type == U_TRAIN) { note_title = u->label; note = gym_train(); }
                else if (u->type == U_DRINK) { note_title = u->label; note = drink_one(); }
                else if (u->type == U_MEAL) { note_title = u->label; note = meal_order(sub, r->name, u->arg); }
                else if (u->type == U_TIP) { note_title = u->label; note = club_tip_run(sub); }
                else if (u->type == U_LAP) { note_title = u->label; note = club_lap_run(sub, player); }
                else if (u->type == U_SELL_CROWD) {
                    int venue = live_venue_index(title0), played = (street_club_shows() >> venue) & 1;
                    club_show_overlay(sub, title0, played);
                    note_title = played ? "ENCORE NIGHT" : "SHOW NIGHT";
                    note = club_show_night(title0); redraw = 1;
                }
                else if (u->type == U_HOMELAP) { note_title = u->label; note = home_lap_run(sub, player, dating); }
                else if (u->type == U_CALL) { note_title = u->label; note = club_call_run(sub); }
                else if (u->type == U_GIFT) {
                    note_title = u->label;
                    if (dating < 0) note = "There is nobody to give it to yet.";
                    else if (lover_gift) note = "You already gave a gift today.";
                    else if (life_gift()) note = "They put it on and do not take it off all evening.";
                    else note = "The box stays shut.";
                }
                else if (u->type == U_SNACK) {
                    note_title = "THE KITCHEN";
                    if (!life_locked()) note = "The lock is open now.";
                    else if (money < 5) { sfx(SFX_BELL); note = "Snacks cost $5. You do not have it."; }
                    else { money -= 5; life_snack_give(); game_save(); sfx(SFX_OK); note = "You slide a bag of snacks through the hatch. She takes it. The count starts over."; }
                    redraw = 1;
                }
                else if (u->type == U_BED) {
                    static char mng[96];
                    int mins = (7 * 60 - clock_min + 1440) % 1440;
                    note_title = u->label;
                    int was_locked = life_locked();
                    life_advance(mins ? mins : 1440); sfx(SFX_OK);
                    if (is_home_room(id) && r == &rcopy && movein < 0) rcopy.nn = 0;   // she ran away overnight
                    if (was_locked && !life_locked()) strcpy(mng, "She ran away. A week without snacks was too long.");
                    else if (dating >= 0) {
                        /* the day starts with them: in your own bed if you rent a place, in theirs if not */
                        int home = life_partner_home();
                        if (life_first_morning()) {
                            morning_after_scene(sub, player, dating, is_home_room(home) ? "YOUR PLACE" : "THEIR PLACE");
                            life_first_morning_done();
                        } else wake_scene(sub, player, dating, is_home_room(home) ? "YOUR PLACE" : "THEIR PLACE");
                        if (home >= 0 && home != id) {
                            id = home; r = room_for(id); build(r);
                            w = r->w / 2; d = r->d / 2; px = 0; pz = d - 0.9f; pyaw = 180;
                        }
                        strcpy(mng, "You are up, and the day starts here.");
                    } else sprintf(mng, "Morning. It's %s.", clock_str());
                    note = mng;
                    game_save();
                }
                else { note_title = u->label; note = u->msg; }
            } else if (near_n >= 0) { talk = near_n; line = 0; }
        }
        if ((kd & KEY_START) && shop < 0) break;
        if (redraw) {
            redraw = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 3 + y / 60, 6 + y / 28));
            fill_rect(fb, 0, 0, 256, 24, RGB15(5, 5, 11)); fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 4, label ? label : r->name, RGB15(31, 31, 31));
            char b[40]; sprintf(b, "CASH  $%d", money); draw_text(fb, font_ui_bin, 8, 32, b, RGB15(31, 27, 8));
            if (room_disc) { sprintf(b, "FAMILY -%d%%", room_disc); draw_text(fb, font_ui_bin, 104, 32, b, RGB15(31, 27, 8)); }
            if (toys) { sprintf(b, "TOYS %d/6", toys); draw_text(fb, font_ui_bin, 190, 32, b, RGB15(24, 24, 30)); }
            if (r->u && (id == 13 || id == 30)) {
                int sh = street_club_shows();
                sprintf(b, "SHOWS %d/3", ((sh & 1) ? 1 : 0) + ((sh & 2) ? 1 : 0) + ((sh & 4) ? 1 : 0));
                draw_text(fb, font_ui_bin, 190, 32, b, RGB15(31, 20, 10));
            }
            if (talk >= 0 || note || near_u >= 0) { fill_rect(fb, 4, 92, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 92, 252, 93, RGB15(29, 23, 7)); }
            if (talk >= 0) {
                const RNpc *n = &r->n[talk];
                if (n->cast < 100) { const u16 *pp = cast_portrait(n->cast); for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(100 + y) * 256 + 10 + x] = pp[y * 46 + x] | BIT(15); }
                draw_text(fb, font_big_bin, n->cast < 100 ? 62 : 10, 96, n->name, RGB15(31, 26, 8));
                wrap2(fb, n->cast < 100 ? 62 : 10, 118, n->cast < 100 ? 184 : 236, n->lines[line], RGB15(31, 31, 31));
            } else if (note) { draw_text(fb, font_big_bin, 10, 96, note_title, RGB15(31, 26, 8)); wrap2(fb, 10, 118, 236, note, RGB15(31, 31, 31)); }
            else if (near_u >= 0) {
                int is_show = r->u[near_u].type == U_SELL_CROWD;
                int venue = live_venue_index(label);
                int played = is_show && ((street_club_shows() >> venue) & 1);
                draw_text(fb, font_big_bin, 10, 96, is_show ? (played ? "ENCORE NIGHT" : "SHOW NIGHT") : r->u[near_u].label, RGB15(31, 26, 8));
                if (r->u[near_u].type == U_SNACK) {
                    static char sm[96];
                    sprintf(sm, "Locked in. %d day%s without snacks. A: SNACKS $5   X: UNLOCK", life_snack_days(), life_snack_days() == 1 ? "" : "s");
                    wrap2(fb, 10, 118, 236, sm, RGB15(31, 31, 31));
                } else if (is_show) wrap2(fb, 10, 118, 236, played ? "The house knows you. Another set sells every dub you carry, raises FEAR and brings the next rumour." : "A: perform a set. The crowd buys every dub you carry, pays a live bonus and a $30 door cut, raises FEAR and tells you where the next master is.", RGB15(31, 31, 31));
                else wrap2(fb, 10, 118, 236, r->u[near_u].type == U_LOOK ? "A: take a look." : r->u[near_u].msg, RGB15(31, 31, 31));
            }
            else if (near_n >= 0) { sprintf(b, "A: TALK TO %s", r->n[near_n].name); draw_text(fb, font_ui_bin, 8, 140, b, RGB15(31, 31, 31)); }
            if (arr >= 0) {
                fill_rect(fb, 4, 84, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 84, 252, 85, RGB15(29, 23, 7));
                draw_text(fb, font_big_bin, 10, 87, "ARRANGE THE FLAT", RGB15(31, 26, 8));
                draw_text(fb, font_big_bin, 10, 106, SHOP_NAME[arr], RGB15(31, 31, 31));
                sprintf(b, "%s%d  %s%d", deco_dx[arr] < 0 ? "-" : "+", deco_dx[arr] < 0 ? -deco_dx[arr] : deco_dx[arr],
                        deco_dz[arr] < 0 ? "-" : "+", deco_dz[arr] < 0 ? -deco_dz[arr] : deco_dz[arr]);
                draw_text(fb, font_ui_bin, 10, 126, b, RGB15(24, 24, 30));
                draw_text(fb, font_ui_bin, 10, 138, SHOP_WALL[arr] ? "Hangs on the wall. L/R: next piece." : "It slides on half a metre. L/R: next piece.", RGB15(20, 21, 27));
            }
            if (shop >= 0) {
                fill_rect(fb, 4, 84, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 84, 252, 85, RGB15(29, 23, 7));
                draw_text(fb, font_big_bin, 10, 87, "THE FURNITURE AISLE", RGB15(31, 26, 8));
                for (int i = 0; i < SHOP_COUNT; i++) {
                    int x = 6 + (i / 7) * 126, y = 102 + (i % 7) * 9, has = (owned >> i) & 1;
                    char row[40]; sprintf(row, "%s%s $%d", i == shop ? ">" : " ", SHOP_NAME[i], SHOP_COST[i]);
                    if (i == shop) fill_rect(fb, x - 2, y - 1, x + 122, y + 8, RGB15(9, 8, 2));
                    draw_text(fb, font_ui_bin, x, y, row, has ? RGB15(9, 22, 11) : (money >= SHOP_COST[i] ? RGB15(31, 31, 31) : RGB15(15, 10, 10)));
                }

            }
            fill_rect(fb, 0, 170, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 170, 256, 171, RGB15(29, 23, 7));
            if (shop >= 0) {
                /* the description (or the answer to a buy) sits on the footer, so the list never runs under it */
                draw_text_fit(fb, font_ui_bin, 128, 174, note ? note : SHOP_DESC[shop], RGB15(26, 28, 31), 246);
                draw_text(fb, font_ui_bin, 6, 183, "A: BUY   X: SELL   B: LEAVE", RGB15(28, 26, 12));
            }
            else if (arr >= 0) draw_text(fb, font_ui_bin, 6, 175, "PAD: MOVE   L/R: NEXT   A: KEEP   B: UNDO", RGB15(28, 26, 12));
            else if (is_home_room(id) && near_u >= 0 && r->u[near_u].type == U_SNACK) draw_text(fb, font_ui_bin, 6, 175, "A: SNACKS   X: UNLOCK   YELLOW MAT: EXIT", RGB15(28, 26, 12));
            else if (is_home_room(id) && near_u >= 0 && r->u[near_u].type == U_HOMELAP) draw_text(fb, font_ui_bin, 6, 175, "A: PRIVATE DANCE   YELLOW MAT: EXIT", RGB15(28, 26, 12));
            else if (is_home_room(id)) draw_text(fb, font_ui_bin, 6, 175, "A: USE   SELECT: ARRANGE   YELLOW MAT: EXIT", RGB15(20, 21, 27));
            else draw_text(fb, font_ui_bin, 6, 175, "A: TALK / USE     YELLOW MAT: EXIT", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        static int was_u = -2, was_n = -2;
        if (near_u != was_u || near_n != was_n) { was_u = near_u; was_n = near_n; redraw = 1; }
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float cz = pz * 0.5f, cy = 4.4f + r->d * 0.12f;
        gluLookAt(px * 0.6f * SC, cy * SC, (cz + 4.6f + r->d * 0.22f) * SC, px * 0.6f * SC, 1.0f * SC, (cz - 0.8f) * SC, 0, 1, 0);
        glCallList(dl_room);
        lights_on();
        Pose p; memset(&p, 0, sizeof p);
        float s = sinf(walk), amp = speed > 0 ? 1.0f : 0;
        p.hip[0] = 24 * s * amp; p.hip[1] = -24 * s * amp; p.kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p.kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
        p.sh[0] = 8 - 22 * s * amp; p.sh[1] = 8 + 22 * s * amp; p.roll[0] = p.roll[1] = 10; p.el[0] = p.el[1] = 14; p.py = -MAT_Y;
        draw_wrestler(me, px, pz, pyaw, &p, 2);
        for (int i = 0; i < r->nn; i++) {
            const RNpc *n = &r->n[i];
            if (n->cast == player) continue;
            if (id == 13 && (i == 1 || i == 2)) continue;        /* Ronda and Mariah dance on the stage below */
            Pose q;
            if (id == 30) dance_pose(&q, i % 3, frame * 0.18f + i * 1.7f);
            else if (id == 13 && i >= 3) dance_pose(&q, (i - 3) % 3, frame * 0.18f + i * 1.3f);
            else {
                memset(&q, 0, sizeof q); q.sh[0] = q.sh[1] = 8; q.roll[0] = q.roll[1] = 10; q.el[0] = q.el[1] = 16; q.py = -MAT_Y + sinf(frame * 0.05f + i) * 0.005f; q.head = sinf(frame * 0.03f + i * 2) * 5;
            }
            wr_lod = 1;
            draw_wrestler(n->cast < 100 ? cast_look(n->cast) : town_look(n->cast - 100), n->x, n->z, (i == talk || i == near_n) ? atan2f(px - n->x, pz - n->z) * 57.3f : 180, &q, 3 + i);
            wr_lod = 0;
        }
        if (id == 13) {
            /* The Palomino stage: Ronda works the pole, Mariah dances beside her, both move with the song. */
            Pose pd, pe;
            dance_pole(&pd, frame * 0.18f); pd.py += 0.42f;
            dance_exotic(&pe, frame * 0.16f + 1.7f); pe.py += 0.42f;
            wr_lod = 1;
            draw_wrestler(club_look(dancer_look(0), 0), -2.95f, 2.35f, -90.0f + 16.0f * sinf(frame * 0.05f), &pd, 9);
            draw_wrestler(club_look(dancer_look(1), 0), -2.05f, 2.65f, -72.0f + 20.0f * sinf(frame * 0.05f + 1.2f), &pe, 10);
            wr_lod = 0;
        }
        glFlush(0);
        swiWaitForVBlank();
    }
    room_open_id = -1;
    bgm_stop();
}
