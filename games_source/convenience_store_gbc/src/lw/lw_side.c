/* Hidden side stories for the last chapters (Chapter 10 on).
 *
 * THE BASQUIAT (hidden quest). Mr. Sharma mentions a widow on the north side, Mrs. Okafor, selling her late
 * husband's things; one is a painting he swore was a Basquiat (no papers, just a story). The last house on the row
 * north of Steilacoom opens. The Island Club has already offered her money. Her husband's wish: burn it before it
 * becomes a rich man's stock. Austin can buy it ($400, or with Ledger money) or burn it. The storyline splits:
 *   bought  -> the Island Club invitation, Ledger rep, and the [PLACEHOLDER] throne opens in Chapter 13;
 *   burned  -> Reality, Tinychat rep, and Tear Down the Set opens; the Ledger remembers.
 * The painting shown is an original abstract canvas made for this game, not a reproduction of a real work.
 *
 * ANJALI RAO (fictional): a public-health PhD candidate at UW Tacoma who volunteers at the mandir, running a free
 * clinic day for the uncles who won't see doctors. Three meetings (temple, Moonlight Holler stand, dinner at Mom's
 * with her parents) open the Family ending. If Austin ran Dani over she has read about the court case, and the first
 * meeting goes cold (women are less friendly on probation-era Austin, as set in Chapter 6).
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

void side_spawn(uint8_t map) BANKED {
    if (gs.chapter < 10 || FLAG(F_ENDED)) return;
    if (map == MAP_ESTATE && !FLAG(F_BASQ_DONE)) actor_add(A_STORY, MPOS(SPOT_ESTATE_OKAFOR_X, SPOT_ESTATE_OKAFOR_Y), SPAL_PED_B, T_OKAFOR);
    if (map == MAP_TEMPLE && !FLAG(F_ANJ1)) actor_add(A_STORY, MPOS(6, 4), SPAL_PED_B, T_ANJALI);
    if (map == MAP_LAKEWOOD && FLAG(F_ANJ1) && !FLAG(F_ANJ2)) actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_MH_STAND_X - 1, SPOT_LAKEWOOD_MH_STAND_Y + 1), SPAL_PED_B, T_ANJALI);
    if (map == MAP_HOME && FLAG(F_ANJ2) && !FLAG(F_ANJ3)) actor_add(A_STORY, MPOS(3, 4), SPAL_PED_B, T_ANJALI);
}

/* ---------------------------------------------------------------- the Basquiat */
void side_sharma_hint(void) BANKED {
    SAY("MR. SHARMA", "You know Mrs. Okafor? North side, last house past the police station. Selling her late husband's things.");
    SAY("MR. SHARMA", "Emeka used to say one painting was a real Basquiat. Nobody believes her. A man in a gray suit was asking about it in my shop. I didn't like him.");
    FLAG_SET(F_BASQ_HINT);
    MSG("OKAFOR ESTATE SALE");
}

uint8_t side_estate_door(void) BANKED {
    if (gs.chapter >= 10 && FLAG(F_BASQ_HINT)) return 0;
    SAY("", "A quiet house. Curtains drawn. Nobody answers.");
    return 0xFE;
}

/* the close-up: the canvas picture with a caption on the dark bottom rows */
void side_show_canvas(void) BANKED {
    uint8_t k, last;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0, 0);
    far_load_ui();
    far_picture_load(1);
    strcpy(ui_text, FLAG(F_BASQ_BOUGHT) ? "UNTITLED. MINE NOW." : "UNTITLED. NO PAPERS.");
    ui_bg_text(255, 17, 0x08 | 7);
    DISPLAY_ON;
    last = joypad();
    for (k = 0; k < 250; k++) {
        wait_vbl_done();
        if (k > 20 && (joypad() & ~last & (J_A | J_B))) break;
        last = joypad();
    }
    DISPLAY_OFF;
    st_backdrop();
}

static void basquiat(void) {
    uint8_t c;
    SAY("MRS. OKAFOR", "You're Sharma's friend? Come in, mind the boxes. My husband Emeka taught art at the community college for thirty years.");
    SAY("MRS. OKAFOR", "In 1982 he spent one night in New York with a young painter who gave him this. He swore on his mother it was a Basquiat. No papers. Just a story.");
    side_show_canvas();
    SAY("MRS. OKAFOR", "A man in a gray suit offered me forty thousand on the spot. Said his club 'collects stories.' He had a little island on his tie pin.");
    SAY("MRS. OKAFOR", "Emeka hated what paintings turn into. Stocks. He told me: if it ever ends up in a rich man's vault, burn it first.");
    SAY("MRS. OKAFOR", "I'll sell it to you for what I owe on the house. Four hundred dollars. Or you do what he asked. Your choice. I'm tired of choosing.");
    c = st_choose("THE PAINTING", "Buy it $400\nBurn it\nNot yet");
    if (c == 0) {
        if (life.money < 400) {
            SAY("AUSTIN", "...I don't have four hundred.");
            c = st_choose("PRICE'S NUMBER", "Call Price\nNot yet");
            if (c != 0) return;
            SAY("HARLAN PRICE", "(phone) Consider it done. Our gift. The Ledger always pays for a good story, Austin.");
            FLAG_SET(F_BASQ_LEDGER);
            rep_add(FAC_LEDGER, 10);
        } else {
            life.money -= 400;
        }
        strcpy(ui_text, "THE CANVAS GOES|HOME WITH ME.||BY MORNING THE|ISLAND CLUB KNOWS.");
        text_card(1);
        st_backdrop();
        SAY("HARLAN PRICE", "(text) A man who owns a Basquiat has a seat at the Island Club. We'll send a car when it's time.");
        SAY("AUSTIN", "It's the first thing I ever owned that people envy. I can feel them wanting it. I like it. That's the problem.");
        FLAG_SET(F_BASQ_BOUGHT);
        FLAG_SET(F_ISLAND_INVITE);
        rep_add(FAC_LEDGER, 10);
        reality_add(-3);
    } else if (c == 1) {
        strcpy(ui_text, "THE LOT BEHIND|THE HOUSE.||LIGHTER FLUID.|ONE MATCH.");
        text_card(1);
        strcpy(ui_text, "THIRTY YEARS OF|A STORY GO UP|IN TEN MINUTES.");
        text_card(1);
        st_backdrop();
        SAY("MRS. OKAFOR", "He'd have laughed so hard. Thank you. Now get out before I cry on you.");
        SAY("AUSTIN", "Nobody gets to own that. Not them. Not me.");
        FLAG_SET(F_BASQ_BURNED);
        rep_add(FAC_TINYCHAT, 5);
        rep_add(FAC_LEDGER, -10);
        reality_add(10);
    } else {
        SAY("MRS. OKAFOR", "It's not going anywhere. Neither am I. Yet.");
        return;
    }
    FLAG_SET(F_BASQ_DONE);
    world_reload = 1;
}

void side_okafor(void) BANKED { basquiat(); }

void side_canvas(void) BANKED {
    if (FLAG(F_BASQ_BURNED)) {
        SAY("", "A pale rectangle on the wallpaper where it hung for forty years.");
        return;
    }
    side_show_canvas();
    world_reload = 1;
}

/* ---------------------------------------------------------------- Anjali */
static void anj_temple(void) {
    uint8_t c;
    if (FLAG(F_DANI_HIT) && !FLAG(F_ANJ_COLD)) {
        SAY("ANJALI", "You're Austin? From the network? ...I read about the court case. The woman in the parking lot.");
        SAY("ANJALI", "I'm sorry, I can't do this today. Maybe come back and help with the clinic sometime. Maybe.");
        FLAG_SET(F_ANJ_COLD);
        return;
    }
    SAY("ANJALI", "Hi! You must be Austin. Pandit Ji says you're the reason nobody's robbed the strip in months.");
    SAY("ANJALI", "Anjali. I'm finishing a PhD in public health at UW Tacoma. Saturdays I run a free clinic here for the uncles who won't see a doctor.");
    SAY("ANJALI", "Half of them have blood pressure like a pressure cooker and they'd rather die than miss a day at the register.");
    c = st_choose("AUSTIN", "Help with clinic\nAsk her research\nLeave");
    if (c == 2) return;
    if (c == 0) {
        SAY("AUSTIN", "I can get every store owner in the network here. They'll come if I ask.");
        SAY("ANJALI", "You'd do that? Okay. Saturday, nine a.m. Bring Sharma. He's the worst one.");
        rep_add(FAC_HDL, 5);
    } else {
        SAY("ANJALI", "Stress in small-business owners. Cameras, robberies, rent. Turns out being watched all day does things to your heart. Literally.");
        SAY("AUSTIN", "...I know a little about that.");
    }
    SAY("ANJALI", "I buy my okra at the Moonlight Holler stand in the park on Sundays. If you want to keep talking, that's where I'll be.");
    FLAG_SET(F_ANJ1);
    MSG("ANJALI: THE PARK");
    world_reload = 1;
}

static void anj_park(void) {
    uint8_t c;
    SAY("ANJALI", "Best produce in Pierce County. Don't argue. Moonlight Holler okra doesn't even get slimy.");
    SAY("ANJALI", "So. Pandit Ji says you went through something last year. You don't have to tell me.");
    c = st_choose("AUSTIN", "Tell her the truth\nKeep it light");
    if (c == 0) {
        SAY("AUSTIN", "I thought my whole life was a TV show. Sometimes I still do. I thought my therapist was directing it. Some days I'm still not sure she isn't.");
        SAY("ANJALI", "...Thank you for telling me that. Really. My uncle in Pune went through something like it. You'd like him. He's ridiculous.");
        FLAG_SET(F_ANJ_TRUTH);
        reality_add(3);
    } else {
        SAY("AUSTIN", "Long year. Lot of flights. Lot of weird people.");
        SAY("ANJALI", "Okay. When you're ready, I'm a good listener. It's literally my training.");
    }
    SAY("ANJALI", "My parents want to meet the famous Austin. Your mom already called my mom. Apparently it's dinner. At your mom's. I'm so sorry.");
    FLAG_SET(F_ANJ2);
    MSG("DINNER AT MOM'S");
    world_reload = 1;
}

static void anj_dinner(void) {
    uint8_t c;
    strcpy(ui_text, "DINNER AT MOM'S.||TWO FAMILIES.|TOO MUCH FOOD.|NOBODY FILMING.");
    text_card(0);
    st_backdrop();
    SAY("MOM", "Anjali beta, take more. The apples are Moonlight Holler. From the good farm.");
    SAY("MR. RAO", "So, Austin. Anjali says you went through a hard time. My brother had the same thing. He married, three kids, takes his medicine. Do you take yours?");
    c = st_choose("AUSTIN", "I'll start\nI don't need it\nIt's complicated");
    if (c == 0) {
        SAY("AUSTIN", "...Not yet. But I'll start. I'll find a doctor who doesn't have a studio behind the wall.");
        SAY("MR. RAO", "Good answer. Anjali, he can stay.");
        reality_add(6);
    } else if (c == 1) {
        SAY("MR. RAO", "Hm. My brother said that too. For two years.");
        reality_add(-2);
    } else {
        SAY("MR. RAO", "Everything is complicated. Medicine is simple. Think about it.");
    }
    SAY("ANJALI", FLAG(F_ANJ_TRUTH) ? "(on the porch) You were honest with my dad. Nobody's honest with my dad. I like you, Austin. A lot."
                                    : "(on the porch) You're still holding something back. That's okay. I'm patient. Not forever. But patient.");
    FLAG_SET(F_ANJ3);
    MSG("ANJALI");
    world_reload = 1;
}

void side_anjali(void) BANKED {
    if (!FLAG(F_ANJ1)) anj_temple();
    else if (!FLAG(F_ANJ2)) anj_park();
    else if (!FLAG(F_ANJ3)) anj_dinner();
    else SAY("ANJALI", "Clinic's Saturday. Bring Sharma. Drag him if you have to.");
}
