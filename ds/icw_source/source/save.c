// Save data. The cartridge backup chip (EEPROM or FLASH) is tried first, because DraStic and real DS carts
// emulate it and it needs no DLDI driver. The old SD card file (FAT via DLDI) is kept as a fallback, and its
// file format is unchanged so an existing save still loads.
#include "icw.h"
#include <fat.h>
#include <nds/card.h>
#include <nds/arm9/dldi.h>
#include <stdio.h>
#include <string.h>

#define SAVE_MAGIC 0x3947434A   // "ICWJ": the SD file format, kept so old saves load
#define SV_MAGIC   0x53574349   // "ICWS": the cartridge chip record
#define SV_MAX     512          // the smallest DS save chip (4 Kbit EEPROM) is 512 bytes
typedef struct { u32 magic, len, crc; u8 data[SV_MAX - 12]; } SvRec;

static int svt = -2;            // -2 not asked yet, -1 none, 1/2/3 chip type
static int fat_state;           // 0 untried, 1 ok, -1 unavailable

static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static int sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }

// A write-and-read-back test at the far end of the chip finds the type when the card does not answer the ID
// command. A DS EEPROM takes a few frames to commit, so wait before reading back.
static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x49, 0x43, 0x57, 0x53, 0xA5, 0x5A, 0x11, 0x22 };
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
    if (svt > 0) return svt;
    if (svt == -2) {
        int t = cardEepromGetType();
        if (t >= 1 && t <= 3) { svt = t; return svt; }
    }
    // Do not cache a miss: some emulators and carts do not answer on the very first call.
    static int probing;
    if (!probing) {
        probing = 1;
        int t = sv_probe(2);
        if (!t) t = sv_probe(1);
        probing = 0;
        if (t > 0) svt = t;
    }
    return svt > 0 ? svt : -1;
}

static int sv_chip_write(const void *d, int n)
{
    int t = sv_type();
    if (t <= 0 || !d || n <= 0 || n > (int)sizeof(((SvRec *)0)->data)) return 0;
    static SvRec r; static u8 blk[SV_MAX];
    memset(&r, 0, sizeof r);
    r.magic = SV_MAGIC; r.len = (u32)n; memcpy(r.data, d, n);
    r.crc = sv_crc((const u8 *)&r + 12, (u32)n);
    memset(blk, 0, sizeof blk); memcpy(blk, &r, sizeof r);
    int unit = sv_unit(t);
    if (t == 3) cardEepromSectorErase(0);
    for (int a = 0; a < (int)sizeof blk; a += unit) cardWriteEeprom((u32)a, blk + a, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(blk, 0, sizeof blk);
    for (int a = 0; a < (int)sizeof blk; a += unit) cardReadEeprom((u32)a, blk + a, unit, t);
    return memcmp(blk, &r, 12 + n) ? 0 : 1;           // a write that does not read back is not a save
}

static int sv_chip_read(void *d, int n)
{
    int t = sv_type();
    if (t <= 0 || !d || n <= 0 || n > (int)sizeof(((SvRec *)0)->data)) return 0;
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

static int fat_ok(void)
{
    if (!fat_state) {
        dldiSetMode(DLDI_MODE_ARM9);   // never hand the SD driver to our own ARM7
        fat_state = fatInitDefault() ? 1 : -1;
    }
    return fat_state > 0;
}

static int fat_write(const void *data, int size)
{
    if (!fat_ok()) return 0;
    FILE *f = fopen("/icw_save.bin", "wb");
    if (!f) return 0;
    u32 m = SAVE_MAGIC;
    int ok = fwrite(&m, 4, 1, f) == 1 && fwrite(data, size, 1, f) == 1;
    fclose(f);
    return ok;
}

static int fat_read(void *data, int size)
{
    if (!fat_ok()) return 0;
    FILE *f = fopen("/icw_save.bin", "rb");
    if (!f) return 0;
    u32 m = 0;
    int ok = fread(&m, 4, 1, f) == 1 && m == SAVE_MAGIC && fread(data, size, 1, f) == 1;
    fclose(f);
    return ok;
}

int save_write(const void *data, int size)
{
    if (sv_chip_write(data, size)) return 1;
    return fat_write(data, size);
}

int save_read(void *data, int size)
{
    if (sv_chip_read(data, size)) return 1;
    return fat_read(data, size);
}
