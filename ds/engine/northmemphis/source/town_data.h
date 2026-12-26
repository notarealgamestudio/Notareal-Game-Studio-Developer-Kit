// MEMPHIS SIGIL: NORTH MEMPHIS - the open world.
// Four real North Memphis districts, built from the ICW town code:
//   SMOKEY CITY (the main crossroads), FRAYSER, RALEIGH and HYDE PARK.
// Every sign, door, person and line is meant to feel like an old, poor, haunted North Memphis block:
// boarded windows, dead streetlights, red light under a studio door. The 1990s tape stories the people
// tell are real history (Three 6 Mafia's DJs, Tommy Wright III, Children of the Corn, Evil Pimp); the
// crews, the killings and the curse are original fiction.
// Included by world.c after the Bldg / Exit / NpcDef types.
#define NDIST 4
#include "fa_sigil_bin.h"
#include "fa_crypt_bin.h"
#include "fa_liquor_bin.h"
#include "fa_tapes_bin.h"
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

// ---------------------------------------------------------------- 0: SMOKEY CITY
// North Memphis, between Jackson and Chelsea, from Manassas to Watkins. Church to the north-west, record shop
// and the Crypt Studio to the north-east, corner store, boarded house, liquor store and flats on the south side.
static const Bldg B_HW[] = {
    { -34, -38, -8, -12, 7.5f, fa_church_bin, 62, 56, 68, 0, "MT ZION CHURCH", K_LOCKED, 0 },
    { 8, -22, 24, -10, 5.0f, fa_sigil_bin, 44, 38, 50, 0, "SIGIL RECORDS", K_LOCKED, 0 },
    { 27, -22, 38, -10, 4.5f, fa_crypt_bin, 34, 30, 40, 0, "CRYPT STUDIO", K_STUDIO, 0 },
    { -24, 12, -6, 24, 4.5f, fa_quickmart_bin, 58, 54, 62, 1, "CORNER STORE", K_LOCKED, 0 },
    { 9, 14, 19, 24, 4.0f, fa_house_bin, 50, 46, 54, 1, "BOARDED HOUSE", K_LOCKED, 0 },
    { 22, 12, 38, 26, 4.5f, fa_liquor_bin, 56, 44, 52, 1, "LIQUOR", K_LOCKED, 0 },
    { -38, 28, -22, 38, 7.0f, fa_apts_bin, 54, 52, 62, 1, "SMOKEY CITY APTS", K_LOCKED, 0 },
    { 9, 27, 22, 37, 4.5f, fa_bbq_bin, 58, 50, 44, 1, "SMOKEHOUSE", K_LOCKED, 0 },
    { -18, 28, -8, 38, 4.0f, fa_barber_bin, 48, 46, 56, 1, "NORTH CUTS", K_LOCKED, 0 },
};
static const Exit E_HW[] = {
    { 36, -6, "FRAYSER", "The road east runs to Frayser. A: walk it.", 1, 0, 24 },
    { -36, -6, "HYDE PARK", "The road west drops to Hyde Park and the river. A: walk it.", 3, 0, -24 },
};
static const NpcDef N_HW[] = {
    { 105, -14, -8, "DEACON", { "Evening, child. Jackson and Chelsea used to hum on a Friday night. Now only the church does.", "They turned the streetlights off again. I keep the candles lit.", "You hear the bass from under the record shop? That is not a song. That is a door.", "Walk home before the dogs start. Walk fast." },
        .q = "WHAT DO YOU SEE OUT HERE?", .opt = { "ONLY THE DARK", "THE LIGHT IN THE BASEMENT", "THE DOGS" },
        .reply = { "He nods. \"The dark is patient. That is all it is.\"", "He leans on his stick and says, \"Something down there is still mixing.\"", "He says the dogs only bark at people who have already been chosen. Then he smiles." },
        .fr = { 2, 2, 1 }, .fs = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Deacon says he used to press records in this block, before the label burned.", "He gives you a cracked cassette and says it plays something that was never recorded." }, .pers = P_WARM },
    { 106, 12, -7, "MEL", { "You buying or you just standing by the door all night?", "Juicy J was a DJ up here in North Memphis before he ever rapped. Folks say he grabbed the mic when his friends got locked up.", "DJ Paul was a DJ on the south side. They met back in 1991 and called it the Backyard Posse first.", "They cut scary records because they loved scary movies. Halloween. Friday the 13th. You can hear it." },
        .q = "WHAT ARE YOU AFTER?", .opt = { "A RECORD", "A TAPE", "A WAY IN" },
        .reply = { "He taps the sagging shutter. \"Shop is closed. Forever, if you ask the landlord.\"", "He grins and says, \"Everybody on this block has a dub. Most of them are only a stereo and a lot of hiss.\"", "He leans in. \"Try the studio door. Bring your own music. He does not take requests.\"" },
        .fr = { 2, 1, 2 }, .fs = 2, .work = -1, .home = -1, .sched = 0,
        .friend = { "Mel says a sealed dub is only a sealed dub. He still sells them as cursed on the side.", "He tells you he sleeps on the roof of the record store to hear the music through the vents." }, .pers = P_SLY },
    { 107, -11, 10, "LUCY", { "I been in Smokey City forty years. It was a neighbourhood before it was a warning.", "Smokey City runs from Manassas to Watkins, Jackson to Chelsea. Ask anybody older and they will draw it for you.", "The corner store sells milk that expires the day before you buy it.", "My neighbour in the boarded house still moves the curtain every night." },
        .q = "YOU NEW AROUND HERE?", .opt = { "I AM PASSING THROUGH", "WHO LIVES IN THAT HOUSE", "WHAT HAPPENED HERE" },
        .reply = { "She laughs. \"Nobody passes through. They just stay a little longer each night.\"", "She looks at the curtain. The curtain looks back. \"Nobody. Not anymore.\"", "\"Plant closed. Labels left. The ones who stayed started making their own music. Then the night started playing it back.\"" },
        .fr = { 2, 2, 2 }, .fs = 3, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Lucy says her late husband's voice is on a tape somewhere in the Crypt. She does not want it back.", "She tells you to knock on her window if the streetlights come on by themselves." }, .pers = P_GRUFF },
    { 108, 25, 9, "TAPE", { "I sell dub. All sales final. Some sell more than once.", "You want the B-side? So does the B-side.", "Tommy Wright III was fifteen when he cut Memphis Massacre in a single day. Sold dubs out of a backpack. That is the real Memphis tape story.", "You want the truth about any tape? A 4-track, an 808 and a little hiss." },
        .q = "HOW MUCH?", .opt = { "ONE TAPE", "WHAT IS ON IT", "I HAVE NO MONEY" },
        .reply = { "He says, \"For you? One favour. I will collect.\"", "He says, \"The same thing that is on every tape. You, eventually.\"", "He pushes one into your hand anyway. \"Family price.\"" },
        .fr = { 1, 2, 2 }, .fs = 4, .work = -1, .home = -1, .sched = 0,
        .friend = { "Tape says Tommy Wright sold his first dubs from a backpack and later moved out to Four Corners, past Whitehaven.", "He plays you his favourite dub. Behind the drums, faintly, you hear your own voice." }, .pers = P_QUIRK },
    { 109, 32, -14, "THE WATCHER", { "...", "You feel him counting the steps you take.", "He tilts his head at the Crypt Studio door.", "He lifts one finger to his mouth." },
        .q = "WHO ARE YOU?", .opt = { "A NEIGHBOUR", "NOBODY", "WHO ARE YOU" },
        .reply = { "He repeats the word neighbour, slowly, like it is a joke he has heard before.", "He nods. \"Good. Nobody goes far around here.\"", "He points at the studio, then at your chest." },
        .fr = { 1, 1, 1 }, .fs = 5, .work = -1, .home = -1, .sched = 0,
        .friend = { "The Watcher says he has seen twelve people walk into the Crypt Studio. He does not say how many walked out.", "He gives you a brass key with no teeth. It is warm." }, .pers = P_DEADPAN },
};

// ---------------------------------------------------------------- 1: FRAYSER
// A strip of motels, pawn shops, tape rooms and funeral homes along Frayser Boulevard. Neon still flickers.
static const Bldg B_CA[] = {
    { -36, -34, -10, -22, 6.0f, fa_motel_bin, 64, 48, 52, 0, "FRAYSER MOTEL", K_LOCKED, 0 },
    { 10, -34, 34, -20, 5.0f, fa_pawn_bin, 50, 48, 58, 0, "PAWN AND GOLD", K_LOCKED, 0 },
    { -34, -10, -10, 2, 5.0f, fa_tapes_bin, 44, 40, 50, 0, "TAPE ROOM", K_LOCKED, 0 },
    { 10, -8, 32, 4, 4.5f, fa_apts2_bin, 54, 50, 58, 0, "FRAYSER FLATS", K_LOCKED, 0 },
    { -34, 12, -10, 26, 4.5f, fa_laundry_bin, 54, 52, 56, 1, "WASH HOUSE", K_LOCKED, 0 },
    { 10, 14, 34, 28, 5.0f, fa_house2_bin, 46, 44, 50, 1, "FRAYSER FUNERAL", K_LOCKED, 0 },
};
static const Exit E_CA[] = {
    { -36, -6, "SMOKEY CITY", "West again to Smokey City. A: walk it.", 0, 33, 0 },
    { 0, 36, "AUSTIN PEAY HWY", "The bus south to Raleigh. A: ride it.", 2, 0, 30 },
};
static const NpcDef N_CA[] = {
    { 100, -6, -8, "BIG ROY", { "Motel's full. It has been full since the storm and nobody has checked out.", "Frayser used to be its own town before Memphis swallowed it. It still keeps its own hours.", "I mind the desk. I mind the door. I do not mind the noises upstairs.", "Do not take room 9." },
        .q = "RENT IS CHEAP. WHY?", .opt = { "I WILL TAKE ROOM 9", "WHO STAYS HERE", "WHO IS UPSTAIRS" },
        .reply = { "He slides a key across the desk without looking at your face. \"Checkout is never.\"", "He says workers, strays, people waiting on a bus that does not come.", "He turns the television up. It is not plugged in." },
        .fr = { 2, 2, 1 }, .fs = 6, .work = -1, .home = -1, .sched = 0,
        .friend = { "Big Roy says he has been turning the register over for years and it always totals the same number.", "He tells you the motel was built on top of an old recording studio. You can hear it in the walls." }, .pers = P_TOUGH },
    { 101, 12, -12, "NEVA", { "I pawn my records one at a time. The man gives me less each week.", "Tommy Wright III put a real mugshot on the cover of Runnin-N-Gunnin in 94. Police had just picked him up with a gun. He made it his album art.", "Street Smart Records. Ten Wanted Men. Lil Ramsey, Princess Loko, Project Pimp. People say those names like family.", "If you see a blue label on a tape, that one is mine." },
        .q = "ARE YOU LOOKING FOR SOMETHING?", .opt = { "A BLUE LABEL", "WHAT DOES HE PAWN", "I WILL WATCH FOR IT" },
        .reply = { "She grabs your arm. \"Do not play it. Just bring it to me.\"", "She says everything. Every guitar that cries. Every ring that runs.", "She thanks you and wraps her coat tighter." },
        .fr = { 2, 2, 2 }, .fs = 7, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Neva says the blue tape has her uncle's last session on it, and something recorded under the session.", "She hums two bars for you. You know the song, though you have never heard it." }, .pers = P_NERVOUS },
    { 102, -6, 14, "SISTER CASS", { "Wash house is open late. Bring your own soap and do not use machine four.", "I wash clothes for the dead. Somebody has to.", "Machine four has been turning since before I worked here.", "I am not scared of ghosts. I am scared of the living, so mind your manners." },
        .q = "WHAT IS WRONG WITH MACHINE FOUR?", .opt = { "I WILL AVOID IT", "WHO USES IT", "SHOW ME" },
        .reply = { "She nods behind a stack of sheets. Good, she says. You are smart.", "She shrugs. Nobody. Not for some time.", "She lifts the lid with a pair of tongs. Inside is black water and a single gold button." },
        .fr = { 1, 2, 2 }, .fs = 8, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Sister Cass says the wash house keeps the neighbourhood clean. She means it both ways.", "She tells you she knows a song that can wash a tape clean. She starts to hum it." }, .pers = P_SHARP },
    { 103, 20, 10, "MOOK", { "Funeral home got a full calendar and no bodies. Make that make sense.", "They hold the viewings at midnight now. Cheaper rates.", "My cousin works the night shift. He says the caskets are all empty.", "If you hear singing from behind the parlour, do not open the door." },
        .q = "WHAT IS GOING ON IN THERE?", .opt = { "WHO IS BEING BURIED", "WHAT HEARD YOU SING", "NOT MY BUSINESS" },
        .reply = { "He nods at the closed sign. \"Ask the ones who keep coming back.\"", "He lowers his voice. \"My cousin says the dead sing for the studio. They do not need bodies for that.\"", "He says fair enough and tells you the bus times anyway." },
        .fr = { 2, 1, 2 }, .fs = 9, .work = -1, .home = -1, .sched = 0,
        .friend = { "Mook says the parlour pays him in cash and silence. He values the silence more.", "He admits he has heard the singing. He says it is good. That is what worries him." }, .pers = P_TALKATIVE },
};

// ---------------------------------------------------------------- 2: RALEIGH
// A strip mall parking lot out on Austin Peay Highway, a few blocks from Raleigh Springs. The shops are
// boarded, the streetlamp buzzes, the lot is almost empty.
static const Bldg B_OM[] = {
    { -38, -30, -26, -12, 5.0f, fa_quickmart_bin, 56, 54, 58, 0, "RALEIGH GROCERY", K_LOCKED, 0 },
    { -26, -30, -16, -12, 4.5f, fa_bbq_bin, 52, 46, 44, 0, "RALEIGH BAR-B-Q", K_LOCKED, 0 },
    { -16, -32, 6, -12, 6.0f, fa_apts2_bin, 52, 50, 58, 0, "RALEIGH HOMES", K_LOCKED, 0 },
    { 6, -30, 18, -12, 5.0f, fa_tapes_bin, 42, 38, 48, 0, "RALEIGH TAPES", K_LOCKED, 0 },
    { 18, -30, 28, -12, 4.5f, fa_liquor_bin, 52, 42, 50, 0, "RALEIGH LIQUOR", K_LOCKED, 0 },
    { 28, -30, 38, -12, 4.5f, fa_barber_bin, 46, 44, 54, 0, "RALEIGH FADES", K_LOCKED, 0 },
};
static const Exit E_OM[] = {
    { 0, 36, "BUS STOP", "Route 9 back to Frayser. A: ride it.", 1, 0, 28 },
};
static const NpcDef N_OM[] = {
    { 106, -4, -6, "SHORTY", { "Raleigh used to have the best bar-b-q in Tennessee. Now it has me.", "You hear that hum? That is the whole block pretending the lights still work.", "Lil Grimm from Children of the Corn said it plain: it was never Satanism. It was about surviving the streets.", "Austin Peay Highway runs straight out past Raleigh Springs. Everybody young here is trying to get out that way." },
        .q = "WHAT DO YOU DO ALL DAY?", .opt = { "LISTEN TO THE BLOCK", "CHECK THE OLD SHOP", "LOOK FOR A WAY OUT" },
        .reply = { "He grins. \"That is all there is to do. That is all there has ever been to do.\"", "He shakes his head. \"Boarded since the storm. But I hear a drum machine in there most nights.\"", "He points to the bus stop. \"It comes at six. It has never come yet. I wait anyway.\"" },
        .fr = { 2, 2, 1 }, .fs = 10, .work = -1, .home = -1, .sched = 0,
        .friend = { "Shorty says Raleigh has a heartbeat. He says it matches whatever song is playing under the record shop.", "He gives you a drumstick snapped in half. He says it still counts beats." }, .pers = P_CHEERFUL },
    { 107, 12, 10, "GRACE", { "I sit on this bench every night. I like to count the lit windows.", "There is one. It is mine.", "Children of the Corn were kids from around here. They pressed their own tapes because nobody else would.", "If you go down there, bring me back anything of his." },
        .q = "WHAT SHOULD I BRING BACK?", .opt = { "HIS TAPE", "HIS NAME", "HIS SONG" },
        .reply = { "She nods. \"If it plays his voice, that is enough. I do not need the rest.\"", "She writes his name on a scrap of paper and folds it into your palm.", "She laughs, soft and sad. \"You will not have to bring it. It will follow you home.\"" },
        .fr = { 2, 2, 2 }, .fs = 11, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Grace says she has not heard her son's song, but she hears people humming it on the bus.", "She says if you ever put it on a tape, not to play it backwards. Then she says she does not know why she said that." }, .pers = P_POLITE },
    { 108, 26, -4, "DEE", { "The barber cut hair in this lot for thirty years. He never cut nobody's hair, though.", "He kept a chair, a mirror and a razor he never opened.", "They say the razor is still in there under the mirror.", "I do not want it. I just want to stop thinking about it." },
        .q = "DO YOU BELIEVE THE STORIES?", .opt = { "I BELIEVE THEM", "THEY ARE JUST STORIES", "WHAT STORIES" },
        .reply = { "She lets out a breath she has been holding all night.", "She looks back at the shop. The shop does not look back. That helps a little.", "She says the stories are why nobody in Raleigh cuts their hair after dark." },
        .fr = { 1, 2, 2 }, .fs = 12, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "Dee says the razor in the barber shop is the only thing in Raleigh that has never been used.", "She tells you where the back door of the barber shop is. She says it is boarded. Then she says it is not." }, .pers = P_SHARP },
};

// ---------------------------------------------------------------- 3: HYDE PARK
// The dead end at the bend of the Wolf River, south of Chelsea Avenue, where Cypress Creek comes through.
// Fog, a dark river, one streetlight.
static const Bldg B_WR[] = {
    { -36, -34, -10, -20, 5.0f, fa_house_bin, 44, 42, 50, 0, "HYDE PARK HOUSE", K_LOCKED, 0 },
    { 10, -34, 34, -22, 4.5f, fa_house2_bin, 46, 44, 50, 0, "THE LAST HOUSE", K_LOCKED, 0 },
    { -34, 14, -12, 30, 5.0f, fa_apts_bin, 50, 48, 56, 1, "HYDE PARK APTS", K_LOCKED, 0 },
    { 12, 16, 36, 30, 4.5f, fa_church_bin, 52, 48, 56, 1, "HYDE PARK MISSION", K_LOCKED, 0 },
};
static const Exit E_WR[] = {
    { 0, -36, "CHELSEA AVE", "The road north climbs back to Smokey City. A: walk it.", 0, -33, 0 },
};
static const NpcDef N_WR[] = {
    { 109, -4, -4, "JONAH", { "River is high tonight. It carries sound better than water.", "Hyde Park sits right here at the bend. Wolf River on one side, Cypress Creek cutting through the middle.", "You can hear the studio's music come down the current, if you stand still long enough.", "Do not walk toward the sound. It is not coming from upriver." },
        .q = "WHAT DO I LISTEN FOR?", .opt = { "A SONG", "A VOICE", "MY NAME" },
        .reply = { "He nods. \"A bass line. Slow. Like something breathing.\"", "He tilts his head. \"You will know whose voice. That is the problem with it.\"", "He does not answer. He is looking past you, down at the water." },
        .fr = { 2, 2, 1 }, .fs = 13, .work = -1, .home = -1, .sched = 0,
        .friend = { "Jonah says the river is the only thing in the city that has never lied to him.", "He tells you that whatever goes into the river comes back in the music, and the music always comes back." }, .pers = P_QUIRK },
    { 110, 14, 8, "NIGHT NURSE", { "I work at the mission. I make soup and I count the ones who leave their beds.", "Three last night. They were all humming the same tune.", "They walk toward the river and come back smiling with wet shoes.", "I do not ask them where they went. I do not want to know the answer." },
        .q = "CAN I HELP AT THE MISSION?", .opt = { "I CAN BRING SOUP", "WHAT ARE THEY HUMMING", "I WILL STAY HERE" },
        .reply = { "She smiles for the first time. \"Soup would be a blessing.\"", "She hums two notes. You stop humming them. She notices.", "She says that is wise, and hands you a blanket anyway." },
        .fr = { 2, 2, 2 }, .fs = 14, .fem = 1, .work = -1, .home = -1, .sched = 0,
        .friend = { "The Night Nurse says the mission keeps its lights on all night on purpose.", "She tells you the beds that empty every night are always the same three, and they are always made in the morning." }, .pers = P_WARM },
    { 111, 26, 6, "OLD REMY", { "I fish at night. I have not caught a fish since the labels shut down.", "Evil Pimp and Krucifix Klan came up out of Memphis horrorcore. Slaughterhouse Records, recording from 1996, Da Exorcist Returns. It was theatre, and everybody in it knew it.", "I have caught cassettes, though. Twenty of them. All the same song.", "I threw them back. They washed up on my porch the next morning." },
        .q = "DO YOU WANT THE TAPE?", .opt = { "I WILL TAKE IT", "PLAY IT FIRST", "THROW IT BACK" },
        .reply = { "He puts it in your hand. It is warm, like it has been in a pocket for years.", "He puts it to his ear. His face changes. He gives it to you without a word.", "He laughs, then grips your shoulder. \"I have thrown it back nine times.\"" },
        .fr = { 2, 1, 1 }, .fs = 15, .work = -1, .home = -1, .sched = 0,
        .friend = { "Old Remy says the river keeps returning the tapes because it does not want them either.", "He tells you the song on the tape is the first one the Crypt Studio ever cut. It was cut by the river." }, .pers = P_DEADPAN },
};

// ---------------------------------------------------------------- the four districts
static const District DIST[NDIST] = {
    { "SMOKEY CITY", 0, B_HW, N_(B_HW), E_HW, N_(E_HW), N_HW, N_(N_HW), { 6, 5, 13 }, 1, 0, 18 },
    { "FRAYSER", 5, B_CA, N_(B_CA), E_CA, N_(E_CA), N_CA, N_(N_CA), { 8, 4, 12 }, 2, 0, 40 },
    { "RALEIGH", 1, B_OM, N_(B_OM), E_OM, N_(E_OM), N_OM, N_(N_OM), { 10, 5, 10 }, 3, 0, -30 },
    { "HYDE PARK", 5, B_WR, N_(B_WR), E_WR, N_(E_WR), N_WR, N_(N_WR), { 3, 5, 11 }, 4, 0, -28 },
};

// ---------------------------------------------------------------- ground spots used by the world code that still refers
// to old district numbers (kept harmless for the four districts above)
static const float HOLLOW_EMPTY[1][4] = { { -40, -40, -39.99f, -39.99f } };
