/* PC test harness: a software Game Boy Color PPU plus scripted input.
 *
 *   ./lw_host script.txt outdir
 * script lines:  <frames> <keys>   hold keys (letters U D L R A B S=start E=select, '-' = none)
 *                shot <name>       write outdir/<name>.ppm of the current frame
 *                tap <keys>        hold 1 frame then release 1 frame
 *                # comment
 * The game's main() is compiled as game_main(). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <gb/cgb.h>
#include <gb/gb.h>

uint8_t _current_bank = 1;
uint8_t _cpu = CGB_TYPE;
uint8_t LCDC_REG, STAT_REG, SCX_REG, SCY_REG, WX_REG, WY_REG, LY_REG, BGP_REG, OBP0_REG, OBP1_REG, VBK_REG;
uint8_t NR10_REG, NR11_REG, NR12_REG, NR13_REG, NR14_REG, NR21_REG, NR22_REG, NR23_REG, NR24_REG;
uint8_t NR30_REG, NR31_REG, NR32_REG, NR33_REG, NR34_REG, NR41_REG, NR42_REG, NR43_REG, NR44_REG;
uint8_t NR50_REG, NR51_REG, NR52_REG;
OAM_item_t shadow_OAM[40];
uint8_t host_sram[0x2000];

static uint8_t vram[2][384 * 16];
static uint8_t bgmap[2][1024], winmap[2][1024];
static uint16_t bgpal[32], sppal[32];
static uint8_t screen[144][160][3];

unsigned long host_frame;
volatile uint16_t sys_time;
static FILE *script;
static const char *outdir;
static uint8_t held;
static long hold_left;
static jmp_buf done;
static int pending_tap;

static int tile_abs(int t, int sprite) { return sprite ? t : (t < 128 ? 256 + t : t); }

void set_bkg_data(uint8_t first, uint8_t n, const uint8_t *d) {
    int i;
    for (i = 0; i < n; i++) memcpy(&vram[VBK_REG & 1][tile_abs((uint8_t)(first + i), 0) * 16], d + i * 16, 16);
}
void set_sprite_data(uint8_t first, uint8_t n, const uint8_t *d) {
    int i;
    for (i = 0; i < n; i++) memcpy(&vram[VBK_REG & 1][tile_abs((uint8_t)(first + i), 1) * 16], d + i * 16, 16);
}
static void put_map(uint8_t *m, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *t) {
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) m[((y + j) & 31) * 32 + ((x + i) & 31)] = t[j * w + i];
}
void set_bkg_tiles(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *t) { put_map(bgmap[VBK_REG & 1], x, y, w, h, t); }
void set_win_tiles(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *t) { put_map(winmap[VBK_REG & 1], x, y, w, h, t); }
uint8_t *set_bkg_tile_xy(uint8_t x, uint8_t y, uint8_t t) { put_map(bgmap[VBK_REG & 1], x, y, 1, 1, &t); return 0; }
uint8_t *set_win_tile_xy(uint8_t x, uint8_t y, uint8_t t) { put_map(winmap[VBK_REG & 1], x, y, 1, 1, &t); return 0; }
void fill_bkg_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) set_bkg_tile_xy((uint8_t)(x + i), (uint8_t)(y + j), t);
}
void fill_win_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) set_win_tile_xy((uint8_t)(x + i), (uint8_t)(y + j), t);
}
void move_bkg(uint8_t x, uint8_t y) { SCX_REG = x; SCY_REG = y; }
void move_win(uint8_t x, uint8_t y) { WX_REG = x; WY_REG = y; }
void set_bkg_palette(uint8_t first, uint8_t n, const palette_color_t *p) { memcpy(&bgpal[first * 4], p, n * 8); }
void set_sprite_palette(uint8_t first, uint8_t n, const palette_color_t *p) { memcpy(&sppal[first * 4], p, n * 8); }
void cpu_fast(void) {}
void cpu_slow(void) {}
void delay(uint16_t ms) { (void)ms; }
void disable_interrupts(void) {}
void enable_interrupts(void) {}

static int pix(int bank, int abs, int x, int y) {
    const uint8_t *t = &vram[bank][abs * 16 + y * 2];
    int b = 7 - x;
    return ((t[0] >> b) & 1) | (((t[1] >> b) & 1) << 1);
}
static void rgb(uint16_t c, uint8_t *o) {
    o[0] = (uint8_t)((c & 31) * 255 / 31);
    o[1] = (uint8_t)(((c >> 5) & 31) * 255 / 31);
    o[2] = (uint8_t)(((c >> 10) & 31) * 255 / 31);
}

static void render(void) {
    static int bgcol[144][160], bgpri[144][160];
    int x, y, i;
    for (y = 0; y < 144; y++)
        for (x = 0; x < 160; x++) {
            int c = 0, pal = 0, pri = 0;
            int win = (LCDC_REG & 0x20) && y >= WY_REG && x >= WX_REG - 7;
            if ((LCDC_REG & 0x01) || win) {
                int mx, my;
                const uint8_t *m, *a;
                if (win) {
                    mx = x - (WX_REG - 7);
                    my = y - WY_REG;
                    m = winmap[0];
                    a = winmap[1];
                } else {
                    mx = (x + SCX_REG) & 255;
                    my = (y + SCY_REG) & 255;
                    m = bgmap[0];
                    a = bgmap[1];
                }
                {
                    int idx = (my >> 3) * 32 + (mx >> 3);
                    int at = a[idx], tx = mx & 7, ty = my & 7;
                    if (at & 0x20) tx = 7 - tx;
                    if (at & 0x40) ty = 7 - ty;
                    c = pix((at >> 3) & 1, tile_abs(m[idx], 0), tx, ty);
                    pal = at & 7;
                    pri = (at & 0x80) && c;
                }
            }
            bgcol[y][x] = c;
            bgpri[y][x] = pri;
            rgb(bgpal[pal * 4 + c], screen[y][x]);
        }
    if (LCDC_REG & 0x02) {
        int tall = (LCDC_REG & 0x04) ? 16 : 8;
        for (i = 39; i >= 0; i--) {
            const OAM_item_t *o = &shadow_OAM[i];
            int sx = o->x - 8, sy = o->y - 16, px, py;
            if (o->y == 0 || o->y >= 160 || o->x == 0 || o->x >= 168) continue;
            for (py = 0; py < tall; py++)
                for (px = 0; px < 8; px++) {
                    int X = sx + px, Y = sy + py, tx = px, ty = py, t = o->tile, c;
                    if (X < 0 || X >= 160 || Y < 0 || Y >= 144) continue;
                    if (o->prop & 0x20) tx = 7 - tx;
                    if (o->prop & 0x40) ty = tall - 1 - ty;
                    if (tall == 16) t = (t & 0xFE) | (ty >= 8);
                    c = pix((o->prop >> 3) & 1, tile_abs(t, 1), tx, ty & 7);
                    if (!c) continue;
                    if (bgpri[Y][X] || ((o->prop & 0x80) && bgcol[Y][X])) continue;
                    rgb(sppal[(o->prop & 7) * 4 + c], screen[Y][X]);
                }
        }
    }
    if (!(LCDC_REG & 0x80)) memset(screen, 255, sizeof(screen));
}

static void shot(const char *name) {
    char path[512];
    FILE *f;
    render();
    snprintf(path, sizeof(path), "%s/%s.ppm", outdir, name);
    f = fopen(path, "wb");
    fprintf(f, "P6 160 144 255\n");
    fwrite(screen, sizeof(screen), 1, f);
    fclose(f);
}

static uint8_t keys_of(const char *s) {
    uint8_t k = 0;
    for (; *s; s++) {
        switch (*s) {
        case 'U': k |= J_UP; break;
        case 'D': k |= J_DOWN; break;
        case 'L': k |= J_LEFT; break;
        case 'R': k |= J_RIGHT; break;
        case 'A': k |= J_A; break;
        case 'B': k |= J_B; break;
        case 'S': k |= J_START; break;
        case 'E': k |= J_SELECT; break;
        }
    }
    return k;
}

static void next_command(void) {
    char line[256], a[128], b[128];
    while (hold_left <= 0) {
        if (pending_tap) {
            pending_tap = 0;
            held = 0;
            hold_left = 1;
            return;
        }
        if (!fgets(line, sizeof(line), script)) longjmp(done, 1);
        if (line[0] == '#' || line[0] == '\n') continue;
        a[0] = b[0] = 0;
        sscanf(line, "%127s %127s", a, b);
        if (!strcmp(a, "dump")) {
            extern void dbg_dump(void);
            dbg_dump();
        } else if (!strcmp(a, "shot")) {
            shot(b);
        } else if (!strcmp(a, "tap")) {
            held = keys_of(b);
            hold_left = 1;
            pending_tap = 1;
        } else {
            hold_left = atol(a);
            held = keys_of(b);
        }
    }
}

uint8_t joypad(void) { return held; }

void wait_vbl_done(void) {
    host_frame++;
    sys_time++;
    hold_left--;
    next_command();
}

extern void game_main(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s script outdir\n", argv[0]);
        return 2;
    }
    script = fopen(argv[1], "r");
    outdir = argv[2];
    if (!script) return 2;
    if (getenv("LW_SRAM")) {
        FILE *f = fopen(getenv("LW_SRAM"), "rb");
        if (f) {
            fread(host_sram, 1, sizeof(host_sram), f);
            fclose(f);
        }
    }
    if (setjmp(done)) {
        printf("script done at frame %lu\n", host_frame);
        if (getenv("LW_SRAM")) {
            FILE *f = fopen(getenv("LW_SRAM"), "wb");
            fwrite(host_sram, 1, sizeof(host_sram), f);
            fclose(f);
        }
        return 0;
    }
    next_command();
    game_main();
    return 0;
}

/* ---- extra API used by the retroable runtime */
#include <gb/metasprites.h>
void scroll_bkg(int8_t x, int8_t y) { SCX_REG = (uint8_t)(SCX_REG + x); SCY_REG = (uint8_t)(SCY_REG + y); }
void move_sprite(uint8_t nb, uint8_t x, uint8_t y) { shadow_OAM[nb].x = x; shadow_OAM[nb].y = y; }
void set_sprite_tile(uint8_t nb, uint8_t t) { shadow_OAM[nb].tile = t; }
void set_sprite_prop(uint8_t nb, uint8_t p) { shadow_OAM[nb].prop = p; }
void hide_sprite(uint8_t nb) { shadow_OAM[nb].y = 0; }
void set_sprite_palette_entry(uint8_t pal, uint8_t idx, palette_color_t c) { sppal[pal * 4 + idx] = c; }
void set_bkg_palette_entry(uint8_t pal, uint8_t idx, palette_color_t c) { bgpal[pal * 4 + idx] = c; }
uint8_t move_metasprite_ex(const metasprite_t *ms, uint8_t base_tile, uint8_t base_prop, uint8_t base_sprite, uint8_t x, uint8_t y) {
    uint8_t n = 0;
    for (; ms->dy != metasprite_end; ms++, n++) {
        x = (uint8_t)(x + ms->dx);
        y = (uint8_t)(y + ms->dy);
        shadow_OAM[base_sprite + n].x = x;
        shadow_OAM[base_sprite + n].y = y;
        shadow_OAM[base_sprite + n].tile = (uint8_t)(base_tile + ms->dtile);
        shadow_OAM[base_sprite + n].prop = (uint8_t)(base_prop ^ ms->props);
    }
    return n;
}

uint8_t AUD3WAVE[16];
void add_VBL(int_handler h) { (void)h; }
