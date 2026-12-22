// ICW story engine: a small script interpreter (verbs after SvR 2010's season scripts), drama scenes with a
// talk camera, chapter title cards, face/heel choices, free roam between scenes, and story matches.
#include "icw.h"
#include <string.h>
#include <stdio.h>

#include "font_ui_bin.h"
#include "font_big_bin.h"

extern int world_story, world_quit_story;
extern const char *world_goal;

// ---------------------------------------------------------------- script format
enum { OP_LOC, OP_CHAR, OP_POSE, OP_WALK, OP_MSG, OP_NARR, OP_TITLE, OP_BRANCH, OP_IFB, OP_ALIGN, OP_GOAL,
       OP_MATCH, OP_IFWIN, OP_GOTO, OP_LABEL, OP_MONEY, OP_HIDE, OP_END, OP_ENDCH, OP_IFHEEL, OP_FIN };
enum { LOC_BACK, LOC_RING };
enum { PZ_STAND, PZ_CROSS, PZ_POINT, PZ_ANGRY, PZ_LAUGH, PZ_SHRUG, PZ_HAND, PZ_CHEER, PZ_DOWN };
typedef struct { u8 op; s16 a, b, c, d; const char *s1, *s2; } Cmd;

#define K_LOC(l)              { OP_LOC, l, 0, 0, 0, 0, 0 }
#define K_CHAR(sl, id, x, z, yaw) { OP_CHAR, sl, id, x, z, 0, 0 }, { OP_POSE, sl, PZ_STAND, yaw, 1, 0, 0 }
#define K_POSE(sl, p)         { OP_POSE, sl, p, 0, 0, 0, 0 }
#define K_WALK(sl, x, z)      { OP_WALK, sl, x, z, 0, 0, 0 }
#define K_SAY(sl, txt)        { OP_MSG, sl, -1, 0, 0, txt, 0 }
#define K_SAYTO(sl, to, txt)  { OP_MSG, sl, to, 0, 0, txt, 0 }
#define K_NARR(txt)           { OP_NARR, 0, 0, 0, 0, txt, 0 }
#define K_TITLE(n, t, q)      { OP_TITLE, n, 0, 0, 0, t, q }
#define K_BRANCH(a, b)        { OP_BRANCH, 0, 0, 0, 0, a, b }
#define K_IFB(n, lab)         { OP_IFB, n, lab, 0, 0, 0, 0 }
#define K_ALIGN(d)            { OP_ALIGN, d, 0, 0, 0, 0, 0 }
#define K_GOAL(txt)           { OP_GOAL, 0, 0, 0, 0, txt, 0 }
#define K_MATCH(opp)          { OP_MATCH, opp, 0, 0, 0, 0, 0 }
#define K_MATCHT(opp, mt)     { OP_MATCH, opp, mt, 0, 0, 0, 0 }   /* the chapter picks its stipulation: singles, no DQ, cage, last man standing */
#define K_IFWIN(lab)          { OP_IFWIN, lab, 0, 0, 0, 0, 0 }
#define K_GOTO(lab)           { OP_GOTO, lab, 0, 0, 0, 0, 0 }
#define K_LABEL(lab)          { OP_LABEL, lab, 0, 0, 0, 0, 0 }
#define K_MONEY(n)            { OP_MONEY, n, 0, 0, 0, 0, 0 }
#define K_HIDE(sl)            { OP_HIDE, sl, 0, 0, 0, 0, 0 }
#define K_ENDCH(n)            { OP_ENDCH, n, 0, 0, 0, 0, 0 }
#define K_END(n)              { OP_END, n, 0, 0, 0, 0, 0 }
#define K_FIN(n)              { OP_FIN, n, 0, 0, 0, 0, 0 }

// coordinates are decimetres
// ---------------------------------------------------------------- Chapter 1 scripts (Rumble Roses-style: drama -> match -> fallout)
static const Cmd CH1_STEVE[] = {
    K_TITLE(1, "BAD HARVEST", "\"Corn don't care how tough you are.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_STEVE, -6, 4, 150), K_CHAR(1, C_REBECCA, 6, 6, 210), K_CHAR(2, C_CLIFF, 22, -8, 270),
    K_SAYTO(1, 0, "Feed bill came today, Steve. Four hundred dollars."),
    K_SAYTO(0, 1, "And the corn came in at half. I know."),
    K_POSE(1, PZ_CROSS),
    K_SAYTO(1, 0, "So we need tonight's purse. All of it."),
    K_WALK(2, 10, -4),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Steve! Big news! I booked you in the opener!"),
    K_SAYTO(0, 2, "Who am I working?"),
    K_POSE(2, PZ_POINT),
    K_SAYTO(2, 0, "Austin! From the Quick Mart! He sponsors us. Or we sponsor him. One of those."),
    K_CHAR(3, C_AUSTIN, -24, -10, 60), K_WALK(3, -10, -6),
    K_SAYTO(3, 0, "Steve. Guess it's you and me tonight."),
    K_POSE(3, PZ_HAND),
    K_SAYTO(3, 0, "Friendly match. No hard feelings either way."),
    K_BRANCH("SHAKE HIS HAND", "BRUSH PAST HIM"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 3, "Friendly. But I'm still taking that purse home."),
    K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "Wouldn't expect anything less, farmer."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_ANGRY),
    K_SAYTO(0, 3, "Nothing's friendly when the feed bill's due."),
    K_POSE(3, PZ_SHRUG),
    K_SAYTO(3, 0, "...Okay. Noted."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_POSE(1, PZ_STAND),
    K_SAYTO(1, 0, "I'll be in your corner. Like always."),
    K_GOAL("Meet the fans on Bridgeport Way, then get to the ICW ARENA for your match with Austin."),
    K_MATCH(C_AUSTIN),
    K_LOC(LOC_RING),
    K_CHAR(0, C_STEVE, -6, 4, 120), K_CHAR(1, C_REBECCA, -12, 12, 90), K_CHAR(3, C_AUSTIN, 8, 2, 250), K_HIDE(2),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN),
    K_SAYTO(3, 0, "Get up. You almost had me, and you know it."),
    K_SAYTO(1, 0, "Losing pays half. Half's better than nothing."),
    K_MONEY(60), K_GOTO(21),
    K_LABEL(20),
    K_POSE(0, PZ_CHEER), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "We did it! Feed bill's covered!"),
    K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "Good match. Tell the cows I said hi."),
    K_MONEY(120),
    K_LABEL(21),
    K_CHAR(2, C_JOE, 30, -20, 230), K_WALK(2, 18, -6),
    K_POSE(2, PZ_POINT),
    K_SAYTO(2, 0, "Hey! YOU. Somebody broke my Hounds high score at Holo Hits."),
    K_SAYTO(0, 2, "Joe, I haven't even played it."),
    K_SAYTO(2, 0, "The initials on the board say S-T-V. Think about it, Steve."),
    K_POSE(2, PZ_ANGRY),
    K_SAYTO(2, 0, "That's exactly what somebody who played it would say."),
    K_ENDCH(1),
};

static const Cmd CH1_AUSTIN[] = {
    K_TITLE(1, "OPEN 24 HOURS", "\"Somebody has to watch the register.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_AUSTIN, -4, 4, 140), K_CHAR(2, C_CLIFF, 8, 0, 240),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Austin! Quick Mart's sponsoring the whole show tonight. Your boss called. Twice."),
    K_SAYTO(0, 2, "He wants me to wrestle in the uniform. For the brand."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "The brand! Love it. What's a brand?"),
    K_NARR("Austin's phone buzzes. A text from the night shift: SOMEBODY IN A WHITE MASK JUST HIT THE REGISTER."),
    K_POSE(0, PZ_ANGRY),
    K_SAYTO(0, 2, "The Thief. Again."),
    K_CHAR(3, C_DANNY, -26, -12, 60), K_WALK(3, -12, -6),
    K_POSE(3, PZ_CROSS),
    K_SAYTO(3, 0, "Thief says hi. He also says you're not leaving this building tonight."),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 3, "Oh good, a match! I'll put it on the card!"),
    K_BRANCH("STAY AND FIGHT", "SHOVE PAST HIM"),
    K_IFB(1, 10),
    K_SAYTO(0, 3, "Fine. I'll go through you, then I'll find him."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_ANGRY),
    K_SAYTO(0, 3, "Move. I've got a store to check on."),
    K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "Store's closed, cashier. You've got a match."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_GOAL("Check on the QUICK MART if you want, then get back to the ICW ARENA. Danny is waiting."),
    K_MATCH(C_DANNY),
    K_LOC(LOC_RING),
    K_CHAR(0, C_AUSTIN, -4, 4, 120), K_CHAR(3, C_DANNY, 8, 0, 250), K_HIDE(2),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "He said you'd be easy. He was right."),
    K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN),
    K_SAYTO(0, 3, "Who hired you? Where is he?"),
    K_SAYTO(3, 0, "...Check the register tape, cashier."),
    K_MONEY(100),
    K_LABEL(21),
    K_NARR("Back at the Quick Mart, the register drawer is open and empty. In its place sits a single playing card: a joker wearing a white mask."),
    K_ENDCH(1),
};

static const Cmd CH1_CAW_M[] = {
    K_TITLE(1, "THE ROOKIE", "\"Everybody starts on the bottom of the card.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(2, C_CLIFF, 8, 0, 240),
    K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "So you're the new signing! Sign here. And here. And... no, that one's my grocery list."),
    K_SAYTO(0, 2, "When do I wrestle?"),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Tonight! Against... let me check... Joe!"),
    K_CHAR(3, C_JOE, -26, -12, 60), K_WALK(3, -12, -6),
    K_POSE(3, PZ_POINT),
    K_SAYTO(3, 0, "Why do you keep following me?"),
    K_SAYTO(0, 3, "I literally just got here."),
    K_SAYTO(3, 0, "That's what somebody who's been following me would say."),
    K_BRANCH("LAUGH IT OFF", "GET IN HIS FACE"),
    K_IFB(1, 10),
    K_POSE(0, PZ_LAUGH),
    K_SAYTO(0, 3, "Relax, man. See you in the ring."),
    K_POSE(3, PZ_SHRUG),
    K_SAYTO(3, 0, "...Okay. But I'm watching you."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_ANGRY),
    K_SAYTO(0, 3, "You want a reason to be paranoid? Tonight I'll give you one."),
    K_POSE(3, PZ_ANGRY),
    K_SAYTO(3, 0, "I KNEW it."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_GOAL("Explore Lakewood and meet the fans, then head into the ICW ARENA for your debut against Joe."),
    K_MATCH(C_JOE),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(3, C_JOE, 8, 0, 250), K_HIDE(2),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_CHEER),
    K_SAYTO(3, 0, "See? They sent you to soften me up. Didn't work."),
    K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN),
    K_SAYTO(3, 0, "Okay. You're not a plant. Probably."),
    K_MONEY(80),
    K_LABEL(21),
    K_NARR("High above the ring, someone in a white mask and a grey hoodie writes a name on a playing card. Yours."),
    K_ENDCH(1),
};

static const Cmd CH1_CAW_F[] = {
    K_TITLE(1, "THE ROOKIE", "\"Everybody starts on the bottom of the card.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(2, C_CLIFF, 10, 2, 240),
    K_CHAR(3, C_MICHELLE, -12, -6, 60),
    K_POSE(3, PZ_CROSS),
    K_SAYTO(3, 2, "Cliff hired ANOTHER rookie? Great. More babysitting."),
    K_SAYTO(0, 3, "I'm here to wrestle."),
    K_POSE(3, PZ_POINT),
    K_SAYTO(3, 0, "You're here to lose. To me. Tonight."),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 3, "That's a great idea, Michelle! Booked!"),
    K_POSE(3, PZ_ANGRY),
    K_SAYTO(3, 2, "...I wasn't asking you."),
    K_BRANCH("STAY COOL", "FIRE BACK"),
    K_IFB(1, 10),
    K_SAYTO(0, 3, "Then I guess I'll see you out there."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_POINT),
    K_SAYTO(0, 3, "Babysit this. Tonight, in the middle of the ring."),
    K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "Oh, she's got a mouth. This'll be fun."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_GOAL("Explore Lakewood and meet the fans, then head into the ICW ARENA for your debut against Michelle."),
    K_MATCH(C_MICHELLE),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(3, C_MICHELLE, 8, 0, 250), K_CHAR(1, C_REBECCA, -14, 12, 70), K_HIDE(2),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "Welcome to ICW, rookie. Clean the ring on your way out."),
    K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN), K_POSE(0, PZ_CHEER),
    K_MONEY(80),
    K_LABEL(21),
    K_SAYTO(1, 0, "Michelle's like that with everybody. Don't let her get to you."),
    K_POSE(1, PZ_HAND),
    K_SAYTO(1, 0, "I'm Rebecca. The women's title's open, you know. Might be you and me someday."),
    K_ENDCH(1),
};


// ---------------------------------------------------------------- Chapter 2
static const Cmd CH2_STEVE[] = {
    K_TITLE(2, "HIGH SCORE", "\"S-T-V. Think about it.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_STEVE, -6, 4, 150), K_CHAR(1, C_REBECCA, 6, 6, 210), K_CHAR(3, C_JOE, 24, -10, 270),
    K_SAYTO(1, 0, "Joe's been telling the whole locker room you cheated at a video game."),
    K_SAYTO(0, 1, "I was pulling weeds at six this morning. When would I play Hounds?"),
    K_WALK(3, 12, -4), K_POSE(3, PZ_POINT),
    K_SAYTO(3, 0, "Dex says that score got set Tuesday night. Where were you Tuesday night, Steve?"),
    K_SAYTO(0, 3, "Asleep. Farmers do that."),
    K_POSE(3, PZ_ANGRY),
    K_SAYTO(3, 0, "Convenient. Cliff already booked it. You and me. Tonight."),
    K_BRANCH("OFFER TO PROVE IT", "TELL HIM TO GROW UP"),
    K_IFB(1, 10),
    K_SAYTO(0, 3, "After the match, we go look at that cabinet together. Deal?"),
    K_POSE(3, PZ_SHRUG),
    K_SAYTO(3, 0, "...Deal. But I'm bringing a witness."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 3, "It's a video game, Joe. Some of us have real problems."),
    K_SAYTO(3, 0, "That's what they WANT you to think."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_POSE(1, PZ_STAND),
    K_SAYTO(1, 0, "Go look at that machine before the show. Something's off."),
    K_GOAL("Check the HOUNDS cabinet at HOLO HITS if you want, then head to the ICW ARENA to face Joe."),
    K_MATCH(C_JOE),
    K_LOC(LOC_RING),
    K_CHAR(0, C_STEVE, -6, 4, 120), K_CHAR(1, C_REBECCA, -12, 12, 90), K_CHAR(3, C_JOE, 8, 2, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_CHEER),
    K_SAYTO(3, 0, "Justice! For the leaderboard!"),
    K_MONEY(60), K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN),
    K_SAYTO(0, 3, "Now will you listen to me?"),
    K_MONEY(120),
    K_LABEL(21),
    K_CHAR(2, C_CLIFF, 30, -20, 230), K_WALK(2, 18, -6),
    K_SAYTO(2, 0, "Fellas! Dex from Holo Hits dropped this off. Said it was taped to the Hounds machine."),
    K_NARR("Cliff holds up a playing card: a joker in a white mask. On the back, in marker: S-T-V. STEVE'S TURN. VERY SOON."),
    K_POSE(3, PZ_STAND),
    K_SAYTO(3, 0, "...Okay. So it wasn't you. It was somebody who wants me to THINK it was you."),
    K_SAYTO(0, 3, "For once, Joe, I think you're right."),
    K_ENDCH(2),
};

static const Cmd CH2_AUSTIN[] = {
    K_TITLE(2, "SESSION ONE", "\"Tell me who you are when nobody's watching.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_AUSTIN, -4, 4, 140), K_CHAR(2, C_CLIFF, 10, 0, 240),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Austin! The network sent us a talent consultant. Dr. Vane. Very fancy. She has a clipboard."),
    K_NARR("A note is taped to Austin's locker: \"Session one. Tonight you wrestle Squid. Tell me who you are when nobody's watching. - Dr. V\""),
    K_SAYTO(0, 2, "Squid? He's the nicest guy in the building. Why would I fight Squid?"),
    K_CHAR(3, C_SQUID, -28, -12, 60), K_WALK(3, -14, -4),
    K_SAYTO(3, 0, "Austin. I gotta tell you something. The register. The robbery. I think... I think it was me."),
    K_SAYTO(0, 3, "Squid. You were at the claw machine all night. Heather was with you."),
    K_POSE(3, PZ_SHRUG),
    K_SAYTO(3, 0, "I know. I know that. But what if I did it and I just don't remember?"),
    K_BRANCH("TALK HIM THROUGH IT", "LET HIM WONDER"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 3, "Then we check. Heather saw you. The tape shows a guy half your size. Those are facts, Squid."),
    K_POSE(3, PZ_STAND),
    K_SAYTO(3, 0, "...Facts. Okay. Yeah. Thanks, pal."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 3, "I don't have time for this tonight. We'll settle it in the ring."),
    K_NARR("Squid nods and looks at the floor. Austin wishes he'd said something else."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 3, "Either way, you two are booked! Doctor's orders. Ha! Get it?"),
    K_GOAL("Take a walk down Bridgeport Way to clear your head, then head to the ICW ARENA. Squid is waiting."),
    K_MATCH(C_SQUID),
    K_LOC(LOC_RING),
    K_CHAR(0, C_AUSTIN, -4, 4, 120), K_CHAR(3, C_SQUID, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_HAND),
    K_SAYTO(3, 0, "Sorry! Sorry. Was that too hard? Here, lemme help you up."),
    K_MONEY(50), K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(0, 3, "You okay, big man?"),
    K_SAYTO(3, 0, "Yeah. Good match. Hey... I didn't rob the store, did I?"),
    K_SAYTO(0, 3, "No, Squid. You didn't."),
    K_MONEY(100),
    K_LABEL(21),
    K_NARR("In the front row, a woman with a clipboard writes one line and underlines it twice. When Austin looks again, the seat is empty."),
    K_ENDCH(2),
};

static const Cmd CH2_CAW_M[] = {
    K_TITLE(2, "HIRED MUSCLE", "\"The pay's better on our side.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(2, C_CLIFF, 10, 0, 240),
    K_SAYTO(2, 0, "Rookie! You got fan mail already! Well. One piece. It was under your locker door."),
    K_NARR("It is a playing card: a joker in a white mask. Your ring name is written across it in marker."),
    K_CHAR(3, C_DANNY, -28, -12, 60), K_WALK(3, -14, -4),
    K_POSE(3, PZ_CROSS),
    K_SAYTO(3, 0, "Boss liked your debut. Says you got potential. Says the pay's better on our side."),
    K_BRANCH("TURN HIM DOWN", "HEAR HIM OUT"),
    K_IFB(1, 10),
    K_SAYTO(0, 3, "Tell your boss I already have a job."),
    K_POSE(3, PZ_ANGRY),
    K_SAYTO(3, 0, "Wrong answer, rookie."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_SAYTO(0, 3, "How much better?"),
    K_POSE(3, PZ_LAUGH),
    K_SAYTO(3, 0, "First you gotta survive me. Call it an interview."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 3, "Ooh, a grudge! I'll put it on the card!"),
    K_GOAL("Get ready however you like, then head into the ICW ARENA. Danny is waiting."),
    K_MATCH(C_DANNY),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(3, C_DANNY, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(3, PZ_CROSS),
    K_SAYTO(3, 0, "Offer still stands, rookie. Think it over."),
    K_MONEY(40), K_GOTO(21),
    K_LABEL(20),
    K_POSE(3, PZ_DOWN),
    K_SAYTO(3, 0, "He's gonna love you. Or hate you. Same thing with him."),
    K_MONEY(100),
    K_LABEL(21),
    K_CHAR(2, C_STEVE, 30, -20, 230), K_WALK(2, 18, -4),
    K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "Saw the whole thing. I'm Steve. Anybody who gets one of those joker cards ends up needing friends around here."),
    K_ENDCH(2),
};

static const Cmd CH2_CAW_F[] = {
    K_TITLE(2, "THE COMMON WOMAN", "\"No hard feelings. Mostly.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(1, C_REBECCA, 8, 2, 240),
    K_SAYTO(1, 0, "Cliff put us against each other tonight. Winner's the number one contender for the women's title."),
    K_SAYTO(0, 1, "You're the first person here who's been nice to me."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "I'll still be nice. Right after I pin you."),
    K_CHAR(3, C_MICHELLE, -28, -12, 60), K_WALK(3, -14, -4),
    K_POSE(3, PZ_CROSS),
    K_SAYTO(3, 0, "Aw. The rookie and the farm girl. Whoever wins, I'm taking it from you anyway."),
    K_BRANCH("PROMISE A CLEAN MATCH", "WHATEVER IT TAKES"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "Clean match. Best woman wins."),
    K_SAYTO(1, 0, "Wouldn't want it any other way."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 1, "I like you, Rebecca. But I'm doing whatever it takes."),
    K_POSE(1, PZ_SHRUG),
    K_SAYTO(1, 0, "...Huh. Okay. Good to know."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_GOAL("Meet the fans in Lakewood, then head into the ICW ARENA for the contender's match with Rebecca."),
    K_MATCH(C_REBECCA),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(1, C_REBECCA, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_HAND),
    K_SAYTO(1, 0, "You pushed me harder than Michelle ever has. Get up. We're not done, you and me."),
    K_MONEY(50), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN),
    K_SAYTO(1, 0, "You earned it. Go get that belt."),
    K_MONEY(110),
    K_LABEL(21),
    K_NARR("The big screen flickers. A wrestler in a mask nobody has seen before points straight at the ring. The graphic reads: MYSTERY CHALLENGER. NEXT WEEK."),
    K_ENDCH(2),
};

/* ---------------------------------------------------------------- NEW BLOOD (the chapter after the finale)
 * Cliff signs eight new wrestlers for the next season, and every story ends the same way it started: somebody
 * new walks into the building and says they want that spot. One chapter per path, one new wrestler in the ring,
 * the other new faces in the room. The chapter runs after the finale, so nobody loses the story they had. */
static const Cmd EP_STEVE[] = {
    K_TITLE(9, "NEW BLOOD", "\"Eight new names on the card. One of them wants the farm.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_STEVE, -6, 4, 150), K_CHAR(1, C_REBECCA, 6, 6, 210), K_CHAR(2, C_SLOT1, 22, -10, 270),
    K_SAYTO(1, 0, "New season, new roster. Cliff signed eight of them in one week."),
    K_SAYTO(0, 1, "Eight? He can not afford eight."),
    K_WALK(2, 8, -2), K_POSE(2, PZ_CROSS),
    K_SAYTO(2, 0, "I ran the lunch room at the Tacoma Dome for nine years. Eight hundred trays a day."),
    K_SAYTO(0, 2, "That is a lot of trays."),
    K_SAYTO(2, 0, "Nobody sent one back. So when Cliff says the farmer main events, I take it personal."),
    K_CHAR(3, C_SLOT2, 30, -18, 230), K_POSE(3, PZ_CHEER),
    K_SAYTO(3, 2, "BMAC! Tell him about the trays! Tell him about the trays!"),
    K_BRANCH("STAND UP FOR THE FARM", "SAY THE TRAYS DO NOT MATTER"),
    K_IFB(1, 10),
    K_POSE(0, PZ_POINT),
    K_SAYTO(0, 2, "The farm feeds this town. You fed a stadium. Same job, same hands."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "Then let us see whose hands are quicker."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_SAYTO(0, 2, "Fine. One match. Bring a tray."),
    K_POSE(2, PZ_LAUGH),
    K_SAYTO(2, 0, "I always bring a tray."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(1, 0, "He is new, he is big, and he has a whole lunch room behind him. Go do farm things."),
    K_GOAL("The new blood is waiting. Head to the ICW ARENA and face BMAC."),
    K_MATCH(C_SLOT1),
    K_LOC(LOC_RING),
    K_CHAR(0, C_STEVE, -6, 4, 120), K_CHAR(1, C_REBECCA, -12, 12, 90), K_CHAR(2, C_SLOT1, 8, 2, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "Eight hundred trays a day and you still get the last word. Keep the card. Keep the season."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(2, PZ_DOWN), K_POSE(0, PZ_CHEER),
    K_SAYTO(2, 0, "New blood, same farm. Fine. I will be in the kitchen if anyone needs a tray."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Cliff pins the new card to the board. Eight names, and not one of them is leaving."),
    K_FIN(9),
};
static const Cmd EP_REBECCA[] = {
    K_TITLE(9, "PRIME TIME", "\"Say my name to the camera. Say it right.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_REBECCA, -4, 4, 140), K_CHAR(1, C_STEVE, 8, 2, 240), K_CHAR(2, C_SLOT3, -18, -8, 60),
    K_SAYTO(2, 0, "You are the farm girl. The one they put on the poster with the hens."),
    K_SAYTO(0, 2, "It was a good poster."),
    K_WALK(2, -6, -2), K_POSE(2, PZ_POINT),
    K_SAYTO(2, 0, "It was. I want the next one. I am DAISY, and the camera already knows my name."),
    K_CHAR(3, C_SLOT8, 30, -18, 230), K_POSE(3, PZ_HAND),
    K_SAYTO(3, 2, "She rehearsed that in the van. Twice. Sorry. I am YI. I am new too, but I am quieter about it."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "Eight new wrestlers. Two of them in this hallway."),
    K_SAYTO(0, 1, "And one of them wants my poster."),
    K_BRANCH("LET HER HAVE THE POSTER", "TELL HER TO EARN IT"),
    K_IFB(1, 10),
    K_SAYTO(0, 2, "Take the poster. I will take the barn. Have fun in the lights."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "...Huh. That took the fun out of it."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 2, "The poster is won in the ring, not in the hallway. Tonight you find out how."),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Perfect. I am telling Cliff you said that."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(3, 0, "For what it is worth, she is not joking about the camera. She brought her own lighting."),
    K_GOAL("Daisy is on the card. Head to the ICW ARENA and show her the poster is earned."),
    K_MATCH(C_SLOT3),
    K_LOC(LOC_RING),
    K_CHAR(0, C_REBECCA, -4, 4, 120), K_CHAR(1, C_STEVE, -12, 12, 90), K_CHAR(2, C_SLOT3, 8, 2, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Say my name in the interview. Say it like you mean it."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(2, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(0, 2, "You almost had the lights. Keep going and they are yours."),
    K_SAYTO(2, 0, "...That is a nice thing to say. I hate that."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("On the way out, Daisy takes a picture of the poster with the hens. She frames it. She does not say why."),
    K_FIN(9),
};
static const Cmd EP_AUSTIN[] = {
    K_TITLE(9, "THE NEW NIGHT SHIFT", "\"You want the shift? Take it.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_AUSTIN, -4, 4, 140), K_CHAR(1, C_SLOT4, -18, -8, 60), K_CHAR(2, C_SLOT5, 22, -10, 270),
    K_SAYTO(1, 0, "You are the register guy. I ran a register on Ashland, in Chicago. Camera in the ceiling, alarm on the door."),
    K_SAYTO(0, 1, "Did it help?"),
    K_WALK(1, -6, -2), K_POSE(1, PZ_CROSS),
    K_SAYTO(1, 0, "Kid got robbed twice. Second time he took it out on the fridge. Then on the customers. Then on me."),
    K_SAYTO(0, 1, "And you?"),
    K_SAYTO(1, 0, "I took it out on the bottle. That is why Cliff found me at a show in a bar instead of behind a counter."),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 1, "Nick! Honest on the first day! In this building! I am CARMEN, I do comedy, and I will be stealing that bit."),
    K_BRANCH("TELL HIM ABOUT YOUR STORE", "ASK HIM WHAT HE WANTS"),
    K_IFB(1, 10),
    K_SAYTO(0, 1, "Mine got hit twice too. I did not start drinking. I started wrestling. That is the whole difference."),
    K_POSE(1, PZ_SHRUG),
    K_SAYTO(1, 0, "Then show me the difference in the ring."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 1, "What do you actually want here?"),
    K_POSE(1, PZ_POINT),
    K_SAYTO(1, 0, "Your shift. The lights and the register and the whole thing."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 1, "For the record, I am also on the card. For the record, nobody asked me."),
    K_GOAL("Nick wants your shift. Head to the ICW ARENA and settle it."),
    K_MATCH(C_SLOT4),
    K_LOC(LOC_RING),
    K_CHAR(0, C_AUSTIN, -4, 4, 120), K_CHAR(2, C_SLOT4, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(2, PZ_LAUGH),
    K_SAYTO(2, 0, "Shift is mine. Do not worry. I will leave the fridge alone."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(2, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(0, 2, "The shift is not the job. The job is the part after the shift. Get up."),
    K_SAYTO(2, 0, "...Nobody has said that to me in three years."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Nick leaves his bottle on the catering table, unopened, and walks out the front door with the rest of the roster."),
    K_FIN(9),
};
static const Cmd EP_JOE[] = {
    K_TITLE(9, "PARANOID", "\"They are not talking about you. Are they?\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_JOE, -4, 4, 140), K_CHAR(1, C_SLOT2, 8, 2, 240), K_CHAR(2, C_SLOT5, -20, -8, 60),
    K_SAYTO(1, 0, "You! High score kid! Listen. Nobody in this building is talking about you."),
    K_SAYTO(0, 1, "That is what somebody talking about me would say."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "No, no. Everybody is talking about the NEW CARD. That is worse! Nobody is talking about you!"),
    K_WALK(2, -6, -2), K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "He is not wrong, honey. I have been here four hours and I have heard eight names. None of them are yours."),
    K_SAYTO(0, 2, "Eight names. Exactly eight. That is a list."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "That is a ROSTER."),
    K_BRANCH("ASK ABOUT THE LIST", "LAUGH IT OFF"),
    K_IFB(0, 10),
    K_POSE(0, PZ_SHRUG),
    K_SAYTO(0, 1, "Eight names. Fine. I do not care. I have got a high score to defend."),
    K_ALIGN(-1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_POINT),
    K_SAYTO(0, 1, "Who wrote the list? Who decides the order? Somebody decides the order."),
    K_SAYTO(1, 0, "Cliff does! Cliff is a nice man! He writes it on a napkin!"),
    K_ALIGN(1),
    K_LABEL(11),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "You are on the card too, kid! Second match! Against ME! Coach! I coached WATER POLO!"),
    K_GOAL("Coach put himself on your card. Head to the ICW ARENA and read the list."),
    K_MATCH(C_SLOT2),
    K_LOC(LOC_RING),
    K_CHAR(0, C_JOE, -4, 4, 120), K_CHAR(1, C_SLOT2, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "See! I told you! Everybody is out to get you! ...Wait. That is not what I meant to prove."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_STAND),
    K_SAYTO(1, 0, "You are not paranoid, kid. You are just early."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Joe takes the napkin with the eight names off the board, folds it, and puts it in his pocket. For the file."),
    K_FIN(9),
};
static const Cmd EP_SQUID[] = {
    K_TITLE(9, "HEARD IT ALL", "\"You are big, you are sweet, and you are paying.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_SQUID, -4, 4, 140), K_CHAR(1, C_SLOT6, 8, 2, 240), K_CHAR(2, C_SLOT4, -20, -8, 60),
    K_SAYTO(1, 0, "You are Squid. Everybody has told me about you. The soup, the claw machine, the trophy."),
    K_SAYTO(0, 1, "I do not have a trophy."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "You do now. I made one out of pizza boxes. It is in your locker. It says WORLD'S NICEST on it."),
    K_WALK(2, -6, -2), K_POSE(2, PZ_CROSS),
    K_SAYTO(2, 0, "This is the strangest roster in Washington. I have been here one day and a woman has already given me a nickname."),
    K_SAYTO(0, 2, "What did she give you?"),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "Do not worry about it. Be nice to her. She bites."),
    K_POSE(1, PZ_POINT),
    K_SAYTO(1, 0, "I do NOT bite. I flirt. It is different, and I am very good at it."),
    K_BRANCH("TAKE THE PIZZA BOX TROPHY", "ASK HER FOR A MATCH"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "Nobody has ever made me anything before. Thank you. I will put it on the shelf with the soup bowls."),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "Aw. Now I feel bad about what comes next."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_SAYTO(0, 1, "You are on the card, right? Then let us do it properly. In the ring."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "There he is! The polite one! Fine, big man. I will bring the trophy."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 0, "For the record, I am not on anybody's card and I am starting to take it personally."),
    K_GOAL("Misty wants a proper match. Head to the ICW ARENA and give her one."),
    K_MATCH(C_SLOT6),
    K_LOC(LOC_RING),
    K_CHAR(0, C_SQUID, -4, 4, 120), K_CHAR(1, C_SLOT6, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "I win! I win! Somebody take a picture of me and the trophy together!"),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "You hit harder than anybody in this building. Get up. The pizza is on me."),
    K_SAYTO(1, 0, "...You are going to make me be nice back, are you not."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("The pizza box trophy gets a spot on the top shelf. Nobody in ICW is sure who put it there. Everybody knows."),
    K_FIN(9),
};
static const Cmd EP_MICHELLE[] = {
    K_TITLE(9, "NEW TO TOWN", "\"I do not want your job. I want a go at it.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_MICHELLE, -4, 4, 140), K_CHAR(1, C_SLOT8, -18, -8, 60), K_CHAR(2, C_SLOT3, 22, -10, 270),
    K_SAYTO(1, 0, "You are the assistant manager. I asked three people and they all made the same face."),
    K_SAYTO(0, 1, "What face?"),
    K_WALK(1, -6, -2), K_POSE(1, PZ_CROSS),
    K_SAYTO(1, 0, "The face of a person who does the schedule and gets blamed for the schedule. I know it. I have worn it."),
    K_SAYTO(0, 1, "Then you know why I am not handing it over."),
    K_POSE(1, PZ_HAND),
    K_SAYTO(1, 0, "I do not want your job. I want a go at it. One match. You keep the clipboard either way."),
    K_POSE(2, PZ_CHEER),
    K_SAYTO(2, 0, "Ooh! Ooh! Can I be in this bit? I have been standing here for eleven minutes."),
    K_SAYTO(0, 2, "Daisy. It is not a bit."),
    K_SAYTO(2, 1, "Everything is a bit if the camera is on."),
    K_BRANCH("GIVE HER THE MATCH", "MAKE HER WAIT"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "Fine. Tonight. And I will not go easy because you are new."),
    K_SAYTO(1, 0, "I would be insulted if you did."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 1, "You get the match when you earn the match. Start at the bottom of the list."),
    K_POSE(1, PZ_SHRUG),
    K_SAYTO(1, 0, "...Fine. Then I will climb it, and I will be very loud about it."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(1, 0, "Either way, Cliff put us on the card. I did not ask him to. He says it is good for the show."),
    K_GOAL("Yi is on the card, and so are you. Head to the ICW ARENA."),
    K_MATCH(C_SLOT8),
    K_LOC(LOC_RING),
    K_CHAR(0, C_MICHELLE, -4, 4, 120), K_CHAR(1, C_SLOT8, 8, 0, 250), K_CHAR(2, C_SLOT3, -14, 12, 70),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_HAND),
    K_SAYTO(1, 0, "The clipboard is yours. The respect is not. That one takes longer."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_STAND),
    K_SAYTO(0, 1, "You are on the list. Second from the top. Do not make me regret it."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Yi writes her name on the schedule in her own hand. Michelle lets her. Daisy films the whole thing."),
    K_FIN(9),
};
static const Cmd EP_VANE[] = {
    K_TITLE(5, "REVIEW", "\"I read every word you ever wrote about yourself.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_VANE, -4, 4, 140), K_CHAR(1, C_SLOT7, -18, -8, 60), K_CHAR(2, C_SLOT6, 22, -10, 270),
    K_SAYTO(1, 0, "Dr. Vane. I read the interview. You cast yourself as the villain of a story you were producing."),
    K_SAYTO(0, 1, "And who are you, with the file folder?"),
    K_WALK(1, -6, -2), K_POSE(1, PZ_CROSS),
    K_SAYTO(1, 0, "VICTOR. Two degrees, one bad knee, a great many opinions about the eighteenth century. The knee is the useful one."),
    K_SAYTO(0, 1, "You think you can out think me."),
    K_SAYTO(1, 0, "No. I think you have not been argued with in a long time, and it has made you lazy."),
    K_POSE(2, PZ_LAUGH),
    K_SAYTO(2, 1, "He has been writing that one down all week. He has got it in a notebook."),
    K_SAYTO(0, 2, "And you are?"),
    K_SAYTO(2, 0, "Misty. I make pizzas and I flirt. Neither one is a thesis."),
    K_BRANCH("LET HIM SPEAK", "SHUT HIM DOWN"),
    K_IFB(1, 10),
    K_POSE(0, PZ_STAND),
    K_SAYTO(0, 1, "Fine. Make your argument, professor. In the ring, where the audience can follow it."),
    K_SAYTO(1, 0, "Finally. A literate opponent."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_ANGRY),
    K_SAYTO(0, 1, "You do not get to review me. I write the reviews."),
    K_POSE(1, PZ_SHRUG),
    K_SAYTO(1, 0, "Then review this."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 0, "Can I watch from the front row? I brought a hat."),
    K_GOAL("Victor has an argument to make. Head to the ICW ARENA and hear it in the ring."),
    K_MATCH(C_SLOT7),
    K_LOC(LOC_RING),
    K_CHAR(0, C_VANE, -4, 4, 120), K_CHAR(1, C_SLOT7, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_HAND),
    K_SAYTO(1, 0, "The argument holds. The knee does not. Well fought."),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_STAND),
    K_SAYTO(1, 0, "You are not a villain, doctor. You are a person who cast herself as one and got type cast."),
    K_SAYTO(0, 1, "...Get out of my office."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("The camera in the corner of the office turns off. Nobody in ICW knows who was watching. Nobody asks."),
    K_FIN(5),
};
static const Cmd EP_CAWM[] = {
    K_TITLE(9, "THE NEW CARD", "\"Eight names, and one of them is funnier than you.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(1, C_SLOT5, 8, 2, 240), K_CHAR(2, C_SLOT1, -20, -8, 60),
    K_SAYTO(1, 0, "So you are the rookie everybody likes. Cliff says you have got a face. I have got a set."),
    K_SAYTO(0, 1, "A set of what?"),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "A set. Ninety minutes. Songs, characters, a bit where I do the announce table. I am CARMEN. I am from LA. I am not going back."),
    K_WALK(2, -6, -2), K_POSE(2, PZ_CROSS),
    K_SAYTO(2, 0, "She is also on your card. Cliff put her there this morning. I read the napkin."),
    K_SAYTO(0, 2, "And you are?"),
    K_SAYTO(2, 0, "BMAC. I fed eight hundred people a day for nine years. Now I get to hit somebody. It is a good season."),
    K_BRANCH("TAKE THE MATCH SERIOUSLY", "PLAY ALONG WITH THE BIT"),
    K_IFB(1, 10),
    K_POSE(0, PZ_POINT),
    K_SAYTO(0, 1, "No bits tonight. You want my spot, you take it with both hands."),
    K_POSE(1, PZ_SHRUG),
    K_SAYTO(1, 0, "Ooh. Serious. I love serious. Serious sells tickets."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_LAUGH),
    K_SAYTO(0, 1, "Fine. I will do the bit. But I am winning the bit."),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "That is the spirit! Somebody write that down!"),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 0, "I will be watching from the back with a tray. Good luck, kid."),
    K_GOAL("Carmen is on your card. Head to the ICW ARENA and take her seriously."),
    K_MATCH(C_SLOT5),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(1, C_SLOT5, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "And THAT is how you open a show! Somebody get me a microphone! I am doing the announce table!"),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(1, 0, "You are funny in the ring. That is the hardest place to be funny. Get up, we are doing it again sometime."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Carmen does the announce table anyway. It is the best seven minutes of the night. Nobody tells Cliff."),
    K_FIN(9),
};
static const Cmd EP_CAWF[] = {
    K_TITLE(9, "THE NEXT POSTER", "\"They put you on the poster. I want the poster.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_CAW, -4, 4, 140), K_CHAR(1, C_SLOT3, 8, 2, 240), K_CHAR(2, C_SLOT6, -20, -8, 60),
    K_SAYTO(1, 0, "You are on the new poster. I saw it. You and the lights and the little gold letters."),
    K_SAYTO(0, 1, "I did not ask for the poster."),
    K_POSE(1, PZ_POINT),
    K_SAYTO(1, 0, "Nobody asks. That is why I am asking. Give me a match for it."),
    K_WALK(2, -6, -2), K_POSE(2, PZ_HAND),
    K_SAYTO(2, 1, "Daisy, honey. You cannot fight everybody who gets a poster. There are only so many posters."),
    K_SAYTO(0, 2, "You are not on the poster either?"),
    K_POSE(2, PZ_LAUGH),
    K_SAYTO(2, 0, "I am on the pizza box. It is a start. I am MISTY. I work at Papa G's and I flirt with the whole roster."),
    K_BRANCH("GIVE HER THE MATCH", "SAY NO AND WALK"),
    K_IFB(1, 10),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "One match. If you win, the poster is yours and I will hold the ladder."),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "THANK you. See, everyone? That is how you get a poster."),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 1, "No. Go and earn a poster of your own."),
    K_POSE(1, PZ_ANGRY),
    K_SAYTO(1, 0, "Cliff already booked it. So I will earn it in front of everybody."),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 0, "Either way I am selling pizza in the lobby. Bring a crowd, I get a bonus."),
    K_GOAL("Daisy wants the poster. Head to the ICW ARENA and settle it."),
    K_MATCH(C_SLOT3),
    K_LOC(LOC_RING),
    K_CHAR(0, C_CAW, -4, 4, 120), K_CHAR(1, C_SLOT3, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "The poster! The poster is mine! Somebody call the printer!"),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "You do not need the poster. You need the match you just had. Do that again."),
    K_SAYTO(1, 0, "...That is the nicest thing anyone has said to me in a hallway."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Misty sells forty pizzas in the lobby. Daisy takes a picture with every single customer. Both of them get a poster."),
    K_FIN(9),
};
static const Cmd EP_MONTE[] = {
    K_TITLE(5, "ASSOCIATE OF THE SEASON", "\"The new fellas do not know about the vest.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_MONTE, -4, 4, 140), K_CHAR(1, C_SLOT2, 8, 2, 240), K_CHAR(2, C_SLOT8, -20, -8, 60),
    K_SAYTO(1, 0, "Georgia! I coached water polo in Georgia! Ninety-eight and ninety-nine! Two state titles!"),
    K_SAYTO(0, 1, "You are also very drunk, sir."),
    K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "I am also very PROUD. Those are different things, Monte. I read about you. Carts, floors, the whole aisle nine business."),
    K_SAYTO(0, 2, "..."),
    K_SAYTO(0, 1, "That was to the lady. Sorry. Reflex."),
    K_WALK(2, -6, -2), K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "Yi. New in town. Cliff says you have been here longest and you still push the carts."),
    K_SAYTO(0, 2, "The carts do not push themselves. Somebody has to be the example."),
    K_BRANCH("TAKE THE COACH ON", "LET YI HAVE HIM"),
    K_IFB(1, 10),
    K_SAYTO(0, 1, "Coach. You want to talk about titles. Let us talk in the ring."),
    K_POSE(1, PZ_LAUGH),
    K_SAYTO(1, 0, "HA! The cart man! Cliff! Cliff, write it down! The cart man!"),
    K_ALIGN(1), K_GOTO(11),
    K_LABEL(10),
    K_POSE(0, PZ_CROSS),
    K_SAYTO(0, 1, "You are drunk and loud. Yi, you take him. I will watch the store."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "He asked for you, not me."),
    K_POSE(1, PZ_POINT),
    K_SAYTO(1, 0, "I asked for the CART MAN! Cliff! Cliff, they are changing the card!"),
    K_ALIGN(-1),
    K_LABEL(11),
    K_SAYTO(2, 0, "Either way I am on the card tonight too. First match. Do not be late."),
    K_GOAL("Coach is on your card and he is loud about it. Head to the ICW ARENA."),
    K_MATCH(C_SLOT2),
    K_LOC(LOC_RING),
    K_CHAR(0, C_MONTE, -4, 4, 120), K_CHAR(1, C_SLOT2, 8, 0, 250),
    K_IFWIN(20),
    K_POSE(0, PZ_DOWN), K_POSE(1, PZ_CHEER),
    K_SAYTO(1, 0, "Two state titles and one wrestling match! Somebody call the school!"),
    K_MONEY(80), K_GOTO(21),
    K_LABEL(20),
    K_POSE(1, PZ_DOWN), K_POSE(0, PZ_HAND),
    K_SAYTO(1, 0, "You know what the difference is, Monte? I coached boys. You raised a store. The store is harder."),
    K_MONEY(160),
    K_LABEL(21),
    K_NARR("Coach leaves his whistle on the announce table. Monte puts it in the lost and found, where it belongs."),
    K_FIN(5),
};
typedef struct { const Cmd *c; int n; } Epilogue;
static const Cmd EP_VIPER[] = {
    K_TITLE(9, "THE MORNING AFTER", "\"The belt is real. The bank account is getting there.\""),
    K_LOC(LOC_BACK),
    K_CHAR(0, C_VIPER, -6, 4, 150), K_CHAR(1, C_VANE, 6, 4, 210), K_CHAR(2, C_SLOT12, 24, -12, 60), K_CHAR(3, C_STEVE, 22, 8, 250),
    K_POSE(1, PZ_CROSS),
    K_SAYTO(1, 0, "You kept the belt. How is the rest of it?"),
    K_POSE(0, PZ_HAND),
    K_SAYTO(0, 1, "The rest of it is one day at a time. The powder is gone. The door is unlocked."),
    K_WALK(2, -10, -6), K_POSE(2, PZ_HAND),
    K_SAYTO(2, 0, "I heard you left the door open. Thank you."),
    K_SAYTO(0, 2, "I am sorry. For the week. For all of it."),
    K_POSE(2, PZ_SHRUG),
    K_SAYTO(2, 0, "The police still want a word. Buy me a coffee first and we will go together."),
    K_WALK(3, -8, -2), K_POSE(3, PZ_HAND),
    K_SAYTO(3, 0, "No rules, no ropes and no shortcuts. You were the better man tonight. Next time, bring the belt."),
    K_POSE(0, PZ_CHEER),
    K_SAYTO(0, 3, "Next time, Steve. Right now, I have a city to pay back."),
    K_NARR("Viper sells the car, keeps the flat, and puts the next purse in the bank. Richest man in Ponyville, again. This time he is counting."),
    K_FIN(9),
};
static const Epilogue EPI[11] = {
    { EP_STEVE, sizeof EP_STEVE / sizeof(Cmd) },
    { EP_REBECCA, sizeof EP_REBECCA / sizeof(Cmd) },
    { EP_AUSTIN, sizeof EP_AUSTIN / sizeof(Cmd) },
    { EP_JOE, sizeof EP_JOE / sizeof(Cmd) },
    { EP_SQUID, sizeof EP_SQUID / sizeof(Cmd) },
    { EP_MICHELLE, sizeof EP_MICHELLE / sizeof(Cmd) },
    { EP_VANE, sizeof EP_VANE / sizeof(Cmd) },
    { EP_CAWM, sizeof EP_CAWM / sizeof(Cmd) },
    { EP_CAWF, sizeof EP_CAWF / sizeof(Cmd) },
    { EP_MONTE, sizeof EP_MONTE / sizeof(Cmd) },
    { EP_VIPER, sizeof EP_VIPER / sizeof(Cmd) },
};

#include "story_gen.h"
#include "story_viper.h"

int story_prog[9], story_align[9];
int unlocks[UN_COUNT];

// ---------------------------------------------------------------- scene state
typedef struct { int id, on, pose; float x, z, yaw, tx, tz, walk; int walking; Pose cur; } Actor;
static Actor A[4];
static int loc, align_meter, last_win;
static u16 *fb;
static const u32 *dl_back;
static int player_id;
static int story_path = -1;                         // which story is running: the unlock is keyed to it
static int story_chapter, story_match_no;   // which chapter the match belongs to: the rival gets stronger with each

static void build_backstage(void)
{
    rec_begin();
    poly(31, 0);
    BIND(0);
    box(-5, -0.02f, -4, 5, 0, 4, 70, 72, 78);                                   // concrete floor
    box(-5, 0, -4.2f, 5, 3.4f, -4, 96, 98, 106);                                 // back wall
    box(-5.2f, 0, -4, -5, 3.4f, 4, 84, 86, 94);                                  // side walls
    box(5, 0, -4, 5.2f, 3.4f, 4, 84, 86, 94);
    box(-5, 0, -3.95f, 5, 0.6f, -3.9f, 30, 30, 36);                               // kick plate
    for (int i = 0; i < 4; i++) box(-4.6f + i * 0.62f, 0, -3.9f, -4.05f + i * 0.62f, 2.0f, -3.4f, 60, 76, 110);   // lockers
    box(1.2f, 0, -3.6f, 3.8f, 0.9f, -2.8f, 220, 220, 210);                       // catering table
    box(1.4f, 0.9f, -3.4f, 1.7f, 1.1f, -3.1f, 200, 40, 40);
    box(2.2f, 0.9f, -3.3f, 2.8f, 1.0f, -3.0f, 240, 200, 80);
    box(3.8f, 0, 1.0f, 4.8f, 1.0f, 2.0f, 120, 92, 60);                            // road cases
    box(3.9f, 1.0f, 1.2f, 4.7f, 1.7f, 1.9f, 40, 40, 44);
    box(-4.8f, 0, 1.6f, -3.6f, 0.8f, 2.6f, 120, 92, 60);
    BIND(tTron); BEGIN(GL_QUADS); C(230, 230, 230);                               // show poster
    T(0, 64); V(-1.4f, 1.2f, -3.98f); T(128, 64); V(1.0f, 1.2f, -3.98f); T(128, 0); V(1.0f, 2.4f, -3.98f); T(0, 0); V(-1.4f, 2.4f, -3.98f);
    END();
    BIND(0);
    box(-5, 3.3f, -4, 5, 3.4f, 4, 40, 40, 46);                                   // ceiling strip lights
    for (int i = 0; i < 3; i++) box(-3 + i * 3, 3.25f, -0.2f, -2 + i * 3, 3.3f, 0.2f, 255, 250, 230);
    dl_back = rec_end();
}

static void set_pose(Pose *p, int k, float t)
{
    memset(p, 0, sizeof *p);
    p->sh[0] = p->sh[1] = 8; p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = 14; p->hroll[0] = p->hroll[1] = 5; p->kn[0] = p->kn[1] = 4;
    p->py = sinf(t * 0.06f) * 0.006f; p->torso = sinf(t * 0.06f) * 1.0f;
    switch (k) {
    case PZ_CROSS: p->sh[0] = p->sh[1] = 40; p->el[0] = p->el[1] = 125; p->roll[0] = p->roll[1] = 26; p->head = -6; break;
    case PZ_POINT: p->sh[1] = 88; p->el[1] = 4; p->roll[1] = 6; p->torso += 6; break;
    case PZ_ANGRY: p->sh[0] = p->sh[1] = 22; p->roll[0] = p->roll[1] = 26; p->el[0] = p->el[1] = 60; p->torso += 14; p->head = 8; p->hip[0] = 12; p->kn[0] = 14; break;
    case PZ_LAUGH: p->head = -24 + sinf(t * 0.4f) * 6; p->torso -= 8; p->sh[0] = p->sh[1] = 20; p->el[0] = p->el[1] = 50; break;
    case PZ_SHRUG: p->sh[0] = p->sh[1] = 30; p->roll[0] = p->roll[1] = 40; p->el[0] = p->el[1] = 90; p->head = 10; break;
    case PZ_HAND: p->sh[1] = 60; p->el[1] = 30; p->roll[1] = 4; break;
    case PZ_CHEER: p->sh[0] = p->sh[1] = 165 + sinf(t * 0.2f) * 8; p->roll[0] = p->roll[1] = 20; p->el[0] = p->el[1] = 10; p->head = -14; break;
    case PZ_DOWN: p->hip[0] = 90; p->hip[1] = -15; p->kn[0] = 90; p->kn[1] = 105; p->py = -0.46f; p->torso = 30; p->head = 20;
                  p->sh[0] = p->sh[1] = 20; p->roll[0] = p->roll[1] = 18; break;
    }
}

// ---------------------------------------------------------------- rendering
static float camx, camy, camz, lookx, looky, lookz;
static int speaker = -1, listener = -1;

static void render(void)
{
    float base = loc == LOC_RING ? MAT_Y : 0;
    float ex, ey, ez, tx, ty, tz;
    if (speaker >= 0 && A[speaker].on) {
        Actor *s = &A[speaker];
        float h = cast_look(s->id)->height;
        if (listener >= 0 && A[listener].on && listener != speaker) {
            Actor *l = &A[listener];
            float dx = s->x - l->x, dz = s->z - l->z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
            dx /= d; dz /= d;
            ex = s->x - dx * 1.25f - dz * 0.35f; ez = s->z - dz * 1.25f + dx * 0.35f; ey = base + 1.86f * h;   // close-up from the listener's side, slightly above (never level with a flat surface)
        } else {
            float fx = sinf(s->yaw / 57.3f), fz = cosf(s->yaw / 57.3f);
            ex = s->x + fx * 2.2f + fz * 0.4f; ez = s->z + fz * 2.2f - fx * 0.4f; ey = base + 1.7f;
        }
        tx = s->x; tz = s->z; ty = base + 1.60f * h;
    } else {
        ex = 0; ey = base + 2.4f; ez = 5.0f; tx = 0; ty = base + 1.1f; tz = 0;
    }
    float k = 0.08f;
    camx += (ex - camx) * k; camy += (ey - camy) * k; camz += (ez - camz) * k;
    lookx += (tx - lookx) * k; looky += (ty - looky) * k; lookz += (tz - lookz) * k;
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(camx * SC, camy * SC, camz * SC, lookx * SC, looky * SC, lookz * SC, 0, 1, 0);
    if (loc == LOC_RING) draw_scene(); else glCallList(dl_back);
    lights_on();
    for (int i = 0; i < 4; i++) {
        Actor *a = &A[i];
        if (!a->on) continue;
        Pose p;
        if (a->walking) {
            memset(&p, 0, sizeof p);
            float s2 = sinf(a->walk);
            p.hip[0] = 24 * s2; p.hip[1] = -24 * s2; p.kn[0] = (s2 < 0 ? -s2 * 34 : 4) + 3; p.kn[1] = (s2 > 0 ? s2 * 34 : 4) + 3;
            p.sh[0] = 8 - 22 * s2; p.sh[1] = 8 + 22 * s2; p.roll[0] = p.roll[1] = 10; p.el[0] = p.el[1] = 14;
        } else set_pose(&p, a->pose, frame + i * 30);
        pose_lerp(&a->cur, &a->cur, &p, 0.18f);
        Pose q = a->cur;
        if (loc != LOC_RING) q.py -= MAT_Y;
        draw_wrestler(cast_look(a->id), a->x, a->z, a->yaw, &q, 2 + i);
    }
    glFlush(0);
}

static void tick(void)
{
    for (int i = 0; i < 4; i++) {
        Actor *a = &A[i];
        if (!a->on || !a->walking) continue;
        float dx = a->tx - a->x, dz = a->tz - a->z, d = sqrtf(dx * dx + dz * dz);
        if (d < 0.05f) { a->walking = 0; continue; }
        a->x += dx / d * 0.03f; a->z += dz / d * 0.03f; a->walk += 0.16f;
        a->yaw = atan2f(dx, dz) * 57.3f;
    }
}

static void frame_step(void) { frame++; tick(); render(); swiWaitForVBlank(); }

// ---------------------------------------------------------------- bottom screen
static void panel_bg(void)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 40, 2 + y / 60, 5 + y / 30));
}

static void wrap(int x, int y, int w, const char *s, int n, u16 col)
{
    char line[80]; int ll = 0, cx = 0, shown = 0;
    char word[48]; int wl = 0;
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
        } else if (wl < 47) word[wl++] = ch;
        shown++;
    }
    line[ll] = 0;
    draw_text(fb, font_ui_bin, x, y, line, col);
}

static void talk_box(int who, const char *text, int n)
{
    u16 *real = fb; fb = ui_back;
    panel_bg();
    fill_rect(fb, 0, 0, 256, 18, RGB15(4, 4, 9));
    char hdr[48]; sprintf(hdr, "ICW  -  %s", loc == LOC_RING ? "IN THE RING" : "BACKSTAGE");
    draw_text(fb, font_ui_bin, 6, 3, hdr, RGB15(22, 23, 29));
    sprintf(hdr, "%s %d", align_meter > 0 ? "FACE" : align_meter < 0 ? "HEEL" : "NEUTRAL", align_meter);
    draw_text(fb, font_ui_bin, 196, 3, hdr, align_meter > 0 ? RGB15(14, 22, 31) : align_meter < 0 ? RGB15(31, 12, 12) : RGB15(22, 22, 24));
    fill_rect(fb, 4, 60, 252, 168, RGB15(1, 1, 3));
    fill_rect(fb, 4, 60, 252, 61, RGB15(29, 23, 7));
    if (who >= 0) {
        const u16 *pp = cast_portrait(A[who].id);
        for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(68 + y) * 256 + 10 + x] = pp[y * 46 + x] | BIT(15);
        draw_text(fb, font_big_bin, 62, 66, cast_name(A[who].id), RGB15(31, 26, 8));
        wrap(62, 88, 184, text, n, RGB15(31, 31, 31));
    } else {
        draw_text(fb, font_big_bin, 10, 66, "...", RGB15(20, 20, 26));
        wrap(10, 88, 236, text, n, RGB15(28, 28, 31));
    }
    fill_rect(fb, 0, 172, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 172, 256, 173, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 6, 177, n < (int)strlen(text) ? "A: SKIP" : "A: NEXT", RGB15(20, 21, 27));
    fb = real; ui_flip(fb);
}

static void say(int who, const char *text)
{
    int n = 0, len = strlen(text);
    talk_box(who, text, 0);
    while (1) {
        input_scan();
        u32 kd = keys_down();
        if ((kd & (KEY_A | KEY_TOUCH)) || (keys_held() & KEY_B)) {
            if (n < len) n = len;
            else break;
            talk_box(who, text, n);
        }
        if (n < len && (frame & 1)) { n++; talk_box(who, text, n); }
        frame_step();
    }
}

static int choose(const char *a, const char *b)
{
    panel_bg();
    draw_text_c(fb, font_big_bin, 128, 26, "WHAT DO YOU DO?", RGB15(31, 26, 8));
    const char *opt[2] = { a, b };
    for (int i = 0; i < 2; i++) {
        int y0 = 60 + i * 52;
        fill_rect(fb, 16, y0, 240, y0 + 40, i ? RGB15(16, 5, 6) : RGB15(5, 9, 18));
        fill_rect(fb, 16, y0, 240, y0 + 2, i ? RGB15(31, 14, 14) : RGB15(14, 20, 31));
        draw_text_c(fb, font_big_bin, 128, y0 + 12, opt[i], RGB15(31, 31, 31));
    }
    draw_text_c(fb, font_ui_bin, 128, 174, "TAP A CHOICE  (UP / DOWN + A)", RGB15(20, 21, 27));
    int sel = 0;
    while (1) {
        input_scan();
        u32 kd = keys_down();
        if (kd & KEY_UP) sel = 0;
        if (kd & KEY_DOWN) sel = 1;
        if (kd & KEY_A) return sel;
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            if (tp.py >= 60 && tp.py < 100) return 0;
            if (tp.py >= 112 && tp.py < 152) return 1;
        }
        frame_step();
    }
}

static void title_card(int n, const char *t, const char *q, int ending)
{
    panel_bg();
    for (int y = 30; y < 150; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(4 + (y - 30) / 20, 1, 3));
    fill_rect(fb, 0, 30, 256, 32, RGB15(29, 23, 7)); fill_rect(fb, 0, 148, 256, 150, RGB15(29, 23, 7));
    char b[48];
    if (ending) sprintf(b, "END OF CHAPTER %d", n); else sprintf(b, "CHAPTER %d", n);
    draw_text_c(fb, font_ui_bin, 128, 44, b, RGB15(31, 26, 8));
    draw_text_c(fb, font_big_bin, 128, 70, t, RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 128, 104, q, RGB15(24, 24, 30));
    draw_text_c(fb, font_ui_bin, 128, 172, "PRESS A", RGB15(20, 21, 27));
    int saved = loc; loc = LOC_RING; speaker = -1;
    for (int i = 0; i < 4; i++) A[i].on = 0;
    while (1) {
        input_scan();
        if (keys_down() & (KEY_A | KEY_START | KEY_TOUCH)) break;
        // slow orbit of the empty ring
        frame++;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float t = frame * 0.004f;
        gluLookAt(sinf(t) * 9 * SC, 4.5f * SC, cosf(t) * 9 * SC, 0, 1.4f * SC, 0, 0, 1, 0);
        draw_scene(); glFlush(0);
        swiWaitForVBlank();
    }
    loc = saved;
}

// ---------------------------------------------------------------- interpreter
static void run_script(const Cmd *sc, int n)
{
    for (int pc = 0; pc < n; pc++) {
        const Cmd *c = &sc[pc];
        switch (c->op) {
        case OP_TITLE: title_card(c->a, c->s1, c->s2, 0); break;
        case OP_LOC: loc = c->a; break;
        case OP_CHAR: {
            Actor *a = &A[c->a];
            a->id = c->b == C_CAW ? C_CAW : c->b; a->on = 1; a->walking = 0;
            a->x = c->c / 10.0f; a->z = c->d / 10.0f; a->tx = a->x; a->tz = a->z;
            set_pose(&a->cur, PZ_STAND, 0);
            break;
        }
        case OP_POSE: A[c->a].pose = c->b; if (c->d) A[c->a].yaw = c->c; break;
        case OP_HIDE: A[c->a].on = 0; break;
        case OP_WALK: {
            Actor *a = &A[c->a];
            a->tx = c->b / 10.0f; a->tz = c->c / 10.0f; a->walking = 1;
            speaker = c->a; listener = -1;
            while (a->walking) frame_step();
            break;
        }
        case OP_MSG: {
            speaker = c->a;
            listener = c->b;
            Actor *s = &A[c->a];
            if (c->b >= 0) {                                 // turn speaker and listener toward each other
                Actor *l = &A[c->b];
                s->yaw = atan2f(l->x - s->x, l->z - s->z) * 57.3f;
                l->yaw = atan2f(s->x - l->x, s->z - l->z) * 57.3f;
            }
            for (int i = 0; i < 12; i++) frame_step();
            say(c->a, c->s1);
            break;
        }
        case OP_NARR: speaker = -1; say(-1, c->s1); break;
        case OP_BRANCH: last_win = choose(c->s1, c->s2); break;
        case OP_IFB:
            if (last_win == c->a) for (int j = 0; j < n; j++) if (sc[j].op == OP_LABEL && sc[j].a == c->b) { pc = j; break; }
            break;
        case OP_GOTO:
            for (int j = 0; j < n; j++) if (sc[j].op == OP_LABEL && sc[j].a == c->a) { pc = j; break; }
            break;
        case OP_ALIGN: align_meter += c->a; break;
        case OP_MONEY: money += c->a; break;
        case OP_GOAL:
#ifdef STORY_SKIPMATCH
            break;
#endif
            world_story = 1; world_goal = c->s1;
            world_run(fb, player_id);
            world_story = 0;
            if (world_quit_story) return;
            break;
        case OP_MATCH:
            glClearColor(4, 4, 8, 31);
            match_type = (c->b > 0 && c->b < MT_COUNT) ? c->b : MT_SINGLES;   // OP_MATCH's b field is the stipulation (0 = singles)
#ifdef STORY_SKIPMATCH
            last_win = 1;
#else
            match_level = story_chapter + story_match_no;      // chapter 1 is a warm-up, chapter 8 is a main event
            if (match_level > 7) match_level = 7;
            story_match_no++;
            last_win = match_run(fb, player_id, c->a);
            match_level = -1;                                  // one-off matches and free roam are not ranked
#endif
            speaker = -1;
            break;
        case OP_IFWIN:
            if (last_win) for (int j = 0; j < n; j++) if (sc[j].op == OP_LABEL && sc[j].a == c->a) { pc = j; break; }
            break;
        case OP_IFHEEL:
            if (align_meter < 0) for (int j = 0; j < n; j++) if (sc[j].op == OP_LABEL && sc[j].a == c->a) { pc = j; break; }
            break;
        case OP_FIN:
            if (story_path >= 0 && story_path < UN_COUNT) unlocks[story_path] = 1;   // the reward stays after a reset
            title_card(c->a, "THE END", align_meter > 0 ? "A hero's ending. Thank you for playing." : align_meter < 0 ? "A villain's ending. Thank you for playing." : "Thank you for playing.", 1);
            return;
        case OP_ENDCH:
            title_card(c->a, "CHAPTER COMPLETE", align_meter > 0 ? "The crowd is on your side." : align_meter < 0 ? "The crowd is turning on you." : "The crowd hasn't made up its mind.", 1);
            return;
        case OP_END:
            title_card(c->a, "TO BE CONTINUED", "Chapter 3 is being written.", 1);
            return;
        }
    }
}

void story_run(u16 *subfb, int player)
{
    fb = subfb;
    player_id = player;
    if (!dl_back) build_backstage();
    memset(A, 0, sizeof A);
    speaker = -1;
    camx = 0; camy = 2.4f; camz = 5; lookx = 0; looky = 1.1f; lookz = 0;
    glClearColor(4, 4, 8, 31);
    static const int PATH_OF[C_COUNT] = { [C_STEVE] = 0, [C_REBECCA] = 1, [C_AUSTIN] = 2, [C_JOE] = 3, [C_SQUID] = 4, [C_MICHELLE] = 5, [C_VANE] = 6, [C_CAW] = 7, [C_MONTE] = 9, [C_VIPER] = 10 };
    int path = PATH_OF[player];
    if (player == C_CAW && caw_look.fem) path = 8;
    story_path = path == 0 ? UN_STEVE : path == 1 ? UN_REBECCA : path == 2 ? UN_AUSTIN : path == 3 ? UN_JOE : path == 4 ? UN_SQUID : -1;
    int slot = path == 10 ? 8 : path == 9 ? 6 : path > 7 ? 7 : path;   // save slots: Monte shares Dr. Vane's short slot, both created stories share one, Viper has slot 8
    const Cmd *sc; int n;
#ifdef STORY_START
    story_prog[slot] = STORY_START;
#endif
    if (story_prog[slot] >= 8) { story_prog[slot] = 0; story_align[slot] = 0; }
    align_meter = story_align[slot];
    match_level = -1;
    /* The new blood chapter plays after that path's finale: chapter 9 where the story runs to eight chapters,
     * chapter 5 for the two paths that stop at four. */
    const int epi_ch = (path == 6 || path == 9) ? 4 : 8;
    for (int ch = story_prog[slot]; ch < 9; ch++) {
        sc = 0; n = 0;
#define USE(x) { sc = x; n = sizeof x / sizeof(Cmd); }
        if (ch == epi_ch) { sc = EPI[path].c; n = EPI[path].n; }
        else if (ch < 8) {
            if (path == 10) { if (GEN_VIPER[ch].c) { sc = GEN_VIPER[ch].c; n = GEN_VIPER[ch].n; } }
            else if (path == 9) { if (GEN_MONTE[ch].c) { sc = GEN_MONTE[ch].c; n = GEN_MONTE[ch].n; } }
            else if (GEN[path][ch].c) { sc = GEN[path][ch].c; n = GEN[path][ch].n; }
            else if (path == 0 && ch == 0) USE(CH1_STEVE) else if (path == 0 && ch == 1) USE(CH2_STEVE)
            else if (path == 2 && ch == 0) USE(CH1_AUSTIN) else if (path == 2 && ch == 1) USE(CH2_AUSTIN)
            else if (path == 7 && ch == 0) USE(CH1_CAW_M) else if (path == 7 && ch == 1) USE(CH2_CAW_M)
            else if (path == 8 && ch == 0) USE(CH1_CAW_F) else if (path == 8 && ch == 1) USE(CH2_CAW_F)
        }
        if (!sc) { title_card(ch + 1, "TO BE CONTINUED", "This chapter is still being written.", 1); break; }
        story_chapter = ch; story_match_no = 0;
        run_script(sc, n);
        if (world_quit_story) { world_quit_story = 0; break; }
        if (sc[n - 1].op == OP_FIN) {
            if (ch + 1 == epi_ch) {                    // the finale is done, the new blood chapter is next
                story_prog[slot] = ch + 1; story_align[slot] = align_meter; game_save();
                continue;
            }
            story_prog[slot] = 8; story_align[slot] = align_meter; game_save(); break;
        }
        story_prog[slot] = ch + 1; story_align[slot] = align_meter;
        game_save();
    }
    glClearColor(4, 4, 8, 31);
}
