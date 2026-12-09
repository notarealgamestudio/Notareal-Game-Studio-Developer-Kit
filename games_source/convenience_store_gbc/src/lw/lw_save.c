/* Sessions: battery-backed saves in cartridge RAM (MBC5 + RAM + battery, 8 KB).
 *
 *   0xA000  header: "CSTR", version, last slot, text speed, music, sfx
 *   0xA100  slot 0 copy A, 0xA200 slot 0 copy B, 0xA300 slot 1 A, ... (3 slots, 2 copies each)
 * Each copy: seq (1), checksum (2), payload. Writes go to the older copy and then bump seq, so losing power
 * mid-save never destroys the last good Session. A copy whose checksum fails is ignored.
 */
#pragma bank 255
#include <gb/gb.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "rt/rt.h"
#include "shared/life.h"
#include "shared/sound.h"

#ifdef HOST
#include <stdlib.h>
extern uint8_t host_sram[];
#define SRAM host_sram
#else
#define SRAM ((volatile uint8_t *)0xA000)   /* volatile: SDCC 4.4 dropped an address load in a run of SRAM[n] stores */
#endif

#define SV_VERSION 5
#define SV_MAGIC 0x5A
#define SLOT_BASE 0x100
#define COPY_SIZE 0x100

game_state_t gs;
settings_t settings;

typedef struct {
    uint8_t seq;
    uint16_t sum;
    uint8_t magic;
    game_state_t g;
    life_t life;
    uint8_t stage, kills;
    uint8_t ret_map, ret_x, ret_y, active;
} sv_copy_t;

static sv_copy_t buf;

static uint16_t checksum(const uint8_t *p, uint16_t n) {
    uint16_t s = 0x1234;
    while (n--) {
        s = (uint16_t)((s << 1) | (s >> 15));
        s ^= *p++;
    }
    return s;
}

static uint8_t *copy_at(uint8_t slot, uint8_t b) { return SRAM + SLOT_BASE + (uint16_t)slot * 2 * COPY_SIZE + (b ? COPY_SIZE : 0); }

/* everything from magic onwards is covered by the checksum (offsetof: no assumptions about padding) */
#define PAYLOAD(c) (((uint8_t *)(c)) + offsetof(sv_copy_t, magic))
#define PAYLOAD_SIZE (sizeof(sv_copy_t) - offsetof(sv_copy_t, magic))

/* reads copy b of slot into buf; returns 1 if it is valid */
static uint8_t read_copy(uint8_t slot, uint8_t b) {
    memcpy(&buf, copy_at(slot, b), sizeof(buf));
    return (uint8_t)(buf.magic == SV_MAGIC && buf.sum == checksum(PAYLOAD(&buf), PAYLOAD_SIZE));
}

/* returns 0 = empty/corrupt, otherwise 1 + index of the newest valid copy (and leaves it in buf) */
static uint8_t newest(uint8_t slot) {
    uint8_t a, b, sa;
    b = read_copy(slot, 1);
    sa = buf.seq;
    a = read_copy(slot, 0);
    if (a && b) {
        if ((uint8_t)(sa - buf.seq) < 128 && sa != buf.seq) {
            read_copy(slot, 1);
            return 2;
        }
        return 1;
    }
    if (a) return 1;
    if (b) {
        read_copy(slot, 1);
        return 2;
    }
    return 0;
}

/* "CSTR", version, no last slot, text speed normal, music on, sfx on */
static const uint8_t fresh_header[9] = {'C', 'S', 'T', 'R', SV_VERSION, 0xFF, 1, 1, 1};

/* v4 -> v5: the v5 fields were appended to game_state_t, so each valid v4 copy shifts its life/tail bytes up
 * and zero-fills the new fields. Copies that fail the old checksum are left alone (they stay invalid). */
#define OLD_G ((uint16_t)offsetof(game_state_t, place_tag))
#define NEW_G ((uint16_t)sizeof(game_state_t))
#define REST ((uint16_t)(sizeof(sv_copy_t) - offsetof(sv_copy_t, life)))
#define G_AT ((uint16_t)offsetof(sv_copy_t, g))
static void migrate4(void) {
    uint8_t k;
    uint8_t *p;
    uint16_t s;
    for (k = 0; k < 6; k++) {
        p = (uint8_t *)SRAM + SLOT_BASE + (uint16_t)k * COPY_SIZE;
        s = checksum(p + offsetof(sv_copy_t, magic), (uint16_t)(G_AT - offsetof(sv_copy_t, magic) + OLD_G + REST));
        if (memcmp(p + offsetof(sv_copy_t, sum), &s, 2)) continue;
        memmove(p + G_AT + NEW_G, p + G_AT + OLD_G, REST);
        memset(p + G_AT + OLD_G, 0, NEW_G - OLD_G);
        s = checksum(PAYLOAD(p), PAYLOAD_SIZE);
        memcpy(p + offsetof(sv_copy_t, sum), &s, 2);
    }
}

void sv_init(void) BANKED {
    uint8_t i;
    ENABLE_RAM;
    SWITCH_RAM(0);
    if (SRAM[0] == 'C' && SRAM[1] == 'S' && SRAM[2] == 'T' && SRAM[3] == 'R' && SRAM[4] == 4) {
        migrate4();
        memcpy((uint8_t *)SRAM + 4, fresh_header + 4, 1);   /* not a plain store: SDCC 4.4 drops the address */
    }
    if (SRAM[0] != 'C' || SRAM[1] != 'S' || SRAM[2] != 'T' || SRAM[3] != 'R' || SRAM[4] != SV_VERSION) {
        /* written from a table: SDCC 4.4's peephole pass dropped the address load for SRAM[4] when these were
         * separate stores, so the header never matched and every boot wiped the Sessions */
        memset((uint8_t *)SRAM, 0, 0x100 + 6 * COPY_SIZE);
        for (i = 0; i < 9; i++) SRAM[i] = fresh_header[i];
    }
    settings.last_slot = SRAM[5];
    settings.text_speed = SRAM[6];
    settings.music = SRAM[7];
    settings.sfx = SRAM[8];
    DISABLE_RAM;
#ifdef HOST
    if (getenv("LW_TEXT")) settings.text_speed = (uint8_t)atoi(getenv("LW_TEXT"));
#endif
    sound_music_on = settings.music;
    sound_sfx_on = settings.sfx;
}

/* endings seen (bit per ending; 0x80 = the secret one), kept in the header so they survive new games: the Archive */
void sv_mark_ending(uint8_t bits) BANKED {
    ENABLE_RAM;
    SRAM[9] |= bits;
    DISABLE_RAM;
}

uint8_t sv_endings(void) BANKED {
    uint8_t v;
    ENABLE_RAM;
    v = SRAM[9];
    DISABLE_RAM;
    return v;
}

void sv_settings_store(void) BANKED {
    ENABLE_RAM;
    SRAM[5] = settings.last_slot;
    SRAM[6] = settings.text_speed;
    SRAM[7] = settings.music;
    SRAM[8] = settings.sfx;
    DISABLE_RAM;
    sound_music_on = settings.music;
    sound_sfx_on = settings.sfx;
}

uint8_t sv_peek(uint8_t slot, slot_info_t *info) BANKED {
    uint8_t ok;
    ENABLE_RAM;
    ok = newest(slot);
    DISABLE_RAM;
    if (!ok) return 0;
    info->chapter = buf.g.chapter;
    info->hours = (uint8_t)(buf.g.play_min / 60);
    info->minutes = (uint8_t)(buf.g.play_min % 60);
    info->cash = buf.life.money;
    info->map = buf.active ? buf.ret_map : 0xFF;
    info->reality = buf.g.reality;
    info->watched = buf.g.watched;
    return 1;
}

uint8_t sv_save(uint8_t slot) BANKED {
    uint8_t which, seq = 0;
    if (slot >= 3) return 0;
    ENABLE_RAM;
    which = newest(slot);
    if (which) seq = (uint8_t)(buf.seq + 1);
    /* write over the older copy (or copy A when the slot is empty) */
    which = which == 1 ? 1 : 0;
    memset(&buf, 0, sizeof(buf));
    buf.seq = seq;
    buf.magic = SV_MAGIC;
    buf.g = gs;
    buf.life = life;
    buf.stage = story_stage;
    buf.kills = rt_stats.kills;
    buf.ret_map = world_return_map;
    buf.ret_x = world_return_x;
    buf.ret_y = world_return_y;
    buf.active = world_active;
    buf.sum = checksum(PAYLOAD(&buf), PAYLOAD_SIZE);
    memcpy(copy_at(slot, which), &buf, sizeof(buf));
    SRAM[5] = slot;
    DISABLE_RAM;
    settings.last_slot = slot;
    gs.slot = slot;
    return 1;
}

uint8_t sv_load(uint8_t slot) BANKED {
    uint8_t ok;
    ENABLE_RAM;
    ok = newest(slot);
    if (ok) SRAM[5] = slot;
    DISABLE_RAM;
    if (!ok) return 0;
    gs = buf.g;
    life = buf.life;
    story_stage = buf.stage;
    rt_stats.kills = buf.kills;
    world_return_map = buf.ret_map;
    world_return_x = buf.ret_x;
    world_return_y = buf.ret_y;
    world_active = buf.active;
    gs.slot = slot;
    settings.last_slot = slot;
    return 1;
}

void sv_erase(uint8_t slot) BANKED {
    ENABLE_RAM;
    memset(copy_at(slot, 0), 0, 2 * COPY_SIZE);
    if (SRAM[5] == slot) SRAM[5] = 0xFF;
    DISABLE_RAM;
    if (settings.last_slot == slot) settings.last_slot = 0xFF;
}

/* a fresh game: v1 defaults plus the v2 meters */
void sv_new_game(uint8_t slot) BANKED {
    memset(&gs, 0, sizeof(gs));
    gs.slot = slot;
    gs.reality = 70;
    life.ready = 0;
    life_init();
    story_stage = 0;
    rt_stats.kills = 0;
    world_place(MAP_LAKEWOOD, SPOT_LAKEWOOD_STORE_DOOR_X, SPOT_LAKEWOOD_STORE_DOOR_Y + 1);
    world_active = 0;
}

/* chapter transitions and mission checkpoints */
void sv_autosave(void) BANKED {
    if (gs.slot < 3 && sv_save(gs.slot)) {
        strcpy(ui_text, "SAVED");
        ui_hud_msg();
    }
}

/* called once per frame while playing */
void sv_clock(void) BANKED {
    if (++gs.play_frames >= 60) {
        gs.play_frames = 0;
        if (++gs.play_sec >= 60) {
            gs.play_sec = 0;
            if (gs.play_min < 59999) gs.play_min++;
            if (gs.probation) gs.probation--;
            items_minute();        /* the garden, the day of the week */
        }
        if (FLAG(F_WALLET)) ch11_second();    /* the coin ticker */
    }
}
