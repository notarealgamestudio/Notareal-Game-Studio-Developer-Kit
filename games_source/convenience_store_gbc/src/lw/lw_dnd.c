/* D&D at the card store, Saturdays and Sundays: "The Drowned Crown of Lake Steilacoom".
 * Marcus runs it; Kayla and Steve play (Steve says he's "just here for the snacks"). Three sessions, one per weekend
 * day. Austin picks a class the first time (Rogue, Bard or Paladin); every scene is a d20 roll against a DC, with
 * +3 when the scene fits your class and +2 for the lucky d20. Each session is ordinary time with people: Reality up.
 * gs.dnd: bits 0-1 class (1 Rogue, 2 Bard, 3 Paladin), bits 2-3 sessions played.
 */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "shared/life.h"
#include "shared/sound.h"

static uint8_t d20(void) {
    static uint16_t s = 0x51ED;
    s ^= (uint16_t)(sys_time * 3u + gs.play_sec + gs.day_min);
    s = (uint16_t)(s * 25173u + 13849u);
    return (uint8_t)(1 + (s >> 8) % 20);
}

static void num(char *o, uint8_t v) {
    if (v >= 10) *o++ = (char)('0' + v / 10);
    *o++ = (char)('0' + v % 10);
    *o = 0;
}

/* one scene: returns 1 on a success */
static uint8_t scene(const char *setup, const char *menu, uint8_t fit, uint8_t dc, const char *win, const char *lose) {
    uint8_t c, r, total, cls = (uint8_t)(gs.dnd & 3);
    SAY("MARCUS (DM)", setup);
    c = st_choose("YOU", menu);
    r = d20();
    total = (uint8_t)(r + (c + 1 == fit || cls == fit ? 3 : 0) + (gs.inv[IT_D20] ? 2 : 0));
    strcpy(ui_name, "ROLL");
    strcpy(ui_text, "d20: ");
    num(ui_text + strlen(ui_text), r);
    if (total != r) {
        strcat(ui_text, " +");
        num(ui_text + strlen(ui_text), (uint8_t)(total - r));
    }
    strcat(ui_text, " = ");
    num(ui_text + strlen(ui_text), total);
    strcat(ui_text, "  vs DC ");
    num(ui_text + strlen(ui_text), dc);
    strcat(ui_text, r == 20 ? "\nNATURAL 20!" : r == 1 ? "\nNatural 1. The table groans." : total >= dc ? "\nSUCCESS" : "\nFAIL");
    ui_dialog();
    sound_chime();
    if (r == 20 || (r != 1 && total >= dc)) {
        SAY("MARCUS (DM)", win);
        return 1;
    }
    SAY("MARCUS (DM)", lose);
    return 0;
}

void dnd_session(void) BANKED {
    uint8_t played = (uint8_t)((gs.dnd >> 2) & 3), wins = 0, c;
    if (gs.day < 5) {
        SAY("MARCUS (DM)", "D&D is Saturdays and Sundays, back table. Bring snacks. Steve always forgets.");
        return;
    }
    if ((gs.day == 5 && FLAG(F_DND_SAT)) || (gs.day == 6 && FLAG(F_DND_SUN))) {
        SAY("MARCUS (DM)", "We already played today, man. Same time next session. I need to prep the lich's tax returns.");
        return;
    }
    if (played >= 3) {
        SAY("MARCUS (DM)", "The Drowned Crown is done. You saved Steilacoom. I'm writing a new campaign. It has a convenience store in it.");
        reality_add(1);
        return;
    }
    strcpy(ui_text, played == 0 ? "D&D NIGHT||THE DROWNED CROWN|OF LAKE STEILACOOM" : played == 1 ? "SESSION TWO||THE LICH'S|ACCOUNTANT" : "SESSION THREE||THE DROWNED CROWN");
    text_card(0);
    st_backdrop();
    if (!(gs.dnd & 3)) {
        SAY("MARCUS (DM)", "New player! Pull up a chair. Kayla's a wizard, Steve's a barbarian who is mostly here for the snacks. What are you?");
        SAY("STEVE", "I'm a barbarian named Steve. It's a different Steve.");
        c = st_choose("CLASS", "Rogue\nBard\nPaladin");
        gs.dnd = (uint8_t)((gs.dnd & ~3) | (c + 1));
        SAY("KAYLA", c == 0 ? "A rogue. Of course. You have rogue energy." : c == 1 ? "A bard! Finally somebody who can talk to the NPCs." : "A paladin. Okay, Mr. Oath. Don't judge my wizard.");
    }
    if (played == 0) {
        wins += scene("Under Lake Steilacoom is a sunken keep. The gate is locked and covered in barnacles. What do you do?",
                      "Pick the lock\nSing it open\nBash it in", 1, 12,
                      "The gate grinds open. Lake water pours out around your boots. Something below has been waiting.",
                      "The gate holds. Kayla blasts it with a firebolt. 'You're welcome.'");
        wins += scene("A goblin in a tiny visor charges a toll to cross the drowned bridge. Two gold, or 'a really good compliment.'",
                      "Sneak past\nCompliment him\nStare him down", 2, 11,
                      "The goblin lets you through and asks for your number. Steve says he's in love with this goblin.",
                      "The goblin charges you double. Steve pays. Steve did not have gold. Steve is in debt now.");
    } else if (played == 1) {
        wins += scene("The lich keeps an accountant: a skeleton in reading glasses, buried in parchment. He has the crown's location in a ledger.",
                      "Steal the ledger\nTalk shop\nDemand it", 1, 13,
                      "You get the ledger. Every page is the same number, over and over. Marcus won't say what it means.",
                      "He calls security. Security is three more skeletons. Kayla sighs and rolls initiative.");
        wins += scene("The skeletons want to unionize. They need someone to speak for them.",
                      "Pick their pockets\nGive a speech\nSwear an oath", 2, 12,
                      "The skeletons strike. The lich's whole operation stops. 'This is the most political D&D has ever been,' says Kayla.",
                      "The speech wanders. The skeletons stay on the clock. One of them looks disappointed in you.");
    } else {
        wins += scene("The lich rises from the drowned throne, wearing the Crown. 'Every one of you was written by someone else,' it says.",
                      "Strike from shadow\nRewrite the story\nHold your ground", 3, 14,
                      "You knock the Crown off its skull. It hits the water and the whole lake goes quiet. Even Steve stops eating.",
                      "The lich laughs. Steve's barbarian takes the hit for you and goes down. 'Worth it,' Steve says.");
        wins += scene("The Crown is yours. Whoever wears it rules Steilacoom forever. Everyone looks at you.",
                      "Hide it\nGive it away\nThrow it in", 3, 10,
                      "You throw the Crown into the deepest part of the lake. Marcus closes his binder. 'That's the right ending,' he says.",
                      "It slips and lands on your head. Marcus grins. 'Well. Now you're the king. That's a different campaign.'");
        if (!gs.inv[IT_D20]) {
            SAY("MARCUS (DM)", "Campaign's over. Here. My lucky d20. It's rolled more twenties than me. Take it.");
            item_give(IT_D20, 1);
        }
    }
    SAY("KAYLA", wins == 2 ? "That was a great session. Same time next weekend?" : "Rough rolls tonight. That's D&D. Same time next weekend?");
    SAY("AUSTIN", "For three hours nobody was watching me. Just dice and pizza and Steve's barbarian.");
    gs.dnd = (uint8_t)((gs.dnd & 3) | ((played + 1) << 2));
    if (gs.day == 5) FLAG_SET(F_DND_SAT);
    else FLAG_SET(F_DND_SUN);
    reality_add((int8_t)(3 + wins * 2));
    world_reload = 1;
}
