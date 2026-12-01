/* Host renderer for Cruise 64: runs a race with a bot, writes PPM frames. cc -std=gnu99 -O1 -Wno-misleading-indentation -I ../engine/cruise64/source cruise64_shot.c -lm
 * ./a.out stage seconds car [out.ppm] [cammode] */
#include <stdio.h>
#include <stdlib.h>
#include "render.h"
#include "crz_default.h"
static CrGame G; static Track T; static Race R;
int main(int argc, char **argv) {
    int stage = argc > 1 ? atoi(argv[1]) : 0; float secs = argc > 2 ? (float)atof(argv[2]) : 10; int car = argc > 3 ? atoi(argv[3]) : 2; const char *out = argc > 4 ? argv[4] : "/tmp/c64.ppm"; int cm = argc > 5 ? atoi(argv[5]) : 0;
    if (!crz_parse(&G, CRZ_DEF_CR64, sizeof CRZ_DEF_CR64, CRZ_DEF_CRST, sizeof CRZ_DEF_CRST)) return 1;
    race_init(&R, &G, &T, stage, car, 0, 1, 99); art_build(R.st); int hp = race_human(&R);
    for (float t = 0; t < secs; t += 1 / 30.0f) { Drive d; ai_drive(&R, hp, &d, 1 / 30.0f); race_step(&R, &d, 1 / 30.0f); race_step(&R, &d, 1 / 30.0f); if (t > 0.5f && t < 1) { } cam_update(&R, cm, 1 / 30.0f); }
    render_frame(&R, cm, 1 / 30.0f); hud(&R, 0, cm);
    FILE *f = fopen(out, "wb"); fprintf(f, "P6\n%d %d\n255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { u16 c = fb[i]; unsigned char px[3] = { (unsigned char)((c & 31) * 255 / 31), (unsigned char)(((c >> 5) & 31) * 255 / 31), (unsigned char)(((c >> 10) & 31) * 255 / 31) }; fwrite(px, 1, 3, f); }
    fclose(f); printf("frame ok stage %d t=%.1f s=%.0f v=%.0f place %d\n", stage, secs, R.r[hp].s, R.r[hp].v, R.place); return 0;
}
