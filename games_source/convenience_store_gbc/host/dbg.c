#include <stdio.h>
#include "lw/lw.h"
#include "shared/life.h"
void dbg_dump(void) {
    int y, x;
    printf("hero %u,%u map %u (%ux%u) chapter %u reality %u flags %02x %02x %02x %02x money %u stage %u\n", hero_x, hero_y, map_id, map_w, map_h, gs.chapter, gs.reality, gs.flags[0], gs.flags[1], gs.flags[2], gs.flags[3], life.money, story_stage);
    { int i; for (i = 0; i < ACTORS; i++) printf("  a%d kind %u x %u y %u dir %u speed %u talk %u\n", i, actors[i].kind, actors[i].x, actors[i].y, actors[i].dir, actors[i].speed, actors[i].talk); }
    return;
    for (y = 0; y < map_h && y < 12; y++) { for (x = 0; x < map_w && x < 12; x++) printf("%3d", far_cell(x, y)); printf("\n"); }
}
