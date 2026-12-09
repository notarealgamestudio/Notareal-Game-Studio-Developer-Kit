/* Super Moonlight Holler - text layer: HUD, dialogue boxes, menus, shops, the bag */
#include <snes.h>
#include <string.h>
#include "game.h"

#define TPRIO 0x2000
u16 ui_busy, hud_dirty, say_item, say_player;
u8 text_buf[400];
static u8 sub_buf[40];
u16 say_num;
static u16 icon_item[64];       /* what is loaded in each icon slot */

/* ------------------------------------------------------------------ low level */
void ui_init(void) {
    eng_src = font_ptr[0];
    eng_srcb = font_ptr[1];
    eng_dst = 0x4000;
    eng_len = FONT_BYTES;
    eng_vram();
    eng_src = text_pal_ptr[0];
    eng_srcb = text_pal_ptr[1];
    eng_dst = 0;
    eng_len = 64;
    eng_cgram();
    /* item icon palette = sprite palette 7 */
    eng_src = icons_ptr[4];
    eng_srcb = icons_ptr[5];
    eng_dst = (u16)&pal_ram[7 * 16];
    eng_dstb = 0x7E;
    eng_len = 32;
    eng_copy();
    pal_dirty |= 0x80;
    memset(bg3map, 0, 2048);
    memset(icon_item, 0xFF, sizeof(icon_item));
    oam_base = 40;
    bg3_dirty = 1;
}

/* a text's place: offsets with bit 15 set are in the second bank's blob */
static void text_src(u16 id) {
    u16 o = text_off[id], hi = o >> 15;     /* not 'o & 0x8000': the compiler drops that test */
    if (hi) {
        eng_src = text_blob_ptr[2] + (o & 0x7FFF);
        eng_srcb = text_blob_ptr[3];
    } else {
        eng_src = text_blob_ptr[0] + o;
        eng_srcb = text_blob_ptr[1];
    }
}

u16 text_load(u16 id) {
    text_src(id);
    eng_dst = (u16)text_buf;
    eng_dstb = 0x7E;
    eng_len = 399;
    eng_copy();
    return 0;
}

static void sub_load(u16 id) {
    text_src(id);
    eng_dst = (u16)sub_buf;
    eng_dstb = 0x7E;
    eng_len = 39;
    eng_copy();
}

static void put(u16 x, u16 y, u16 tile, u16 pal) {
    bg3map[y * 32 + x] = tile | (pal << 10) | TPRIO;
}

static u16 glyph(u8 c) {
    return c - TEXT_BASE + GLYPH0;
}

void ui_text_at(u16 x, u16 y, u16 id, u16 pal) {
    u16 i;
    sub_load(id);
    for (i = 0; sub_buf[i] >= TEXT_BASE && i < 38; i++) put(x + i, y, glyph(sub_buf[i]), pal);
    bg3_dirty = 1;
}

static u16 text_len(u16 id) {
    u16 i;
    sub_load(id);
    for (i = 0; sub_buf[i] >= TEXT_BASE && i < 38; i++) {
    }
    return i;
}

/* digit glyphs come after the 26 + 26 letters and the space */
#define G_DIGIT (GLYPH0 + 53)
#define G_COLON (GLYPH0 + 66)

void ui_put(u16 x, u16 y, u16 tile, u16 pal) {
    put(x, y, tile, pal);
    bg3_dirty = 1;
}

/* a price tag: $D.CC (cents) */
void ui_price_at(u16 x, u16 y, u16 cents, u16 pal) {
    u16 d = 0, c = cents;
    while (c >= 100) {
        c -= 100;
        d++;
    }
    put(x, y, GLYPH0 + 73, pal);
    if (d >= 10) {
        ui_num_at(x + 1, y, d, 2, pal);
        x++;
    } else {
        ui_num_at(x + 1, y, d, 1, pal);
    }
    put(x + 2, y, GLYPH0 + 64, pal);
    put(x + 3, y, G_DIGIT + (c / 10), pal);
    put(x + 4, y, G_DIGIT + (c % 10), pal);
    bg3_dirty = 1;
}

/* digits by subtraction (cheap on this CPU, and avoids the compiler's division helper) */
void ui_num_at(u16 x, u16 y, u16 v, u16 digits, u16 pal) {
    u16 i, d, t, pos;
    pos = x + digits - 1;
    for (i = 0; i < digits; i++) {
        t = GLYPH0;
        if (v != 0 || i == 0) {
            u16 q = 0;
            d = v;
            while (d >= 100) {
                d -= 100;
                q += 10;
            }
            while (d >= 10) {
                d -= 10;
                q += 1;
            }
            t = G_DIGIT + d;
            v = q;
        }
        put(pos, y, t, pal);
        pos--;
    }
    bg3_dirty = 1;
}

void ui_box(u16 x, u16 y, u16 w, u16 h) {
    u16 i, j;
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            u16 t = UI_PAPER;
            if (j == 0) t = i == 0 ? UI_TL : (i == w - 1 ? UI_TR : UI_T);
            else if (j == h - 1) t = i == 0 ? UI_BL : (i == w - 1 ? UI_BR : UI_B);
            else if (i == 0) t = UI_L;
            else if (i == w - 1) t = UI_R;
            put(x + i, y + j, t, 0);
        }
    }
    bg3_dirty = 1;
}

void clear_rect(u16 x, u16 y, u16 w, u16 h) {
    u16 i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) bg3map[(y + j) * 32 + x + i] = 0;
    bg3_dirty = 1;
}

void ui_clear_box(void) {
    clear_rect(0, 18, 32, 10);
    hud_dirty = 1;
}

void ui_wait_frames(u16 n) {
    while (n--) wait_frame();
}

void ui_fade(u16 out) {
    s16 b;
    if (out) {
        for (b = 15; b >= 0; b -= 3) {
            setBrightness(b);
            wait_frame();
        }
        setBrightness(0);
    } else {
        for (b = 0; b <= 15; b += 3) {
            setBrightness(b);
            wait_frame();
        }
        setBrightness(15);
    }
}

/* ------------------------------------------------------------------ item icons (sprites) */
static void icon_load(u16 slot, u16 item) {
    u16 tile, src, bank;
    if (icon_item[slot] == item) return;
    icon_item[slot] = item;
    tile = 256 + (slot & 7) * 2 + (slot >> 3) * 32;
    if (item < ICONS_SPLIT) {
        src = icons_ptr[0] + item * 128;
        bank = icons_ptr[1];
    } else {
        src = icons_ptr[2] + (item - ICONS_SPLIT) * 128;
        bank = icons_ptr[3];
    }
    eng_src = src;
    eng_srcb = bank;
    eng_dst = 0x6000 + tile * 16;
    eng_len = 64;
    eng_qvram();
    eng_src = src + 64;
    eng_dst = 0x6000 + (tile + 16) * 16;
    eng_qvram();
}

static void icon_show(u16 oam, u16 slot, u16 x, u16 y, u16 item) {
    u16 tile = 256 + (slot & 7) * 2 + (slot >> 3) * 32;
    if (!item) {
        oamSetVisible(oam * 4, OBJ_HIDE);
        return;
    }
    icon_load(slot, item);
    if (ui_busy && y < 200) {
        /* the text layer is drawn above sprites: open a window in it */
        u16 cx = x >> 3, cy = (y + 1) >> 3;
        bg3map[cy * 32 + cx] = 0;
        bg3map[cy * 32 + cx + 1] = 0;
        bg3map[(cy + 1) * 32 + cx] = 0;
        bg3map[(cy + 1) * 32 + cx + 1] = 0;
        if (y & 7) {
            bg3map[(cy + 2) * 32 + cx] = 0;
            bg3map[(cy + 2) * 32 + cx + 1] = 0;
        }
        bg3_dirty = 1;
    }
    oamSet(oam * 4, x, y, 3, 0, 0, tile, 7);
    oamSetEx(oam * 4, OBJ_SMALL, OBJ_SHOW);
}

void ui_icon_show(u16 oam, u16 slot, u16 x, u16 y, u16 item) {
    icon_show(oam, slot, x, y, item);
}

/* a raw icon sprite (no window in the text layer) for minigames */
void ui_icon_put(u16 oam, u16 slot, u16 x, u16 y, u16 item) {
    u16 tile = 256 + (slot & 7) * 2 + (slot >> 3) * 32;
    icon_load(slot, item);
    oamSet(oam * 4, x, y, 3, 0, 0, tile, 7);
    oamSetEx(oam * 4, OBJ_SMALL, OBJ_SHOW);
}

void ui_put_name(u16 x, u16 y, u16 p, u16 pal) {
    ui_put_str(x, y, pl[p].name, pal);
}

void ui_put_str(u16 x, u16 y, u8 *nm, u16 pal) {
    u16 k;
    for (k = 0; k < 9; k++) put(x + k, y, (nm[k] && k < 8) ? GLYPH0 + nm[k] - 1 : UI_PAPER, pal);
    bg3_dirty = 1;
}

void icons_hide(u16 from, u16 to) {
    u16 i;
    for (i = from; i < to; i++) oamSetVisible(i * 4, OBJ_HIDE);
}

/* ------------------------------------------------------------------ the HUD */
static u16 last_min = 0xFFFF;
static const u16 day_word[7] = {W_MON, W_TUE, W_WED, W_THU, W_FRI, W_SAT, W_SUN};

void ui_hud_force(void) {
    hud_dirty = 1;
    last_min = 0xFFFF;
}

static void hud_player(u16 p, u16 x0) {
    u16 item = pl[p].item[pl[p].sel], n, e, k;
    clear_rect(x0, 25, 14, 2);
    if (item) {
        ui_text_at(x0 + 3, 25, item_name[item], 1);
        if (pl[p].count[pl[p].sel] > 1) ui_num_at(x0 + 3, 26, pl[p].count[pl[p].sel], 2, 1);
    }
    e = pl[p].energy;
    n = (e * 32) / pl[p].energy_max;
    for (k = 0; k < 4; k++) {
        u16 v = n > 8 ? 8 : n;
        put(x0 + 7 + k, 26, UI_BAR0 + v, e < 40 ? 3 : 2);
        n -= v;
    }
    icon_show(p, p, x0 * 8 + 4, 196, item);
}

void ui_hud(void) {
    u16 h, m, pm;
    if (ui_busy) return;
    if ((minutes / 10) != last_min) {
        last_min = minutes / 10;
        hud_dirty = 1;
        /* evening light outdoors: subtract colour after 6pm */
        if (!(area_flags & F_INDOOR) && minutes > 720) {
            u16 d = (minutes - 720) / 30;
            if (d > 10) d = 10;
            REG_CGWSEL = 0x00;
            REG_CGADSUB = 0x80 | 0x33;
            REG_COLDATA = 0x20 | d;
            REG_COLDATA = 0x40 | d;
            REG_COLDATA = 0x80 | (d >> 1);
        } else {
            REG_CGADSUB = 0;
        }
    }
    if (!hud_dirty) return;
    hud_dirty = 0;
    ui_box(20, 0, 12, 5);
    ui_text_at(21, 1, day_word[weekday()], 0);
    ui_text_at(25, 1, W_DAY, 0);
    ui_num_at(28, 1, day, 2, 0);
    h = 6 + minutes / 60;
    m = (minutes % 60) / 10;
    pm = (h >= 12 && h < 24);
    h = h % 12;
    if (!h) h = 12;
    ui_num_at(25, 2, h, 2, 0);
    put(27, 2, G_COLON, 0);
    ui_num_at(28, 2, m, 1, 0);
    ui_num_at(29, 2, 0, 1, 0);
    put(30, 2, GLYPH0 + (pm ? 16 : 1), 0);
    put(31, 1, minutes > 720 ? UI_MOON : UI_SUN, 0);
    /* on the clock / at lunch / off */
    ui_text_at(21, 3, job.on_lunch ? W_LUNCH : (job.clocked ? W_SHIFT : W_OFF), job.clocked ? 2 : 0);
    put(27, 3, UI_COIN, 0);
    ui_num_at(28, 3, gold, 4, 0);
    hud_player(0, 0);
    if (two_player) hud_player(1, 17);
    else {
        clear_rect(17, 25, 14, 2);
        oamSetVisible(4, OBJ_HIDE);
    }
}

/* ------------------------------------------------------------------ dialogue */
static void name_tag(u16 name_id) {
    u16 n;
    if (!name_id) return;
    n = text_len(name_id);
    ui_box(1, 18, n + 2, 3);
    ui_text_at(2, 19, name_id, 0);
}

static u16 any_key(void) {
    return (pad_hit[0] | pad_hit[1]) & (KEY_A | KEY_B);
}

void ui_say_num(u16 id, u16 name_id, u16 num) {
    say_num = num;
    ui_say(id, name_id);
}

static u16 say_x, say_y;

static void say_put(u16 g) {
    put(say_x++, say_y, g, 0);
}

static void say_special(u8 c) {
    u16 k;
    if (c == TXT_NAME) {
        u8 *nm = pl[say_player].name;
        for (k = 0; nm[k] && k < 9; k++) say_put(GLYPH0 + nm[k] - 1);
    } else if (c == TXT_NAME2) {
        u8 *nm = pl[1].name;
        for (k = 0; nm[k] && k < 9; k++) say_put(GLYPH0 + nm[k] - 1);
    } else if (c == TXT_NUM) {
        u16 v = say_num, d = 1;
        while (v / d >= 10) d *= 10;
        while (d) {
            say_put(G_DIGIT + (v / d) % 10);
            d /= 10;
        }
    } else if (c == TXT_ITEM) {
        sub_load(item_name[say_item]);
        for (k = 0; sub_buf[k] >= TEXT_BASE; k++) say_put(glyph(sub_buf[k]));
    }
}

void ui_say(u16 id, u16 name_id) {
    u16 i = 0;
    u8 c;
    ui_busy = 1;
    text_load(id);
    while (1) {
        clear_rect(0, 18, 32, 10);
        icons_hide(0, 2);
        ui_box(0, 20, 32, 6);
        name_tag(name_id);
        sfx(SFX_TALK);
        say_x = 1;
        say_y = 21;
        while (1) {
            c = text_buf[i++];
            if (c == TXT_END || c == TXT_PAGE) break;
            if (c == TXT_NL) {
                say_x = 1;
                say_y++;
                continue;
            }
            if (c < TEXT_BASE) {
                say_special(c);
                continue;
            }
            say_put(glyph(c));
            bg3_dirty = 1;
            /* letters appear one by one; hold A to rush */
            if (!(pad_now[0] & KEY_A) && (i & 1)) wait_frame();
        }
        put(30, 24, c == TXT_PAGE ? UI_MORE : UI_ARROW, 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!any_key());
        sfx(SFX_MENU_MOVE);
        if (c == TXT_END) break;
    }
    clear_rect(0, 18, 32, 10);
    ui_busy = 0;
    say_num = 0;
    ui_hud_force();
}

/* ------------------------------------------------------------------ menus */
u16 ui_menu(u16 n, u16 *labels, u16 title) {
    u16 i, w = 6, sel = 0, x0, y0;
    ui_busy = 1;
    for (i = 0; i < n; i++) {
        u16 l = text_len(labels[i]);
        if (l + 4 > w) w = l + 4;
    }
    x0 = 31 - w;
    y0 = 19 - n;
    ui_box(x0, y0, w, n + 2);
    for (i = 0; i < n; i++) ui_text_at(x0 + 2, y0 + 1 + i, labels[i], 0);
    (void)title;
    while (1) {
        for (i = 0; i < n; i++) put(x0 + 1, y0 + 1 + i, i == sel ? UI_ARROW : UI_PAPER, 0);
        bg3_dirty = 1;
        wait_frame();
        if (pad_hit[ui_pad] & (KEY_UP | KEY_DOWN)) sfx(SFX_MENU_MOVE);
        if (pad_hit[ui_pad] & KEY_UP) sel = sel ? sel - 1 : n - 1;
        if (pad_hit[ui_pad] & KEY_DOWN) sel = sel + 1 < n ? sel + 1 : 0;
        if (pad_hit[ui_pad] & (KEY_A | KEY_START)) {
            sfx(SFX_MENU_OK);
            break;
        }
        if (pad_hit[ui_pad] & KEY_B) {
            sfx(SFX_MENU_BACK);
            sel = n - 1;
            break;
        }
    }
    clear_rect(x0, y0, w, n + 2);
    ui_busy = 0;
    ui_hud_force();
    return sel;
}

u16 ui_yesno(u16 id) {
    u16 labels[2], i = 0, r;
    u8 c;
    labels[0] = W_YES;
    labels[1] = W_NO;
    ui_busy = 1;
    text_load(id);
    clear_rect(0, 18, 32, 10);
    ui_box(0, 20, 32, 6);
    say_x = 1;
    say_y = 21;
    while ((c = text_buf[i++]) != TXT_END) {
        if (c == TXT_NL || c == TXT_PAGE) {
            say_x = 1;
            say_y++;
            continue;
        }
        if (c < TEXT_BASE) say_special(c);
        else say_put(glyph(c));
    }
    r = ui_menu(2, labels, 0);
    clear_rect(0, 18, 32, 10);
    return r == 0;
}

/* ------------------------------------------------------------------ shops */
static u16 shop_items[24];
/* shop prices in whole dollars; selling your finds gets half */
static u16 buy_price(u16 it) {
    u16 d = item_price[it] / 100;
    return d ? d : 1;
}
static u16 sell_price(u16 it) {
    u16 d = item_price[it] / 200;
    if (item_kind[it] == IK_FOOD) return 0;
    return d ? d : 1;
}

void ui_shop(u16 shop) {
    u16 n = 0, sel = 0, top = 0, i, tab = 0, k;
    u8 list[40];
    eng_src = shop_tab[shop * 2];
    eng_srcb = shop_tab[shop * 2 + 1];
    eng_dst = (u16)list;
    eng_dstb = 0x7E;
    eng_len = 40;
    eng_copy();
    for (i = 0; list[i] && n < 24 && i < 40; i++) {
        shop_items[n++] = list[i];
    }
    ui_say(MSG_SHOP_BUY, 0);
    ui_busy = 1;
    icons_hide(0, 2);
    while (1) {
        u16 count = tab ? INV : n;
        clear_rect(0, 0, 32, 28);
        ui_box(1, 1, 30, 19);
        ui_text_at(3, 2, tab ? W_SELL : W_BUY, 0);
        put(20, 2, UI_COIN, 0);
        ui_num_at(22, 2, gold, 6, 0);
        for (i = 0; i < 7; i++) {
            u16 idx = top + i, it = 0, price, y = 4 + i * 2;
            if (idx < count) it = tab ? pl[0].item[idx] : shop_items[idx];
            put(2, y, (idx == sel && idx < count) ? UI_ARROW : UI_PAPER, 0);
            if (it) {
                price = tab ? sell_price(it) : buy_price(it);
                ui_text_at(7, y, item_name[it], 0);
                ui_num_at(24, y, price, 5, 0);
                if (tab) ui_num_at(20, y, pl[0].count[idx], 2, 0);
            }
            icon_show(2 + i, 26 + i, 32, y * 8 - 4, it);
        }
        ui_text_at(2, 18, W_SHOPKEYS, 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!(pad_hit[ui_pad] & (KEY_UP | KEY_DOWN | KEY_A | KEY_B | KEY_L | KEY_R)));
        if (pad_hit[ui_pad] & KEY_B) {
            sfx(SFX_MENU_BACK);
            break;
        }
        if (pad_hit[ui_pad] & (KEY_UP | KEY_DOWN | KEY_L | KEY_R)) sfx(SFX_MENU_MOVE);
        if (pad_hit[ui_pad] & (KEY_L | KEY_R)) {
            tab ^= 1;
            sel = top = 0;
            continue;
        }
        if ((pad_hit[ui_pad] & KEY_UP) && sel) sel--;
        if ((pad_hit[ui_pad] & KEY_DOWN) && sel + 1 < count) sel++;
        if (sel < top) top = sel;
        if (sel >= top + 7) top = sel - 6;
        if (pad_hit[ui_pad] & KEY_A) {
            if (tab) {
                u16 it = pl[0].item[sel];
                if (it && sell_price(it)) {
                    gold += sell_price(it);
                    inv_take(0, sel, 0);
                    sfx(SFX_COIN);
                } else {
                    sfx(SFX_ERROR);
                }
            } else if (sel < n) {
                u16 it = shop_items[sel], price = buy_price(it);
                if (gold < price) {
                    sfx(SFX_ERROR);
                    ui_say(MSG_POOR, 0);
                    ui_busy = 1;
                } else if (inv_add(0, it, 1)) {
                    gold -= price;
                    sfx(SFX_COIN);
                    if (item_kind[it] == IK_TOY) {
                        toys_check(ui_pad, it);
                        ui_busy = 1;
                    }
                }
            }
        }
    }
    icons_hide(2, 9);
    clear_rect(0, 0, 32, 28);
    ui_busy = 0;
    ui_hud_force();
}

/* ------------------------------------------------------------------ the bag: 24 slots; A picks two slots to swap,
   the slot under the cursor becomes the held item */
void ui_bag(u16 p) {
    u16 sel = pl[p].sel, i, held = 0xFF;
    ui_busy = 1;
    icons_hide(0, 2);
    while (1) {
        clear_rect(0, 0, 32, 28);
        ui_box(2, 3, 28, 17);
        ui_text_at(4, 4, W_BAG, 0);
        for (i = 0; i < INV; i++) {
            u16 x = 4 + (i % 6) * 4, y = 6 + (i / 6) * 3;
            put(x - 1, y, i == sel ? UI_ARROW : UI_PAPER, 0);
            if (i == held) put(x + 2, y, UI_HEART, 3);
            icon_show(2 + i, 2 + i, x * 8, y * 8 - 8, pl[p].item[i]);
            if (pl[p].item[i] && pl[p].count[i] > 1) ui_num_at(x + 1, y + 1, pl[p].count[i], 2, 0);
        }
        if (pl[p].item[sel]) ui_text_at(4, 18, item_name[pl[p].item[sel]], 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!(pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A | KEY_B | KEY_X)));
        if (pad_hit[p] & (KEY_B | KEY_X)) {
            sfx(SFX_MENU_BACK);
            break;
        }
        if (pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) sfx(SFX_MENU_MOVE);
        if (pad_hit[p] & KEY_A) sfx(SFX_PICKUP);
        if ((pad_hit[p] & KEY_LEFT) && (sel % 6)) sel--;
        if ((pad_hit[p] & KEY_RIGHT) && (sel % 6) < 5) sel++;
        if ((pad_hit[p] & KEY_UP) && sel >= 6) sel -= 6;
        if ((pad_hit[p] & KEY_DOWN) && sel < 18) sel += 6;
        if (pad_hit[p] & KEY_A) {
            if (held == 0xFF) held = sel;
            else {
                u16 it = pl[p].item[held];
                u8 c = pl[p].count[held];
                pl[p].item[held] = pl[p].item[sel];
                pl[p].count[held] = pl[p].count[sel];
                pl[p].item[sel] = it;
                pl[p].count[sel] = c;
                held = 0xFF;
            }
        }
    }
    pl[p].sel = sel;
    icons_hide(2, 2 + INV);
    clear_rect(0, 0, 32, 28);
    ui_busy = 0;
    ui_hud_force();
}

void ui_icons(void) {
}
