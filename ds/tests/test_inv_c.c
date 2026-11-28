/* Inventory core (engine/world3d/source/inv.c): the eight behaviours the DS game needs, on the host compiler.
 * Runs without libnds so the logic is tested before the screen exists.
 * Build/run: cc -std=c99 -Wall -Wextra -Werror -I ../engine/world3d/source ../engine/world3d/source/inv.c test_inv_c.c -o /tmp/nr_inv_test && /tmp/nr_inv_test
 */
#include <stdio.h>
#include <string.h>
#include "inv.h"

static int ok, bad;
static void t(const char *name, int cond) { if (cond) ok++; else { bad++; printf("FAIL %s\n", name); } }

/* the item table the rpg3d game type packs (names match kit/nrworld3d.js) */
static const InvItem ITEMS[] = {
    { "STIMPAK",    INV_USE_HEAL,  45 },
    { "RADAWAY",    INV_USE_RAD,  120 },
    { "RAD-X",      INV_USE_RAD,   90 },
    { "COLA",       INV_USE_HEAL,  10 },   /* the shipped name; INV_NAME is 10 bytes incl. the NUL */
    { "ROUNDS",     INV_USE_AMMO,  20 },
    { "SHELLS",     INV_USE_AMMO,  10 },
    { "SCRAP",      INV_USE_NONE,   0 },
    { "CHIP",       INV_USE_NONE,   0 },
    { "KEYCARD",    INV_USE_NONE,   0 },
};
enum { I_STIM = 1, I_RADAWAY, I_RADX, I_SODA, I_ROUNDS, I_SHELLS, I_SCRAP, I_CHIP, I_KEYCARD };
#define NITEMS ((int)(sizeof ITEMS / sizeof ITEMS[0]))

static void fresh(Inv *v)
{
    inv_init(v, ITEMS, NITEMS);
    inv_add(v, I_STIM, 2);
    inv_add(v, I_RADX, 1);
    inv_add(v, I_ROUNDS, 36);
    inv_add(v, I_SODA, 1);
}

static int unknown_and_duplicate_records_rejected(Inv *v, const uint8_t *save)
{
    uint8_t b[INV_PACK_SIZE];
    memcpy(b, save, sizeof b); b[8] = 99;                          /* id that does not exist */
    int r1 = inv_unpack(v, b, (int)sizeof b);
    memcpy(b, save, sizeof b); b[10] = b[8]; b[11] = b[9];          /* the same item in two slots */
    int r2 = inv_unpack(v, b, (int)sizeof b);
    return r1 == INV_ERR_ARG && r2 == INV_ERR_ARG;
}

static int empty_bag_is_safe(void)
{
    Inv e; int hp = 1, rads = 0, ammo = 0;
    inv_init(&e, ITEMS, NITEMS); inv_open(&e);
    return inv_move(&e, 1) == 0 && inv_use(&e, &hp, 130, &rads, &ammo) == INV_ERR_EMPTY && inv_count(&e) == 0;
}

static int full_bag_refuses_more(void)
{
    Inv f;
    inv_init(&f, ITEMS, NITEMS);
    for (int i = 0; i < INV_SLOTS; i++) inv_add(&f, 1 + i, 1);        /* eight different items = eight slots */
    return inv_add(&f, I_KEYCARD, 1) == INV_ERR_FULL
        && inv_add(&f, 0, 1) == INV_ERR_ARG && inv_add(&f, 99, 1) == INV_ERR_ARG && inv_add(&f, I_CHIP, 0) == INV_ERR_ARG;
}

int main(void)
{
    Inv v; int hp = 10, rads = 200, ammo = 36;

    /* 1. open */
    fresh(&v);
    t("1 starts closed", v.open == 0 && inv_count(&v) == 4);
    t("1 open reports open", inv_open(&v) == 1 && v.open == 1);
    t("1 cursor starts on the first slot", v.cursor == 0);

    /* 2. move between slots */
    t("2 down moves to the next slot", inv_move(&v, 1) == 1 && v.cursor == 1);
    t("2 up moves back", inv_move(&v, -1) == 0 && v.cursor == 0);
    t("2 up stops at the first slot", inv_move(&v, -1) == 0 && v.cursor == 0);
    for (int i = 0; i < 20; i++) inv_move(&v, 1);
    t("2 down stops at the last slot", v.cursor == 3);
    inv_move(&v, -2);
    t("2 every stop is a filled slot", v.cursor == 1 && inv_slot(&v, v.cursor) != 0);

    /* 3. select an item */
    t("3 select an item", inv_select(&v, 0) == 0 && v.cursor == 0);
    t("3 selection has a name and a stack", strcmp(inv_item(&v, inv_slot(&v, 0)->id)->name, "STIMPAK") == 0 && inv_slot(&v, 0)->count == 2);
    t("3 select refuses an empty slot", inv_select(&v, INV_SLOTS - 1) < 0 && v.cursor == 0);
    t("3 quest items are not usable", inv_item(&v, I_CHIP)->kind == INV_USE_NONE);

    /* 4. use an item */
    t("4 use heals", inv_use(&v, &hp, 130, &rads, &ammo) == INV_USE_HEAL && hp == 55);
    t("4 use takes one from the stack", inv_slot(&v, 0)->count == 1);
    hp = 120;
    t("4 heal is capped at max HP", inv_use(&v, &hp, 130, &rads, &ammo) == INV_USE_HEAL && hp == 130);

    /* 4b. a use that cannot help must not eat the item */
    {
        Inv n; int full = 130, noRads = 0, noAmmo = 10;
        inv_init(&n, ITEMS, NITEMS); inv_add(&n, I_STIM, 2); inv_add(&n, I_RADX, 1); inv_open(&n); inv_select(&n, 0);
        t("4b heal at full health refuses and keeps the item", inv_use(&n, &full, 130, &noRads, &noAmmo) == INV_ERR_NOEFFECT && inv_slot(&n, 0)->count == 2 && full == 130);
        inv_select(&n, 1);
        t("4b rads away with no rads refuses and keeps the item", inv_use(&n, &full, 130, &noRads, &noAmmo) == INV_ERR_NOEFFECT && inv_slot(&n, 1)->count == 1);
        inv_select(&n, 0); full = 129;
        t("4b one point missing is enough to use it", inv_use(&n, &full, 130, &noRads, &noAmmo) == INV_USE_HEAL && full == 130 && inv_slot(&n, 0)->count == 1);
        inv_select(&n, 1); noRads = 5;
        t("4b rads away works when there are rads", inv_use(&n, &full, 130, &noRads, &noAmmo) == INV_USE_RAD && noRads == 0);
    }

    /* 5. remove a consumable item */
    t("5 using the last one empties the slot", inv_slot(&v, 0) == 0 && inv_count(&v) == 3);
    t("5 other slots keep their counts", inv_slot(&v, 1)->count == 1 && inv_slot(&v, 2)->count == 36);
    t("5 the cursor stays on a filled slot", inv_slot(&v, v.cursor) != 0);
    inv_select(&v, 2);
    t("5 ammo stacks", inv_use(&v, &hp, 130, &rads, &ammo) == INV_USE_AMMO && ammo == 56 && inv_slot(&v, 2)->count == 35);
    int chip = inv_add(&v, I_CHIP, 1);
    t("5 a new item takes the freed slot", chip == 0 && inv_select(&v, chip) == 0);
    t("5 quest items refuse to be used", inv_use(&v, &hp, 130, &rads, &ammo) == INV_ERR_UNUSABLE && inv_slot(&v, chip)->count == 1);

    /* 6. close */
    t("6 close reports closed", inv_close(&v) == 0 && v.open == 0);
    t("6 use while closed is refused", inv_use(&v, &hp, 130, &rads, &ammo) == INV_ERR_CLOSED);

    /* 7. reopen */
    t("7 reopen keeps the slots", inv_open(&v) == 1 && inv_count(&v) == 4);
    int stim_left = 0; for (int i = 0; i < INV_SLOTS; i++) if (inv_slot(&v, i) && inv_slot(&v, i)->id == I_STIM) stim_left = 1;
    t("7 the used-up item is still gone", stim_left == 0 && v.cursor == 0);

    /* 8. saved inventory state */
    uint8_t save[INV_PACK_SIZE];
    int n = inv_pack(&v, save, (int)sizeof save);
    t("8 pack writes a versioned record", n == INV_PACK_SIZE && memcmp(save, "NRIV", 4) == 0 && save[4] == INV_SAVE_VERSION && INV_PACK_SIZE == 24);
    t("8 pack carries the item table signature", (uint16_t)(save[6] | (save[7] << 8)) == inv_table_signature(&v));
    t("8 pack rejects a short buffer", inv_pack(&v, save, 4) == INV_ERR_ARG);
    inv_select(&v, 1); rads = 300;
    t("8 use changes the live state", inv_use(&v, &hp, 130, &rads, &ammo) == INV_USE_RAD && rads == 210 && inv_count(&v) == 3);
    t("8 unpack restores the record", inv_unpack(&v, save, n) == 4 && inv_count(&v) == 4);
    t("8 restored counts and ids match", inv_slot(&v, 1) && inv_slot(&v, 1)->id == I_RADX && inv_slot(&v, 1)->count == 1 && inv_slot(&v, 2)->count == 35 && inv_slot(&v, 0)->id == I_CHIP);
    t("8 unpack rejects a foreign record", inv_unpack(&v, (const uint8_t *)"XXXX\x01\x08", 8) == INV_ERR_ARG && inv_count(&v) == 4);
    t("8 unpack rejects unknown items and duplicates", unknown_and_duplicate_records_rejected(&v, save) && inv_count(&v) == 4);
    {
        /* a save written for a different item table must not load: same shape, different amounts */
        static const InvItem OTHER[] = { { "STIMPAK", INV_USE_HEAL, 45 }, { "RADAWAY", INV_USE_RAD, 121 }, { "RAD-X", INV_USE_RAD, 90 },
                                         { "COLA", INV_USE_HEAL, 10 }, { "ROUNDS", INV_USE_AMMO, 20 }, { "SHELLS", INV_USE_AMMO, 10 },
                                         { "SCRAP", INV_USE_NONE, 0 }, { "CHIP", INV_USE_NONE, 0 }, { "KEYCARD", INV_USE_NONE, 0 } };
        Inv o; inv_init(&o, OTHER, NITEMS);
        uint8_t b2[INV_PACK_SIZE], b3[INV_PACK_SIZE]; int got = inv_pack(&v, b2, (int)sizeof b2);
        t("8 a save from another item table is refused", got == INV_PACK_SIZE && inv_table_signature(&o) != inv_table_signature(&v) && inv_unpack(&o, b2, (int)sizeof b2) == INV_ERR_ARG);
        memcpy(b3, b2, sizeof b3); b3[6] ^= 0xff;
        t("8 a corrupt signature is refused", inv_unpack(&v, b3, (int)sizeof b3) == INV_ERR_ARG && inv_count(&v) == 4);
    }
    t("8 a restored bag opens and uses again", inv_open(&v) && inv_select(&v, 1) == 1 && inv_use(&v, &hp, 130, &rads, &ammo) == INV_USE_RAD && rads == 120);

    /* failure paths that matter on the console */
    t("a full bag refuses one more item", full_bag_refuses_more());
    t("empty bag has a safe cursor", empty_bag_is_safe());

    printf("%d passed, %d failed\n", ok, bad);
    return bad ? 1 : 0;
}
