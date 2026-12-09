#pragma bank 255
/* Dirt Road Brawler 2 - drawing: fighters streamed into sprite memory a frame at a time, effects, the HUD.
 *
 * Each fighter frame is 40x48 pixels = 15 sprites in 8x16 mode.  Like the arcade games, only the frame being shown
 * is in video memory: every fighter has two 30-tile buffers, the next pose is copied into the hidden one while the
 * other is on screen, and the sprite table switches over at the next vertical blank, so a pose never tears. */

#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>

#include "art.h"
#include "bank.h"
#include "scenes/brawl.h"
#define BRAWL_GEN_DATA
#define BRAWL_GEN_PAL
#include "scenes/brawl_gen.h"
#include "shared/style.h"

extern volatile uint8_t br_hud_on;
extern volatile uint8_t br_palq_flag;
extern uint8_t br_palq[2][24];
void br_isr_install(void);
void br_isr_remove(void);
extern uint8_t *br_vc_dst;
extern const uint8_t *br_vc_src;
extern uint8_t br_vc_bank;
extern uint8_t br_vc_blocks;
void br_vcopy(void);
static uint8_t upload_budget;
static palette_color_t stage_pal[12];
static uint8_t stage_dark;

#define FEET_Y 132
#define SLOT_PJ 30
#define SLOT_FX 34
#define SLOT_STAR 38

static uint8_t shown[2][2]; /* pose in each buffer (255 = nothing) */
static uint8_t shown_kind[2][2];
static uint8_t front[2];
static uint8_t pal_key[2]; /* kind*8 + alt*4 + left-out palette of what is loaded */
static uint8_t hud_hp[2], hud_m[2], hud_w[2], hud_t, hud_c;
static const char *const short_name[5] = {"Duke", "Mae", "Bubba", "Lulu", "Jim"};
static const palette_color_t meter_pal[4] = {RGB(2, 3, 10), RGB(4, 6, 18), RGB(8, 26, 31), RGB(31, 31, 31)};
static const palette_color_t fx_pal[8] = {RGB(0, 0, 0), RGB(31, 31, 31), RGB(31, 27, 4), RGB(31, 6, 4),
                                          RGB(0, 0, 0), RGB(24, 20, 14), RGB(16, 11, 6), RGB(4, 4, 6)};

static void forget(void) {
    uint8_t i;
    for (i = 0; i < 2; i++) {
        shown[i][0] = shown[i][1] = 255;
        front[i] = 0;
        pal_key[i] = 255;
    }
}

void gfx_enter(void) BANKED {
    SPRITES_8x16;
    VBK_REG = 1;
    br_vc_dst = (uint8_t *)0x8000;
    br_vc_bank = BFX_FX_BANK;
    br_vc_src = (const uint8_t *)BFX_FX_ADDR;
    br_vc_blocks = FX_TILES * 16 / 12;
    br_vcopy();
    VBK_REG = 0;
    set_sprite_palette(6, 2, fx_pal);
    br_isr_install();
    forget();
}

void gfx_leave(void) BANKED {
    br_isr_remove();
    SPRITES_8x8;
    HIDE_WIN;
    move_bkg(0, 0);
    style_hide(0);
}

void gfx_set_pals(void) BANKED {
    pal_key[0] = pal_key[1] = 255;
}

static void queue_pal(uint8_t i, uint8_t missing) {
    bf_t *f = &bf[i];
    uint8_t key = (uint8_t)(f->kind * 8 + (f->alt ? 4 : 0) + missing);
    uint8_t k, n = 0;
    const palette_color_t *src;
    uint8_t *dst = br_palq[i];
    if (key == pal_key[i]) {
        return;
    }
    pal_key[i] = key;
    src = &bf_pals[f->kind * 32 + (f->alt ? 16 : 0)];
    disable_interrupts();
    for (k = 0; k < 4; k++) {
        if (k == missing) continue;
        {
            uint8_t c;
            for (c = 0; c < 4; c++) {
                uint16_t v = src[k * 4 + c];
                dst[n++] = (uint8_t)v;
                dst[n++] = (uint8_t)(v >> 8);
            }
        }
    }
    br_palq_flag |= (uint8_t)(1 << i);
    enable_interrupts();
}

void gfx_hide_from(uint8_t slot) BANKED {
    style_hide(slot);
}

static void blank_bg(void) {
    uint8_t row[32];
    uint8_t y;
    for (y = 0; y < 32; y++) row[y] = BRAWL_T_BLANK;
    for (y = 0; y < 18; y++) set_bkg_tiles(0, y, 32, 1, row);
    VBK_REG = 1;
    for (y = 0; y < 32; y++) row[y] = 3;
    for (y = 0; y < 18; y++) set_bkg_tiles(0, y, 32, 1, row);
    VBK_REG = 0;
}

/* menus: plain dark screen, font text, fighters drawn as sprites */
void gfx_menu_screen(void) BANKED {
    style_scene(brawl_tiles, BRAWL_TILE_COUNT);
    set_bkg_palette(0, 4, brawl_bkg_pal);
    blank_bg();
    br_hud_on = 0;
    HIDE_WIN;
    move_bkg(0, 0);
    forget();
}

/* stage: 0 day, 1 dusk, 2 night (moonlight) */
void gfx_fight_screen(uint8_t night) BANKED {
    palette_color_t pal[16];
    const palette_color_t *src;
    uint8_t i, x;
    style_scene(brawl_tiles, BRAWL_TILE_COUNT);
    style_map(0, 0, 32, 16, brawl_map, brawl_attr);
    src = brawl_bkg_pal;
    for (i = 0; i < 16; i++) {
        uint16_t c = src[i];
        uint8_t r = (uint8_t)(c & 31), g = (uint8_t)((c >> 5) & 31), b = (uint8_t)((c >> 10) & 31);
        if (i < 12 && night == 1) {
            /* dusk: warmer and dimmer */
            r = (uint8_t)(r * 7 / 8 + 4);
            g = (uint8_t)(g * 3 / 4);
            b = (uint8_t)(b * 5 / 8 + 3);
        } else if (i < 12 && night == 2) {
            r = (uint8_t)(r * 2 / 5);
            g = (uint8_t)(g * 2 / 5);
            b = (uint8_t)(b * 3 / 5 + 6 > 31 ? 31 : b * 3 / 5 + 6);
        }
        pal[i] = RGB(r, g, b);
        if (i < 12) stage_pal[i] = pal[i];
    }
    stage_dark = 0;
    set_bkg_palette(0, 4, pal);
    set_bkg_palette(4, 1, meter_pal);
    /* HUD in the window, top 16 lines */
    for (x = 0; x < 20; x++) {
        style_cell(x, 0, BRAWL_T_BLANK, 3, 1);
        style_cell(x, 1, BRAWL_T_BLANK, 3, 1);
    }
    move_win(7, 0);
    SHOW_WIN;
    br_hud_on = 1;
    move_bkg(0, 240); /* the stage starts 16 lines down, under the HUD */
    hud_t = 255;
    for (i = 0; i < 2; i++) {
        hud_hp[i] = hud_m[i] = hud_w[i] = 255;
    }
    hud_c = 255;
    forget();
}

static const uint8_t bar_t[9] = {BRAWL_T_BAR0, BRAWL_T_BAR1, BRAWL_T_BAR2, BRAWL_T_BAR3, BRAWL_T_BAR4,
                                 BRAWL_T_BAR5, BRAWL_T_BAR6, BRAWL_T_BAR7, BRAWL_T_BAR8};
static const uint8_t met_t[9] = {BRAWL_T_MET0, BRAWL_T_MET1, BRAWL_T_MET2, BRAWL_T_MET3, BRAWL_T_MET4,
                                 BRAWL_T_MET5, BRAWL_T_MET6, BRAWL_T_MET7, BRAWL_T_MET8};
static const uint8_t pip_t[3] = {BRAWL_T_PIP0, BRAWL_T_PIP1, BRAWL_T_PIP2};

static uint8_t part(uint8_t v, uint8_t k) {
    uint8_t lo = (uint8_t)(k * 8);
    if (v <= lo) return 0;
    v = (uint8_t)(v - lo);
    return v > 8 ? 8 : v;
}

void gfx_hud(uint8_t full, uint8_t timer, uint8_t combo_side) BANKED {
    uint8_t i, k;
    if (full) {
        uint8_t n;
        style_text(0, 1, short_name[bf[0].kind], 3, 1);
        for (n = 0; short_name[bf[1].kind][n]; n++) {
        }
        style_text((uint8_t)(20 - n), 1, short_name[bf[1].kind], 3, 1);
    }
    for (i = 0; i < 2; i++) {
        bf_t *f = &bf[i];
        if (f->hp != hud_hp[i]) {
            uint8_t px = (uint8_t)(f->hp >> 1);
            hud_hp[i] = f->hp;
            for (k = 0; k < 8; k++) {
                uint8_t t = bar_t[part(px, k)];
                if (i) style_cell((uint8_t)(19 - k), 0, t, 0x23, 1);
                else style_cell(k, 0, t, 3, 1);
            }
        }
        if (f->meter != hud_m[i] || (f->meter >= BF_METER && (br_frame & 7) == 0)) {
            uint8_t px = (uint8_t)(f->meter >> 1);
            uint8_t pal = f->meter >= BF_METER ? ((br_frame & 8) ? 3 : 4) : 4;
            hud_m[i] = f->meter;
            for (k = 0; k < 3; k++) {
                uint8_t t = met_t[part(px, k)];
                if (i) style_cell((uint8_t)(14 - k), 1, t, (uint8_t)(pal | 0x20), 1);
                else style_cell((uint8_t)(5 + k), 1, t, pal, 1);
            }
        }
        if (f->wins != hud_w[i]) {
            hud_w[i] = f->wins;
            style_cell(i ? 11 : 8, 0, pip_t[f->wins > 2 ? 2 : f->wins], i ? 0x23 : 3, 1);
        }
    }
    if (timer != hud_t) {
        hud_t = timer;
        style_number(9, 0, timer, 2, 3, 1);
    }
    {
        uint8_t c = bf[combo_side].combo;
        if (c < 2) c = 0;
        if (c != hud_c) {
            hud_c = c;
            if (!c) {
                for (k = 8; k < 12; k++) style_cell(k, 1, BRAWL_T_BLANK, 3, 1);
            } else if (c < 10) {
                style_number(8, 1, c, 1, 3, 1);
                style_text(9, 1, "HIT", 3, 1);
            } else {
                style_number(8, 1, c > 99 ? 99 : c, 2, 3, 1);
                style_text(10, 1, "HT", 3, 1);
            }
        }
    }
}

static void upload(uint8_t i) {
    bf_t *f = &bf[i];
    uint8_t back = (uint8_t)(front[i] ^ 1);
    if (shown[i][front[i]] == f->pose && shown_kind[i][front[i]] == f->kind) {
        return;
    }
    if (shown[i][back] != f->pose || shown_kind[i][back] != f->kind) {
        uint8_t tile = (uint8_t)(i * 60 + back * 30);
        if (!upload_budget) {
            return; /* one new pose per frame; the other fighter shows theirs a frame later */
        }
        upload_budget--;
        br_vc_dst = (uint8_t *)(0x8000 + (uint16_t)tile * 16);
        br_vc_bank = bfx_bank[f->kind];
        br_vc_src = (const uint8_t *)(bfx_addr[f->kind] + (uint16_t)f->pose * BF_FRAME_BYTES);
        br_vc_blocks = BF_FRAME_BYTES / 12;
        br_vcopy();
        shown[i][back] = f->pose;
        shown_kind[i][back] = f->kind;
    }
    front[i] = back;
}

/* draws fighter i with its hip at screen column sx (may be off screen) and feet on line feet.
   Written plainly for the Game Boy CPU: no divisions, one shift per cell. */
static void draw(uint8_t i, int16_t sx, int16_t feet) {
    bf_t *f = &bf[i];
    OAM_item_t *o = &shadow_OAM[(uint8_t)(i * 15)];
    uint16_t idx = (uint16_t)f->kind * BF_POSES + f->pose;
    uint16_t used = bfx_used[idx];
    const uint8_t *ps = &bfx_pal[idx * 4];
    uint8_t cx, cy, tile, pbyte, pbits = 0, top8[3], rowok[3];
    uint8_t flip = f->face ? 0 : S_FLIPX;
    uint8_t pal0 = (uint8_t)(i * 3);
    int16_t top = feet - 47 + 16, x;
    int16_t step = f->face ? 8 : -8;
    upload(i);
    queue_pal(i, (uint8_t)(ps[3] >> 6));
    tile = (uint8_t)(i * 60 + front[i] * 30);
    if (f->shake && br_hitstop) {
        sx += (f->shake & 2) ? 2 : -2;
    }
    for (cy = 0; cy < 3; cy++) {
        int16_t y = top + (int16_t)cy * 16;
        rowok[cy] = y > 0 && y < 160;
        top8[cy] = (uint8_t)y;
    }
    x = f->face ? sx - 15 + 8 : sx + 8 + 8;
    pbyte = ps[0];
    for (cx = 0; cx < 5; cx++) {
        uint8_t xok = x > 0 && x < 168;
        uint8_t x8 = (uint8_t)x;
        for (cy = 0; cy < 3; cy++) {
            uint8_t sel = pbyte & 3;
            if ((used & 1) && xok && rowok[cy]) {
                o->y = top8[cy];
                o->x = x8;
                o->tile = tile;
                o->prop = (uint8_t)((pal0 + sel) | flip);
            } else {
                o->y = 0;
            }
            o++;
            tile += 2;
            used >>= 1;
            pbyte >>= 2;
            if (++pbits == 4) {
                pbits = 0;
                ps++;
                pbyte = *ps;
            }
        }
        x += step;
    }
}

void gfx_fighter_at(uint8_t i, uint8_t sx, uint8_t sy) BANKED {
    upload_budget = 2;
    draw(i, sx, sy);
}

static void pair(uint8_t slot, int16_t x, int16_t y, uint8_t tile, uint8_t prop) {
    OAM_item_t *o = &shadow_OAM[slot];
    uint8_t flip = prop & S_FLIPX;
    if (x <= -8 || x >= 168 || y <= 0 || y >= 160) {
        o[0].y = o[1].y = 0;
        return;
    }
    o[0].x = (uint8_t)x;
    o[1].x = (uint8_t)(x + 8);
    o[0].y = o[1].y = (uint8_t)y;
    o[0].tile = (uint8_t)(flip ? tile + 2 : tile);
    o[1].tile = (uint8_t)(flip ? tile : tile + 2);
    o[0].prop = o[1].prop = (uint8_t)(prop | 0x08); /* effect tiles are in video bank 1 */
    if (x < 0) o[0].y = 0;
}

void gfx_fighters(void) BANKED {
    uint8_t i, star = 0;
    int8_t jig = 0;
    if (br_shake) {
        br_shake--;
        jig = (br_shake & 2) ? 2 : -2;
    }
    move_bkg((uint8_t)(br_cam + jig), 240);
    upload_budget = 1;
    if ((br_flash != 0) != stage_dark) {
        /* a super darkens the stage for a moment, as in Street Fighter Alpha */
        palette_color_t dark[12];
        uint8_t k;
        stage_dark = br_flash != 0;
        for (k = 0; k < 12; k++) {
            uint16_t c = stage_pal[k];
            dark[k] = stage_dark ? (palette_color_t)((c >> 2) & 0x1CE7) : stage_pal[k];
        }
        set_bkg_palette(0, 3, dark);
    }
    for (i = 0; i < 2; i++) {
        bf_t *f = &bf[i];
        int16_t sx = (f->x >> 4) - br_cam - jig;
        draw(i, sx, (int16_t)(FEET_Y - (f->y >> 4)));
        if (f->st == S_DIZZY && !star) {
            star = 1;
            pair(SLOT_STAR, sx - 8 + 8, FEET_Y - 54 + 16, (uint8_t)(FX_STARS0 + ((br_frame & 8) ? 4 : 0)), 6);
        }
    }
    if (!star) {
        shadow_OAM[SLOT_STAR].y = shadow_OAM[SLOT_STAR + 1].y = 0;
    }
    for (i = 0; i < 2; i++) {
        pj_t *p = &pj[i];
        if (p->life) {
            pair((uint8_t)(SLOT_PJ + i * 2), (p->x >> 4) - br_cam - jig, (int16_t)(FEET_Y - p->y - 8 + 16),
                 (uint8_t)(p->gfx + ((br_frame & 4) ? 4 : 0)), (uint8_t)(p->owner * 3 | (p->vx < 0 ? S_FLIPX : 0)));
        } else {
            shadow_OAM[SLOT_PJ + i * 2].y = shadow_OAM[SLOT_PJ + i * 2 + 1].y = 0;
        }
        if (fx[i].t) {
            uint8_t t = fx[i].gfx;
            if (t == FX_HIT0 && fx[i].t < 7) t = FX_HIT1;
            pair((uint8_t)(SLOT_FX + i * 2), (fx[i].x >> 4) - br_cam - jig, (int16_t)(FEET_Y - fx[i].y - 8 + 16), t, 6);
        } else {
            shadow_OAM[SLOT_FX + i * 2].y = shadow_OAM[SLOT_FX + i * 2 + 1].y = 0;
        }
    }
}
