/* Prints the built-in BMAC tables (the real bm_data.h) as JSON, and with a file argument applies that data block first.
 * kit/nrbmac.js default tables are generated from this (tools/gen_bmac_defaults.js) and test_bmac.js checks they never drift. */
#include <stdio.h>
#include <string.h>
#include "../engine/bmac64/source/bm_data.h"
#include "../engine/bmac64/source/bm_block.h"
int main(int argc, char **argv)
{
    static unsigned char buf[32768]; unsigned n = 0; int applied = 0;
    if (argc > 1) { FILE *f = fopen(argv[1], "rb"); if (f) { n = (unsigned)fread(buf, 1, sizeof buf, f); fclose(f); applied = bm_apply_block(buf, n); } }
    printf("{\"applied\":%d,\"weapons\":[", applied);
    for (int i = 0; i < W_COUNT; i++) { const WeaponDef *w = &WEAPONS[i];
        printf("%s{\"name\":\"%s\",\"dmg\":%.2f,\"rate\":%d,\"mag\":%d,\"reserve\":%d,\"spread\":%.3f,\"pellets\":%d,\"range\":%.1f,\"reload\":%d,\"burst\":%d,\"splash\":%.1f,\"splashr\":%.1f}", i ? "," : "", w->name, w->dmg, w->rate, w->mag, w->reserve, w->spread, w->pellets, w->range, w->reload, w->burst, w->splash, w->splashr); }
    printf("],\"etypes\":[");
    for (int i = 0; i < E_TYPES; i++) { const EType *e = &ETYPES[i];
        printf("%s{\"name\":\"%s\",\"hp\":%d,\"speed\":%.3f,\"range\":%.0f,\"rate\":%d,\"dmg\":%d,\"pellets\":%d,\"acc\":%.2f,\"scale\":%.2f,\"shield\":%d,\"block\":%.2f,\"panic\":%d,\"melee\":%d}", i ? "," : "", e->name, e->hp, e->speed, e->range, e->rate, e->dmg, e->pellets, e->acc, e->scale, e->shield, e->block, e->panic, e->melee); }
    printf("],\"missions\":[");
    for (int i = 0; i < 4; i++) { const MissionDef *m = &MISSIONS[i];
        printf("%s{\"name\":\"%s\",\"soldiers\":%d,\"heavies\":%d,\"snipers\":%d,\"scavs\":%d,\"vangs\":%d,\"bersks\":%d}", i ? "," : "", m->name, m->soldiers, m->heavies, m->snipers, m->scavs, m->vangs, m->bersks); }
    printf("]}\n"); return 0;
}
