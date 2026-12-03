/* Reads a CLVL section from a file, runs the engine's cellcamp_unpack and prints the resulting runtime levels as JSON. Used by test_cell_campaign.js. */
#include <stdio.h>
#include "cellcamp.h"
static void arr(const int *a, int n) { int i; printf("["); for (i = 0; i < n; i++) printf("%s%d", i ? "," : "", a[i]); printf("]"); }
static void lines(const char *const *l) { int i; printf("["); for (i = 0; l[i]; i++) printf("%s\"%s\"", i ? "," : "", l[i]); printf("]"); }
int main(int argc, char **argv)
{
    static uint8_t buf[CLVL_SIZE + 64]; int n = 0, i, rc;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    if (f) { n = (int)fread(buf, 1, sizeof buf, f); fclose(f); }
    cellcamp_init(); rc = cellcamp_unpack(buf, n);
    printf("{\"rc\":%d,\"levels\":[", rc);
    for (i = 0; i < NLEV; i++)
    {
        const CellLevel *L = &CELL_RT[i];
        printf("%s{\"name\":\"%s\",\"gm\":%d,\"plants\":%d,\"prey\":%d,\"preds\":%d,\"phpt\":%d,\"cur\":%d,\"nvent\":%d,\"nkelp\":%d,\"boss\":%d,\"bgA\":", i ? "," : "", L->name, L->gm, L->plants, L->prey, L->preds, L->phpt, L->cur, L->nvent, L->nkelp, L->boss);
        arr(L->bg_a, 3); printf(",\"bgB\":"); arr(L->bg_b, 3); printf(",\"vx\":"); arr(L->vx, 4); printf(",\"vy\":"); arr(L->vy, 4);
        printf(",\"kx\":"); arr(L->kx, 4); printf(",\"ky\":"); arr(L->ky, 4); printf(",\"intro\":"); lines(L->intro); printf(",\"outro\":"); lines(L->outro); printf("}");
    }
    printf("]}\n"); return 0;
}
