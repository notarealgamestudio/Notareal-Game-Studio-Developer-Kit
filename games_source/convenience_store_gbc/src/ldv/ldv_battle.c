/* Last Daydream V: the battle screen (Final Fantasy style: pick every command, then the round plays out).
 * Rules come from ldv_rules.c (FF1 hit/damage model, FF IV/VI-style boss scripts).
 * Screen: monsters on the left over a backdrop (BG rows 0-9), the party in a column on the right
 * (sprites), the window from row 10: rows 0-3 messages/commands, rows 4-7 the party panel.
 */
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
#include "ldv/ldv_gfx.h"
#include "ldv/ldv_play.h"

#define WIN_ROW 10

uint8_t lb_last;
static ldv_battle_t B;
static ldv_event_t ev;
static char s[64], name[12];
static uint8_t t8;
static uint8_t ids[8];

/* ---------------------------------------------------------------- text */
static void row(uint8_t y, const char *txt) {
    strcpy(ui_text, "                    ");
    ui_win_text(0, y);
    strcpy(ui_text, txt);
    ui_win_text(1, y);
}

static void clear_top(void) {
    uint8_t y;
    strcpy(ui_text, "                    ");
    for (y = 0; y < 4; y++) ui_win_text(0, y);
}

static void tick(uint8_t n) {
    while (n--) {
        wait_vbl_done();
        sound_music(++t8);
    }
}

/* show up to 4 lines (separated by '|') and hold them for a moment (A skips) */
static void say(const char *txt, uint8_t hold) {
    uint8_t y = 0, i = 0, j;
    char l[20];
    clear_top();
    while (txt[i] && y < 4) {
        j = 0;
        while (txt[i] && txt[i] != '|' && j < 19) l[j++] = txt[i++];
        l[j] = 0;
        strcpy(ui_text, l);
        ui_win_text(1, y++);
        if (txt[i] == '|') i++;
    }
    while (hold--) {
        wait_vbl_done();
        arc_input();
        sound_music(++t8);
        if (arc_press & J_A) break;
    }
}

static void member_name(uint8_t i) {
    lm_member_name(i);
    strcpy(name, ui_text);
}

static void panel(void) {
    uint8_t i;
    ldv_member_t *m;
    for (i = 0; i < LDV_PARTY; i++) {
        m = &ldv_g.m[i];
        member_name(i);
        strcpy(s, name);
        while (strlen(s) < 9) strcat(s, " ");
        if (m->status & ST_KO) strcat(s, "  --");
        else lu_numw(s, m->hp, 4);
        strcat(s, "/");
        lu_num(s, m->mhp);
        if (m->status & ST_POISON) strcat(s, "P");
        else if (m->status & ST_SLEEP) strcat(s, "Z");
        else if (m->status & ST_MUTE) strcat(s, "M");
        row((uint8_t)(4 + i), s);
    }
}

static void draw_party(uint8_t active, uint8_t swing) {
    uint8_t i;
    for (i = 0; i < LDV_PARTY; i++) {
        uint8_t ko = (uint8_t)((ldv_g.m[i].status & ST_KO) != 0);
        lg_party(i, i == active ? 10 : 0, i == active && swing, !ko);
    }
}

/* ---------------------------------------------------------------- choosing */
static uint8_t foe_alive(uint8_t i) {
    return i < B.nfoe && B.foe[i].hp > 0;
}

/* foe target with the cursor; 255 = back */
static uint8_t pick_foe(void) {
    uint8_t sel = ldv_first_foe(&B), k, n;
    for (;;) {
        wait_vbl_done();
        arc_input();
        sound_music(++t8);
        lg_bcursor((uint8_t)(lg_foe_x(sel) - 14), (uint8_t)(lg_foe_y(sel) - 4));
        if (arc_press & (J_RIGHT | J_DOWN | J_LEFT | J_UP)) {
            uint8_t step = (arc_press & (J_RIGHT | J_DOWN)) ? 1 : 3;
            for (k = 0, n = sel; k < 4; k++) {
                n = (uint8_t)((n + step) & 3);
                if (foe_alive(n)) { sel = n; break; }
            }
        }
        if (arc_press & J_A) { lg_bcursor(0, 0); sound_effect(); return sel; }
        if (arc_press & J_B) { lg_bcursor(0, 0); return 255; }
    }
}

static uint8_t pick_ally(uint8_t allow_ko) {
    uint8_t sel = 0, k;
    (void)allow_ko;
    for (;;) {
        wait_vbl_done();
        arc_input();
        sound_music(++t8);
        lg_bcursor(112, (uint8_t)(10 + sel * 17));
        if (arc_press & J_DOWN) sel = (uint8_t)((sel + 1) & 3);
        if (arc_press & J_UP) sel = (uint8_t)((sel + 3) & 3);
        (void)k;
        if (arc_press & J_A) { lg_bcursor(0, 0); sound_effect(); return sel; }
        if (arc_press & J_B) { lg_bcursor(0, 0); return 255; }
    }
}

/* a 2-column list in the top 4 rows; items in s separated by '\n'; returns index or 255 */
static uint8_t pick_list(const char *items) {
    uint8_t n = 0, i = 0, j, sel = 0;
    char l[12];
    clear_top();
    while (items[i] && n < 8) {
        j = 0;
        while (items[i] && items[i] != '\n' && j < 9) l[j++] = items[i++];
        l[j] = 0;
        strcpy(ui_text, l);
        ui_win_text((uint8_t)(1 + (n & 1) * 10), (uint8_t)(n >> 1));
        n++;
        while (items[i] && items[i] != '\n') i++;
        if (items[i] == '\n') i++;
    }
    if (!n) return 255;
    for (;;) {
        wait_vbl_done();
        arc_input();
        sound_music(++t8);
        lg_bcursor((uint8_t)((sel & 1) * 80), (uint8_t)((WIN_ROW + (sel >> 1)) * 8));
        if ((arc_press & J_RIGHT) && sel + 1 < n) sel++;
        if ((arc_press & J_LEFT) && sel) sel--;
        if ((arc_press & J_DOWN) && sel + 2 < n) sel = (uint8_t)(sel + 2);
        if ((arc_press & J_UP) && sel >= 2) sel = (uint8_t)(sel - 2);
        if (arc_press & J_A) { lg_bcursor(0, 0); sound_effect(); return sel; }
        if (arc_press & J_B) { lg_bcursor(0, 0); return 255; }
    }
}

/* one member's command; returns 0 done, 1 = go back to the previous member */
static uint8_t command(uint8_t i) {
    uint8_t c, k, n;
    ldv_spell_t sp;
    ldv_item_t it;
    for (;;) {
        draw_party(i, 0);
        member_name(i);
        strcpy(s, "FIGHT\nMAGIC\nITEM\nRUN");
        c = pick_list(s);
        strcpy(s, name);
        row(3, s);
        if (c == 255) return 1;
        if (c == 0) {
            k = pick_foe();
            if (k == 255) continue;
            B.cmd[i] = CMD_FIGHT;
            B.ctgt[i] = k;
            return 0;
        }
        if (c == 1) {
            s[0] = 0;
            n = 0;
            for (k = 0; k < N_SPELLS && n < 8; k++) {
                if (!ldv_spell_known(&ldv_g.m[i], k)) continue;
                ldv_spell_get(k, &sp);
                strcat(s, sp.name);
                strcat(s, ldv_g.m[i].mp[sp.level - 1] ? "" : "-");
                strcat(s, "\n");
                ids[n++] = k;
            }
            if (!n) {
                say("NO MAGIC.", 40);
                continue;
            }
            k = pick_list(s);
            if (k == 255) continue;
            ldv_spell_get(ids[k], &sp);
            if (!ldv_g.m[i].mp[sp.level - 1]) {
                say("NO CHARGES LEFT|FOR THAT LEVEL.", 50);
                continue;
            }
            if (ldv_g.m[i].status & ST_MUTE) {
                say("CAN'T SPEAK!", 40);
                continue;
            }
            B.cmd[i] = CMD_MAGIC;
            B.carg[i] = ids[k];
            B.ctgt[i] = 0;
            if (sp.target == TG_FOE) {
                c = pick_foe();
                if (c == 255) continue;
                B.ctgt[i] = c;
            } else if (sp.target == TG_ALLY) {
                c = pick_ally(sp.kind == SK_RAISE);
                if (c == 255) continue;
                B.ctgt[i] = c;
            }
            return 0;
        }
        if (c == 2) {
            s[0] = 0;
            n = 0;
            for (k = 0; k < N_ITEMS && n < 8; k++) {
                if (!ldv_g.items[k]) continue;
                ldv_item_get(k, &it);
                if (it.kind > IK_RAISE) continue;            /* tents and exits are for the map */
                strcat(s, it.name);
                strcat(s, "\n");
                ids[n++] = k;
            }
            if (!n) {
                say("NO ITEMS.", 40);
                continue;
            }
            k = pick_list(s);
            if (k == 255) continue;
            c = pick_ally(1);
            if (c == 255) continue;
            B.cmd[i] = CMD_ITEM;
            B.carg[i] = ids[k];
            B.ctgt[i] = c;
            return 0;
        }
        if (B.flags & BF_NORUN) {
            say("NO ESCAPE!", 40);
            continue;
        }
        B.cmd[i] = CMD_RUN;
        return 0;
    }
}

static uint8_t choose_all(void) {
    uint8_t i = 0;
    while (i < LDV_PARTY) {
        ldv_member_t *m = &ldv_g.m[i];
        if (m->status & (ST_KO | ST_SLEEP)) {
            B.cmd[i] = CMD_NONE;
            i++;
            continue;
        }
        if (command(i)) {
            /* back to the previous member who can act */
            while (i > 0) {
                i--;
                if (!(ldv_g.m[i].status & (ST_KO | ST_SLEEP))) break;
            }
            continue;
        }
        if (B.cmd[i] == CMD_RUN) {           /* running is the whole party's turn */
            uint8_t j;
            for (j = (uint8_t)(i + 1); j < LDV_PARTY; j++) B.cmd[j] = CMD_NONE;
            break;
        }
        i++;
    }
    draw_party(255, 0);
    return 0;
}

/* ---------------------------------------------------------------- showing what happened */
static const char *const foe_act_name[14] = {
    "ATTACKS", "STRIKES TWICE", "BITES", "SLEEP GAS", "BREATHES FIRE", "ICE STORM", "LIGHTNING",
    "DRAINS LIFE", "MUTE CURSE", "HEALS", "CRUSHES", "CUT!", "GATHERS POWER...", "UNLEASHES IT!"};

static void foe_hit_fx(uint8_t j) {
    uint8_t k;
    lg_spark(lg_foe_x(j), lg_foe_y(j));
    for (k = 0; k < 3; k++) {
        lg_foe_show(j, 2);
        tick(3);
        lg_foe_show(j, 1);
        tick(3);
    }
    lg_spark(0, 0);
}

static void party_hit_fx(uint8_t i) {
    uint8_t k;
    for (k = 0; k < 4; k++) {
        lg_party(i, 0, 0, k & 1);
        move_bkg((uint8_t)(k & 1 ? 2 : 0), 0);
        tick(3);
    }
    move_bkg(0, 0);
}

static void result_line(uint8_t n, uint8_t is_foe_target) {
    uint8_t f = ev.flag[n];
    if (f & EF_MISS) strcat(s, "MISSED");
    else if (f & EF_NOEFFECT) strcat(s, "NO EFFECT");
    else if (f & EF_HEAL) { strcat(s, "+"); lu_num(s, ev.val[n]); }
    else if (f & EF_STATUS && !ev.val[n]) strcat(s, is_foe_target ? "ASLEEP" : "AFFLICTED");
    else {
        lu_num(s, ev.val[n]);
        if (f & EF_WEAK) strcat(s, " WEAK!");
        if (f & EF_RESIST) strcat(s, " RESIST");
        if (f & EF_CRIT) strcat(s, " CRIT!");
    }
}

static void show_event(void) {
    uint8_t n;
    ldv_spell_t sp;
    ldv_item_t it;
    if (ev.kind == EV_NONE || ev.kind == EV_SKIP) return;
    if (ev.kind == EV_ATTACK || ev.kind == EV_SPELL || ev.kind == EV_ITEM) {
        member_name(ev.actor);
        strcpy(s, name);
        if (ev.kind == EV_ATTACK) {
            strcat(s, " ATTACKS|");
            if (ev.arg) {
                lu_num(s, ev.arg);
                strcat(s, ev.arg > 1 ? " HITS, " : " HIT, ");
                lu_num(s, ev.val[0]);
                strcat(s, " DMG");
                if (ev.flag[0] & EF_CRIT) strcat(s, "|CRITICAL!");
            } else strcat(s, "MISSED!");
        } else if (ev.kind == EV_SPELL) {
            ldv_spell_get(ev.arg, &sp);
            strcat(s, " - ");
            strcat(s, sp.name);
            for (n = 0; n < ev.ntar && n < 3; n++) {
                strcat(s, "|");
                if (sp.target == TG_FOE || sp.target == TG_ALLFOE) strcat(s, B.mon[ev.tar[n]].name);
                else { member_name(ev.tar[n]); strcat(s, name); }
                strcat(s, " ");
                result_line(n, sp.target == TG_FOE || sp.target == TG_ALLFOE);
            }
        } else {
            ldv_item_get(ev.arg, &it);
            strcat(s, " - ");
            strcat(s, it.name);
            strcat(s, "|");
            result_line(0, 0);
        }
        draw_party(ev.actor, 1);
        tick(6);
        if (ev.kind == EV_ATTACK || (ev.kind == EV_SPELL && (sp.target == TG_FOE || sp.target == TG_ALLFOE))) {
            for (n = 0; n < ev.ntar; n++)
                if (!(ev.flag[n] & (EF_MISS | EF_NOEFFECT))) foe_hit_fx(ev.tar[n]);
        }
        sound_effect();
        say(s, 70);
        for (n = 0; n < B.nfoe; n++)
            if (B.foe[n].hp == 0) lg_foe_show(n, 0);
        draw_party(255, 0);
    } else if (ev.kind == EV_FOE_ATTACK || ev.kind == EV_FOE_SKILL) {
        strcpy(s, B.mon[ev.actor].name);
        strcat(s, "|");
        strcat(s, foe_act_name[ev.arg < 14 ? ev.arg : 0]);
        lg_foe_show(ev.actor, 2);
        tick(8);
        lg_foe_show(ev.actor, 1);
        if (ev.arg == E_QUAKE) {
            lg_flash_backdrop(1);
            tick(6);
            lg_flash_backdrop(0);
        }
        for (n = 0; n < ev.ntar && n < 2; n++) {
            strcat(s, "|");
            member_name(ev.tar[n]);
            strcat(s, name);
            strcat(s, " ");
            result_line(n, 0);
            if (!(ev.flag[n] & (EF_MISS | EF_NOEFFECT))) party_hit_fx(ev.tar[n]);
        }
        if (ev.ntar > 2) strcat(s, "|AND THE OTHERS");
        if (ev.arg == E_HEAL) {
            strcat(s, "|+");
            lu_num(s, ev.val[0]);
        }
        sound_effect();
        say(s, 70);
    } else if (ev.kind == EV_RUN) {
        say((B.flags & BF_ESCAPED) ? "THE PARTY RAN!" : "COULDN'T ESCAPE!", 60);
    } else if (ev.kind == EV_POISON) {
        member_name(ev.actor);
        strcpy(s, name);
        strcat(s, "|POISON ");
        lu_num(s, ev.val[0]);
        say(s, 40);
    }
    panel();
}

/* ---------------------------------------------------------------- the battle */
uint8_t lb_run(uint8_t form, uint8_t boss, uint8_t variant) BANKED {
    uint8_t figs[4], pals[4], jobs[4], i, k, st, lv[4];
    uint16_t exp, gold;
    DISPLAY_OFF;
    lg_hide_all();
    move_bkg(0, 0);
    ldv_battle_start(&B, form, !boss);
    for (i = 0; i < 4; i++) {
        figs[i] = i < B.nfoe ? B.mon[i].fig : 0;
        pals[i] = i < B.nfoe ? B.mon[i].pal : 0;
        jobs[i] = ldv_g.m[i].job;
    }
    lg_battle_load(figs, pals, B.nfoe, variant, jobs);
    lu_open(WIN_ROW);
    panel();
    draw_party(255, 0);
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
    sound_chime();
    strcpy(s, B.mon[0].name);
    if (B.nfoe > 1) strcat(s, " AND CO.");
    strcat(s, boss ? "|BLOCKS THE WAY!" : "|APPEARED!");
    if (B.flags & BF_AMBUSH) strcat(s, "|AMBUSH!");
    if (B.flags & BF_FIRST) strcat(s, "|FIRST STRIKE!");
    say(s, 80);
    for (;;) {
        if (B.flags & BF_AMBUSH) {
            for (i = 0; i < LDV_PARTY; i++) B.cmd[i] = CMD_NONE;
        } else {
            choose_all();
        }
        ldv_build_order(&B);
        for (k = 0; k < B.ocount; k++) {
            if (ldv_battle_state(&B) != 0) break;
            memset(&ev, 0, sizeof(ev));
            if (ldv_run_action(&B, B.order[k], &ev)) show_event();
        }
        B.flags &= (uint8_t)~(BF_AMBUSH | BF_FIRST);
        st = ldv_battle_state(&B);
        if (st) break;
        for (i = 0; i < LDV_PARTY; i++) {
            memset(&ev, 0, sizeof(ev));
            if (ldv_poison_tick(i, &ev)) show_event();
        }
        ldv_wake_tick(&B);
        ldv_foe_round_done(&B);
        st = ldv_battle_state(&B);
        if (st) break;
    }
    if (st == 1) {
        ldv_rewards(&B, &exp, &gold, lv);
        strcpy(s, "VICTORY!|EXP ");
        lu_num(s, exp);
        strcat(s, " EACH|GOLD ");
        lu_num(s, gold);
        sound_chime();
        say(s, 150);
        for (i = 0; i < LDV_PARTY; i++) {
            if (!lv[i]) continue;
            member_name(i);
            strcpy(s, name);
            strcat(s, "|IS NOW LEVEL ");
            lu_num(s, ldv_g.m[i].lv);
            sound_chime();
            panel();
            say(s, 120);
        }
    } else if (st == 2) {
        say("THE PARTY FELL...", 150);
    }
    ldv_after_battle();
    lu_close();
    lg_hide_all();
    lb_last = st;
    return st;
}
