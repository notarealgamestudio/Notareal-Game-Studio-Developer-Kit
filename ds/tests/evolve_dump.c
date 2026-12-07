/* Reads a 48-byte CELL section, unpacks it with the engine's cell_unpack, runs evolve_from_cell and prints
 * the creature look as JSON. Used by test_evolution_handoff.js, so the editor's mapping and the DS's are
 * compared on the same cell bytes. */
#include <stdio.h>
#include "cell.h"
#include "evolve.h"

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

int main(int argc, char **argv)
{
    uint8_t buf[256], sec[CELL_SECTION_SIZE];
    CellConfig cfg;
    SporeLook look;
    int n = 0, rc;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;
    if (f) { n = (int)fread(buf, 1, sizeof buf, f); fclose(f); }
    rc = cell_unpack(&cfg, buf, n);
    evolve_from_cell(rc == CELL_OK ? &cfg.build : 0, rc == CELL_OK ? cfg.mode : 0, &look);
    (void)sec;
    printf("{\"rc\":%d,\"name\":", rc);
    js(look.name);
    printf(",\"color\":[%d,%d,%d],\"body\":%d}\n", look.color[0], look.color[1], look.color[2], look.body);
    return 0;
}
