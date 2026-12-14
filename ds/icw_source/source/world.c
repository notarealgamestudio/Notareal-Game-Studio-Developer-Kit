// ICW open world: three districts joined by bus stops and the farm truck.
//   Lakewood (Convenience Store / Hounds / ICW), Prince Royal Plaza (Goodwill), Moonlight Holler (the farm games).
// 3D on the top screen, the phone (map, goal, dialogue) on the bottom. Every building has a marked door.
#include "icw.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "fa_arena_bin.h"
#include "fa_quickmart_bin.h"
#include "fa_cardshop_bin.h"
#include "fa_house_bin.h"
#include "fa_walton_bin.h"
#include "fa_vane_bin.h"
#include "fa_goodwill_bin.h"
#include "fa_binmart_bin.h"
#include "fa_binmart_jewel_bin.h"
#include "fa_vane_hdl_bin.h"
#include "fa_cardshop_som_bin.h"
#include "fa_trailer_bin.h"
#include "fa_daycare_bin.h"
#include "fa_shawns_bin.h"
#include "fa_buffet_bin.h"
#include "fa_pizza_bin.h"
#include "fa_pal_bin.h"
#include "fa_belts_bin.h"
#include "fa_janice_bin.h"
#include "fa_barn_bin.h"
#include "fa_farmhouse_bin.h"
#include "w_grass_bin.h"
#include "w_road_bin.h"
#include "w_road_ew_bin.h"
#include "w_walk_bin.h"
#include "w_field_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

#define CC_RGB(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
void camera_reset(void) {}
int world_story;
const char *world_goal;
const Look *town_look(int i);
void room_run(u16 *sub, int player, int id);
void arcade_free(u16 *sub, int cab, int free);
extern int has_handheld;

enum { K_MATCH, K_HOLO, K_JOE, K_ROOM };
typedef struct { float x0, z0, x1, z1, h; const void *tex; u8 r, g, b, face; const char *name; u8 kind, arg; } Bldg;   // face 0: door on the south wall, 1: north
typedef struct { float x, z; const char *label, *msg; u8 to; float ax, az; u8 need; } Exit;   // need: 1 + the story unlock that opens it, 0 always open
/* One person in the street. `lines` is the greeting, shown a line at a time on A. `q` is the question that
 * follows it: the phone then offers up to three answers, each with its own reply and a friendship step.
 * cast >= 100 is a townsperson (their look comes from town_look), love is the romance slot: 1 JANICE,
 * 2 HEMAVATI, 3 MARIAH. */
typedef struct {
    u8 cast; float x, z; const char *name; const char *lines[4];
    const char *q; const char *opt[3], *reply[3]; signed char fr[3]; u8 love, fs;
    /* the day: work and home are building indices in this district's list (-1 none). From w0 to w1 the person
     * walks to work, at night they walk home, the rest of the time they drift around their own street. */
    signed char work, home; u8 sched, w0, w1;
    const char *warm;   // one more line, once you are friends (3 points)
} NpcDef;
typedef struct { const char *name; int ground; const Bldg *b; int nb; const Exit *e; int ne; const NpcDef *n; int nn; u8 sky[3]; int bgm; float sx, sz; } District;
#define N_(a) (int)(sizeof a / sizeof a[0])

// ---------------------------------------------------------------- Lakewood
static const Bldg B_LW[] = {
    { -34, -38, -8, -12, 9.0f, fa_arena_bin, 96, 100, 112, 0, "ICW ARENA", K_MATCH, 0 },
    { 8, -22, 24, -10, 5.0f, fa_cardshop_bin, 60, 50, 90, 0, "HOLO HITS", K_HOLO, 0 },
    { 27, -22, 38, -10, 4.5f, fa_vane_bin, 150, 140, 150, 0, "DR. VANE", K_ROOM, 2 },
    { -24, 12, -6, 24, 4.5f, fa_quickmart_bin, 230, 226, 216, 1, "QUICK MART", K_ROOM, 0 },
    { 9, 14, 19, 24, 4.0f, fa_house_bin, 170, 180, 168, 1, "JOE'S HOUSE", K_JOE, 0 },
    { 22, 12, 38, 26, 4.5f, fa_walton_bin, 196, 200, 210, 1, "WALTON MARKET", K_ROOM, 1 },
    { -34, 12, -16, 26, 7.0f, fa_house_bin, 214, 206, 196, 1, "LAKEWOOD LOFTS", K_ROOM, 16 },     // the apartments
    { 10, 27, 24, 37, 4.5f, fa_pal_bin, 150, 150, 168, 1, "LAKEWOOD GYM", K_ROOM, 17 },
    { -30, 27, -14, 37, 4.0f, fa_pizza_bin, 210, 90, 70, 1, "CROSSROADS DINER", K_ROOM, 18 },
};
static const Exit E_LW[] = { { 36, -6, "BUS STOP", "Route 2 to Prince Royal Plaza. A: ride the bus.", 1, -34, 9 },
                             { -36, -6, "STEVE'S TRUCK", "The farm truck, engine running. A: ride out to Moonlight Holler.", 2, 0, 28 },
                             { 0, 31, "SOUTH GATE", "A farm track runs south under a wooden gate.", 3, 0, -28, 1 + UN_STEVE },
                             { 40, 0, "EAST ROAD", "The road east runs to The Blocks. A: walk it.", 9, -33, -5.5f },
                             { -40, 0, "WEST ROAD", "The road west runs to West End. A: walk it.", 10, 33, -5.5f } };
static const NpcDef N_LW[] = {
    { C_CLIFF, -18, -8, "CLIFF", { "There you are! Doors open at seven.", "I booked a great show tonight. I think. I booked something.", "Wait, is tonight Tuesday? Doesn't matter. Wrestle good.", "Head in the big doors when you're ready." },
        .q = "HOW IS THE CARD TONIGHT?", .opt = { "IT'LL BE A GOOD SHOW", "I NEED A SPOT ON IT", "WHO MAIN EVENTS?" },
        .reply = { "He writes GOOD SHOW on his hand so he will not forget.", "He says name the finish and he will find you a slot.", "You. Probably. He says that to everyone, but he means it tonight." },
        .fr = { 2, 2, 1 }, .fs = 1, .work = 0, .home = 6, .sched = 1, .w0 = 9, .w1 = 18 },
    { C_HEATHER, 12, -6, "HEATHER", { "Hey! Tip: hold R and tap A for a running clothesline.", "Taunting fills your spirit bar. A full bar means your finisher.", "Heels only cheat when the ref looks away. Watch for it.", "Every building's open. Look for the yellow ENTER sign over the door." },
        .q = "WANT ANOTHER TIP?", .opt = { "HOW DO I FINISH A MATCH", "WHO ELSE IS ON TONIGHT", "THANKS FOR THE HELP" },
        .reply = { "Wear them down first. Finish when the bar is full, not before.", "Viper. Always Viper. He has not lost since the leaning tower.", "She says no problem, and means it. Most people mean the other thing." },
        .fr = { 2, 1, 2 }, .fs = 2, .work = 1, .home = 6, .sched = 1, .w0 = 10, .w1 = 19 },
    { C_JOE, 15, 10, "JOE", { "Oh. It's you. Were you following me?", "Kidding. Mostly. You going to the show tonight?", "I set a high score on Hounds and somebody unplugged it.", "That's not a coincidence. Think about it." },
        .q = "SO WHAT DO YOU WANT?", .opt = { "TO HANG OUT", "ABOUT THE UNPLUGGING", "NOTHING. JUST SAYING HI" },
        .reply = { "He looks at the ground, then says fine. After the show.", "He has a list. He will not show you the list yet.", "He nods once. That is a lot, from Joe." },
        .fr = { 2, 1, 1 }, .fs = 3, .work = 3, .home = 4, .sched = 1, .w0 = 12, .w1 = 20 },
    { 100, -8, -6, "FAN", { "No way! Can I get a picture after the show?", "I drove from Tacoma for this.", "", "" } },
    { 101, -26, -6, "FAN", { "I heard on a wrestling podcast this place is the real deal.", "They said indie shows are where it's at now.", "", "" } },
    { 102, 4, 6, "FAN", { "Viper stole my nachos last week. Allegedly.", "Somebody beat him for me, okay?", "", "" } },
    { 103, -12, 8, "FAN", { "Quick Mart's got two-for-one hot dogs tonight.", "Ringside seats smell like mustard. Worth it.", "", "" } },
    { 104, 30, 8, "COMMUTER", { "Bus to the plaza comes every ten minutes. Goodwill, the buffet, Shawn's.", "The farm truck's on the west end if you want Moonlight Holler.", "", "" } },
    { C_SLOT3, -22, 8, "DAISY", { "I took the diner shift. Six till two, then I train.", "Crossroads Diner, right there. The pie is better than the coffee.", "Cliff gave me a lock on Wednesday. A real one.", "" },
        .q = "HOW IS THE NEW JOB?", .opt = { "THE PIE IS GOOD", "I WATCHED YOUR MATCH", "NEED A TRAINING PARTNER" },
        .reply = { "She laughs and says ask for the peach one, not the cherry.", "She says she lost the finish but she will get it back.", "She says seven in the morning, and she is not joking." },
        .fr = { 2, 2, 2 }, .fs = 11, .work = 8, .home = 7, .sched = 1, .w0 = 6, .w1 = 14 },
    { C_SLOT1, -26, -6, "BMAC", { "You're the one Cliff keeps talking about. He talks about everybody.", "Nine years feeding eight hundred a day. Now I hit people. Better hours.", "The arena kitchen still calls me when the fryer dies.", "" },
        .q = "YOU EAT YET?", .opt = { "NOT YET", "WHAT IS GOOD", "I'M HERE TO TRAIN" },
        .reply = { "He points at the diner and says the meatloaf, and does not smile.", "He says the pie, and the coffee only if you are brave.", "He says the ring is open, and he will be in it." },
        .fr = { 2, 1, 2 }, .fs = 18, .work = 0, .home = 6, .sched = 1, .w0 = 8, .w1 = 16,
        .warm = "BMAC says you are welcome in his kitchen any time. He means the arena one." },
    { 105, -13, 8, "BAKER", { "Don't stand in the door, hon, the cold gets in.", "Daisy's on the early shift. She's quick. Quicker than the last one.", "", "" } },
    { C_SLOT11, -14, -6, "CORY", { "My father main evented this building in 1994. His poster is still in the lobby.", "People come over to tell me about him. Then they stay for me. That took a while.", "I am not him. I am getting used to that.", "" },
        .q = "WHAT IS IT LIKE, FOLLOWING HIM?", .opt = { "THE CROWD LOVES YOU", "YOU SHOULD WRESTLE YOUR OWN MATCH", "I NEVER SAW HIM WRESTLE" },
        .reply = { "He says they love the name. He is working on the rest of it.", "He says that is the plan, and says it like he has said it to a mirror.", "He says then watch me and we will both find out." },
        .fr = { 2, 2, 1 }, .fs = 24, .work = 0, .home = 6, .sched = 1, .w0 = 10, .w1 = 19 },
};
// ---------------------------------------------------------------- Prince Royal Plaza (the Goodwill strip)
static const Bldg B_PZ[] = {
    { -38, -30, -26, -12, 5.0f, fa_binmart_bin, 190, 190, 196, 0, "BINMART", K_ROOM, 4 },
    { -26, -30, -16, -12, 4.5f, fa_daycare_bin, 230, 220, 190, 0, "DAYCARE", K_ROOM, 5 },
    { -16, -32, 6, -12, 6.0f, fa_goodwill_bin, 200, 196, 186, 0, "GOODWILL", K_ROOM, 3 },
    { 6, -30, 18, -12, 5.0f, fa_shawns_bin, 120, 90, 70, 0, "SHAWN'S", K_ROOM, 6 },
    { 18, -30, 28, -12, 4.5f, fa_buffet_bin, 210, 190, 150, 0, "BUFFET", K_ROOM, 7 },
    { 28, -30, 38, -12, 4.5f, fa_pizza_bin, 220, 210, 190, 0, "PIZZA", K_ROOM, 8 },
};
static const Exit E_PZ[] = { { -36, 9, "BUS STOP", "Route 2 back to Lakewood. A: ride the bus.", 0, 33, -5.5f },
                             { 2, 12, "DONATION BELL", "The drive-thru drop-off. Drive over the bell and Cody comes out for the box. A: ding it.", 255, 0, 0 } };
static const NpcDef N_PZ[] = {
    { 100, -4, -8, "CODY", { "Oh. Hey. I'm on carts. Somebody rang the donation bell nine times.", "It was me. I was testing it.", "", "" } },
    { 101, 12, -8, "SHOPPER", { "Shawn's has air hockey in the back. And those little Italian toys.", "My kid has five. The sixth one is ruining my life.", "", "" } },
    { 102, 22, -6, "REGULAR", { "Buffet's eight bucks. Wrestlers eat double.", "I saw the big Boston fella clear the crab rangoon. Twice.", "", "" } },
    { 103, -30, -6, "BIN DIVER", { "Binmart restocks at noon. I've been here since six.", "Found a wrestling belt in there once. Paper plates. Still counts.", "", "" } },
    { 104, -20, 2, "PARENT", { "Daycare lets out at five. The kids all play wrestling now.", "Mine does the Forehead Tap on the dog.", "", "" } },
};
// ---------------------------------------------------------------- Moonlight Holler
static const Bldg B_FM[] = {
    { -30, -30, -12, -14, 8.0f, fa_barn_bin, 170, 40, 40, 0, "THE BARN", K_ROOM, 9 },
    { 12, -26, 26, -14, 4.5f, fa_farmhouse_bin, 236, 230, 210, 0, "FARMHOUSE", K_ROOM, 10 },
};
static const Exit E_FM[] = { { 0, 34, "STEVE'S TRUCK", "The truck back to Lakewood. A: ride into town.", 0, -33, -5.5f },
                             { 30, 6, "THE WINDMILL", "It still turns. Some days that's enough. Somebody scratched DIRT ROAD BRAWLER CHAMP '94 into the post.", 255, 0, 0 },
                             { -6, 14, "THE DIRT ROAD", "The old brawling spot. The grass never grew back. The cabinet's in the barn.", 255, 0, 0 } };
static const NpcDef N_FM[] = {
    { C_REBECCA, 16, -10, "REBECCA", { "Welcome to Moonlight Holler. Mind the guinea pigs. They run the place.", "I work Goodwill mornings and the ring on weekends. The farm gets what's left.", "Harvest Brawl's in the barn. The whole town comes.", "" },
        .q = "WHAT BRINGS YOU OUT HERE?", .opt = { "THE HARVEST BRAWL", "THE QUIET", "YOU, HONESTLY" },
        .reply = { "Good. The barn needs a crowd and the crowd needs a reason.", "She laughs. Out here quiet is a full-time job.", "She says that is the first honest answer she has had all week." },
        .fr = { 2, 1, 2 }, .fs = 4, .work = 0, .home = 1, .sched = 1, .w0 = 8, .w1 = 16 },
    { C_STEVE, -18, -10, "STEVE", { "Corn came in at half this year.", "Wrestling pays the feed bill. So does the Dirt Road Brawler cabinet, a quarter at a time.", "", "" },
        .q = "WANT TO SEE THE FARM?", .opt = { "I'D LIKE THAT", "MAYBE LATER", "HOW BAD WAS THE CORN" },
        .reply = { "He walks you to the fence and talks for an hour. It is the best hour of his month.", "He nods and says the greenhouse is warm the day it rains.", "Half. He says it twice, quietly, the second time." },
        .fr = { 2, 0, 1 }, .fs = 5, .work = 0, .home = 1, .sched = 1, .w0 = 6, .w1 = 15 },
    { C_SLOT8, 10, 8, "YI", { "New in town. Everyone says that like it is a warning.", "I train at the gym and I work the farm. Both are honest.", "You are the first person to say hello twice.", "" },
        .q = "HOW IS THE FARM?", .opt = { "HARD WORK", "I COULD HELP", "I DON'T KNOW" },
        .reply = { "She says hard is not the same as bad.", "She says come by at six and brings two pairs of gloves.", "She says that is all right. Nobody knows at first." },
        .fr = { 2, 2, 1 }, .fs = 22, .work = 0, .home = 1, .sched = 1, .w0 = 7, .w1 = 15,
        .warm = "YI says you are the first friend she made here. She counts you." },
    { 102, 4, 4, "NEIGHBOR", { "Best eggs in the county. Worst roads.", "That windmill's been turning since before the plaza was a plaza.", "", "" } },
};
// ---------------------------------------------------------------- The South Farm (opens when Steve's story is finished)
// Steve and Rebecca's own place: a brown and white trailer, a small garden and a chicken farm, the way
// Super Moonlight Holler has one. It sits south of Lakewood's main road crossing, behind the wooden gate.
static const Bldg B_SF[] = {
    { -15, -22, -2, -12, 3.4f, fa_trailer_bin, 150, 108, 82, 0, "STEVE & REBECCA", K_ROOM, 11 },
    { 10, -24, 20, -15, 3.2f, fa_barn_bin, 172, 54, 40, 0, "CHICKEN COOP", K_ROOM, 12 },
};
static const Exit E_SF[] = { { 0, -32, "THE WOODEN GATE", "The track back to Lakewood. A: walk north through the gate.", 0, 0, 28 },
                             { 22, 22, "THE OLD WELL", "The bucket still comes up wet. Rebecca says that is the whole farm in one sentence.", 255, 0, 0 } };
static const NpcDef N_SF[] = {
    { C_STEVE, -8, -6, "STEVE", { "Coffee's on. It's always on. Rebecca says that's the whole farm in one sentence.", "We bought this piece after the last season. Corn in the north field, hens in the yard.",         "Best eggs in the county. Worst road. Same as always.", "" }, .work = 1, .home = 0, .sched = 1, .w0 = 7, .w1 = 16 },
    { C_REBECCA, -3, -3, "REBECCA", { "Welcome to the farm. Mind the hens. They own the place now.", "That trailer is brown and white because Steve painted it. Twice. Wrong both times.",         "The garden's just tomatoes and peppers. And one sunflower with an attitude.", "" }, .work = 1, .home = 0, .sched = 1, .w0 = 7, .w1 = 13 },
    { 102, 6, 4, "FARMHAND", { "The hens lay in the morning. The rooster does his talking at four.", "Rebecca's the boss out here. Steve thinks he is. It's cute.", "", "" } },
    { 103, 14, 8, "HEN", { "Bawk.", "", "", "" } },
};
// ---------------------------------------------------------------- the second place at the end of each town road
// One more place for each of the four districts. The car drives to the end of the road and arrives here; the road
// runs back to the town it belongs to. Same data style as above, so the phone map, the doors and the prompts all work.
static const Bldg B_R1[] = {
    { -32, -24, -12, -12, 4.5f, fa_quickmart_bin, 214, 190, 150, 0, "ROUTE 9 DINER", K_ROOM, 0 },
    { 6, -26, 20, -14, 4.2f, fa_vane_bin, 150, 150, 164, 0, "GAS AND GARAGE", K_ROOM, 2 },
    { 24, 12, 36, 22, 3.4f, fa_trailer_bin, 150, 108, 82, 1, "MOTEL OFFICE", K_ROOM, 19 },
};
static const Exit E_R1[] = { { 0, 36, "THE ROAD OUT", "North runs to Ponyville. South runs back to Lakewood. Drive to either end of the road.", 0, -21, -5 } };
static const NpcDef N_R1[] = {
    { 100, -3, 4, "TRUCKER", { "Diesel is cheaper here than at the plaza.", "The diner does a chicken fried steak the size of a hubcap.", "", "" },
        .q = "WHERE ARE YOU HEADED?", .opt = { "PONYVILLE", "LAKEWOOD", "WHEREVER" },
        .reply = { "He says mind the club crowd and buy Mariah a hot dog.", "He says the south road will shake the fillings out of you.", "He says that is the only honest plan anyone has told him all week." },
        .fr = { 2, 1, 1 }, .fs = 6 },
    { 101, 6, 2, "MECHANIC", { "Your truck is fine. Your alignment is a rumour.", "That road north will shake the fillings out of you.", "", "" },
        .q = "SHE HOLDS UP A WRENCH", .opt = { "FIX THE ALIGNMENT", "HOW MUCH", "I WALK EVERYWHERE" },
        .reply = { "Twenty minutes and a coffee. She will not take money for it.", "She says for a wrestler, free. For the guy who beat Viper, double free.", "She says good. The road is a liar anyway." },
        .fr = { 2, 1, 1 }, .fs = 7 },
};
static const Bldg B_R2[] = {
    { -34, -22, -18, -10, 4.0f, fa_binmart_bin, 190, 190, 196, 0, "STORAGE 1-12", K_ROOM, 4 },
    { 4, -24, 20, -12, 4.4f, fa_shawns_bin, 120, 96, 74, 0, "HAUL YARD", K_ROOM, 6 },
};
static const Exit E_R2[] = { { 34, 4, "THE ROAD BACK", "East again to Prince Royal Plaza. Drive to either end of the road.", 1, -5, -6 } };
static const NpcDef N_R2[] = {
    { 102, -2, 2, "WATCHMAN", { "Twelve units. Eleven locks. One key, and I lost it.", "The Goodwill gets the good stuff. This yard gets the mattresses.", "", "" },
        .q = "DID YOU LOSE SOMETHING?", .opt = { "I LOST A KEY ONCE", "WHAT IS IN UNIT TWELVE", "JUST PASSING THROUGH" },
        .reply = { "He says they should start a club. He is serious.", "He says a belt. He says it too quickly, and then changes the subject.", "He writes that down as well, because he writes everything down." },
        .fr = { 2, 2, 0 }, .fs = 8 },
};
static const Bldg B_R3[] = {
    { -30, -26, -16, -14, 4.0f, fa_barn_bin, 172, 54, 40, 0, "BAIT AND TACKLE", K_ROOM, 12 },
    { 10, 8, 24, 20, 3.6f, fa_farmhouse_bin, 236, 230, 210, 1, "CREEK HOUSE", K_ROOM, 20 },
};
static const Exit E_R3[] = { { 0, -36, "THE ROAD BACK", "North to Moonlight Holler. Drive to either end of the road.", 2, 0, 26 } };
static const NpcDef N_R3[] = {
    { 102, -4, 2, "FISHERMAN", { "Creek is up. Bass do not care.", "The bridge is covered because the cows used it before the trucks did.", "", "" },
        .q = "HAVE YOU EVER FISHED?", .opt = { "NEVER", "NOT SINCE I WAS A KID", "ONLY FOR TROUT" },
        .reply = { "He hands you a rod and says nobody starts at the end.", "He says that is the best answer there is, and hands you a rod.", "He nods once. Nobody lies about trout." },
        .fr = { 2, 2, 1 }, .fs = 9 },
};
static const Bldg B_R4[] = {
    { -28, -26, -14, -14, 6.0f, fa_barn_bin, 160, 60, 44, 0, "HAY BARN", K_ROOM, 9 },
    { 12, -24, 22, -14, 3.2f, fa_barn_bin, 172, 54, 40, 0, "SILO SHED", K_ROOM, 12 },
};
static const Exit E_R4[] = { { 0, -36, "THE FARM GATE", "South to the South Farm. Drive to either end of the road.", 3, 0, -28 } };
static const NpcDef N_R4[] = {
    { C_REBECCA, 2, 4, "REBECCA", {         "This is the far field. The hens will not come out here.", "Good hay year. Bad road year. Same as always.", "", "" }, .work = 0, .home = 0, .sched = 1, .w0 = 6, .w1 = 14 },
};
// ---------------------------------------------------------------- Ponyville, the next town over
// The road from Route 9 runs in past a motel. Ponyville has the club (Mariah dances there), the belt shop
// (Hemavati makes the ICW championship in it) and the house of the company's richest superfan, Janice.
static const Bldg B_PV[] = {
    { -34, -14, -20, -2, 5.5f, fa_pal_bin, 66, 28, 58, 0, "THE PALOMINO", K_ROOM, 13 },
    { -16, -14, -6, -2, 4.0f, fa_belts_bin, 206, 176, 96, 0, "HEMAVATI'S BELTS", K_ROOM, 14 },
    { 6, -16, 22, -4, 4.6f, fa_janice_bin, 216, 196, 168, 0, "JANICE'S HOUSE", K_ROOM, 15 },
    { 26, -14, 36, -4, 3.6f, fa_trailer_bin, 150, 108, 82, 0, "PONYVILLE MOTEL", K_ROOM, 19 },
    { 20, 12, 36, 24, 4.0f, fa_shawns_bin, 120, 96, 74, 1, "PAWN AND PAWN", K_ROOM, 6 },
};
static const Exit E_PV[] = { { -18, 30, "NIGHT BUS", "The night bus back to Lakewood. A: ride it.", 0, 0, 26 },
                             { -27, 2, "THE ALLEY", "The stage door, a bouncer, and a sign that says NO WRESTLERS AFTER TWO.", 255, 0, 0 } };
static const NpcDef N_PV[] = {
    { 105, 14, 2, "JANICE", { "Oh my god. Oh my GOD. You're a wrestler. You're in ICW.",
        "I have every programme since 1994. Every one. I keep them in the dry.", "I don't want anything. A picture is plenty. Really.", "" },
        "WHAT DO YOU THINK OF HER WALL", { "BEST WALL I'VE EVER SEEN", "YOU COULD OPEN A MUSEUM", "I CAME TO SEE YOU" },
        { "She goes pink to the ears and writes it down.", "She writes MUSEUM on her hand and underlines it twice.", "She says it back to you slowly, like she is learning the words." },
        { 2, 1, 2 }, 1, .work = 0, .home = 2, .sched = 1, .w0 = 18, .w1 = 23 },
    { 106, -11, 2, "HEMAVATI", { "Mind the leather. It is older than you and worth more.", "I make the belts. The gold is real. The stories are better.",
        "Every champion since '94 wore something I cut and stitched myself.", "" },
        "SHE LOOKS UP FROM THE BENCH", { "SHOW ME HOW IT IS MADE", "WHO IS THE NEXT CHAMPION", "YOU SHOULD WEAR ONE" },
        { "So she does: rivets, dye, brass. An afternoon is gone.", "She says not yet, and taps the empty hook on the wall.", "She laughs and says she only makes them. She does not wear them." },
        { 2, 1, 2 }, 2, .work = 1, .home = 3, .sched = 1, .w0 = 9, .w1 = 19 },
    { 107, -30, 0, "MARIAH", { "You're the wrestler, right? I dance here Saturdays. The rest of the week I'm a person.",
        "Half this club came to the arena for the last show. The other half is still in here.", "You look like you're going to say something stupid. Go ahead.", "" },
        "SHE WAITS FOR IT", { "YOU WERE THE BEST THING I SAW", "I CAME TO SEE YOU DANCE", "I'D RATHER JUST TALK" },
        { "She covers her face with both hands, then checks whether you meant it.", "She says the next song is hers, and to sit where you can see.", "She says that is the first time anyone here asked for that." },
        { 2, 1, 2 }, 3, .work = 0, .home = 3, .sched = 1, .w0 = 19, .w1 = 23 },
    { C_SLOT7, 18, 2, "VICTOR", { "You are the wrestler. I am the man with two degrees and one bad knee.", "The eighteenth century had better politics and worse medicine.", "I do not drink. I critique.", "" },
        .q = "DO YOU READ?", .opt = { "SOMETIMES", "WHAT SHOULD I READ", "NOT REALLY" },
        .reply = { "He says that is more than most, and means it.", "He names a book about a war and a book about a farm. Both are short.", "He says honesty is rare, and writes it down." },
        .fr = { 2, 2, 1 }, .fs = 21, .work = 4, .home = 3, .sched = 1, .w0 = 11, .w1 = 19,
        .warm = "VICTOR says you are the only person here who listens. He has checked." },
    { 100, -22, 2, "DOORMAN", { "Two drink minimum. Or one drink and a good story.", "The bouncer's out tonight. I'm the bouncer. I'm also the coat check.", "Mariah goes on in ten. She is the only reason half of them are here.", "" },
        "HE ASKS WHAT YOU WANT", { "A TABLE FOR ONE", "WHERE IS THE STAGE", "JUST PASSING THROUGH" },
        { "He points at the good table by the stage, then says it is taken.", "Through the red door. Mind the step.", "Nobody just passes through Ponyville, he says." }, { 1, 1, 0 }, 0, 10 },
    { 101, 2, 6, "WAITRESS", { "The diner across the road is open all night. Half the club eats there at three.", "Mariah does the early number and then sits at the counter. She tips too much.", "", "" } },
    { 102, 26, 8, "PAWN BROKER", { "Buying and selling. Mostly selling.", "A fella sold me a championship belt last month. Wouldn't look me in the eye.", "", "" } },
    { C_SLOT9, 12, -3, "MANY", { "MANY MASKS! The mask is not merchandise. The mask is the man.", "In Mexico City they sell the mask at the door. Here they sell posters. I like the posters.", "A famous man walks into a small town and the town gets bigger. That is the job.", "" },
        .q = "DO YOU EVER TAKE THE MASK OFF?", .opt = { "NEVER", "AT HOME, SURELY", "I WOULD NOT ASK THAT" },
        .reply = { "He says never, and the whole street seems to agree with him.", "He says at home there is a door, and behind the door is a man, and that is enough.", "He puts a hand on your shoulder and says that is the right answer." },
        .fr = { 2, 1, 2 }, .fs = 25, .work = 0, .home = 3, .sched = 1, .w0 = 20, .w1 = 23 },
    { C_SLOT12, -6, 4, "SALLY", { "You are the wrestler. I dance here. Fridays and Saturdays, the late number.", "Half this room came for the show. The other half came because somebody told them about the show.", "I do one number and the whole town knows my name. Try doing that in a ring.", "" },
        .q = "DOES IT BOTHER YOU?", .opt = { "THE TOWN TALKS", "YOU COULD WRESTLE", "I CAME TO SEE YOU DANCE" },
        .reply = { "She says the town always talks, and the town pays the cover charge.", "She says she has thought about it. She has thought about it a lot.", "She smiles and says then sit where you can see, and do not blink." },
        .fr = { 2, 2, 2 }, .fs = 26, .work = 0, .home = 3, .sched = 1, .w0 = 19, .w1 = 23 },
};
// ---------------------------------------------------------------- The Blocks (east of Lakewood) and West End (west)
// Two more streets off the crossroads: houses, apartments, a corner store, a body shop, a laundromat, a diner.
// The road runs east and west out of Lakewood, so you can drive out of town on both sides of the crossing.
static const Bldg B_BK[] = {
    { -34, -34, -18, -16, 7.0f, fa_house_bin, 214, 206, 196, 0, "BLOCK 7 APARTMENTS", K_ROOM, 16 },
    { -10, -32, 4, -16, 4.4f, fa_quickmart_bin, 222, 218, 206, 0, "CORNER STORE", K_ROOM, 0 },
    { 10, -30, 26, -14, 4.6f, fa_vane_bin, 150, 150, 158, 0, "BODY SHOP", K_ROOM, 2 },
    { 30, -26, 38, -14, 3.8f, fa_shawns_bin, 120, 96, 74, 0, "WASH AND DRY", K_ROOM, 6 },
    { -34, 16, -16, 32, 4.2f, fa_house_bin, 170, 180, 168, 1, "MAPLE ST HOUSES", K_ROOM, 20 },
    { 0, 18, 14, 32, 4.0f, fa_pizza_bin, 210, 90, 70, 1, "THE BLOCKS DINER", K_ROOM, 18 },
    { 18, 16, 32, 30, 4.0f, fa_farmhouse_bin, 236, 230, 210, 1, "HOUSE 12", K_ROOM, 20 },
};
static const Exit E_BK[] = { { -36, -5, "THE ROAD WEST", "West again to the Lakewood crossroads. A: walk it.", 0, 33, -5.5f },
                             { 8, 6, "THE BUS SHELTER", "Route 12 comes through at six and never comes back. Somebody painted a belt on the glass.", 255, 0, 0 } };
static const NpcDef N_BK[] = {
    { C_SLOT5, -6, 6, "CARMEN", { "I moved into Block 7 last month. Best view of a parking lot in the county.", "Laundromat's honest work. Nobody steals your socks when you're folding them.", "You should come by the diner after. I know the cook.", "" },
        .q = "DO YOU LIKE IT HERE?", .opt = { "BLOCK 7 SEEMS QUIET", "WHAT DO YOU DO ALL DAY", "I COULD VISIT" },
        .reply = { "She says quiet is a compliment in this town, and it is.", "She folds shirts for the store and trains at the gym. Both pay.", "She says the diner, seven, and she will leave the door light on." },
        .fr = { 2, 2, 2 }, .fs = 12, .work = 3, .home = 7, .sched = 1, .w0 = 8, .w1 = 16 },
    { C_SLOT2, 12, 6, "COACH", { "You're standing on my line. That's a cone. That's a line.", "I coached high school football for nineteen years. Then I found this.", "Every match is a game plan. Most of them are bad.", "" },
        .q = "YOU WANT A DRILL?", .opt = { "SURE", "WHAT IS THE PLAN", "I'M GOOD" },
        .reply = { "He runs you through a warm-up that nearly kills you, then says again.", "He draws a play on a napkin. It is a clothesline.", "He says everybody's good until the third round." },
        .fr = { 2, 1, 2 }, .fs = 19, .work = 1, .home = 0, .sched = 1, .w0 = 9, .w1 = 17,
        .warm = "COACH says you have improved. From him, that is a parade." },
    { 106, 20, 6, "NEIGHBOUR", { "We got a diner. A real one. I have not cooked at home since.", "The body shop does the best work and the worst paperwork.", "", "" },
        .q = "YOU LIKE THE STREET?", .opt = { "IT IS GROWING ON ME", "HOW ARE THE APARTMENTS", "JUST LOOKING" },
        .reply = { "He says it grows on everybody. That is what a street does.", "He says Block 7 has a waiting list and a broken buzzer. Call early.", "He nods and goes back to his paper." },
        .fr = { 2, 1, 0 }, .fs = 13, .work = 1, .home = 6, .sched = 1, .w0 = 9, .w1 = 17 },
    { C_SLOT10, 4, 6, "TAMMI", { "I bought the corner unit. Cash. The lawyer said not to say that out loud.", "Money is not a personality. I am working on the personality.", "The diner here is better than the one I grew up eating in. Do not tell my mother.", "" },
        .q = "WHAT DO YOU DO ALL DAY?", .opt = { "NOTHING, APPARENTLY", "BUY SOMETHING", "TRAIN WITH ME" },
        .reply = { "She laughs and says she is very good at it.", "She says she already owns the building, so buy the coffee.", "She says she will be at the gym at six, and she is not joking." },
        .fr = { 1, 2, 2 }, .fs = 27, .work = 0, .home = 6, .sched = 1, .w0 = 11, .w1 = 18 },
    { 107, -24, 6, "MECHANIC", { "You want the alignment done, come before nine. After nine I am under a truck.", "That corner store has the only ice in the county that does not taste like a freezer.", "", "" },
        .q = "SOMETHING WRONG WITH THE RIDE?", .opt = { "JUST SAYING HI", "WHOSE TRUCK IS THAT", "I NEED WORK" },
        .reply = { "She says hi, and gets back under the truck.", "She says the red one has been on blocks since '96. Nobody claims it.", "She says start at the diner, they hire in cold weather." },
        .fr = { 1, 2, 1 }, .fs = 14, .work = 2, .home = 3, .sched = 1, .w0 = 7, .w1 = 18 },
};
static const Bldg B_WE[] = {
    { -36, -34, -20, -16, 7.0f, fa_house_bin, 208, 196, 176, 0, "WEST END APTS", K_ROOM, 16 },
    { -14, -32, 0, -16, 4.4f, fa_quickmart_bin, 200, 210, 190, 0, "BUDGET MART", K_ROOM, 0 },
    { 6, -30, 20, -16, 4.2f, fa_pizza_bin, 210, 90, 70, 0, "THE WEST END DINER", K_ROOM, 18 },
    { 26, -26, 38, -16, 4.0f, fa_vane_bin, 150, 150, 164, 0, "GARAGE", K_ROOM, 2 },
    { -34, 16, -14, 32, 4.2f, fa_house_bin, 170, 180, 168, 1, "CALDER HOUSES", K_ROOM, 20 },
    { -6, 18, 6, 32, 3.8f, fa_farmhouse_bin, 228, 214, 190, 1, "HOUSE 9", K_ROOM, 20 },
    { 12, 16, 26, 30, 4.4f, fa_shawns_bin, 120, 96, 74, 1, "THE WEST END LAUNDRY", K_ROOM, 6 },
};
static const Exit E_WE[] = { { 36, -5, "THE ROAD EAST", "East again to the Lakewood crossroads. A: walk it.", 0, -33, -5.5f },
                             { -8, 6, "THE BUS SHELTER", "The westbound shelter. The timetable is a poster for a show from 1997.", 255, 0, 0 } };
static const NpcDef N_WE[] = {
    { C_SLOT6, -4, 6, "MISTY", { "West End is the quiet one. You can hear the diner from the top of the street.", "I teach at the gym Tuesdays and Thursdays. The rest of the week I am here.", "My neighbour's cat runs this block and knows it.", "" },
        .q = "WHAT IS THERE TO DO HERE?", .opt = { "IT IS QUIET", "YOU TEACH AT THE GYM", "SHOW ME THE STREET" },
        .reply = { "She says quiet people find the good coffee. The diner has it.", "She says she will put you through a warm-up if you turn up, and she means it.", "She walks you to the corner and points out who lives where. It takes an hour." },
        .fr = { 2, 2, 2 }, .fs = 15, .work = 17, .home = 0, .sched = 1, .w0 = 9, .w1 = 15 },
    { C_SLOT4, 8, 6, "NICK", { "You're in my light. I'm kidding. There is no light.", "I fix phones in the day and break people at night. Balance.", "Chicago was loud. This town is loud in a different way.", "" },
        .q = "WHAT DO YOU WANT?", .opt = { "JUST SAYING HI", "FIX MY PHONE", "TALK ABOUT CHICAGO" },
        .reply = { "He nods, which from Nick is a speech.", "He says bring it by the shop, and do not drop it again.", "He talks for an hour and does not blink once." },
        .fr = { 1, 2, 2 }, .fs = 20, .work = 3, .home = 0, .sched = 1, .w0 = 10, .w1 = 18,
        .warm = "NICK says the town is better with you in it. Then he checks if anyone heard." },
    { 108, -22, 6, "LANDLADY", { "Rent's due Fridays. It has been Fridays since my mother had the building.", "Apartment's empty on the top floor. One bed, one window, one very good radiator.", "", "" },
        .q = "LOOKING FOR A PLACE?", .opt = { "WHAT IS THE RENT", "IS IT TRUE ABOUT THE RADIATOR", "NOT TODAY" },
        .reply = { "Fifty a week, and it comes off the deposit. She says it like a dare.", "She says it ticks, and the ticking is the best part.", "She says the top floor will still be there next week, and it is not." },
        .fr = { 2, 2, 0 }, .fs = 16, .work = 0, .home = 0, .sched = 1, .w0 = 9, .w1 = 17 },
    { 109, 12, 6, "COOK", { "Diner opens at six. Do not sit in the booth by the window unless you want to hear everything.", "The gym across the road is loud all day and I still hear the diner bell over it.", "", "" },
        .q = "YOU EATING?", .opt = { "WHAT IS GOOD", "COFFEE ONLY", "I ALREADY ATE" },
        .reply = { "She says the meatloaf and does not smile, because it is not a joke.", "She says coffee is a meal if you stand up after.", "She says good, then. She means it." },
        .fr = { 2, 1, 0 }, .fs = 17, .work = 2, .home = 0, .sched = 1, .w0 = 5, .w1 = 14 },
};
static const District DIST[11] = {
    { "LAKEWOOD", 0, B_LW, N_(B_LW), E_LW, N_(E_LW), N_LW, N_(N_LW), { 12, 16, 26 }, 1, -21, -5 },
    { "PRINCE ROYAL PLAZA", 1, B_PZ, N_(B_PZ), E_PZ, N_(E_PZ), N_PZ, N_(N_PZ), { 16, 22, 30 }, 1, -5, -6 },
    { "MOONLIGHT HOLLER", 2, B_FM, N_(B_FM), E_FM, N_(E_FM), N_FM, N_(N_FM), { 22, 20, 18 }, 3, 0, 26 },
    { "THE SOUTH FARM", 3, B_SF, N_(B_SF), E_SF, N_(E_SF), N_SF, N_(N_SF), { 8, 15, 22 }, 3, 0, -28 },
    { "ROUTE 9 TRUCK STOP", 4, B_R1, N_(B_R1), E_R1, N_(E_R1), N_R1, N_(N_R1), { 20, 17, 15 }, 1, 0, 28 },
    { "PLAZA STORAGE YARD", 4, B_R2, N_(B_R2), E_R2, N_(E_R2), N_R2, N_(N_R2), { 18, 19, 22 }, 1, 0, 26 },
    { "HOLLER CREEK BRIDGE", 4, B_R3, N_(B_R3), E_R3, N_(E_R3), N_R3, N_(N_R3), { 22, 21, 17 }, 3, 0, 26 },
    { "THE FAR FIELD", 4, B_R4, N_(B_R4), E_R4, N_(E_R4), N_R4, N_(N_R4), { 10, 16, 21 }, 3, 0, 26 },
    { "PONYVILLE", 5, B_PV, N_(B_PV), E_PV, N_(E_PV), N_PV, N_(N_PV), { 9, 7, 18 }, 2, 0, 26 },
    { "THE BLOCKS", 4, B_BK, N_(B_BK), E_BK, N_(E_BK), N_BK, N_(N_BK), { 18, 12, 14 }, 1, -2, 8 },
    { "WEST END", 4, B_WE, N_(B_WE), E_WE, N_(E_WE), N_WE, N_(N_WE), { 20, 14, 12 }, 1, 2, 8 },
};

/* the car and the road out of each place.
 * end: 0 north (z=-40), 1 south (z=+40), 2 east (x=+40), 3 west (x=-40). axis: 0 the road runs north-south, 1 east-west.
 * to: the place reached by driving to that end. A pair points at each other with opposite ends, so the car always
 * arrives at the far end of the other place's road, facing in. */
typedef struct { float carx, carz, cara, lane; u8 axis, to[4]; } Road;   // lane: the road centre across the axis
/* to[0..3] is the place the road reaches at its north, south, east and west end (255 = no road that way), so
 * every direction you can drive goes somewhere different. You come in at the opposite end of the new road,
 * facing into the map. */
static const Road ROAD[11] = {
    { 2.2f, 8.0f, 180, 0, 0, { 4, 255, 9, 10 } },        // Lakewood: north to Route 9, east to The Blocks, west to West End
    { 0.0f, 18.0f, 90, 18, 1, { 255, 255, 255, 5 } },     // Plaza: west to the storage yard
    { 2.0f, 20.0f, 180, 0, 0, { 7, 6, 255, 255 } },       // Holler: north to the far field, south to the creek
    { -1.8f, 2.0f, 0, 0, 0, { 7, 255, 255, 255 } },       // South Farm: north to the far field
    { 2.0f, 30.0f, 180, 0, 0, { 8, 0, 255, 255 } },       // Route 9: north to Ponyville, south to Lakewood
    { 0.0f, 2.0f, 90, 0, 1, { 255, 255, 1, 255 } },       // Storage yard: east to the plaza
    { 0.0f, -30.0f, 0, 0, 0, { 2, 255, 255, 255 } },      // Creek bridge: north to the holler
    { 0.0f, 30.0f, 180, 0, 0, { 255, 3, 255, 255 } },     // Far field: south to the South Farm
    { 2.0f, 30.0f, 180, 0, 0, { 255, 4, 255, 255 } },     // Ponyville: south to Route 9
    { 2.0f, 0.0f, 90, 0, 1, { 255, 255, 255, 0 } },       // The Blocks: west to Lakewood
    { -2.0f, 0.0f, 270, 0, 1, { 255, 255, 0, 255 } },     // West End: east to Lakewood
};

// ---------------------------------------------------------------- runtime state
/* down: frames left on the ground after the car hit them. hurt: they get up limping and stay hurt for the rest
 * of the visit, which is the visible injury the owner asked for. */
typedef struct { const Look *lk; float x, z, yaw, hx, hz, walk, speed; int timer; const NpcDef *d; u8 down, hurt; } Npc;
static Npc N[16];
static int nn, cur;
static const District *dd;
static int npc_out(const NpcDef *d);   // 0 when a person without a schedule has gone home for the night
static int tGrass, tRoad, tRoadEW, tWalk, tField, btex[11][10];

/* A finished story changes a shop: the sign on the building, the name on the phone map and the door prompt
 * all come from here, so they can never disagree. */
static const char *bname(const Bldg *b)
{
    if ((unlocks[UN_REBECCA]) && !strcmp(b->name, "BINMART")) return "FRIENDSHIP BRACELETS";
    if ((unlocks[UN_AUSTIN]) && !strcmp(b->name, "DR. VANE")) return "HDL OFFICE";
    if ((unlocks[UN_SQUID]) && !strcmp(b->name, "HOLO HITS")) return "HOLO HITS COMICS";
    return b->name;
}
static const char *bname_map(const Bldg *b)      // the phone map has room for a short label
{
    if (!strcmp(b->name, "STEVE & REBECCA")) return "TRAILER";
    if (!strcmp(b->name, "LAKEWOOD LOFTS")) return "LOFTS";
    if (!strcmp(b->name, "LAKEWOOD GYM")) return "GYM";
    if (!strcmp(b->name, "CROSSROADS DINER")) return "DINER";
    if (!strcmp(b->name, "BLOCK 7 APARTMENTS")) return "BLOCK 7";
    if (!strcmp(b->name, "CORNER STORE")) return "STORE";
    if (!strcmp(b->name, "BODY SHOP")) return "SHOP";
    if (!strcmp(b->name, "WASH AND DRY")) return "WASH";
    if (!strcmp(b->name, "MAPLE ST HOUSES")) return "HOUSES";
    if (!strcmp(b->name, "THE BLOCKS DINER")) return "DINER";
    if (!strcmp(b->name, "HOUSE 12")) return "HOUSE";
    if (!strcmp(b->name, "WEST END APTS")) return "APTS";
    if (!strcmp(b->name, "BUDGET MART")) return "MART";
    if (!strcmp(b->name, "THE WEST END DINER")) return "DINER";
    if (!strcmp(b->name, "CALDER HOUSES")) return "HOUSES";
    if (!strcmp(b->name, "HOUSE 9")) return "HOUSE";
    if (!strcmp(b->name, "THE WEST END LAUNDRY")) return "LAUNDRY";
    if (!strcmp(b->name, "CHICKEN COOP")) return "COOP";
    if (!strcmp(b->name, "BINMART") && unlocks[UN_REBECCA]) return "JEWELRY";
    if (!strcmp(b->name, "DR. VANE") && unlocks[UN_AUSTIN]) return "HDL";
    if (!strcmp(b->name, "HOLO HITS") && unlocks[UN_SQUID]) return "COMICS";
    return bname(b);
}
static const void *btex_for(const Bldg *b)
{
    if ((unlocks[UN_REBECCA]) && !strcmp(b->name, "BINMART")) return fa_binmart_jewel_bin;
    if ((unlocks[UN_AUSTIN]) && !strcmp(b->name, "DR. VANE")) return fa_vane_hdl_bin;
    if ((unlocks[UN_SQUID]) && !strcmp(b->name, "HOLO HITS")) return fa_cardshop_som_bin;
    return b->tex;
}
static u32 wpool[26000];
static const u32 *dl_ground[8], *dl_bldg[10], *dl_props;
static const float QC[4][2] = { { -20, -20 }, { 20, -20 }, { -20, 20 }, { 20, 20 } };
static float gox, goz;
static int gq;

static int load_pal16(const void *bin, int w, int h)
{
    int id;
    glGenTextures(1, &id);
    glBindTexture(0, id);
    glTexImage2D(0, 0, GL_RGB16, w, h, 0, TEXGEN_TEXCOORD, (const u8 *)bin + 32);
    glColorTableEXT(0, 0, 16, 0, 0, (const u16 *)bin);
    return id;
}

static void gquad(float x0, float z0, float x1, float z1, float y, float tpm)
{
    float sx = x1 - x0, sz = z1 - z0;
    int nx = (int)(sx / 20.0f + 0.999f), nz = (int)(sz / 20.0f + 0.999f);
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float a0 = x0 + sx * i / nx, a1 = x0 + sx * (i + 1) / nx, b0 = z0 + sz * j / nz, b1 = z0 + sz * (j + 1) / nz;
            float cx = (a0 + a1) / 2, cz = (b0 + b1) / 2;
            if (((cx >= 0) + 2 * (cz >= 0)) != gq) continue;
            int u0 = (int)(a0 * tpm) % 1024, v0 = (int)(b0 * tpm) % 1024, u1 = u0 + (int)((a1 - a0) * tpm), v1 = v0 + (int)((b1 - b0) * tpm);
            T(u0, v0); V(a0 - gox, y, b0 - goz); T(u1, v0); V(a1 - gox, y, b0 - goz);
            T(u1, v1); V(a1 - gox, y, b1 - goz); T(u0, v1); V(a0 - gox, y, b1 - goz);
        }
}
// box in the current quadrant's local space (skipped when it belongs to another quadrant)
static void gbox(float x0, float y0, float z0, float x1, float y1, float z1, int r, int g, int b)
{
    float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    if (((cx >= 0) + 2 * (cz >= 0)) != gq) return;
    box(x0 - gox, y0, z0 - goz, x1 - gox, y1, z1 - goz, r, g, b);
}
static void gtree(float x, float z, float s)
{
    gbox(x - 0.15f, 0, z - 0.15f, x + 0.15f, 1.4f * s, z + 0.15f, 96, 66, 40);
    gbox(x - 1.0f * s, 1.2f * s, z - 1.0f * s, x + 1.0f * s, 2.6f * s, z + 1.0f * s, 46, 104, 44);
    gbox(x - 0.7f * s, 2.5f * s, z - 0.7f * s, x + 0.7f * s, 3.4f * s, z + 0.7f * s, 60, 126, 52);
}

// Grass everywhere except under the given rectangles, so no ground layers overlap (overlapping coplanar
// layers z-fight - the flashing road/grass reported on DraStic). Cells come from the rectangles' own edges.
static void grass_cut(const float (*r)[4], int n, float tpm)
{
    float xs[48], zs[48]; int nx = 0, nz = 0;
    xs[nx++] = -40; xs[nx++] = 40; zs[nz++] = -40; zs[nz++] = 40;
    for (int i = 0; i < n; i++) { xs[nx++] = r[i][0]; xs[nx++] = r[i][2]; zs[nz++] = r[i][1]; zs[nz++] = r[i][3]; }
    for (int i = 0; i < nx; i++) for (int j = i + 1; j < nx; j++) if (xs[j] < xs[i]) { float t = xs[i]; xs[i] = xs[j]; xs[j] = t; }
    for (int i = 0; i < nz; i++) for (int j = i + 1; j < nz; j++) if (zs[j] < zs[i]) { float t = zs[i]; zs[i] = zs[j]; zs[j] = t; }
    for (int a = 0; a + 1 < nx; a++) for (int b = 0; b + 1 < nz; b++) {
        float x0 = xs[a], x1 = xs[a + 1], z0 = zs[b], z1 = zs[b + 1];
        if (x1 - x0 < 0.01f || z1 - z0 < 0.01f || x0 < -40 || x1 > 40 || z0 < -40 || z1 > 40) continue;
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; int covered = 0;
        for (int i = 0; i < n; i++) if (cx > r[i][0] && cx < r[i][2] && cz > r[i][1] && cz < r[i][3]) { covered = 1; break; }
        if (!covered) gquad(x0, z0, x1, z1, 0, tpm);
    }
}

// Texture VRAM is tight (every wrestler face is 16 KB): the town keeps only the current district's storefronts,
// and gives everything back while you're inside Holo Hits and when you leave town.
static void world_tex_load(void)
{
    if (tGrass) return;
    tGrass = load_tex(w_grass_bin, 64, 64, 1); tRoad = load_tex(w_road_bin, 64, 64, 1); tRoadEW = load_tex(w_road_ew_bin, 64, 64, 1);
    tWalk = load_tex(w_walk_bin, 64, 64, 1); tField = load_tex(w_field_bin, 64, 64, 1);
}
static void del_tex(int *t) { if (*t) { glDeleteTextures(1, t); *t = 0; } }
static void world_tex_free(int keep_district)
{
    for (int d = 0; d < 11; d++) if (d != keep_district) for (int i = 0; i < 10; i++) del_tex(&btex[d][i]);
    if (keep_district < 0) { del_tex(&tGrass); del_tex(&tRoad); del_tex(&tRoadEW); del_tex(&tWalk); del_tex(&tField); }
}

static void build_district(void)
{
    world_tex_free(cur);
    world_tex_load();
    rec_pool(wpool);
    for (gq = 0; gq < 4; gq++) {
        gox = QC[gq][0]; goz = QC[gq][1];
        rec_begin();
        poly(31, 0);
        int g = dd->ground;
        static const float CUT0[11][4] = { { -40, -7, 40, -4 }, { -40, 4, 40, 7 }, { -7, -40, -4, -7 }, { 4, -40, 7, -7 }, { -7, 7, -4, 40 }, { 4, 7, 7, 40 },
                                           { -24, 7, -7, 12 }, { 22, 7, 38, 12 }, { -40, -4, 40, 4 }, { -4, -40, 4, -4 }, { -4, 4, 4, 40 } };
        static const float CUT1[4][4] = { { -40, -12, 40, -9 }, { -40, 14, 40, 22 }, { -40, -9, 40, 10 }, { -1, 10.4f, 5, 13.6f } };
        static const float CUT2[6][4] = { { -38, 4, -10, 36 }, { 10, 12, 24, 36 }, { -3, -12, 3, 40 }, { 26, 16, 39, 38 }, { -8, 12, -4, 16 }, { -40, -40, -39.99f, -39.99f } };
        static const float CUT3[1][4] = { { -3.5f, -40, 3.5f, 40 } };
        static const float CUTV[1][4] = { { -4.2f, -40, 4.2f, 40 } };      /* second place: the road runs north-south */
        static const float CUTH[1][4] = { { -40, -4.2f, 40, 4.2f } };      /* second place: the road runs east-west */
        BIND(tGrass); BEGIN(GL_QUADS); C(230, 240, 220);
        if (g == 0) grass_cut(CUT0, 11, 8); else if (g == 1) grass_cut(CUT1, 4, 8); else if (g == 2) grass_cut(CUT2, 5, 8);
        else if (g == 3) grass_cut(CUT3, 1, 8); else if (g == 4) grass_cut(ROAD[cur].axis ? CUTH : CUTV, 1, 8);
        else { static const float CUT5[1][4] = { { -7, -40, 7, 40 } }; grass_cut(CUT5, 1, 8); }
        END();
        if (g == 0) {
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255);
            gquad(-40, -7, 40, -4, 0, 12); gquad(-40, 4, 40, 7, 0, 12); gquad(-7, -40, -4, -7, 0, 12); gquad(4, -40, 7, -7, 0, 12);
            gquad(-7, 7, -4, 40, 0, 12); gquad(4, 7, 7, 40, 0, 12); gquad(-24, 7, -7, 12, 0, 12); gquad(22, 7, 38, 12, 0, 12); END();
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, -4, 40, 4, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); gquad(-4, -40, 4, -4, 0, 8); gquad(-4, 4, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -3; i <= 3; i++) { if (i == 0) continue; gtree(i * 9.0f + 2, -8.5f, 1.0f); }
            for (int i = -2; i <= 2; i++) { gbox(i * 12.0f - 0.08f, 0, -4.6f, i * 12.0f + 0.08f, 5.0f, -4.4f, 80, 80, 90); gbox(i * 12.0f - 0.3f, 5.0f, -4.8f, i * 12.0f + 0.3f, 5.2f, -4.0f, 255, 240, 200); }
            gbox(-27, 0, -10.5f, -22.5f, 2.6f, -8.8f, 200, 200, 210); gbox(-27, 0, -10.4f, -26.0f, 2.0f, -8.9f, 150, 20, 30);      // ring truck
            gbox(8.0f, 0, 11.0f, 10.0f, 0.5f, 13.0f, 150, 120, 84);                                                                // Joe's mini ramp
            gbox(35, 0, -7.6f, 37, 2.4f, -7.4f, 60, 110, 200); gbox(34.8f, 2.4f, -7.8f, 37.2f, 2.5f, -6.4f, 60, 110, 200);              // bus shelter
            gbox(-38, 0, -8.8f, -34.4f, 1.3f, -7.2f, 170, 40, 40); gbox(-37.2f, 1.3f, -8.7f, -35.8f, 2.0f, -7.3f, 150, 30, 30);          // Steve's truck
            gbox(-2.7f, 0, 30.4f, -2.3f, 2.4f, 30.8f, 130, 96, 58); gbox(2.3f, 0, 30.4f, 2.7f, 2.4f, 30.8f, 130, 96, 58);             // the south gate
            gbox(-2.8f, 2.2f, 30.4f, 2.8f, 2.5f, 30.8f, 150, 112, 66);
            gbox(-2.8f, 0.6f, 30.5f, 2.8f, 0.8f, 30.7f, 150, 112, 66);
        } else if (g == 1) {
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255); gquad(-40, -12, 40, -9, 0, 12); END();
            BIND(tRoadEW); BEGIN(GL_QUADS); gquad(-40, 14, 40, 22, 0, 8); END();
            BIND(0);
            gbox(-40, 0, -9, -20.01f, 0.02f, 10, 50, 50, 56); gbox(-19.99f, 0, -9, -0.01f, 0.02f, 10, 50, 50, 56);
            gbox(0.01f, 0, -9, 19.99f, 0.02f, 10, 50, 50, 56); gbox(20.01f, 0, -9, 40, 0.02f, 10, 50, 50, 56);                      // the lot
            for (int i = 0; i < 14; i++) { float x = -36 + i * 5.4f; gbox(x, 0.02f, -7, x + 0.15f, 0.09f, -2, 230, 230, 230); gbox(x, 0.02f, 2, x + 0.15f, 0.09f, 7, 230, 230, 230); }
            gbox(-1, 0, 10.4f, 5, 0.04f, 13.6f, 70, 70, 78); gbox(1.6f, 0.04f, 11.6f, 2.4f, 0.12f, 12.4f, 230, 60, 60);              // drive-thru lane and bell strip
            gbox(-3, 0, 10.2f, -2.8f, 2.6f, 10.4f, 90, 90, 100); gbox(-4.2f, 2.0f, 10.1f, -1.6f, 2.8f, 10.5f, 30, 80, 170);         // DONATIONS sign
            gbox(-37, 0, 7.4f, -35, 2.4f, 7.6f, 60, 110, 200); gbox(-37.2f, 2.4f, 7.2f, -34.8f, 2.5f, 8.6f, 60, 110, 200);          // bus shelter
            for (int i = 0; i < 4; i++) { float x = -30 + i * 20.0f; gbox(x - 0.1f, 0, 0, x + 0.1f, 6, 0.2f, 90, 90, 100); gbox(x - 0.8f, 6, -0.2f, x + 0.8f, 6.2f, 0.4f, 255, 240, 200); }
            gbox(9, 0, 6, 10.8f, 1.4f, 9.6f, 60, 140, 80); gbox(-22, 0, -3, -20.4f, 1.0f, -1.8f, 200, 200, 210);                    // cart return, stray cart
        } else if (g == 2) {
            BIND(tField); BEGIN(GL_QUADS); C(255, 255, 255); gquad(-38, 4, -10, 36, 0, 8); gquad(10, 12, 24, 36, 0, 8); END();
            BIND(tRoad); BEGIN(GL_QUADS); C(214, 180, 130); gquad(-3, -12, 3, 40, 0, 8); END();
            BIND(0);
            gbox(26, 0, 16, 39, 0.03f, 38, 60, 120, 200);                                                                           // the lake
            gbox(30 - 0.25f, 0, 2, 30 + 0.25f, 7, 2.5f, 150, 150, 160);                                                             // windmill tower
            gbox(27.2f, 6.6f, 2.6f, 32.8f, 7.0f, 2.7f, 240, 240, 240); gbox(29.8f, 4.2f, 2.6f, 30.2f, 9.8f, 2.7f, 240, 240, 240);
            gbox(4, 0, -16, 8, 0.9f, -13.4f, 150, 110, 70); gbox(4.2f, 0.9f, -15.8f, 7.8f, 1.0f, -13.6f, 230, 210, 150);            // guinea pig hutch
            gbox(4.8f, 1.0f, -15, 5.2f, 1.2f, -14.6f, 250, 250, 250); gbox(6.2f, 1.0f, -14.8f, 6.6f, 1.2f, -14.4f, 200, 140, 80);
            for (int i = 0; i < 9; i++) gbox(-10 + i * 2.5f, 0, 1.6f, -9.9f + i * 2.5f, 1.0f, 1.7f, 120, 90, 56);
            gbox(-10, 0.6f, 1.62f, 10, 0.7f, 1.68f, 120, 90, 56);
            gtree(-34, -8, 1.3f); gtree(34, -8, 1.2f); gtree(-36, -34, 1.4f); gtree(36, -32, 1.1f); gtree(20, 6, 1.0f);
            gbox(-2, 0, 30, 2, 1.3f, 31.8f, 170, 40, 40); gbox(-1.2f, 1.3f, 30.2f, 0.4f, 2.0f, 31.6f, 150, 30, 30);                 // the truck
            gbox(-8, 0, 12, -4, 0.03f, 16, 150, 110, 64);                                                                           // the brawling spot
        } else if (g == 3) {
            /* ---- The South Farm: the lane, the garden, the hen yard and the trailer skirt ---- */
            BIND(tRoad); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-3, -40, 3, 40, 0, 8); END();
            BIND(0);
            gbox(-2.7f, 0, -32.4f, -2.3f, 2.4f, -32.0f, 130, 96, 58); gbox(2.3f, 0, -32.4f, 2.7f, 2.4f, -32.0f, 130, 96, 58);
            gbox(-2.8f, 2.2f, -32.4f, 2.8f, 2.5f, -32.0f, 150, 112, 66);
            for (int i = 0; i < 7; i++) gbox(-1.9f + i * 0.62f, 0.35f, -32.3f, -1.7f + i * 0.62f, 2.2f, -32.1f, 160, 120, 70);        // gate bars
            gbox(-14.2f, 0, 17.4f, -3.2f, 0.5f, 19.6f, 150, 110, 64);                                                                 // garden beds
            gbox(-11.4f, 0, 17.4f, -10.2f, 0.5f, 19.6f, 150, 110, 64);
            gbox(-7.4f, 0, 17.4f, -6.2f, 0.5f, 19.6f, 150, 110, 64);
            for (int b = 0; b < 3; b++) for (int i = 0; i < 5; i++) {
                float x = -14.0f + b * 4.0f + (i % 3) * 0.9f, z = 17.7f + (i / 3) * 0.9f;
                gbox(x, 0.45f, z, x + 0.28f, 0.62f, z + 0.28f, 60, 150, 62);                                                         // tomato and pepper plants
            }
            gbox(-1.6f, 0, 15.6f, 1.6f, 0.5f, 16.4f, 120, 92, 60); gbox(-1.0f, 0.5f, 15.8f, -0.6f, 0.7f, 16.2f, 240, 220, 60);       // the sunflower
            gbox(-0.4f, 0.5f, 15.8f, 0.4f, 0.75f, 16.2f, 250, 200, 40);
            for (int i = 0; i <= 8; i++) {                                                                                             // white hen fence
                float z = 1.5f + i * 2.0f;
                gbox(5.6f, 0, z - 0.06f, 5.72f, 1.1f, z + 0.06f, 236, 236, 230); gbox(21.2f, 0, z - 0.06f, 21.32f, 1.1f, z + 0.06f, 236, 236, 230);
                if (i < 8) { gbox(5.6f, 0.75f, z, 5.72f, 0.87f, z + 2, 240, 240, 234); gbox(21.2f, 0.75f, z, 21.32f, 0.87f, z + 2, 240, 240, 234); }
            }
            for (int i = 0; i <= 8; i++) gbox(5.6f + i * 2.0f, 0.75f, 1.5f, 7.6f + i * 2.0f, 0.87f, 1.62f, 240, 240, 234);
            gbox(5.6f, 0.75f, 17.0f, 21.3f, 0.87f, 17.12f, 236, 236, 230);
            for (int i = 0; i < 7; i++) {                                                                                              // the hens
                float x = 8.0f + (i * 37) % 11, z = 4.0f + (i * 53) % 11;
                gbox(x, 0.02f, z, x + 0.34f, 0.4f, z + 0.5f, 248, 248, 244);
                gbox(x + 0.28f, 0.34f, z + 0.34f, x + 0.42f, 0.5f, z + 0.48f, 250, 250, 246);
                gbox(x + 0.30f, 0.5f, z + 0.36f, x + 0.40f, 0.56f, z + 0.46f, 214, 46, 40);
                gbox(x + 0.42f, 0.38f, z + 0.38f, x + 0.5f, 0.44f, z + 0.44f, 240, 190, 60);
            }
            gbox(-14.0f, 0, -11.8f, -3.0f, 0.18f, -11.4f, 240, 240, 236);                                                               // trailer step
            gbox(-2.2f, 0, -22.2f, -1.9f, 1.0f, -21.9f, 96, 70, 50); gbox(-15.1f, 0, -22.2f, -14.8f, 1.0f, -21.9f, 96, 70, 50);
            gbox(9.6f, 0, -14.6f, 20.4f, 0.2f, -14.2f, 150, 110, 64);                                                                  // coop ramp
            gbox(23, 0, 4, 24, 1.2f, 5, 120, 92, 60); gbox(23.05f, 0.5f, 4.05f, 23.95f, 1.1f, 4.95f, 60, 70, 140);                    // feed bin
            gtree(-32, -14, 1.2f); gtree(32, -16, 1.3f); gtree(-33, 24, 1.1f); gtree(30, 30, 1.2f);
        } else if (g == 4) {
            /* ---- a back road out of the town: the same road surface, grass, trees and this place's own props ---- */
            if (ROAD[cur].axis) {
                BIND(tRoadEW); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-40, -4, 40, 4, 0, 8); END();
                BIND(0);
                for (int i = -6; i <= 6; i++) { gbox(i * 5.4f - 0.08f, 0.02f, -5.0f, i * 5.4f + 0.08f, 0.5f, -4.85f, 120, 96, 62); }
                for (int i = 0; i < 5; i++) { gtree(-30 + i * 15.0f, -14 - (i % 2) * 6, 1.1f); gtree(-24 + i * 13.0f, 16 + (i % 3) * 5, 1.0f); }
            } else {
                BIND(tRoad); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-4, -40, 4, 40, 0, 8); END();
                BIND(0);
                for (int i = -6; i <= 6; i++) { gbox(-5.0f, 0.02f, i * 5.4f - 0.08f, -4.85f, 0.5f, i * 5.4f + 0.08f, 120, 96, 62); }
                for (int i = 0; i < 5; i++) { gtree(-14 - (i % 2) * 6, -30 + i * 15.0f, 1.1f); gtree(16 + (i % 3) * 5, -24 + i * 13.0f, 1.0f); }
            }
            if (cur == 4) {                                                        // ROUTE 9: diner sign, pumps, a big rig
                gbox(-8.0f, 0, 6.0f, -7.6f, 5.0f, 6.4f, 96, 96, 104); gbox(-9.4f, 4.6f, 6.1f, -6.2f, 6.2f, 6.3f, 250, 210, 70);
                gbox(8.0f, 0, 4.0f, 10.4f, 0.18f, 9.0f, 200, 200, 206); gbox(8.4f, 0.18f, 4.6f, 9.0f, 1.9f, 5.2f, 210, 60, 50);
                gbox(9.4f, 0.18f, 4.6f, 10.0f, 1.9f, 5.2f, 210, 60, 50); gbox(8.4f, 1.9f, 4.6f, 10.0f, 2.1f, 5.2f, 230, 230, 220);
                gbox(14.0f, 0, 20.0f, 18.4f, 3.2f, 23.0f, 160, 40, 36); gbox(18.4f, 0, 20.2f, 30.0f, 3.4f, 22.8f, 220, 214, 198);
                gbox(17.9f, 0.6f, 20.6f, 18.5f, 2.6f, 22.4f, 90, 140, 170);
            } else if (cur == 5) {                                                 // STORAGE: a row of unit doors and a fence
                for (int i = 0; i < 6; i++) { float x = -34 + i * 3.6f; gbox(x, 0, -12.0f, x + 3.2f, 3.0f, -11.6f, 178, 178, 182); gbox(x + 0.2f, 0, -11.6f, x + 3.0f, 2.6f, -11.4f, 120, 124, 130); }
                for (int i = 0; i < 12; i++) { float z = -34 + i * 6.0f; gbox(-38.0f, 0, z, -37.7f, 1.6f, z + 0.3f, 150, 150, 156); }
                gbox(-37.9f, 1.3f, -34.0f, -37.6f, 1.5f, 32.0f, 160, 160, 166); gbox(6.0f, 0, 8.0f, 9.0f, 1.6f, 11.0f, 150, 120, 60);
                gbox(6.4f, 1.6f, 8.4f, 8.6f, 2.8f, 10.6f, 90, 120, 90);
            } else if (cur == 6) {                                                 // CREEK BRIDGE: a covered bridge over the water
                gbox(-6.0f, 0, -12.0f, 6.0f, 3.4f, -4.0f, 130, 96, 58);            // the bridge deck and shed sides
                gbox(-6.2f, 3.4f, -12.0f, 6.2f, 3.8f, -4.0f, 96, 66, 44);          // roof
                gbox(-3.6f, 0, -11.6f, 3.6f, 0.02f, -4.4f, 60, 110, 150);          // the creek under it
                gbox(-6.2f, 0, -4.2f, -5.8f, 1.6f, -3.8f, 150, 150, 156); gbox(5.8f, 0, -4.2f, 6.2f, 1.6f, -3.8f, 150, 150, 156);
                gbox(-30.0f, 0, 14.0f, -29.6f, 3.2f, 14.4f, 96, 70, 50); gbox(-30.4f, 3.0f, 13.6f, -29.2f, 4.0f, 14.8f, 210, 60, 50);
            } else if (cur == 9 || cur == 10) {                                     // THE BLOCKS and WEST END: a quiet street of houses
                for (int i = -4; i <= 4; i++) { float x = i * 8.0f; gbox(x - 0.09f, 0, -5.2f, x + 0.09f, 3.2f, -5.0f, 90, 90, 100);
                    gbox(x - 0.5f, 3.2f, -5.4f, x + 0.5f, 3.35f, -4.8f, 250, 240, 200);
                    gbox(x - 0.09f, 0, 5.2f, x + 0.09f, 3.2f, 5.4f, 90, 90, 100); gbox(x - 0.5f, 3.2f, 4.8f, x + 0.5f, 3.35f, 5.4f, 250, 240, 200); }
                gbox(-3.0f, 0, -5.6f, -2.4f, 0.7f, -5.0f, 200, 60, 50);                    // hydrant
                gbox(6.0f, 0, 6.4f, 9.0f, 1.9f, 8.6f, 60, 90, 160); gbox(6.3f, 1.2f, 6.6f, 8.7f, 1.7f, 8.4f, 120, 170, 200);   // a parked car
                for (int i = 0; i < 4; i++) { gbox(-28 + i * 18.0f, 0, 7.6f, -27.7f, 1.4f, 7.9f, 150, 150, 156); }
            } else {                                                               // FAR FIELD: hay, a silo, a water trough
                for (int i = 0; i < 7; i++) gbox(-26.0f + i * 7.0f, 0, 14.0f, -24.0f + i * 7.0f, 1.3f, 16.0f, 200, 176, 96);
                gbox(24.0f, 0, -6.0f, 30.0f, 7.0f, 0.0f, 190, 190, 196); gbox(23.8f, 7.0f, -6.2f, 30.2f, 7.6f, 0.2f, 150, 150, 156);
                gbox(-12.0f, 0, 6.0f, -8.0f, 0.7f, 8.0f, 120, 120, 126); gbox(-11.6f, 0.2f, 6.4f, -8.4f, 0.6f, 7.6f, 60, 110, 150);
                gbox(-24.0f, 0, -6.0f, -23.6f, 4.6f, -5.6f, 96, 70, 50);
            }
        } else {
            /* ---- PONYVILLE: a paved main street between two sidewalks, lamps, a neon marquee, a bus shelter ---- */
            BIND(tWalk); BEGIN(GL_QUADS); C(255, 255, 255); gquad(-7, -40, -4, 40, 0, 12); gquad(4, -40, 7, 40, 0, 12); END();
            BIND(tRoad); BEGIN(GL_QUADS); C(214, 184, 136); gquad(-4, -40, 4, 40, 0, 8); END();
            BIND(0);
            for (int i = -4; i <= 4; i++) {
                float z = i * 8.0f;
                gbox(-4.5f, 0, z - 0.1f, -4.2f, 3.4f, z + 0.1f, 90, 90, 100); gbox(-4.8f, 3.4f, z - 0.3f, -3.9f, 3.55f, z + 0.3f, 250, 240, 200);
                gbox(4.2f, 0, z - 0.1f, 4.5f, 3.4f, z + 0.1f, 90, 90, 100); gbox(3.9f, 3.4f, z - 0.3f, 4.8f, 3.55f, z + 0.3f, 250, 240, 200);
            }
            gbox(-30.5f, 5.6f, -3.2f, -23.5f, 7.4f, -3.0f, 210, 40, 90);      // the Palomino's marquee
            gbox(-29.0f, 5.9f, -3.1f, -25.0f, 7.1f, -2.9f, 250, 220, 120);
            gbox(-27.0f, 0, -1.4f, -26.7f, 2.6f, -1.1f, 150, 30, 40);            // the stage door
            gbox(-2.4f, 0, 28.0f, -1.6f, 2.6f, 28.4f, 60, 110, 200); gbox(-2.6f, 2.6f, 27.8f, -1.4f, 2.8f, 29.0f, 60, 110, 200);   // bus shelter
            gbox(-11.0f, 0, 1.0f, -10.6f, 1.3f, 1.4f, 120, 120, 126);            // a bin outside the belt shop
            for (int i = 0; i < 4; i++) gbox(-34.0f + i * 4.0f, 0, 26.0f, -33.0f + i * 4.0f, 1.6f, 26.2f, 70, 70, 78);
        }
        dl_ground[gq] = rec_end();
    }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        if (!btex[cur][i]) btex[cur][i] = load_pal16(btex_for(b), 128, 64);
        rec_begin();
        poly(31, 0);
        BIND(0);
        float w = (b->x1 - b->x0) / 2, d = (b->z1 - b->z0) / 2, h = b->h;
        box(-w, 0, -d, w, h, d, b->r, b->g, b->b);
        box(-w - 0.2f, h, -d - 0.2f, w + 0.2f, h + 0.3f, d + 0.2f, b->r * 3 / 5, b->g * 3 / 5, b->b * 3 / 5);
        float fz = b->face == 0 ? d + 0.03f : -d - 0.03f, fw = w > 9 ? 9 : w, fh = h > 6 ? 6 : h;                 // storefront texture centred on the door
        BIND(btex[cur][i]); BEGIN(GL_QUADS); C(255, 255, 255);
        if (b->face == 0) { T(0, 64); V(-fw, 0, fz); T(128, 64); V(fw, 0, fz); T(128, 0); V(fw, fh, fz); T(0, 0); V(-fw, fh, fz); }
        else { T(0, 64); V(fw, 0, fz); T(128, 64); V(-fw, 0, fz); T(128, 0); V(-fw, fh, fz); T(0, 0); V(fw, fh, fz); }
        END(); BIND(0);
        float mz = b->face == 0 ? d : -d - 1.2f;
        box(-1.1f, 0.01f, mz, 1.1f, 0.04f, mz + 1.2f, 240, 220, 80);                                              // yellow doormat marks the way in
        dl_bldg[i] = rec_end();
    }
    rec_pool(NULL);
    nn = dd->nn;
    for (int i = 0; i < nn; i++) {
        const NpcDef *d = &dd->n[i];
        N[i] = (Npc){ .lk = d->cast < 100 ? cast_look(d->cast) : town_look(d->cast - 100), .x = d->x, .z = d->z, .hx = d->x, .hz = d->z, .yaw = 180, .timer = 60 + i * 37, .d = d };
    }
    glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31);
    bgm_start(dd->bgm);
}

static void door_pos(const Bldg *b, float *x, float *z) { *x = (b->x0 + b->x1) / 2; *z = b->face == 0 ? b->z1 + 0.9f : b->z0 - 0.9f; }

// ---------------------------------------------------------------- phone (bottom screen)
static u16 *sub;
static u16 mapbuf[256 * 192];
static int talk_npc = -1, talk_line, talk_chars, talk_warm, prompt_door = -1, prompt_exit = -1;
static int talk_stage, talk_sel, talk_ans;      /* 0 the greeting, 1 the answers, 2 their answer back */
static char talk_buf[120];                      /* the reply that depends on what you just said */
static int who_player;                          /* the wrestler picked for the town (SQUID and AUSTIN can date) */
/* the friendships and the one romance; both go into the save file */
signed char friend_pts[32];
signed char love_pts[4];
int drinks;                        // beers drunk, one wears off every game hour
int ring_grade_sum, ring_matches;  // the critic's scores, for the work rate
int start_bonus_paid;              // a starting cash bonus is paid once per character
int drunk_level(void) { return drinks > 8 ? 2 : drinks >= 2 ? 1 : 0; }
int drink_power(void) { return drinks >= 2 ? 5 : 4; }   // damage is multiplied by this and divided by four
/* How hard the town thinks you work: the shifts you have done and the grades you have earned in the ring,
 * 0..10. Shops and people read it, so a wrestler who works gets a different town from one who does not. */
int work_rate(void)
{
    int s = shifts_done > 10 ? 10 : shifts_done;
    int g = ring_matches ? ring_grade_sum / ring_matches : 0;
    int r = (s + g / 20 + 1) / 2;
    if (r < 0) r = 0;
    if (r > 10) r = 10;
    return r;
}
int train_pts;                    // hours on the gym weights, 0..10; the ring reads it as extra damage
static int train_day = -1;        // one session a day
/* An hour on the weights at the LAKEWOOD GYM. Each point lands as extra damage in the ring, so a wrestler who
 * trains wins more of the close ones. One session a day, and it is saved. */
const char *gym_train(void)
{
    static char msg[92];
    if (train_pts >= 10) return "TEN. THE GYM HAS NOTHING LEFT TO GIVE YOU.";
    if (train_day == day_no) return "YOU TRAINED TODAY. THE MUSCLES NEED A DAY.";
    train_day = day_no; train_pts++;
    life_advance(60);
    sprintf(msg, "AN HOUR ON THE WEIGHTS. POWER %d/10: YOUR BLOWS LAND HARDER IN THE RING.", train_pts);
    game_save();
    return msg;
}
signed char lover, lover_gift;
static const char *const LOVER_NAME[4] = { "", "JANICE", "HEMAVATI", "MARIAH" };

/* ---- the life sim: the clock, a job, an apartment you rent, the things you put in it, who you are seeing and
 * the three ICW belts. world.c owns the state, caw.c puts it in the save, rooms.c reads it and match.c keeps the
 * belts up to date. */
int clock_min = 9 * 60, day_no = 1, life_rent_day = 0;
int job = JOB_NONE;
u8 apartment;
u16 owned;
u8 food_days;                    // days the Walton Market food basket lasts
signed char dating = -1, movein = -1;
u8 club_like[CLUB_N], club_tips[CLUB_N], club_num;
signed char deco_dx[SHOP_COUNT], deco_dz[SHOP_COUNT];   // where the flat's furniture has been moved to
signed char belt_holder[BELT_COUNT] = { C_VIPER, C_MICHELLE, C_DANNY };
u8 player_belts;
const char *const BELT_NAME[BELT_COUNT] = { "ICW WORLD TITLE", "ICW WOMEN'S TITLE", "ICW EXTREME TITLE" };
/* The entrance taglines: one line per wrestler, taken from that character's own story, look and job in the files
 * (the farm, the firing, the mask, the club, the food truck and so on), so every walk to the ring is his own. */
const char *ent_line(int id)
{
    switch (id) {
    case C_STEVE: return "THE FARM BOY";
    case C_AUSTIN: return "THE FIRED MAN";
    case C_VIPER: return "THE SERPENT";
    case C_JOE: return "THE SKATER KID";
    case C_MICHELLE: return "THE FIRST LADY";
    case C_DANNY: return "THE BIG FELLA";
    case C_REBECCA: return "THE FARM'S OWN";
    case C_CLIFF: return "THE BOOKER";
    case C_SQUID: return "THE LUCHADOR";
    case C_VANE: return "THE MAD DOCTOR";
    case C_THIEF: return "THE THIEF";
    case C_MONTE: return "THE CHAMPION";
    case C_HEATHER: return "THE WILDCARD";
    case C_DEX: return "THE QUIET MAN";
    case C_SLOT1: return "THE CHEF";          /* BMAC: nine years in an arena kitchen */
    case C_SLOT2: return "THE COACH";          /* the sports man who is always half drunk */
    case C_SLOT3: return "MISS CAMERA";        /* DAISY wants the lens on her */
    case C_SLOT4: return "THE CHICAGO MAN";    /* NICK: phones by day, fights by night */
    case C_SLOT5: return "LA PARTY";           /* CARMEN: comedy and music out of LA */
    case C_SLOT6: return "THE PIZZA GIRL";     /* MISTY, from Papa G's */
    case C_SLOT7: return "THE PROFESSOR";      /* VICTOR: two degrees and one bad knee */
    case C_SLOT8: return "NEW IN TOWN";        /* YI, and everybody says it like a warning */
    case C_SLOT9: return "THE MASKED MAN";     /* MANY, the household name in the mask */
    case C_SLOT10: return "THE RICH GIRL";     /* TAMMI, who came with money */
    case C_SLOT11: return "THE LEGEND'S SON";  /* CORY, his father's crowd */
    case C_SLOT12: return "THE DANCER";        /* SALLY, one number a night at the club */
    case C_CAW: return "THE NEW BLOOD";
    }
    return "THE CHALLENGER";
}
int ent_belt_of(int id)
{
    for (int b = 0; b < BELT_COUNT; b++) if (belt_holder[b] == id) return b;
    return -1;
}
#define RENT_WEEK 50
#define POWER_WEEK 20
#define RENT_DEPOSIT 300
/* ---- messages on the phone: one line at a time, so the town can tell you what changed ---- */
static char life_note[48];
static int life_note_t;
void life_say(const char *s) { strncpy(life_note, s, 47); life_note[47] = 0; life_note_t = 360; }

static int show_wins, show_msg_t;   // this session's wins toward the World Title, and the message timer
void life_new_game(void)
{
    clock_min = 9 * 60; day_no = 1; life_rent_day = 0; job = JOB_NONE;
    apartment = 0; owned = 0; dating = -1; movein = -1;
    belt_holder[BELT_WORLD] = C_VIPER; belt_holder[BELT_WOMENS] = C_MICHELLE; belt_holder[BELT_EXTREME] = C_DANNY;
    player_belts = 0;
    drinks = 0; wage_owed = 0; job_pay_day = -1; shifts_done = 0;
    ring_grade_sum = ring_matches = 0; start_bonus_paid = 0;
    memset(friend_pts, 0, sizeof friend_pts);      // a new game starts with no friends and no partner
    memset(love_pts, 0, sizeof love_pts);
    lover = 0; lover_gift = 0;
    memset(club_like, 0, sizeof club_like); memset(club_tips, 0, sizeof club_tips); club_num = 0;
    memset(deco_dx, 0, sizeof deco_dx); memset(deco_dz, 0, sizeof deco_dz);
    show_wins = 0; show_msg_t = 0;
    food_days = 0; life_note_t = 0;
    job_shift_day = -1;                            // a shift is once a day, and a new game has not worked yet
}
const char *clock_str(void)
{
    static const char *DOW[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    static char b[12];
    int d = (day_no - 1) % 7; if (d < 0) d += 7;
    sprintf(b, "%s %02d:%02d", DOW[d], clock_min / 60, clock_min % 60);
    return b;
}
void life_advance(int minutes)
{
    if (minutes <= 0) return;
    clock_min += minutes;
    while (clock_min >= 1440) {
        clock_min -= 1440; day_no++;
        lover_gift = 0;                                            /* a new day: the present can be given again */
        if (drinks) drinks--;                                      /* one drink wears off each hour */
        if (food_days && --food_days == 0) { owned &= (u16)~BIT(SHOP_FOOD); life_say("THE FOOD BASKET IS EMPTY."); }
        /* Payday: the shifts worked since the last one pay out in a lump. Goodwill and the Chinese buffet
         * pay every two weeks, the rest every week. */
        if (job >= 0 && job_pay_day > 0 && day_no >= job_pay_day) {
            if (wage_owed > 0) { money += wage_owed; life_say("PAYDAY. THE WAGES ARE IN."); }
            wage_owed = 0;
            job_pay_day = day_no + JOB_PERIOD[job];
        }
        if (apartment && day_no > life_rent_day) {                 /* rent and power are due every seven days */
            int bill = RENT_WEEK + POWER_WEEK;
            if (money >= bill) { money -= bill; life_rent_day = day_no + 6; life_say("RENT AND POWER PAID."); }
            else { apartment = 0; movein = -1; life_say("YOU ARE BEHIND ON THE RENT."); }
        } else if (apartment && day_no + 1 >= life_rent_day) life_say("RENT IS DUE TOMORROW.");
        else life_say("A NEW DAY.");
    }
}
/* ---- the show: doors at seven, a booked card, and a purse that doubles on the night ---- */
static int show_night(void) { int h = clock_min / 60; return h >= 19 && h < 23; }
static int card_opponent(void)
{
    static const int CARD[8] = { C_SLOT1, C_SLOT2, C_SLOT3, C_SLOT4, C_SLOT5, C_SLOT6, C_SLOT7, C_SLOT8 };
    return CARD[(day_no * 3 + 1) % 8];
}
/* The show night: what the last match paid, and the World Title once three shows are won. The purse and the
 * title both go into the save with the rest of the money. */
static char show_msg[40], show_sub[40] = "THE CARD IS OPEN TONIGHT";
/* the pickup: one car, parked in the place you are in. Declared here because the phone draws its prompt. */
typedef struct { float x, z, a, speed; } Car;
static Car car;
static int in_car, near_car, road_moved;
#define MX(x) (128 + (int)((x) * 2.6f))
#define MY(z) (96 + (int)((z) * 1.6f))

static void phone_static(void)
{
    u16 *fb = mapbuf;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2, 3, 6));
    fill_rect(fb, 0, 0, 256, 20, RGB15(4, 5, 10)); fill_rect(fb, 0, 20, 256, 21, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 6, 4, dd->name, RGB15(26, 27, 31));
    fill_rect(fb, 4, 24, 252, 166, dd->ground == 2 ? RGB15(9, 13, 6) : RGB15(6, 12, 6));
    if (dd->ground == 0) { fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(8, 8, 10)); fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(8, 8, 10)); }
    if (dd->ground == 1) { fill_rect(fb, 4, MY(-9), 252, MY(10), RGB15(6, 6, 8)); fill_rect(fb, 4, MY(14), 252, MY(22), RGB15(9, 9, 11)); }
    if (dd->ground == 2) { fill_rect(fb, MX(-3), MY(-12), MX(3), 166, RGB15(18, 14, 9)); fill_rect(fb, MX(26), MY(16), 252, 160, RGB15(6, 12, 22)); }
    if (dd->ground == 3) { fill_rect(fb, MX(-3), 24, MX(3), 166, RGB15(18, 14, 9));                                                     // farm lane
                           fill_rect(fb, MX(-14), MY(17), MX(-3), MY(20), RGB15(24, 18, 8)); fill_rect(fb, MX(6), MY(2), MX(21), MY(17), RGB15(14, 22, 12)); }
    if (dd->ground == 4) {                                                                                                               // back road out of town
        if (ROAD[cur].axis) fill_rect(fb, 4, MY(-4), 252, MY(4), RGB15(18, 14, 9)); else fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(18, 14, 9));
        fill_rect(fb, MX(car.x) - 1, MY(car.z) - 1, MX(car.x) + 2, MY(car.z) + 2, RGB15(28, 8, 8));
    }
    if (dd->ground == 5) {                                                                                                               // Ponyville main street
        fill_rect(fb, MX(-4), 24, MX(4), 166, RGB15(18, 14, 9));
        fill_rect(fb, MX(-7), 24, MX(-4), 166, RGB15(22, 22, 26)); fill_rect(fb, MX(4), 24, MX(7), 166, RGB15(22, 22, 26));
    }
    for (int i = 0; i < dd->nb; i++) {
        const Bldg *b = &dd->b[i];
        int x0 = MX(b->x0), x1 = MX(b->x1), y0 = MY(b->z0), y1 = MY(b->z1);
        if (y0 < 24) y0 = 24;
        fill_rect(fb, x0, y0, x1 - 1, y1, CC_RGB(b->r * 2 / 3, b->g * 2 / 3, b->b * 2 / 3));
        float dx, dz; door_pos(b, &dx, &dz); fill_rect(fb, MX(dx) - 2, MY(dz) - 2, MX(dx) + 2, MY(dz) + 2, RGB15(31, 28, 8));
        const char *nm = bname_map(b); char sh[10];
        if (text_width(font_ui_bin, nm) > x1 - x0 - 2) { int k = (x1 - x0) / 7; if (k > 9) k = 9; strncpy(sh, nm, k); sh[k] = 0; nm = sh; }
        draw_text_c(fb, font_ui_bin, (x0 + x1) / 2, (y0 + y1) / 2 - 6, nm, RGB15(31, 31, 31));
    }
    for (int i = 0; i < dd->ne; i++) fill_rect(fb, MX(dd->e[i].x) - 2, MY(dd->e[i].z) - 2, MX(dd->e[i].x) + 3, MY(dd->e[i].z) + 3, dd->e[i].to == 255 ? RGB15(20, 20, 24) : RGB15(10, 28, 14));
    fill_rect(fb, 0, 170, 256, 192, RGB15(3, 3, 7)); fill_rect(fb, 0, 170, 256, 171, RGB15(29, 23, 7));
}

static void wrap_text(u16 *fb, int x, int y, int w, const char *s, int n, u16 col)
{
    char line[64]; int ll = 0, cx = 0; char word[40]; int wl = 0, shown = 0;
    for (int i = 0;; i++) {
        char ch = s[i];
        if (shown >= n) ch = 0;
        if (ch == ' ' || ch == 0) {
            word[wl] = 0;
            int ww = text_width(font_ui_bin, word) + 4;
            if (cx + ww > w && ll) { line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col); y += 13; ll = 0; cx = 0; }
            for (int k = 0; k < wl; k++) line[ll++] = word[k];
            line[ll++] = ' '; cx += ww; wl = 0;
            if (ch == 0) break;
        } else if (wl < 39) word[wl++] = ch;
        shown++;
    }
    line[ll] = 0; draw_text(fb, font_ui_bin, x, y, line, col);
}

/* ---- the choices in a conversation ---------------------------------------------------------------
 * A question with up to three answers, each with its own reply and a friendship step. The three women
 * of Ponyville add a fourth answer, ASK HER OUT, but only for SQUID or AUSTIN, only at friendship 2 or
 * more, and only while nobody else is already your partner. */
static int npc_pts(const NpcDef *d)
{
    if (d->love) return love_pts[d->love];
    return d->fs ? friend_pts[d->fs] : 0;
}
static void npc_pts_set(const NpcDef *d, int v)
{
    if (v < 0) v = 0;
    if (v > 9) v = 9;
    if (d->love) love_pts[d->love] = v;
    else if (d->fs && d->fs < 32) friend_pts[d->fs] = v;
}
/* ---- who you can court --------------------------------------------------------------------------
 * Every named person in the town can be a friend and, if they are the opposite sex and you are both free,
 * more than that. Steve and Rebecca are the one exception: they are together in every story and stay that
 * way. The choices below the three normal answers are the life sim ones: ask them out, ask them to move in,
 * end it, or ask a friend for a small favour. */
enum { EXT_NONE, EXT_DATE, EXT_MOVEIN, EXT_BREAKUP, EXT_FAVOUR, EXT_INTRO, EXT_WEEK, EXT_SWEET };

/* ---- how well somebody knows you --------------------------------------------------------------
 * The same person talks differently at each level: a stranger, an acquaintance, a friend, one of their
 * own, the person you are seeing and the person who lives with you. The greeting, the questions offered
 * and the small favours all follow the level, so a friendship that grows is a friendship you can hear. */
static char tier_buf[176];
static int npc_tier(const NpcDef *d)
{
    if (movein >= 0 && movein == (signed char)d->cast) return 5;
    if (dating >= 0 && dating == (signed char)d->cast) return 4;
    int p = npc_pts(d);
    return p >= 7 ? 3 : p >= 4 ? 2 : p >= 1 ? 1 : 0;
}
static const char *tier_greet(const NpcDef *d)
{
    int t = npc_tier(d), w = work_rate();
    switch (t) {
    case 5: snprintf(tier_buf, sizeof tier_buf, "%s has the coffee poured before you sit down. \"Rough day? Sit.\"", d->name); break;
    case 4: snprintf(tier_buf, sizeof tier_buf, "%s sees you and forgets the rest of the room.", d->name); break;
    case 3: snprintf(tier_buf, sizeof tier_buf, "%s grins. \"There you are.\" You are one of theirs now.", d->name); break;
    case 2: snprintf(tier_buf, sizeof tier_buf, "%s waves you over like it is the obvious thing to do.", d->name); break;
    case 1: snprintf(tier_buf, sizeof tier_buf, "%s nods. You have talked once or twice now.", d->name); break;
    default: snprintf(tier_buf, sizeof tier_buf, "%s looks up, then past you. They do not know you yet.", d->name); break;
    }
    if (t >= 3) {                                   /* the town has an opinion about your work rate */
        size_t n = strlen(tier_buf);
        if (w >= 7) snprintf(tier_buf + n, sizeof tier_buf - n, " Word is you never stop working.");
        else if (w <= 2) snprintf(tier_buf + n, sizeof tier_buf - n, " They say you have been taking it easy.");
    }
    return tier_buf;
}
/* the line a conversation is on: the level's greeting, then the person's own three lines, then the one
 * extra line they only say to a friend */
static const char *talk_line_text(const NpcDef *d)
{
    if (talk_line <= 0) return tier_greet(d);
    if (talk_line >= 4) return d->warm ? d->warm : tier_greet(d);
    return d->lines[talk_line];
}
static int locked_pair(int c) { return c == C_STEVE || c == C_REBECCA; }
static int npc_extra(const NpcDef *d, int k)
{
    /* The town's own people keep ids past the cast table. The three women of Ponyville (love 1..3) are the ones you
     * can court; the other townsfolk stay friends, so their ids are never stored as a partner. */
    if (locked_pair(d->cast) || (d->cast >= 100 && !d->love)) return EXT_NONE;
    if (dating == (signed char)d->cast) {
        int can_move = apartment && movein < 0;
        if (k == 0) return can_move ? EXT_MOVEIN : EXT_DATE;
        if (k == 1) return EXT_BREAKUP;
        if (k == 2) return can_move ? EXT_DATE : EXT_NONE;
        return EXT_NONE;
    }
    if (k == 0) {
        int her = d->love ? 1 : cast_fem(d->cast);     // the three lovers are women; their ids are past the cast table
        if (dating < 0 && her != cast_fem(who_player) && npc_pts(d) >= 2) return EXT_DATE;
        return npc_pts(d) >= 3 ? EXT_FAVOUR : EXT_NONE;
    }
    /* the level changes what you can say: a stranger gets an introduction, a close friend gets asked about
     * their week, and the person you are seeing gets one soft answer nobody else hears. */
    if (k == 3) return (npc_pts(d) == 0 && (d->fs || d->love)) ? EXT_INTRO : EXT_NONE;
    if (k == 4) return npc_pts(d) >= 5 ? EXT_WEEK : EXT_NONE;
    if (k == 5) return dating == (signed char)d->cast ? EXT_SWEET : EXT_NONE;
    return EXT_NONE;
}
/* the date: pick a place, pay for it, then three beats with the person's portrait */
static int date_place(void)
{
    static const char *const NAME[3] = { "THE DINER", "THE LAKE", "THE CLUB" };
    static const int COST[3] = { 10, 0, 20 };
    int sel = 0;
    while (1) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4, 2, 6 + y / 26));
        fill_rect(fb, 0, 0, 256, 26, RGB15(12, 4, 14)); fill_rect(fb, 0, 26, 256, 27, RGB15(29, 23, 7));
        draw_text(fb, font_big_bin, 8, 5, "WHERE TO?", RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 8, 32, clock_str(), RGB15(22, 24, 30));
        for (int i = 0; i < 3; i++) {
            int y = 64 + i * 30;
            if (i == sel) fill_rect(fb, 10, y - 4, 246, y + 20, RGB15(24, 18, 4));
            char row[40];
            if (COST[i]) sprintf(row, "%s  $%d", NAME[i], COST[i]); else sprintf(row, "%s  FREE", NAME[i]);
            draw_text(fb, font_big_bin, 16, y, row, money >= COST[i] ? RGB15(31, 31, 31) : RGB15(15, 10, 10));
        }
        draw_text(fb, font_ui_bin, 6, 175, "UP/DOWN: PICK   A: GO   B: NOT TONIGHT", RGB15(20, 21, 27));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank(); input_scan(); u32 k = keys_down();
            if (k & KEY_UP) { sel = (sel + 2) % 3; sfx(SFX_UI); break; }
            if (k & KEY_DOWN) { sel = (sel + 1) % 3; sfx(SFX_UI); break; }
            if (k & KEY_B) return -1;
            if (k & KEY_A) {
                if (money < COST[sel]) { sfx(SFX_BELL); break; }
                money -= COST[sel]; return sel;
            }
        }
    }
}
static int date_run(const NpcDef *d)
{
    static const char *const PLACE[3] = { "THE DINER", "THE LAKE", "THE CLUB" };
    static const char *const BEAT[3][3] = {
        { "The diner gives you the booth by the window. Two coffees, one pie, and an hour that goes too fast.",
          "She steals one of your fries and dares you to say something. You do not.",
          "The waitress knows her name and does not charge for the second coffee." },
        { "The lake is flat and grey and the wind takes the first thing you say. You say it again, louder.",
          "You walk the whole shore. She tells you about the town and does not check her phone once.",
          "The light goes down behind the windmill. Neither of you moves for a while." },
        { "The club is loud and she knows the doorman. He waves you both past the line.",
          "She dances and you hold the table. When she comes back she is out of breath and smiling.",
          "The night bus is late. You wait for it together and let it go past." },
    };
    int place = date_place();
    if (place < 0) return 0;
    int cid = d->cast;
    const u16 *pp = cid < 100 ? cast_portrait(cid) : town_portrait(cid - 100);
    int s = 0;
    while (s < 3) {
        u16 *fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4, 2, 6 + y / 26));
        fill_rect(fb, 0, 0, 256, 26, RGB15(12, 4, 14)); fill_rect(fb, 0, 26, 256, 27, RGB15(29, 23, 7));
        draw_text(fb, font_big_bin, 8, 5, "A NIGHT OUT", RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 8, 32, clock_str(), RGB15(22, 24, 30));
        { int pw = text_width(font_ui_bin, PLACE[place]); draw_text(fb, font_ui_bin, 250 - pw, 32, PLACE[place], RGB15(31, 26, 8)); }
        if (pp) for (int yy = 0; yy < 46; yy++) for (int xx = 0; xx < 46; xx++) fb[(60 + yy) * 256 + 12 + xx] = pp[yy * 46 + xx] | BIT(15);
        draw_text(fb, font_big_bin, 66, 46, d->name, RGB15(31, 20, 12));
        wrap_text(fb, 66, 64, 180, BEAT[place][s], 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: NEXT", RGB15(20, 21, 27));
        ui_flip(sub);
        while (1) {
            swiWaitForVBlank();
            input_scan();
            u32 k = keys_down();
            if (k & KEY_A) break;
            if (k & KEY_B) { s = 2; break; }
        }
        s++;
    }
    sfx(SFX_OK);
    return 1;
}
static int talk_nopt(const NpcDef *d)
{
    int n = 0;
    while (n < 3 && d->opt[n]) n++;
    for (int k = 0; k < 6; k++) if (npc_extra(d, k) != EXT_NONE) n++;
    return n;
}
/* The extra answers are numbered by the order they are offered, not by their key: the tier options are
 * sparse (a stranger has INTRO, a close friend has WEEK), so a missing key must not leave a blank row. */
static int extra_at(const NpcDef *d, int idx)
{
    for (int k = 0; k < 6; k++) {
        int e = npc_extra(d, k);
        if (e == EXT_NONE) continue;
        if (idx-- == 0) return e;
    }
    return EXT_NONE;
}
static const char *talk_opt_text(const NpcDef *d, int i)
{
    if (i < 3) return d->opt[i];
    switch (extra_at(d, i - 3)) {
    case EXT_DATE: return dating == (signed char)d->cast ? "TAKE THEM OUT AGAIN" : "ASK THEM OUT";
    case EXT_MOVEIN: return "ASK THEM TO MOVE IN";
    case EXT_BREAKUP: return "END IT";
    case EXT_FAVOUR: return "ASK A SMALL FAVOUR";
    case EXT_INTRO: return "WHO ARE YOU?";
    case EXT_WEEK: return "HOW IS YOUR WEEK GOING?";
    case EXT_SWEET: return "SAY SOMETHING SWEET";
    default: return "";
    }
}
static void talk_apply(const NpcDef *d, int i)
{
    talk_buf[0] = 0;
    if (i < 3) { npc_pts_set(d, npc_pts(d) + d->fr[i]); return; }
    switch (extra_at(d, i - 3)) {
    case EXT_DATE:
        if (!date_run(d)) { strcpy(talk_buf, "Not tonight, then."); break; }
        dating = d->cast;
        if (d->love) lover = d->love;
        npc_pts_set(d, npc_pts(d) + 2);
        life_say("A DATE IS ON THE BOOKS.");
        sprintf(talk_buf, "%s says yes. One date on the books.", d->name);
        break;
    case EXT_MOVEIN:
        movein = d->cast; npc_pts_set(d, npc_pts(d) + 1);
        sprintf(talk_buf, "%s brings a box up the stairs and puts it by your sofa. It is official.", d->name);
        break;
    case EXT_BREAKUP:
        if (dating == d->cast) dating = -1;
        if (movein == d->cast) movein = -1;
        npc_pts_set(d, npc_pts(d) - 2);
        sprintf(talk_buf, "%s says okay, and means it, and that is somehow worse.", d->name);
        break;
    case EXT_FAVOUR: {
        int pay = npc_pts(d) >= 6 ? 50 : 25;       // a close friend digs deeper
        money += pay;
        npc_pts_set(d, npc_pts(d) - 1);            // a favour costs a little of the friendship, so it is not free money
        sprintf(talk_buf, "%s digs out $%d and says do not make it weird.", d->name, pay);
        break; }
    case EXT_INTRO:
        npc_pts_set(d, npc_pts(d) + 1);
        sprintf(talk_buf, "%s tells you the short version: who they are, what they do, and one thing they would rather forget. It is a start.", d->name);
        break;
    case EXT_WEEK:
        npc_pts_set(d, npc_pts(d) + 1);
        if (work_rate() >= 7) sprintf(talk_buf, "%s says they have heard about your shifts and your matches, and that the town notices people who work.", d->name);
        else if (work_rate() <= 2) sprintf(talk_buf, "%s says nobody has seen much of you at work. They say it kindly. It still lands.", d->name);
        else sprintf(talk_buf, "%s says their week was long, and asks about yours, and listens to the answer.", d->name);
        break;
    case EXT_SWEET:
        npc_pts_set(d, npc_pts(d) + 1);
        sprintf(talk_buf, "You say something soft and true and a little stupid. %s holds it for a second before answering.", d->name);
        break;
    default: break;
    }
}
static const char *talk_reply_text(const NpcDef *d, int i) { return i < 3 ? (d->reply[i] ? d->reply[i] : "") : talk_buf; }
/* A saved partner id is either a wrestler or one of the three women of Ponyville, whose ids are past the cast table.
 * The cast table answers for the wrestlers; the three lovers get their names here. */
const char *person_name(int id)
{
    if (id == 105) return "JANICE";
    if (id == 106) return "HEMAVATI";
    if (id == 107) return "MARIAH";
    return cast_name(id);
}
/* ---- the club's dates ------------------------------------------------------------------------
 * A dancer's number buys one night out. The date is the town's own date scene, which asks where to go
 * and plays three beats with her picture, and it ends with her as your partner, so the next morning is
 * the one where you wake up beside somebody. */
int life_take_out(int cast)
{
    NpcDef t; memset(&t, 0, sizeof t);
    t.cast = (u8)cast; t.name = person_name(cast);
    if (!date_run(&t)) return 0;
    dating = (signed char)cast;
    life_say("A DATE IS ON THE BOOKS.");
    game_save();
    return 1;
}
/* Where the next morning happens: your own flat if you rent one, otherwise the partner's place. */
int life_partner_home(void)
{
    if (dating < 0) return -1;
    if (apartment || movein >= 0) return 16;                 /* your place, with the things you bought */
    if (dating == 105) return 15;                            /* Janice's front room */
    return 20;                                               /* a house on the street */
}
/* The jewelry on the dresser: one present a day, and the person you are seeing likes it. */
int life_gift(void)
{
    if (dating < 0 || lover_gift) return 0;
    for (int d = 0; d < 11; d++)
        for (int i = 0; i < DIST[d].nn; i++)
            if (DIST[d].n[i].cast == (u8)dating) {
                npc_pts_set(&DIST[d].n[i], npc_pts(&DIST[d].n[i]) + 1);
                lover_gift = 1; game_save(); return 1;
            }
    return 0;
}

/* The wobbly picture: each line of the phone is copied across by a little, a few lines are darker and the
 * whole thing breathes. It is the old set with a bad aerial, not a filter over the game. */
static void wobble_fb(u16 *fb)
{
    static u16 row[256];                      /* one line at a time: no second screen in memory */
    for (int y = 0; y < 192; y++) {
        int off = (int)(sinf(y * 0.19f + frame * 0.21f) * 5.0f + sinf(frame * 0.06f) * 2.0f);
        memcpy(row, fb + y * 256, sizeof row);
        for (int x = 0; x < 256; x++) {
            int sx = x + off; if (sx < 0) sx = 0; if (sx > 255) sx = 255;
            u16 c = row[sx];
            if ((y & 3) == 0) c = ((c >> 1) & 0x3DEF) | BIT(15);        /* a dark scan line */
            fb[y * 256 + x] = c;
        }
    }
}

static void phone_draw(float px, float pz, float pyaw)
{
    u16 *fb = ui_back;
    memcpy(fb, mapbuf, sizeof mapbuf);
    char b[24]; sprintf(b, "$%d", money);
    { int mw = text_width(font_ui_bin, b); draw_text(fb, font_ui_bin, 250 - mw, 4, b, RGB15(31, 26, 8)); }
    draw_text(fb, font_ui_bin, 132, 5, clock_str(), RGB15(22, 24, 30));
    for (int i = 0; i < nn; i++) { if (!npc_out(N[i].d)) continue; int x = MX(N[i].x), y = MY(N[i].z); fill_rect(fb, x - 1, y - 1, x + 2, y + 2, N[i].d->cast < 100 ? RGB15(31, 26, 6) : RGB15(24, 24, 28)); }
    int x = MX(px), y = MY(pz);
    fill_rect(fb, x - 2, y - 2, x + 3, y + 3, RGB15(8, 20, 31));
    int fx = x + (int)(sinf(pyaw / 57.3f) * 6), fy = y + (int)(cosf(pyaw / 57.3f) * 4);
    fill_rect(fb, fx - 1, fy - 1, fx + 1, fy + 1, RGB15(31, 31, 31));
    int tbox = (talk_npc >= 0 && talk_stage == 1) ? 84 : 108;
    if (talk_npc >= 0 || prompt_door >= 0 || prompt_exit >= 0) { fill_rect(fb, 4, tbox, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, tbox, 252, tbox + 1, RGB15(29, 23, 7)); }
    if (talk_npc >= 0 && talk_stage == 1) {                       /* the question and its answers */
        const NpcDef *d = N[talk_npc].d;
        /* the portrait sits on the right, so the name, the question and every answer have the left side to
         * themselves: with three extras there are six answers, and six rows only fit when the question is short. */
        if (d->cast < 100) { const u16 *pp = cast_portrait(d->cast); for (int yy = 0; yy < 40; yy++) for (int xx = 0; xx < 40; xx++) fb[(88 + yy) * 256 + 210 + xx] = pp[yy * 46 + xx] | BIT(15); }
        int n = talk_nopt(d);
        int tight = n > 4;
        draw_text(fb, tight ? font_ui_bin : font_big_bin, 10, 86, d->name, RGB15(31, 26, 8));
        if (d->love || d->fs) { char hb[16]; sprintf(hb, "FRIEND %d", npc_pts(d)); draw_text(fb, font_ui_bin, 150, 87, hb, RGB15(31, 14, 20)); }
        if (tight) draw_text(fb, font_ui_bin, 10, 100, d->q, RGB15(24, 25, 31));
        else wrap_text(fb, 10, 100, 190, d->q, 999, RGB15(24, 25, 31));
        int oy = tight ? 108 : 118, dy = tight ? 9 : 11;
        for (int i = 0; i < n; i++) {
            int y = oy + i * dy;
            if (i == talk_sel) fill_rect(fb, 8, y - 1, 248, y + dy - 2, RGB15(20, 16, 4));
            char lb[64]; sprintf(lb, "%c %s", i == talk_sel ? '>' : ' ', talk_opt_text(d, i));
            draw_text(fb, font_ui_bin, 10, y, lb, i == talk_sel ? RGB15(31, 28, 12) : RGB15(22, 23, 28));
        }
        draw_text(fb, font_ui_bin, 6, 175, "UP/DOWN: PICK   A: SAY IT   B: WALK AWAY", RGB15(20, 21, 27));
    } else if (talk_npc >= 0) {
        const NpcDef *d = N[talk_npc].d; int tx = 10;
        const char *line = talk_stage == 2 ? talk_reply_text(d, talk_ans) : talk_line_text(d);
        if (d->cast < 100) { const u16 *pp = cast_portrait(d->cast); for (int yy = 0; yy < 46; yy++) for (int xx = 0; xx < 46; xx++) fb[(116 + yy) * 256 + 8 + xx] = pp[yy * 46 + xx] | BIT(15); tx = 60; }
        draw_text(fb, font_big_bin, tx, 111, d->name, RGB15(31, 26, 8));
        if (d->love || d->fs) { char hb[16]; sprintf(hb, "FRIEND %d", npc_pts(d)); draw_text(fb, font_ui_bin, 186, 114, hb, RGB15(31, 14, 20)); }
        wrap_text(fb, tx, 131, 246 - tx - 10, line, talk_chars, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: NEXT", RGB15(20, 21, 27));
    } else if (prompt_door >= 0) {
        const Bldg *bd = &dd->b[prompt_door];
        draw_text_fit(fb, font_big_bin, 128, 111, bname(bd), RGB15(31, 26, 8), 240);
        const char *dtxt = "The door's open.";
        static char card[72];
        if (bd->kind == K_MATCH) {
            if (world_story) dtxt = "Your match is tonight. Ready?";
            else if (show_night()) { sprintf(card, "SHOW NIGHT. %s IS BOOKED. THE PURSE IS DOUBLE.", cast_name(card_opponent())); dtxt = card; }
            else if (player_belts & BIT(BELT_WORLD)) dtxt = "The champ is home. Doors open at seven.";
            else dtxt = "Doors open at seven. A practice match pays half.";
        } else {
            /* GTA V keeps people where their day says they should be, and so does this town: the door tells you
             * who is on a shift in there right now, which is how the routines read without a map of blips. */
            int h = clock_min / 60;
            for (int i = 0; i < nn; i++) {
                const NpcDef *d = N[i].d;
                if (!d->sched || d->work != prompt_door || h < d->w0 || h >= d->w1) continue;
                sprintf(card, "%s is inside, on a shift until %d:00.", d->name, d->w1);
                dtxt = card;
                break;
            }
        }
        wrap_text(fb, 10, 131, 236, dtxt, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: ENTER   B: BACK", RGB15(20, 21, 27));
    } else if (show_msg_t > 0) {                              /* back out of the curtain with the purse */
        fill_rect(fb, 4, 108, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 108, 252, 109, RGB15(29, 23, 7));
        draw_text_c(fb, font_big_bin, 128, 126, show_msg, RGB15(31, 26, 8));
        draw_text_c(fb, font_ui_bin, 128, 148, (player_belts & BIT(BELT_WORLD)) ? "ICW CHAMPION" : show_sub, RGB15(31, 31, 31));
    } else if (prompt_exit >= 0) {
        const Exit *ex = &dd->e[prompt_exit];
        int locked = ex->need && !unlocks[ex->need - 1];
        draw_text(fb, font_big_bin, 10, 111, ex->label, RGB15(31, 26, 8));
        wrap_text(fb, 10, 131, 236, locked ? "A padlock and a chain. The gate opens for the farmer who finished his story." : ex->msg, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, (ex->to == 255 || locked) ? "B: BACK" : "A: GO   B: BACK", RGB15(20, 21, 27));
    } else if (world_story && world_goal) {
        fill_rect(fb, 4, 116, 252, 168, RGB15(1, 1, 3)); fill_rect(fb, 4, 116, 252, 117, RGB15(29, 23, 7));
        draw_text(fb, font_ui_bin, 10, 119, "GOAL", RGB15(31, 26, 8));
        wrap_text(fb, 10, 132, 236, world_goal, 999, RGB15(31, 31, 31));
        draw_text(fb, font_ui_bin, 6, 175, "A: TALK / ENTER   R: RUN   START: MENU", RGB15(20, 21, 27));
    } else if (in_car) {
        char sp2[40]; int kmh = (int)(fabsf(car.speed) * 216.0f);
        sprintf(sp2, "SPEED %d KMH  %d MPH", kmh, (kmh * 10 + 8) / 16);   // the hit rule is in mph, so show it
        fill_rect(fb, 4, 156, 252, 168, RGB15(1, 1, 3)); draw_text(fb, font_ui_bin, 10, 159, sp2, RGB15(31, 26, 8));
        draw_text(fb, font_ui_bin, 6, 175, "UP: GAS  DOWN: BRAKE  LEFT/RIGHT: STEER  A: OUT", RGB15(20, 21, 27));
    } else if (near_car) draw_text(fb, font_ui_bin, 6, 175, "A: DRIVE THE PICKUP   B: WALK ON", RGB15(31, 26, 8));
    else draw_text(fb, font_ui_bin, 6, 175, "A: TALK / ENTER   R: RUN   START: MENU", RGB15(20, 21, 27));
    if (life_note_t > 0 && talk_npc < 0 && show_msg_t <= 0) {   /* a strip above the prompt box */
        fill_rect(fb, 4, 96, 252, 107, RGB15(2, 3, 8)); fill_rect(fb, 4, 96, 252, 97, RGB15(29, 23, 7));
        draw_text(fb, font_ui_bin, 8, 99, "MSG", RGB15(31, 26, 8));
        draw_text_fit(fb, font_ui_bin, 128, 99, life_note, RGB15(31, 31, 31), 220);
    }
    if (talk_npc < 0 && prompt_door < 0 && prompt_exit < 0 && !in_car && show_msg_t <= 0) {
        char sb[64]; int n2 = 0;
        if (job >= 0) n2 += sprintf(sb + n2, "%s", JOB_NAME[job]); else n2 += sprintf(sb + n2, "NO JOB");
        if (apartment) n2 += sprintf(sb + n2, "  HOME");
        if (movein >= 0) n2 += sprintf(sb + n2, "  +%s", person_name(movein));
        else if (dating >= 0) n2 += sprintf(sb + n2, "  %s", person_name(dating));
        if (player_belts) n2 += sprintf(sb + n2, "  CHAMP");
        fill_rect(fb, 4, 156, 252, 168, RGB15(2, 3, 6));
        draw_text_fit(fb, font_ui_bin, 128, 158, sb, RGB15(26, 27, 31), 240);
    }
    if (drunk_level() == 2) wobble_fb(fb);
    ui_flip(sub);
}

static int blocked(float x, float z)
{
    if (x < -38.5f || x > 38.5f || z < -38.5f || z > 38.5f) return 1;
    for (int i = 0; i < dd->nb; i++) { const Bldg *b = &dd->b[i]; if (x > b->x0 - 0.4f && x < b->x1 + 0.4f && z > b->z0 - 0.4f && z < b->z1 + 0.4f) return 1; }
    return 0;
}

// ---------------------------------------------------------------- the pickup (the Convenience Store 64 car, in these units)
// The car is 4.2 long and 1.9 wide; car_free tests its four corners, so a wall stops the body, not a point in the middle.
static int car_free(float x, float z, float a)
{
    float s = sinf(a / 57.3f), c = cosf(a / 57.3f);
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx = x + s * 1.9f * i - c * 0.85f * j, wz = z + c * 1.9f * i + s * 0.85f * j;
        if (blocked(wx, wz)) return 0;
    }
    return 1;
}
/* A person in the road: the car knocks them down and hurts them. Over 40 mph they also remember the plate, so the
 * friendship drops. The body takes speed off the car, so a hit is felt at the wheel too. */
static void car_hit_people(void)
{
    float sp = fabsf(car.speed);
    if (!in_car || sp < 0.05f) return;
    int mph = (int)(sp * 216.0f / 1.609f);
    for (int i = 0; i < nn; i++) {
        Npc *n = &N[i];
        if (n->down || !npc_out(n->d)) continue;
        float dx = n->x - car.x, dz = n->z - car.z;
        if (dx * dx + dz * dz > 1.7f) continue;            /* the reach of the bonnet and the wings */
        n->down = 300; n->hurt = 1; n->speed = 0; n->hx = n->x; n->hz = n->z;
        n->yaw = car.a + 90;                               /* he goes over the bonnet, not through it */
        sfx(SFX_HIT);
        if (mph > 40 && n->d->fs) {
            npc_pts_set(n->d, npc_pts(n->d) - 3);
            life_say("YOU HIT SOMEONE AT OVER 40 MPH. THIS TOWN REMEMBERS.");
        } else life_say("YOU KNOCKED SOMEONE DOWN. THEY ARE HURT.");
        car.speed *= 0.55f;
    }
}
static void car_step(float gas, float brake, float steer)
{
    int wob = drunk_level() == 2;
    if (wob) {                                                     /* past eight drinks the wheel pulls */
        steer += sinf(frame * 0.17f) * 1.1f + sinf(frame * 0.043f) * 0.6f;
        if (gas) gas *= 0.55f;
    }
    if (gas) car.speed += car.speed < 0 ? 0.060f : 0.040f;          // about 90 km/h at the top, so 40 mph is reachable
    if (brake) car.speed -= car.speed > 0 ? 0.065f : 0.022f;         // the brake is also reverse
    if (!gas && !brake) car.speed *= 0.985f;
    if (car.speed > (wob ? 0.20f : 0.42f)) car.speed = wob ? 0.20f : 0.42f;
    if (car.speed < -0.10f) car.speed = -0.10f;
    float grip = fabsf(car.speed) > 0.12f ? 1.0f : fabsf(car.speed) / 0.12f;   // no turning on the spot
    if (car.speed < 0) grip = -grip;
    car.a += steer * 2.4f * grip;
    float nx = car.x + sinf(car.a / 57.3f) * car.speed, nz = car.z + cosf(car.a / 57.3f) * car.speed;
    if (car_free(nx, car.z, car.a)) car.x = nx; else car.speed *= -0.20f;      // a wall stops the car and rocks it back
    if (car_free(car.x, nz, car.a)) car.z = nz; else car.speed *= -0.20f;
}
static void car_park(void) { car.x = ROAD[cur].carx; car.z = ROAD[cur].carz; car.a = ROAD[cur].cara; car.speed = 0; }
static void car_draw(void)
{
    glPushMatrix();
    glTranslatef(car.x * SC, 0, car.z * SC);
    glRotateY(car.a);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glBindTexture(0, 0);
    box(-0.95f, 0.30f, -2.10f, 0.95f, 0.98f, 2.10f, 152, 36, 34);              // body
    box(-0.86f, 0.98f, 0.10f, 0.86f, 1.72f, 1.55f, 146, 32, 30);              // cab
    box(-0.78f, 1.12f, 1.50f, 0.78f, 1.66f, 1.58f, 96, 150, 186);             // windscreen
    box(-0.80f, 1.12f, 0.14f, 0.80f, 1.62f, 0.20f, 96, 150, 186);             // rear window
    box(-0.86f, 0.98f, -2.02f, 0.86f, 1.22f, 0.05f, 128, 30, 28);             // bed sides
    box(-0.86f, 0.98f, -2.02f, 0.86f, 1.06f, 0.05f, 110, 26, 24);             // bed floor
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        float wx0 = i > 0 ? 0.75f : -1.05f, wz0 = j > 0 ? 1.05f : -1.65f;
        box(wx0, 0, wz0, wx0 + 0.30f, 0.56f, wz0 + 0.60f, 42, 42, 46);
    }
    box(-0.80f, 0.55f, 2.08f, -0.45f, 0.82f, 2.14f, 250, 240, 190);          // headlights
    box(0.45f, 0.55f, 2.08f, 0.80f, 0.82f, 2.14f, 250, 240, 190);
    box(-0.80f, 0.55f, -2.12f, -0.45f, 0.82f, -2.06f, 220, 60, 50);           // tail lights
    box(0.45f, 0.55f, -2.12f, 0.80f, 0.82f, -2.06f, 220, 60, 50);
    glPopMatrix(1);
}
/* Driving to any end of this place's road loads whatever that direction leads to, and puts the car at the
 * opposite end of the new road, facing in. Each direction has its own place (ROAD.to), so north and south of
 * the same road are two different towns. */
static void road_travel(void)
{
    const Road *r = &ROAD[cur]; float lim = 34.0f; int d = -1;   /* before the map edge stops the car, so the change always fires */
    if (fabsf(car.x - r->lane) < 5.0f && car.z < -lim) d = 0;
    else if (fabsf(car.x - r->lane) < 5.0f && car.z > lim) d = 1;
    else if (fabsf(car.z - r->lane) < 5.0f && car.x > lim) d = 2;
    else if (fabsf(car.z - r->lane) < 5.0f && car.x < -lim) d = 3;
    if (d < 0 || r->to[d] == 255) return;             /* no road that way: the map edge stops the car */
    cur = r->to[d]; dd = &DIST[cur];
    build_district(); phone_static();
    { const Road *n = &ROAD[cur]; float t = 33.0f;
      int e = d == 0 ? 1 : d == 1 ? 0 : d == 2 ? 3 : 2;        /* the end you come in at */
      if (n->axis == (e < 2 ? 0 : 1)) {
          if (e < 2) { car.x = n->lane; car.z = e == 0 ? -t : t; car.a = e == 0 ? 0 : 180; }
          else { car.z = n->lane; car.x = e == 2 ? t : -t; car.a = e == 2 ? 270 : 90; }
      } else { car.x = n->carx; car.z = n->carz; car.a = n->cara; }   /* the roads cross: park at the usual spot */
    }
    car.speed = 0.10f;
    in_car = 1; near_car = 0; road_moved = 1;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
}

static void walk_pose_simple(Pose *p, float walk, float speed, int run)
{
    memset(p, 0, sizeof *p);
    float s = sinf(walk), amp = speed > 0.001f ? 1.0f : 0.0f;
    p->sh[0] = 8 - 22 * s * amp * (run ? 1.6f : 1); p->sh[1] = 8 + 22 * s * amp * (run ? 1.6f : 1);
    p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = run && amp ? 80 : 14;
    p->hip[0] = 24 * s * amp * (run ? 1.4f : 1); p->hip[1] = -24 * s * amp * (run ? 1.4f : 1);
    p->kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p->kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
    p->hroll[0] = p->hroll[1] = 4;
    p->torso = run && amp ? 12 : sinf(frame * 0.06f) * 1.2f;
    p->py = -MAT_Y - fabsf(s) * 0.03f * amp + sinf(frame * 0.06f) * 0.006f;
}

/* The day in the street: in the morning everybody walks to work, in the evening everybody walks home, and in
 * between they drift around their own patch. The clock is the only thing that moves them, so the same street
 * is a different street at nine in the morning and at ten at night. */
static void npc_update(Npc *n, int i, float px, float pz)
{
    if (n->down) { n->down--; n->speed = 0; return; }    /* on the ground after the car hit them */
    if (i == talk_npc) { n->speed = 0; n->yaw = atan2f(px - n->x, pz - n->z) * 57.3f; return; }
    const NpcDef *d = n->d;
    int h = clock_min / 60, bi = -1;
    if (d->sched) {
        if (d->work >= 0 && h >= d->w0 && h < d->w1) bi = d->work;      /* the shift comes first: night work exists */
        else if (h >= 21 || h < 7) bi = d->home;
    }
    if (bi >= 0 && bi < dd->nb) {                     /* walk to the door of the place that owns this hour */
        float tx, tz; door_pos(&dd->b[bi], &tx, &tz);
        n->hx = tx + (i % 3 - 1) * 1.1f; n->hz = tz + (i % 2 ? 0.7f : -0.7f);
        n->timer = 240;
    } else if (--n->timer <= 0) {
        n->timer = 120 + rand() % 240;
        if (rand() & 1) { float a = (rand() % 628) / 100.0f; n->hx = d->x + cosf(a) * 3; n->hz = d->z + sinf(a) * 3; }
    }
    float dx = n->hx - n->x, dz = n->hz - n->z, dd2 = sqrtf(dx * dx + dz * dz);
    n->speed = 0;
    if (dd2 > 0.3f) {
        float sp = dd2 > 4.0f ? 0.034f : 0.018f;      /* a long walk to work is a proper walk */
        if (n->hurt) sp *= 0.55f;                     /* hurt by a car: they limp for the rest of the day */
        float nx = n->x + dx / dd2 * sp, nz = n->z + dz / dd2 * sp;
        if (!blocked(nx, nz)) { n->x = nx; n->z = nz; n->speed = sp; n->walk += sp * 7.5f; n->yaw = atan2f(dx, dz) * 57.3f; }
        else { n->hx = n->x; n->hz = n->z; }
    }
}

// START menu: resume, the handheld (if owned), quit to title. Returns 1 to leave the world.
static int pause_menu(int player)
{
    static const char *G[9] = { "HOUNDS: DESERT OPS", "VIPER BROS", "PILLMAN", "LAST DREAM", "CRUISIN' THE PLANET", "DIRT ROAD BRAWLER", "TRIPLE T'S CARVED QUEST", "AIR HOCKEY", "JABRONI HAWK" };
    int sel = 0, mode = 0, dirty = 1;
    while (1) {
        int n = mode ? 9 : 3;
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 7 + y / 26));
            fill_rect(fb, 0, 0, 256, 24, RGB15(8, 3, 14)); fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 4, mode ? "NOTAREAL POCKET" : "PAUSED", RGB15(31, 31, 31));
            for (int i = 0; i < n; i++) {
                const char *s = mode ? G[i] : i == 0 ? "RESUME" : i == 1 ? (has_handheld ? "PLAY THE HANDHELD" : "HANDHELD - $60 AT WALTON OR SHAWN'S") : world_story ? "(FINISH TONIGHT'S MATCH TO LEAVE)" : "QUIT TO TITLE";
                int y0 = mode ? 30 + i * 16 : 44 + i * 36, h = mode ? 15 : 28;
                fill_rect(fb, 12, y0, 244, y0 + h, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
                draw_text_c(fb, mode || i == 1 ? font_ui_bin : font_big_bin, 128, y0 + (h - 13) / 2, s, RGB15(31, 31, 31));
            }
            draw_text(fb, font_ui_bin, 6, 176, "TAP, OR UP/DOWN + A      B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        int pick = -1;
        if (k & KEY_UP) { sel = (sel + n - 1) % n; dirty = 1; }
        if (k & KEY_DOWN) { sel = (sel + 1) % n; dirty = 1; }
        if (k & KEY_A) pick = sel;
        if (k & KEY_TOUCH) { touchPosition tp; touch_get(&tp); for (int i = 0; i < n; i++) { int y0 = mode ? 30 + i * 16 : 44 + i * 36, h = mode ? 15 : 28; if (tp.py >= y0 && tp.py < y0 + h) pick = i; } }
        if (k & (KEY_B | KEY_START)) { if (mode) { mode = 0; sel = 1; dirty = 1; } else return 0; }
        if (pick >= 0) {
            if (mode) {
                bgm_stop();
                if (pick == 8) jabroni_hawk(sub, player);          /* the skater rides on the handheld too */
                else arcade_free(sub, pick, 1);
                glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31); bgm_start(dd->bgm); dirty = 1;
            }
            else if (pick == 0) return 0;
            else if (pick == 1) { if (has_handheld) { mode = 1; sel = 0; } dirty = 1; }
            else if (!world_story) return 1;
        }
        swiWaitForVBlank();
    }
}

/* The street at night: the sky darkens with the clock, and the people without a schedule go home. */
static int npc_out(const NpcDef *d)
{
    int h = clock_min / 60;
    return !(d->cast >= 100 && !d->sched && (h >= 23 || h < 6));
}
static void sky_now(void)
{
    int h = clock_min / 60, r = dd->sky[0], g = dd->sky[1], b = dd->sky[2];
    if (h >= 22 || h < 5) { r = 2; g = 3; b = 10; }
    else if (h < 7) { r = r * 2 / 3; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 20) { r = r * 3 / 4; g = g * 2 / 3; b = b * 3 / 4; }
    else if (h >= 18) { r = r * 9 / 10; g = g * 4 / 5; b = b * 9 / 10; }
    glClearColor(r, g, b, 31);
}
void world_run(u16 *subfb, int player)
{
    sub = subfb;
    who_player = player;
#ifdef WORLD_START_DISTRICT
    cur = WORLD_START_DISTRICT;                     // test hook: boot straight into one district
#else
    cur = 0;
#endif
    dd = &DIST[cur];
    build_district();
    phone_static();
    const Look *me = cast_look(player);
    float px = dd->sx, pz = dd->sz, pyaw = 180, walk = 0, speed = 0;
    float camyaw = pyaw;
    talk_npc = -1; prompt_door = -1; prompt_exit = -1;
    in_car = 0; near_car = 0; car_park();
#ifdef WORLD_START_CLOCK
    clock_min = WORLD_START_CLOCK;                  // test hook: start the day at a set time
#endif
#ifdef WORLD_START_CAR
    car.z = 0; car.a = 180; in_car = 1;            // test hook: at the wheel, on the north road, facing its end
#endif
#ifdef WORLD_HIT_TEST
    /* test hook: the car is doing about 45 mph and the nearest person is right in front of it */
    in_car = 1; car.a = 0; car.speed = 0.34f;
    { int near = 0; float bd = 1e9f;
      for (int i = 0; i < nn; i++) { float dx = N[i].x - px, dz = N[i].z - pz, d2 = dx * dx + dz * dz; if (d2 < bd) { bd = d2; near = i; } }
      car.x = N[near].x; car.z = N[near].z + 1.6f; car.a = 180; }
    car_hit_people();
#endif
#ifdef WORLD_START_DOOR
    px = -21; pz = -9.4f; pyaw = 180;               // test hook: on the mat outside the ICW Arena door
#endif
#ifdef WORLD_START_FRIEND
    for (int di = 0; di < 11; di++) for (int ni = 0; ni < DIST[di].nn; ni++) npc_pts_set(&DIST[di].n[ni], WORLD_START_FRIEND);
#endif
#ifdef WORLD_START_DRINKS
    drinks = WORLD_START_DRINKS;                   // test hook: a wrestler who has had a few
#endif
#ifdef WORLD_START_PARTNER
    dating = (signed char)WORLD_START_PARTNER; movein = (signed char)WORLD_START_PARTNER;
    apartment = 1; money = 500; owned |= (u16)(BIT(SHOP_FOOD) | BIT(SHOP_JEWELRY)); food_days = 7;
#endif
#ifdef WORLD_START_TALK
    talk_npc = WORLD_START_TALK; talk_line = 0; talk_chars = 0; talk_stage = 0; talk_sel = 0; talk_ans = 0; talk_warm = 0;
#endif
#ifdef WORLD_START_ASK
    talk_stage = 1;                                 // test hook: straight to the answers
#endif
    /* the money that comes with the character: TAMMI arrives with a trust fund, paid once per save */
    if (!start_bonus_paid && cast_cash(player) > 0) {
        money += cast_cash(player); start_bonus_paid = 1;
        life_say("THE TRUST FUND IS IN."); game_save();
    }
    int quit = 0;

    while (!quit) {
        frame++;
        if ((frame & 31) == 0) life_advance(1);      /* one game minute every half second: an hour is 32 s */
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        if (kd & KEY_SELECT) life_note_t = 0;              /* put the message away */
        int run = (kh & KEY_R) != 0, redraw = 0;     /* R runs. B used to run as well, which the owner did not ask for. */

        if (talk_npc >= 0) {
            const NpcDef *d = N[talk_npc].d;
            if (talk_stage == 1) {                                     /* pick an answer */
                int n = talk_nopt(d);
                if (kd & KEY_UP) talk_sel = (talk_sel + n - 1) % n;
                if (kd & KEY_DOWN) talk_sel = (talk_sel + 1) % n;
                if (kd & KEY_A) { talk_ans = talk_sel; talk_apply(d, talk_sel); talk_stage = 2; talk_chars = 0; game_save(); }
                else if (kd & KEY_B) talk_npc = -1;
            } else {
                const char *line = talk_stage == 2 ? talk_reply_text(d, talk_ans) : talk_line_text(d);
                int len = strlen(line);
                if (talk_chars < len) talk_chars++;
                if (kd & KEY_A) {
                    if (talk_chars < len) talk_chars = len;
                    else if (talk_stage == 2) { talk_stage = 0; talk_npc = -1; }
                    else if (talk_line >= 4) { if (d->q) { talk_stage = 1; talk_sel = 0; } else talk_npc = -1; }
                    else if (++talk_line >= 4 || !d->lines[talk_line][0]) {
                        if (d->warm && !talk_warm && npc_pts(d) >= 3) { talk_warm = 1; talk_line = 4; talk_chars = 0; }
                        else if (d->q) { talk_stage = 1; talk_sel = 0; }
                        else talk_npc = -1;
                    } else talk_chars = 0;
                } else if (kd & KEY_B) { talk_stage = 0; talk_npc = -1; }
            }
            speed = 0; redraw = 1;
        } else if (prompt_door >= 0) {
            if (kd & KEY_B) prompt_door = -1;
            if (kd & KEY_A) {
                const Bldg *b = &dd->b[prompt_door];
                float dx, dz; door_pos(b, &dx, &dz);
                if (b->kind == K_MATCH && world_story) { prompt_door = -1; break; }
                if (b->kind == K_ROOM && b->arg == 16 && !apartment) {
                    if (money >= RENT_DEPOSIT) {
                        money -= RENT_DEPOSIT; apartment = 1; life_rent_day = day_no + 6; game_save();
                        strcpy(show_msg, "KEYS IN HAND"); show_msg_t = 200; sfx(SFX_COIN);
                    } else { strcpy(show_msg, "DEPOSIT $300"); show_msg_t = 180; sfx(SFX_BELL); }
                    prompt_door = -1; redraw = 1;
                } else {
                bgm_stop();
                if (b->kind == K_MATCH) {
                    static const int OPP[19] = { C_VIPER, C_DANNY, C_JOE, C_STEVE, C_AUSTIN, C_REBECCA, C_MICHELLE, C_SQUID, C_MONTE, C_THIEF, C_VANE,
                                                 C_SLOT1, C_SLOT2, C_SLOT3, C_SLOT4, C_SLOT5, C_SLOT6, C_SLOT7, C_SLOT8 };
                    int o = show_night() ? card_opponent() : pick_cast(sub, "TONIGHT'S OPPONENT", OPP, 19, NULL);
                    glClearColor(4, 4, 8, 31);
                    if (o >= 0 && o != player) {
                        int win = match_run(sub, player, o);
                        int grade = match_grade();
                        int pay = (win ? 250 : 75) + grade * 2;    /* the purse and the critic's bonus */
                        pay = pay * (10 + cast_fame(player) * 3) / 10;   /* a famous name sells the tickets */
                        if (show_night()) pay *= 2;                /* the show pays double */
                        money += pay; show_wins += win;
                        ring_grade_sum += grade; if (ring_matches < 200) ring_matches++;   /* feeds the work rate */
                        sprintf(show_msg, win ? "YOU WON  $%d" : "PAID  $%d", pay);
                        sprintf(show_sub, "GRADE %c", match_grade_letter());
                        show_msg_t = 200;
                        if (show_wins >= 3 && !(player_belts & BIT(BELT_WORLD))) {
                            /* three shows won: the World Title is yours, through the same state the match code uses,
                             * so the gallery, the HUD and the save all agree. */
                            belt_holder[BELT_WORLD] = (signed char)player; player_belts |= (u8)BIT(BELT_WORLD);
                            strcpy(show_msg, "THE ICW WORLD TITLE IS YOURS"); show_msg_t = 260; sfx(SFX_CROWD);
                            life_say("THE WORLD TITLE IS YOURS.");
                        }
                        game_save();
                    }
                }
                else if (b->kind == K_HOLO) { world_tex_free(-1); interior_run(sub, player); build_district(); }
                else if (b->kind == K_JOE) house_run(sub, player);
                else room_run(sub, player, b->arg);
                glClearColor(dd->sky[0], dd->sky[1], dd->sky[2], 31);
                bgm_start(dd->bgm);
                px = dx; pz = dz + (b->face == 0 ? 0.6f : -0.6f); pyaw = b->face == 0 ? 0 : 180;
                prompt_door = -1;
                }
            }
            speed = 0; redraw = 1;
        } else if (prompt_exit >= 0) {
            const Exit *e = &dd->e[prompt_exit];
            if (kd & KEY_B) prompt_exit = -1;
            else if ((kd & KEY_A) && e->need && !unlocks[e->need - 1]) { sfx(SFX_BELL); redraw = 1; }   // locked gate: no trip
            else if ((kd & KEY_A) && e->to != 255) {
                cur = e->to; dd = &DIST[cur]; px = e->ax; pz = e->az; camyaw = pyaw;
                build_district(); phone_static(); prompt_exit = -1;
                in_car = 0; car_park();
            } else if (kd & KEY_A) { sfx(SFX_BELL); prompt_exit = -1; }
            speed = 0; redraw = 1;
        } else if (in_car) {
            /* driving: the pad drives the pickup, the camera sits behind the car, the player is in the seat */
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; redraw = 1; }
            if (kd & KEY_A) {                                   /* step out on the driver's side */
                in_car = 0; car.speed = 0;
                float sx2 = car.x + cosf(car.a / 57.3f) * 1.7f, sz2 = car.z - sinf(car.a / 57.3f) * 1.7f;
                if (!blocked(sx2, sz2)) { px = sx2; pz = sz2; } else { px = car.x; pz = car.z; }
                near_car = 1; redraw = 1;
            } else {
                float gas = (kh & KEY_UP) ? 1.0f : 0.0f, brake = (kh & KEY_DOWN) ? 1.0f : 0.0f;
                float steer = ((kh & KEY_LEFT) ? 1.0f : 0.0f) - ((kh & KEY_RIGHT) ? 1.0f : 0.0f);
                car_step(gas, brake, steer);
                car_hit_people();                               /* anyone in front of the bonnet goes down */
                road_travel();                                  /* the end of the road loads its second place */
                px = car.x; pz = car.z; pyaw = car.a;
                near_car = 0; redraw = 1;
            }
        } else {
            if (kd & KEY_START) { if (pause_menu(player)) quit = 1; redraw = 1; }
            /* The pad walks and turns the view: UP walks the way you look, DOWN backs up, and LEFT and RIGHT
             * turn your point of view (and so the walking line) left and right. Turning used to be impossible:
             * the view was fixed until the car drove or a new place loaded. */
            if (kh & KEY_LEFT) camyaw += 2.2f;
            if (kh & KEY_RIGHT) camyaw -= 2.2f;
            float pu = ((kh & KEY_UP) ? 1.0f : 0.0f) - ((kh & KEY_DOWN) ? 1.0f : 0.0f);
            float fx0 = sinf(camyaw / 57.3f), fz0 = cosf(camyaw / 57.3f);
            float dx = fx0 * pu, dz = fz0 * pu;
            speed = 0;
            if (dx || dz) {
                float l = sqrtf(dx * dx + dz * dz), sp = run ? 0.095f : 0.05f;
                if (drunk_level()) sp *= 0.82f;                 /* a couple of drinks: slower, and stronger */
                float nx = px + dx / l * sp, nz = pz + dz / l * sp;
                if (!blocked(nx, pz)) px = nx;
                if (!blocked(px, nz)) pz = nz;
                float ty = atan2f(dx, dz) * 57.3f, d2 = ty - pyaw;
                while (d2 > 180) d2 -= 360;
                while (d2 < -180) d2 += 360;
                pyaw += d2 * 0.3f;
                speed = sp; walk += run ? 0.32f : 0.2f;
                if (((int)(walk / 3.14f)) != ((int)((walk - (run ? 0.32f : 0.2f)) / 3.14f))) sfx(SFX_STEP);
            }
            // walking onto a doormat or up to a bus stop opens its prompt straight away; A works too
            int nd = -1, ne = -1;
            for (int i = 0; i < dd->nb; i++) { float ddx, ddz; door_pos(&dd->b[i], &ddx, &ddz); float ex = ddx - px, ez = ddz - pz; if (ex * ex + ez * ez < 4.0f) nd = i; }   /* a wide door still answers */
            for (int i = 0; i < dd->ne; i++) { float ex = dd->e[i].x - px, ez = dd->e[i].z - pz; if (ex * ex + ez * ez < 3.0f) ne = i; }
            static int armed = 1;
            if (nd < 0 && ne < 0) armed = 1;
            { float dcx = car.x - px, dcz = car.z - pz; near_car = dcx * dcx + dcz * dcz < 7.0f; }
            if ((kd & KEY_A) && near_car) { in_car = 1; car.speed = 0; near_car = 0; talk_npc = -1; prompt_door = -1; prompt_exit = -1; }
            else if (kd & KEY_A) {
                float fx = sinf(pyaw / 57.3f), fz = cosf(pyaw / 57.3f), best = 2.4f;
                for (int i = 0; i < nn; i++) {
                    if (!npc_out(N[i].d)) continue;
                    float ex = N[i].x - px, ez = N[i].z - pz, d = sqrtf(ex * ex + ez * ez);
                    if (d < best && (ex * fx + ez * fz) > -0.2f) { best = d; talk_npc = i; }
                }
                if (talk_npc >= 0) { talk_line = 0; talk_chars = 0; talk_stage = 0; talk_sel = 0; talk_ans = 0; talk_warm = 0; }
                else if (nd >= 0) prompt_door = nd;
                else if (ne >= 0) prompt_exit = ne;
            } else if (armed && (dx || dz)) {
                if (nd >= 0) { prompt_door = nd; armed = 0; }
                else if (ne >= 0) { prompt_exit = ne; armed = 0; }
            }
        }
        for (int i = 0; i < nn; i++) npc_update(&N[i], i, px, pz);

        /* Walking keeps the camera heading the town was entered with. It used to swing round behind the walker, so
         * every press turned the whole world until the walker was going up the screen again: LEFT and RIGHT then
         * moved him the opposite way on screen, and the pad never matched what you saw. With the heading held still,
         * UP is up the screen, RIGHT is right, and LEFT is left. The car still gets a chase camera. */
        if (in_car) {
            if (road_moved) { camyaw = car.a; road_moved = 0; }        /* a new place: no long swing from the old heading */
            else { float d = car.a - camyaw; while (d > 180) d -= 360; while (d < -180) d += 360; camyaw += d * 0.10f; }
        } else if (road_moved) { camyaw = 180; road_moved = 0; }
        float scy = sinf(camyaw / 57.3f), ccy = cosf(camyaw / 57.3f);
        float dist = in_car ? 9.5f : 7.5f, chgt = in_car ? 5.8f : 4.8f;    /* high and far enough to see a door and its sign ahead */
        float camx = px - scy * dist, camz = pz - ccy * dist;
        while (dist > 2.6f && blocked(camx, camz)) { dist -= 0.5f; camx = px - scy * dist; camz = pz - ccy * dist; }
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        float ox = px, oz = pz;
        gluLookAt(camx * SC, chgt * SC, camz * SC, (px + scy * 4.0f) * SC, 2.2f * SC, (pz + ccy * 4.0f) * SC, 0, 1, 0);
        /* past eight drinks the world rolls like an old set with a bad aerial: the camera banks, and the
         * phone on the bottom screen swims with it (see wobble_fb). */
        if (drunk_level() == 2) glRotateZ(sinf(frame * 0.13f) * 3.2f + sinf(frame * 0.07f) * 1.6f);
        for (int q = 0; q < 4; q++) {
            glPushMatrix(); glTranslatef(QC[q][0] * SC, 0, QC[q][1] * SC); glCallList(dl_ground[q]); glPopMatrix(1);
        }
        for (int i = 0; i < dd->nb; i++) {
            const Bldg *b = &dd->b[i];
            float bx = (b->x0 + b->x1) * 0.5f, bz = (b->z0 + b->z1) * 0.5f;
            if ((bx - px) * (bx - px) + (bz - pz) * (bz - pz) > 2300.0f) continue;
            glPushMatrix(); glTranslatef(bx * SC, 0, bz * SC); glCallList(dl_bldg[i]); glPopMatrix(1);
        }
        lights_on();
        Pose pp;
        walk_pose_simple(&pp, walk, speed, run);
        car_draw();
        if (!in_car) draw_wrestler(me, px, pz, pyaw, &pp, 2);
        for (int i = 0; i < nn; i++) {
            if (!npc_out(N[i].d)) continue;
            float ex = N[i].x - ox, ez = N[i].z - oz;
            if (N[i].lk == me || ex * ex + ez * ez > 400.0f) continue;
            Pose np;
            if (N[i].down) {                        /* knocked down: low on the ground, arms out, not moving */
                memset(&np, 0, sizeof np);
                np.py = -MAT_Y - 0.72f;
                np.sh[0] = np.sh[1] = 150; np.roll[0] = np.roll[1] = 20; np.el[0] = np.el[1] = 8;
                np.kn[0] = np.kn[1] = 4; np.head = 12;
            } else walk_pose_simple(&np, N[i].walk, N[i].speed, 0);
            wr_lod = 1; draw_wrestler(N[i].lk, N[i].x, N[i].z, N[i].yaw, &np, 3 + i); wr_lod = 0;
        }
        sky_now();
        glFlush(0);
        swiWaitForVBlank();
        if (life_note_t > 0) life_note_t--;
        if (show_msg_t > 0) { show_msg_t--; if (!show_msg_t) redraw = 1; }
        if (redraw || (frame & 7) == 0) phone_draw(px, pz, pyaw);
    }
    bgm_stop();
    world_tex_free(-1);
    glClearColor(4, 4, 8, 31);
}
