/* Host tests for the Stage I -> Stage II creature mapping (engine/godsim/source/evolve.c).
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/godsim/source ds/engine/godsim/source/cell.c
 *            ds/engine/godsim/source/evolve.c ds/tests/test_evolve_c.c -o /tmp/t_evolve
 */
#include <stdio.h>
#include <string.h>
#include "evolve.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }

int main(void)
{
    CellBuild b;
    SporeLook look;
    int i;

    ck("the eight cell colours are carried to the creature", CELL_PALETTE == 8);
    ck("PALE is the kit's first colour", CELL_COLORS[0][0] == 214 && CELL_COLORS[0][1] == 232 && CELL_COLORS[0][2] == 220);
    ck("INK is the kit's seventh colour", CELL_COLORS[6][0] == 28 && CELL_COLORS[6][1] == 30 && CELL_COLORS[6][2] == 44);

    /* the default cell: flagellum + filter, pale, no weapon or sensor */
    cell_build_default(&b);
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("the default cell's name is carried", !strcmp(look.name, "FIRST SPARK"));
    ck("the default cell stays a quadruped", look.body == 2);
    ck("the default cell's colour is PALE", look.color[0] == 214 && look.color[1] == 232 && look.color[2] == 220);

    /* a build with one part from each deciding group */
    for (i = 0; i < 5; i++)
    {
        static const char *heavy[5] = { "jaw", "toxin", "shock", "shell", "spikes" };
        cell_build_default(&b);
        b.n = 2; b.id[0] = (uint8_t)cell_part_index("flagellum"); b.id[1] = (uint8_t)cell_part_index(heavy[i]);
        evolve_from_cell(&b, CELL_MODE_CELL, &look);
        ck("a hunter or armoured cell walks out as a brute", look.body == 1);
    }
    for (i = 0; i < 2; i++)
    {
        static const char *sense[2] = { "antenna", "eyespot" };
        cell_build_default(&b);
        b.n = 2; b.id[0] = (uint8_t)cell_part_index("filter"); b.id[1] = (uint8_t)cell_part_index(sense[i]);
        evolve_from_cell(&b, CELL_MODE_CELL, &look);
        ck("a sensing cell without a weapon walks out as a bird", look.body == 3);
    }
    cell_build_default(&b);
    b.n = 3; b.id[0] = (uint8_t)cell_part_index("cilia"); b.id[1] = (uint8_t)cell_part_index("filter"); b.id[2] = (uint8_t)cell_part_index("frill");
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("a swimmer with no hunter parts stays a quadruped", look.body == 2);

    /* a weapon beats a sensor: the brute check runs first */
    cell_build_default(&b);
    b.n = 3; b.id[0] = (uint8_t)cell_part_index("antenna"); b.id[1] = (uint8_t)cell_part_index("jaw"); b.id[2] = (uint8_t)cell_part_index("filter");
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("a jaw wins over an antenna", look.body == 1);

    /* name and palette edge cases */
    cell_build_default(&b);
    strcpy(b.name, "TIDEPOOL TYRANN"); b.color = 7;
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("a name at the cell's limit is carried whole and terminated", strlen(look.name) == SPORE_PLAYER_NAME - 1 && !strcmp(look.name, "TIDEPOOL TYRANN"));
    ck("BLOOD is carried", look.color[0] == 206 && look.color[1] == 72 && look.color[2] == 84);
    b.color = 200;
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("an unknown colour falls back to PALE rather than reading past the table", look.color[0] == 214 && look.color[1] == 232);
    b.name[0] = 0;
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    ck("a nameless cell still names the creature", !strcmp(look.name, "YOU"));

    evolve_from_cell(0, CELL_MODE_CELL, &look);
    ck("no cell is a safe default", !strcmp(look.name, "YOU") && look.body == 2 && look.color[0] == 214);
    evolve_from_cell(&b, CELL_MODE_CELL, 0);
    ck("a null output is ignored", 1);

    /* the mapping only reads parts, never the part positions */
    cell_build_default(&b);
    b.n = 2; b.id[0] = (uint8_t)cell_part_index("flagellum"); b.id[1] = (uint8_t)cell_part_index("jaw");
    evolve_from_cell(&b, CELL_MODE_CELL, &look);
    { SporeLook other; b.n = 1; b.id[0] = (uint8_t)cell_part_index("frill");     evolve_from_cell(&b, CELL_MODE_CELL, &other);
      ck("the body follows the parts, not their order", look.body == 1 && other.body == 2); }

    /* a Stage I humanoid run already grew a body: it walks out on two legs */
    cell_build_default(&b); strcpy(b.name, "HUMAN SPERM"); b.n = 1; b.id[0] = (uint8_t)cell_part_index("flagellum");
    evolve_from_cell(&b, CELL_MODE_HUMANOID, &look);
    ck("a humanoid run walks out as a biped", look.body == 0 && !strcmp(look.name, "HUMAN SPERM"));
    evolve_from_cell(&b, CELL_MODE_NUDIBRANCH, &look);
    ck("a nudibranch keeps the part-based body plan", look.body == 2);

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
