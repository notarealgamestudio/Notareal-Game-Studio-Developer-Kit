/* Chapter 8, "Interventions" (panel 8): "They intervene. Not to save me. To place their bet."
 *
 * Ben and Samurai are waiting in Austin's Atlanta hotel room after Rhett.
 *  - Ben: Austin's old reading partner, the one who taught him Deleuze and Foucault. Interpretation.
 *  - Samurai: a big red-headed white guy from Nashville; the name is a nickname with a story. FBI on one side,
 *    the Old Families on the other. Disappearance.
 * The map table scene:
 *  1. The case board: during the Rhett weeks Austin pinned a red string from Rhett's photo to "everyone".
 *     Ben: "One man hurt you. A government is killing people. Both are real. Neither one is a whole people."
 *     Tear it down (+Reality) or leave it up (-Reality; it can still be cut later from the board).
 *  2. Tools and bets: five patrons each put a tool on the table; each tool carries a bet with a price tag that
 *     shows in the Journal. Austin can carry at most three. Handing one back breaks the bet and costs rep.
 *  3. Samurai's lesson: a Ledger car has been tailing Austin. Leave the hotel and lose it (Watched to zero:
 *     time, neutral ground, or Vanish). MISSION PASSED / FOR WHOM? ends the chapter.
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

/* auburn hair and beard, pale skin, a faded navy T-shirt */
static const palette_color_t samurai_pal[4] = {0, RGB(17, 6, 2), RGB(30, 23, 19), RGB(7, 10, 19)};

#define BETS 5
static const uint8_t bet_flag[BETS] = {F_BET_BEN, F_BET_SAM, F_BET_TEO, F_BET_PRICE, F_BET_TINY};
static const uint8_t bet_fac[BETS] = {0xFF, 0xFF, FAC_HIERARCHY, FAC_LEDGER, FAC_TINYCHAT};
static const char *const bet_tool[BETS] = {"INTERPRETATION", "VANISH", "GARAGE PASS", "WALLET CREDIT", "RUMOR APP"};
static const char *const bet_giver[BETS] = {"BEN", "SAMURAI", "TEO", "HARLAN PRICE", "GRAVE"};
static const char *const bet_pitch[BETS] = {
    "Read the role cards on the Script Layer without it eating you. There are no facts, only interpretations. "
    "So pick yours on purpose.",
    "Phone app. Hit it and every eye on you finds somethin' else to look at. Costs twenty bucks a pop. "
    "Attachment's the root of suffering, bud. Cash is attachment.",
    "My cousin's garage on the Westside tunes anything with wheels. Your cars go faster. Hierarchy takes care of its own.",
    "A line of credit. One hundred fifty dollars, today, no questions. Think of it as an investment in your story.",
    "Rumor app. Post something wild and the chat looks at that instead of you. Small price. Everything's content.",
};
static const char *const bet_terms[BETS] = {
    "BEN BETS: you write your own lines.\nPRICE: sign anybody's script and lose 10 Reality.",
    "OLD FAMILIES BET: you stay out of Ledger business.\nPRICE: Ledger rep -8 now.",
    "HIERARCHY BETS: you run their deliveries.\nPRICE: you owe Teo one job, Chapter 12.",
    "THE LEDGER BETS: you become their face.\nPRICE: $300 due in Chapter 12.",
    "TINYCHAT BETS: you stay interesting.\nPRICE: they can post you any time. Each rumor costs Reality.",
};

static uint8_t carried(void) {
    uint8_t i, n = 0;
    for (i = 0; i < BETS; i++)
        if (FLAG(bet_flag[i])) n++;
    return n;
}

void ch8_spawn(void) BANKED {
    lw_actor_t *a;
    if (gs.chapter < 8) return;
    set_sprite_palette(SPAL_SAFFRON, 1, samurai_pal);
    a = actor_add(A_STORY, MPOS(6, 4), SPAL_PED_A, T_BEN);
    if (a) a->dir = DIR_RIGHT;
    a = actor_add(A_STORY, MPOS(8, 4), SPAL_SAFFRON, T_SAMURAI);
    if (a) a->dir = DIR_LEFT;
}

/* ---------------------------------------------------------------- the red string */
static void board_scene(void) {
    uint8_t c;
    strcpy(ui_text, "THE BOARD.||A NEW RED STRING.|FROM RHETT'S PHOTO|TO... EVERYONE.");
    text_card(1);
    st_backdrop();
    SAY("AUSTIN", "It's not one man. It can't be one man. It's all of them. They all knew. They're all in on it.");
    SAY("BEN", "All of who, Austin? Say it out loud. Then listen to how it sounds.");
    SAY("AUSTIN", "...People like him. People like the ones on the news.");
    SAY("BEN", "By some people's count, I'm 'people like him.' I'm the guy who read you Deleuze at two in the morning in a Denny's.");
    SAY("BEN", "One man hurt you. A government is killing people. Both are real. Neither one is a whole people.");
    SAY("SAMURAI", "That string's heavy, bud. You don't gotta carry it.");
    c = st_choose("THE RED STRING", "Tear it down\nLeave it up");
    if (c == 0) {
        strcpy(ui_text, "THE RED STRING|COMES OFF THE WALL.||WHAT HAPPENED|STAYS PINNED.");
        text_card(0);
        st_backdrop();
        FLAG_SET(F_BOARD_DOWN);
        reality_add(8);
        SAY("BEN", "Good. Now the board shows what happened to you, not what you're scared of. That's a weapon. The other thing was a trap.");
    } else {
        FLAG_SET(F_BOARD_KEPT);
        reality_add(-6);
        SAY("BEN", "Then it keeps growing. It'll eat the real leads. When you want the scissors, I'm right here.");
    }
}

/* from the Journal's case board while the red string is still up */
void ch8_cut_string(void) BANKED {
    SAY("AUSTIN", "Rhett. One man. That's the string. Everything past him was me drowning.");
    FLAG_SET(F_BOARD_DOWN);
    reality_add(6);
    MSG("STRING CUT");
}

/* ---------------------------------------------------------------- tools and bets */
static void bets_menu(void) {
    uint8_t c, i, k;
    for (;;) {
        strcpy(ui_name, "ON THE TABLE");
        ui_text[0] = 0;
        for (i = 0; i < BETS; i++) {
            strcat(ui_text, FLAG(bet_flag[i]) ? "*" : " ");
            strcat(ui_text, bet_tool[i]);
            strcat(ui_text, "\n");
        }
        strcat(ui_text, " Done");
        c = ui_menu();
        if (c >= BETS) break;
        if (c == 0 && !FLAG(F_BOARD_DOWN)) {
            SAY("BEN", "Not while that red string's up. I only bet on people who can erase a line.");
            continue;
        }
        strcpy(ui_name, bet_giver[c]);
        strcpy(ui_text, bet_pitch[c]);
        ui_dialog();
        strcpy(ui_name, "THE BET");
        strcpy(ui_text, bet_terms[c]);
        ui_dialog();
        if (FLAG(bet_flag[c])) {
            k = st_choose(bet_tool[c], "Keep it\nHand it back");
            if (k == 1) {
                /* breaking a bet: the patron remembers */
                FLAG_CLR(bet_flag[c]);
                FLAG_SET(F_BET_BROKEN);
                if (bet_fac[c] != 0xFF) rep_add(bet_fac[c], -10);
                else reality_add(-2);
                SAY(bet_giver[c], c == 1 ? "No hard feelin's. Mostly." : c == 0 ? "Fair. Just don't let anybody else write you either." : "You don't hand things back to us. You'll see.");
            }
            continue;
        }
        if (carried() >= 3) {
            SAY("SAMURAI", "Three's plenty, bud. Every one of those has a hook in it. Hand one back first.");
            continue;
        }
        k = st_choose(bet_tool[c], "Take it\nLeave it");
        if (k != 0) continue;
        FLAG_SET(bet_flag[c]);
        sound_chime();
        switch (c) {
        case 1: rep_add(FAC_LEDGER, -8); break;
        case 2: rep_add(FAC_HIERARCHY, 5); break;
        case 3: rep_add(FAC_LEDGER, 5); life_add(150); break;
        case 4: rep_add(FAC_TINYCHAT, 5); break;
        }
        strcpy(ui_text, "TOOL: ");
        strcat(ui_text, bet_tool[c]);
        ui_hud_msg();
    }
    if (!carried()) SAY("BEN", "Nothing? Interesting. Nobody's got money on you, then. That's either freedom or a target.");
    else SAY("AUSTIN", "They give me tools so I can fight in their game. Or maybe my game.");
}

static void map_table(void) {
    strcpy(ui_text, "THE MAP TABLE.||THEY INTERVENE.|NOT TO SAVE ME.|TO PLACE THEIR BET.");
    text_card(0);
    st_backdrop();
    SAY("SAMURAI", "Hey, bud. Drove down from Nashville soon as Steve called. Four hours, two Waffle Houses.");
    SAY("AUSTIN", "...Samurai.");
    SAY("SAMURAI", "Don't start. Name's a long story. Involves a sword, a pawn shop, and a man in Murfreesboro I owe an apology.");
    SAY("BEN", "Austin. Sit. There are no facts, only interpretations. Rhett had one about you. You refused it. That's the whole game.");
    SAY("BEN", "But look at this table. Every faction in two states just found out you're worth something. They're going to hand you tools.");
    SAY("SAMURAI", "And every tool's got a string on it. Somebody's bettin' on what you'll do with it.");
    SAY("AUSTIN", "They intervene. Not to save me. To place their bet.");
    SAY("BEN", "Before any of that. Show me your board.");
    board_scene();
    bets_menu();
    SAY("SAMURAI", "One more thing. Gray sedan's been parked across the street since you checked in. Ledger plates. Let's see you lose it.");
    SAY("SAMURAI", "The art of war is the art of disappearance. Look at me. Big ol' boy like me, and nobody ever sees me comin'.");
    FLAG_SET(F_TABLE);
    FLAG_SET(F_TAIL_ACTIVE);
    MSG("LOSE THE TAIL");
    world_reload = 1;
}

void ch8_table(void) BANKED {
    if (!FLAG(F_TABLE)) {
        map_table();
        return;
    }
    SAY("", "A map of two states. Pins in Lakewood, pins in Atlanta. Ben has drawn one circle around the whole thing and written: WHO PROFITS?");
    if (!FLAG(F_CH8_DONE)) {
        st_backdrop();
        bets_menu();
        world_reload = 1;
    }
}

static const char *const ben_lines[4] = {
    "Power is production. It doesn't just say no. It makes things. Including you, if you let it.",
    "Destroy the author. Start with the one in your head.",
    "Foucault would love Atlanta. Cameras everywhere and everybody calls it freedom.",
    "You don't have to believe me. Just notice who benefits when you believe anything.",
};
static const char *const sam_lines[4] = {
    "My FBI guy and my Old Families guy eat at the same Cracker Barrel. Neither one knows about the other. That's the job.",
    "Attachment is the root of suffering. Also hot chicken. Nashville hot chicken is the root of suffering and joy.",
    "Sun Tzu says appear weak when you're strong. I just appear large. Works about the same.",
    "Nobody remembers a big redheaded fella in a Titans shirt. That's my whole cover, bud.",
};
static uint8_t line_i;

void ch8_talk(uint8_t who) BANKED {
    if (who == T_BEN) {
        if (!FLAG(F_TABLE)) {
            ch8_table();
            return;
        }
        if (!FLAG(F_BOARD_DOWN)) {
            SAY("BEN", "Still got that red string up? Want the scissors?");
            if (st_choose("THE RED STRING", "Cut it\nNot yet") == 0) {
                strcpy(ui_text, "THE RED STRING|COMES OFF THE WALL.||WHAT HAPPENED|STAYS PINNED.");
                text_card(0);
                st_backdrop();
                FLAG_SET(F_BOARD_DOWN);
                reality_add(8);
                SAY("BEN", "There he is.");
                world_reload = 1;
            }
            return;
        }
        if (FLAG(F_TAIL_ACTIVE)) {
            SAY("BEN", "Samurai's lesson first. Go lose that sedan. I'll be here reading.");
            return;
        }
        SAY("BEN", ben_lines[line_i++ & 3]);
        return;
    }
    /* Samurai */
    if (!FLAG(F_TABLE)) {
        SAY("SAMURAI", "Ben does the talkin' first. He gets real particular about it. Pull up a chair at the table.");
        return;
    }
    if (FLAG(F_TAIL_ACTIVE)) {
        SAY("SAMURAI", FLAG(F_BET_SAM) ? "Gray sedan, out front. Lose it. Or hit Vanish on your phone and let the twenty bucks go."
                                       : "Gray sedan, out front. Lose it. Hide, wait it out, or duck into Quick Mart. Cameras there don't count.");
        return;
    }
    SAY("SAMURAI", sam_lines[line_i++ & 3]);
}

/* ---------------------------------------------------------------- the tail */
void ch8_hotel_exit(void) BANKED {
    if (FLAG(F_TAIL_ACTIVE) && !FLAG(F_TAIL_STARTED)) {
        FLAG_SET(F_TAIL_STARTED);
        gs.watched = 3;
        MSG("LOSE THE SEDAN");
    }
}

uint8_t ch8_tick(void) BANKED {
    if (!FLAG(F_TAIL_STARTED) || gs.watched) return 0;
    if (map_id != MAP_ATLANTA && map_id != MAP_QM2) return 0;
    FLAG_CLR(F_TAIL_ACTIVE);
    FLAG_CLR(F_TAIL_STARTED);
    FLAG_SET(F_TAIL_DONE);
    strcpy(ui_text, "MISSION PASSED||TAIL LOST.||FOR WHOM?");
    text_card(0);
    st_backdrop();
    SAY("SAMURAI", "(text) Told you. Nobody sees the big guy comin'. Nobody sees you either, now. Don't get used to it.");
    SAY("BEN", "(text) Every one of them has money on you. Good. That means you can make them nervous.");
    strcpy(ui_text, "THEY GIVE ME TOOLS|SO I CAN FIGHT IN|THEIR GAME.||OR MAYBE MY GAME.");
    text_card(0);
    FLAG_SET(F_CH8_DONE);
    life_add(40);
    st_backdrop();
    ch9_unlock();
    gs.chapter = 9;      /* "Paid Television Actors" */
    world_mark_here();
    sv_autosave();
    return SECTION_RELOAD;
}

/* busted mid-tail: start over from the hotel */
void ch8_busted(void) BANKED {
    if (FLAG(F_TAIL_STARTED)) FLAG_CLR(F_TAIL_STARTED);
}

/* ---------------------------------------------------------------- phone tools */
void ch8_vanish(void) BANKED {
    if (!gs.watched) {
        SAY("VANISH", "Nobody's looking. Save your twenty.");
        return;
    }
    if (life.money < 20) {
        SAY("VANISH", "Not enough to let go of. You need $20.");
        return;
    }
    life.money -= 20;
    gs.watched = 0;
    st_restore(2);
    SAY("VANISH", "You let go of twenty dollars and a little of who they think you are. Eyes slide off you.");
}

void ch8_rumor(void) BANKED {
    if (!gs.watched) {
        SAY("RUMOR APP", "The chat's not looking at you right now. Don't give them a reason.");
        return;
    }
    gs.watched--;
    reality_add(-2);
    rep_add(FAC_TINYCHAT, 1);
    SAY("RUMOR APP", "You post: 'saw a guy fighting AIR at the airport'. The chat goes looking for him instead.");
}

/* ---------------------------------------------------------------- Journal: active bets with their price tags */
void ch8_bets_journal(void) BANKED {
    uint8_t i, any = 0;
    strcpy(ui_name, "BETS");
    for (i = 0; i < BETS; i++) {
        if (!FLAG(bet_flag[i])) continue;
        any = 1;
        strcpy(ui_name, bet_tool[i]);
        strcpy(ui_text, bet_terms[i]);
        ui_dialog();
    }
    if (!any) {
        strcpy(ui_name, "BETS");
        strcpy(ui_text, gs.chapter >= 8 ? "Nobody has money on me right now. The tools are still on the map table in the hotel."
                                        : "No bets yet.");
        ui_dialog();
    }
}
