#pragma bank 255
/* The Library guide: topics that open as the player discovers things.  Text lives in ROM data banks (help_data.h). */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "game.h"
#include "help_data.h"

uint8_t help_mask[4], help_seen[4], welcomed, tip_pending;

static uint8_t has(uint8_t id) {
    return (uint8_t)((help_mask[id >> 3] >> (id & 7)) & 1);
}

void help_reset(void) BANKED {
    uint8_t i;
    for (i = 0; i < 4; i++) {
        help_mask[i] = 0;
        help_seen[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        help_mask[i >> 3] |= (uint8_t)(1 << (i & 7));
        help_seen[i >> 3] |= (uint8_t)(1 << (i & 7));
    }
    help_seen[0] &= (uint8_t)~1; /* Welcome shows as new */
    welcomed = 0;
    tip_pending = 0;
}

void help_unlock(uint8_t id) BANKED {
    if (id >= HELP_TOPICS || has(id)) {
        return;
    }
    help_mask[id >> 3] |= (uint8_t)(1 << (id & 7));
    tip_pending = 1;
}

uint8_t help_count(void) BANKED {
    uint8_t i, n = 0;
    for (i = 0; i < HELP_TOPICS; i++) {
        n += has(i);
    }
    return n;
}

/* id of the n-th open topic */
uint8_t help_nth(uint8_t n) BANKED {
    uint8_t i;
    for (i = 0; i < HELP_TOPICS; i++) {
        if (has(i)) {
            if (n == 0) {
                return i;
            }
            n--;
        }
    }
    return 0;
}

uint8_t help_is_new(uint8_t id) BANKED {
    return (uint8_t)(!((help_seen[id >> 3] >> (id & 7)) & 1));
}

void help_mark_seen(uint8_t id) BANKED {
    help_seen[id >> 3] |= (uint8_t)(1 << (id & 7));
}

uint8_t help_page_count(uint8_t id) BANKED {
    return help_pages[id];
}

void help_title(uint8_t id, char *dst) BANKED {
    strcpy(dst, help_titles[id]);
}

void help_line(uint8_t id, uint8_t page, uint8_t line, char *dst) BANKED {
    uint8_t n = HELP_WIDTH;
    bk_copy(dst, help_bank[id], (uint16_t)(help_addr[id] + (uint16_t)(page * HELP_LINES + line) * HELP_WIDTH), HELP_WIDTH);
    while (n && dst[n - 1] == ' ') {
        n--;
    }
    dst[n] = 0;
}

/* called from the walking frame: open topics when the player first meets the thing */
void help_poll(void) BANKED {
    uint8_t i;
    if (area == AREA_CAVE1 || area == AREA_CAVE2) {
        help_unlock(10);
        if (mine_floor >= 2) help_unlock(11);
    } else if (area == AREA_LAKE) {
        help_unlock(12);
        help_unlock(13);
    } else if (area == AREA_MILL) {
        help_unlock(14);
        help_unlock(15);
        help_unlock(13);
    } else if (area == AREA_TRAILER) {
        help_unlock(19);
    } else if (area == AREA_STORE) {
        help_unlock(22);
    } else if (area == AREA_VILLAGE) {
        help_unlock(23);
        help_unlock(13);
    }
    for (i = 0; i < 4; i++) {
        if (friendship[i]) {
            help_unlock(17);
        }
    }
    if (choice_mask) help_unlock(18);
    for (i = 0; i < ROSTER_MAX; i++) {
        if (roster_a[i]) {
            help_unlock(16);
            help_unlock(15);
        }
    }
    if (day >= 2) help_unlock(20);
    if (day >= 3) help_unlock(26);
    for (i = 0; i < SKILLS; i++) {
        if (skill_level(i) >= 1) help_unlock(21);
    }
    if (cal_dom() >= 8) help_unlock(24);
    if (quest[0] || quest[1]) help_unlock(25);
    if (rain || weather != WX_SUN) help_unlock(27);
    if (tip_pending && !toast_busy()) {
        tip_pending = 0;
        toast(TOAST_TIP);
    }
}
