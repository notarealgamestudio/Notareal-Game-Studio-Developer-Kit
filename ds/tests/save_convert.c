/* save_convert.c - does an old four-stat Tony Soprano DS career convert to the eight-stat record?
 *
 * The record grew from 37 bytes (four stats) to 41 bytes (eight stats) in the three-meter build. sv_from_old() in
 * ds/engine/skate3d/source/skate3d.c is meant to read the old record and keep the career. It was never run against a
 * real old save, because there was no old save file to try.
 *
 * This test copies that function and its two checksums exactly as they are in skate3d.c, builds a four-stat record the
 * way the 60deee18 build wrote it, and checks three things:
 *
 *   1. a good old record converts, every old field survives, and the four new stats start at zero;
 *   2. a damaged old record is refused, so a bad byte cannot invent a career;
 *   3. a new eight-stat record is not mistaken for an old one.
 *
 * The copy is deliberate: skate3d.c holds the whole game and cannot be compiled on a desktop, so this file keeps the
 * same statements and says so in its comments. If skate3d.c changes, change this copy too.
 *
 * Build and run:  gcc -o /tmp/save_convert ds/tests/save_convert.c && /tmp/save_convert
 */
#include <stdio.h>
#include <string.h>

typedef unsigned int u32;
typedef unsigned char u8;

#define SV_LV 5

/* ---- copied from ds/engine/skate3d/source/skate3d.c ---- */
static struct __attribute__((packed)) { u32 magic; u32 hi[SV_LV]; u8 goals[SV_LV], st[8], full, ending, skater, crc; } SV;
static struct __attribute__((packed)) { u32 magic; u32 hi[SV_LV]; u8 goals[SV_LV], st[4], full, ending, skater, crc; } SV_OLD;

static u8 sv_crc(void) { const u8 *p = (const u8 *)&SV; u8 c = 7; for (unsigned i = 4; i < sizeof SV - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static u8 sv_old_crc(void) { const u8 *p = (const u8 *)&SV_OLD; u8 c = 7; for (unsigned i = 4; i < sizeof SV_OLD - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static int sv_from_old(void)
{
    memcpy(&SV_OLD, (const void *)&SV, sizeof SV_OLD);
    if (SV_OLD.magic != 0x53505354 || SV_OLD.crc != sv_old_crc()) return 0;
    memset(&SV, 0, sizeof SV); SV.magic = 0x53505354;
    memcpy(SV.hi, SV_OLD.hi, sizeof SV.hi); memcpy(SV.goals, SV_OLD.goals, sizeof SV.goals);
    memcpy(SV.st, SV_OLD.st, sizeof SV_OLD.st);
    SV.full = SV_OLD.full; SV.ending = SV_OLD.ending; SV.skater = SV_OLD.skater;
    SV.crc = sv_crc();
    return 1;
}
/* ---- end of the copy ---- */

static int fails;

static void check(const char *name, long got, long want)
{
    int good = got == want;
    if (!good) fails++;
    printf("%s %s: %ld (want %ld)\n", good ? "ok  " : "FAIL", name, got, want);
}

/* An old save, the shape the four-stat build wrote. */
static void make_old(u8 *buf)
{
    SV_OLD.magic = 0x53505354;
    SV_OLD.hi[0] = 1200; SV_OLD.hi[1] = 3400; SV_OLD.hi[2] = 0; SV_OLD.hi[3] = 500; SV_OLD.hi[4] = 9999;
    SV_OLD.goals[0] = 7; SV_OLD.goals[1] = 3; SV_OLD.goals[2] = 0; SV_OLD.goals[3] = 0; SV_OLD.goals[4] = 4;
    SV_OLD.st[0] = 3; SV_OLD.st[1] = 4; SV_OLD.st[2] = 2; SV_OLD.st[3] = 5;
    SV_OLD.full = 3; SV_OLD.ending = 1; SV_OLD.skater = 2;
    SV_OLD.crc = sv_old_crc();
    memset(buf, 0, sizeof SV);
    memcpy(buf, &SV_OLD, sizeof SV_OLD);          /* the game reads 37 bytes into the 41-byte record */
}

int main(void)
{
    u8 buf[sizeof SV];

    printf("sizes: old %zu bytes, new %zu bytes\n", sizeof SV_OLD, sizeof SV);

    /* 1. a good old record converts */
    make_old(buf);
    memset(&SV, 0, sizeof SV);
    memcpy(&SV, buf, sizeof SV);
    check("conversion accepted", sv_from_old(), 1);
    check("magic", SV.magic == 0x53505354, 1);
    check("best score level 0", SV.hi[0], 1200);
    check("best score level 4", SV.hi[4], 9999);
    check("goal flags level 0", SV.goals[0], 7);
    check("old stat SPEED", SV.st[0], 3);
    check("old stat OLLIE", SV.st[1], 4);
    check("old stat AIR", SV.st[2], 2);
    check("old stat SPIN", SV.st[3], 5);
    check("new stat RAIL BAL", SV.st[4], 0);
    check("new stat MANUAL BAL", SV.st[7], 0);
    check("clean levels", SV.full, 3);
    check("ending", SV.ending, 1);
    check("skater", SV.skater, 2);
    check("new checksum is right", SV.crc == sv_crc(), 1);

    /* 2. one damaged byte in the old record is refused */
    make_old(buf);
    buf[20] ^= 0x40;
    memset(&SV, 0, sizeof SV);
    memcpy(&SV, buf, sizeof SV);
    check("damaged record refused", sv_from_old(), 0);

    /* 3. a new eight-stat record is not taken for an old one */
    memset(&SV, 0, sizeof SV);
    SV.magic = 0x53505354; SV.st[4] = 5; SV.crc = sv_crc();
    check("new record not converted", sv_from_old(), 0);

    printf("RESULT %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
