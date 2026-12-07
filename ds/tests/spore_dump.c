/* Reads a SPOR section from a file, runs the engine's spore_unpack and prints the four stages as JSON.
 * Used by test_spore_rom.js, so the kit's packer and the DS reader are checked against each other. */
#include <stdio.h>
#include "spore.h"

static void js(const char *s)
{
    printf("\"");
    if (s) for (; *s; s++)
    {
        if (*s == '"' || *s == '\\') printf("\\%c", *s);
        else if ((unsigned char)*s < 32 || (unsigned char)*s > 126) printf("?");
        else putchar(*s);
    }
    printf("\"");
}
static void arr(const uint8_t *a, int n) { int i; printf("["); for (i = 0; i < n; i++) printf("%s%d", i ? "," : "", a[i]); printf("]"); }

int main(int argc, char **argv)
{
    static uint8_t buf[128 * 1024];
    SporeWorld w;
    int n = 0, s, p, c, o, rc;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    if (f) { n = (int)fread(buf, 1, sizeof buf, f); fclose(f); }
    rc = spore_unpack(&w, buf, n);
    printf("{\"rc\":%d,\"stages\":[", rc);
    for (s = 0; s < SPORE_STAGES; s++)
    {
        const SporeStage *st = &w.stage[s];
        printf("%s{\"number\":%d,\"name\":", s ? "," : "", st->number); js(st->name);
        printf(",\"player\":"); js(st->player);
        printf(",\"theme\":%d,\"body\":%d,\"goal\":%d,\"start\":%d,\"playerColor\":[%d,%d,%d],\"playerBody\":%d,\"color\":", st->theme, st->body, st->goal, st->start,
               st->player_color[0], st->player_color[1], st->player_color[2], st->player_body);
        arr(st->color, 3);
        printf(",\"places\":[");
        for (p = 0; p < st->nplaces; p++)
        {
            const SporePlace *pl = &st->place[p];
            printf("%s{\"name\":", p ? "," : ""); js(pl->name);
            printf(",\"x\":%d,\"y\":%d,\"kind\":%d,\"locked\":%d,\"links\":", pl->x, pl->y, pl->kind, pl->locked);
            arr(pl->links, pl->nlinks);
            printf("}");
        }
        printf("],\"contacts\":[");
        for (c = 0; c < st->ncontacts; c++)
        {
            const SporeContact *ct = &st->contact[c];
            printf("%s{\"name\":", c ? "," : ""); js(ct->name);
            printf(",\"species\":"); js(ct->species);
            printf(",\"greeting\":"); js(ct->greeting);
            printf(",\"body\":%d,\"node\":%d,\"trust\":%d,\"allyAt\":%d,\"nopts\":%d,\"color\":", ct->body, ct->node, ct->trust, ct->allyAt, ct->nopts);
            arr(ct->color, 3);
            printf(",\"options\":[");
            for (o = 0; o < ct->nopts; o++)
            {
                const SporeOption *op = &ct->opt[o];
                printf("%s{\"label\":", o ? "," : ""); js(op->label);
                printf(",\"response\":"); js(op->response);
                printf(",\"trust\":%d,\"ally\":%d,\"end\":%d,\"unlock\":%d}", op->trust, op->ally, op->end, op->unlock);
            }
            printf("]}");
        }
        printf("]}");
    }
    printf("]}\n");
    return 0;
}
