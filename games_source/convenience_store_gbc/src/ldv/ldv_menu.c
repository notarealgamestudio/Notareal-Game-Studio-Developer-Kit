/* Last Daydream V: field menus - status, items, magic, equipment, shops and the inn. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_data.h"
#include "ldv/ldv_rules.h"
#include "ldv/ldv_ui.h"

static char s[160];
static uint8_t ids[12];
uint8_t lm_request;        /* set by the menu for the field: 1 = EXIT item used (leave the dungeon) */

/* pad the current (last) line of o with spaces to column col */
static void pad(char *o, uint8_t col) {
    uint8_t i, start = 0, n;
    for (i = 0; o[i]; i++)
        if (o[i] == '\n') start = (uint8_t)(i + 1);
    n = (uint8_t)(i - start);
    while (n < col) {
        strcat(o, " ");
        n++;
    }
}

void lm_member_name(uint8_t i) BANKED {
    ldv_job_t j;
    ldv_job_get(ldv_g.m[i].job, &j);
    strcpy(ui_text, j.name);
}

static void say(const char *t) {
    strcpy(ui_text, t);
    lu_message();
}

/* pick a party member; returns 0..3 or 255 */
static uint8_t pick_member(void) {
    uint8_t i;
    ui_text[0] = 0;
    s[0] = 0;
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        lm_member_name(i);
        strcat(s, ui_text);
        pad(s, 9);
        if (m->status & ST_KO) strcat(s, "  KO");
        else lu_numw(s, m->hp, 4);
        strcat(s, "\n");
    }
    lu_open(12);
    strcpy(ui_text, s);
    return lu_menu(1, 1);
}

static void status_flags(char *o, uint8_t st) {
    if (st & ST_KO) strcat(o, " KO");
    if (st & ST_POISON) strcat(o, " PSN");
    if (st & ST_SLEEP) strcat(o, " SLP");
    if (st & ST_MUTE) strcat(o, " MUT");
}

void lm_status(void) BANKED {
    uint8_t i, r;
    lu_open(0);
    for (i = 0; i < LDV_PARTY; i++) {
        ldv_member_t *m = &ldv_g.m[i];
        r = (uint8_t)(i * 4);
        lm_member_name(i);
        strcpy(s, ui_text);
        strcat(s, " LV");
        lu_num(s, m->lv);
        status_flags(s, m->status);
        strcpy(ui_text, s);
        lu_print(1, r);
        strcpy(s, "HP");
        lu_numw(s, m->hp, 4);
        strcat(s, "/");
        lu_num(s, m->mhp);
        strcat(s, "  EXP");
        lu_numw(s, m->exp, 5);
        strcpy(ui_text, s);
        lu_print(1, (uint8_t)(r + 1));
        strcpy(s, "AT");
        lu_numw(s, ldv_party_atk(m), 3);
        strcat(s, " DF");
        lu_numw(s, ldv_party_def(m), 3);
        if (m->mmax[0]) {
            strcat(s, " MP");
            lu_num(s, m->mp[0]);
            strcat(s, "/");
            lu_num(s, m->mp[1]);
            strcat(s, "/");
            lu_num(s, m->mp[2]);
        }
        strcpy(ui_text, s);
        lu_print(1, (uint8_t)(r + 2));
    }
    strcpy(s, "GOLD ");
    lu_num(s, ldv_g.gold);
    strcat(s, "  ORBS ");
    lu_num(s, (uint16_t)(ldv_flag_get(FLAG_ORB0) + ldv_flag_get(FLAG_ORB0 + 1) + ldv_flag_get(FLAG_ORB0 + 2) +
                         ldv_flag_get(FLAG_ORB0 + 3)));
    strcpy(ui_text, s);
    lu_print(1, 16);
    lu_wait();
    lu_close();
}

static void report(const ldv_event_t *ev, const char *what) {
    strcpy(s, what);
    if (ev->flag[0] & EF_NOEFFECT) strcat(s, "|NO EFFECT.");
    else if (ev->val[0]) {
        strcat(s, "|RECOVERED ");
        lu_num(s, ev->val[0]);
        strcat(s, " HP.");
    } else strcat(s, "|DONE.");
    say(s);
}

static void menu_items(void) {
    uint8_t i, n = 0, c, who;
    ldv_item_t it;
    ldv_event_t ev;
    s[0] = 0;
    for (i = 0; i < N_ITEMS; i++) {
        if (!ldv_g.items[i]) continue;
        ldv_item_get(i, &it);
        strcat(s, it.name);
        pad(s, 10);
        strcat(s, "x");
        lu_num(s, ldv_g.items[i]);
        strcat(s, "\n");
        ids[n++] = i;
    }
    if (!n) {
        say("NO ITEMS.");
        return;
    }
    lu_open(10);
    strcpy(ui_text, s);
    c = lu_menu(1, 1);
    if (c == 255) return;
    ldv_item_get(ids[c], &it);
    if (it.kind == IK_TENT || it.kind == IK_EXIT) {
        ldv_mapinfo_t mi;
        ldv_map_get(ldv_g.map, &mi);
        if (it.kind == IK_TENT && mi.kind == MK_WORLD) {
            ldv_g.items[ids[c]]--;
            ldv_tent_rest();
            say("THE PARTY CAMPS.|HP AND MAGIC|RESTORED.");
        } else if (it.kind == IK_EXIT && mi.kind == MK_DUNGEON) {
            ldv_g.items[ids[c]]--;
            lm_request = 1;
            say("A WARM LIGHT|CARRIES YOU OUT.");
        } else {
            say(it.kind == IK_TENT ? "TENTS ONLY WORK|OUT ON THE MAP." : "EXIT ONLY WORKS|IN A DUNGEON.");
        }
        return;
    }
    who = pick_member();
    if (who == 255) return;
    ldv_use_item(ids[c], who, &ev);
    report(&ev, it.name);
}

static void menu_magic(void) {
    uint8_t i, n, c, who, caster, sp;
    ldv_spell_t spl;
    ldv_event_t ev;
    caster = pick_member();
    if (caster == 255) return;
    n = 0;
    s[0] = 0;
    for (i = 0; i < N_SPELLS; i++) {
        if (!ldv_spell_known(&ldv_g.m[caster], i)) continue;
        ldv_spell_get(i, &spl);
        if (spl.kind == SK_DMG || spl.kind == SK_SLEEP) continue;      /* battle-only spells */
        strcat(s, spl.name);
        strcat(s, "  L");
        lu_num(s, spl.level);
        strcat(s, " x");
        lu_num(s, ldv_g.m[caster].mp[spl.level - 1]);
        strcat(s, "\n");
        ids[n++] = i;
    }
    if (!n) {
        say("NO SPELLS TO CAST|HERE.");
        return;
    }
    lu_open(10);
    strcpy(ui_text, s);
    c = lu_menu(1, 1);
    if (c == 255) return;
    sp = ids[c];
    ldv_spell_get(sp, &spl);
    who = 0;
    if (spl.target == TG_ALLY) {
        who = pick_member();
        if (who == 255) return;
    }
    if (!ldv_cast(caster, sp, who, 0, &ev)) {
        say("CAN'T CAST THAT|NOW.");
        return;
    }
    report(&ev, spl.name);
}

static void menu_equip(void) {
    uint8_t who, slot, i, n, c, old;
    ldv_weapon_t w;
    ldv_armor_t a;
    who = pick_member();
    if (who == 255) return;
    lu_open(12);
    strcpy(ui_text, "WEAPON\nARMOR");
    slot = lu_menu(1, 1);
    if (slot == 255) return;
    n = 0;
    s[0] = 0;
    for (i = 0; i < (slot ? N_ARM : N_WPN); i++) {
        if (!(slot ? ldv_g.arms[i] : ldv_g.wpns[i])) continue;
        if (!ldv_can_equip(who, slot, i)) continue;
        if (slot) {
            ldv_arm_get(i, &a);
            strcat(s, a.name);
            strcat(s, " DF");
            lu_num(s, a.def);
        } else {
            ldv_wpn_get(i, &w);
            strcat(s, w.name);
            strcat(s, " AT");
            lu_num(s, w.atk);
        }
        strcat(s, "\n");
        ids[n++] = i;
        if (n == 7) break;
    }
    if (!n) {
        say("NOTHING THEY CAN|USE IN THE BAG.");
        return;
    }
    lu_open(10);
    strcpy(ui_text, s);
    c = lu_menu(1, 1);
    if (c == 255) return;
    if (slot) {
        old = ldv_g.m[who].arm;
        ldv_g.arms[ids[c]]--;
        if (old != 0xFF && ldv_g.arms[old] < 99) ldv_g.arms[old]++;
        ldv_g.m[who].arm = ids[c];
    } else {
        old = ldv_g.m[who].wpn;
        ldv_g.wpns[ids[c]]--;
        if (old != 0 && ldv_g.wpns[old] < 99) ldv_g.wpns[old]++;    /* bare fists aren't an item */
        ldv_g.m[who].wpn = ids[c];
    }
    ldv_recalc(&ldv_g.m[who], 0);
    say("EQUIPPED.");
}

/* START on the field. Returns 0 back to the map, 1 save, 2 quit to the phone */
uint8_t lm_main(void) BANKED {
    uint8_t c;
    for (;;) {
        lu_open(9);
        strcpy(ui_text, "ITEMS\nMAGIC\nEQUIP\nSTATUS\nSAVE\nQUIT GAME");
        c = lu_menu(1, 1);
        lu_close();
        if (c == 255) return 0;
        if (c == 0) {
            menu_items();
            if (lm_request) return 0;
        }
        else if (c == 1) menu_magic();
        else if (c == 2) menu_equip();
        else if (c == 3) lm_status();
        else if (c == 4) return 1;
        else if (c == 5) return 2;
    }
}

/* ---------------------------------------------------------------- shops */
static uint16_t price_of(uint8_t kind, uint8_t id) {
    ldv_item_t it;
    ldv_weapon_t w;
    ldv_armor_t a;
    if (kind == 0) {
        ldv_item_get(id, &it);
        return it.price;
    }
    if (kind == 1) {
        ldv_wpn_get(id, &w);
        return w.price;
    }
    ldv_arm_get(id, &a);
    return a.price;
}

static void name_of(uint8_t kind, uint8_t id, char *o) {
    ldv_item_t it;
    ldv_weapon_t w;
    ldv_armor_t a;
    if (kind == 0) { ldv_item_get(id, &it); strcat(o, it.name); }
    else if (kind == 1) { ldv_wpn_get(id, &w); strcat(o, w.name); }
    else { ldv_arm_get(id, &a); strcat(o, a.name); }
}

void lm_shop(uint8_t map, uint8_t tile) BANKED {
    uint8_t kind = (uint8_t)(tile - M_SHOPI), list[7], n, i, c, *bag;
    uint16_t p;
    n = ldv_shop_get(map, tile, list);
    bag = kind == 0 ? ldv_g.items : kind == 1 ? ldv_g.wpns : ldv_g.arms;
    for (;;) {
        lu_open(9);
        strcpy(s, kind == 0 ? "ITEM SHOP" : kind == 1 ? "WEAPON SHOP" : "ARMOR SHOP");
        strcat(s, "   G");
        lu_num(s, ldv_g.gold);
        strcpy(ui_text, s);
        lu_print(1, 0);
        strcpy(ui_text, "BUY\nSELL\nLEAVE");
        c = lu_menu(1, 2);
        if (c == 255 || c == 2) break;
        if (c == 0) {
            s[0] = 0;
            for (i = 0; i < n; i++) {
                name_of(kind, list[i], s);
                strcat(s, " ");
                lu_num(s, price_of(kind, list[i]));
                strcat(s, "\n");
            }
            lu_open(9);
            strcpy(ui_text, s);
            c = lu_menu(1, 1);
            if (c == 255) continue;
            p = price_of(kind, list[c]);
            if (ldv_g.gold < p) say("NOT ENOUGH GOLD.");
            else if (bag[list[c]] >= 99) say("YOU CAN'T CARRY|MORE.");
            else {
                ldv_g.gold = (uint16_t)(ldv_g.gold - p);
                bag[list[c]]++;
                sound_chime();
                say(kind ? "THANK YOU! EQUIP|IT FROM THE MENU." : "THANK YOU!");
            }
        } else {
            uint8_t m = 0;
            s[0] = 0;
            for (i = 0; i < (kind == 0 ? N_ITEMS : kind == 1 ? N_WPN : N_ARM) && m < 7; i++) {
                if (!bag[i] || !price_of(kind, i)) continue;
                name_of(kind, i, s);
                strcat(s, " ");
                lu_num(s, (uint16_t)(price_of(kind, i) / 2));
                strcat(s, "\n");
                ids[m++] = i;
            }
            if (!m) {
                say("NOTHING TO SELL.");
                continue;
            }
            lu_open(9);
            strcpy(ui_text, s);
            c = lu_menu(1, 1);
            if (c == 255) continue;
            bag[ids[c]]--;
            p = (uint16_t)(price_of(kind, ids[c]) / 2);
            ldv_g.gold = (uint16_t)(ldv_g.gold + p > LDV_GOLD_CAP ? LDV_GOLD_CAP : ldv_g.gold + p);
            sound_chime();
        }
    }
    lu_close();
}

uint8_t lm_inn(uint16_t price) BANKED {
    uint8_t c;
    strcpy(s, "REST FOR ");
    lu_num(s, price);
    strcat(s, " GOLD?");
    lu_open(12);
    strcpy(ui_text, s);
    lu_print(1, 1);
    strcpy(ui_text, "STAY\nNO THANKS");
    c = lu_menu(1, 3);
    lu_close();
    if (c != 0) return 0;
    if (ldv_g.gold < price) {
        say("YOU CAN'T AFFORD|A ROOM.");
        return 0;
    }
    ldv_g.gold = (uint16_t)(ldv_g.gold - price);
    ldv_inn_rest();
    sound_chime();
    say("A GOOD NIGHT'S|SLEEP. HP AND|MAGIC RESTORED.");
    return 1;
}
