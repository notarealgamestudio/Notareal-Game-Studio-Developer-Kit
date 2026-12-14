// Save data on the SD card / flashcart (FAT via DLDI). Fails gracefully when no card is present.
#include "icw.h"
#include <fat.h>
#include <stdio.h>
#include <string.h>

#define SAVE_MAGIC 0x36574349   // "ICW6": the record now holds the drinks, the banked wage and the work rate, so an old file is refused
static int fat_state;           // 0 untried, 1 ok, -1 unavailable

static int fat_ok(void)
{
    if (!fat_state) fat_state = fatInitDefault() ? 1 : -1;
    return fat_state > 0;
}

int save_write(const void *data, int size)
{
    if (!fat_ok()) return 0;
    FILE *f = fopen("/icw_save.bin", "wb");
    if (!f) return 0;
    u32 m = SAVE_MAGIC;
    int ok = fwrite(&m, 4, 1, f) == 1 && fwrite(data, size, 1, f) == 1;
    fclose(f);
    return ok;
}

int save_read(void *data, int size)
{
    if (!fat_ok()) return 0;
    FILE *f = fopen("/icw_save.bin", "rb");
    if (!f) return 0;
    u32 m = 0;
    int ok = fread(&m, 4, 1, f) == 1 && m == SAVE_MAGIC && fread(data, size, 1, f) == 1;
    fclose(f);
    return ok;
}
