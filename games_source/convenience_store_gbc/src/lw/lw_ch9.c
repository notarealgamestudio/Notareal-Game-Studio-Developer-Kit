/* Chapter 9, "Paid Television Actors" (panel 9):
 *   "They're everywhere. Baristas. Strangers. Lovers. Enemies. They don't know they're acting. Or maybe they do.
 *    Does it matter?"
 *
 *  - grave's crew puts the Actor Detector on Austin's phone (Phone > Apps). While it is on, talking to a stranger
 *    shows a Suspicion score first (repeated lines, looping routes, manufactured coincidences) and a guessed role.
 *    It never confirms anything.
 *  - After the line Austin can break the script: say something off-script or ask an unexpected question. The
 *    actor glitches, repeats, or falls out of role, and a "confirmed" actor still has real feelings.
 *  - The Extra: a white-masked figure who doesn't seem to know their role. Seen in the downtown park, then at the
 *    wrong shelf in Quick Mart #2, then in the Basement.
 *  - With 3 scans, 1 broken script and both sightings done, grave calls it: expose the actors, recruit them into
 *    the network, or leave them alone. Then Chapter 10.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

/* a plain white mask, grey hoodie */
static const palette_color_t extra_pal[4] = {0, RGB(4, 4, 5), RGB(30, 30, 29), RGB(13, 13, 15)};

static uint8_t scans(void) {
    return (uint8_t)((FLAG(F_SCAN1) ? 1 : 0) + (FLAG(F_SCAN2) ? 1 : 0) + (FLAG(F_SCAN3) ? 1 : 0));
}

static uint8_t ready(void) { return (uint8_t)(scans() >= 3 && FLAG(F_BROKE) && FLAG(F_EXTRA2)); }

void ch9_spawn(uint8_t map) BANKED {
    lw_actor_t *a;
    if (gs.chapter != 9) return;
    if (map == MAP_ATLANTA && !FLAG(F_EXTRA1)) {
        set_sprite_palette(SPAL_SAFFRON, 1, extra_pal);
        a = actor_add(A_STORY, MPOS(47, 32), SPAL_SAFFRON, T_EXTRA);
        if (a) a->dir = DIR_LEFT;
    } else if (map == MAP_QM2 && FLAG(F_EXTRA1) && !FLAG(F_EXTRA2)) {
        set_sprite_palette(SPAL_SAFFRON, 1, extra_pal);
        a = actor_add(A_STORY, MPOS(6, 4), SPAL_SAFFRON, T_EXTRA);
        if (a) a->dir = DIR_UP;
    } else if (map == MAP_BASEMENT && FLAG(F_EXTRA2)) {
        set_sprite_palette(SPAL_SAFFRON, 1, extra_pal);
        actor_add(A_STORY, MPOS(2, 5), SPAL_SAFFRON, T_EXTRA);
    }
}

/* ---------------------------------------------------------------- the Actor Detector */
static void num2(char *p, uint8_t v) {
    p[0] = (char)('0' + v / 10);
    p[1] = (char)('0' + v % 10);
    p[2] = 0;
}

static const char *const guess[5] = {"STRANGER?", "BARISTA?", "LOVER?", "ENEMY?", "EXTRA?"};

void ch9_scan(uint8_t talk) BANKED {
    uint8_t s = (uint8_t)(((uint16_t)talk * 37 + gs.chapter * 11) % 60 + 10);
    s = (uint8_t)(s + (99 - gs.reality) / 5);
    if (gs.watched) s = (uint8_t)(s + 10);
    if (s > 99) s = 99;
    strcpy(ui_name, "ACTOR DETECTOR");
    strcpy(ui_text, "SUSPICION ");
    num2(ui_text + strlen(ui_text), s);
    strcat(ui_text, "%\nROLE: ");
    strcat(ui_text, guess[gta_role(talk)]);
    strcat(ui_text, s >= 60 ? "\nRepeated lines. Looping route." : "\nPattern: unclear.");
    strcat(ui_text, "\nTHE DETECTOR CANNOT CONFIRM.");
    ui_dialog();
    if (!FLAG(F_SCAN1)) FLAG_SET(F_SCAN1);
    else if (!FLAG(F_SCAN2)) FLAG_SET(F_SCAN2);
    else if (!FLAG(F_SCAN3)) {
        FLAG_SET(F_SCAN3);
        MSG("3 SCANS");
    }
    reality_add(-1);
}

/* breaking the script: three kinds of reaction, picked by who it is */
static const char *const glitch[4] = {
    "Rain again. Rain again. Must be a day ending in... ending in... Sorry. What was the question?",
    "I'm not lost. I'm not lost. I'm exploring. I'm. Hold on. Who told you to ask me that?",
    "Traffic on the Connector is the real... is the... You're not supposed to say that part back to me.",
    "Moonlight Holler. Best produce. Best. Okay, I don't actually know what a holler is.",
};
static const char *const unrole[4] = {
    "...Sorry. I had a whole thing ready. I'm just tired, man. My kid's sick and I've been on my feet since five.",
    "Honestly? Somebody pays me forty bucks to stand on this corner and look busy. I don't know who. Venmo.",
    "I used to do theater. Now I just do this. Same thing, worse lighting.",
    "You know what, nobody's asked me a real question in weeks. Thanks. I mean it.",
};

void ch9_break(uint8_t talk) BANKED {
    uint8_t c;
    strcpy(ui_name, "OFF SCRIPT?");
    strcpy(ui_text, "Speak off-script\nAsk who they are\nLet it go");
    c = ui_menu();
    if (c == 255 || c == 2) return;
    sound_effect();
    strcpy(ui_name, "");
    if (c == 0) {
        SAY("AUSTIN", "My ex lied to me for a year. A man I trusted locked me in his loft. How's your day?");
        strcpy(ui_text, (talk & 1) ? glitch[talk & 3] : unrole[talk & 3]);
    } else {
        SAY("AUSTIN", "Who are you? Not your line. You.");
        strcpy(ui_text, (talk & 1) ? unrole[(talk + 1) & 3] : glitch[(talk + 1) & 3]);
    }
    ui_dialog();
    SAY("AUSTIN", (talk & 1) ? "They fell out of it. Whatever it was." : "...Actor or not, that was a real person talking.");
    if (!FLAG(F_BROKE)) {
        FLAG_SET(F_BROKE);
        MSG("SCRIPT BROKEN");
    }
    st_restore(1);
}

/* ---------------------------------------------------------------- the Extra */
static void extra_park(void) {
    SAY("THE EXTRA", "Hi. Sorry. Do you know where we're supposed to stand? Nobody gave me any pages.");
    SAY("AUSTIN", "...You're wearing a mask.");
    SAY("THE EXTRA", "Am I? I thought everyone was.");
    SAY("THE EXTRA", "I'll try the store. Stores always need people in the back of the shot.");
    strcpy(ui_text, "THE EXTRA|WALKS OFF THE EDGE|OF THE FRAME.");
    text_card(1);
    FLAG_SET(F_EXTRA1);
    reality_add(-3);
    world_reload = 1;
}

static void extra_store(void) {
    SAY("THE EXTRA", "This shelf is wrong, right? I keep putting the chips back and somebody keeps moving them.");
    SAY("THE EXTRA", "Are you the lead? You look like a lead.");
    SAY("AUSTIN", "I run a store.");
    SAY("THE EXTRA", "That's what a lead would say.");
    SAY("KEMI", "That one comes in every day. Never buys anything. Never on any schedule I've got.");
    FLAG_SET(F_EXTRA2);
    reality_add(-2);
    MSG("SEEN TWICE");
    world_reload = 1;
}

static void finale(void) {
    uint8_t c;
    strcpy(ui_text, "THEY'RE EVERYWHERE.||BARISTAS. STRANGERS.|LOVERS. ENEMIES.");
    text_card(1);
    strcpy(ui_text, "THEY DON'T KNOW|THEY'RE ACTING.||OR MAYBE THEY DO.||DOES IT MATTER?");
    text_card(0);
    st_backdrop();
    SAY("GRAVE", "Forty feeds. Every one of them has somebody saying the same line twice. Some of them get paid. Some of them just... do it.");
    SAY("GRAVE", "The chat wants a decision. You found them, store guy. What do we do?");
    SAY("THE EXTRA", "Everyone keeps looking at me like I'm supposed to do something. I'm just here.");
    c = st_choose("THE ACTORS", "Expose them\nRecruit them\nLeave them be");
    if (c == 0) {
        strcpy(ui_text, "THE LIST GOES UP.||TINYCHAT EXPLODES.|EVERY FACE GETS|A NAME.");
        text_card(1);
        st_backdrop();
        SAY("THE EXTRA", "...You put me on it too.");
        SAY("AUSTIN", "I wanted somebody to finally see the set. Now everybody's looking at the people standing on it.");
        FLAG_SET(F_ACT_EXPOSED);
        rep_add(FAC_TINYCHAT, 15);
        rep_add(FAC_LEDGER, -10);
        gta_crime(2);
        reality_add(-6);
    } else if (c == 1) {
        strcpy(ui_text, "WE PAY THEM BETTER.||THE NETWORK GROWS:|EYES ON EVERY|CORNER STORE.");
        text_card(0);
        st_backdrop();
        SAY("BARISTA", "So I just... watch the block? For you?");
        SAY("AUSTIN", "For everybody. Sharma's shop. The pandit's temple. Every uncle with a register. You see a crew casing a store, you text grave.");
        SAY("THE EXTRA", "Do I get pages now?");
        SAY("AUSTIN", "You get a phone number. That's better than pages.");
        FLAG_SET(F_ACT_RECRUIT);
        rep_add(FAC_HDL, 10);
        rep_add(FAC_TINYCHAT, 5);
        if (life.money >= 50) life.money -= 50;
        st_restore(3);
    } else {
        strcpy(ui_text, "SOME OF THEM ARE|JUST PEOPLE.||LET THEM BE PEOPLE.");
        text_card(0);
        st_backdrop();
        SAY("THE EXTRA", "Thanks. I think I'm going to go figure out who I am.");
        SAY("", "The Extra takes off the mask. Underneath is just a face. Tired. Nobody you know. They walk up the stairs and out.");
        SAY("GRAVE", "huh. never seen anybody leave the Basement on purpose.");
        FLAG_SET(F_ACT_LEFT);
        reality_add(8);
    }
    strcpy(ui_text, "SHE HIRES ACTORS|TO PLAY THE THEMES.||SOMEBODY IS|DIRECTING THIS.");
    text_card(1);
    FLAG_SET(F_CH9_DONE);
    gs.chapter = 10;     /* "The Gaze and the Scene" */
    world_mark_here();
    sv_autosave();
    world_reload = 1;
}

void ch9_extra(void) BANKED {
    if (gs.chapter != 9) {
        SAY("THE EXTRA", "...");
        return;
    }
    if (!FLAG(F_EXTRA1)) {
        extra_park();
        return;
    }
    if (!FLAG(F_EXTRA2)) {
        extra_store();
        return;
    }
    if (ready()) {
        finale();
        return;
    }
    SAY("THE EXTRA", "I watch the feeds. I'm on one. I keep waiting for me to do something.");
}

/* grave in the Basement; returns 1 if Chapter 9 handled the talk */
uint8_t ch9_grave(void) BANKED {
    if (gs.chapter != 9) return 0;
    if (ready()) {
        finale();
        return 1;
    }
    SAY("GRAVE", FLAG(F_DETECT_ON) ? "Scan people. Break a script or two. And find that masked one, they keep showing up on our feeds."
                                   : "Turn the Actor Detector on. Phone, Apps. We built it. It mostly works.");
    return 1;
}

/* the end of Chapter 8 hands Austin the app */
void ch9_unlock(void) BANKED {
    FLAG_SET(F_DETECTOR);
    SAY("GRAVE", "(tinychat) new app on your phone. ACTOR DETECTOR. we built it. scan anybody. it tells you who's acting. mostly.");
    SAY("GRAVE", "(tinychat) also. theres someone in a white mask on our feeds. downtown park. they dont seem to know their role either.");
}
