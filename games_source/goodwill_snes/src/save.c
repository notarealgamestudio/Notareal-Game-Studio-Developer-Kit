/* Goodwill - battery save (32KB SRAM): written each night when you go to bed */
#include <snes.h>
#include <string.h>
#include "game.h"

#define MAGIC0 0x5747   /* "GW" */
#define MAGIC1 0x0002   /* save format version */

extern u8 heart_seen[NPC_COUNT];

static u16 off;
static u16 head[16];

static void io(void *p, u16 len, u16 load) {
    eng_src = (u16)p;
    eng_srcb = 0x7E;
    eng_dst = off;
    eng_len = len;
    eng_ret = load;
    eng_sram();
    off += len;
}

static void io_all(u16 load) {
    off = 0;
    io(head, sizeof(head), load);
    io(pl, sizeof(pl), load);
    io(friend_pts, NPC_COUNT, load);
    io(met, NPC_COUNT, load);
    io(heart_seen, NPC_COUNT, load);
    io(&job, sizeof(job), load);
}

u16 game_save(void) {
    head[0] = MAGIC0;
    head[1] = MAGIC1;
    head[2] = gold;
    head[3] = day;
    head[4] = season;
    head[5] = year;
    head[6] = two_player;
    io_all(0);
    return 1;
}

/* peek = 1: only say whether there is a save */
u16 game_load(u16 peek) {
    off = 0;
    io(head, sizeof(head), 1);
    if (head[0] != MAGIC0 || head[1] != MAGIC1) return 0;
    if (peek) return 1;
    io_all(1);
    gold = head[2];
    day = head[3];
    season = head[4];
    year = head[5];
    two_player = head[6];
    minutes = 0;
    return 1;
}
