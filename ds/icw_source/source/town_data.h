// The town: eleven places, their buildings, their doors and their people.
// Included by world.c after the Bldg / Exit / NpcDef types.
//
// Every building has its own facade, so no shop wears another shop's sign. Quick marts are the one
// exception the owner allows: the story names several of them, so the corner stores share that look.
// Every person has a friendship slot (fs), a question with three answers and two lines that only a
// friend hears, so nobody in the town is somebody you cannot get to know.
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
/* ---- the facades that were added so every business has its own front (tools/gen_town_signs_a.py
 * and _b.py draw them) ---- */
#include "fa_gym_bin.h"
#include "fa_diner_bin.h"
#include "fa_diner2_bin.h"
#include "fa_diner3_bin.h"
#include "fa_truckstop_bin.h"
#include "fa_garage_bin.h"
#include "fa_garage2_bin.h"
#include "fa_gas_bin.h"
#include "fa_laundry_bin.h"
#include "fa_laundry2_bin.h"
#include "fa_lofts_bin.h"
#include "fa_apts_bin.h"
#include "fa_apts2_bin.h"
#include "fa_storage_bin.h"
#include "fa_haul_bin.h"
#include "fa_bait_bin.h"
#include "fa_creekhouse_bin.h"
#include "fa_pawn_bin.h"
#include "fa_motel_bin.h"
#include "fa_motel2_bin.h"
#include "fa_haybarn_bin.h"
#include "fa_silo_bin.h"
#include "fa_coop_bin.h"
#include "fa_house2_bin.h"
#include "fa_house3_bin.h"
#include "fa_house4_bin.h"

// ---------------------------------------------------------------- Lakewood
// North row: the arena, Holo Hits, Dr. Vane. South of the main road, two rows with a walkway between
// them, so every door opens onto grass you can stand on. (The quick mart and the lofts used to share
// the same ground, which is why two buildings stood in one spot and the diner's door was walled in.)
static const Bldg B_LW[] = {
    { -34, -38, -8, -12, 9.0f, fa_arena_bin, 96, 100, 112, 0, "ICW ARENA", K_MATCH, 0 },
    { 8, -22, 24, -10, 5.0f, fa_cardshop_bin, 60, 50, 90, 0, "HOLO HITS", K_HOLO, 0 },
    { 27, -22, 38, -10, 4.5f, fa_vane_bin, 150, 140, 150, 0, "DR. VANE", K_ROOM, 2 },
    { -24, 12, -6, 24, 4.5f, fa_quickmart_bin, 230, 226, 216, 1, "QUICK MART", K_ROOM, 0 },
    { 9, 14, 19, 24, 4.0f, fa_house_bin, 170, 180, 168, 1, "JOE'S HOUSE", K_JOE, 0 },
    { 22, 12, 38, 26, 4.5f, fa_walton_bin, 196, 200, 210, 1, "WALTON MARKET", K_ROOM, 1 },
    { -38, 28, -22, 38, 7.0f, fa_lofts_bin, 214, 206, 196, 1, "LAKEWOOD LOFTS", K_ROOM, 16 },
    { 9, 27, 22, 37, 4.5f, fa_gym_bin, 150, 150, 168, 1, "LAKEWOOD GYM", K_ROOM, 17 },
    { -18, 28, -8, 38, 4.0f, fa_diner_bin, 210, 90, 70, 1, "CROSSROADS DINER", K_ROOM, 18 },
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
        .fr = { 2, 2, 1 }, .fs = 1, .work = 0, .home = 6, .sched = 1, .w0 = 9, .w1 = 18,
        .friend = { "Cliff says the card is short tonight. He says that about every show.", "He tells you about the 1994 card for ten minutes and does not breathe once." }, .pers = P_CHEERFUL},
    { C_HEATHER, 12, -6, "HEATHER", { "Hey! Tip: hold R and tap A for a running clothesline.", "Taunting fills your spirit bar. A full bar means your finisher.", "Heels only cheat when the ref looks away. Watch for it.", "Every building's open. Look for the yellow mat at the door." },
        .q = "WANT ANOTHER TIP?", .opt = { "HOW DO I FINISH A MATCH", "WHO ELSE IS ON TONIGHT", "THANKS FOR THE HELP" },
        .reply = { "Wear them down first. Finish when the bar is full, not before.", "Viper. Always Viper. He has not lost since the leaning tower.", "She says no problem, and means it. Most people mean the other thing." },
        .fr = { 2, 1, 2 }, .fs = 2, .fem = 1, .work = 1, .home = 6, .sched = 1, .w0 = 10, .w1 = 19,
        .friend = { "Heather says she has no friends in this company except you. She says it lightly.", "She admits the tips are rehearsed. The offer to train you is not." }, .pers = P_WARM},
    { C_JOE, 15, 10, "JOE", { "Oh. It's you. Were you following me?", "Kidding. Mostly. You going to the show tonight?", "I set a high score on Hounds and somebody unplugged it.", "That's not a coincidence. Think about it." },
        .q = "SO WHAT DO YOU WANT?", .opt = { "TO HANG OUT", "ABOUT THE UNPLUGGING", "NOTHING. JUST SAYING HI" },
        .reply = { "He looks at the ground, then says fine. After the show.", "He has a list. He will not show you the list yet.", "He nods once. That is a lot, from Joe." },
        .fr = { 2, 1, 1 }, .fs = 3, .work = 3, .home = 4, .sched = 1, .w0 = 12, .w1 = 20,
        .friend = { "Joe says your name is not on the list. He says it like a gift.", "He shows you the list. It is one name, and it is not yours." }, .pers = P_SLY},
    { 100, -8, -6, "MEREDITH", { "No way! Can I get a picture after the show?", "I drove from Tacoma for this.", "My sister says indie shows are where it's at now. She was right.", "I have a sign. It says your name. I made it in the car." },
        .q = "WHO SHOULD I WATCH TONIGHT?", .opt = { "THE SNAKE", "ME", "THE FARM BOY" },
        .reply = { "She boos Viper with her whole chest, then asks if that was too loud.", "She goes red and says she already watches you. That is why she came.", "She says Steve is the only honest man on the card, and she can prove it." },
        .fr = { 2, 2, 1 }, .fs = 28, .work = -1, .fem = 1, .looki = 2,
        .friend = { "Meredith says she has never had a friend who was on the poster before.", "She admits she practises talking to you in the car. Then she goes pink." }, .pers = P_NERVOUS},
    { 101, -26, -6, "TROY", { "I heard on a wrestling podcast this place is the real deal.", "They said indie shows are where it's at now.", "I drove three hours and the parking is a field. Ten out of ten.", "" },
        .q = "FIRST SHOW?", .opt = { "FIRST OF MANY", "I WRESTLE ON IT", "JUST HERE FOR THE BEER" },
        .reply = { "He says he will be back every month, and writes it in his phone.", "He sits up straight and says he knew it. He did not know it.", "He says the beer is warm and he is still happy. That is the review." },
        .fr = { 2, 2, 1 }, .fs = 29, .work = -1, .looki = 3,
        .friend = { "Troy says this town is the only place he does not have to explain himself.", "He tells you about the podcast. Twice. You let him." }, .pers = P_TALKATIVE},
    { 102, 4, 6, "SANDY", { "Viper stole my nachos last week. Allegedly.", "Somebody beat him for me, okay?", "I am not saying it was you. I am saying I would buy the shirt.", "" },
        .q = "DO YOU THINK HE DID IT?", .opt = { "HE DID IT", "ASK HIM YOURSELF", "I'LL WIN IT BACK" },
        .reply = { "She says thank you, and means it more than the nachos cost.", "She says she tried. He signed a napkin and walked off.", "She says if you win she will hold the belt over her head. Both arms." },
        .fr = { 2, 1, 2 }, .fs = 30, .work = -1, .fem = 1, .looki = 4,
        .friend = { "Sandy says she has watched every match you have had. Twice.", "She tells you the nachos were not the point. The point was somebody noticing." }, .pers = P_WARM},
    { 103, -12, 8, "KEVIN", { "Quick Mart's got two-for-one hot dogs tonight.", "Ringside seats smell like mustard. Worth it.", "My dad used to take me to shows in the eighties. Same building, new roof.", "" },
        .q = "YOU WANT ONE?", .opt = { "I'LL TAKE A HOT DOG", "TWO, AND ONE IS YOURS", "NOT BEFORE THE MATCH" },
        .reply = { "He hands you one and refuses the dollar. It is a good hot dog.", "He takes the second one and stands there grinning like a kid.", "He says that is professional, and he means it as a compliment." },
        .fr = { 2, 2, 1 }, .fs = 31, .work = -1, .looki = 5,
        .friend = { "Kevin says he has been coming here since before you were booked. He is glad it is you.", "He tells you his dad's name, and the year, and the match. You listen to all of it." }, .pers = P_CHEERFUL},
    { 104, 30, 8, "PAT", { "Bus to the plaza comes every ten minutes. Goodwill, the buffet, Shawn's.", "The farm truck's on the west end if you want Moonlight Holler.", "I drive it some nights. Nobody tips the driver.", "" },
        .q = "NEED A RIDE?", .opt = { "MAYBE LATER", "WHAT IS THE FARE", "NICE BUS" },
        .reply = { "He says he will be at the shelter, and he is always there.", "He says a dollar, or a story. He prefers the story.", "He says it is the same bus since '98. He says it proudly." },
        .fr = { 1, 2, 2 }, .fs = 32, .work = -1,
        .friend = { "Pat says you are the only passenger who says hello to the bus.", "He tells you where he grew up, and then he is quiet for a while, and that is fine." }, .pers = P_DEADPAN},
    { C_SLOT3, -22, 8, "DAISY", { "I took the diner shift. Six till two, then I train.", "Crossroads Diner, right there. The pie is better than the coffee.", "Cliff gave me a lock on Wednesday. A real one.", "" },
        .q = "HOW IS THE NEW JOB?", .opt = { "THE PIE IS GOOD", "I WATCHED YOUR MATCH", "NEED A TRAINING PARTNER" },
        .reply = { "She laughs and says ask for the peach one, not the cherry.", "She says she lost the finish but she will get it back.", "She says seven in the morning, and she is not joking." },
        .fr = { 2, 2, 2 }, .fs = 11, .fem = 1, .work = 8, .home = 6, .sched = 1, .w0 = 6, .w1 = 14,
        .friend = { "Daisy says the diner is fine but the mat is the only place she is herself.", "She tells you what Cliff said about her match. She makes you promise not to repeat it." }, .pers = P_PROUD},
    { C_SLOT1, -26, -6, "BMAC", { "You're the one Cliff keeps talking about. He talks about everybody.", "Nine years feeding eight hundred a day. Now I hit people. Better hours.", "The arena kitchen still calls me when the fryer dies.", "" },
        .q = "YOU EAT YET?", .opt = { "NOT YET", "WHAT IS GOOD", "I'M HERE TO TRAIN" },
        .reply = { "He points at the diner and says the meatloaf, and does not smile.", "He says the pie, and the coffee only if you are brave.", "He says the ring is open, and he will be in it." },
        .fr = { 2, 1, 2 }, .fs = 18, .work = 0, .home = 6, .sched = 1, .w0 = 8, .w1 = 16,
        .warm = "BMAC says you are welcome in his kitchen any time. He means the arena one.",
        .friend = { "BMAC saves you the good corner of the tray. Nobody else gets the corner.", "He says the kitchen would take you back tomorrow. He means the arena kitchen. He means both." }, .pers = P_GRUFF},
    { 105, -13, 8, "ROSIE", { "Don't stand in the door, hon, the cold gets in.", "Daisy's on the early shift. She's quick. Quicker than the last one.", "The coffee cake goes at ten. You did not hear that from me.", "" },
        .q = "WHAT'LL IT BE?", .opt = { "COFFEE", "WHAT IS FRESH", "I'M JUST PASSING" },
        .reply = { "She pours it without asking whether you want cream.", "She says the coffee cake, and then looks around before she says it.", "She says nobody passes this town. She has lived here forty years." },
        .fr = { 2, 2, 1 }, .fs = 33, .fem = 1, .looki = 9, .work = 8, .home = 6, .sched = 1, .w0 = 5, .w1 = 13,
        .friend = { "Rosie says the diner is quiet after two and she does not like it.", "She shows you the photo by the till. The diner, 1979, and her mother at the window." }, .pers = P_WARM},
    { C_SLOT11, -14, -6, "CORY", { "My father main evented this building in 1994. His poster is still in the lobby.", "People come over to tell me about him. Then they stay for me. That took a while.", "I am not him. I am getting used to that.", "" },
        .q = "WHAT IS IT LIKE, FOLLOWING HIM?", .opt = { "THE CROWD LOVES YOU", "YOU SHOULD WRESTLE YOUR OWN MATCH", "I NEVER SAW HIM WRESTLE" },
        .reply = { "He says they love the name. He is working on the rest of it.", "He says that is the plan, and says it like he has said it to a mirror.", "He says then watch me and we will both find out." },
        .fr = { 2, 2, 1 }, .fs = 24, .work = 0, .home = 6, .sched = 1, .w0 = 10, .w1 = 19,
        .friend = { "Cory says he stopped reading the crowd for his father's name.", "He says his own name out loud, and then laughs at himself, and then says it again." }, .pers = P_POLITE},
    { C_MONTE, 26, 8, "MONTE", { "Welcome to Walton Market. Carts is on your left. Regret is aisle nine.", "I buffed that floor so clean a fella saw his future in it. He did not care for it.", "I wrestle Thursdays. The Lord and the schedule permitting.", "" },
        .q = "GOOD DAY AT WALTON?", .opt = { "THE FLOOR IS CLEAN", "I'LL TAKE A CART", "SEEN THE CHAMPION?" },
        .reply = { "He beams. The buffer did that.", "He hands you one and says bring it back. Some do not.", "He laughs and pats your shoulder like you are old friends." },
        .fr = { 2, 2, 1 }, .fs = 51, .work = 5, .home = 6, .sched = 1, .w0 = 10, .w1 = 19,
        .friend = { "Monte says the floor buffer moves like a dance partner if you let it.", "He tells you what Georgia means when you say home. Then he asks about yours." }, .pers = P_CHEERFUL},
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
    { 100, -4, -8, "CODY", { "Oh. Hey. I'm on carts. Somebody rang the donation bell nine times.", "It was me. I was testing it.", "My girlfriend says I work too much. I work here.", "The baler ate a shoe. That is not a metaphor." },
        .q = "WHAT ARE YOU DOING?", .opt = { "CLEANING UP", "TESTING THE BELL", "ASKING ABOUT YOU" },
        .reply = { "He says carts go out, carts come back, and nobody ever says thank you.", "He rings it once, quietly, and looks around.", "He says thank you for asking. Nobody asks." },
        .fr = { 2, 1, 2 }, .fs = 34, .work = 2,
        .friend = { "Cody says the plaza is better when you come through. The carts agree, he says.", "He tells you the truth about the girlfriend. It takes a while and he does not cry." }, .pers = P_NERVOUS},
    { 101, 12, -8, "LENA", { "Shawn's has air hockey in the back. And those little Italian toys.", "My kid has five. The sixth one is ruining my life.", "You want one and a half pizza slices from Papa G's, this is the plaza.", "" },
        .q = "WHAT DO YOU MAKE OF THE PLAZA?", .opt = { "IT HAS EVERYTHING", "IT NEEDS A DINER", "I LIKE IT HERE" },
        .reply = { "She lists every unit by name. She does not have to think.", "She says a diner, and looks at you like you said it first.", "She says good. Somebody should. The plaza hears a lot of complaints." },
        .fr = { 2, 2, 1 }, .fs = 35, .work = -1, .fem = 1, .looki = 2,
        .friend = { "Lena says she is saving for the sixth toy herself. Do not tell her kid.", "She tells you which shop is closing in spring, and asks you not to say it to anyone." }, .pers = P_CHEERFUL},
    { 102, 22, -6, "GUS", { "Buffet's eight bucks. Wrestlers eat double.", "I saw the big Boston fella clear the crab rangoon. Twice.", "He apologised to the tray. Polite man.", "" },
        .q = "YOU EAT HERE OFTEN?", .opt = { "EVERY WEEK", "I JUST ATE", "TEACH ME" },
        .reply = { "He says Wednesday is the night. The trays come out hot twice on Wednesdays.", "He asks whether wrestlers have to make weight. He asks sincerely.", "He walks you through the whole line. Crab rangoon, then the lo mein, then the lo mein again." },
        .fr = { 2, 1, 2 }, .fs = 36, .work = -1, .looki = 5,
        .friend = { "Gus says the staff wave at him now. It took two years.", "He admits he could never wrestle. He says it as if admitting a great crime." }, .pers = P_WARM},
    { 103, -30, -6, "MARGE", { "Binmart restocks at noon. I've been here since six.", "Found a wrestling belt in there once. Paper plates. Still counts.", "You have to get in first. The door opens at ten. Nobody agrees on ten.", "" },
        .q = "FOUND ANYTHING GOOD?", .opt = { "A BELT STORY", "NOT YET", "WHY SO EARLY" },
        .reply = { "She retells it with gestures, and this time it is a real belt.", "She says come back Friday. Friday is three-dollar day.", "She says the early ones get the good boxes, and the boxes do not wait." },
        .fr = { 2, 1, 1 }, .fs = 37, .work = -1, .fem = 1, .looki = 4,
        .friend = { "Marge puts a tractor-shaped paperweight in your hand and refuses money.", "She says you are the only person who listens to the whole belt story. The whole thing." }, .pers = P_SHARP},
    { 104, -20, 2, "DALE", { "Daycare lets out at five. The kids all play wrestling now.", "Mine does the Forehead Tap on the dog.", "The dog has started tapping back. We are at the vet on Friday.", "" },
        .q = "HOW ARE THE KIDS?", .opt = { "THE DOG WILL BE FINE", "WHICH ONE IS YOURS", "KIDS ARE HONEST" },
        .reply = { "He says the dog is fine. The dog is a saint. The dog taps him now.", "He points at the smallest one, who is pretending to clothesline a bin.", "He says that is why he comes to the show. Nobody in a ring can lie." },
        .fr = { 2, 2, 1 }, .fs = 38, .work = -1,
        .friend = { "Dale says his kid asked whether you are a real wrestler. He said yes, twice.", "He asks you to show his daughter a hold. You do, and he takes a photo." }, .pers = P_WARM},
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
        .fr = { 2, 1, 2 }, .fs = 4, .fem = 1, .work = 0, .home = 1, .sched = 1, .w0 = 8, .w1 = 16,
        .friend = { "Rebecca says the farm looks after you if you let it. She is letting it.", "She shows you the guinea pig she named after Cliff, and makes you promise not to tell him." }, .pers = P_DEADPAN},
    { C_STEVE, -18, -10, "STEVE", { "Corn came in at half this year.", "Wrestling pays the feed bill. So does the Dirt Road Brawler cabinet, a quarter at a time.", "The truck runs. Mostly. The engine is better than the brakes.", "" },
        .q = "WANT TO SEE THE FARM?", .opt = { "I'D LIKE THAT", "MAYBE LATER", "HOW BAD WAS THE CORN" },
        .reply = { "He walks you to the fence and talks for an hour. It is the best hour of his month.", "He nods and says the greenhouse is warm the day it rains.", "Half. He says it twice, quietly, the second time." },
        .fr = { 2, 0, 1 }, .fs = 5, .work = 0, .home = 1, .sched = 1, .w0 = 6, .w1 = 15,
        .friend = { "Steve says you can borrow the truck. He says it before you ask.", "He admits he is proud of the ring in the barn. He built the posts himself." }, .pers = P_DEADPAN},
    { C_SLOT8, 10, 8, "YI", { "New in town. Everyone says that like it is a warning.", "I train at the gym and I work the farm. Both are honest.", "You are the first person to say hello twice.", "" },
        .q = "HOW IS THE FARM?", .opt = { "HARD WORK", "I COULD HELP", "I DON'T KNOW" },
        .reply = { "She says hard is not the same as bad.", "She says come by at six and brings two pairs of gloves.", "She says that is all right. Nobody knows at first." },
        .fr = { 2, 2, 1 }, .fs = 22, .fem = 1, .work = 0, .home = 1, .sched = 1, .w0 = 7, .w1 = 15,
        .warm = "YI says you are the first friend she made here. She counts you.",
        .friend = { "Yi says the town is starting to feel like a place she lives in, not a place she moved to.", "She teaches you the word for home in the language she thinks in. You get it wrong twice." }, .pers = P_TOUGH},
    { 102, 4, 4, "HANK", { "Best eggs in the county. Worst roads.", "That windmill's been turning since before the plaza was a plaza.", "I sold Steve his first corn seed. He still owes me a dollar.", "" },
        .q = "DO YOU KNOW EVERYONE HERE?", .opt = { "YOU SEEM TO", "TELL ME ABOUT STEVE", "I'M NEW" },
        .reply = { "He says at his age you either know everyone or you talk to the windmill.", "He tells you about a boy with a truck and no brakes. He says the brakes are still the problem.", "He says then he will start with the important bit: the eggs, and who has them." },
        .fr = { 2, 1, 2 }, .fs = 39, .work = -1, .looki = 5,
        .friend = { "Hank says the Holler looks after its own. He looks at you when he says it.", "He tells you where the best fishing is and makes you swear on the windmill." }, .pers = P_TALKATIVE},
};
// ---------------------------------------------------------------- The South Farm (opens when Steve's story is finished)
static const Bldg B_SF[] = {
    { -15, -22, -2, -12, 3.4f, fa_trailer_bin, 150, 108, 82, 0, "STEVE & REBECCA", K_ROOM, 11 },
    { 10, -24, 20, -15, 3.2f, fa_coop_bin, 172, 54, 40, 0, "CHICKEN COOP", K_ROOM, 12 },
};
static const Exit E_SF[] = { { 0, -32, "THE WOODEN GATE", "The track back to Lakewood. A: walk north through the gate.", 0, 0, 28 },
                             { 22, 22, "THE OLD WELL", "The bucket still comes up wet. Rebecca says that is the whole farm in one sentence.", 255, 0, 0 } };
static const NpcDef N_SF[] = {
    { C_STEVE, -8, -6, "STEVE", { "Coffee's on. It's always on. Rebecca says that's the whole farm in one sentence.", "We bought this piece after the last season. Corn in the north field, hens in the yard.", "Best eggs in the county. Worst road. Same as always.", "" },
        .q = "HOW IS THE NEW PLACE?", .opt = { "IT IS YOURS", "THE HENS SEEM HAPPY", "I COULD HELP OUT" },
        .reply = { "He says it out loud again, slowly, like he is checking the deed.", "He says the hens are the only ones here who never worry.", "He says the fence on the north side. Then he says thank you." },
        .fr = { 2, 2, 2 }, .fs = 5, .work = 1, .home = 0, .sched = 1, .w0 = 7, .w1 = 16,
        .friend = { "Steve says this is the first place that has ever been his. He says it quietly.", "He gives you a dozen eggs and will not take the money. The carton is still warm." }, .pers = P_DEADPAN},
    { C_REBECCA, -3, -3, "REBECCA", { "Welcome to the farm. Mind the hens. They own the place now.", "That trailer is brown and white because Steve painted it. Twice. Wrong both times.", "The garden's just tomatoes and peppers. And one sunflower with an attitude.", "" },
        .q = "HOW IS THE GARDEN?", .opt = { "THE SUNFLOWER IS WINNING", "GOOD TOMATOES", "CAN I HELP" },
        .reply = { "She says it has been winning since June and she has made peace with it.", "She puts three in your hands before you finish the sentence.", "She says the hens need feeding and hands you the bucket." },
        .fr = { 2, 2, 1 }, .fs = 4, .fem = 1, .work = 1, .home = 0, .sched = 1, .w0 = 7, .w1 = 13,
        .friend = { "Rebecca says you are the first guest who asked about the farm instead of the ring.", "She tells you what the farm means to her. It takes three sentences and none of them are about money." }, .pers = P_DEADPAN},
    { 102, 6, 4, "WES", { "The hens lay in the morning. The rooster does his talking at four.", "Rebecca's the boss out here. Steve thinks he is. It's cute.", "I do the fences. Every fence in this county leans on me.", "" },
        .q = "HARD WORK, FARMING?", .opt = { "HARDER THAN THE RING", "SAME AS THE RING", "I WOULD NOT KNOW" },
        .reply = { "He says the ring has a bell. The farm does not.", "He says both are about falling down and getting up before anyone sees.", "He says come back at six and you will know by lunch." },
        .fr = { 1, 2, 2 }, .fs = 40, .work = 1, .looki = 12,
        .friend = { "Wes says you are the only wrestler who has ever asked about the fences.", "He shows you the lean on the east fence like it is a family photograph." }, .pers = P_GRUFF},
    { 103, 14, 8, "HEN", { "Bawk.", "Bawk bawk.", "The hen tilts its head and looks at your boots.", "Bawk." },
        .q = "THE HEN IS LOOKING AT YOU", .opt = { "BAWK BACK", "OFFER A CRUMB", "STEP AWAY SLOWLY" },
        .reply = { "The hen answers. It is exactly the same sound. You feel you have reached an understanding.", "The hen takes the crumb and does not thank you. That is the deal.", "The hen follows you for six metres and then loses interest." },
        .fr = { 2, 2, 1 }, .fs = 41, .work = -1, .fem = 1, .looki = 11,
        .friend = { "The hen now walks beside you like a small, loud dog.", "The hen has started waiting by the gate at seven. Nobody believes you." }, .pers = P_QUIRK},
};
// ---------------------------------------------------------------- the second place at the end of each town road
static const Bldg B_R1[] = {
    { -32, -24, -12, -12, 4.5f, fa_truckstop_bin, 214, 190, 150, 0, "ROUTE 9 DINER", K_ROOM, 18 },
    { 6, -26, 20, -14, 4.2f, fa_gas_bin, 150, 150, 164, 0, "GAS AND GARAGE", K_ROOM, 21 },
    { 24, 12, 36, 22, 3.4f, fa_motel_bin, 150, 108, 82, 1, "MOTEL OFFICE", K_ROOM, 19 },
};
static const Exit E_R1[] = { { 0, 36, "THE ROAD OUT", "North runs to Ponyville. South runs back to Lakewood. Drive to either end of the road.", 0, -21, -5 } };
static const NpcDef N_R1[] = {
    { 100, -3, 4, "BIG RAY", { "Diesel is cheaper here than at the plaza.", "The diner does a chicken fried steak the size of a hubcap.", "I have been up since three. The coffee here is a legal requirement.", "" },
        .q = "WHERE ARE YOU HEADED?", .opt = { "PONYVILLE", "LAKEWOOD", "WHEREVER" },
        .reply = { "He says mind the club crowd and buy Mariah a hot dog.", "He says the south road will shake the fillings out of you.", "He says that is the only honest plan anyone has told him all week." },
        .fr = { 2, 1, 1 }, .fs = 6, .work = -1, .looki = 10,
        .friend = { "Big Ray says he stops here now even when he is not hauling. The pie is why.", "He tells you about the daughter in Tacoma. He shows you the photo before you ask." }, .pers = P_TALKATIVE},
    { 101, 6, 2, "JO", { "Your truck is fine. Your alignment is a rumour.", "That road north will shake the fillings out of you.", "I have fixed every truck in this town twice. The roads undo it.", "" },
        .q = "SHE HOLDS UP A WRENCH", .opt = { "FIX THE ALIGNMENT", "HOW MUCH", "I WALK EVERYWHERE" },
        .reply = { "Twenty minutes and a coffee. She will not take money for it.", "She says for a wrestler, free. For the guy who beat Viper, double free.", "She says good. The road is a liar anyway." },
        .fr = { 2, 1, 1 }, .fs = 7, .work = 1, .fem = 1, .looki = 11,
        .friend = { "Jo says the garage is the only place she can hear herself think.", "She lets you sit in the cab of the truck she is fixing. It smells like oil and radio." }, .pers = P_SHARP},
};
static const Bldg B_R2[] = {
    { -34, -22, -18, -10, 4.0f, fa_storage_bin, 190, 190, 196, 0, "STORAGE 1-12", K_ROOM, 22 },
    { 4, -24, 20, -12, 4.4f, fa_haul_bin, 120, 96, 74, 0, "HAUL YARD", K_ROOM, 23 },
};
static const Exit E_R2[] = { { 34, 4, "THE ROAD BACK", "East again to Prince Royal Plaza. Drive to either end of the road.", 1, -5, -6 } };
static const NpcDef N_R2[] = {
    { 102, -2, 2, "NORM", { "Twelve units. Eleven locks. One key, and I lost it.", "The Goodwill gets the good stuff. This yard gets the mattresses.", "I write everything down. The book is in my pocket. The pocket has a hole.", "" },
        .q = "DID YOU LOSE SOMETHING?", .opt = { "I LOST A KEY ONCE", "WHAT IS IN UNIT TWELVE", "JUST PASSING THROUGH" },
        .reply = { "He says they should start a club. He is serious.", "He says a belt. He says it too quickly, and then changes the subject.", "He writes that down as well, because he writes everything down." },
        .fr = { 2, 2, 0 }, .fs = 8, .work = 0, .looki = 10,
        .friend = { "Norm says he has started a page for things that are not lost, only resting.", "He admits the key was in his pocket the whole time. He is not sure how he feels about it." }, .pers = P_NERVOUS},
};
static const Bldg B_R3[] = {
    { -30, -26, -16, -14, 4.0f, fa_bait_bin, 172, 54, 40, 0, "BAIT AND TACKLE", K_ROOM, 24 },
    { 10, 8, 24, 20, 3.6f, fa_creekhouse_bin, 236, 230, 210, 1, "CREEK HOUSE", K_ROOM, 20 },
};
static const Exit E_R3[] = { { 0, -36, "THE ROAD BACK", "North to Moonlight Holler. Drive to either end of the road.", 2, 0, 26 } };
static const NpcDef N_R3[] = {
    { 102, -4, 2, "CAL", { "Creek is up. Bass do not care.", "The bridge is covered because the cows used it before the trucks did.", "I have fished this creek since I could hold a rod. It has never once said thank you.", "" },
        .q = "HAVE YOU EVER FISHED?", .opt = { "NEVER", "NOT SINCE I WAS A KID", "ONLY FOR TROUT" },
        .reply = { "He hands you a rod and says nobody starts at the end.", "He says that is the best answer there is, and hands you a rod.", "He nods once. Nobody lies about trout." },
        .fr = { 2, 2, 1 }, .fs = 9, .work = -1,
        .friend = { "Cal says the creek is the only thing in the county that keeps its word.", "He gives you his spare rod. He says it is a loan. You both know it is not." }, .pers = P_DEADPAN},
};
static const Bldg B_R4[] = {
    { -28, -26, -14, -14, 6.0f, fa_haybarn_bin, 160, 60, 44, 0, "HAY BARN", K_ROOM, 27 },
    { 12, -24, 22, -14, 3.2f, fa_silo_bin, 172, 54, 40, 0, "SILO SHED", K_ROOM, 28 },
};
static const Exit E_R4[] = { { 0, -36, "THE FARM GATE", "South to the South Farm. Drive to either end of the road.", 3, 0, -28 } };
static const NpcDef N_R4[] = {
    { C_REBECCA, 2, 4, "REBECCA", { "This is the far field. The hens will not come out here.", "Good hay year. Bad road year. Same as always.", "The hay barn keeps the winter. Everything else keeps the hay barn.", "" },
        .q = "WHAT IS ALL THIS FOR?", .opt = { "THE ANIMALS", "THE WINTER", "YOU TELL ME" },
        .reply = { "She says hay is the whole year written down in one stack.", "She says if the stack is good, the winter is short. That is the arithmetic.", "She walks you through it: the seed, the seed money, and the three good weeks." },
        .fr = { 2, 2, 2 }, .fs = 4, .fem = 1, .work = 0, .home = 0, .sched = 1, .w0 = 6, .w1 = 14,
        .friend = { "Rebecca says the far field is where she goes when the town gets loud.", "She shows you the stack she built alone. She does not say it was alone." }, .pers = P_DEADPAN},
};
// ---------------------------------------------------------------- Ponyville, the next town over
static const Bldg B_PV[] = {
    { -34, -14, -20, -2, 5.5f, fa_pal_bin, 66, 28, 58, 0, "THE PALOMINO", K_ROOM, 13 },
    { -16, -14, -6, -2, 4.0f, fa_belts_bin, 206, 176, 96, 0, "HEMAVATI'S BELTS", K_ROOM, 14 },
    { 6, -16, 22, -4, 4.6f, fa_janice_bin, 216, 196, 168, 0, "JANICE'S HOUSE", K_ROOM, 15 },
    { 26, -14, 36, -4, 3.6f, fa_motel2_bin, 150, 108, 82, 0, "PONYVILLE MOTEL", K_ROOM, 19 },
    { 20, 12, 36, 24, 4.0f, fa_pawn_bin, 120, 96, 74, 1, "PAWN AND PAWN", K_ROOM, 25 },
};
static const Exit E_PV[] = { { -18, 30, "NIGHT BUS", "The night bus back to Lakewood. A: ride it.", 0, 0, 26 },
                             { -27, 2, "THE ALLEY", "The stage door, a bouncer, and a sign that says NO WRESTLERS AFTER TWO.", 255, 0, 0 } };
static const NpcDef N_PV[] = {
    { 105, 14, 2, "JANICE", { "Oh my god. Oh my GOD. You're a wrestler. You're in ICW.",
        "I have every programme since 1994. Every one. I keep them in the dry.", "I don't want anything. A picture is plenty. Really.", "" },
        "WHAT DO YOU THINK OF HER WALL", { "BEST WALL I'VE EVER SEEN", "YOU COULD OPEN A MUSEUM", "I CAME TO SEE YOU" },
        { "She goes pink to the ears and writes it down.", "She writes MUSEUM on her hand and underlines it twice.", "She says it back to you slowly, like she is learning the words." },
        { 2, 1, 2 }, 1, .fs = 46, .fem = 1, .work = 0, .home = 2, .sched = 1, .w0 = 18, .w1 = 23,
        .friend = { "Janice says she has never had a wrestler ask her a question back.", "She shows you the programme from her first show. It has her mother's writing in the margin." }, .pers = P_FLIRTY},
    { 106, -11, 2, "HEMAVATI", { "Mind the leather. It is older than you and worth more.", "I make the belts. The gold is real. The stories are better.",
        "Every champion since '94 wore something I cut and stitched myself.", "" },
        "SHE LOOKS UP FROM THE BENCH", { "SHOW ME HOW IT IS MADE", "WHO IS THE NEXT CHAMPION", "YOU SHOULD WEAR ONE" },
        { "So she does: rivets, dye, brass. An afternoon is gone.", "She says not yet, and taps the empty hook on the wall.", "She laughs and says she only makes them. She does not wear them." },
        { 2, 1, 2 }, 2, .fs = 47, .fem = 1, .work = 1, .home = 3, .sched = 1, .w0 = 9, .w1 = 19,
        .friend = { "Hemavati says the shop is quiet and she likes it that way. Mostly.", "She lets you hold the buckle that has not been sold. It weighs more than you expected." }, .pers = P_PROUD},
    { 107, -30, 0, "MARIAH", { "You're the wrestler, right? I dance here Saturdays. The rest of the week I'm a person.",
        "Half this club came to the arena for the last show. The other half is still in here.", "You look like you're going to say something stupid. Go ahead.", "" },
        "SHE WAITS FOR IT", { "YOU WERE THE BEST THING I SAW", "I CAME TO SEE YOU DANCE", "I'D RATHER JUST TALK" },
        { "She covers her face with both hands, then checks whether you meant it.", "She says the next song is hers. Come inside the Palomino and pick her at the red private room curtain.", "She says that is the first time anyone here asked for that." },
        { 2, 1, 2 }, 3, .fs = 48, .fem = 1, .work = 0, .home = 3, .sched = 1, .w0 = 19, .w1 = 23,
        .friend = { "Mariah says the club is a job and the town is a life, and most people mix them up.", "She tells you what she wanted to be before the stage. It is not what you guessed." }, .pers = P_FLIRTY},
    { C_SLOT7, 18, 2, "VICTOR", { "You are the wrestler. I am the man with two degrees and one bad knee.", "The eighteenth century had better politics and worse medicine.", "I do not drink. I critique.", "" },
        .q = "DO YOU READ?", .opt = { "SOMETIMES", "WHAT SHOULD I READ", "NOT REALLY" },
        .reply = { "He says that is more than most, and means it.", "He names a book about a war and a book about a farm. Both are short.", "He says honesty is rare, and writes it down." },
        .fr = { 2, 2, 1 }, .fs = 21, .work = 4, .home = 3, .sched = 1, .w0 = 11, .w1 = 19,
        .warm = "VICTOR says you are the only person here who listens. He has checked.",
        .friend = { "Victor says the town reads less than it should and you read more than you let on.", "He lends you the book about the farm. He wants it back. He will ask." }, .pers = P_SHARP},
    { 100, -22, 2, "DOORMAN", { "Two drink minimum. Or one drink and a good story.", "The bouncer's out tonight. I'm the bouncer. I'm also the coat check.", "Mariah goes on in ten. She is the only reason half of them are here.", "" },
        "HE ASKS WHAT YOU WANT", { "A TABLE FOR ONE", "WHERE IS THE STAGE", "JUST PASSING THROUGH" },
        { "He points at the good table by the stage, then says it is taken.", "Through the red door. Mind the step.", "Nobody just passes through Ponyville, he says." }, { 1, 1, 0 }, .fs = 10, .work = 0,
        .friend = { "The doorman waves you past the line now. He does not make it a thing.", "He tells you who is trouble in the club, and it is a shorter list than you thought." }, .pers = P_TOUGH},
    { 101, 2, 6, "TINA", { "The diner across the road is open all night. Half the club eats there at three.", "Mariah does the early number and then sits at the counter. She tips too much.", "I work the door and the phone and the hat check. The pay is one wage.", "" },
        .q = "LONG NIGHT?", .opt = { "I'M NOT WORKING", "WHO EATS AT THREE", "YOU SHOULD SIT DOWN" },
        .reply = { "She says everybody here is working. She says it without heat.", "She names four wrestlers and one judge. The judge is the worst.", "She says she sits down at four, and then looks at the clock." },
        .fr = { 2, 1, 2 }, .fs = 49, .work = 0, .fem = 1, .looki = 11,
        .friend = { "Tina says she has your table ready before you walk in. Nobody else gets a table.", "She tells you the club is closing in the spring and swears you to silence." }, .pers = P_DEADPAN},
    { 102, 26, 8, "SAL", { "Buying and selling. Mostly selling.", "A fella sold me a championship belt last month. Wouldn't look me in the eye.", "I gave him a fair price. He took it and left the case open.", "" },
        .q = "WHO SOLD YOU THE BELT?", .opt = { "A THIEF", "A WRESTLER", "I DON'T WANT TO KNOW" },
        .reply = { "He says a man in a white mask. He says it like it is a normal Tuesday.", "He says a wrestler with nothing left and a bus ticket. That is worse.", "He says that is wise. He sells wisdom too. Five dollars." },
        .fr = { 2, 2, 1 }, .fs = 50, .work = 4, .looki = 10,
        .friend = { "Sal says the shop would be quiet without you coming in to argue about prices.", "He shows you the belt in the back. He is keeping it until the right person comes in." }, .pers = P_SLY},
    { C_SLOT9, 12, -3, "MANY", { "MANY MASKS! The mask is not merchandise. The mask is the man.", "In Mexico City they sell the mask at the door. Here they sell posters. I like the posters.", "A famous man walks into a small town and the town gets bigger. That is the job.", "" },
        .q = "DO YOU EVER TAKE THE MASK OFF?", .opt = { "NEVER", "AT HOME, SURELY", "I WOULD NOT ASK THAT" },
        .reply = { "He says never, and the whole street seems to agree with him.", "He says at home there is a door, and behind the door is a man, and that is enough.", "He puts a hand on your shoulder and says that is the right answer." },
        .fr = { 2, 1, 2 }, .fs = 25, .work = 0, .home = 3, .sched = 1, .w0 = 20, .w1 = 23,
        .friend = { "MANY says you carry the mask well for a man with no mask.", "He shows you the inside of the mask, where his father wrote a word. He does not translate it." }, .pers = P_PROUD},
    { C_SLOT12, -6, 4, "RONDA", { "You are the wrestler. I dance here. Fridays and Saturdays, the late number.", "Half this room came for the show. The other half came because somebody told them about the show.", "I do one number and the whole town knows my name. Try doing that in a ring.", "" },
        .q = "DOES IT BOTHER YOU?", .opt = { "THE TOWN TALKS", "YOU COULD WRESTLE", "I CAME TO SEE YOU DANCE" },
        .reply = { "She says the town always talks, and the town pays the cover charge.", "She says she has thought about it. She has thought about it a lot.", "She smiles and says then sit where you can see, and do not blink." },
        .fr = { 2, 2, 2 }, .fs = 26, .fem = 1, .work = 0, .home = 3, .sched = 1, .w0 = 19, .w1 = 23,
        .friend = { "Ronda says the ring and the stage are the same thing with different lighting.", "She asks you to watch her number once with a wrestler's eye. You do, and she listens." }, .pers = P_FLIRTY},
};
// ---------------------------------------------------------------- The Blocks (east of Lakewood) and West End (west)
static const Bldg B_BK[] = {
    { -34, -34, -18, -16, 7.0f, fa_apts_bin, 214, 206, 196, 0, "BLOCK 7 APARTMENTS", K_ROOM, 16 },
    { -10, -32, 4, -16, 4.4f, fa_quickmart_bin, 222, 218, 206, 0, "CORNER STORE", K_ROOM, 0 },
    { 10, -30, 26, -14, 4.6f, fa_garage_bin, 150, 150, 158, 0, "BODY SHOP", K_ROOM, 21 },
    { 30, -26, 38, -14, 3.8f, fa_laundry_bin, 120, 96, 74, 0, "WASH AND DRY", K_ROOM, 26 },
    { -34, 16, -16, 32, 4.2f, fa_house2_bin, 170, 180, 168, 1, "MAPLE ST HOUSES", K_ROOM, 20 },
    { 0, 18, 14, 32, 4.0f, fa_diner2_bin, 210, 90, 70, 1, "THE BLOCKS DINER", K_ROOM, 18 },
    { 18, 16, 32, 30, 4.0f, fa_house3_bin, 236, 230, 210, 1, "HOUSE 12", K_ROOM, 20 },
};
static const Exit E_BK[] = { { -36, -5, "THE ROAD WEST", "West again to the Lakewood crossroads. A: walk it.", 0, 33, -5.5f },
                             { 8, 6, "THE BUS SHELTER", "Route 12 comes through at six and never comes back. Somebody painted a belt on the glass.", 255, 0, 0 } };
static const NpcDef N_BK[] = {
    { C_SLOT5, -6, 6, "CARMEN", { "I moved into Block 7 last month. Best view of a parking lot in the county.", "Laundromat's honest work. Nobody steals your socks when you're folding them.", "You should come by the diner after. I know the cook.", "" },
        .q = "DO YOU LIKE IT HERE?", .opt = { "BLOCK 7 SEEMS QUIET", "WHAT DO YOU DO ALL DAY", "I COULD VISIT" },
        .reply = { "She says quiet is a compliment in this town, and it is.", "She folds shirts for the store and trains at the gym. Both pay.", "She says the diner, seven, and she will leave the door light on." },
        .fr = { 2, 2, 2 }, .fs = 12, .fem = 1, .work = 3, .home = 0, .sched = 1, .w0 = 8, .w1 = 16,
        .friend = { "Carmen says the laundromat has the best gossip and the worst chairs.", "She shows you her flat. One chair, two cups, and a view of the lot she actually likes." }, .pers = P_CHEERFUL},
    { C_SLOT2, 12, 6, "COACH", { "You're standing on my line. That's a cone. That's a line.", "I coached high school football for nineteen years. Then I found this.", "Every match is a game plan. Most of them are bad.", "" },
        .q = "YOU WANT A DRILL?", .opt = { "SURE", "WHAT IS THE PLAN", "I'M GOOD" },
        .reply = { "He runs you through a warm-up that nearly kills you, then says again.", "He draws a play on a napkin. It is a clothesline.", "He says everybody's good until the third round." },
        .fr = { 2, 1, 2 }, .fs = 19, .work = 1, .home = 0, .sched = 1, .w0 = 9, .w1 = 17,
        .warm = "COACH says you have improved. From him, that is a parade.",
        .friend = { "Coach says you listen, which is more than the last four did.", "He tells you why he stopped coaching football. It is not a happy story and he tells it straight." }, .pers = P_GRUFF},
    { 106, 20, 6, "ARTIE", { "We got a diner. A real one. I have not cooked at home since.", "The body shop does the best work and the worst paperwork.", "Block 7 has a waiting list and a broken buzzer. Call early.", "" },
        .q = "YOU LIKE THE STREET?", .opt = { "IT IS GROWING ON ME", "HOW ARE THE APARTMENTS", "JUST LOOKING" },
        .reply = { "He says it grows on everybody. That is what a street does.", "He says Block 7 has a waiting list and a broken buzzer. Call early.", "He nods and goes back to his paper." },
        .fr = { 2, 1, 0 }, .fs = 13, .looki = 10, .work = 1, .home = 5, .sched = 1, .w0 = 9, .w1 = 17,
        .friend = { "Artie says he reads the whole paper now, because there is finally something in it.", "He tells you the street's whole history in ten minutes. You only ask once." }, .pers = P_TALKATIVE},
    { C_SLOT10, 4, 6, "TAMMI", { "I bought the corner unit. Cash. The lawyer said not to say that out loud.", "Money is not a personality. I am working on the personality.", "The diner here is better than the one I grew up eating in. Do not tell my mother.", "" },
        .q = "WHAT DO YOU DO ALL DAY?", .opt = { "NOTHING, APPARENTLY", "BUY SOMETHING", "TRAIN WITH ME" },
        .reply = { "She laughs and says she is very good at it.", "She says she already owns the building, so buy the coffee.", "She says she will be at the gym at six, and she is not joking." },
        .fr = { 1, 2, 2 }, .fs = 27, .fem = 1, .work = 0, .home = 0, .sched = 1, .w0 = 11, .w1 = 18,
        .friend = { "Tammi says she has never had a friend who did not know what she was worth.", "She tells you about the trust fund and the brother, and then she stops, and you let her stop." }, .pers = P_PROUD},
    { 107, -24, 6, "MECHANIC", { "You want the alignment done, come before nine. After nine I am under a truck.", "That corner store has the only ice in the county that does not taste like a freezer.", "The diner hires in cold weather. I fix their van every winter.", "" },
        .q = "SOMETHING WRONG WITH THE RIDE?", .opt = { "JUST SAYING HI", "WHOSE TRUCK IS THAT", "I NEED WORK" },
        .reply = { "She says hi, and gets back under the truck.", "She says the red one has been on blocks since '96. Nobody claims it.", "She says start at the diner, they hire in cold weather." },
        .fr = { 1, 2, 1 }, .fs = 14, .fem = 1, .looki = 11, .work = 2, .home = 0, .sched = 1, .w0 = 7, .w1 = 18,
        .friend = { "She says you are the first person to talk to her over the truck instead of around it.", "She lets you hold the torch while she welds. She says do not blink. You blink." }, .pers = P_GRUFF},
};
static const Bldg B_WE[] = {
    { -36, -34, -20, -16, 7.0f, fa_apts2_bin, 208, 196, 176, 0, "WEST END APTS", K_ROOM, 16 },
    { -14, -32, 0, -16, 4.4f, fa_quickmart_bin, 200, 210, 190, 0, "BUDGET MART", K_ROOM, 0 },
    { 6, -30, 20, -16, 4.2f, fa_diner3_bin, 210, 90, 70, 0, "THE WEST END DINER", K_ROOM, 18 },
    { 26, -26, 38, -16, 4.0f, fa_garage2_bin, 150, 150, 164, 0, "GARAGE", K_ROOM, 21 },
    { -34, 16, -14, 32, 4.2f, fa_house_bin, 170, 180, 168, 1, "CALDER HOUSES", K_ROOM, 20 },
    { -6, 18, 6, 32, 3.8f, fa_house4_bin, 228, 214, 190, 1, "HOUSE 9", K_ROOM, 20 },
    { 12, 16, 26, 30, 4.4f, fa_laundry2_bin, 120, 96, 74, 1, "THE WEST END LAUNDRY", K_ROOM, 26 },
};
static const Exit E_WE[] = { { 36, -5, "THE ROAD EAST", "East again to the Lakewood crossroads. A: walk it.", 0, -33, -5.5f },
                             { -8, 6, "THE BUS SHELTER", "The westbound shelter. The timetable is a poster for a show from 1997.", 255, 0, 0 } };
static const NpcDef N_WE[] = {
    { C_SLOT6, -4, 6, "MISTY", { "West End is the quiet one. You can hear the diner from the top of the street.", "I teach at the gym Tuesdays and Thursdays. The rest of the week I am here.", "My neighbour's cat runs this block and knows it.", "" },
        .q = "WHAT IS THERE TO DO HERE?", .opt = { "IT IS QUIET", "YOU TEACH AT THE GYM", "SHOW ME THE STREET" },
        .reply = { "She says quiet people find the good coffee. The diner has it.", "She says she will put you through a warm-up if you turn up, and she means it.", "She walks you to the corner and points out who lives where. It takes an hour." },
        .fr = { 2, 2, 2 }, .fs = 15, .fem = 1, .work = 2, .home = 0, .sched = 1, .w0 = 9, .w1 = 15,
        .friend = { "Misty says the street is a street because people stop on it. You stop on it.", "She tells you the cat's real name, and the four names the street calls it." }, .pers = P_FLIRTY},
    { C_SLOT4, 8, 6, "NICK", { "You're in my light. I'm kidding. There is no light.", "I fix phones in the day and break people at night. Balance.", "Chicago was loud. This town is loud in a different way.", "" },
        .q = "WHAT DO YOU WANT?", .opt = { "JUST SAYING HI", "FIX MY PHONE", "TALK ABOUT CHICAGO" },
        .reply = { "He nods, which from Nick is a speech.", "He says bring it by the shop, and do not drop it again.", "He talks for an hour and does not blink once." },
        .fr = { 1, 2, 2 }, .fs = 20, .work = 3, .home = 0, .sched = 1, .w0 = 10, .w1 = 18,
        .warm = "NICK says the town is better with you in it. Then he checks if anyone heard.",
        .friend = { "Nick says the phone shop is the only quiet room he has.", "He tells you why he left Chicago. He tells it in four sentences and then fixes your phone." }, .pers = P_GRUFF},
    { 108, -22, 6, "VERA", { "Rent's due Fridays. It has been Fridays since my mother had the building.", "Apartment's empty on the top floor. One bed, one window, one very good radiator.", "The top floor will still be there next week. It will not.", "" },
        .q = "LOOKING FOR A PLACE?", .opt = { "WHAT IS THE RENT", "IS IT TRUE ABOUT THE RADIATOR", "NOT TODAY" },
        .reply = { "Fifty a week, and it comes off the deposit. She says it like a dare.", "She says it ticks, and the ticking is the best part.", "She says the top floor will still be there next week, and it is not." },
        .fr = { 2, 2, 0 }, .fs = 16, .fem = 1, .looki = 9, .work = 0, .home = 0, .sched = 1, .w0 = 9, .w1 = 17,
        .friend = { "Vera says the building keeps her busy and the tenants keep her honest.", "She shows you the rent book her mother started. Your name is in her handwriting now." }, .pers = P_SHARP},
    { 109, 12, 6, "FLORA", { "Diner opens at six. Do not sit in the booth by the window unless you want to hear everything.", "The gym across the road is loud all day and I still hear the diner bell over it.", "Coffee is a meal if you stand up after. That is the rule.", "" },
        .q = "YOU EATING?", .opt = { "WHAT IS GOOD", "COFFEE ONLY", "I ALREADY ATE" },
        .reply = { "She says the meatloaf and does not smile, because it is not a joke.", "She says coffee is a meal if you stand up after.", "She says good, then. She means it." },
        .fr = { 2, 1, 0 }, .fs = 17, .fem = 1, .looki = 11, .work = 2, .home = 0, .sched = 1, .w0 = 5, .w1 = 14,
        .friend = { "Flora says the diner is hers on paper and the town's in practice.", "She tells you which regular is not paying, and asks you not to say anything to him." }, .pers = P_DEADPAN},
};
