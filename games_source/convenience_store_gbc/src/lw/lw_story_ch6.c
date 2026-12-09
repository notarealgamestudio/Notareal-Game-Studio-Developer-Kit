/* Story, part 3: Chapter 5-7 - Teo, Harlan Price, Dani, the flights, Rhett Calloway and the justice choice. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

void teo_talk(void) BANKED {
    uint8_t c;
    if (FLAG(F_MET_TEO)) {
        SAY("TEO", FLAG(F_TEO_DEAL) ? "Tuesdays, bro. You don't see nothing." : "Still neutral ground. Still watching you.");
        return;
    }
    SAY("TEO", "So you're the HDL guy. Relax. Quick Mart's neutral. Nobody throws hands at the store.");
    SAY("TEO", "Lakewood after dark is ours. Those robbers hitting the desi shops? Freelancers. Bad for business.\n"
               "We can make them go away. For a cut.");
    c = st_choose("TEO'S OFFER", "Deal\nNo deal\nWho sent you?");
    if (c == 0) {
        SAY("TEO", "Smart. Tuesdays, you don't see nothing. Your street stays quiet.");
        FLAG_SET(F_TEO_DEAL);
        rep_add(FAC_HIERARCHY, 20);
    } else if (c == 1) {
        SAY("TEO", "Respect. The street remembers who says no. Sometimes fondly.");
        rep_add(FAC_HIERARCHY, -10);
        rep_add(FAC_HDL, 10);
    } else {
        SAY("TEO", "Nobody sends me. ...Okay. Everybody sends me. That's how rank works, bro.");
        reality_add(-2);
    }
    FLAG_SET(F_MET_TEO);
    story_factions_check();
}

void price_talk(void) BANKED {
    uint8_t c;
    if (gs.chapter == 6 && FLAG(F_M1_DONE) && !FLAG(F_M2_DONE)) {
        if (FLAG(F_M2_ACTIVE)) {
            SAY("HARLAN PRICE", "Dr. Vane's office, Austin. Bridgeport and Gravelly Lake. The envelope doesn't open itself.");
            return;
        }
        SAY("HARLAN PRICE", "A small favor between partners. Take this envelope to Dr. Vane. Discreetly.");
        SAY("HARLAN PRICE", "Oh, and the police seem to have your description. Unfortunate. Don't get caught.");
        FLAG_SET(F_M2_ACTIVE);
        gta_crime(2);
        MSG("DELIVER TO VANE");
        return;
    }
    if (FLAG(F_MET_PRICE)) {
        SAY("HARLAN PRICE", "Keep the card, Austin. The list doesn't forget a name.");
        return;
    }
    SAY("HARLAN PRICE", "Harlan Price, Ledger Alliance. Lovely little asset you have here. Undervalued.");
    SAY("HARLAN PRICE", "We invest in neighborhoods. Cameras, loans, information. Information is the only inventory that never spoils.");
    c = st_choose("PRICE'S OFFER", "Take the $100\nNot for sale\nWho owns the cams?");
    if (c == 0) {
        life_add(100);
        FLAG_SET(F_PRICE_LOAN);
        rep_add(FAC_LEDGER, 20);
        SAY("HARLAN PRICE", "Wonderful. Our terms are in the fine print. The fine print is in the cameras.");
    } else if (c == 1) {
        rep_add(FAC_LEDGER, -10);
        SAY("HARLAN PRICE", "Everything is for sale, Austin. Some things just haven't been priced yet.");
    } else {
        rep_add(FAC_LEDGER, -5);
        reality_add(-3);
        SAY("HARLAN PRICE", "Our portfolio is diversified. Ask your analyst. She's a client.");
    }
    SAY("", "Price leaves a black card on the bench. Gold letters: THE ISLAND CLUB. Under it: You are on the list.");
    FLAG_SET(F_ISLAND_CARD);
    FLAG_SET(F_MET_PRICE);
    reality_add(-2);
    story_factions_check();
}

void dani_date(void) BANKED {
    uint8_t c;
    if (life.money < 30) {
        SAY("DANI", "Dinner's on you, right? ...You're broke. Come find me when you're not.");
        return;
    }
    life.money -= 30;
    strcpy(ui_text, "TOWNE CENTER GRILL.||Two plates.|One candle.|A lot of history.");
    text_card(0);
    st_backdrop();
    SAY("DANI", "So. Ask me. You've been wanting to for two years.");
    c = st_choose("ASK HER", "Why'd you lie?\nStill with him?\nLet's not.");
    if (c == 0) {
        SAY("DANI", "Because Marcus was safe and you were... real. I wanted both. That's the ugly version. It's also the true one.");
        reality_add(4);
    } else if (c == 1) {
        SAY("DANI", "No. He found out about you, the same way you found out about him. Funny how that works.");
    } else {
        SAY("DANI", "Okay. Then let's just eat. You still put hot sauce on everything?");
        reality_add(2);
    }
    SAY("DANI", "This was nice. Weirdly nice. Do you want to come back to mine?");
    c = st_choose("DANI", "Go with her\nCall it a night");
    if (c == 0) {
        FLAG_SET(F_DANI_NIGHT);
        strcpy(ui_text, "...");
        text_card(0);
        strcpy(ui_text, "MORNING.||Her side of the bed|is cold.");
        text_card(0);
        st_backdrop();
        SAY("NOTE", "\"Last night was nice. I mean it. I'm moving to Portland Friday. Don't call. Be good to yourself, Austin. - D\"");
        life.energy = LIFE_MAX;
    } else {
        SAY("DANI", "Yeah. That's probably smart. One of us should be.");
        SAY("DANI", "I'm moving to Portland Friday. So... this is goodbye. A good one, for once.");
    }
    FLAG_SET(F_DANI_GONE);
    world_reload = 1;      /* she's gone from the lot when the world comes back */
    sv_autosave();
}

void dani_talk(void) BANKED {
    uint8_t c;
    if (!FLAG(F_DANI_MET)) {
        FLAG_SET(F_DANI_MET);
        SAY("DANI", "Austin? Oh wow. ...Hi. It's me. Dani.");
        SAY("AUSTIN", "Dani. Two years. A whole year of us, and you had a boyfriend the entire time.");
        SAY("DANI", "Marcus. I know. I lied to you every day for a year. I'm not going to pretend I didn't.");
    } else {
        SAY("DANI", "You came back over. That's either brave or dumb.");
    }
    c = st_choose("AUSTIN", "Grab dinner?\nTell her off\nWalk away");
    if (c == 0) {
        SAY("AUSTIN", "...Dinner. Just dinner. Towne Center grill, like we used to.");
        dani_date();
    } else if (c == 1) {
        if (!FLAG(F_DANI_TOLD)) {
            FLAG_SET(F_DANI_TOLD);
            SAY("AUSTIN", "You made me feel crazy. I asked you straight up and you looked me in the eye and lied.");
            SAY("DANI", "I know. I was a coward. You weren't crazy. I need you to know that part.");
            reality_add(5);
        } else {
            SAY("DANI", "I heard you the first time, Austin. I deserved it.");
        }
    } else {
        SAY("DANI", "Okay. I'll be around. For a little while.");
    }
}

/* Austin ran her over with a car: she lives; court, community service, probation */
void story_dani_hit(void) BANKED {
    FLAG_SET(F_DANI_HIT);
    FLAG_SET(F_DANI_GONE);
    gs.watched = 0;
    strcpy(ui_text, "You hit Dani.||She's breathing.|Sirens.");
    text_card(1);
    strcpy(ui_text, "LAKEWOOD MUNICIPAL|COURT.||Vehicular assault.|GUILTY.");
    text_card(1);
    strcpy(ui_text, "SHE'LL WALK AGAIN.|SHE WON'T LOOK|AT YOU.");
    text_card(0);
    strcpy(ui_text, "40 HOURS|COMMUNITY SERVICE.||6 MONTHS PROBATION.");
    text_card(0);
    strcpy(ui_text, "Picking up trash|along Steilacoom|Blvd in an orange|vest. Everyone|films you.");
    text_card(0);
    life.hunger = life.hunger > 8 ? life.hunger - 8 : 0;
    life.energy = life.energy > 10 ? life.energy - 10 : 0;
    life.money -= life.money / 5;      /* court fees */
    gs.probation = 45;                 /* minutes of play time */
    reality_add(-8);
    st_backdrop();
    SAY("PROBATION", "While on probation the police pay more attention to you: every crime adds an extra star and stars fade slower. Word gets around, too.");
    world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_PD_DOOR_X, SPOT_LAKEWOOD_PD_DOOR_Y + 1);
    sv_autosave();
}


/* ---------------------------------------------------------------- Chapter 7: Atlanta
 * Rhett Calloway (a fictionalised character): a classmate from Austin's college days back East who uses
 * Austin's breakdown to isolate him, take his phone, tell him who he "really" is, and film him. Nothing sexual
 * is shown; one card acknowledges harm. Austin gets out because someone was still looking for him. */
uint8_t fly(uint8_t to_atlanta) BANKED {
    if (FLAG(F_ATL_ARRIVED) && life.money < 100) {
        SAY("SEATAC", "A one-way ticket is $100. You don't have it.");
        return 0;
    }
    if (FLAG(F_ATL_ARRIVED)) life.money -= 100;
    else SAY("AUSTIN", "Price's envelope money covers the ticket. Of course it does.");
    strcpy(ui_text, to_atlanta ? "SEATAC. GATE B9.||A man across the|aisle films the|runway. Or you." : "HARTSFIELD-JACKSON.|GATE T4.||Going home.|The cameras come too.");
    text_card(0);
    if (to_atlanta) {
        strcpy(ui_text, "WELCOME TO|ATLANTA");
        text_card(0);
        if (!FLAG(F_ATL_ARRIVED)) {
            FLAG_SET(F_ATL_ARRIVED);
            gs.chapter = 7;        /* "New state. Same script." */
        }
        world_place(MAP_ATLANTA, SPOT_ATLANTA_ARRIVE_X, SPOT_ATLANTA_ARRIVE_Y);
    } else {
        world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_BUS_X - 1, SPOT_LAKEWOOD_BUS_Y);
    }
    gs.watched = 0;
    sv_autosave();
    return SECTION_RELOAD;
}

static const char *const rhett_lines[4] = {
    "Steve? Steve doesn't get you like I do. None of them do.",
    "Your shrink, the factions, the chat. Everybody's telling you who you are. I'm the only one actually listening.",
    "You're confused, Austin. You've been confused for years. I know what you really want.",
    "Don't tell anyone you're here. They wouldn't understand us.",
};
static uint8_t rhett_i;

void rhett_talk(void) BANKED {
    uint8_t c;
    if (map_id == MAP_QM2) {
        if (!FLAG(F_RHETT_MET)) {
            FLAG_SET(F_RHETT_MET);
            SAY("RHETT", "Austin? Austin from school? Man. I saw the video. The store thing.");
            SAY("RHETT", "You look like you haven't slept in a week. I've been where you are. Seriously.");
        }
        SAY("RHETT", "I've got a loft over by the net cafe. The couch is yours. No rent. No questions.");
        c = st_choose("RHETT", "Take the couch\nI've got a hotel");
        if (c == 0) {
            FLAG_SET(F_RHETT_STAY);
            SAY("RHETT", "The Lofts, east side. Door code is your birthday. ...What? I remember things.");
            MSG("THE LOFTS");
            world_reload = 1;
        } else {
            SAY("RHETT", "Offer stands. I'm here most nights. You'll come around.");
        }
        return;
    }
    /* in the loft */
    if (!FLAG(F_PHONE_TAKEN) && !FLAG(F_PHONE_BACK)) {
        SAY("RHETT", "Make yourself at home. And give me your phone. You need a break from screens. Trust me.");
        c = st_choose("RHETT", "Hand it over\nKeep it");
        if (c == 0) {
            FLAG_SET(F_PHONE_TAKEN);
            SAY("AUSTIN", "...Okay. Just for a day.");
            MSG("PHONE TAKEN");
            reality_add(-4);
        } else {
            SAY("RHETT", "Suit yourself. You'll hand it over. Everybody does, eventually.");
        }
        return;
    }
    SAY("RHETT", rhett_lines[rhett_i & 3]);
    if ((rhett_i & 3) == 2) SAY("AUSTIN", "...Do you? I can't tell anymore which thoughts are mine and which ones are his.");
    rhett_i++;
    reality_add(-3);
}

void loft_desk(void) BANKED {
    if (!FLAG(F_FOOTAGE)) {
        FLAG_SET(F_FOOTAGE);
        SAY("", "A hard drive full of folders, each labelled with a name. People at their worst. One folder says AUSTIN.");
        SAY("", "Under the drive: a black envelope. THE ISLAND CLUB. PAYMENT ENCLOSED.");
        reality_add(-6);
    }
    if (FLAG(F_PHONE_TAKEN)) {
        SAY("", "Your phone is in the drawer. Fourteen unread messages.");
        gs.flags[F_PHONE_TAKEN >> 3] &= (uint8_t)~(1 << (F_PHONE_TAKEN & 7));
        FLAG_SET(F_PHONE_BACK);
        tinychat_escape();
        world_reload = 1;
    } else if (!FLAG(F_PHONE_BACK)) {
        FLAG_SET(F_PHONE_BACK);
        SAY("", "Your phone buzzes in your pocket. Steve.");
        tinychat_escape();
        world_reload = 1;
    }
}

void loft_couch(void) BANKED {
    if (!FLAG(F_LOFT_NIGHT)) {
        SAY("AUSTIN", "So tired. Just close your eyes for a second.");
        FLAG_SET(F_LOFT_NIGHT);
        strcpy(ui_text, "Some things happened|there I still don't|have words for.");
        text_card(1);
        st_backdrop();
        reality_add(-15);
        SAY("RHETT", "Morning. Don't tell anyone you were here. They wouldn't understand us.");
        world_reload = 1;
    } else {
        SAY("AUSTIN", "No. Not again.");
    }
}

/* walking out of the loft once Austin has his phone back */
uint8_t loft_escape(void) BANKED {
    FLAG_SET(F_ESCAPED);
    strcpy(ui_text, "I walked out.|I didn't look back.");
    text_card(0);
    st_backdrop();
    SAY("AUSTIN", "You don't get to tell me who I am. Nobody gets to write that for me.");
    world_place(MAP_ATLANTA, SPOT_ATLANTA_LOFT_DOOR_X, SPOT_ATLANTA_LOFT_DOOR_Y + 1);
    world_active = 1;
    story_dream_ctx = 1;
    dream_mode = 1;
    dream_area = 3;
    return SECTION_DAYDREAM;
}

void justice(void) BANKED {
    uint8_t c;
    strcpy(ui_text, "THE HOST|dissolves into|static.");
    text_card(1);
    st_backdrop();
    SAY("AUSTIN", "The hard drive is still in my bag. Every name on it is somebody like me.");
    c = st_choose("THE FOOTAGE", "Take it to APD\nPost on Tinychat\nGive it to Teo");
    if (c == 0) {
        strcpy(ui_text, "APD ZONE 5.||A detective watches|ten seconds and|stops the tape.");
        text_card(0);
        strcpy(ui_text, "RHETT CALLOWAY|ARRESTED.||The drive has an|Island Club account|number on it.");
        text_card(0);
        FLAG_SET(F_RHETT_ARRESTED);
        reality_add(10);
    } else if (c == 1) {
        strcpy(ui_text, "THE CLIP TRENDS.||By noon his name is|everywhere. By night|the loft is empty.");
        text_card(0);
        FLAG_SET(F_RHETT_EXPOSED);
        rep_add(FAC_TINYCHAT, 15);
        reality_add(2);
    } else {
        strcpy(ui_text, "Teo's cousins in|Atlanta handle it.||You don't ask how.");
        text_card(1);
        FLAG_SET(F_RHETT_HIER);
        rep_add(FAC_HIERARCHY, 15);
        reality_add(-4);
    }
    FLAG_SET(F_CH7_DONE);
    gs.chapter = 8;      /* "Interventions" */
}
