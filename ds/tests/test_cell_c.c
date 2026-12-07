/* Host tests for the DS cell rules (engine/godsim/source/cell.c).
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/godsim/source ds/engine/godsim/source/cell.c ds/tests/test_cell_c.c -o /tmp/t_cell
 */
#include <stdio.h>
#include <string.h>
#include "cellcamp.h"
#include "cell.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }

int main(void) {
    CellBuild b, b2;
    CellStats st;
    CellConfig cfg, cfg2;
    uint8_t sec[CELL_SECTION_SIZE], save[CELL_SAVE_SIZE];

    /* ---- the part table ---- */
    ck("eleven parts", CELL_PART_COUNT == 11);
    ck("part ids are the kit's ids", cell_part_index("flagellum") == 0 && cell_part_index("frill") == 10 && cell_part_index("laser") == -1 && cell_part_index(0) == -1);
    ck("slots and costs match the kit", CELL_PARTS[cell_part_index("shock")].cost == 3 && CELL_PARTS[cell_part_index("shell")].cost == 2 && CELL_PARTS[cell_part_index("filter")].slot == CELL_SLOT_MOUTH);

    /* ---- default build ---- */
    cell_build_default(&b);
    ck("the default cell is valid", cell_build_valid(&b) == CELL_OK);
    ck("the default has a flagellum and a filter mouth", cell_build_has(&b, cell_part_index("flagellum")) && cell_build_has(&b, cell_part_index("filter")));
    ck("the default is named", strcmp(b.name, "FIRST SPARK") == 0);

    /* ---- validation failures ---- */
    b2 = b; b2.name[0] = 0; ck("a cell with no name is refused", cell_build_valid(&b2) == CELL_ERR_NAME);
    b2 = b; b2.n = 0; ck("a cell with no parts is refused", cell_build_valid(&b2) == CELL_ERR_PARTS);
    b2 = b; b2.n = 9; ck("nine parts is refused", cell_build_valid(&b2) == CELL_ERR_PARTS);
    b2 = b; b2.id[0] = 99; ck("an unknown part id is refused", cell_build_valid(&b2) == CELL_ERR_PART_ID);
    b2 = b; b2.color = 8; ck("an unknown colour is refused", cell_build_valid(&b2) == CELL_ERR_COLOR);
    b2 = b; b2.pattern = 4; ck("an unknown pattern is refused", cell_build_valid(&b2) == CELL_ERR_PATTERN);
    ck("a null build is refused", cell_build_valid(0) != CELL_OK);
    b2 = b; b2.color = 9; b2.pattern = 9; b2.n = 12; b2.name[0] = 0; cell_build_normalise(&b2);
    ck("normalise clamps colour, pattern, parts and name", b2.color == 0 && b2.pattern == 0 && b2.n == CELL_MAX_PARTS && b2.name[0]);

    /* ---- add / remove ---- */
    cell_build_default(&b);
    ck("a part can be added", cell_build_add(&b, cell_part_index("jaw")) && cell_build_has(&b, cell_part_index("jaw")));
    ck("a part can be removed", (cell_build_remove(&b, cell_part_index("jaw")), !cell_build_has(&b, cell_part_index("jaw"))));
    ck("removing a part that is not there is harmless", (cell_build_remove(&b, cell_part_index("shock")), b.n == 2));
    while (cell_build_add(&b, cell_part_index("frill"))) {}
    ck("the build stops at eight parts", b.n == CELL_MAX_PARTS);
    ck("an unknown part is never added", (cell_build_add(&b, 99), b.n == CELL_MAX_PARTS));

    /* ---- stats ---- */
    b.n = 0; cell_stats(&b, &st);
    ck("a bare cell has the base stats", st.speed == 90 && st.plant == 15 && st.meat == 10 && st.armor == 0 && st.parts == 0);
    b.n = 2; b.id[0] = (uint8_t)cell_part_index("flagellum"); b.id[1] = (uint8_t)cell_part_index("filter");
    cell_stats(&b, &st);
    ck("a flagellum adds speed and the filter adds plant feeding", st.speed == 145 && st.plant == 65 && st.complexity == 2);
    b.n = 1; b.id[0] = (uint8_t)cell_part_index("shell"); cell_stats(&b, &st);
    ck("a shell gives armour and takes speed", st.armor == 60 && st.speed == 70);
    ck("armour is capped at 90", (b.n = 3, b.id[0] = b.id[1] = b.id[2] = (uint8_t)cell_part_index("shell"), cell_stats(&b, &st), st.armor == 90));
    ck("speed is capped at 260", (b.n = 8, memset(b.id, cell_part_index("flagellum"), 8), cell_stats(&b, &st), st.speed <= 260));
    ck("thorns and weapons are counted", (b.n = 2, b.id[0] = (uint8_t)cell_part_index("spikes"), b.id[1] = (uint8_t)cell_part_index("toxin"), cell_stats(&b, &st), st.thorns == 1 && st.toxin == 1));

    /* ---- diet ---- */
    b.n = 2; b.id[0] = b.id[1] = (uint8_t)cell_part_index("filter"); cell_stats(&b, &st);
    ck("filter mouths make a plant eater", cell_diet(&st) == CELL_DIET_PLANT);
    b.id[0] = b.id[1] = (uint8_t)cell_part_index("jaw"); cell_stats(&b, &st);
    ck("jaws make a meat eater", cell_diet(&st) == CELL_DIET_MEAT);
    b.id[0] = (uint8_t)cell_part_index("jaw"); b.id[1] = (uint8_t)cell_part_index("filter"); cell_stats(&b, &st);
    ck("one of each is mixed", cell_diet(&st) == CELL_DIET_MIXED);

    /* ---- damage, cooldown, growth, mutations ---- */
    b.n = 1; b.id[0] = (uint8_t)cell_part_index("shell"); cell_stats(&b, &st);
    ck("a bite hurts less through a shell", cell_damage(&st, 16) == 6 && cell_damage(&st, 16) < 16);
    ck("a hit always costs at least 2", cell_damage(&st, 1) == 2 && cell_damage(&st, 0) == 2);
    ck("a weapon has a cooldown, a bare cell does not", (b.n = 1, b.id[0] = (uint8_t)cell_part_index("toxin"), cell_stats(&b, &st), cell_fire_cooldown(&st) == 90));
    ck("the electric organ is slower than the toxin", (b.id[0] = (uint8_t)cell_part_index("shock"), cell_stats(&b, &st), cell_fire_cooldown(&st) == 150));
    b.n = 0; cell_stats(&b, &st); ck("no weapon, no cooldown", cell_fire_cooldown(&st) == 0);
    ck("the cell grows with the run", cell_radius_x10(0) == 40 && cell_radius_x10(60) > 40 && cell_radius_x10(10000) == 100);
    ck("mutation gains: plant 1, prey 6, predator 4", cell_mutation_gain(CELL_GAIN_PLANT) == 1 && cell_mutation_gain(CELL_GAIN_PREY) == 6 && cell_mutation_gain(CELL_GAIN_PREDATOR) == 4);

    /* ---- the CELL section ---- */
    cell_build_default(&cfg.build);
    cfg.goal = 24; cfg.canEvolveAt = 12; cfg.plants = 14; cfg.prey = 5; cfg.predators = 3; cfg.drain = 6; cfg.mode = CELL_MODE_CELL;
    ck("packing writes the documented size", cell_pack(&cfg, sec, CELL_SECTION_SIZE) == CELL_SECTION_SIZE);
    ck("packing needs room", cell_pack(&cfg, sec, 16) == -1);
    ck("the section starts with version 1", sec[0] == 1);
    ck("unpacking returns the same config", cell_unpack(&cfg2, sec, CELL_SECTION_SIZE) == CELL_OK
        && cfg2.goal == 24 && cfg2.canEvolveAt == 12 && cfg2.plants == 14 && cfg2.build.n == 2
        && !strcmp(cfg2.build.name, "FIRST SPARK") && cfg2.build.id[0] == cell_part_index("flagellum") && cfg2.mode == CELL_MODE_CELL);
    ck("a short section is refused", cell_unpack(&cfg2, sec, 20) == -1);
    { uint8_t bad[CELL_SECTION_SIZE]; memcpy(bad, sec, CELL_SECTION_SIZE); bad[0] = 2; ck("a future section version is refused", cell_unpack(&cfg2, bad, CELL_SECTION_SIZE) == -1); }
    { uint8_t odd[CELL_SECTION_SIZE]; memcpy(odd, sec, CELL_SECTION_SIZE); odd[1] = 0; odd[8] = 0; odd[9] = 0; odd[10] = 0; odd[11] = 0; odd[4] = odd[5] = 0;
      ck("an empty section falls back to a playable one", cell_unpack(&cfg2, odd, CELL_SECTION_SIZE) == CELL_OK && cfg2.goal == 24 && cfg2.plants == 14 && cfg2.prey == 5); }

    /* ---- the exact bytes kit/nrcell.js C.pack({}) writes for the default creation ----
       Holds the same 48 bytes as the JS test, and cell_pack must reproduce them exactly, so the two layouts
       cannot drift apart without a test failing on both sides. */
    {   static const uint8_t JS_CELL[CELL_SECTION_SIZE] = { 0x01, 0x02, 0x00, 0x00, 0x18, 0x00, 0x0c, 0x00, 0x0e, 0x05, 0x03, 0x06, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x49, 0x52, 0x53, 0x54, 0x20, 0x53, 0x50, 0x41, 0x52, 0x4b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
        ck("the JS CELL section unpacks on the DS", cell_unpack(&cfg2, JS_CELL, CELL_SECTION_SIZE) == CELL_OK
            && !strcmp(cfg2.build.name, "FIRST SPARK") && cfg2.build.n == 2 && cfg2.build.color == 0 && cfg2.build.pattern == 0
            && cfg2.goal == 24 && cfg2.canEvolveAt == 12 && cfg2.plants == 14 && cfg2.prey == 5 && cfg2.predators == 3 && cfg2.drain == 6);
        ck("the JS parts are flagellum then filter", cfg2.build.id[0] == cell_part_index("flagellum") && cfg2.build.id[1] == cell_part_index("filter"));
        {   uint8_t mine[CELL_SECTION_SIZE];
            ck("the DS packs the same 48 bytes as the kit", cell_pack(&cfg2, mine, CELL_SECTION_SIZE) == CELL_SECTION_SIZE && !memcmp(mine, JS_CELL, CELL_SECTION_SIZE)); } }

    /* ---- the three Stage I modes ---- */
    ck("the three modes are named and ordered", !strcmp(cell_mode_name(CELL_MODE_CELL), "CELL") && !strcmp(cell_mode_name(CELL_MODE_HUMANOID), "HUMANOID") && !strcmp(cell_mode_name(CELL_MODE_NUDIBRANCH), "NUDIBRANCH"));
    ck("only modes 0..2 exist", cell_mode_valid(0) && cell_mode_valid(1) && cell_mode_valid(2) && !cell_mode_valid(3) && !cell_mode_valid(-1));
    { uint8_t m[CELL_SECTION_SIZE]; CellConfig mc = cfg;
      mc.mode = CELL_MODE_NUDIBRANCH;
      ck("the mode rides in the CELL section", cell_pack(&mc, m, CELL_SECTION_SIZE) == CELL_SECTION_SIZE && m[35] == CELL_MODE_NUDIBRANCH);
      ck("the mode comes back from the section", cell_unpack(&cfg2, m, CELL_SECTION_SIZE) == CELL_OK && cfg2.mode == CELL_MODE_NUDIBRANCH);
      m[35] = 9; ck("an unknown mode falls back to the tide pool", cell_unpack(&cfg2, m, CELL_SECTION_SIZE) == CELL_OK && cfg2.mode == CELL_MODE_CELL); }

    /* ---- nudibranch bodies ---- */
    ck("every body has its ability", cell_body_ability(CELL_BODY_FISH) == CELL_AB_FAST && cell_body_ability(CELL_BODY_CRAB) == CELL_AB_ARMOUR
        && cell_body_ability(CELL_BODY_STARFISH) == CELL_AB_REGEN && cell_body_ability(CELL_BODY_URCHIN) == CELL_AB_THORNS
        && cell_body_ability(CELL_BODY_JELLY) == CELL_AB_SHOCK && cell_body_ability(CELL_BODY_GIANT) == CELL_AB_GIANT);
    ck("an unknown body grants nothing", cell_body_ability(99) == 0);
    ck("bodies are named", !strcmp(cell_body_name(CELL_BODY_CRAB), "CRAB") && !strcmp(cell_body_name(CELL_BODY_GIANT), "GIANT"));
    b.n = 0; cell_stats(&b, &st);
    { CellStats fast = st; cell_abilities_apply(&fast, CELL_AB_FAST); ck("a fish fin makes the nudibranch faster", fast.speed > st.speed); }
    { CellStats arm = st; cell_abilities_apply(&arm, CELL_AB_ARMOUR); ck("crab shell lowers the damage it takes", cell_damage(&arm, 16) < cell_damage(&st, 16)); }
    { CellStats th = st; cell_abilities_apply(&th, CELL_AB_THORNS | CELL_AB_SHOCK); ck("spines and a jelly sting are kept", th.thorns == 1 && th.shock == 1); }
    { CellStats many = st; cell_abilities_apply(&many, 0xffff); ck("abilities stay inside the caps", many.speed <= 260 && many.armor <= 90 && many.sense <= 120); }
    ck("photosynthesis and regeneration are only there when eaten", cell_photosynthesis(CELL_AB_PLANT) > 0 && cell_photosynthesis(0) == 0
        && cell_regeneration(CELL_AB_REGEN) == 1 && cell_regeneration(CELL_AB_FAST) == 0);
    ck("a nudibranch grows past a cell's radius cap", cell_radius_mode_x10(10000, CELL_MODE_NUDIBRANCH, 0) > cell_radius_x10(10000)
        && cell_radius_mode_x10(10000, CELL_MODE_CELL, 0) <= 140);
    ck("a giant body makes it larger still", cell_radius_mode_x10(60, CELL_MODE_NUDIBRANCH, CELL_AB_GIANT) > cell_radius_mode_x10(60, CELL_MODE_NUDIBRANCH, 0));

    /* ---- humanoid phases ---- */
    ck("the womb needs five nutrients", cell_humanoid_next(CELL_HUMANOID_WOMB, 4, 0, 6) == -1 && cell_humanoid_next(CELL_HUMANOID_WOMB, 5, 0, 6) == CELL_HUMANOID_CREATURE);
    ck("the creature stage ends at its food goal", cell_humanoid_next(CELL_HUMANOID_CREATURE, 0, 5, 6) == -1 && cell_humanoid_next(CELL_HUMANOID_CREATURE, 0, 6, 6) == CELL_HUMANOID_DONE);
    ck("a zero goal never completes", cell_humanoid_next(CELL_HUMANOID_CREATURE, 0, 99, 0) == -1);
    ck("the sperm phase is moved by reaching the egg, not by a counter", cell_humanoid_next(CELL_HUMANOID_SPERM, 9, 9, 6) == -1);

    /* ---- the save record ---- */
    cell_build_default(&b);
    ck("a valid build saves", cell_save_record(save, &b, 7) == 1 && save[0] == 1 && save[1] == 2);
    ck("the record loads back with its mutation points", cell_load_record(save, &b2, &cfg2.goal) == 1 && !strcmp(b2.name, "FIRST SPARK") && b2.n == 2 && cfg2.goal == 7);
    { uint8_t bad[CELL_SAVE_SIZE]; memcpy(bad, save, CELL_SAVE_SIZE); bad[44] ^= 0xFF; ck("a damaged save is refused", cell_load_record(bad, &b2, &cfg2.goal) == 0); }
    { uint8_t bad[CELL_SAVE_SIZE]; memcpy(bad, save, CELL_SAVE_SIZE); bad[2] = 9; ck("a save with too many parts is refused", cell_load_record(bad, &b2, &cfg2.goal) == 0); }
    { uint8_t bad[CELL_SAVE_SIZE]; memcpy(bad, save, CELL_SAVE_SIZE); bad[0] = 9; ck("an old save version is refused", cell_load_record(bad, &b2, &cfg2.goal) == 0); }
    { CellBuild inv = b; inv.name[0] = 0; ck("an invalid build is not saved", cell_save_record(save, &inv, 0) == 0); }
    { CellBuild x = b, y = b; x.color = 3; ck("the checksum changes when the build changes", cell_checksum(&x) != cell_checksum(&y)); }


    /* ---- the campaign: position rides in the save record's mutation field (level << 12 | dna), data sanity of cellcamp.h ---- */
    {   uint8_t r[CELL_SAVE_SIZE]; CellBuild lb; uint16_t code = (uint16_t)((4 << 12) | 1234), got = 0;
        cell_build_default(&lb);
        ck("a campaign position saves and loads", cell_save_record(r, &lb, code) == 1 && cell_load_record(r, &lb, &got) == 1 && (got >> 12) == 4 && (got & 4095) == 1234);
        code = (uint16_t)((NLEV << 12) | 4095);
        ck("a finished campaign (level 6, max dna) round-trips", cell_save_record(r, &lb, code) == 1 && cell_load_record(r, &lb, &got) == 1 && (got >> 12) == NLEV && (got & 4095) == 4095); }
    {   int i, k, longest = 0, boss = 0, bad_text = 0, bad_cnt = 0, bad_pos = 0;
        for (i = 0; i < NLEV; i++)
        {
            const CellLevel *L = &CELL_LEVELS[i];
            for (k = 0; L->intro[k]; k++) { int n = (int)strlen(L->intro[k]); if (n > longest) longest = n; if (n > 30) bad_text++; }
            for (k = 0; L->outro[k]; k++) { int n = (int)strlen(L->outro[k]); if (n > longest) longest = n; if (n > 30) bad_text++; }
            if (L->plants > 24 || L->prey > 8 || L->preds > 7 || L->nvent > 4 || L->nkelp > 4) bad_cnt++;
            for (k = 0; k < L->nvent; k++) if (L->vx[k] < 16 || L->vx[k] > 240 || L->vy[k] < 48 || L->vy[k] > 160) bad_pos++;
            for (k = 0; k < L->nkelp; k++) if (L->kx[k] < 20 || L->kx[k] > 236 || L->ky[k] < 60 || L->ky[k] > 140) bad_pos++;
            if (L->boss) { boss++; if (i != NLEV - 1 || L->gm != 0) bad_cnt++; } else if (L->gm <= 0) bad_cnt++;
        }
        ck("every story line fits the 32-character screen (max 30)", bad_text == 0 && longest <= 30);
        ck("level counts fit the engine arrays", bad_cnt == 0);
        ck("vents and kelp sit inside the playfield", bad_pos == 0);
        ck("exactly one boss and it is the last level", boss == 1);
        for (k = 0; CELL_PROLOGUE[k]; k++) if (strlen(CELL_PROLOGUE[k]) > 30) bad_text++;
        for (k = 0; CELL_ENDING[k]; k++) if (strlen(CELL_ENDING[k]) > 30) bad_text++;
        cellcamp_init(); ck("the runtime table starts as the static table", !strcmp(CELL_RT[3].name, "OPEN SEA") && CELL_RT[5].boss == 1 && cellcamp_unpack((const uint8_t *)"x", 1) == -1);
        ck("prologue and ending lines fit the screen", bad_text == 0);
        ck("parts unlock in order and a weapon exists before the boss", CELL_UNLOCK[cell_part_index("toxin")] <= NLEV - 2 && CELL_UNLOCK[cell_part_index("shock")] <= NLEV - 2 && CELL_UNLOCK[cell_part_index("flagellum")] == 0 && CELL_UNLOCK[cell_part_index("filter")] == 0);
    }

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
