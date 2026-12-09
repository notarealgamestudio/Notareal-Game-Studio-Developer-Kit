/* START menu (design doc v2, 3.4): Phone, Journal, Stats, Save Session, Options, Quit to title.
 * Full-screen so it works from both the store scene and the open world. Session saves are only offered at
 * Session points: Quick Mart (the back-office cot) and Austin's home. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

#define ATTR_UI 0x0F

static void num(char *out, uint16_t v, uint8_t digits) {
    out[digits] = 0;
    while (digits) {
        digits--;
        out[digits] = (char)('0' + v % 10);
        v /= 10;
    }
}

static void header(uint8_t from) {
    char n[6];
    ui_bg_clear(ATTR_UI);
    strcpy(ui_text, "- SESSION PAUSED -");
    ui_bg_text(255, 1, ATTR_UI);
    strcpy(ui_text, from == SECTION_WORLD ? (map_id == MAP_LAKEWOOD ? "LAKEWOOD, WA" : map_id == MAP_ATLANTA ? "ATLANTA, GA" : map_id == MAP_QM2 ? "QUICK MART #2" : map_id == MAP_HOTEL ? "HOTEL" : map_id == MAP_LOFT ? "THE LOFTS" : map_id == MAP_BASEMENT ? "THE BASEMENT" : map_id == MAP_HOME ? "HOME"
                                               : map_id == MAP_SPICE ? "SHARMA SPICE" : map_id == MAP_CLINIC ? "CLINIC"
                                               : map_id == MAP_OFFICE ? "DR. VANE'S OFFICE" : "MANDIR")
                                         : "QUICK MART");
    ui_bg_text(255, 3, ATTR_UI);
    strcpy(ui_text, "$");
    num(n, life.money, 3);
    strcat(ui_text, n);
    strcat(ui_text, "   ");
    num(n, gs.play_min / 60, 1);
    strcat(ui_text, n);
    strcat(ui_text, ":");
    num(n, gs.play_min % 60, 2);
    strcat(ui_text, n);
    ui_bg_text(255, 5, ATTR_UI);
}

static uint8_t at_session_point(uint8_t from) {
    return (uint8_t)(from == SECTION_TOWN || (from == SECTION_WORLD && (map_id == MAP_HOME || map_id == MAP_OFFICE || map_id == MAP_HOTEL)));
}

static void stats(void) {
    char n[6];
    strcpy(ui_name, "AUSTIN");
    strcpy(ui_text, "Cash $");
    num(n, life.money, 3);
    strcat(ui_text, n);
    strcat(ui_text, "  Fit ");
    num(n, life.fitness, 2);
    strcat(ui_text, n);
    strcat(ui_text, "\nFood ");
    num(n, life.hunger, 2);
    strcat(ui_text, n);
    strcat(ui_text, "  Energy ");
    num(n, life.energy, 2);
    strcat(ui_text, n);
    strcat(ui_text, "\nThieves caught ");
    num(n, rt_stats.kills, 3);
    strcat(ui_text, n);
    strcat(ui_text, "\nReality ");
    num(n, gs.reality, 2);
    strcat(ui_text, n);
    strcat(ui_text, "  Friends ");
    num(n, life_friends(), 1);
    strcat(ui_text, n);
    strcat(ui_text, story_stage >= 4 ? "\nHDL: you lead the watch." : "\nHDL: not yet.");
    ui_dialog();
}

/* Phone > Apps: everything Austin has picked up since Chapter 6 */
static void apps(void) {
    uint8_t id[6], n = 0, p;
    strcpy(ui_name, "APPS");
    ui_text[0] = 0;
    if (FLAG(F_SCRIPT_LAYER)) {
        strcat(ui_text, FLAG(F_SCRIPT_ON) ? "Script Layer ON\n" : "Script Layer OFF\n");
        id[n++] = 0;
    }
    if (FLAG(F_DETECTOR)) {
        strcat(ui_text, FLAG(F_DETECT_ON) ? "Detector ON\n" : "Detector OFF\n");
        id[n++] = 1;
    }
    if (FLAG(F_BET_SAM)) {
        strcat(ui_text, "Vanish $20\n");
        id[n++] = 2;
    }
    if (FLAG(F_BET_TINY)) {
        strcat(ui_text, "Post a rumor\n");
        id[n++] = 3;
    }
    if (FLAG(F_WALLET)) {
        strcat(ui_text, "Wallet\n");
        id[n++] = 4;
    }
    ui_text[strlen(ui_text) - 1] = 0;
    p = ui_menu();
    if (p >= n) return;
    switch (id[p]) {
    case 0:
        gs.flags[F_SCRIPT_ON >> 3] ^= (uint8_t)(1 << (F_SCRIPT_ON & 7));
        SAY("SCRIPT LAYER", FLAG(F_SCRIPT_ON) ? (FLAG(F_BET_BEN) ? "Every stranger has a role card. Ben taught you how to read them without losing yourself."
                                                                : "Every stranger has a role card. Now you can read it. Reading costs a little Reality.")
                                             : "The scripts fade back into faces.");
        break;
    case 1:
        gs.flags[F_DETECT_ON >> 3] ^= (uint8_t)(1 << (F_DETECT_ON & 7));
        SAY("ACTOR DETECTOR", FLAG(F_DETECT_ON) ? "Talk to anyone and the app scores them first. Then you can try to break their script. It cannot confirm."
                                               : "Detector off. Everyone is just a person again. Probably.");
        break;
    case 2: ch8_vanish(); break;
    case 3: ch8_rumor(); break;
    case 4: ch11_wallet(); break;
    }
}

uint8_t pause_run(uint8_t from) BANKED {
    uint8_t c, p;
    DISPLAY_OFF;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    move_bkg(0, 0);
    far_load_ui();
    ui_load();
    header(from);
    SHOW_BKG;
    DISPLAY_ON;
    for (;;) {
        strcpy(ui_name, "PAUSE");
        strcpy(ui_text, "Resume\nPhone\nJournal\nItems & stats\nSave session\nOptions\nQuit to title");
        c = ui_menu();
        if (c == 255 || c == 0) break;
        if (c == 1 && FLAG(F_PHONE_TAKEN)) {
            SAY("PHONE", "Rhett has your phone. He said you need a break from screens.");
        } else if (c == 1) {
            strcpy(ui_name, "PHONE");
            strcpy(ui_text, from == SECTION_WORLD ? "Text Steve\nLast Daydream V\nGo to Quick Mart\nTinychat"
                                                 : "Text Steve\nLast Daydream V\nExplore Town\nTinychat");
            if (FLAG(F_SCRIPT_LAYER) || FLAG(F_BET_SAM) || FLAG(F_BET_TINY) || FLAG(F_DETECTOR) || FLAG(F_WALLET)) strcat(ui_text, "\nApps");
            p = ui_menu();
            if (p == 4) {
                apps();
                continue;
            }
            if (p == 3) {
                tinychat_run();
                far_load_ui();
                ui_load();
                header(from);
                DISPLAY_ON;
                continue;
            }
            if (p == 0) {
                story_steve();
            } else if (p == 1) {
                from = SECTION_DAYDREAM;
                break;
            } else if (p == 2) {
                if (from == SECTION_WORLD) {
                    world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_STORE_DOOR_X, SPOT_LAKEWOOD_STORE_DOOR_Y + 1);
                    world_active = 0;
                    life.town_x = 48;
                    life.town_y = 96;
                    from = SECTION_TOWN;
                } else {
                    world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_STORE_DOOR_X, SPOT_LAKEWOOD_STORE_DOOR_Y + 1);
                    world_active = 1;
                    from = SECTION_WORLD;
                }
                break;
            }
        } else if (c == 2) {
            if (gs.chapter >= 3) {
                strcpy(ui_name, "JOURNAL");
                strcpy(ui_text, gs.chapter >= 8 ? "Objective\nCase board\nFactions\nBets"
                                : gs.chapter >= 5 ? "Objective\nCase board\nFactions" : "Objective\nCase board");
                p = ui_menu();
                if (p == 3) {
                    ch8_bets_journal();
                    continue;
                }
                if (p == 2) {
                    factions_screen();
                    far_load_ui();
                    ui_load();
                    header(from);
                    DISPLAY_ON;
                    continue;
                }
                if (p == 1) {
                    case_board();
                    far_load_ui();
                    ui_load();
                    header(from);
                    DISPLAY_ON;
                    continue;
                }
            }
            story_journal();
        } else if (c == 3) {
            static const char *const dname[7] = {"MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY", "SUNDAY"};
            strcpy(ui_name, dname[gs.day]);
            strcpy(ui_text, "Items\nStats");
            p = ui_menu();
            if (p == 0) items_menu();
            else if (p == 1) stats();
        } else if (c == 4) {
            if (!at_session_point(from)) {
                SAY("SESSION", "Sessions are saved at a Session point: your bed at home, the back-office cot at Quick Mart, or the analyst's couch.");
            } else if (sv_save(gs.slot < 3 ? gs.slot : 0)) {
                life.energy = LIFE_MAX;
                SAY("SESSION", "Session saved. You lie down for a minute. Energy restored.");
            }
        } else if (c == 5) {
            options_menu();
        } else if (c == 6) {
            strcpy(ui_name, "QUIT?");
            strcpy(ui_text, "Keep playing\nQuit to title");
            if (ui_menu() == 1) {
                from = SECTION_TITLE;
                break;
            }
        }
        header(from);
    }
    DISPLAY_OFF;
    HIDE_WIN;
    SPRITES_8x8;
    return from;
}
