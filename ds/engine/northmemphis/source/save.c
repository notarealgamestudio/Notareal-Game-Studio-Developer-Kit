// Save data. Three save slots. The cartridge backup chip (EEPROM or FLASH) is tried first, because DraStic and
// real DS carts emulate it and it needs no DLDI driver. The old SD card file (FAT via DLDI) is kept as a fallback.
// SD file names: /memphis_save.bin for slot 1 and /memphis_save_N.bin for the other slots.
//
// Chip layout:
//   type 2/3 (8 KB+): raw 512-byte records at 1024, 1536, 2048. An old [ICWS] record at 0 migrates to slot 1.
//   type 1 (512 B):   three 168-byte RLE records at 0, 168, 336 (156 bytes of packed data each). An old raw
//                     [ICWS] record at 0 migrates to slot 1 when the 456-byte save packs into 156 bytes.
// Without a chip or SD file the same three records stay in RAM for the current run, so the slot picker and the
// pause-menu save still work; they do not survive a power-off.
#include "icw.h"
#include <fat.h>
#include <nds/card.h>
#include <nds/arm9/dldi.h>
#include <stdio.h>
#include <string.h>

#define SAVE_MAGIC 0x3947434A   // "ICWJ": the SD file format, kept so old saves load
#define SV_MAGIC   0x53574349   // "ICWS": the raw cartridge chip record
#define SV_ZMAGIC  0x5A574349   // "ICWZ": the packed 168-byte chip record used on a 512-byte chip
#define SV_MAX     512          // chip unit block size on type 2/3 and on the old single record
#define SV_SMALL   168          // one of three packed records on a 4 Kbit (512-byte) chip
#define SV_SMALL_D (SV_SMALL - 12)
#define SV_DATA_MAX (SV_MAX - 12)
#define SV_CACHE   500          // SaveData size: 456 + the 44-byte North Memphis street block (crew and car included), fits a 512-byte chip block with its 12-byte header

typedef struct { u32 magic, len, crc; u8 data[SV_DATA_MAX]; } SvRec;
typedef struct { u32 magic, len, crc; u8 data[SV_SMALL_D]; } SvSmall;

static int svt = -2;            // -2 not asked yet, -1 none, 1/2/3 chip type
static int fat_state;           // 0 untried, 1 ok, -1 unavailable
static int sv_media;            // a chip or FAT was found at some point

static u8 sv_cache[ICW_SAVE_SLOTS][SV_CACHE];
static int sv_len[ICW_SAVE_SLOTS];
static int sv_valid[ICW_SAVE_SLOTS];
static int sv_scanned;

static u32 sv_crc(const u8 *p, u32 n)
{
    u32 h = 2166136261u;
    for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static int sv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }
static u32 sv_slot_addr(int slot, int t) { return t == 1 ? (u32)slot * SV_SMALL : 1024u + (u32)slot * SV_MAX; }

// A write-and-read-back test at the far end of the chip finds the type when the card does not answer the ID
// command. A DS EEPROM takes a few frames to commit, so wait before reading back.
static int sv_probe(int t)
{
    static const u8 pat[8] = { 0x49, 0x43, 0x57, 0x53, 0xA5, 0x5A, 0x11, 0x22 };
    u8 w[256], back[256];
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

static void sv_chip_read_block(int t, u32 addr, u8 *buf, int len)
{
    int unit = sv_unit(t);
    for (int a = 0; a < len; a += unit) cardReadEeprom(addr + (u32)a, buf + a, unit, t);
}

static int sv_chip_write_block(int t, u32 addr, const u8 *buf, int len)
{
    int unit = sv_unit(t);
    for (int a = 0; a < len; a += unit) cardWriteEeprom(addr + (u32)a, (void *)(buf + a), unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    u8 back[SV_MAX];
    memset(back, 0, sizeof back);
    for (int a = 0; a < len; a += unit) cardReadEeprom(addr + (u32)a, back + a, unit, t);
    return memcmp(back, buf, (size_t)len) ? 0 : 1;
}

// Simple byte RLE: 0..127 = literal run of (t+1) bytes, 128..255 = run of (t-128+3) copies of the next byte.
static int sv_rle_pack(const u8 *src, int n, u8 *dst, int cap)
{
    int i = 0, o = 0;
    while (i < n) {
        int run = 1;
        while (i + run < n && run < 130 && src[i + run] == src[i]) run++;
        if (run >= 3) {
            if (o + 2 > cap) return -1;
            dst[o++] = (u8)(128 + run - 3); dst[o++] = src[i]; i += run;
        } else {
            int start = i, lit = 0;
            while (i < n && lit < 128) {
                int r = 1;
                while (i + r < n && r < 130 && src[i + r] == src[i]) r++;
                if (r >= 3) break;
                i++; lit++;
            }
            if (o + 1 + lit > cap) return -1;
            dst[o++] = (u8)(lit - 1);
            memcpy(dst + o, src + start, (size_t)lit); o += lit;
        }
    }
    return o;
}

static int sv_rle_unpack(const u8 *src, int n, u8 *dst, int cap)
{
    int i = 0, o = 0;
    while (i < n) {
        u8 t = src[i++];
        if (t < 128) {
            int c = (int)t + 1;
            if (o + c > cap || i + c > n) return -1;
            memcpy(dst + o, src + i, (size_t)c); i += c; o += c;
        } else {
            int c = (int)t - 128 + 3;
            if (i >= n || o + c > cap) return -1;
            memset(dst + o, src[i++], (size_t)c); o += c;
        }
    }
    return o;
}

// Fill a 512-byte raw chip block for a slot from the RAM cache (an empty or invalid slot becomes zero).
static void sv_raw_block(int slot, u8 *out)
{
    memset(out, 0, SV_MAX);
    if (slot < 0 || slot >= ICW_SAVE_SLOTS || !sv_valid[slot]) return;
    SvRec r; memset(&r, 0, sizeof r);
    r.magic = SV_MAGIC; r.len = (u32)sv_len[slot]; memcpy(r.data, sv_cache[slot], (size_t)sv_len[slot]);
    r.crc = sv_crc(r.data, r.len);
    memcpy(out, &r, sizeof r);
}

// FLASH (type 3) erases sector 0 and then rewrites the whole slot table.
static int sv_chip_rewrite_all(int t)
{
    u8 blk[SV_MAX];
    cardEepromSectorErase(0);
    memset(blk, 0, sizeof blk);
    if (!sv_chip_write_block(t, 0, blk, SV_MAX)) return 0;       // clear an old single record
    for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
        sv_raw_block(i, blk);
        if (!sv_chip_write_block(t, sv_slot_addr(i, t), blk, SV_MAX)) return 0;
    }
    return 1;
}

static int sv_raw_write_slot(int slot, int t)
{
    u8 blk[SV_MAX];
    if (t == 3) return sv_chip_rewrite_all(t);
    sv_raw_block(slot, blk);
    return sv_chip_write_block(t, sv_slot_addr(slot, t), blk, SV_MAX);
}

static int sv_small_write_slot(int slot, int t)
{
    u8 comp[SV_SMALL_D], blk[SV_SMALL];
    int n = sv_rle_pack(sv_cache[slot], sv_len[slot], comp, SV_SMALL_D);
    if (n <= 0) return 0;
    SvSmall r; memset(&r, 0, sizeof r);
    r.magic = SV_ZMAGIC; r.len = (u32)n; r.crc = sv_crc(comp, (u32)n);
    memcpy(r.data, comp, (size_t)n);
    memset(blk, 0, sizeof blk); memcpy(blk, &r, sizeof r);
    return sv_chip_write_block(t, sv_slot_addr(slot, t), blk, SV_SMALL);
}

static int fat_ok(void)
{
    if (!fat_state) {
        dldiSetMode(DLDI_MODE_ARM9);   // never hand the SD driver to our own ARM7
        fat_state = fatInitDefault() ? 1 : -1;
        if (fat_state > 0) sv_media = 1;
    }
    return fat_state > 0;
}

static void fat_name(int slot, char *out, size_t n)
{
    if (slot <= 0) snprintf(out, n, "/memphis_save.bin");
    else snprintf(out, n, "/memphis_save_%d.bin", slot + 1);
}

static int fat_write_slot(int slot, const void *data, int size)
{
    if (!fat_ok()) return 0;
    char path[32]; fat_name(slot, path, sizeof path);
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    u32 m = SAVE_MAGIC;
    int ok = fwrite(&m, 4, 1, f) == 1 && fwrite(data, (size_t)size, 1, f) == 1;
    fclose(f);
    return ok;
}

static int fat_read_slot(int slot, void *data, int max, int *outn)
{
    if (!fat_ok()) return 0;
    char path[32]; fat_name(slot, path, sizeof path);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    u32 m = 0;
    int ok = fread(&m, 4, 1, f) == 1 && m == SAVE_MAGIC;
    int n = ok ? (int)fread(data, 1, (size_t)max, f) : 0;
    fclose(f);
    if (n <= 0) return 0;
    if (outn) *outn = n;
    return 1;
}

static void save_scan_internal(void)
{
    memset(sv_valid, 0, sizeof sv_valid); memset(sv_len, 0, sizeof sv_len);
    int t = sv_type();
    if (t > 0) sv_media = 1;
    if (t == 1) {
        // An old raw [ICWS] record at 0 fills the whole chip: migrate it to slot 1 before reading the small records.
        u8 blk[SV_MAX];
        sv_chip_read_block(1, 0, blk, SV_MAX);
        SvRec old; memcpy(&old, blk, sizeof old);
        if (old.magic == SV_MAGIC && old.len > 0 && old.len <= SV_CACHE && old.crc == sv_crc(old.data, old.len)) {
            memcpy(sv_cache[0], old.data, (size_t)old.len); sv_len[0] = (int)old.len; sv_valid[0] = 1;
            if (sv_small_write_slot(0, 1)) {
                u8 zero[SV_SMALL]; memset(zero, 0, sizeof zero);
                sv_chip_write_block(1, sv_slot_addr(1, 1), zero, SV_SMALL);
                sv_chip_write_block(1, sv_slot_addr(2, 1), zero, SV_SMALL);
            }
        } else {
            for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
                sv_chip_read_block(1, sv_slot_addr(i, 1), blk, SV_SMALL);
                SvSmall r; memcpy(&r, blk, sizeof r);
                if (r.magic != SV_ZMAGIC || r.len == 0 || r.len > SV_SMALL_D || r.crc != sv_crc(r.data, r.len)) continue;
                int n = sv_rle_unpack(r.data, (int)r.len, sv_cache[i], SV_CACHE);
                if (n > 0) { sv_len[i] = n; sv_valid[i] = 1; }
            }
        }
    } else if (t >= 2) {
        u8 blk[SV_MAX];
        for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
            sv_chip_read_block(t, sv_slot_addr(i, t), blk, SV_MAX);
            SvRec r; memcpy(&r, blk, sizeof r);
            if (r.magic == SV_MAGIC && r.len > 0 && r.len <= SV_CACHE && r.crc == sv_crc(r.data, r.len)) {
                memcpy(sv_cache[i], r.data, (size_t)r.len); sv_len[i] = (int)r.len; sv_valid[i] = 1;
            }
        }
        if (!sv_valid[0] && !sv_valid[1] && !sv_valid[2]) {
            sv_chip_read_block(t, 0, blk, SV_MAX);            // an old single record at 0 becomes slot 1
            SvRec r; memcpy(&r, blk, sizeof r);
            if (r.magic == SV_MAGIC && r.len > 0 && r.len <= SV_CACHE && r.crc == sv_crc(r.data, r.len)) {
                memcpy(sv_cache[0], r.data, (size_t)r.len); sv_len[0] = (int)r.len; sv_valid[0] = 1;
                if (t == 3) sv_chip_rewrite_all(3);
                else {
                    sv_raw_write_slot(0, 2);
                    memset(blk, 0, sizeof blk); sv_chip_write_block(2, 0, blk, SV_MAX);
                }
            }
        }
    }
    for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
        if (sv_valid[i]) continue;
        u8 tmp[SV_CACHE]; int n = 0;
        if (fat_read_slot(i, tmp, SV_CACHE, &n)) {
            memcpy(sv_cache[i], tmp, (size_t)n); sv_len[i] = n; sv_valid[i] = 1;
        }
    }
    sv_scanned = 1;
}

static void save_ensure_scan(void) { if (!sv_scanned) save_scan_internal(); }

int save_scan_slots(void)
{
    save_scan_internal();
    int mask = 0;
    for (int i = 0; i < ICW_SAVE_SLOTS; i++) if (sv_valid[i]) mask |= 1 << i;
    return mask;
}

int save_slot_valid(int slot)
{
    save_ensure_scan();
    return slot >= 0 && slot < ICW_SAVE_SLOTS && sv_valid[slot];
}

int save_slot_read(int slot, void *data, int size)
{
    save_ensure_scan();
    if (slot < 0 || slot >= ICW_SAVE_SLOTS || !data || !sv_valid[slot]) return 0;
    if (size < 0 || size > SV_CACHE || sv_len[slot] <= 0 || sv_len[slot] > size) return 0;
    memset(data, 0, (size_t)size);                 // a shorter old save (456 B, before the street block) zero-fills the tail
    memcpy(data, sv_cache[slot], (size_t)sv_len[slot]);
    return 1;
}

int save_slot_write(int slot, const void *data, int size)
{
    save_ensure_scan();
    if (slot < 0 || slot >= ICW_SAVE_SLOTS || !data || size <= 0 || size > SV_CACHE) return 0;
    memcpy(sv_cache[slot], data, (size_t)size); sv_len[slot] = size; sv_valid[slot] = 1;
    int persisted = 0;
    int t = sv_type();
    if (t > 0) {
        sv_media = 1;
        if (t == 1) persisted = sv_small_write_slot(slot, t);
        else persisted = sv_raw_write_slot(slot, t);
    }
    if (!persisted) persisted = fat_write_slot(slot, data, size);
    (void)persisted;
    return 1;                               // the RAM mirror also makes the slot work this run
}

int save_slot_erase(int slot)
{
    save_ensure_scan();
    if (slot < 0 || slot >= ICW_SAVE_SLOTS) return 0;
    memset(sv_cache[slot], 0, sizeof sv_cache[slot]); sv_len[slot] = 0; sv_valid[slot] = 0;
    int t = sv_type();
    if (t == 1) {
        u8 zero[SV_SMALL]; memset(zero, 0, sizeof zero);
        sv_chip_write_block(1, sv_slot_addr(slot, 1), zero, SV_SMALL);
    } else if (t == 2) {
        u8 zero[SV_MAX]; memset(zero, 0, sizeof zero);
        sv_chip_write_block(2, sv_slot_addr(slot, 2), zero, SV_MAX);
    } else if (t == 3) {
        sv_chip_rewrite_all(3);
    }
    if (fat_ok()) { char path[32]; fat_name(slot, path, sizeof path); remove(path); }
    return 1;
}

int save_has_media(void)
{
    save_ensure_scan();
    return sv_media || fat_state > 0;
}

int save_write(const void *data, int size) { return save_slot_write(0, data, size); }

int save_read(void *data, int size)
{
    save_ensure_scan();
    if (size < 0 || size > SV_CACHE) return 0;
    memcpy(data, sv_cache[0], (size_t)size);
    return sv_valid[0] && sv_len[0] == size;
}
