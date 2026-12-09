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

static void clear_rect(u16 x, u16 y, u16 w, u16 h) {
    u16 i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) bg3map[(y + j) * 32 + x + i] = 0;
    bg3_dirty = 1;
}

void ui_clear_rect(u16 x, u16 y, u16 w, u16 h) {
    clear_rect(x, y, w, h);
}

void ui_arrow_at(u16 x, u16 y, u16 on) {
    put(x, y, on ? UI_ARROW : UI_PAPER, 0);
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

static void icons_hide(u16 from, u16 to) {
    u16 i;
    for (i = from; i < to; i++) oamSetVisible(i * 4, OBJ_HIDE);
}

/* ------------------------------------------------------------------ the HUD */
static u16 last_min = 0xFFFF;

void ui_hud_force(void) {
    hud_dirty = 1;
    last_min = 0xFFFF;
}

static void hud_player(u16 p, u16 x0) {
    u16 item = pl[p].item[pl[p].sel], n, e, k;
    clear_rect(x0, 25, 14, 2);
    if (item) {
        ui_text_at(x0 + 3, 25, item_name[item], 1);
        if (pl[p].count[pl[p].sel] > 1 && item_kind[item] != IK_TOOL) ui_num_at(x0 + 3, 26, pl[p].count[pl[p].sel], 2, 1);
        if (item == IT_WATERING_CAN) ui_num_at(x0 + 3, 26, can_water, 2, 1);
    }
    e = pl[p].energy;
    n = (e * 32) / pl[p].energy_max;
    for (k = 0; k < 4; k++) {
        u16 v = n > 8 ? 8 : n;
        put(x0 + 7 + k, 26, UI_BAR0 + v, e < 40 ? 3 : 2);
        n -= v;
    }
    if (area == AREA_MINE) {
        /* health bar in the mine */
        n = (pl[p].hp * 32) / pl[p].hp_max;
        for (k = 0; k < 4; k++) {
            u16 v = n > 8 ? 8 : n;
            put(x0 + 7 + k, 25, UI_BAR0 + v, 3);
            n -= v;
        }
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
    ui_box(21, 0, 11, 5);
    ui_text_at(22, 1, season_text[season], 0);
    ui_num_at(28, 1, day, 2, 0);
    ui_text_at(22, 2, day_text[(day - 1) % 7], 0);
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
    put(22, 3, UI_COIN, 0);
    ui_num_at(24, 3, gold, 6, 0);
    put(30, 1, (weather == 1 || weather == 2) ? UI_RAIN : (minutes > 720 ? UI_MOON : UI_SUN), 0);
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
        u8 *nm = fam.name;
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

/* a long menu, ten rows a page with a More row */
u16 ui_list(u16 n, u16 *labels) {
    u16 page = 0, m, k, extra, r, lab[13];
    while (1) {
        m = n - page * 10;
        if (m > 10) m = 10;
        for (k = 0; k < m; k++) lab[k] = labels[page * 10 + k];
        extra = n > 10;
        if (extra) lab[m] = W_MORE;
        lab[m + extra] = W_BACK;
        r = ui_menu(m + extra + 1, lab, 0);
        if (r < m) return page * 10 + r;
        if (extra && r == m) {
            page = (page + 1) * 10 < n ? page + 1 : 0;
            continue;
        }
        return n;
    }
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

/* ------------------------------------------------------------------ Stardew-style storage: the box on top, your bag below.
   A moves a whole stack, X stores everything it can, L/R flips pages (fridge, barn) */
static u16 unmovable(u16 it) {
    if (item_kind[it] == IK_TOOL || it == IT_BICYCLE) return 1;
    return it >= IT_WOOD_CHEST && it <= IT_WALTON_TOTE;
}

static u16 box_put(u16 *sitem, u8 *scount, u16 lo, u16 hi, u16 it, u16 n) {
    u16 j;
    for (j = lo; j < hi; j++)
        if (sitem[j] == it && scount[j] + n <= 99) break;
    if (j == hi)
        for (j = lo; j < hi; j++)
            if (!sitem[j]) break;
    if (j == hi) return 0;
    sitem[j] = it;
    scount[j] += n;
    return 1;
}

void ui_storage(u16 p, u16 *sitem, u8 *scount, u16 pages, u16 title) {
    u16 sel = 0, page = 0, i, c, x, y, it, cnt, row, col, lo, s, moved;
    ui_busy = 1;
    icons_hide(0, 2);
    while (1) {
        clear_rect(0, 0, 32, 28);
        ui_box(0, 0, 32, 27);
        ui_text_at(2, 1, title, 0);
        if (pages > 1) ui_num_at(27, 1, page + 1, 1, 0);
        for (i = 0; i < 36; i++) {
            if (i < 12) {
                x = 3 + (i % 6) * 4;
                y = 3 + (i / 6) * 3;
                it = sitem[page * 12 + i];
                cnt = scount[page * 12 + i];
            } else {
                c = i - 12;
                x = 3 + (c % 6) * 4;
                y = 10 + (c / 6) * 3;
                it = pl[p].item[c];
                cnt = pl[p].count[c];
            }
            put(x - 1, y, i == sel ? UI_ARROW : UI_PAPER, 0);
            icon_show(2 + i, 2 + i, x * 8, y * 8 - 8, it);
            if (it && cnt > 1) ui_num_at(x + 1, y + 1, cnt, 2, 0);
        }
        it = sel < 12 ? sitem[page * 12 + sel] : pl[p].item[sel - 12];
        if (it) ui_text_at(3, 22, item_name[it], 0);
        ui_text_at(2, 24, W_STOREKEYS, 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!(pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A | KEY_B | KEY_X | KEY_L | KEY_R)));
        if (pad_hit[p] & KEY_B) {
            sfx(SFX_MENU_BACK);
            break;
        }
        row = sel < 12 ? sel / 6 : 2 + (sel - 12) / 6;
        col = sel < 12 ? sel % 6 : (sel - 12) % 6;
        if (pad_hit[p] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) sfx(SFX_MENU_MOVE);
        if ((pad_hit[p] & KEY_LEFT) && col) col--;
        if ((pad_hit[p] & KEY_RIGHT) && col < 5) col++;
        if ((pad_hit[p] & KEY_UP) && row) row--;
        if ((pad_hit[p] & KEY_DOWN) && row < 5) row++;
        sel = row < 2 ? row * 6 + col : 12 + (row - 2) * 6 + col;
        if (pages > 1 && (pad_hit[p] & (KEY_L | KEY_R))) {
            page = (page + 1) % pages;
            sfx(SFX_MENU_MOVE);
        }
        lo = page * 12;
        if (pad_hit[p] & KEY_A) {
            if (sel < 12) {
                i = lo + sel;
                if (sitem[i] && inv_add(p, sitem[i], scount[i])) {
                    sfx(SFX_PICKUP);
                    sitem[i] = 0;
                    scount[i] = 0;
                } else if (sitem[i]) sfx(SFX_ERROR);
            } else {
                s = sel - 12;
                it = pl[p].item[s];
                if (it && !unmovable(it) && box_put(sitem, scount, lo, lo + 12, it, pl[p].count[s])) {
                    sfx(SFX_PICKUP);
                    inv_take(p, s, pl[p].count[s]);
                } else if (it) sfx(SFX_ERROR);
            }
        }
        if (pad_hit[p] & KEY_X) {
            moved = 0;
            for (s = 0; s < INV; s++) {
                it = pl[p].item[s];
                if (!it || unmovable(it)) continue;
                if (!box_put(sitem, scount, lo, lo + 12, it, pl[p].count[s])) continue;
                inv_take(p, s, pl[p].count[s]);
                moved = 1;
            }
            sfx(moved ? SFX_PICKUP : SFX_ERROR);
        }
    }
    icons_hide(2, 2 + 36);
    clear_rect(0, 0, 32, 28);
    ui_busy = 0;
    ui_hud_force();
}

/* ------------------------------------------------------------------ shops: items in a grid like the bag, price at the bottom */
void ui_shop(u16 shop) {
    u16 n = 0, sel = 0, i, tab = 0, k;
    u8 list[40];
    if (shop == 7) {
        if (ext2.closed && !ext2.land) {
            ui_say(MSG_WALTON_SHUT, 0);
            if (ui_yesno(MSG_LAND_BUY)) {
                if (gold >= 8000) {
                    gold -= 8000;
                    ext2.land = 1;
                    sfx(SFX_COIN);
                    ui_say(MSG_LAND_BOUGHT, 0);
                } else ui_say(MSG_LAND_POOR, 0);
            }
            return;
        }
        if (ext2.closed && ext2.land) {
            ui_storage(0, ext2.bitem, ext2.bcount, 2, W_BARN);
            return;
        }
        if (!ext2.member) {
            ui_say(MSG_WALTON_OFFER, 0);
            if (ui_yesno(MSG_WALTON_JOIN)) {
                if (gold >= 3000) {
                    gold -= 3000;
                    ext2.member = 1;
                    sfx(SFX_COIN);
                    ui_say(MSG_WALTON_JOINED, 0);
                } else ui_say(MSG_WALTON_POOR, 0);
            }
        }
    }
    eng_src = shop_tab[shop * 2];
    eng_srcb = shop_tab[shop * 2 + 1];
    eng_dst = (u16)list;
    eng_dstb = 0x7E;
    eng_len = 40;
    eng_copy();
    for (i = 0; list[i] && n < 24 && i < 40; i++) {
        u16 it = list[i];
        /* the general store sells this season's seeds only */
        if (shop == 0 && item_kind[it] == IK_SEED) {
            for (k = 0; k < CROP_COUNT; k++)
                if (crop_seed[k] == it) break;
            if (k < CROP_COUNT && !(crop_seasons[k] & (1 << season))) continue;
        }
        if (shop == 7 && !ext_walton_has(i)) continue;
        shop_items[n++] = it;
    }
    ui_say(MSG_SHOP_BUY, 0);
    ui_busy = 1;
    icons_hide(0, 2);
    while (1) {
        u16 count = tab ? INV : n, it, price = 0;
        clear_rect(0, 0, 32, 28);
        ui_box(1, 1, 30, 22);
        ui_text_at(3, 2, tab ? W_SELL : W_BUY, 0);
        put(20, 2, UI_COIN, 0);
        ui_num_at(22, 2, gold, 6, 0);
        for (i = 0; i < 24; i++) {
            u16 x = 4 + (i % 6) * 4, y = 5 + (i / 6) * 3;
            it = 0;
            if (i < count) {
                if (tab) it = pl[0].item[i];
                else it = shop_items[i];
            }
            put(x - 1, y, i == sel ? UI_ARROW : UI_PAPER, 0);
            icon_show(2 + i, 2 + i, x * 8, y * 8 - 8, it);
            if (tab && it && pl[0].count[i] > 1) ui_num_at(x + 1, y + 1, pl[0].count[i], 2, 0);
        }
        it = 0;
        if (sel < count) {
            if (tab) it = pl[0].item[sel];
            else it = shop_items[sel];
        }
        if (it) {
            if (tab) price = item_sell[it];
            else price = more_price(shop, it);
            ui_text_at(3, 18, item_name[it], 0);
            put(3, 20, UI_COIN, 0);
            ui_num_at(5, 20, price, 5, 0);
        }
        ui_text_at(2, 22, W_SHOPKEYS, 0);
        bg3_dirty = 1;
        do {
            wait_frame();
        } while (!(pad_hit[ui_pad] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_A | KEY_B | KEY_L | KEY_R)));
        if (pad_hit[ui_pad] & KEY_B) {
            sfx(SFX_MENU_BACK);
            break;
        }
        if (pad_hit[ui_pad] & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) sfx(SFX_MENU_MOVE);
        if (pad_hit[ui_pad] & (KEY_L | KEY_R)) {
            tab ^= 1;
            sel = 0;
            continue;
        }
        if ((pad_hit[ui_pad] & KEY_LEFT) && (sel % 6)) sel--;
        if ((pad_hit[ui_pad] & KEY_RIGHT) && (sel % 6) < 5) sel++;
        if ((pad_hit[ui_pad] & KEY_UP) && sel >= 6) sel -= 6;
        if ((pad_hit[ui_pad] & KEY_DOWN) && sel < 18) sel += 6;
        if (pad_hit[ui_pad] & KEY_A) {
            if (tab) {
                it = pl[0].item[sel];
                if (it && item_sell[it] && item_kind[it] != IK_TOOL) {
                    gold += item_sell[it];
                    inv_take(0, sel, 0);
                    sfx(SFX_COIN);
                } else {
                    sfx(SFX_ERROR);
                }
            } else if (sel < n) {
                it = shop_items[sel];
                price = more_price(shop, it);
                if (gold < price) {
                    sfx(SFX_ERROR);
                    ui_say(MSG_POOR, 0);
                    ui_busy = 1;
                } else if (inv_add(0, it, 1)) {
                    gold -= price;
                    sfx(SFX_COIN);
                }
            }
        }
    }
    icons_hide(2, 2 + 24);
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
