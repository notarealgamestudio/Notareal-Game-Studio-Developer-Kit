/* Chapter 13, "The [PLACEHOLDER]" (panel 13) and the endings.
 *
 * The Set: a soundstage with both towns in miniature, lights, rigging and a throne. Dr. Vane and Dr. Marrow hold the
 * last Session there, on jouissance: "Their goal is to make you the [PLACEHOLDER]." Every road out is a kind of
 * jouissance, and the player picks one. The menu only offers the roads the playthrough has earned:
 *
 *   Take the throne    THE [PLACEHOLDER]: figurehead of the Island Club / Ledger "cabal". Needs the Basquiat bought,
 *                      Price's wallet credit, or Ledger rep 30+. "I don't want to be the king. I want to be the
 *                      whole game." Powerful, empty, the clearest warning in the game.
 *   Pass the bar       SYSTEM REINFORCED (the law): Austin becomes a lawyer and takes the HDL into politics. Needs
 *                      HDL rep 25+ or the recruited actors.
 *   Marry Anjali       THE FAMILY: needs all three Anjali scenes. Jouissance as love: "giving what you don't have".
 *   Tear down the set  TEAR DOWN THE SET: needs the Basquiat burned or the actors exposed. Costs the store.
 *   Walk out of frame  DISAPPEARANCE: Samurai's path. Needs the Vanish bet or letting the actors be.
 *   Lie back down      ANALYSIS COMPLETE: Dr. Vane's path. Always open. Recovery or surrender, the game won't say.
 *   Text Steve         THE CHAT: the only one who wasn't on the payroll. Always open.
 *
 * The secret dark ending: with Reality under 20, before the menu the lights go out and one spotlight asks
 * GIVE UP? Choosing it shows no act at all: a white flash, then Abraxas (the old gem-amulet figure) saying "YOU WILL
 * NEVER ESCAPE SAMSARA", the Session is erased, and the game boots back to the HDL poster to start over. A short
 * real-world note (988, the US crisis line) is shown before the reboot.
 *
 * Every other ending runs the shared epilogue: the analysts end up in a shallow grave (off screen; Steve never talks
 * about it), the Tinychat room ("you good?" / "lol" / "no" / "but who is?"), the city montage, the final cards and
 * "TO BE CONTINUED...". Endings seen are kept in cartridge RAM for the Archive.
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

enum { E_THRONE, E_LAW, E_FAMILY, E_TEARDOWN, E_VANISH, E_ANALYSIS, E_CHAT, E_COUNT };

static const char *const end_item[E_COUNT] = {"Take the throne", "Pass the bar", "Marry Anjali", "Tear down set",
                                              "Walk out", "Lie back down", "Text Steve"};

static uint8_t open_road(uint8_t e) {
    switch (e) {
    case E_THRONE: return (uint8_t)(FLAG(F_BASQ_BOUGHT) || FLAG(F_BET_PRICE) || gs.rep[FAC_LEDGER] >= 30);
    case E_LAW: return (uint8_t)(gs.rep[FAC_HDL] >= 25 || FLAG(F_ACT_RECRUIT));
    case E_FAMILY: return FLAG(F_ANJ3) ? 1 : 0;
    case E_TEARDOWN: return (uint8_t)(FLAG(F_BASQ_BURNED) || FLAG(F_ACT_EXPOSED));
    case E_VANISH: return (uint8_t)(FLAG(F_BET_SAM) || FLAG(F_ACT_LEFT));
    }
    return 1;
}

void end_spawn(void) BANKED {
    lw_actor_t *a;
    if (gs.chapter < 13 || FLAG(F_ENDED)) return;
    a = actor_add(A_STORY, MPOS(SPOT_SET_DIRECTOR_X, SPOT_SET_DIRECTOR_Y), SPAL_CAR_A, T_VANE);
    if (a) a->dir = DIR_DOWN;
    a = actor_add(A_STORY, MPOS(7, 2), SPAL_COP, T_MARROW);
    if (a) a->dir = DIR_DOWN;
}

static void card(const char *t, uint8_t mood) {
    strcpy(ui_text, t);
    text_card(mood);
}

/* ---------------------------------------------------------------- the secret ending */
static void flash_white(void) {
    static const palette_color_t white[4] = {RGB(31, 31, 31), RGB(31, 31, 31), RGB(31, 31, 31), RGB(31, 31, 31)};
    uint8_t i;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    for (i = 0; i < 8; i++) set_bkg_palette(i, 1, white);
    DISPLAY_ON;
    sound_chime();
    for (i = 0; i < 90; i++) wait_vbl_done();
}

static void abraxas(void) {
    uint16_t k;
    uint8_t last;
    DISPLAY_OFF;
    move_bkg(0, 0);
    far_load_ui();
    far_picture_load(2);
    strcpy(ui_text, "YOU WILL NEVER");
    ui_bg_text(255, 16, 0x08 | 7);
    strcpy(ui_text, "ESCAPE SAMSARA.");
    ui_bg_text(255, 17, 0x08 | 7);
    DISPLAY_ON;
    last = joypad();
    for (k = 0; k < 600; k++) {
        wait_vbl_done();
        if (k > 120 && (joypad() & ~last & (J_A | J_START))) break;
        last = joypad();
    }
    DISPLAY_OFF;
}

static uint8_t give_up(void) {
    card("THE LIGHTS GO OUT.||ONE SPOTLIGHT.||IT'S ON YOU.", 1);
    st_backdrop();
    SAY("", "Nobody is talking. Not Vane, not the chat, not the voice that narrates. It's just you and the light.");
    if (st_choose("GIVE UP?", "Keep going\nGive up") != 1) {
        SAY("AUSTIN", "...No. Not like this. Not for them.");
        reality_add(10);
        return 0;
    }
    flash_white();
    abraxas();
    sv_erase(gs.slot);
    sv_mark_ending(0x80);
    card("THE WHEEL TURNS.||IT STARTS AGAIN.", 0);
    card("IF YOU EVER FEEL|LIKE GIVING UP|FOR REAL:||CALL OR TEXT 988|(US), ANY TIME.", 0);
    FLAG_SET(F_ENDED);
    world_exit_to = SECTION_REBOOT;
    world_reload = 1;
    return 1;
}

/* ---------------------------------------------------------------- the endings */
static void end_throne(void) {
    card("THE THRONE.||I SIT DOWN.", 1);
    st_backdrop();
    SAY("HARLAN PRICE", "Mr. Chairman. The Island Club has needed a face for years. Somebody with a story. Somebody the cameras love.");
    SAY("DR. VANE", "A vessel. A sink. A black hole where their money goes to disappear. Beyond good and evil, beyond identity. Do you feel it?");
    SAY("AUSTIN", "I don't want to be the king. I want to be the whole game.");
    if (FLAG(F_BASQ_BOUGHT)) SAY("", "The canvas from Mrs. Okafor's house hangs behind the throne. Emeka would have burned it.");
    card("THE ISLAND CLUB|HAS A NEW FACE.||EVERY DOLLAR IN|TWO STATES FLOWS|THROUGH ME AND|DISAPPEARS.", 1);
    card("JOUISSANCE:|THE THRONE.||IT HURTS.|I DON'T STOP.", 1);
    card("SYSTEM|REINFORCED.||THE SHOW GOT A|STRONGER LEAD.", 1);
}

static void end_law(void) {
    card("THREE YEARS OF|NIGHT CLASSES.||ONE BAR EXAM.", 0);
    st_backdrop();
    SAY("BEN", "You picked the Symbolic. The law, the names, the contracts. Except now you're the one writing them.");
    SAY("PANDIT JI", "The HDL started as men with phones watching each other's stores. Now it has a lawyer. God has a sense of humor.");
    SAY("MR. SHARMA", "Legal aid on Tuesdays, voter drives on Saturdays, and no more robberies on the strip. Not bad for a cashier.");
    SAY("AUSTIN", "Nobody gets to write that for me. So I learned how to write it myself.");
    card("THE HDL FILES|ITS FIRST LAWSUIT.||THEN A PAC.|THEN A SEAT ON|CITY COUNCIL.", 0);
    card("JOUISSANCE:|THE LAW.||THE SYSTEM HOLDS.|THIS TIME IT HOLDS|US UP.", 0);
}

static void end_family(void) {
    card("THE MANDIR.|MARIGOLDS.|TOO MANY COUSINS.", 0);
    st_backdrop();
    SAY("ANJALI", "You still check the corners of rooms for cameras.");
    SAY("AUSTIN", "Sometimes. Then I look at you instead.");
    SAY("STEVE", "Best man speech: I knew this dude when he thought the taco truck was a government asset. Look at him now.");
    SAY("", "Mom cries the whole time. Samurai eats four plates. Ben gives a toast about Nietzsche nobody understands.");
    card("TWO KIDS.||A GIRL NAMED FOR|ANJALI'S NANI.|A BOY NAMED FOR|NOBODY.", 0);
    card("JOUISSANCE:|LOVE.||GIVING WHAT|YOU DON'T HAVE.", 0);
}

static void end_teardown(void) {
    card("I CUT THE CABLES.||ONE BY ONE THE|CAMERAS GO DARK.", 1);
    st_backdrop();
    SAY("AUSTIN", "The Journal. Every photo, every receipt, every string. Posting all of it. Tear down the set.");
    SAY("DR. VANE", "You'll lose the store. Your friends. The story. You'll have nothing left to enjoy.");
    SAY("AUSTIN", "Then I'll find out who I am without an audience.");
    card("THE LIGHTS GO OUT.||BEHIND THE SET IS|A PARKING LOT.||IT'S RAINING.", 0);
    card("THE STORE CLOSES.||HALF THE REGULARS|STOP TALKING TO ME.", 0);
    card("JOUISSANCE:|DESTRUCTION.||THE OBJECT IS GONE.|SO IS THE SHOW.", 1);
}

static void end_vanish(void) {
    card("I GIVE THE KEYS|TO STEVE.||I CLOSE THE STORE.", 0);
    st_backdrop();
    SAY("SAMURAI", "The art of war is the art of disappearance, bud. Turns out it's also the art of everything else.");
    SAY("AUSTIN", "Attachment is the root of suffering.");
    SAY("SAMURAI", "Look at you, quotin' me. Go on. Don't look back. They'll edit you out of the reruns.");
    card("A QUIET ROAD.||NO CAMERAS.||NOBODY KNOWS|MY NAME.", 0);
    card("JOUISSANCE:|NOTHING.||FINALLY.", 0);
}

static void end_analysis(void) {
    card("I LIE BACK DOWN|ON THE COUCH.", 0);
    st_backdrop();
    SAY("DR. VANE", "Our work is done, Austin. You're cured. Sell the store. Get a job in an office park in DuPont. Be normal.");
    SAY("AUSTIN", "Is this recovery? Or did I just give up?");
    SAY("DR. VANE", "That's the last question I'll never answer. Your final invoice is in the mail.");
    card("ANALYSIS|COMPLETE.", 0);
    card("JOUISSANCE:|NORMAL.||RECOVERY|OR SURRENDER?", 0);
}

static void end_chat(void) {
    card("I TAKE OUT|MY PHONE.", 0);
    st_backdrop();
    SAY("AUSTIN", "Steve. Come get me. I'm on some kind of stage. I'm done here.");
    SAY("STEVE", "(text) already outside bro. been outside the whole time.");
    card("THE ONLY REAL|FRIEND I HAD FROM|THE BEGINNING.||THE ONLY ONE WHO|WASN'T ON THE|PAYROLL.", 0);
    card("JOUISSANCE:|A FRIEND.", 0);
}

/* ---------------------------------------------------------------- the shared epilogue */
static void epilogue(uint8_t e) {
    card("TWO SHOVELS.|ONE SHALLOW GRAVE|OFF HIGHWAY 410.||STEVE NEVER|TALKS ABOUT IT.", 1);
    st_backdrop();
    SAY("STEVE", e == E_ANALYSIS ? "Your doctor's invoice? Don't worry about it. Nobody's gonna be sending it."
                                 : "The doctors? Don't worry about the doctors. They're not charging anybody two hundred an hour anymore.");
    card("THE END?||OR JUST ANOTHER|EPISODE.", 0);
    tinychat_ending();
    card("THE CITY IS MAD.|SCHIZOPHRENIA IS|CONTAGIOUS.||EVERYONE IS A|CHARACTER NOW.|EVERYONE IS|WATCHING.", 1);
    card("THIS IS MY ANALYSIS.|A GRAPHIC NOVEL.|A CONFESSION.|A WEAPON.||TEAR DOWN THE SET.", 0);
    card("TO BE CONTINUED...||WHEREVER THE|CAMERAS ARE|POINTING NEXT.", 0);
}

static void finale(void) {
    uint8_t i, n = 0, c, id[E_COUNT];
    card("A SOUNDSTAGE.|BOTH TOWNS IN|MINIATURE.||LIGHTS. RIGGING.|A THRONE.", 1);
    card("SESSION FINAL||ON JOUISSANCE", 1);
    st_backdrop();
    SAY("DR. VANE", "Last Session, Austin. On the house. Their goal was always to make you the [PLACEHOLDER].");
    SAY("DR. MARROW", "A vessel. A sink. An emperor without a center. A body without organs. The ultimate Deleuzian weapon. They built the throne for you.");
    SAY("DR. VANE", "But that's only one way to enjoy. Power. The law. Love. Destruction. Disappearing. Lying back down. A friend.");
    SAY("DR. VANE", "Every road out of this room is a kind of jouissance. You don't get to choose whether you pay. Only what for.");
    if (gs.reality < 20 && give_up()) return;
    st_backdrop();
    strcpy(ui_name, "JOUISSANCE");
    ui_text[0] = 0;
    for (i = 0; i < E_COUNT; i++) {
        if (!open_road(i)) continue;
        if (n) strcat(ui_text, "\n");
        strcat(ui_text, end_item[i]);
        id[n++] = i;
    }
    do {
        c = ui_menu();
    } while (c >= n);
    c = id[c];
    switch (c) {
    case E_THRONE: end_throne(); break;
    case E_LAW: end_law(); break;
    case E_FAMILY: end_family(); break;
    case E_TEARDOWN: end_teardown(); break;
    case E_VANISH: end_vanish(); break;
    case E_ANALYSIS: end_analysis(); break;
    default: end_chat(); break;
    }
    epilogue(c);
    FLAG_SET(F_ENDED);
    FLAG_SET(F_ANALYSTS_GONE);
    sv_mark_ending((uint8_t)(1 << c));
    sv_autosave();
    world_exit_to = SECTION_TITLE;
    world_reload = 1;
}

/* Dr. Vane or the throne on the Set */
void end_talk(void) BANKED {
    if (FLAG(F_ENDED)) {
        SAY("", "An empty soundstage. Somebody already struck the lights.");
        return;
    }
    finale();
}
