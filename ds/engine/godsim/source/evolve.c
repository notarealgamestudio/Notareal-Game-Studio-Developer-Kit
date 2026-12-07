/* evolve.c - see evolve.h. No DS headers: compiled and tested on the host. */
#include "evolve.h"
#include <string.h>

static int cell_has(const CellBuild *b, const char *part)
{
    int i = cell_part_index(part);
    return i >= 0 && cell_build_has(b, i);
}

void evolve_from_cell(const CellBuild *b, int mode, SporeLook *out)
{
    int i;
    const uint8_t *c;
    if (!out) return;
    memset(out, 0, sizeof *out);
    if (!b)
    {
        strcpy(out->name, "YOU");
        out->color[0] = CELL_COLORS[0][0]; out->color[1] = CELL_COLORS[0][1]; out->color[2] = CELL_COLORS[0][2];
        out->body = 2;                                  /* quadruped */
        return;
    }
    for (i = 0; i < SPORE_PLAYER_NAME - 1 && b->name[i]; i++) out->name[i] = b->name[i];
    if (!out->name[0]) strcpy(out->name, "YOU");
    c = CELL_COLORS[b->color < CELL_PALETTE ? b->color : 0];
    out->color[0] = c[0]; out->color[1] = c[1]; out->color[2] = c[2];
    if (mode == CELL_MODE_HUMANOID) { out->body = 0; return; }   /* the humanoid already grew a biped body */
    if (cell_has(b, "jaw") || cell_has(b, "toxin") || cell_has(b, "shock") || cell_has(b, "shell") || cell_has(b, "spikes"))
        out->body = 1;                                  /* brute */
    else if (cell_has(b, "antenna") || cell_has(b, "eyespot"))
        out->body = 3;                                  /* bird */
    else
        out->body = 2;                                  /* quadruped */
}
