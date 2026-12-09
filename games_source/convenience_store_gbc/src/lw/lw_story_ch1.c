/* Story, part 2: Dr. Vane's Sessions, Chapters 1-5 people, Steve, the Journal. */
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

static uint8_t kills_base;
static uint8_t checkup_day;

void vane_session(void) BANKED {
    uint8_t c;
    SAY("DR. VANE", "Sit, Austin. The couch, not the chair. The chair is mine.");
    SAY("DR. VANE", "So. Tell me why you are here.");
    SAY("AUSTIN", "I don't know what I'm doing anymore.");
    SAY("DR. VANE", "Good. Then we can begin.");
    c = st_choose("TALK ABOUT", "The store\nThe dreams\nSay nothing");
    if (c == 0) {
        SAY("AUSTIN", "The store, I guess. Everybody comes through. Cops, gangsters, church ladies. Nobody fights inside.");
        SAY("DR. VANE", "Neutral ground. Everyone stops there and nobody belongs there. Including you?");
        reality_add(2);
    } else if (c == 1) {
        SAY("AUSTIN", "There's this phone game. Last Daydream. Lately I see the bosses when I close my eyes.");
        SAY("DR. VANE", "The Imaginary. How delicious. We will spend a lot of time there, you and I.");
        FLAG_SET(F_TOLD_DREAMS);
        reality_add(-5);
    } else {
        SAY("AUSTIN", "...");
        SAY("DR. VANE", "Silence is also speech, Austin. It is just the part you don't get to edit.");
    }
    SAY("DR. VANE", "One more question. Who are you when nobody is watching?");
    c = st_choose("ANSWER", "Just Austin\nAlways watched\nWho are YOU?");
    if (c == 0) {
        SAY("AUSTIN", "Just Austin. Shop guy. Lifts sometimes.");
        SAY("DR. VANE", "Just. Such a small word to hide behind.");
    } else if (c == 1) {
        SAY("AUSTIN", "Honestly? It feels like someone's always watching. The cameras at the store. My phone.");
        SAY("DR. VANE", "Then let's give them something worth watching.");
        FLAG_SET(F_SAID_WATCHED);
        reality_add(-6);
    } else {
        SAY("AUSTIN", "Who are you when nobody's watching?");
        SAY("DR. VANE", "Clever boy. We will come back to that. We always do.");
        reality_add(3);
    }
    SAY("DR. VANE", "The gaze creates reality, Austin. You are already on television. Let's play.");
    SAY("DR. VANE", "Same time next week. Two hundred dollars.");
    if (life.money >= 200) {
        c = st_choose("PAY $200?", "Pay her\nAsk for time");
    } else {
        c = 1;
    }
    if (c == 0) {
        life.money -= 200;
        FLAG_SET(F_PAID_VANE);
        SAY("DR. VANE", "Cash. How old-fashioned. I like you.");
    } else {
        SAY("AUSTIN", "I... can't do two hundred right now.");
        SAY("DR. VANE", "Then you owe me. Don't worry. I always collect.");
        FLAG_SET(F_VANE_DEBT);
    }
    FLAG_SET(F_SESSION1);
    SAY("", "The couch is a Session point. Your first Session will be saved.");
    if (sv_save(gs.slot < 3 ? gs.slot : 0)) MSG("SESSION SAVED");
    ui_hud();
}

void vane_talk(void) BANKED {
    if (!FLAG(F_SESSION1)) {
        vane_session();
    } else if (FLAG(F_HALLU1) && !FLAG(F_SESSION2)) {
        vane_session2();
    } else if (FLAG(F_SESSION2)) {
        SAY("DR. VANE", "Did you do your homework? Coincidences, Austin. Bring me a notebook full of them.");
    } else if (FLAG(F_VANE_DEBT)) {
        SAY("DR. VANE", "Our next Session is not until next week. And you still owe me, Austin. I keep a ledger.");
    } else {
        SAY("DR. VANE", "Next week, Austin. Try to notice who is watching you until then. Write it down.");
    }
}

/* Chapter 2 closes with the second Session (panel 2: "a low-budget TV show directed by someone who hates me") */
void vane_session2(void) BANKED {
    uint8_t c;
    SAY("DR. VANE", "Austin. You look like you slept in a dumpster. Sit.");
    SAY("AUSTIN", "Reality starts to feel like a low-budget TV show. Directed by someone who hates me.");
    SAY("DR. VANE", "Low budget? I am hurt. Tell me what happened.");
    c = st_choose("TELL HER", "The store boss\nI'm sleeping fine\nThe cameras");
    if (c == 0) {
        SAY("AUSTIN", "There was a... monster. From Last Daydream. Behind my register. I fought it.");
        SAY("DR. VANE", "The Imaginary breaking into the shop. Of course it did. Neutral ground is where the masks slip.");
        FLAG_SET(F_TOLD_BOSS);
        reality_add(-4);
    } else if (c == 1) {
        SAY("AUSTIN", "It's fine. I'm sleeping fine.");
        SAY("DR. VANE", "Liar. Good. Lying is the first scene everyone learns.");
        reality_add(2);
    } else {
        SAY("AUSTIN", "Who watches the store cameras? Not me. I never set them up.");
        SAY("DR. VANE", "Interesting question. The wrong person to ask, but interesting.");
        reality_add(-6);
    }
    SAY("DR. VANE", "Homework. Write down every coincidence you see this week. Every repeated line. Every face twice.");
    if (FLAG(F_VANE_DEBT)) {
        SAY("DR. VANE", "And your bill. Four hundred now. I told you I keep a ledger.");
    }
    FLAG_SET(F_SESSION2);
    SAY("DR. VANE", "And Austin? Ask yourself who benefits when you stop trusting your own eyes.");
    gs.chapter = 3;
    world_reload = 1;
    FLAG_SET(C_FIRST + 4);                     /* clue: Vane's ledger */
    if (FLAG(F_HALLU1)) FLAG_SET(C_FIRST + 5); /* clue: the store boss */      /* the Chapter 3 card shows when the world reloads */
    if (sv_save(gs.slot < 3 ? gs.slot : 0)) MSG("SESSION SAVED");
}

/* the hallucination ended: Austin wakes up on the store floor */
void story_after_dream(void) BANKED {
    if (story_dream_ctx == 1) {
        story_dream_ctx = 0;
        dream_result = 0;
        justice();
        sv_autosave();
        return;
    }
    if (dream_result == 1) {
        FLAG_SET(F_HALLU_WON);
        reality_add(3);
        strcpy(ui_text, "You're on the floor|behind the register.||Customers are|filming. Nobody asks|if you're okay.");
    } else {
        reality_add(-6);
        strcpy(ui_text, "You come to on the|floor of Quick Mart.||Somebody laughs.|A camera blinks red.");
    }
    FLAG_SET(F_HALLU1);
    dream_result = 0;
    text_card(1);
    sv_autosave();
}

uint8_t start_chapter2(void) BANKED {
    gs.chapter = 2;
    FLAG_SET(F_NIGHTMARE);
    reality_add(-8);
    nightmare_run();
    sv_autosave();
    return SECTION_RELOAD;
}

void story_factions_check(void) BANKED {
    if (FLAG(F_MET_TEO) && FLAG(F_MET_PRICE) && FLAG(F_TINY_JOIN) && !FLAG(F_CH5_DONE)) {
        FLAG_SET(F_CH5_DONE);
        factions_screen();
        gs.chapter = 6;
        world_reload = 1;
        sv_autosave();
    }
}


void sharma_talk(void) BANKED {
    if (gs.chapter < 4) {
        SAY("MR. SHARMA", "Austin beta. Not a good week. Come back later, I am still counting what they took.");
        return;
    }
    switch (story_stage) {
    case 0:
    case 1:
        SAY("MR. SHARMA", "Austin beta. They took the register, the saffron, even my wife's tiffin.\n"
                          "Police say file a report. A report! Three times I file.\n"
                          "You run a shop too. Show these boys we fight back. Catch three of them at your store.");
        kills_base = rt_stats.kills;
        story_stage = 2;
        MSG("CATCH 3");
        sv_autosave();
        break;
    case 2:
        if ((uint8_t)(rt_stats.kills - kills_base) >= 3) {
            SAY("MR. SHARMA", "Three! The whole street is talking. Here, fifty dollars, no arguing.\n"
                              "Thursday everyone meets at the mandir. Go. Pandit-ji asked for you.");
            life_add(50);
            story_stage = 3;
            MSG("+$50");
            sv_autosave();
        } else {
            SAY("MR. SHARMA", "Keep watching your shop, beta. When they learn one store bites back, they think twice.");
        }
        break;
    default:
        SAY("MR. SHARMA", "Moonlight Holler okra came in fresh today. Best produce in Washington, I swear on my mother.");
        break;
    }
}

void pandit_talk(void) BANKED {
    if (story_stage == 3) {
        SAY("PANDIT-JI", "Austin. Every shopkeeper on this street has a story like Sharma's.\n"
                         "Robbers. Gangs. Men in suits asking questions. Alone we are easy.\n"
                         "Together we are a league. The Hindu Defense League. They want you to lead the watch.");
        SAY("AUSTIN", "...Me? I can barely keep my shelves stocked.");
        SAY("PANDIT-JI", "Shiva does not ask if you are ready. Go. Steve is already printing posters.");
        story_stage = 4;
        sound_chime();
        rep_add(FAC_HDL, 20);
        MSG("HDL!");
        /* panel 4: the TV room, everyone choosing sides */
        strcpy(ui_text, "PEOPLE START|CHOOSING SIDES.");
        text_card(0);
        strcpy(ui_text, "THEY DON'T KNOW|THE WHOLE STORY.");
        text_card(0);
        strcpy(ui_text, "THEY JUST KNOW|THEIR ROLE.");
        text_card(1);
        FLAG_SET(F_TVROOM);
        gs.chapter = 5;
        world_reload = 1;
        sv_autosave();
    } else if (story_stage > 3) {
        SAY("PANDIT-JI", "The League grows, beta. Rest when you can. A tired mind sees ghosts.");
    } else {
        SAY("PANDIT-JI", "Om namah shivaya. Sit, rest a while. The rain will wait.");
        life.energy = life.energy + 4 > LIFE_MAX ? LIFE_MAX : life.energy + 4;
    }
}

void doctor_talk(void) BANKED {
    if (gs.chapter >= 2 && !FLAG(F_ANAND_CH2)) {
        FLAG_SET(F_ANAND_CH2);
        SAY("DR. ANAND", "Austin, sit. You're shaking. Nightmares? Seeing things that aren't there?");
        SAY("AUSTIN", "I fought a monster in my store. People filmed it.");
        SAY("DR. ANAND", "Okay. No judgment. Your brain is exhausted and scared, and that is treatable.\n"
                         "Sleep, real meals, people you trust. And you come back here. Not just to the couch on Bridgeport.");
        reality_add(8);
        MSG("REALITY +8");
        return;
    }
    SAY("DR. ANAND", "Austin. How are you sleeping? Eating? Real food, not chips from your own shelves.");
    if (checkup_day != (uint8_t)(life.lifts + life.money)) {
        checkup_day = (uint8_t)(life.lifts + life.money);
        SAY("DR. ANAND", "If things ever start to feel... loud, or the walls start watching you, come see me first.\n"
                         "No judgment in here. Ever.");
        life.energy = life.energy + 6 > LIFE_MAX ? LIFE_MAX : life.energy + 6;
        MSG("CHECKUP");
    }
}


