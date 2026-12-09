#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "probe.h"
#include "game.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/sound.h"
#include "shared/style.h"


/* ====================================================================== window box: dialogue and menus */

void box_open(void) BANKED {
    uint8_t x, y;
    hud_y = 4;
    for (x = 0; x < 20; x++) {
        style_cell(x, 0, T_BOX, 1, 1);
        for (y = 1; y < 4; y++) {
            style_cell(x, y, T_HUD, 1, 1);
        }
    }
    hud_draw();
    move_win(7, 96);
}

void box_close(void) BANKED {
    hud_y = 0;
    move_win(7, 128);
    hud_draw();
}

void box_clear_line(uint8_t row) BANKED {
    uint8_t x;
    for (x = 1; x < 19; x++) {
        style_cell(x, row, T_HUD, 1, 1);
    }
}

void dialog_show(void) BANKED {
    char line[18];
    uint8_t r, c;
    uint16_t at = (uint16_t)(DIALOG_ADDR + DLG_COUNT * 3 + (uint16_t)(dlg_first + dlg_page) * 54);
    for (r = 0; r < 3; r++) {
        bk_copy(line, DIALOG_BANK, (uint16_t)(at + r * 18), 18);
        for (c = 0; c < 18; c++) {
            style_cell((uint8_t)(1 + c), (uint8_t)(1 + r), (uint8_t)(128 + style_glyph(line[c])), (uint8_t)(1 | 0x08), 1);
        }
    }
}

void dialog_open(uint8_t id) BANKED {
    uint8_t ent[3];
    bk_copy(ent, DIALOG_BANK, (uint16_t)(DIALOG_ADDR + id * 3), 3);
    dlg_first = ent[0];
    dlg_count = ent[2];
    dlg_page = 0;
    ui_mode = M_TALK;
    box_open();
    dialog_show();
    sound_effect();
}

void dialog_input(uint8_t pressed) BANKED {
    if (pressed & (J_A | J_B)) {
        dlg_page++;
        if (dlg_page >= dlg_count) {
            ui_mode = M_PLAY;
            box_close();
            if (after_dialog == 6) {
                after_dialog = 0;
                menu_request = MENU_HELP;
                pending_section = SECTION_MENU;
            } else if (after_dialog == 5) {
                after_dialog = 0;
                menu_request = MENU_FAIR;
                pending_section = SECTION_MENU;
            } else if (after_dialog == 4) {
                after_dialog = 0;
                gift_build();
                if (gift_n) {
                    menu_open(MENU_GIFT);
                }
            } else if (after_dialog) {
                menu_request = after_dialog == 1 ? MENU_SHOP : (uint8_t)(MENU_HIRE0 + after_dialog - 2);
                after_dialog = 0;
                pending_section = SECTION_MENU;
            }
        } else {
            dialog_show();
            sound_effect();
        }
    }
}

void menu_draw(void) BANKED {
    static const char *bed_items[2] = {"Sleep til morning", "Not yet"};
    static const char *mill_items[2] = {"Take it home", "Let it be wild"};
    const char **its = menu_kind == MENU_MILL ? mill_items : bed_items;
    char nm[16];
    uint8_t i;
    if (menu_kind == MENU_CHOICE) {
        for (i = 0; i < 4; i++) {
            box_clear_line(i);
            choice_line(i, nm);
            style_text(i ? 3 : 1, i, nm, 1, 1);
            if (i) {
                style_text(1, i, (uint8_t)(i - 1) == menu_sel ? ">" : " ", 1, 1);
            }
        }
        return;
    }
    if (menu_kind == MENU_GIFT) {
        box_clear_line(0);
        box_clear_line(1);
        box_clear_line(2);
        box_clear_line(3);
        friend_name(gift_who, nm);
        style_text(1, 0, "Gift for", 1, 1);
        style_text(10, 0, nm, 1, 1);
        gift_label(menu_sel, nm);
        style_text(1, 1, "<", 1, 1);
        style_text(3, 1, nm, 1, 1);
        style_text(17, 1, ">", 1, 1);
        style_text(1, 3, "A-give  B-no", 1, 1);
        return;
    }
    box_clear_line(0);
    if (menu_kind == MENU_MILL) {
        mill_name((uint8_t)(mill_pig - 1), nm);
        style_text(1, 0, nm, 1, 1);
        style_text(10, 0, "pig", 1, 1);
    } else {
        style_text(1, 0, "Rest?", 1, 1);
    }
    for (i = 0; i < 2; i++) {
        box_clear_line((uint8_t)(1 + i));
        style_text(1, (uint8_t)(1 + i), i == menu_sel ? ">" : " ", 1, 1);
        style_text(3, (uint8_t)(1 + i), its[i], 1, 1);
    }
    box_clear_line(3);
}

void menu_open(uint8_t kind) BANKED {
    ui_mode = M_MENU;
    menu_kind = kind;
    menu_sel = 0;
    menu_msg = 0;
    box_open();
    menu_draw();
    sound_effect();
}

void sleep_now(void) BANKED {
    fade_out();
    farm_new_day();
    save_game();
    box_close();
    fade_apply(0);
    light_calc();
    set_light();
    plots_redraw();
    fade_in();
    ui_mode = M_PLAY;
    dialog_open(DLG_SLEEP);
    if (fair_today()) {
        after_dialog = 5;
    }
}

void menu_action(void) BANKED {
    if (menu_kind == MENU_MILL) {
        ui_mode = M_PLAY;
        box_close();
        mill_choose(menu_sel);
        return;
    }
    if (menu_sel == 0) {
        sleep_now();
    } else {
        ui_mode = M_PLAY;
        box_close();
    }
}

void menu_input(uint8_t pressed) BANKED {
    if (menu_kind == MENU_CHOICE) {
        if ((pressed & J_UP) && menu_sel > 0) {
            menu_sel--;
            menu_draw();
        } else if ((pressed & J_DOWN) && menu_sel < 2) {
            menu_sel++;
            menu_draw();
        } else if (pressed & J_A) {
            uint8_t d = choice_pick(menu_sel);
            ui_mode = M_PLAY;
            box_close();
            dialog_open(d);
        }
        return;
    }
    if (menu_kind == MENU_GIFT) {
        if (pressed & J_B) {
            ui_mode = M_PLAY;
            box_close();
        } else if ((pressed & J_LEFT) && menu_sel > 0) {
            menu_sel--;
            menu_draw();
        } else if ((pressed & J_RIGHT) && menu_sel + 1 < gift_n) {
            menu_sel++;
            menu_draw();
        } else if (pressed & J_A) {
            uint8_t d = gift_give(menu_sel);
            ui_mode = M_PLAY;
            box_close();
            dialog_open(d);
        }
        return;
    }
    if (pressed & J_B) {
        ui_mode = M_PLAY;
        box_close();
    } else if (pressed & J_UP) {
        if (menu_sel > 0) {
            menu_sel--;
            menu_draw();
        }
    } else if (pressed & J_DOWN) {
        if (menu_sel < 1) {
            menu_sel++;
            menu_draw();
        }
    } else if (pressed & J_A) {
        menu_action();
    }
}
/* ====================================================================== talking and looking */

static void talk_inner(npc_t *n);

/* the counter in the store and the desk in the Library talk to whoever stands behind them */
static uint8_t talk_role(uint8_t role) {
    uint8_t i;
    for (i = 0; i < nnpc; i++) {
        if (npcs[i].role == role) {
            talk_npc(&npcs[i]);
            return 255;
        }
    }
    if (role == R_LIB) {
        dialog_open(DLG_LIB_HELLO);
        after_dialog = 6;
        return 255;
    }
    menu_request = MENU_SHOP;
    return SECTION_MENU;
}

void talk_npc(npc_t *n) BANKED {
    uint8_t who = friend_index(n->role), ev = 255;
    n->dir = (uint8_t)(hx < n->x ? DIR_LEFT : DIR_RIGHT);
    n->moving = 0;
    n->timer = 60;
    if (who != 255) {
        gift_who = who;
        if (who >= 4 && (talk_mask & (1 << who)) && !(gift_mask & (1 << who)) && friend_wants(who)) {
            /* a second chat, carrying something they like, is a chance to give a gift */
            dialog_open(DLG_GIFT_OFFER);
            after_dialog = 4;
            return;
        }
        ev = friend_talk(who);
    }
    if (ev != 255) {
        dialog_open(ev);
        after_dialog = 4;
        return;
    }
    if (who != 255 && choice_due(who)) {
        menu_open(MENU_CHOICE);
        return;
    }
    talk_inner(n);
    if (who != 255 && !after_dialog) {
        after_dialog = 4;
    }
}

static void talk_inner(npc_t *n) {
    switch (n->role) {
    case R_PEARL:
        if (pearl_talks == 0) {
            dialog_open(DLG_PEARL_INTRO);
        } else if (pearl_talks & 1) {
            dialog_open((uint8_t)(DLG_SEA_P0 + cal_season()));
        } else {
            dialog_open((uint8_t)(DLG_PEARL_T1 + (pearl_talks - 1) % 7));
        }
        pearl_talks++;
        break;
    case R_LIB:
        dialog_open((day & 1) ? (uint8_t)(DLG_SEA_I0 + cal_season()) : DLG_LIB_HELLO);
        after_dialog = 6;
        break;
    case R_SHOP:
        dialog_open((day & 1) ? (uint8_t)(DLG_SEA_H0 + cal_season()) : DLG_HOBBS_HELLO);
        after_dialog = 1;
        break;
    case R_DAISY:
        if (quest[0] == 0) {
            quest[0] = 1;
            dialog_open(DLG_DAISY_ASK);
        } else if (quest[0] == 2 && crew_can_hire(0)) {
            dialog_open(DLG_DAISY_HIRE);
            after_dialog = 2;
        } else if (crew_hired[0] && quest[0] == 2) {
            dialog_open(DLG_DAISY_C_HAPPY);
        } else if (quest[0] == 1 && crops[CUKE] >= 3) {
            crops[CUKE] -= 3;
            gold_add(12);
            quest[0] = 2;
            dialog_open(DLG_DAISY_DONE);
        } else {
            dialog_open(quest[0] == 1 ? DLG_DAISY_WAIT : ((day & 1) ? DLG_DAISY_AFTER : (uint8_t)(DLG_SEA_D0 + cal_season())));
        }
        break;
    case R_WENDELL:
        if (quest[1] == 0) {
            quest[1] = 1;
            dialog_open(DLG_WENDELL_ASK);
        } else if (quest[1] == 2 && crew_can_hire(1)) {
            dialog_open(DLG_WENDELL_HIRE);
            after_dialog = 3;
        } else if (crew_hired[1] && quest[1] == 2) {
            dialog_open(DLG_WENDELL_C_HAPPY);
        } else if (quest[1] == 1 && crops[CORN] >= 4) {
            crops[CORN] -= 4;
            gold_add(15);
            quest[1] = 2;
            dialog_open(DLG_WENDELL_DONE);
        } else {
            dialog_open(quest[1] == 1 ? DLG_WENDELL_WAIT : ((day & 1) ? DLG_WENDELL_AFTER : (uint8_t)(DLG_SEA_W0 + cal_season())));
        }
        break;
    case R_CREW0:
    case R_CREW1:
        {
            uint8_t who = (uint8_t)(n->role - R_CREW0), m = crew_mood(who);
            dialog_open((uint8_t)((who ? DLG_WENDELL_C_HAPPY : DLG_DAISY_C_HAPPY) + (m == 2 ? 0 : (m == 1 ? 1 : 2))));
        }
        break;
    default:
        dialog_open((gus_talks & 1) ? (uint8_t)(DLG_SEA_G0 + cal_season()) : (uint8_t)(DLG_GUS_T1 + gus_talks / 2 % 5));
        gus_talks++;
        break;
    }
}

/* returns a section to switch to, or 0 */
uint8_t interact(void) BANKED {
    uint8_t i, tx, ty;
    int16_t px = (int16_t)hx + 4;
    int16_t py = (int16_t)hy + 5;
    uint8_t *h;
    npc_t *n;
    switch (hdir) {
    case DIR_LEFT: px -= 8; break;
    case DIR_RIGHT: px += 8; break;
    case DIR_UP: py -= 8; break;
    default: py += 8; break;
    }
    if (px < 0 || py < 0 || px >= 256 || py >= 256) {
        return 0;
    }
    tx = (uint8_t)(px >> 3);
    ty = (uint8_t)(py >> 3);
    for (i = 0, h = hots[0]; i < nhot; i++, h += 6) {
        if (tx >= h[0] && tx <= h[2] && ty >= h[1] && ty <= h[3]) {
            switch (h[4]) {
            case HS_ARCADE:
                needs_fun(25);
                sound_effect();
                return SECTION_BRAWLER;
            case HS_HOCKEY:
                needs_fun(25);
                sound_effect();
                return SECTION_AIR_HOCKEY;
            case HS_BED:
                menu_open(MENU_BED);
                return 255;
            case HS_HELP:
                return talk_role(R_LIB);
            case HS_BOARD:
                menu_request = MENU_BOARD;
                return SECTION_MENU;
            case HS_KITCHEN:
                menu_request = MENU_KITCHEN;
                return SECTION_MENU;
            case HS_MILL:
                mill_grind();
                return 255;
            case HS_SHOP:
                return talk_role(R_SHOP);
            default:
                dialog_open(h[5]);
                return 255;
            }
        }
    }
    if (area != AREA_FARM) {
        for (i = 0, n = npcs; i < nnpc; i++, n++) {
            if ((uint8_t)((uint8_t)px - n->x + 3) < 14 && (uint8_t)((uint8_t)py - n->y + 3) < 14) {
                talk_npc(n);
                return 255;
            }
        }
    }
    return 0;
}

uint8_t check_exits(void) BANKED {
    uint8_t i, cx = (uint8_t)((hx + 4) >> 3), cy = (uint8_t)((hy + 4) >> 3);
    uint8_t *e;
    if ((area == AREA_CAVE1 || area == AREA_CAVE2) && cy >= ah - 1 && cx >= 9 && cx <= 11) {
        mine_leave();
        return 1;
    }
    for (i = 0, e = exits[0]; i < nexit; i++, e += 8) {
        if (cx >= e[0] && cx <= e[2] && cy >= e[1] && cy <= e[3]) {
            if (e[4] == AREA_CAVE1) {
                mine_goto((uint8_t)(mine_max >= 5 ? (mine_max / 5) * 5 : 1));
                return 1;
            }
            go(e[4], e[5], e[6], e[7]);
            return 1;
        }
    }
    return 0;
}
