/* Host harness for the SNES basketball engine's drawing: compiles the engine's own source against host/snes.h,
 * runs one frame of draw() with the four players at kick-off, and checks the sprites it asked the console to show.
 * This is the guard for the report "the goals are in the top corners of the court" - it reads the real OAM writes.
 * cc -std=gnu99 -O1 -I ds/tests/host -o basket_snes_draw_dump ds/tests/basket_snes_draw_dump.c && ./basket_snes_draw_dump */
#include <stdio.h>
#include <stdlib.h>
#define main basket_rom_main
#include "../../snes/basket/src/main.c"
#undef main

/* the sound driver the engine links against */
char nr_driver, nr_driver_end, nr_aud0, nr_aud0_end, nr_aud1, nr_aud1_end;
char nr_font, nr_font_end, nr_logo_tiles, nr_logo_tiles_end, nr_logo_map, nr_logo_pal;
char bg_tiles, bg_tiles_end, bg_map, bg_map_end, bg_pal, obj_tiles, obj_tiles_end, obj_pal, txt_pal;
u16 snd_blocks[32], snd_qn, snd_qc[8], snd_qa[8], snd_qb[8];
void snd_boot(void) {}
void snd_flush(void) {}

static int fails;
static void check(int ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}

int main(int argc, char **argv)
{
    /* kick-off, exactly as the engine sets it up, with the ball in player 0's hands */
    X[0] = 70; X[1] = 110; X[2] = 230; X[3] = 200;
    Y[0] = 160; Y[1] = 130; Y[2] = 160; Y[3] = 130;
    { int i; for (i = 0; i < 4; i++) { Z[i] = 0; VZ[i] = 0; ST[i] = 0; MOVING[i] = 0; COOL[i] = 0; FACE[i] = i < 2 ? 0 : 1; } }
    hold = 0; me = 0; shot_on = 0; fr = 0; BX = X[0] + 8; BY = Y[0]; BZ = 12;
    host_oam_reset();
    draw();

    /* the painted court, from tools/make_basket_assets.py: floor y 96..211, sidelines x 8..247 */
    const int FLOOR_Y0 = 96, FLOOR_Y1 = 211, FLOOR_X0 = 8, FLOOR_X1 = 247;
    int hoop = 0, hoop_y = -1, hoop_l = -1, hoop_r = -1, hoop_lflip = 0, hoop_rflip = 0;
    int players = 0, shadows = 0, outside = 0, players_bad_pos = 0;
    for (int i = 0; i < host_oam_n; i++) {
        HostOam *o = &host_oam[i];
        if (!o->shown) continue;
        if (o->tile == 14) {                              /* frame 7: the hoop */
            hoop++;
            hoop_y = o->y;
            if (o->x == HX0 - 8 && !o->flip) { hoop_l = o->x; hoop_lflip = o->flip; }
            if (o->x == HX1 - 8 && o->flip) { hoop_r = o->x; hoop_rflip = o->flip; }
        }
        if (o->tile <= 8) players++;                       /* frames 0-4: tile (f&7)*2, so 0,2,4,6,8 */
        if (o->tile == 12) shadows++;                      /* frame 6: the floor shadow */
    }
    for (int i = 0; i < 4; i++) {
        int found = 0;
        for (int k = 0; k < host_oam_n; k++) {
            HostOam *o = &host_oam[k];
            if (!o->shown || o->tile > 8) continue;
            if (o->x == (u16)(X[i] - 8) && o->y == (u16)(Y[i] - 16 - Z[i])) found = 1;
        }
        if (!found) players_bad_pos++;
    }
    check(shadows >= 4, "the players cast shadows on the floor");
    /* every player and both hoops must sit inside the painted floor: the complaint was sprites in the air */
    for (int i = 0; i < host_oam_n; i++) {
        HostOam *o = &host_oam[i];
        if (!o->shown || o->tile > 14) continue;
        if (o->tile == 10) continue;                       /* the marker floats over your head */
        if (o->y < FLOOR_Y0 || o->y + 15 > FLOOR_Y1 || o->x < FLOOR_X0 || o->x + 15 > FLOOR_X1) outside++;
    }

    check(hoop == 2, "a hoop is drawn at each end of the court");
    check(hoop_l == HX0 - 8 && hoop_r == HX1 - 8, "the hoops stand on the two end lines");
    check(hoop_lflip == 0 && hoop_rflip == 1, "the right-hand hoop is mirrored");
    check(hoop_y == HFY - 7, "both hoops are on the same line, half-way down the court");
    check(hoop_y + 7 == HFY, "the rim's middle is the shooting spot (HFY), not a corner");
    check(hoop_y >= FLOOR_Y0 && hoop_y + 15 <= FLOOR_Y1, "the hoops are on the floor, not up in the air");
    check(hoop_y > 120 && hoop_y < 190, "the hoops are in the middle of the court, not at its top or bottom");
    check(players == 4, "all four players are drawn");
    check(players_bad_pos == 0, "each player's sprite stands on its own floor spot");
    check(outside == 0, "no player or hoop sprite is drawn off the painted court");
    check(hold == 0 && host_oam_n > 0, "the frame drew something at all");

    /* the court map: both keys are centred on the middle of the painted floor, mirrored */
    {
        const char *map = argc > 1 ? argv[1] : "build/bg_map.bin";
        FILE *f = fopen(map, "rb");
        if (!f) f = fopen("snes/basket/build/bg_map.bin", "rb");
        if (!f) { check(0, "the court map (build/bg_map.bin) is readable"); }
        else {
            unsigned char m[2048]; size_t got = fread(m, 1, 2048, f); fclose(f);
            check(got == 2048, "the court map is a 32x32 tile map");
            int left[2] = { -1, -1 }, right[2] = { -1, -1 }, nl = 0, nr = 0;
            for (int ty = 13; ty <= 25; ty++) {          /* between the two sidelines */
                if (m[(ty * 32 + 2) * 2] == 3 && nl < 2) left[nl++] = ty;          /* HL tile = the key's top/bottom line */
                if (m[(ty * 32 + 29) * 2] == 3 && nr < 2) right[nr++] = ty;
            }
            check(nl == 2 && nr == 2, "both keys have a top and a bottom line painted");
            check(nl == 2 && nr == 2 && left[0] == right[0] && left[1] == right[1], "the keys are level with each other");
            check(nl == 2 && (left[0] + left[1]) / 2 == (12 + 26) / 2, "the keys are centred on the middle of the floor");
        }
    }

    printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
