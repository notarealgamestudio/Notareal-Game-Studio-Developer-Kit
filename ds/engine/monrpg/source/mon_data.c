/* mon_data.c - the cartridge's game-data block.
 *
 * The studio finds the "NRGDATA1" signature, checks the capacity that follows it and writes a whole new
 * game over the zeros: 151 species, eight towns, sixteen routes, four hidden areas, the gates, the
 * trainers, the items and the story. Nothing here needs rebuilding when a user changes the game.
 * 98304 bytes (96 KB) is the ceiling for this engine; the shipped content uses about 14 KB.
 */
#include "mon.h"
const u8 NRD[98304] __attribute__((aligned(16))) = {
    'N', 'R', 'G', 'D', 'A', 'T', 'A', '1',
    0x00, 0x80, 0x01, 0x00,     /* capacity 98304 */
    0, 0, 0, 0,                 /* used: nothing until the studio patches a game */
    0, 0, 0, 0                  /* no sections yet */
};
