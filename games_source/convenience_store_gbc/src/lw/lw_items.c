/* Items: what Austin carries (gs.inv[]), the Items page of the pause menu, and what each item does.
 *
 *   Snack / Home cooking / MH cucumber   food
 *   Energy drink                          energy
 *   MH cucumber seeds + fertilizer        plant them in Mom's backyard planter (the plant in her house); fertilizer
 *                                         doubles the harvest and halves the wait; cucumbers eat or sell ($15 each to
 *                                         Mr. Sharma or at the Quick Mart register)
 *   Body armour                           wear it: shrugs off 3 cop tackles before it breaks (no BUSTED)
 *   Pistol + ammo                         draw it, then hold B and press A to fire down the line you face
 *   Explosives                            crack the vault in Ledger Tower, or blow a hole in a crowd of cops
 *   Scratch ticket, card pack, lucky d20, first aid kit, lockpick, arcade token: see item_use()
 */
#pragma bank 255
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "shared/life.h"
#include "shared/sound.h"

static const char *const item_name[IT_COUNT] = {
    "Snack", "Home cooking", "MH Cuke Seeds", "Fertilizer", "MH Cucumber", "Body Armour", "Pistol", "Ammo",
    "Explosives", "Energy Drink", "Scratch Ticket", "Card Pack", "Lucky d20", "First Aid Kit", "Lockpick",
    "Arcade Token"};

static const char *const item_about[IT_COUNT] = {
    "Chips and a soda. Food +4.",
    "A foil plate of somebody's auntie's cooking. Fills you all the way up.",
    "Moonlight Holler cucumber seeds. Plant them in Mom's backyard planter.",
    "A bag of fertilizer. Use it on a planted garden: double harvest, half the wait.",
    "A Moonlight Holler cucumber. Crisp. Eat it, or sell it to Sharma for $15.",
    "A plate carrier. Wear it and it takes 3 cop tackles before it breaks.",
    "A pistol. Draw it, then hold B and press A to fire. Every shot draws attention.",
    "A box of 12 rounds.",
    "Explosives. Crack the Ledger Tower vault, or clear a street full of cops.",
    "Neon in a can. Energy +6.",
    "Scratch it. Could be nothing. Could be fifty bucks.",
    "A sealed pack of trading cards. Open it, or trade it at the card store.",
    "A lucky d20. +2 on every roll at the D&D table.",
    "Bandages and a cold pack. Reality +8, energy +4.",
    "A lockpick. Cars you open with it don't count as stolen.",
    "One free game on any arcade machine.",
};

void item_give(uint8_t it, uint8_t n) BANKED {
    uint16_t v = (uint16_t)gs.inv[it] + n;
    gs.inv[it] = v > 99 ? 99 : (uint8_t)v;
    strcpy(ui_text, "+");
    strcat(ui_text, item_name[it]);
    ui_hud_msg();
}

uint8_t item_take(uint8_t it) BANKED {
    if (!gs.inv[it]) return 0;
    gs.inv[it]--;
    return 1;
}

static void eat(uint8_t food, uint8_t energy) {
    life.hunger = (uint8_t)(life.hunger + food > LIFE_MAX ? LIFE_MAX : life.hunger + food);
    life.energy = (uint8_t)(life.energy + energy > LIFE_MAX ? LIFE_MAX : life.energy + energy);
}

static uint8_t rng(void) {
    static uint16_t s = 0x7A31;
    s ^= (uint16_t)(sys_time + gs.play_sec);
    s = (uint16_t)(s * 25173u + 13849u);
    return (uint8_t)(s >> 8);
}

/* using an item from the Items page */
static void item_use(uint8_t it) {
    strcpy(ui_name, item_name[it]);
    switch (it) {
    case IT_SNACK: item_take(it); eat(4, 0); SAY("", "Crunch. Better."); break;
    case IT_MEAL: item_take(it); eat(LIFE_MAX, 2); SAY("", "You eat the whole plate standing up. Somebody's auntie can cook."); break;
    case IT_CUKE: item_take(it); eat(5, 1); SAY("", "Moonlight Holler. Best produce in Pierce County. It's not even close."); break;
    case IT_ENERGY: item_take(it); eat(0, 6); SAY("", "Your heart does a little drum solo. Energy up."); break;
    case IT_ARMOR:
        if (gs.armor) { SAY("", "You're already wearing it."); break; }
        item_take(it);
        gs.armor = 3;
        SAY("", "You strap it on under your hoodie. Three tackles' worth of second chances.");
        break;
    case IT_PISTOL:
        gs.gun_on ^= 1;
        SAY("", gs.gun_on ? "Pistol out. Hold B and press A to fire. People will see it." : "You put it away.");
        break;
    case IT_LOTTO: {
        uint8_t r = rng();
        item_take(it);
        if (r < 150) SAY("", "Nothing. A tiny cartoon pig laughs at you.");
        else if (r < 230) { life_add(5); SAY("", "Five dollars. The pig is still laughing, but less."); }
        else { life_add(50); SAY("", "FIFTY DOLLARS. You hold it up to the light like it's a ticket out."); }
        break;
    }
    case IT_CARDS: {
        uint8_t r = rng();
        item_take(it);
        if (r > 220) { life_add(40); SAY("", "A shiny holo dragon. The card store guy will pay $40 for it. He did."); }
        else { life_add(3); SAY("", "Commons, a rare, and a code card. You sell the rare for $3."); }
        break;
    }
    case IT_MEDKIT: item_take(it); reality_add(8); eat(0, 4); SAY("", "You sit on a curb and patch yourself up. Breathe. In. Out."); break;
    case IT_SEEDS:
    case IT_FERT: SAY("", "Use it on Mom's planter: the big plant in the corner of her living room."); break;
    case IT_C4:
        if (OUTDOOR(map_id) && gs.watched >= 2) {
            uint8_t k, n = 0;
            item_take(it);
            for (k = 0; k < ACTORS; k++)
                if (actors[k].kind == A_COP) { actors[k].kind = A_NONE; n++; }
            gta_crime(2);
            SAY("", n ? "BOOM. The cops chasing you scatter. Every camera in the city turns toward the smoke." : "BOOM. A trash can goes into orbit. Now everyone's looking.");
        } else {
            SAY("", "Save it for something big: the vault in Ledger Tower, or a street full of cops on your tail.");
        }
        break;
    default:
        strcpy(ui_text, item_about[it]);
        ui_dialog();
        break;
    }
}

/* Pause > Items: a list of what you carry (7 per page) */
void items_menu(void) BANKED {
    uint8_t ids[IT_COUNT], n, i, page = 0, c;
    for (;;) {
        n = 0;
        for (i = 0; i < IT_COUNT; i++)
            if (gs.inv[i] || (i == IT_PISTOL && gs.gun_on)) ids[n++] = i;
        if (!n) {
            SAY("ITEMS", gs.armor ? "Empty pockets. Just the armour you're wearing." : "Empty pockets. Ask around: people in the houses have things to give or sell.");
            return;
        }
        if (page * 6 >= n) page = 0;
        strcpy(ui_name, "ITEMS");
        ui_text[0] = 0;
        for (i = (uint8_t)(page * 6); i < n && i < page * 6 + 6; i++) {
            char num[4];
            strcat(ui_text, item_name[ids[i]]);
            strcat(ui_text, " x");
            num[0] = (char)('0' + gs.inv[ids[i]] / 10);
            num[1] = (char)('0' + gs.inv[ids[i]] % 10);
            num[2] = 0;
            strcat(ui_text, gs.inv[ids[i]] >= 10 ? num : num + 1);
            strcat(ui_text, "\n");
        }
        strcat(ui_text, n > 6 ? "More..." : "Close");
        c = ui_menu();
        if (c == 255) return;
        if (i - page * 6 == c) {
            if (n > 6) { page++; continue; }
            return;
        }
        c = ids[page * 6 + c];
        strcpy(ui_name, item_name[c]);
        strcpy(ui_text, item_about[c]);
        ui_dialog();
        strcpy(ui_name, item_name[c]);
        strcpy(ui_text, "Use it\nKeep it");
        if (ui_menu() == 0) item_use(c);
    }
}

/* the pistol: hitscan down the line Austin is facing; returns 1 if a shot was fired */
uint8_t items_shoot(void) BANKED {
    uint8_t i;
    lw_actor_t *best = 0;
    uint16_t bd = 90;
    if (!gs.inv[IT_AMMO]) {
        MSG("CLICK. NO AMMO");
        gs.gun_on = gs.inv[IT_PISTOL] ? gs.gun_on : 0;
        return 1;
    }
    gs.inv[IT_AMMO]--;
    for (i = 0; i < ACTORS; i++) {
        lw_actor_t *a = &actors[i];
        int16_t dx = (int16_t)(a->x - hero_x), dy = (int16_t)(a->y - hero_y);
        uint16_t along;
        if (a->kind != A_PED && a->kind != A_COP) continue;
        if (hero_dir == DIR_LEFT || hero_dir == DIR_RIGHT) {
            if (dy < -10 || dy > 10 || (hero_dir == DIR_LEFT ? dx > 0 : dx < 0)) continue;
            along = (uint16_t)(dx < 0 ? -dx : dx);
        } else {
            if (dx < -10 || dx > 10 || (hero_dir == DIR_UP ? dy > 0 : dy < 0)) continue;
            along = (uint16_t)(dy < 0 ? -dy : dy);
        }
        if (along < bd) {
            bd = along;
            best = a;
        }
    }
    sound_effect();
    if (best) {
        uint8_t cop = (uint8_t)(best->kind == A_COP);
        best->kind = A_NONE;
        gta_crime(cop ? 3 : 2);
        reality_add(-2);
        MSG(cop ? "BANG. OFFICER DOWN" : "BANG");
    } else {
        gta_crime(1);
        MSG("BANG");
    }
    return 1;
}

/* Mom's backyard planter */
void items_garden(void) BANKED {
    if (gs.garden == 2) {
        uint8_t n = (uint8_t)(gs.garden_fert ? 6 : 3);
        gs.garden = 0;
        gs.garden_fert = 0;
        gs.inv[IT_CUKE] = (uint8_t)(gs.inv[IT_CUKE] + n > 99 ? 99 : gs.inv[IT_CUKE] + n);
        SAY("MOM", n == 6 ? "Look at these! Six cucumbers! The fertilizer worked. Moonlight Holler seeds, of course." : "Three nice cucumbers. Moonlight Holler seeds never fail.");
        MSG("+MH CUCUMBERS");
        return;
    }
    if (gs.garden == 1) {
        if (!gs.garden_fert && item_take(IT_FERT)) {
            gs.garden_fert = 1;
            gs.garden_min = (uint8_t)(gs.garden_min / 2);
            SAY("", "You work the fertilizer into the soil. The sprouts look greener already.");
            return;
        }
        SAY("MOM", "Cucumbers take time, beta. Come back later. Talk to people, eat something.");
        return;
    }
    if (item_take(IT_SEEDS)) {
        gs.garden = 1;
        gs.garden_min = 6;      /* minutes of play */
        gs.garden_fert = 0;
        if (item_take(IT_FERT)) {
            gs.garden_fert = 1;
            gs.garden_min = 3;
        }
        SAY("", gs.garden_fert ? "You plant the Moonlight Holler seeds and mix in fertilizer. Mom approves." : "You plant the Moonlight Holler seeds in Mom's planter. Now you wait.");
        return;
    }
    SAY("MOM", "That planter is for your cucumbers, if you ever bring me seeds. Moonlight Holler ones. The good farm.");
}

/* once a minute of play */
void items_minute(void) BANKED {
    if (gs.garden == 1 && gs.garden_min && --gs.garden_min == 0) {
        gs.garden = 2;
        strcpy(ui_text, "GARDEN READY");
        ui_hud_msg();
    }
    if (++gs.day_min >= 6) {        /* an in-game day is 6 minutes of play */
        gs.day_min = 0;
        gs.day = (uint8_t)(gs.day == 6 ? 0 : gs.day + 1);
        if (gs.day == 0) {
            FLAG_CLR(F_DND_SAT);
            FLAG_CLR(F_DND_SUN);
        }
        strcpy(ui_text, gs.day == 5 ? "SATURDAY: D&D" : gs.day == 6 ? "SUNDAY: D&D" : gs.day == 0 ? "MONDAY" : "NEW DAY");
        ui_hud_msg();
    }
}

/* selling cucumbers: Sharma or the Quick Mart register */
uint8_t items_sell_cukes(void) BANKED {
    uint8_t n = gs.inv[IT_CUKE];
    if (!n) return 0;
    gs.inv[IT_CUKE] = 0;
    life_add((uint8_t)(n * 15 > 255 ? 255 : n * 15));
    SAY("", "Moonlight Holler cucumbers, homegrown. They sell before you finish stacking them.");
    return 1;
}
