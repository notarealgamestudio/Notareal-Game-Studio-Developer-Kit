// MEMPHIS SIGIL: NORTH MEMPHIS - the open world.
// Four real North Memphis districts, built from the ICW town code:
//   SMOKEY CITY (the main crossroads), FRAYSER, RALEIGH and HYDE PARK.
// Every sign, door, person and line is meant to feel like an old, poor, haunted North Memphis block:
// boarded windows, dead streetlights, red light under a studio door. The 1990s tape stories the people
// tell are real history (Three 6 Mafia's DJs, Tommy Wright III, Children of the Corn, Evil Pimp); the
// crews, the killings and the curse are original fiction.
//
// Street life comes from mid-1990s Memphis reporting: Mr. Z's and car-stereo shops selling dub tapes,
// K97 / WDIA on the radio, the 1993 county resolution against gangsta rap, the buck jump / gangsta walk
// at Crystal Palace, the Friday cruise down Frayser Boulevard (Wendy's to McDonald's), the closed
// Firestone and International Harvester plants, white MPD cars with the blue and gold stripe and 911 on
// the fender, the Summer Youth jobs drive, Gooch Park and the Hollywood library and clinic, the Thomas
// Street barbershops and hot-wings stands, the anti-drug marches, and the 1996 plan to tear down the
// projects. NPC `act`: 0 walks, 1 jook / buck jump dancing, 2 crouched at the dice crate, 3 leaning,
// 4 Miami bounce dancing, 5 reggaeton / perreo dancing, 6 street hooker (A buys a $40 date: HP full, FEAR up;
// two dates build trust, a trusted girl starts the pimping quest, up to 5 more girls join the crew and earn cash).
// Included by world.c after the Bldg / Exit / NpcDef types.
#define NDIST 7
#include "bo_kblk_bin.h"
#include "fa_sigil_bin.h"
#include "fa_crypt_bin.h"
#include "fa_liquor_bin.h"
#include "fa_tapes_bin.h"
#include "fa_tapelab_bin.h"
#include "fa_barber_bin.h"
#include "fa_bbq_bin.h"
#include "fa_church_bin.h"
#include "fa_quickmart_bin.h"
#include "fa_house_bin.h"
#include "fa_house2_bin.h"
#include "fa_apts_bin.h"
#include "fa_apts2_bin.h"
#include "fa_motel_bin.h"
#include "fa_pawn_bin.h"
#include "fa_laundry_bin.h"
#include "fa_crystal_bin.h"
#include "fa_palomino_bin.h"
#include "fa_dice_bin.h"
#include "fa_poker_bin.h"
#include "fa_juke_bin.h"
#include "fa_rmarket_bin.h"
#include "fa_rtapes_bin.h"
#include "fa_htapes_bin.h"
#include "fa_river_bin.h"
#include "fa_cmarket_bin.h"
#include "fa_garage_bin.h"
#include "fa_corners_bin.h"
#include "fa_whtapes_bin.h"
#include "fa_docks_bin.h"
#include "fa_warehouse_bin.h"
#include "fa_pyramid_bin.h"

// ---------------------------------------------------------------- 0: SMOKEY CITY
// North Memphis, between Jackson and Chelsea, from Manassas to Watkins. Church to the north-west, record shop
// and the Crypt Studio to the north-east, the always-open TAPE LAB beside the corner store, boarded house,
// liquor store and flats on the south side.
// Every building on the block opens: SIGIL RECORDS sells dubs and studio gear, the TAPE LAB and the
// CRYPT STUDIO are the music rooms, the CORNER STORE buys dubs at the counter and sells hot plates.
static const Bldg B_HW[] = {
    { 8, -22, 24, -10, 5.0f, fa_sigil_bin, 44, 38, 50, 0, "SIGIL RECORDS", K_SHOP, 1 },
    { 27, -22, 38, -10, 4.5f, fa_crypt_bin, 34, 30, 40, 0, "CRYPT STUDIO", K_STUDIO, 0 },
    { -24, 12, -6, 24, 4.5f, fa_quickmart_bin, 58, 54, 62, 1, "CORNER STORE", K_SHOP, 0 },
    { -38, 12, -26, 26, 4.5f, fa_tapelab_bin, 34, 30, 40, 1, "TAPE LAB", K_STUDIO, 0 },
    { -24, -24, -8, -10, 5.0f, fa_crystal_bin, 72, 30, 78, 0, "CRYSTAL PALACE", K_ROOM, 30 },
};
static const Exit E_HW[] = {
    { 0, -36, "RALEIGH", "The road north runs up to Raleigh. A: walk it.", 2, 0, 33 },
    { 0, 36, "FRAYSER", "The road south runs down to Frayser. A: walk it.", 1, 0, -33 },
    { -36, 0, "HYDE PARK", "The road west drops to Hyde Park and the river. A: walk it.", 3, 33, 0 },
};
static const NpcDef N_HW[] = {
    { 105, -12, -6.4, "DEACON", { "Evening, child. Jackson and Chelsea used to hum on a Friday night. Now only the church does.", "The Firestone plant gone, the Harvester plant gone. Folks used to walk to work. Now they walk to the bus.", "They cut the lights again. We had a march down Jackson in the spring. People still come out.", "You hear the bass from under the record shop? That is not a song. That is a door." },
        .q = "WHAT DO YOU SEE OUT HERE?", .opt = { "ONLY THE DARK", "THE LIGHT IN THE BASEMENT", "THE DOGS" },
        .reply = { "He nods. \"The dark is patient. That is all it is.\"", "He leans on his stick and says, \"Something down there is still mixing.\"", "He says the dogs only bark at people who have already been chosen. Then he smiles." },
        .fr = { 2, 2, 1 }, .fs = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Deacon says he used to press records in this block, before the label burned.", "He gives you a cracked cassette and says it plays something that was never recorded." }, .pers = P_WARM },
    { 106, 12, -6.4, "MEL", { "You buying or you just standing by the door all night?", "Mr. Z's on the strip sold more tapes than records. Beepers, alarms, car stereos, dub tapes out the trunk.",         "Before DJ Paul and Juicy J there was DJ Spanish Fly. Paul was a DJ up here too, before he grabbed the mic when his friends got locked up.", "They cut scary records because they loved scary movies. Halloween. Friday the 13th. You can hear it." },
        .q = "WHAT ARE YOU AFTER?", .opt = { "A RECORD", "A TAPE", "A WAY IN" },
        .reply = { "He taps the sagging shutter. \"Shop is closed. Forever, if you ask the landlord.\"", "He grins and says, \"Everybody on this block has a dub. Most of them are only a stereo and a lot of hiss.\"", "He leans in. \"Try the studio door. Bring your own music. He does not take requests.\"" },
        .fr = { 2, 1, 2 }, .fs = 2, .work = -1, .home = -1, .sched = 0,
        .friend = { "Mel says a sealed dub is only a sealed dub. He still sells them as cursed on the side.", "He tells you he sleeps on the roof of the record store to hear the music through the vents." }, .pers = P_SLY },
    { 107, -11, 10, "LUCY", { "I been in Smokey City forty years. It was a neighbourhood before it was a warning.", "Smokey City runs from Manassas to Watkins, Jackson to Chelsea. Ask anybody older and they will draw it for you.", "The corner store sells milk that expires the day before you buy it.",         "Folks say the county told the radio to quit playing the rap. It only made the tapes sell faster." },
        .q = "YOU NEW AROUND HERE?", .opt = { "I AM PASSING THROUGH", "WHO LIVES IN THAT HOUSE", "WHAT HAPPENED HERE" },
        .reply = { "She laughs. \"Nobody passes through. They just stay a little longer each night.\"", "She looks at the curtain. The curtain looks back. \"Nobody. Not anymore.\"", "\"Plants closed. Labels left. The ones who stayed started making their own music. Then the night started playing it back.\"" },
        .fr = { 2, 2, 2 }, .fs = 3, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Lucy says her late husband's voice is on a tape somewhere in the Crypt. She does not want it back.", "She tells you to knock on her window if the streetlights come on by themselves." }, .pers = P_GRUFF },
    { 108, 25, 6.2, "TAPE", { "I sell dub. All sales final. Some sell more than once.", "You want the B-side? So does the B-side.", "Tommy Wright III was fifteen when he cut Memphis Massacre in a single day. Sold dubs out of a backpack. That is the real tape story.", "A 4-track, an 808 and a little hiss. Cut it in a bedroom, sell it out the trunk at the car wash." },
        .q = "HOW MUCH?", .opt = { "ONE TAPE", "WHAT IS ON IT", "I HAVE NO MONEY" },
        .reply = { "He says, \"For you? One favour. I will collect.\"", "He says, \"The same thing that is on every tape. You, eventually.\"", "He pushes one into your hand anyway. \"Family price.\"" },
        .fr = { 1, 2, 2 }, .fs = 4, .work = -1, .home = -1, .sched = 0,
        .friend = { "Tape says Tommy Wright sold his first dubs from a backpack and later moved out to Four Corners, past Whitehaven.", "He plays you his favourite dub. Behind the drums, faintly, you hear your own voice." }, .pers = P_QUIRK },
    { 109, 36, -6.2, "THE WATCHER", { "...", "You feel him counting the steps you take.", "He tilts his head at the Crypt Studio door.", "He lifts one finger to his mouth." },
        .q = "WHO ARE YOU?", .opt = { "A NEIGHBOUR", "NOBODY", "WHO ARE YOU" },
        .reply = { "He repeats the word neighbour, slowly, like it is a joke he has heard before.", "He nods. \"Good. Nobody goes far around here.\"", "He points at the studio, then at your chest." },
        .fr = { 1, 1, 1 }, .fs = 5, .work = -1, .home = -1, .sched = 0,
        .friend = { "The Watcher says he has seen twelve people walk into the Crypt Studio. He does not say how many walked out.", "He gives you a brass key with no teeth. It is warm." }, .pers = P_DEADPAN },
    { 100, 5.0, 5.6, "CUTTY", { "Buck jump, then the gangsta walk, then jookin'. I been doing it since Crystal Palace.", "You need the Drag Rap record. That 'Triggaman' beat starts the whole floor.", "The radio won't play local rap? Then I bring my own tape to the set and turn it up.", "Friday they cruise Frayser Boulevard from the Wendy's to the McDonald's. Whole line of cars." },
        .q = "YOU DANCE?", .opt = { "SHOW ME", "WHO IS ON THE TAPE", "I CANNOT DANCE" },
        .reply = { "He hops twice on his heels, arms loose, then grins. \"That is the buck jump. Practice.\"", "He says everybody from the block, and nobody the radio will say out loud.", "He laughs. \"Nobody can. That is not the point of it.\"" },
        .fr = { 2, 1, 1 }, .fs = 16, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Cutty says the club down on Thomas stays open till four and the floor never quits moving.", "He shows you the gangsta walk one step at a time, slow, counting under his breath." }, .pers = P_CHEERFUL },
    { 101, 10.2, -5.2, "DEE-DEE", { "Five a point. Roll the bones. Losers buy the hot wings.", "The barbershop on Thomas is the real Beale Street. Barbers, hot wings, jukes, all in one block.", "The young ones sell dubs at the car wash. Mr. Z's buys them back and sells them again.", "Somebody shot out a streetlamp Sunday. Police wrote it up and drove off." },
        .q = "WHAT IS THE GAME?", .opt = { "FIVE A POINT", "NO MONEY", "WHO IS WINNING" },
        .reply = { "She shakes the dice in her fist. \"Five a point. Six if you talk while the dice is hot.\"", "She shrugs. \"Then watch. Watching is free and you learn the odds.\"", "She tips her head at the crate. \"The crate is winning.\"" },
        .fr = { 1, 2, 1 }, .fs = 17, .fem = 1, .work = -1, .home = -1, .sched = 0, .act = 2,
        .friend = { "Dee-Dee says the dice come up right when the block is quiet and wrong when the lights buzz.", "She lets you roll once. The dice land boxcars twice and she calls you lucky. She does not smile." }, .pers = P_SLY },
    { 102, -13.0, 26.4, "TRICE", { "North Cuts has cut heads on this block since before I was born. My chair stays by the window.", "You come in for a fade and you leave with the news. Who got locked up, who got signed, who got shot.",         "The county asked the radio to quit the rap. The barber shop played it louder.", "A man waits in my chair some days. That is all a barber can do for him." },
        .q = "HOW IS BUSINESS?", .opt = { "GOOD FADES", "WHO IS WAITING", "I NEED A CUT" },
        .reply = { "He runs a thumb along his clippers. \"Best on Jackson. Ask anybody who still has a head.\"", "He looks at the empty chair and says, \"Ghosts do not tip.\"", "He waves you into the chair, then remembers the shop is shut and laughs." },
        .fr = { 2, 1, 2 }, .fs = 18, .work = -1, .home = -1, .sched = 0, .act = 3,
        .friend = { "Trice says he learned on his uncle's clippers and still hears the old man's radio through the wall.", "He gives you a faded business card with a number that does not ring anymore." }, .pers = P_TALKATIVE },
    { 109, -24.0, -6.6, "PORK CHOP", { "That sedan used to sit by the payphone with the engine running. Stereo worth more than the car.", "Three hundred dollar car, fifteen hundred dollar system. That is how it was.", "The payphone got cut. Too many collect calls to the county jail.", "The police car is white with a blue and gold stripe. 911 on the back fender. You see one, keep walking." },
        .q = "WHAT HAPPENED TO THE CAR?", .opt = { "IT BURNED", "WHO TOOK IT", "STILL RUNS" },
        .reply = { "He squints at the husk. \"One night the music cut out and the smoke came up. Nobody called it in.\"", "He shrugs and looks down the road. \"Ask the ones who got the stereo. I hope it plays loud.\"", "He laughs. \"Put gas in it and see. Not my gas.\"" },
        .fr = { 1, 1, 2 }, .fs = 19, .work = -1, .home = -1, .sched = 0, .act = 3,
        .friend = { "Pork Chop says he once heard a bass line come out of the wreck for a whole minute after it burned.", "He gives you a key to a door he no longer has." }, .pers = P_GRUFF },
    { 200, -4.0, 6.0, "CANDY", { "Looking for company, baby? Forty dollars and I treat you right.", "I work the corner by the record shop. Cash only, no talking to the cops.", "You look wound up. A date would fix that.", "The whole block knows my name. That is good for business." },
        .q = "WANT A DATE?", .opt = { "YES", "HOW MUCH", "NOT TONIGHT" },
        .reply = { "She takes your arm. \"Forty, baby.\"", "\"Forty dollars. Cash.\"", "She shrugs and looks back down the road." },
        .fr = { 1, 0, 0 }, .fs = 24, .fem = 1, .looki = 2, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "Candy says a date buys more than company. It buys a little FEAR on the block.", "She tells you the Crystal Palace crowd pays extra for a fresh dub." }, .pers = P_FLIRTY },
    { 201, -2.0, 3.0, "MARCUS", { "Watch my knees. Miami bounce, straight out the booty bass.", "Hands on the knees, drop on the beat. You cannot do it mad.", "Every time the bass hits, the whole corner drops.", "You want to sell dubs? The Crystal Palace crowd buys all night." },
        .q = "CAN YOU TEACH THAT?", .opt = { "SHOW ME", "AGAIN", "LATER" },
        .reply = { "He drops low and bounces twice. \"Knees. Hands. Bass.\"", "He does it slower. It looks easy. It is not.", "He waves you off and keeps dancing." },
        .fr = { 2, 1, 2 }, .fs = 25, .looki = 1, .work = -1, .home = -1, .sched = 0, .act = 4,
        .friend = { "Marcus says the Miami bounce came up the highway with a bass tape and never left.", "He tells you the Palace dance floor drops harder than the street." }, .pers = P_CHEERFUL },
    { 202, 2.5, 11.0, "SOL", { "Reggaeton is slow until it is not.", "Hips first, knees second. That is the whole dance.", "The DJ at the Palace mixes it with the bounce beat.", "Watch the corner when the beat drops. Everybody moves." },
        .q = "YOU DANCE REGGAETON?", .opt = { "TEACH ME", "WHO PLAYS IT", "JUST WATCHING" },
        .reply = { "She rolls her hips once. \"Slow. Then faster.\"", "\"DJ SOUND at the Palace. Late, when the crowd is warm.\"", "She smiles and keeps the beat with her shoulders." },
        .fr = { 2, 2, 1 }, .fs = 26, .fem = 1, .looki = 10, .work = -1, .home = -1, .sched = 0, .act = 5,
        .friend = { "Sol says perreo is a conversation between the bass and the hips.", "She tells you the Palace stays open until the last tape sells." }, .pers = P_FLIRTY },
    { 203, 7.5, 2.0, "NIKKI", { "Jook is not a dance you learn. It is a dance you remember.", "Buck jump, dip, and keep your shoulders loose.", "The street is the first club. The Palace came later.", "Crystal Palace has an open floor every night. Bring a dub." },
        .q = "WHAT IS JOOK?", .opt = { "MEMPHIS WALK", "BUCK JUMP", "SHOW ME" },
        .reply = { "She steps and dips. \"That is the walk.\"", "She hops twice and lands on the beat. \"That is the jump.\"", "She grabs your wrist and pulls you into the step." },
        .fr = { 2, 1, 2 }, .fs = 27, .fem = 1, .looki = 11, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Nikki says jook started on porches and moved into the clubs.", "She tells you every dance on the block has a name if you ask the right person." }, .pers = P_CHEERFUL },
    { 216, -20.0, -5.0, "LACEY", { "Forty dollars, sugar. I stand by the Crystal Palace door.", "The club crowd is loud tonight. I like loud.", "You keep coming back. I notice things like that.", "Two dates and a girl starts to trust a man." },
        .q = "A DATE?", .opt = { "YES", "FORTY?", "NOT NOW" },
        .reply = { "She slips her arm through yours. \"Forty, sugar.\"", "\"Forty. Cash in hand.\"", "She watches the Palace lights and waits." },
        .fr = { 1, 0, 0 }, .fs = 40, .fem = 1, .looki = 4, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "Lacey says a trusted girl can earn for her man while he chases a rap dream.", "She tells you the crew buys jewelry and suits for a pimp who keeps them safe." }, .pers = P_FLIRTY },
};

// ---------------------------------------------------------------- 1: FRAYSER
// A strip of motels, pawn shops, tape rooms and funeral homes along Frayser Boulevard. Neon still flickers.
static const Bldg B_CA[] = {
    { -34, -12, -12, 2, 5.0f, fa_tapes_bin, 44, 40, 50, 0, "TAPE ROOM", K_SHOP, 1 },
    { 12, -12, 32, 2, 4.5f, fa_cmarket_bin, 56, 44, 52, 0, "CORNER MARKET", K_SHOP, 0 },
    { 10, 12, 26, 30, 5.0f, fa_palomino_bin, 88, 24, 60, 1, "THE PALOMINO", K_ROOM, 13 },
    { -34, 12, -16, 24, 4.5f, fa_dice_bin, 40, 44, 38, 1, "DICE HOUSE", K_GAMBLE, 0 },
};
static const Exit E_CA[] = {
    { 0, -36, "SMOKEY CITY", "The road north climbs back to Smokey City. A: walk it.", 0, 0, 33 },
};
static const NpcDef N_CA[] = {
    { 100, -5.6, -8, "BIG ROY", { "Motel's full. It has been full since the storm and nobody has checked out.", "Frayser used to be its own town before Memphis swallowed it. It still keeps its own hours.", "Had a Firestone plant out here. When it went quiet, a lot of paychecks went with it.", "Do not take room 9." },
        .q = "RENT IS CHEAP. WHY?", .opt = { "I WILL TAKE ROOM 9", "WHO STAYS HERE", "WHO IS UPSTAIRS" },
        .reply = { "He slides a key across the desk without looking at your face. \"Checkout is never.\"", "He says workers, strays, people waiting on a bus that does not come.", "He turns the television up. It is not plugged in." },
        .fr = { 2, 2, 1 }, .fs = 6, .work = -1, .home = -1, .sched = 0,
        .friend = { "Big Roy says he has been turning the register over for years and it always totals the same number.", "He tells you the motel was built on top of an old recording studio. You can hear it in the walls." }, .pers = P_TOUGH },
    { 101, -18, 10.4, "NEVA", { "I pawn my records one at a time. The man gives me less each week.", "Tommy Wright III put a real mugshot on the cover of Runnin-N-Gunnin in 94. Made it his album art.", "Street Smart Records. Ten Wanted Men. Lil Ramsey, Princess Loko, Project Pimp. People say those names like family.", "If you see a blue label on a tape, that one is mine." },
        .q = "ARE YOU LOOKING FOR SOMETHING?", .opt = { "A BLUE LABEL", "WHAT DOES HE PAWN", "I WILL WATCH FOR IT" },
        .reply = { "She grabs your arm. \"Do not play it. Just bring it to me.\"", "She says everything. Every guitar that cries. Every ring that runs.", "She thanks you and wraps her coat tighter." },
        .fr = { 2, 2, 2 }, .fs = 7, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Neva says the blue tape has her uncle's last session on it, and something recorded under the session.", "She hums two bars for you. You know the song, though you have never heard it." }, .pers = P_NERVOUS },
    { 102, -5.6, 14.5, "SISTER CASS", { "Wash house is open late. Bring your own soap and do not use machine four.", "I wash clothes for the dead. Somebody has to.", "Machine four has been turning since before I worked here.", "I am not scared of ghosts. I am scared of the living, so mind your manners." },
        .q = "WHAT IS WRONG WITH MACHINE FOUR?", .opt = { "I WILL AVOID IT", "WHO USES IT", "SHOW ME" },
        .reply = { "She nods behind a stack of sheets. Good, she says. You are smart.", "She shrugs. Nobody. Not for some time.", "She lifts the lid with a pair of tongs. Inside is black water and a single gold button." },
        .fr = { 1, 2, 2 }, .fs = 8, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Sister Cass says the wash house keeps the neighbourhood clean. She means it both ways.", "She tells you she knows a song that can wash a tape clean. She starts to hum it." }, .pers = P_SHARP },
    { 103, 7.6, 10.5, "MOOK", { "Funeral home got a full calendar and no bodies. Make that make sense.", "They hold the viewings at midnight now. Cheaper rates.", "My cousin works the night shift. He says the caskets are all empty.", "If you hear singing from behind the parlour, do not open the door." },
        .q = "WHAT IS GOING ON IN THERE?", .opt = { "WHO IS BEING BURIED", "WHAT HEARD YOU SING", "NOT MY BUSINESS" },
        .reply = { "He nods at the closed sign. \"Ask the ones who keep coming back.\"", "He lowers his voice. \"My cousin says the dead sing for the studio. They do not need bodies for that.\"", "He says fair enough and tells you the bus times anyway." },
        .fr = { 2, 1, 2 }, .fs = 9, .work = -1, .home = -1, .sched = 0,
        .friend = { "Mook says the parlour pays him in cash and silence. He values the silence more.", "He admits he has heard the singing. He says it is good. That is what worries him." }, .pers = P_TALKATIVE },
    { 104, 5.6, 14.5, "RAY", { "Friday night this boulevard is one long line of cars, from the Wendy's to the McDonald's after the Frayser High game.", "We park at the old Grant's lot and talk. Big Daddy's for a burger and a game of pool after.", "K97 and WDIA on the dial. Smooth 101 if your mother is riding.", "Police car is white with a blue and gold stripe, 911 on the back fender. They will pull you over for nothing on this road." },
        .q = "WHERE DO YOU CRUISE?", .opt = { "FRAYSER BLVD", "GRANT'S LOT", "THE RADIO" },
        .reply = { "He points down the road. \"Wendy's to McDonald's. Slow. Windows down. Everybody looking.\"", "He laughs. \"Grant's closed years ago. We still call it Grant's.\"", "He taps the dash. \"Up on the dial, where the local tapes never get played.\"" },
        .fr = { 2, 1, 2 }, .fs = 20, .work = -1, .home = -1, .sched = 0, .act = 3,
        .friend = { "Ray says somebody always rolls up with a new dub and the whole parking lot goes quiet to hear it.", "He tells you the corner where the cars turn around after the game. He says not to come alone." }, .pers = P_PROUD },
    { 105, 5.6, -12.0, "LIL BIT", { "Frayser Skateland, Crystal Palace, the drive-in. This was the whole world when I was twelve.", "After the game we ride down the boulevard and play our tape loud enough for the car next to us.", "You want a dub? Kids keep them in backpacks and sell them at the car wash and the schoolyard.", "The school let out early today. Nobody knew why. Everybody went to the parking lot." },
        .q = "WHAT DO YOU DO FOR FUN?", .opt = { "SKATE", "RIDE OUT", "SELL DUBS" },
        .reply = { "She rolls her shoulders like she is stepping onto the floor. \"Crystal Palace. Friday night. Come out.\"", "She grins. \"Windows down, tape up. If the car shakes, it is loud enough.\"", "She taps her backpack. \"Five dollars. Do not tell my mother.\"" },
        .fr = { 2, 2, 1 }, .fs = 21, .fem = 1, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Lil Bit says the whole schoolyard hummed one song for a whole week and nobody would say whose it was.", "She lets you hear one verse from her headphones. It sounds like it was recorded in a hallway." }, .pers = P_CHEERFUL },
    { 204, 14.8, 10.4, "CHINA", { "Forty dollars, baby. I am right by the Palomino door.", "The dancers work the pole. I work the sidewalk. Same club, different stage.", "You want a date or you want to stand there all night?", "Cash first. Then I take you somewhere quiet." },
        .q = "A DATE?", .opt = { "YES", "FORTY?", "NOT NOW" },
        .reply = { "She hooks her arm through yours. \"Forty, baby.\"", "\"Forty. And you leave the rest of your money with the dice house.\"", "She looks past you at the next car." },
        .fr = { 1, 0, 0 }, .fs = 28, .fem = 1, .looki = 8, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "China says the strip club crowd tips better when the street is quiet.", "She tells you which back room has the poker table." }, .pers = P_FLIRTY },
    { 205, 2.5, 20.0, "TREY", { "Jook on Frayser Boulevard hits different after dark.", "Buck jump, spin, dip. The bus stop crowd loves it.", "The Palomino has girls on the pole and the DJ plays my song.", "You can sell a dub to anybody in that line." },
        .q = "YOU DANCE?", .opt = { "JOOK", "SPIN", "AGAIN" },
        .reply = { "He hits the step and lands clean. \"Memphis jook.\"", "He spins on his heel and dips low.", "He waves you into the circle. You step and the crowd nods." },
        .fr = { 2, 1, 2 }, .fs = 29, .looki = 12, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Trey says Frayser dances in the street because the clubs cannot hold everybody.", "He tells you the Palomino crowd buys tapes on the way out." }, .pers = P_CHEERFUL },
    { 206, -10.0, 10.4, "KIKI", { "Bounce beat, knees together, drop it low.", "Miami style came up the road with a bass tape. Now it owns this corner.", "Hands on the knees and let the bass do the work.", "The Dice House is right there. Do not lose your rent in it." },
        .q = "CAN YOU BOUNCE?", .opt = { "SHOW ME", "HANDS ON KNEES", "LATER" },
        .reply = { "She drops and bounces on the beat. \"That is Miami bounce.\"", "\"Knees. Both hands. Do not fall.\"", "She keeps bouncing and waves you off." },
        .fr = { 2, 1, 1 }, .fs = 30, .fem = 1, .looki = 4, .work = -1, .home = -1, .sched = 0, .act = 4,
        .friend = { "Kiki says the bounce is the fastest way to make a dead corner move.", "She tells you the dice game gets hot after midnight." }, .pers = P_FLIRTY },
    { 207, 26.8, 10.4, "RICO", { "Reggaeton is a slow fire. It builds until the whole sidewalk is moving.", "Hips circle, knees stay bent, hands on your thighs.", "Down in Hyde Park they play it at the poker room while the cards are dealt.", "The Palomino DJ mixes it in when the crowd asks." },
        .q = "TEACH ME THE STEP?", .opt = { "SLOW", "FAST", "WATCH" },
        .reply = { "He circles his hips slowly. \"Slow first.\"", "He speeds up and the beat lands. \"Then you let it go.\"", "He keeps dancing and you keep time with your foot." },
        .fr = { 2, 2, 1 }, .fs = 31, .looki = 3, .work = -1, .home = -1, .sched = 0, .act = 5,
        .friend = { "Rico says perreo is the same dance in every city, just a different bassline.", "He tells you the back room poker table is friendlier than the dice house." }, .pers = P_FLIRTY },
    { 217, -17.0, 10.2, "DIAMOND", { "Forty dollars, baby. I work the corner by the Dice House.", "Lucky at dice, unlucky at love. That is what my mother said.", "The Palomino is right there. The men come out with cash.", "You look like a man building something. I can help with that." },
        .q = "A DATE?", .opt = { "YES", "FORTY?", "NOT TONIGHT" },
        .reply = { "She takes your arm. \"Forty, baby.\"", "\"Forty dollars. And keep your luck off the dice table.\"", "She turns back to the corner." },
        .fr = { 1, 0, 0 }, .fs = 41, .fem = 1, .looki = 9, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "Diamond says five trusted girls plus the first one is a full crew.", "She tells you clean money and no HEAT is how the crew stays safe and buys gifts." }, .pers = P_FLIRTY },
};

// ---------------------------------------------------------------- 2: RALEIGH
// A strip mall parking lot out on Austin Peay Highway, a few blocks from Raleigh Springs. The shops are
// boarded, the streetlamp buzzes, the lot is almost empty.
static const Bldg B_OM[] = {
    { -34, -12, -14, 2, 5.0f, fa_rmarket_bin, 56, 54, 58, 0, "RALEIGH GROCERY", K_SHOP, 0 },
    { 8, -12, 28, 2, 5.0f, fa_rtapes_bin, 42, 38, 48, 0, "RALEIGH TAPES", K_SHOP, 1 },
    { 10, 12, 26, 28, 5.0f, fa_juke_bin, 78, 28, 64, 1, "JUKE JOINT", K_ROOM, 30 },
};
static const Exit E_OM[] = {
    { 0, 36, "SMOKEY CITY", "The road south runs back to Smokey City. A: walk it.", 0, 0, -33 },
};
static const NpcDef N_OM[] = {
    { 106, -5.6, -6, "SHORTY", { "Raleigh used to have the best bar-b-q in Tennessee. Now it has me.", "They put a mall out on Austin Peay and a bus that stops at the gate. Rest of the strip is boarded.", "Lil Grimm from Children of the Corn said it plain: it was never Satanism. It was about surviving the streets.",         "The label split, both sides kept the same 808, and everybody young here is still trying to get out that way." },
        .q = "WHAT DO YOU DO ALL DAY?", .opt = { "LISTEN TO THE BLOCK", "CHECK THE OLD SHOP", "LOOK FOR A WAY OUT" },
        .reply = { "He grins. \"That is all there is to do. That is all there has ever been to do.\"", "He shakes his head. \"Boarded since the storm. But I hear a drum machine in there most nights.\"", "He points to the bus stop. \"It comes at six. It has never come yet. I wait anyway.\"" },
        .fr = { 2, 2, 1 }, .fs = 10, .work = -1, .home = -1, .sched = 0,
        .friend = { "Shorty says Raleigh has a heartbeat. He says it matches whatever song is playing under the record shop.", "He gives you a drumstick snapped in half. He says it still counts beats." }, .pers = P_CHEERFUL },
    { 107, 12, 10.4, "GRACE", { "I sit on this bench every night. I like to count the lit windows.", "There is one. It is mine.", "Children of the Corn were kids from around here. My son was one of them. They pressed their own tapes because nobody else would.", "If you go down there, bring me back anything of his. A tape. His voice." },
        .q = "WHAT SHOULD I BRING BACK?", .opt = { "HIS TAPE", "HIS NAME", "HIS SONG" },
        .reply = { "She nods. \"If it plays his voice, that is enough. I do not need the rest.\"", "She writes his name on a scrap of paper and folds it into your palm.", "She laughs, soft and sad. \"You will not have to bring it. It will follow you home.\"" },
        .fr = { 2, 2, 2 }, .fs = 11, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Grace says she has not heard her son's song, but she hears people humming it on the bus.", "She says if you ever put it on a tape, not to play it backwards. Then she says she does not know why she said that." }, .pers = P_POLITE },
    { 108, 30, 3.5, "DEE", { "The barber cut hair in this lot for thirty years. He never cut nobody's hair, though.", "He kept a chair, a mirror and a razor he never opened.", "They say the razor is still in there under the mirror.", "I do not want it. I just want to stop thinking about it." },
        .q = "DO YOU BELIEVE THE STORIES?", .opt = { "I BELIEVE THEM", "THEY ARE JUST STORIES", "WHAT STORIES" },
        .reply = { "She lets out a breath she has been holding all night.", "She looks back at the shop. The shop does not look back. That helps a little.", "She says the stories are why nobody in Raleigh cuts their hair after dark." },
        .fr = { 1, 2, 2 }, .fs = 12, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Dee says the razor in the barber shop is the only thing in Raleigh that has never been used.", "She tells you where the back door of the barber shop is. She says it is boarded. Then she says it is not." }, .pers = P_SHARP },
    { 107, 5.6, 29.0, "MISS EDDIE", { "I wait for the 9. It comes when it wants. I have been waiting since six.", "Down at the Crystal Palace they have the all-night skate. The whole town comes out on a Friday.", "The school does a Summer Youth thing now. Sign up at the center, get a job for the summer, keep out the way.", "Raleigh Springs Mall? My daughter bought her school clothes out there. Now she rides the bus the other way." },
        .q = "WHAT ARE YOU WAITING FOR?", .opt = { "THE 9", "SOMEONE", "NOTHING" },
        .reply = { "She pats the bench beside her. \"Sit. It is late. It is always late.\"", "She smiles at the road. \"My grandson. He said he would come by after the game. He is always after the game.\"", "She nods. \"Most days, that is the honest answer.\"" },
        .fr = { 2, 2, 1 }, .fs = 22, .fem = 1, .work = -1, .home = -1, .sched = 0, .act = 3,
        .friend = { "Miss Eddie says the 9 used to drop her right at the mall door. Now the stop is on the grass.", "She gives you a peppermint from her purse and tells you to sit up straight." }, .pers = P_WARM },
    { 208, -12.0, 10.3, "PEACHES", { "Forty dollars, honey. I do not stand out here for the weather.", "The Juke Joint is open every night. The street is open later.", "You look like you need to forget something. I can help with that.", "Cash only. Keep it quiet." },
        .q = "A DATE?", .opt = { "YES", "HOW MUCH", "NO" },
        .reply = { "She takes your hand. \"Forty, honey.\"", "\"Forty dollars. I do not do credit.\"", "She turns and watches the empty road." },
        .fr = { 1, 0, 0 }, .fs = 32, .fem = 1, .looki = 11, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "Peaches says a paid date clears your head and raises your name on the block.", "She tells you the Juke Joint crowd buys dubs all night." }, .pers = P_FLIRTY },
    { 209, 2.0, 4.0, "DRE", { "This lot is empty but the beat is not.", "Miami bounce in an empty parking lot hits harder. Listen to the echo.", "Knees drop, hands catch you, come back up on the beat.", "The Juke Joint opened in the old storefront. Whole block came back to life." },
        .q = "WHY DANCE HERE?", .opt = { "ECHO", "SHOW ME", "KEEP GOING" },
        .reply = { "\"Because the echo makes one of me sound like ten.\"", "He bounces once and the lot rings with the slap of his shoes.", "He nods and drops back into the beat." },
        .fr = { 2, 1, 2 }, .fs = 33, .looki = 5, .work = -1, .home = -1, .sched = 0, .act = 4,
        .friend = { "Dre says an empty lot is the best dance floor because nobody tells you to stop.", "He tells you the Juke Joint has a live crowd that buys every dub you bring." }, .pers = P_CHEERFUL },
    { 210, -5.6, 14.5, "LUNA", { "Reggaeton sounds like a heartbeat when it is slow.", "Hands on your knees, lean forward, let your hips write the rhythm.", "Over at the Juke Joint they play it between the jook songs.", "I dance on the street when the room gets too hot." },
        .q = "YOU DANCE HERE?", .opt = { "ALL NIGHT", "A LITTLE", "TEACH ME" },
        .reply = { "\"Until the bus stops running and then a little longer.\"", "\"The street is free. The Juke Joint costs five dollars.\"", "She shows you the hip roll slow, then fast." },
        .fr = { 2, 2, 1 }, .fs = 34, .fem = 1, .looki = 9, .work = -1, .home = -1, .sched = 0, .act = 5,
        .friend = { "Luna says reggaeton and jook belong to the same night.", "She tells you the Juke Joint crowd goes quiet when a new dub drops." }, .pers = P_FLIRTY },
    { 211, 7.6, 3.6, "SLIM", { "Jook, two-step, dip. I have been doing it since before the Juke Joint had a sign.", "The strip mall parking lot used to be full on a Friday. Now it is just me and the beat.", "Come to the Juke Joint. The floor is open and the DJ plays Memphis.", "Bring a dub and you will not leave with it." },
        .q = "YOU FROM RALEIGH?", .opt = { "BORN HERE", "MOVED IN", "JUST PASSING" },
        .reply = { "\"Born here. My feet know every crack in this lot.\"", "\"Moved in from Frayser. Same music, slower buses.\"", "He laughs. \"Nobody passes through Raleigh. They just stay late.\"" },
        .fr = { 2, 1, 2 }, .fs = 35, .looki = 1, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Slim says the Juke Joint keeps the lot alive after the shops close.", "He tells you the best night to sell tapes is Friday after the game." }, .pers = P_PROUD },
};

// ---------------------------------------------------------------- 3: HYDE PARK
// The dead end at the bend of the Wolf River, south of Chelsea Avenue, where Cypress Creek comes through.
// Fog, a dark river, one streetlight.
static const Bldg B_WR[] = {
    { -36, -26, -12, -7.5f, 5.0f, fa_htapes_bin, 44, 42, 50, 0, "HYDE PARK TAPES", K_SHOP, 1 },
    { 10, 7.6f, 32, 22, 4.5f, fa_river_bin, 52, 42, 50, 1, "RIVER MARKET", K_SHOP, 0 },
    { -32, 7.6f, -14, 20, 4.5f, fa_poker_bin, 38, 42, 36, 1, "POKER ROOM", K_GAMBLE, 1 },
};
static const Exit E_WR[] = {
    { 36, 0, "SMOKEY CITY", "The road east climbs back to Smokey City. A: walk it.", 0, -33, 0 },
    { -36, 0, "RIVERSIDE", "The road west runs down to the Riverside warehouses. A: walk it.", 5, 33, 0 },
};
static const NpcDef N_WR[] = {
    { 109, -5.6, -5.6, "JONAH", { "River is high tonight. It carries sound better than water.", "Hyde Park sits right here at the bend. Wolf River on one side, Cypress Creek cutting through the middle.", "You can hear the studio's music come down the current, if you stand still long enough.", "Do not walk toward the sound. It is not coming from upriver." },
        .q = "WHAT DO I LISTEN FOR?", .opt = { "A SONG", "A VOICE", "MY NAME" },
        .reply = { "He nods. \"A bass line. Slow. Like something breathing.\"", "He tilts his head. \"You will know whose voice. That is the problem with it.\"", "He does not answer. He is looking past you, down at the water." },
        .fr = { 2, 2, 1 }, .fs = 13, .work = -1, .home = -1, .sched = 0,
        .friend = { "Jonah says the river is the only thing in the city that has never lied to him.", "He tells you that whatever goes into the river comes back in the music, and the music always comes back." }, .pers = P_QUIRK },
    { 110, 14, 5.6, "NIGHT NURSE", { "I work at the mission. I make soup and I count the ones who leave their beds.", "Three last night. They were all humming the same tune.", "They walk toward the river and come back smiling with wet shoes.", "I do not ask them where they went. I do not want to know the answer." },
        .q = "CAN I HELP AT THE MISSION?", .opt = { "I CAN BRING SOUP", "WHAT ARE THEY HUMMING", "I WILL STAY HERE" },
        .reply = { "She smiles for the first time. \"Soup would be a blessing.\"", "She hums two notes. You stop humming them. She notices.", "She says that is wise, and hands you a blanket anyway." },
        .fr = { 2, 2, 2 }, .fs = 14, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "The Night Nurse says the mission keeps its lights on all night on purpose.", "She tells you the beds that empty every night are always the same three, and they are always made in the morning." }, .pers = P_WARM },
    { 111, 26, 5.6, "OLD REMY", { "I fish at night. I have not caught a fish since the labels shut down.", "Evil Pimp and Krucifix Klan came up out of Memphis horrorcore. Slaughterhouse Records, recording from 1996, Da Exorcist Returns. It was theatre, and everybody in it knew it.", "I have caught cassettes, though. Twenty of them. All the same song.", "I threw them back. They washed up on my porch the next morning." },
        .q = "DO YOU WANT THE TAPE?", .opt = { "I WILL TAKE IT", "PLAY IT FIRST", "THROW IT BACK" },
        .reply = { "He puts it in your hand. It is warm, like it has been in a pocket for years.", "He puts it to his ear. His face changes. He gives it to you without a word.", "He laughs, then grips your shoulder. \"I have thrown it back nine times.\"" },
        .fr = { 2, 1, 1 }, .fs = 15, .work = -1, .home = -1, .sched = 0,
        .friend = { "Old Remy says the river keeps returning the tapes because it does not want them either.", "He tells you the song on the tape is the first one the Crypt Studio ever cut. It was cut by the river." }, .pers = P_DEADPAN },
    { 108, 6.5, 5.8, "DEACONESS", { "Mission soup line starts at five. Come early. The line is long now.", "Three of mine walked out last night humming. They come back with wet shoes and big smiles.", "Gooch Park used to be the park for us. Hollywood Park too. Library and clinic are still up the street.", "The river is high. When the river is high, the sound from upriver carries." },
        .q = "WHAT CAN I DO?", .opt = { "SERVE SOUP", "KEEP WATCH", "WALK AWAY" },
        .reply = { "She ties an apron on you before you can say no. \"Bowls are in the back. Do not ask what is in the pot.\"", "She nods at the dark. \"Stand where the light reaches. Not past it.\"", "She does not judge you. She just turns back to the pot." },
        .fr = { 2, 2, 0 }, .fs = 23, .fem = 1, .work = -1, .home = -1, .sched = 0, .act = 3,
        .friend = { "The Deaconess says the mission has fed half this block since the plants closed. The other half does not come.", "She tells you the mission keeps one bed empty for whoever is out walking by the river." }, .pers = P_WARM },
    { 212, 4.8, 5.8, "RUBY", { "Forty dollars, sugar. The river is cold and I am not.", "I stand by the poker room. The players come out with heavy pockets.", "You look like you have been walking all night. Let me take your mind off it.", "Cash. Then we go somewhere the fog cannot follow." },
        .q = "A DATE?", .opt = { "YES", "FORTY?", "NOT TONIGHT" },
        .reply = { "She takes your arm. \"Forty, sugar.\"", "\"Forty. And do not spend the rest at the card table.\"", "She smiles and turns toward the river." },
        .fr = { 1, 0, 0 }, .fs = 36, .fem = 1, .looki = 2, .work = -1, .home = -1, .sched = 0, .act = 6,
        .friend = { "Ruby says a date fills your health back up and puts your name in the air.", "She tells you the poker room behind the tape shop runs all night." }, .pers = P_FLIRTY },
    { 213, 8.0, -5.6, "DANTE", { "Jook looks best in fog. Your feet disappear and the step keeps going.", "Buck jump on the corner, dip on the bass. That is all it takes.", "Hyde Park has one streetlight and that is enough.", "Go see the Juke Joint up in Raleigh if you want a crowd." },
        .q = "WHAT IS JOOK?", .opt = { "THE WALK", "THE JUMP", "SHOW ME" },
        .reply = { "He walks the step slow, shoulders loose.", "He hops and lands soft on both feet.", "He takes your hand and pulls you into the rhythm." },
        .fr = { 2, 1, 2 }, .fs = 37, .looki = 3, .work = -1, .home = -1, .sched = 0, .act = 1,
        .friend = { "Dante says the fog carries the bass from the river all the way up Chelsea.", "He tells you the poker room is easy money if you know when to fold." }, .pers = P_CHEERFUL },
    { 214, -6.0, -5.6, "MIA", { "Bounce beat in the fog. Watch my shoes come down on the beat.", "Hands on the knees, drop, catch, come back up.", "The poker room has a jukebox. Somebody keep playing that bass.", "I dance out here while my brother plays cards inside." },
        .q = "YOU WAIT FOR SOMEONE?", .opt = { "YOUR BROTHER", "THE MUSIC", "THE FOG" },
        .reply = { "\"He is inside. He says he is winning. He always says that.\"", "\"I do not wait for it. It waits for me.\"", "\"It keeps the police away and the dancers cool.\"" },
        .fr = { 2, 1, 1 }, .fs = 38, .fem = 1, .looki = 7, .work = -1, .home = -1, .sched = 0, .act = 4,
        .friend = { "Mia says the bounce makes the whole body forget the cold.", "She tells you the poker room's jukebox only has songs that sound cursed." }, .pers = P_FLIRTY },
    { 215, 2.0, 5.8, "OSCAR", { "Reggaeton by the river. Slow hips, slow water.", "Hands on the thighs, knees bent, roll the hips around the beat.", "I came out of the poker room for air and the beat found me.", "Down at the mission they hum another song. I like mine better." },
        .q = "DANCE WITH ME?", .opt = { "SLOW", "FAST", "JUST WATCH" },
        .reply = { "He circles his hips slow. \"Feel the bass.\"", "He picks up the tempo. \"Now you move.\"", "He laughs and keeps dancing by the water." },
        .fr = { 2, 2, 1 }, .fs = 39, .looki = 12, .work = -1, .home = -1, .sched = 0, .act = 5,
        .friend = { "Oscar says reggaeton is the only dance that makes the river look like it is moving on beat.", "He tells you the poker dealer never looks at the cards." }, .pers = P_FLIRTY },
};

// ---------------------------------------------------------------- 4: WHITEHAVEN - FOUR CORNERS
// Tommy Wright III's blocks and the real four-way crossroads. Chalk marks on the asphalt, one lamp, a
// parked car and the corner garage studio where TEN WANTED MEN guard the fourth tape.
static const Bldg B_WC[] = {
    { -36, -30, -12, -12, 5.0f, fa_garage_bin, 92, 58, 32, 0, "FOUR CORNERS GARAGE", K_STUDIO, 0 },
    { 12, -30, 32, -12, 5.0f, fa_whtapes_bin, 46, 38, 58, 0, "WHITEHAVEN TAPES", K_SHOP, 1 },
    { -36, 12, -14, 28, 4.5f, fa_corners_bin, 96, 36, 30, 1, "FOUR CORNERS MART", K_SHOP, 0 },
};
static const Exit E_WC[] = {
    { 0, -36, "RIVERSIDE", "The road north runs to the Riverside warehouses. A: walk it.", 5, 0, 33 },
};
static const NpcDef N_WC[] = {
    { 130, 5.6, -5.8, "CORNERS", { "Four Corners. Whitehaven. See the chalk? People still come here at midnight to make a deal.", "Tommy Wright III put these blocks on tape. Ten Wanted Men, Street Smart Records. That was ours.", "They call it a crossroads because four roads meet. Old stories say that is how you trade a soul.", "But look around. It is a corner store and a garage. The only bargain here is for a dub." },
        .q = "WHAT IS THE TRADE?", .opt = { "A SOUL", "A TAPE", "NOTHING" },
        .reply = { "He laughs. \"A song. And a car with a full tank.\"", "He nods. \"The dubs move easy out here. Everybody remembers the songs.\"", "He says that is the smartest answer he has heard all night." },
        .fr = { 2, 2, 1 }, .fs = 42, .looki = 4, .work = -1, .home = -1, .sched = 0,
        .friend = { "Corners says the garage cut records before it fixed engines, and the echo never left.", "He tells you the warehouse up in Riverside is where the last eight tapes were pressed." }, .pers = P_TALKATIVE },
    { 131, -5.6, 5.8, "MAMA JUNE", { "You look hungry. The mart on the corner sells hot wings until two.", "Whitehaven used to wait for the bus to Graceland. Now it waits for the weekend.", "TEN from Ten Wanted Men runs the garage. Or used to. The place has been loud all night.", "You want to make it in music? Come home first. You need somewhere quiet to count." },
        .q = "DID YOU KNOW THEM?", .opt = { "TEN WANTED MEN", "THE GARAGE", "TOMMY WRIGHT" },
        .reply = { "She says they were children in hand-me-down jackets, and they made the whole city listen.", "She says the garage sounded like a radio from another street.", "She smiles and says he shopped at the corner like everybody else." },
        .fr = { 2, 1, 2 }, .fs = 43, .fem = 1, .looki = 7, .work = -1, .home = -1, .sched = 0,
        .friend = { "Mama June says the corner never sleeps, even when the police drive through slow.", "She tells you the chalk is just children, not a curse. Then she looks the other way." }, .pers = P_WARM },
    { 132, 5.8, 5.8, "GARAGE KID", { "My uncle says the garage mix is still on a reel in the garage.", "He does not let anybody touch the reel. He says the tape will finish on its own.", "Do not go in there asking for a free dub. He charges everyone, even friends.", "He keeps a pistol by the lift and a shotgun behind the door." },
        .q = "WHAT IS ON THE REEL?", .opt = { "A SONG", "A SECRET", "NOTHING" },
        .reply = { "He says it is a song that starts quiet and ends with a bass line you feel in your teeth.", "He shrugs. \"A secret costs a coin.\"", "He says nothing is on the reel but dust, and laughs too loud." },
        .fr = { 1, 2, 2 }, .fs = 44, .looki = 2, .work = -1, .home = -1, .sched = 0,
        .friend = { "The kid says if you bring the right tape to the garage, the door opens.", "He tells you the Pyramid has a hum that gets into every recording near it." }, .pers = P_SHARP },
};

// ---------------------------------------------------------------- 5: RIVERSIDE WAREHOUSES
// Brick docks, a cross wall and robed watchers with torches. The warehouse at the north-west corner is
// the final pressing: it stays dark until all eight masters are recorded.
static const Bldg B_RV[] = {
    { -36, -32, -12, -14, 6.0f, fa_warehouse_bin, 76, 20, 24, 0, "RIVERSIDE WAREHOUSE", K_FINAL, 0 },
    { 12, -32, 36, -14, 5.0f, fa_docks_bin, 58, 54, 56, 0, "RIVER DOCKS", K_LOCKED, 0 },
    { 12, 14, 34, 28, 4.5f, fa_docks_bin, 54, 50, 52, 1, "RIVERSIDE FREIGHT", K_LOCKED, 0 },
};
static const Exit E_RV[] = {
    { 36, 0, "HYDE PARK", "The road east runs back to Hyde Park. A: walk it.", 3, -33, 0 },
    { 0, -36, "THE PYRAMID", "The road north leads to the Pyramid. A: walk it.", 6, 0, 33 },
    { 0, 36, "WHITEHAVEN", "The road south runs to Four Corners. A: walk it.", 4, 0, -33 },
};
static const NpcDef N_RV[] = {
    { 133, 5.8, 5.6, "DOCKER", { "Docks are closed. They have been closed since the last ship turned around.", "Leave the robed men alone. They carry torches and they do not talk.", "A cross is painted on the wall down south. It was not there last week.", "The warehouse on the north-west corner opens for one night only. Eight tapes. Then it is done." },
        .q = "WHO ARE THE ROBED MEN?", .opt = { "WATCHERS", "PARTY", "NOBODY" },
        .reply = { "He says they watch the river and count the cars that never arrive.", "He laughs. \"They do not dance.\"", "He looks at the water. \"That is what they want you to think.\"" },
        .fr = { 2, 1, 2 }, .fs = 45, .looki = 5, .work = -1, .home = -1, .sched = 0,
        .friend = { "The docker says the watchers scatter like birds when you walk straight at them.", "He tells you the warehouse floor is chalked with eight boxes, one for each tape." }, .pers = P_GRUFF },
    { 134, -5.8, 5.6, "WATCHER", { "The river keeps its own time. You should go back to the street.", "We are not here for you. We are here for the eight.", "When they are all together, the door will open by itself.", "Carry what you have earned. Nothing here is free." },
        .q = "WHAT IS BEHIND THE DOOR?", .opt = { "THE TRUTH", "THE DEVIL", "NOTHING" },
        .reply = { "The watcher says the truth is a room with eight tapes and a fire.", "\"There is no devil. There is a market.\"", "\"Nothing. That is the answer. Now walk.\"" },
        .fr = { 2, 2, 1 }, .fs = 46, .looki = 4, .work = -1, .home = -1, .sched = 0,
        .friend = { "The watcher says burn the tapes and the river goes quiet.", "The watcher says keep them and the street will never sleep again." }, .pers = P_DEADPAN },
};

// ---------------------------------------------------------------- 6: THE PYRAMID
// The arena at the north road: car park, fence, lit cap and the BASS PRO sign on the old building.
// The Pyramid hum is a unique recording bonus for any tape cut in the car park.
static const Bldg B_PY[] = {
    { -26, -36, 26, -14, 8.0f, fa_pyramid_bin, 66, 58, 96, 0, "THE PYRAMID", K_LOCKED, 0 },
};
static const Exit E_PY[] = {
    { 0, 36, "RIVERSIDE", "The road south runs back to the Riverside warehouses. A: walk it.", 5, 0, -33 },
};
static const NpcDef N_PY[] = {
    { 135, 5.8, 5.6, "TOUR GUIDE", { "The Pyramid. Built in 1991. People say a crystal skull went missing when they finished it.", "They say Koopsta Knicca saw robed men at the Riverside warehouse when they shot the Mystic Styles cover.", "Now it is a Bass Pro shop. Half the city still calls it the Pyramid.", "Stand still by the fence and you can hear a hum. Record a tape here and the hum comes with it." },
        .q = "WHAT IS THE HUM?", .opt = { "THE BUILDING", "THE ROAD", "THE TAPE" },
        .reply = { "He says the building hums because it is older than the parking lot around it.", "He says the road hums because every car in Memphis uses it to leave.", "He grins. \"That is the only one that matters.\"" },
        .fr = { 2, 2, 1 }, .fs = 47, .looki = 8, .work = -1, .home = -1, .sched = 0,
        .friend = { "The guide says TINI from 19 Tini 5 is waiting out by the arena door tonight.", "He says recording near the Pyramid puts a ghost in the mix that no studio can fake." }, .pers = P_POLITE },
    { 136, -5.8, 5.6, "HUM", { "I hold the fence and listen. That is all I do.", "People say the Pyramid is a power spot. It is a big room with bad air conditioning.", "If you record here, leave the hum in. It sells.", "They put a Bass Pro on it. You cannot curse a building that sells fishing rods." },
        .q = "CAN YOU HEAR IT?", .opt = { "THE HUM", "SILENCE", "NOTHING" },
        .reply = { "He closes his eyes. \"Right there. Under the traffic.\"", "He says silence is just the hum holding its breath.", "He opens his eyes and says, \"That is what most people hear.\"" },
        .fr = { 1, 2, 2 }, .fs = 48, .looki = 6, .work = -1, .home = -1, .sched = 0,
        .friend = { "Hum says the light on the Pyramid cap was the first thing he ever saw from his window.", "He tells you the last tape sits in the parking lot with TINI." }, .pers = P_QUIRK },
};

// ---------------------------------------------------------------- the seven districts
static const District DIST[NDIST] = {
    { "SMOKEY CITY", 0, B_HW, N_(B_HW), E_HW, N_(E_HW), N_HW, N_(N_HW), { 6, 5, 13 }, 1, 0, 18 },
    { "FRAYSER", 5, B_CA, N_(B_CA), E_CA, N_(E_CA), N_CA, N_(N_CA), { 8, 4, 12 }, 2, 0, -28 },
    { "RALEIGH", 5, B_OM, N_(B_OM), E_OM, N_(E_OM), N_OM, N_(N_OM), { 10, 5, 10 }, 3, 0, 28 },
    { "HYDE PARK", 5, B_WR, N_(B_WR), E_WR, N_(E_WR), N_WR, N_(N_WR), { 3, 5, 11 }, 4, 26, 0 },
    { "WHITEHAVEN - FOUR CORNERS", 6, B_WC, N_(B_WC), E_WC, N_(E_WC), N_WC, N_(N_WC), { 9, 5, 14 }, 1, 0, 18 },
    { "RIVERSIDE WAREHOUSES", 7, B_RV, N_(B_RV), E_RV, N_(E_RV), N_RV, N_(N_RV), { 5, 6, 12 }, 2, 0, 18 },
    { "THE PYRAMID", 8, B_PY, N_(B_PY), E_PY, N_(E_PY), N_PY, N_(N_PY), { 16, 6, 14 }, 3, 0, 18 },
};

// ---------------------------------------------------------------- ground spots used by the world code that still refers
// to old district numbers (kept harmless for the four districts above)
static const float HOLLOW_EMPTY[1][4] = { { -40, -40, -39.99f, -39.99f } };
