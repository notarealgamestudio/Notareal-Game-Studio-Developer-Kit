/* Chapters 11 and 12, and the way into Region 3.
 *
 * Chapter 11, "Bitcoin Millionaires" (panel 11: "Everyone has Bitcoin money. Old money is dead. This is new
 * feudalism."). Harlan Price puts the Wallet on Austin's phone with one coin "on us". The coin price walks every
 * few seconds of play; Austin can buy, sell, or pump it on Tinychat (+price, +Watched, -Reality). Net worth of
 * $1000 makes him a "Bitcoin millionaire" (F_RICH). Session Four with Dr. Vane and Dr. Marrow is about money as
 * jouissance: "enjoyment with the body taken out". It unlocks Rewrite (spend big cash to change a scene; every use
 * raises Watched and drops Reality) and ends the chapter.
 *
 * Chapter 12, "Flows of Capital" (panel 12: "The battlefield isn't land. It's the flow of money."). The Wallet's
 * Market: four faction-linked stocks, COOP (the HDL corner-store co-op, Moonlight Holler on every shelf), HIER
 * (Teo's garages), LEDGR (the Ledger Alliance), TINY (Tinychat's coin). Three market days: pump one, dump one.
 * Backed factions gain rep, dumped ones lose it, and the winner holds the districts. Then the bets from Chapter 8
 * come due. Then the van: "A white van. A hood. A long drive south." The JBLM gate opens on the blacksite, with The
 * Set in its hangar, and Chapter 13 begins.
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

static uint16_t seed = 0x2B17;
static uint8_t rnd(void) {
    seed = (uint16_t)(seed * 25173u + 13849u);
    return (uint8_t)(seed >> 8);
}

static void num(char *out, uint16_t v) {
    char tmp[6];
    uint8_t n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 5);
    while (n) *out++ = tmp[--n];
    *out = 0;
}
static void addnum(uint16_t v) { num(ui_text + strlen(ui_text), v); }

/* cash tops out at $999 (the v1 store's limit); anything more stays as coins */
static void sell_coins(void) {
    uint32_t v = (uint32_t)gs.coins * gs.coin_price;
    uint16_t room = (uint16_t)(999 - life.money);
    uint16_t sold;
    if (v <= room) {
        life.money += (uint16_t)v;
        gs.coins = 0;
        return;
    }
    sold = (uint16_t)(room / gs.coin_price);
    life.money += (uint16_t)(sold * gs.coin_price);
    gs.coins -= sold;
}

static uint16_t worth(void) {
    uint32_t w = (uint32_t)gs.coins * gs.coin_price + life.money;
    return w > 60000u ? 60000u : (uint16_t)w;
}

void ch11_unlock(void) BANKED {
    FLAG_SET(F_WALLET);
    gs.coins = 1;
    gs.coin_price = 40;
    gs.mkt[0] = 30; gs.mkt[1] = 40; gs.mkt[2] = 80; gs.mkt[3] = 20;
    SAY("HARLAN PRICE", "(text) Everyone has Bitcoin money now, Austin. Old money is dead. This is new feudalism.");
    SAY("HARLAN PRICE", "(text) There's a Wallet on your phone. Apps. First coin is on us. Wealth is the power to write reality. Start writing.");
    MSG("WALLET: PHONE APPS");
}

/* once a second of play: the price wanders; it drifts up for people the Ledger likes */
void ch11_second(void) BANKED {
    int16_t p;
    seed ^= (uint16_t)gs.play_sec;
    if (!gs.coin_price) gs.coin_price = 40;
    if ((gs.play_sec % 5) != 0) return;
    p = (int16_t)gs.coin_price + (int16_t)(rnd() % 13) - 6;
    if (FLAG(F_ISLAND_INVITE) && (rnd() & 3) == 0) p += 3;
    if (p < 5) p = 5;
    if (p > 250) p = 250;
    gs.coin_price = (uint8_t)p;
    if (!FLAG(F_RICH) && worth() >= 1000) {
        FLAG_SET(F_RICH);
        strcpy(ui_text, "MILLIONAIRE?");
        ui_hud_msg();
    }
}

/* ---------------------------------------------------------------- Rewrite */
static void rewrite(void) {
    uint8_t c, f;
    strcpy(ui_name, "REWRITE");
    strcpy(ui_text, "Probation $300\nErase clips $200\nLoyalty $500\nClose");
    c = ui_menu();
    if (c > 2) return;
    if (c == 0) {
        if (!gs.probation) { SAY("REWRITE", "No probation to clear. Nothing to rewrite."); return; }
        if (life.money < 300) { MSG("NEED $300"); return; }
        life.money -= 300;
        gs.probation = 0;
        SAY("REWRITE", "A clerk in the county system makes a typo. Your probation never happened. It feels like nothing. That's the scary part.");
    } else if (c == 1) {
        if (life.money < 200) { MSG("NEED $200"); return; }
        life.money -= 200;
        rep_add(FAC_TINYCHAT, -5);
        SAY("REWRITE", "QUICKMART_MELTDOWN.mp4: this video is no longer available. Grave is furious. The internet forgets for a week.");
    } else {
        if (life.money < 500) { MSG("NEED $500"); return; }
        strcpy(ui_name, "WHOSE LOYALTY");
        strcpy(ui_text, "HDL\nHierarchy\nLedger\nTinychat");
        f = ui_menu();
        if (f > 3) return;
        life.money -= 500;
        rep_add(f, 15);
        SAY("REWRITE", "Money moves. Overnight, people who never liked you start returning your calls.");
    }
    gta_crime(2);
    reality_add(-5);
}

/* ---------------------------------------------------------------- the market war (Chapter 12) */
static const char *const mkt_name[4] = {"COOP", "HIER", "LEDGR", "TINY"};
static const uint8_t mkt_fac[4] = {FAC_HDL, FAC_HIERARCHY, FAC_LEDGER, FAC_TINYCHAT};

static void tickers(void) {
    uint8_t i;
    strcpy(ui_name, "FLOW VIEW");
    strcpy(ui_text, "DAY ");
    addnum((uint16_t)(gs.mkt_round + 1));
    strcat(ui_text, " OF 3, $/SHARE\n");
    for (i = 0; i < 4; i++) {
        strcat(ui_text, mkt_name[i]);
        strcat(ui_text, " ");
        addnum(gs.mkt[i]);
        strcat(ui_text, i == 1 ? "\n" : "  ");
    }
    ui_dialog();
}

static void market_day(void) {
    uint8_t up, down, i;
    tickers();
    strcpy(ui_name, "PUMP");
    strcpy(ui_text, "COOP (HDL)\nHIER (Teo)\nLEDGR (Price)\nTINY (grave)");
    up = ui_menu();
    if (up > 3) return;
    strcpy(ui_name, "DUMP");
    strcpy(ui_text, "COOP (HDL)\nHIER (Teo)\nLEDGR (Price)\nTINY (grave)");
    down = ui_menu();
    if (down > 3) return;
    for (i = 0; i < 4; i++) {
        int16_t p = (int16_t)gs.mkt[i] + (int16_t)(rnd() % 9) - 4;
        if (i == up) p += 18 + (gs.coins > 5 ? 6 : 0);
        if (i == down && i != up) p -= 20;
        if (p < 3) p = 3;
        if (p > 250) p = 250;
        gs.mkt[i] = (uint8_t)p;
    }
    rep_add(mkt_fac[up], 6);
    if (down != up) rep_add(mkt_fac[down], -6);
    strcpy(ui_name, "TINYCHAT");
    strcpy(ui_text, up == 0 ? "grave: corner stores trending?? moonlight holler sold out in 3 states"
                  : up == 1 ? "ponyboy: teo's garages going crazy. westside on top"
                  : up == 2 ? "watcher: LEDGR to the moon. the island club is buying"
                            : "sickfuck22: TINY coin pumping lol we're rich (we're not)");
    ui_dialog();
    gs.mkt_round++;
}

static void market_end(void) {
    uint8_t i, top = 0;
    for (i = 1; i < 4; i++)
        if (gs.rep[mkt_fac[i]] > gs.rep[mkt_fac[top]]) top = i;
    strcpy(ui_text, "CONTROL THE FLOW.||CONTROL THE STORY.");
    text_card(0);
    st_backdrop();
    SAY("", top == 0 ? "The co-op holds South Tacoma Way and the Atlanta strip. Every uncle with a register has a lookout and a lawyer's number."
          : top == 1 ? "Hierarchy holds the Westside and the garages. Teo's people patrol. The cops patrol Teo's people."
          : top == 2 ? "The Ledger holds the towers. Every price in two states moves when Harlan Price clears his throat."
                     : "Tinychat holds the feeds. Nothing happens unless it trends, and everything trends.");
    FLAG_SET(F_MARKET_DONE);
}

/* ---------------------------------------------------------------- the bets come due */
static void bets_due(void) {
    uint8_t c, any = 0;
    strcpy(ui_text, "THE BETS|COME DUE.");
    text_card(1);
    st_backdrop();
    if (FLAG(F_BET_PRICE)) {
        any = 1;
        SAY("HARLAN PRICE", "Three hundred dollars, Austin. The credit line from the map table. The Ledger always collects.");
        c = st_choose("PAY PRICE?", life.money >= 300 ? "Pay $300\nDefault" : "Default");
        if (life.money >= 300 && c == 0) {
            life.money -= 300;
            FLAG_SET(F_PAID_PRICE);
            SAY("HARLAN PRICE", "Pleasure doing business. You'd make a good face for us, you know.");
        } else {
            rep_add(FAC_LEDGER, -20);
            gta_crime(2);
            SAY("HARLAN PRICE", "Then we'll take it in attention. Smile, you're on.");
        }
    }
    if (FLAG(F_BET_TEO)) {
        any = 1;
        SAY("TEO", "You owe me one job, primo. A package. Drive it to the base gate on Bridgeport. Don't open it. Don't ask.");
        c = st_choose("TEO'S JOB", "Do the job\nRefuse");
        if (c == 0) {
            FLAG_SET(F_TEO_JOB);
            rep_add(FAC_HIERARCHY, 10);
            reality_add(-3);
            SAY("", "You drive. A guard at the fence takes the package without looking at you. He knew your name. He knew Teo's.");
        } else {
            rep_add(FAC_HIERARCHY, -15);
            SAY("TEO", "...Okay. Garage pass is cancelled. And you don't park on the Westside no more.");
            FLAG_CLR(F_BET_TEO);
        }
    }
    if (FLAG(F_BET_BEN)) {
        any = 1;
        if (FLAG(F_REG_SYMBOL)) {
            SAY("BEN", "You signed her contract in the studio. Somebody else's script, with your name typed on it. That was the bet.");
            reality_add(-10);
        } else {
            SAY("BEN", "You tore her contract up. You kept writing your own lines. I won. So did you.");
            reality_add(5);
        }
    }
    if (FLAG(F_BET_SAM)) {
        any = 1;
        if (FLAG(F_BASQ_BOUGHT) || gs.rep[FAC_LEDGER] >= 20) {
            SAY("SAMURAI", "Old Families noticed you cozyin' up to the Ledger, bud. They're not mad. They're just not bettin' on you no more.");
            FLAG_CLR(F_BET_SAM);
        } else {
            SAY("SAMURAI", "Stayed out of Ledger business. My Old Families guy bought me a Cracker Barrel breakfast on your account. Thanks.");
        }
    }
    if (FLAG(F_BET_TINY)) {
        any = 1;
        SAY("GRAVE", "(tinychat) told you we could post you any time. clip's up. 40k views. sorry. not sorry. ok a little sorry");
        gta_crime(1);
    }
    if (!any) SAY("AUSTIN", "Nobody had money on me. Nobody comes to collect. It's the quietest day of my life.");
    FLAG_SET(F_BETS_DUE);
}

static void the_van(void) {
    SAY("STEVE", "(text) bro. a white van just parked outside the store. no plates. you seeing this?");
    strcpy(ui_text, "A WHITE VAN.|A HOOD.||A LONG DRIVE SOUTH|TO THE BASE.");
    text_card(1);
    strcpy(ui_text, "THE GATE AT JBLM|OPENS LIKE IT|KNOWS ME.");
    text_card(1);
    FLAG_SET(F_CH12_DONE);
    FLAG_SET(F_BLACKSITE);
    gs.chapter = 13;
    world_place(MAP_BLACKSITE, SPOT_BLACKSITE_IN_X, SPOT_BLACKSITE_IN_Y);
    sv_autosave();
    world_reload = 1;
}

/* Phone > Apps > Wallet */
void ch11_wallet(void) BANKED {
    uint8_t c, n;
    if (!gs.coin_price) gs.coin_price = 40;
    if (!gs.mkt[0]) { gs.mkt[0] = 30; gs.mkt[1] = 40; gs.mkt[2] = 80; gs.mkt[3] = 20; }
    for (;;) {
        strcpy(ui_name, "WALLET");
        strcpy(ui_text, "COIN $");
        addnum(gs.coin_price);
        strcat(ui_text, " x ");
        addnum(gs.coins);
        strcat(ui_text, " HELD\nCASH $");
        addnum(life.money);
        strcat(ui_text, "\nWORTH $");
        addnum(worth());
        ui_dialog();
        strcpy(ui_name, "WALLET");
        strcpy(ui_text, "Buy 1 coin\nBuy 5 coins\nSell all\nPump on Tinychat");
        n = 4;
        if (FLAG(F_REWRITE)) { strcat(ui_text, "\nRewrite"); n++; }
        if (gs.chapter == 12 && !FLAG(F_BETS_DUE)) { strcat(ui_text, "\nMarket war"); n++; }
        strcat(ui_text, "\nClose");
        c = ui_menu();
        if (c >= n) return;
        if (c == 0 || c == 1) {
            uint8_t k = c == 0 ? 1 : 5;
            if (life.money < (uint16_t)gs.coin_price * k) { MSG("NOT ENOUGH CASH"); continue; }
            life.money -= (uint16_t)gs.coin_price * k;
            gs.coins += k;
            FLAG_SET(F_TRADED);
            sound_chime();
        } else if (c == 2) {
            if (!gs.coins) continue;
            sell_coins();
            FLAG_SET(F_TRADED);
            reality_add(1);
            sound_chime();
        } else if (c == 3) {
            if (gs.rep[FAC_TINYCHAT] < 5 && !FLAG(F_TINY_MEMBER)) {
                SAY("GRAVE", "(tinychat) we don't pump for strangers, store guy.");
                continue;
            }
            gs.coin_price = (uint8_t)(gs.coin_price > 190 ? 250 : gs.coin_price + gs.coin_price / 3 + 5);
            gta_crime(1);
            reality_add(-2);
            SAY("GRAVE", "(tinychat) posting it. 'store guy knows something.' watch it go");
        } else if (FLAG(F_REWRITE) && c == 4) {
            rewrite();
        } else if (gs.chapter == 12) {
            while (gs.mkt_round < 3) market_day();
            market_end();
            bets_due();
            the_van();
            return;
        }
    }
}

/* ---------------------------------------------------------------- Session Four: money */
void ch11_vane(void) BANKED {
    uint8_t c;
    if (!FLAG(F_TRADED)) {
        SAY("DR. VANE", "Open the Wallet first, Austin. Buy something. Sell something. Then we can talk about what it did to you.");
        return;
    }
    strcpy(ui_text, "SESSION FOUR||ON MONEY");
    text_card(1);
    st_backdrop();
    SAY("DR. VANE", FLAG(F_RICH) ? "Look at you. A millionaire, on paper. How does it feel?" : "Still poor. Interesting. Most people get rich in this chapter. How does it feel?");
    SAY("AUSTIN", "Like refreshing a number all day. Like it's watching me back.");
    SAY("DR. VANE", "Money is the purest jouissance, Austin. Enjoyment with the body taken out. You can't eat it, you can't hold it. You can only want more of it.");
    SAY("DR. MARROW", "And a coin is money with even the paper taken out. Pure belief. A number everyone agrees to watch. Sound familiar?");
    SAY("DR. VANE", "Why do you think you pay me? Lacan made patients pay so they'd know the cure costs something. The Ledger just took the idea further.");
    SAY("DR. MARROW", "Wealth is the power to write reality. Now you can Rewrite. Every use costs a little of you. Read the fine print. There isn't any.");
    c = st_choose("AUSTIN", "Cash out\nHold\nBuy more");
    if (c == 0) {
        sell_coins();
        SAY("DR. VANE", "Cashed out. You chose the body over the number. How old-fashioned.");
        reality_add(4);
    } else if (c == 1) {
        SAY("DR. VANE", "Hold. Of course. The jouissance is in the waiting.");
    } else {
        while (life.money >= gs.coin_price) {
            life.money -= gs.coin_price;
            gs.coins++;
        }
        SAY("DR. VANE", "Everything in. You'd rather be the number than have it. Write that down, Silas.");
        reality_add(-4);
    }
    SAY("DR. VANE", "Next time, the market war. The bets come due, Austin. They always do.");
    FLAG_SET(F_SESSION4);
    FLAG_SET(F_REWRITE);
    strcpy(ui_text, "WEALTH IS THE|POWER TO WRITE|REALITY.");
    text_card(0);
    FLAG_SET(F_CH11_DONE);
    gs.chapter = 12;     /* "Flows of Capital" */
    world_mark_here();
    sv_autosave();
    world_reload = 1;
}

/* ---------------------------------------------------------------- Region 3: the blacksite */
void ch11_spawn(uint8_t map) BANKED {
    lw_actor_t *a;
    if (map != MAP_BLACKSITE) return;
    a = actor_add(A_STORY, MPOS(SPOT_BLACKSITE_GUARD1_X, SPOT_BLACKSITE_GUARD1_Y), SPAL_COP, T_GUARD);
    if (a) a->dir = DIR_DOWN;
    actor_add(A_STORY, MPOS(SPOT_BLACKSITE_GUARD2_X, SPOT_BLACKSITE_GUARD2_Y), SPAL_COP, T_GUARD + 1);
    actor_add(A_STORY, MPOS(SPOT_BLACKSITE_GUARD3_X, SPOT_BLACKSITE_GUARD3_Y), SPAL_COP, T_GUARD + 2);
}

static const char *const guard_lines[3] = {
    "You're early. Wardrobe is in the hangar. Don't touch the rigging.",
    "We don't have a name. We have a budget. Yours is the biggest line on it.",
    "You're the lead? You look smaller than on the feeds. Everybody does.",
};

void ch11_guard(uint8_t who) BANKED {
    SAY("CONTRACTOR", guard_lines[who % 3]);
    if (FLAG(F_TEO_JOB) && who == 0) SAY("CONTRACTOR", "Thanks for the package, by the way. Teo says hi.");
}

/* the JBLM fence in Lakewood */
uint8_t ch11_base_gate(void) BANKED {
    if (!FLAG(F_BLACKSITE)) {
        SAY("GUARD", "Restricted area. Joint Base Lewis-McChord. Turn around, sir.");
        return 0;
    }
    SAY("", "The gate is open. It's been waiting for you.");
    world_place(MAP_BLACKSITE, SPOT_BLACKSITE_IN_X, SPOT_BLACKSITE_IN_Y);
    return SECTION_RELOAD;
}
