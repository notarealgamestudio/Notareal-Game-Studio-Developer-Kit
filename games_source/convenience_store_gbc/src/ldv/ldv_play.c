/* Last Daydream V: the phone game's front door - title, party creation, saves, the play loop.
 * Saves live in their own part of cartridge RAM (0xB000 + session slot * 0x200, two copies with a
 * sequence number and checksum, like the main Sessions), so the story save format is untouched.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/gen_music.h"
#include "shared/sound.h"
#include "ldv/ldv_defs.h"
#include "ldv/ldv_data.h"
#include "ldv/ldv_rules.h"
#include "ldv/ldv_ui.h"
#include "ldv/ldv_gfx.h"
#include "ldv/ldv_play.h"

#ifdef HOST
extern uint8_t host_sram[];
#define LSRAM (host_sram + 0x1000)
#else
#define LSRAM ((volatile uint8_t *)0xB000)
#endif
#define COPY 0x100
#define MAGIC0 'L'
#define MAGIC1 'D'

typedef struct {
    uint8_t m0, m1, seq;
    uint16_t sum;
    ldv_game_t g;
} lsave_t;

static lsave_t sv;
static uint8_t best_copy;
static char s[100];

static uint16_t sum_of(const uint8_t *p, uint16_t n) {
    uint16_t h = 0x4C44;
    while (n--) {
        h = (uint16_t)((h << 1) | (h >> 15));
        h ^= *p++;
    }
    return h;
}

static uint8_t slot(void) {
    return gs.slot > 2 ? 0 : gs.slot;
}

/* the newer valid copy for this session into sv; returns 0 if none */
static uint8_t read_best(void) {
    uint8_t b, best = 0xFF, bseq = 0;
    lsave_t tmp;
    ENABLE_RAM;
    SWITCH_RAM(0);
    for (b = 0; b < 2; b++) {
        memcpy(&tmp, (const uint8_t *)LSRAM + (uint16_t)slot() * 2 * COPY + b * COPY, sizeof(tmp));
        if (tmp.m0 != MAGIC0 || tmp.m1 != MAGIC1) continue;
        if (tmp.sum != sum_of((const uint8_t *)&tmp.g, sizeof(tmp.g))) continue;
        if (best == 0xFF || (uint8_t)(tmp.seq - bseq) < 128) {
            best = b;
            bseq = tmp.seq;
            memcpy(&sv, &tmp, sizeof(sv));
        }
    }
    DISABLE_RAM;
    best_copy = best;
    return best != 0xFF;
}

void lp_save(void) BANKED {
    uint8_t have = read_best(), target = have ? (uint8_t)(best_copy ^ 1) : 0;
    lsave_t cur;
    cur.m0 = MAGIC0;
    cur.m1 = MAGIC1;
    cur.seq = have ? (uint8_t)(sv.seq + 1) : 1;
    memcpy(&cur.g, &ldv_g, sizeof(ldv_g));
    cur.sum = sum_of((const uint8_t *)&cur.g, sizeof(cur.g));
    ENABLE_RAM;
    SWITCH_RAM(0);
    /* the older copy is overwritten, so losing power mid-save keeps the last good one */
    memcpy((uint8_t *)LSRAM + (uint16_t)slot() * 2 * COPY + target * COPY, &cur, sizeof(cur));
    DISABLE_RAM;
    sound_chime();
    strcpy(ui_text, "GAME SAVED.");
    lu_message();
}

void lp_game_over(void) BANKED {
    lg_hide_all();
    lu_open(0);
    strcpy(ui_text, "THE PARTY FELL.");
    lu_print(3, 6);
    strcpy(ui_text, "YOU WAKE AT THE");
    lu_print(3, 8);
    strcpy(ui_text, "LAST INN. HALF");
    lu_print(3, 9);
    strcpy(ui_text, "YOUR GOLD IS GONE.");
    lu_print(1, 10);
    lu_wait();
    lu_close();
}

static void card(uint8_t id) {
    char t[84];
    ldv_text_get(id, t);
    strcpy(ui_text, t);
    lu_message();
}

/* FF1-style party creation: pick four jobs */
static uint8_t new_party(void) {
    static const uint8_t def[4] = {J_FIGHTER, J_THIEF, J_WHITEMAGE, J_BLACKMAGE};
    uint8_t jobs[4], i, c;
    ldv_job_t j;
    for (i = 0; i < 4; i++) {
        lu_open(0);
        strcpy(ui_text, "CHOOSE YOUR PARTY");
        lu_print(1, 0);
        strcpy(s, "MEMBER ");
        lu_num(s, (uint16_t)(i + 1));
        strcat(s, " OF 4");
        strcpy(ui_text, s);
        lu_print(1, 1);
        s[0] = 0;
        for (c = 0; c < N_JOBS; c++) {
            ldv_job_get(c, &j);
            strcat(s, j.name);
            strcat(s, "\n");
        }
        strcat(s, "SUGGESTED TEAM");
        strcpy(ui_text, s);
        c = lu_menu(2, 3);
        if (c == 255) {
            if (!i) return 0;
            i = (uint8_t)(i - 2);
            continue;
        }
        if (c == N_JOBS) {
            memcpy(jobs, def, 4);
            break;
        }
        jobs[i] = c;
    }
    lu_close();
    ldv_seed((uint16_t)sys_time ^ 0x5D3A);
    ldv_new_game(jobs);
    card(0);
    card(1);
    card(2);
    return 1;
}

static uint8_t title(void) {
    uint8_t have = read_best(), c;
    lg_hide_all();
    lu_open(0);
    strcpy(ui_text, "LAST DAYDREAM V");
    lu_print(2, 3);
    strcpy(ui_text, "FOUR ORBS KEEP");
    lu_print(3, 5);
    strcpy(ui_text, "THE DREAM ON AIR.");
    lu_print(2, 6);
    strcpy(ui_text, have ? "CONTINUE\nNEW GAME\nEXIT" : "NEW GAME\nEXIT");
    c = lu_menu(2, 10);
    if (!have && c != 255) c++;
    if (c == 0) {
        memcpy(&ldv_g, &sv.g, sizeof(ldv_g));
        ldv_seed((uint16_t)sys_time ^ 0x1F2E);
        return 1;
    }
    if (c == 1) return new_party();
    return 0;
}

/* returns 1 if the Director was beaten in this session */
uint8_t ldv_play(void) BANKED {
    uint8_t r = 0, end;
    arc_screen();
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
    sound_song(SONG_TITLE);
    if (title()) {
        end = lf_run();
        if (end == LF_ENDING) {
            r = 1;
            lp_save();
        } else {
            lu_open(12);
            strcpy(ui_text, "SAVE FIRST?");
            lu_print(1, 1);
            strcpy(ui_text, "YES\nNO");
            if (lu_menu(1, 2) == 0) lp_save();
        }
    }
    lu_close();
    arc_done();
    return r;
}
