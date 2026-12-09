/* Every building: the shared interiors (HOUSE, BIZ, GAS, CARDS). The door you used sets gs.place_tag:
 * 0..127 = a house (one resident each, each with their own item), 128.. = a business (gen_places.h says which kind).
 *  - Houses: a resident with one thing to give, sell or trade (food, Moonlight Holler cucumber seeds, fertilizer,
 *    body armour, a pistol, ammo, explosives, scratch tickets, card packs...). Once it's given, it's gone.
 *  - Businesses: a clerk who fits the place, and one arcade cabinet (which of the three games depends on the door).
 *    Ledger Tower's lobby has the vault (explosives). The hospital sells first aid kits; the mall, snacks.
 *  - Gas stations: snacks, a crane claw machine, an arcade cabinet.
 *  - The card store: card packs, all three cabinets, and D&D at the back table on Saturdays and Sundays.
 */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "lw/gen_places.h"
#include "shared/life.h"
#include "shared/sound.h"

/* ---------------------------------------------------------------- houses */
static const uint8_t house_item[HOUSES_TOTAL] = {
    /* Lakewood */
    IT_SEEDS, IT_SNACK, IT_FERT, IT_MEAL, IT_ARMOR, IT_ENERGY, IT_SEEDS, IT_LOTTO, IT_PISTOL, IT_AMMO, IT_CARDS,
    IT_MEAL, IT_FERT, IT_D20, IT_MEDKIT, IT_SNACK, IT_LOCKPICK, IT_AMMO, IT_TOKEN, IT_SEEDS, IT_C4, IT_MEAL,
    IT_ENERGY, IT_CARDS, IT_MEDKIT,
    /* Atlanta */
    IT_MEAL, IT_AMMO, IT_ARMOR, IT_SNACK, IT_C4, IT_LOTTO, IT_PISTOL, IT_ENERGY, IT_MEAL, IT_SEEDS, IT_FERT,
    IT_CARDS, IT_AMMO, IT_TOKEN, IT_MEDKIT, IT_LOCKPICK, IT_SNACK, IT_MEAL, IT_ARMOR, IT_C4, IT_ENERGY, IT_LOTTO,
    IT_D20, IT_AMMO, IT_MEAL, IT_CARDS, IT_SNACK, IT_TOKEN, IT_MEDKIT, IT_SEEDS, IT_FERT, IT_ENERGY, IT_AMMO,
    IT_MEAL, IT_LOTTO};
static const uint8_t item_price[IT_COUNT] = {3, 6, 10, 8, 0, 60, 120, 20, 90, 4, 2, 6, 15, 20, 25, 2};
static const uint8_t item_qty[IT_COUNT] = {2, 1, 2, 1, 1, 1, 1, 12, 1, 2, 2, 1, 1, 1, 1, 3};

static const char *const res_name[12] = {"MS. DELGADO", "MR. OYELARAN", "AUNTIE PRIYA", "DWAYNE", "MRS. KIM",
                                         "OLD MAN RAY", "TASHA", "MR. NGUYEN", "COACH BELL", "GRANDMA LOU",
                                         "BIG MIKE", "JUNE"};
static const char *const res_line[12] = {
    "Baby, you look hungry. Everybody on this street looks hungry.",
    "I work nights. Don't tell anybody I was home.",
    "My son says you're the one who watches the stores. Good boy.",
    "You ain't a cop, right? You got cop shoes.",
    "Shoes off. Shoes OFF.",
    "Forty years in this house. Saw the whole neighborhood change twice.",
    "I can see the cameras from my window. I count them at night.",
    "Garden's my therapy. Don't need no therapist in a nice office.",
    "Thirty years coaching JV ball. You got the legs for it, kid.",
    "Sit, sit. You want some tea? You want some tea.",
    "I keep stuff for people. Don't ask whose.",
    "Every time I sit down somebody knocks. Every time.",
};

static uint8_t taken(uint8_t h) { return (uint8_t)(gs.taken[h >> 3] & (1 << (h & 7))); }
static void set_taken(uint8_t h) { gs.taken[h >> 3] |= (uint8_t)(1 << (h & 7)); }

static const char *const it_label[IT_COUNT] = {
    "some snacks", "a plate of home cooking", "Moonlight Holler cucumber seeds", "a bag of fertilizer",
    "a cucumber", "a set of body armour", "a pistol", "a box of ammo", "a brick of explosives", "energy drinks",
    "scratch tickets", "a card pack", "a lucky d20", "a first aid kit", "a lockpick", "arcade tokens"};

static void resident(void) {
    uint8_t h = gs.place_tag, it = house_item[h], deal = (uint8_t)(h % 3), c;
    strcpy(ui_name, res_name[h % 12]);
    if (taken(h)) {
        strcpy(ui_text, res_line[(h + 5) % 12]);
        ui_dialog();
        return;
    }
    strcpy(ui_text, res_line[h % 12]);
    ui_dialog();
    strcpy(ui_name, res_name[h % 12]);
    strcpy(ui_text, "I got ");
    strcat(ui_text, it_label[it]);
    strcat(ui_text, deal == 0 ? " I don't need. It's yours." : deal == 1 ? ". I'll let it go for cash." : ". Trade you for one of those Moonlight Holler cucumbers?");
    ui_dialog();
    if (deal == 0) {
        item_give(it, item_qty[it]);
        set_taken(h);
        return;
    }
    if (deal == 1) {
        char num[5];
        uint8_t p = item_price[it];
        strcpy(ui_name, "$");
        num[0] = (char)('0' + p / 100);
        num[1] = (char)('0' + (p / 10) % 10);
        num[2] = (char)('0' + p % 10);
        num[3] = 0;
        strcat(ui_name, p >= 100 ? num : p >= 10 ? num + 1 : num + 2);
        strcpy(ui_text, "Buy it\nNo thanks");
        c = ui_menu();
        if (c != 0) return;
        if (life.money < p) {
            SAY("", "You don't have the cash.");
            return;
        }
        life.money -= p;
        item_give(it, item_qty[it]);
        set_taken(h);
        return;
    }
    strcpy(ui_name, "TRADE");
    strcpy(ui_text, gs.inv[IT_CUKE] ? "Give a cucumber\nNo thanks" : "Pay $20 instead\nNo thanks");
    c = ui_menu();
    if (c != 0) return;
    if (gs.inv[IT_CUKE]) {
        gs.inv[IT_CUKE]--;
        SAY(res_name[h % 12], "Moonlight Holler! The good farm. Pleasure doing business.");
    } else {
        if (life.money < 20) {
            SAY("", "You don't have $20. Grow some cucumbers: Mom's planter, Moonlight Holler seeds.");
            return;
        }
        life.money -= 20;
    }
    item_give(it, item_qty[it]);
    set_taken(h);
}

/* ---------------------------------------------------------------- businesses */
static uint8_t kind(void) {
    uint8_t b = (uint8_t)(gs.place_tag - 128);
    return gs.place_tag >= 128 && b < BIZ_COUNT ? biz_kind[b] : BK_OFFICE;
}

static const char *const clerk_name[9] = {"RECEPTION", "MALL COP", "NURSE", "LEDGER DESK", "ANNEX VOLUNTEER",
                                          "GATE AGENT", "CASHIER", "CARD GUY", "CONCIERGE"};
static const char *const clerk_line[9] = {
    "Can I help you? Nobody can help you. But I'm required to ask.",
    "Towne Center's been 'under renovation' since 2019. The arcade cabinet still works.",
    "First aid kits are $20. Health insurance is a myth, sweetie.",
    "The vault is behind me. Nobody has ever opened it without an appointment.",
    "Saffron tea? The League runs a food drive on Thursdays. You're welcome any day, bhai.",
    "Delayed. Everything's delayed. There's a cabinet by gate T4 if you're bored.",
    "Gas is gas. Snacks are snacks. The claw machine is rigged. Allegedly.",
    "Packs are $6. D&D is Saturday and Sunday at the back table. The cabinets are always on.",
    "Forty floors of people who think they run the world. Take the cabinet by the elevator."};

static void clerk(void) {
    uint8_t k = kind(), c;
    strcpy(ui_name, clerk_name[k]);
    strcpy(ui_text, clerk_line[k]);
    ui_dialog();
    if (k == BK_HOSPITAL || k == BK_GAS || k == BK_MALL || k == BK_CARDS) {
        uint8_t it = k == BK_HOSPITAL ? IT_MEDKIT : k == BK_CARDS ? IT_CARDS : k == BK_GAS ? IT_SNACK : IT_ENERGY;
        uint8_t p = item_price[it];
        strcpy(ui_name, clerk_name[k]);
        strcpy(ui_text, it == IT_MEDKIT ? "First aid kit $20\nNothing" : it == IT_CARDS ? "Card pack $6\nNothing"
                        : it == IT_SNACK ? "Snacks $3\nNothing" : "Energy drink $4\nNothing");
        c = ui_menu();
        if (c != 0) return;
        if (life.money < p) {
            SAY("", "Not enough cash.");
            return;
        }
        life.money -= p;
        item_give(it, 1);
    }
}

void places_spawn(uint8_t map) BANKED {
    if (map == MAP_HOUSE) actor_add(A_STORY, MPOS(SPOT_HOUSE_RESIDENT_X, SPOT_HOUSE_RESIDENT_Y),
                                    (uint8_t)((gs.place_tag & 1) ? SPAL_PED_A : SPAL_PED_B), T_RESIDENT);
    if (map == MAP_BIZ) actor_add(A_STORY, MPOS(SPOT_BIZ_CLERK_X, SPOT_BIZ_CLERK_Y), SPAL_PED_A, T_CLERK);
    if (map == MAP_GAS) actor_add(A_STORY, MPOS(SPOT_GAS_CLERK_X, SPOT_GAS_CLERK_Y), SPAL_PED_B, T_CLERK);
    if (map == MAP_CARDS) {
        actor_add(A_STORY, MPOS(SPOT_CARDS_CLERK_X, SPOT_CARDS_CLERK_Y), SPAL_PED_A, T_CLERK);
        if (gs.day >= 5) {
            /* the weekend group around the back table */
            actor_add(A_STORY, MPOS(5, 3), SPAL_PED_B, T_DM);
            actor_add(A_STORY, MPOS(4, 4), SPAL_PED_A, T_PLAYER);
            actor_add(A_STORY, MPOS(7, 4), SPAL_STEVE, T_PLAYER);
        }
    }
}

void places_talk(uint8_t who) BANKED {
    if (who == T_RESIDENT) resident();
    else if (who == T_CLERK) clerk();
    else if (who == T_DM) dnd_session();
    else SAY("PLAYER", "Sit down, we need a fourth. Talk to Marcus, he's the DM.");
}

/* ---------------------------------------------------------------- arcade cabinets, the claw, the vault */
static uint8_t pay(void) {
    if (item_take(IT_TOKEN)) return 1;
    if (life.money < 1) {
        SAY("", "A dollar a game. You don't have a dollar.");
        return 0;
    }
    life.money--;
    return 1;
}

static void play_arcade(uint8_t game) {
    static const char *const title[3] = {"SPACE FORCE III", "PILLMAN", "VIPER BROS"};
    uint16_t sc;
    strcpy(ui_name, title[game]);
    strcpy(ui_text, "Play ($1/token)\nWalk away");
    if (ui_menu() != 0) return;
    if (!pay()) return;
    sc = game == 0 ? arcade_space() : game == 1 ? arcade_pill() : arcade_viper();
    if (sc > gs.hi[game]) gs.hi[game] = sc;
    world_reload = 1;
}

uint8_t places_use(uint8_t mx, uint8_t my, uint8_t meta) BANKED {
    (void)my;
    if (meta == MT_ARCADE) {
        uint8_t g = map_id == MAP_CARDS ? (uint8_t)(mx == 1 ? 0 : mx == 3 ? 1 : 2) : (uint8_t)(gs.place_tag % 3);
        play_arcade(g);
        return 1;
    }
    if (meta == MT_CLAW) {
        claw_run();
        return 1;
    }
    if (meta == MT_DESK && map_id == MAP_BIZ && kind() == BK_LEDGER) {
        if (FLAG(F_VAULT)) {
            SAY("", "The vault door hangs open, black at the edges. Empty now.");
        } else if (gs.inv[IT_C4]) {
            strcpy(ui_name, "THE VAULT");
            strcpy(ui_text, "Blow it\nLeave it");
            if (ui_menu() == 0) {
                item_take(IT_C4);
                FLAG_SET(F_VAULT);
                life_add(250);
                gta_crime(4);
                reality_add(-5);
                SAY("", "BOOM. Alarms, dust, a drift of bearer bonds and $250 in cash. The Ledger will remember your face.");
                rep_add(FAC_LEDGER, -25);
            }
        } else {
            SAY("", "A steel vault door with no handle. It would take something explosive.");
        }
        return 1;
    }
    if (meta == MT_DESK && map_id == MAP_BIZ) {
        SAY("", "A desk covered in forms nobody will ever read.");
        return 1;
    }
    if (meta == MT_PLANT && map_id == MAP_HOME) {
        items_garden();
        return 1;
    }
    if (meta == MT_GAS_PUMP) {
        SAY("", gta_driving ? "You fill up. The pump clicks off at exactly the wrong number." : "Gas pump. You'd need a car. B gets you into one.");
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- the crane claw (gas stations) */
void claw_run(void) BANKED {
    static const char *const prize[6] = {"CHIPS", "SODA", "CANDY", "TOKEN", "TICKET", "PLUSH"};
    static const uint8_t prize_it[6] = {IT_SNACK, IT_ENERGY, IT_SNACK, IT_TOKEN, IT_LOTTO, IT_SNACK};
    uint8_t x = 0, dir = 1, t = 0, last = 0xFF, k, i, slot, win;
    if (life.money < 2) {
        SAY("CLAW", "$2 a try. You don't have $2.");
        return;
    }
    life.money -= 2;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0, 0);
    far_load_ui();
    ui_bg_clear(0x0F);
    strcpy(ui_text, "CRANE CLAW  $2");
    ui_bg_text(255, 1, 0x0F);
    strcpy(ui_text, "A: DROP THE CLAW");
    ui_bg_text(255, 16, 0x0F);
    for (i = 0; i < 6; i++) {
        strcpy(ui_text, prize[i]);
        ui_bg_text((uint8_t)(1 + i * 3), (uint8_t)(12 + (i & 1)), 0x0F);
    }
    DISPLAY_ON;
    for (;;) {
        wait_vbl_done();
        if (++t >= 3) {
            t = 0;
            strcpy(ui_text, "                  ");
            ui_bg_text(1, 4, 0x0F);
            x = (uint8_t)(x + (dir ? 1 : -1));
            if (x >= 17) dir = 0;
            if (x == 0) dir = 1;
            strcpy(ui_text, "Y");
            ui_bg_text((uint8_t)(1 + x), 4, 0x0F);
        }
        k = joypad();
        if ((k & ~last) & J_A) break;
        last = k;
    }
    /* the claw drops */
    for (i = 5; i < 12; i++) {
        strcpy(ui_text, ":");
        ui_bg_text((uint8_t)(1 + x), i, 0x0F);
        for (t = 0; t < 6; t++) wait_vbl_done();
    }
    slot = (uint8_t)(x / 3);
    win = (uint8_t)((x % 3) != 2 && ((sys_time ^ gs.play_sec) & 3) != 0);   /* a good grab still slips 1 in 4 */
    strcpy(ui_text, win ? "GOT IT!" : "IT SLIPPED.");
    ui_bg_text(255, 8, 0x0F);
    for (t = 0; t < 90; t++) wait_vbl_done();
    DISPLAY_OFF;
    st_backdrop();
    if (win) {
        gs.claw_wins++;
        item_give(prize_it[slot], 1);
        SAY("CLAW", slot == 5 ? "A plush moon with a little face. Moonlight Holler merch. You keep it. (And a snack falls out with it.)" : "The claw holds. Your prize drops into the chute.");
    } else {
        SAY("CLAW", "The claw opens a quarter-inch too early. Of course it does.");
    }
    world_reload = 1;
}
