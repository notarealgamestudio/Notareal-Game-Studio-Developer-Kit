#pragma bank 255
/*
 * Saving to the cartridge battery (8 KB of SRAM).  Two slots are written alternately so a power cut in the
 * middle of a save can never destroy the previous one.  What is saved is a table of (pointer, length) pairs
 * followed by the Breeding Book, so adding something to the save is one line.
 */
#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "game.h"
#include "shared/farm_animals.h"

#define SRAM ((volatile uint8_t *)0xA000)
#define SLOT_SIZE 0x400
#define HDR 8
#define VERSION 1

typedef struct {
    void *p;
    uint8_t n;
} entry_t;

static const entry_t table[] = {
    {plot, PLOTS}, {crops, CROPS}, {seeds, CROPS}, {items, ITEMS}, {&gp_happy, 1}, {&hen_happy, 1},
    {&gold, 2}, {&earned, 2}, {&day, 1}, {&hour, 1}, {&minute, 1}, {&rain, 1}, {&energy, 1}, {&tool, 1},
    {&harvested, 1}, {mine_cleared, MINE_MAX * 3}, {&mine_max, 1}, {xp, SKILLS * 2}, {&weather, 1}, {&energy_cap, 1}, {crew_hired, 2}, {crew_task, 2}, {crew_need, 6}, {crew_unpaid, 2}, {&furn, 1}, {quest, 2}, {&pearl_talks, 1}, {&gus_talks, 1}, {&volume, 1}, {&mill_pig, 1}, {&mill_calm, 1}, {&pig_dex, 2}, {&pig_feral, 2}, {&home_pigs, 1}, {&mill_gift, 1}, {friendship, 6}, {bq_e, 3}, {bq_n, 3}, {&bq_done, 1}, {&ribbons, 1}, {&fair_day, 1}, {tool_lv, TOOLS}, {roster_nm, ROSTER_MAX}, {&hunger, 1}, {&fun, 1}, {&whim, 1}, {&whim_ok, 1}, {asp_tier, 3}, {&jar_kind, 1}, {&jar_days, 1}, {&choice_mask, 1}, {&story, 2}, {roster_a, ROSTER_MAX}, {roster_b, ROSTER_MAX}, {&preg_a, 1}, {&preg_b, 1}, {&preg_days, 1}, {&forage_got, 2}, {&event_mask, 1}, {help_mask, 4}, {help_seen, 4}, {&welcomed, 1}, {lore_ch, 6},
};

static uint8_t buf[SLOT_SIZE - HDR];

static uint16_t checksum(const uint8_t *d, uint16_t n) {
    uint16_t s = 0x4D48u;
    while (n--) {
        s = (uint16_t)((s << 1) | (s >> 15));
        s = (uint16_t)(s + *d++);
    }
    return s;
}

/* returns the counter of a valid slot, or -1 */
static int16_t slot_counter(uint8_t slot) {
    volatile uint8_t *s = SRAM + (uint16_t)slot * SLOT_SIZE;
    uint16_t len, i;
    int16_t r = -1;
    ENABLE_RAM;
    if (s[0] == 'M' && s[1] == 'H' && s[2] == VERSION) {
        len = (uint16_t)(s[4] | ((uint16_t)s[5] << 8));
        if (len <= sizeof(buf)) {
            for (i = 0; i < len; i++) {
                buf[i] = s[HDR + i];
            }
            if (checksum(buf, len) == (uint16_t)(s[6] | ((uint16_t)s[7] << 8))) {
                r = s[3];
            }
        }
    }
    DISABLE_RAM;
    return r;
}

static uint8_t newest(void) {
    int16_t a = slot_counter(0), b = slot_counter(1);
    if (a < 0 && b < 0) {
        return 255;
    }
    if (a < 0) return 1;
    if (b < 0) return 0;
    return (uint8_t)((uint8_t)(a - b) < 128 ? 0 : 1);
}

uint8_t save_exists(void) BANKED {
    return newest() != 255;
}

uint8_t save_game(void) BANKED {
    uint8_t i, slot, ctr = 1, *d = buf;
    uint16_t len, n;
    volatile uint8_t *s;
    int16_t c;
    slot = newest();
    if (slot == 255) {
        slot = 0;
    } else {
        c = slot_counter(slot);
        ctr = (uint8_t)(c + 1);
        slot ^= 1;
    }
    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        memcpy(d, table[i].p, table[i].n);
        d += table[i].n;
    }
    d += farm_animals_export(d) ;
    len = (uint16_t)(d - buf);
    if (len > sizeof(buf)) {
        return 0;
    }
    s = SRAM + (uint16_t)slot * SLOT_SIZE;
    ENABLE_RAM;
    s[0] = 0;
    for (n = 0; n < len; n++) {
        s[HDR + n] = buf[n];
    }
    n = checksum(buf, len);
    s[2] = VERSION;
    s[3] = ctr;
    s[4] = (uint8_t)len;
    s[5] = (uint8_t)(len >> 8);
    s[6] = (uint8_t)n;
    s[7] = (uint8_t)(n >> 8);
    s[1] = 'H';
    s[0] = 'M';
    DISABLE_RAM;
    return 1;
}

uint8_t save_load(void) BANKED {
    uint8_t slot = newest(), i, *d = buf;
    volatile uint8_t *s;
    uint16_t len, k;
    if (slot == 255) {
        return 0;
    }
    seed();
    s = SRAM + (uint16_t)slot * SLOT_SIZE;
    ENABLE_RAM;
    len = (uint16_t)(s[4] | ((uint16_t)s[5] << 8));
    for (k = 0; k < len; k++) {
        buf[k] = s[HDR + k];
    }
    DISABLE_RAM;
    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        memcpy(table[i].p, d, table[i].n);
        d += table[i].n;
    }
    farm_animals_import(d);
    music_volume(volume);
    hud_dirty = 0xFF;
    light_calc();
    return 1;
}
