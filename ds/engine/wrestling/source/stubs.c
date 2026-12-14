// The ICW story/world parts are not in this engine. What was missing was the save: these two calls were stubs that always
// said "no", so a created wrestler, the money and the story progress were gone when the power went off. They are a real
// DS cart save now (EEPROM or FLASH), with the same record rules as the rest of the kit:
//   [magic][length][crc][data ...]   written from byte 0 of the chip, read back and compared before it counts.
// The chip is asked for its type first (cardEepromGetType); when an emulator or a flashcart does not answer the ID
// command, a write-and-read-back test at the far end of the chip decides the type. A DS EEPROM takes a few milliseconds
// to commit a page, so the probe and the save both wait three frames before reading, or the read returns the old bytes
// and a working chip looks like no chip at all.
#include <nds.h>
#include <string.h>
#include "icw.h"

int story_prog[8], story_align[8], money, spirit_bonus, has_handheld, toys;

#define SV_MAGIC 0x53565257u                 // "WRVS"
#define SV_MAX   512                         // the smallest chip is 512 bytes; the record must fit it
typedef struct { u32 magic, len, crc; u8 data[SV_MAX - 12]; } SvRec;
static int svt = -2;                         // -2 not asked yet, -1 none, 1/2/3 chip type

static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
static int sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }

static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x57, 0x52, 0x56, 0x53, 0xA5, 0x5A, 0x11, 0x22 };
    static u8 w[256], back[256];
    u32 unit = sv_unit(t), at = (t == 1 ? 512u : (t == 3 ? 262144u : 8192u)) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8);
    memset(back, 0, sizeof back);
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return memcmp(back, pat, 8) ? 0 : t;
}
static int sv_type(void)
{
    if (svt != -2) return svt;
    svt = cardEepromGetType();
    if (svt > 0) return svt;
    svt = -1;
    if (sv_probe(2)) svt = 2;
    else if (sv_probe(1)) svt = 1;
    return svt;
}

int save_write(const void *d, int n)
{
    if (!d || n <= 0 || n > (int)sizeof(((SvRec *)0)->data)) return 0;
    int t = sv_type();
    if (t <= 0) return 0;
    static SvRec r; static u8 blk[SV_MAX];
    memset(&r, 0, sizeof r);
    r.magic = SV_MAGIC; r.len = (u32)n; memcpy(r.data, d, n);
    r.crc = sv_crc((const u8 *)&r + 12, (u32)n);
    memset(blk, 0, sizeof blk); memcpy(blk, &r, sizeof r);
    int unit = sv_unit(t);
    if (t == 3) cardEepromSectorErase(0);
    for (int a = 0; a < (int)sizeof blk; a += unit) cardWriteEeprom((u32)a, blk + a, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();          // let the chip commit
    memset(blk, 0, sizeof blk);
    for (int a = 0; a < (int)sizeof blk; a += unit) cardReadEeprom((u32)a, blk + a, unit, t);
    return memcmp(blk, &r, 12 + n) ? 0 : 1;                 // a write that does not read back is not a save
}

int save_read(void *d, int n)
{
    if (!d || n <= 0 || n > (int)sizeof(((SvRec *)0)->data)) return 0;
    int t = sv_type();
    if (t <= 0) return 0;
    static SvRec r; static u8 blk[SV_MAX];
    memset(blk, 0, sizeof blk);
    int unit = sv_unit(t);
    for (int a = 0; a < (int)sizeof blk; a += unit) cardReadEeprom((u32)a, blk + a, unit, t);
    memcpy(&r, blk, sizeof r);
    if (r.magic != SV_MAGIC || (int)r.len != n) return 0;
    if (r.crc != sv_crc((const u8 *)&r + 12, (u32)n)) return 0;
    memcpy(d, r.data, n);
    return 1;
}

// The create-a-wrestler screen and the match code read this to show whether a save went in.
int save_chip_type(void) { return sv_type(); }
