#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "probe.h"
#include "game.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/farm_animals.h"
#include "shared/sound.h"
#include "shared/style.h"

/* ====================================================================== crop plots */

void plot_cell(uint8_t i, uint8_t *col, uint8_t *row, uint8_t *kind) BANKED {
    if (i < FIELD_PLOTS) {
        *col = (uint8_t)(11 + (i & 7));
        *row = (uint8_t)(6 + (i >> 3));
        *kind = (uint8_t)((i & 7) >> 1);
    } else {
        i -= FIELD_PLOTS;
        *col = (uint8_t)(12 + i % 7);
        *row = (uint8_t)(10 + i / 7);
        *kind = HAY;
    }
}

uint8_t plot_at(uint8_t col, uint8_t row) BANKED {
    if (row >= 6 && row <= 8 && col >= 11 && col <= 18) {
        return (uint8_t)((row - 6) * 8 + col - 11);
    }
    if (row >= 10 && row <= 13 && col >= 12 && col <= 18) {
        return (uint8_t)(FIELD_PLOTS + (row - 10) * 7 + col - 12);
    }
    return 255;
}

void plot_draw(uint8_t i) BANKED {
    uint8_t col, row, kind, t, a, p = plot[i], w = (uint8_t)((p & P_WET) ? 1 : 0);
    if (area != AREA_FARM) {
        return;
    }
    plot_cell(i, &col, &row, &kind);
    a = farm_crop_attr[kind];
    if (!(p & P_TILL)) {
        t = farm_crop_tile[25];
        a = farm_crop_attr[5];
    } else if (!(p & P_PLANT)) {
        t = farm_crop_tile[kind * 5 + w];
    } else if ((p & 3) == RIPE) {
        t = farm_crop_tile[kind * 5 + 4];
    } else if ((p & 3) == 1) {
        t = farm_crop_tile[kind * 5 + 2 + w];
    } else {
        t = farm_crop_tile[26 + w];
    }
    if ((p & P_MOON) && (p & P_PLANT)) {
        a = 7;
    }
    style_cell(col, row, t, a, 0);
}

uint8_t redraw[8];
uint8_t redraws;

void plot_mark(uint8_t i) BANKED {
    if (redraws < 8) {
        redraw[redraws++] = i;
    } else {
        plot_draw(i);
    }
}

void water_at(uint8_t mx, uint8_t my) BANKED {
    uint8_t i = plot_at((uint8_t)(mx >> 3), (uint8_t)(my >> 3));
    if (i != 255 && (plot[i] & P_TILL) && !(plot[i] & P_WET)) {
        plot[i] |= P_WET;
        plot_mark(i);
    }
}

void gold_add(uint16_t amount) BANKED {
    gold = (uint16_t)(gold + amount > GOLD_MAX ? GOLD_MAX : gold + amount);
    earned = (uint16_t)(earned + amount < earned ? 65535u : earned + amount);
    hud_dirty |= HD_GOLD;
}

uint8_t skill_cost(uint8_t base, uint8_t sk) BANKED {
    uint8_t l = skill_level(sk), c = base;
    if (l >= 4 && c > 1) c--;
    if (l >= 8 && c > 1) c--;
    c = (uint8_t)(c > tool_lv[tool] ? c - tool_lv[tool] : 1);
    if (c < 1) c = 1;
    return c;
}

uint8_t energy_use(uint8_t n) BANKED {
    if (energy < n) {
        toast(TOAST_TIRED);
        return 0;
    }
    energy -= n;
    hud_dirty |= HD_ENERGY;
    return 1;
}

void energy_gain(uint8_t n) BANKED {
    energy = (uint8_t)(energy + n > energy_cap ? energy_cap : energy + n);
    hud_dirty |= HD_ENERGY;
}

/* pick a ripe plot: crops go in the bag, moon peppers in the item list */
static uint8_t pick_plot(uint8_t mx, uint8_t my, uint8_t n) {
    uint8_t col, row, kind;
    if (skill_level(SK_FARM) >= 5 && (rt_random() & 3) == 0) {
        n++;
    }
    uint8_t i = plot_at((uint8_t)(mx >> 3), (uint8_t)(my >> 3));
    if (i == 255 || !(plot[i] & P_PLANT) || (plot[i] & 3) != RIPE) {
        return 0;
    }
    plot_cell(i, &col, &row, &kind);
    if (plot[i] & P_MOON) {
        if (items[IT_MPEPPER] < 99) items[IT_MPEPPER]++;
    } else {
        crops[kind] = (uint8_t)(crops[kind] + n > 99 ? 99 : crops[kind] + n);
    }
    plot[i] = P_TILL;
    plot_mark(i);
    if (harvested < 255) {
        harvested++;
    }
    skill_xp(SK_FARM, 3);
    whim_done(4);
    return 1;
}

uint8_t harvest_at(uint8_t mx, uint8_t my) BANKED {
    return pick_plot(mx, my, 1);
}

/* the player's tool on the plot at pixel (px, py); returns 1 when something happened */
uint8_t farm_tool(uint8_t px, uint8_t py) BANKED {
    uint8_t col, row, kind;
    uint8_t i = plot_at((uint8_t)(px >> 3), (uint8_t)(py >> 3));
    if (i == 255) {
        return 0;
    }
    plot_cell(i, &col, &row, &kind);
    switch (tool) {
    case TOOL_HOE:
        if (!(plot[i] & P_TILL) && energy_use(skill_cost(2, SK_FARM))) {
            plot[i] = P_TILL;
            skill_xp(SK_FARM, 1);
            plot_mark(i);
            return 1;
        }
        break;
    case TOOL_CAN:
        if ((plot[i] & P_TILL) && !(plot[i] & P_WET) && energy_use(skill_cost(1, SK_FARM))) {
            plot[i] |= P_WET;
            plot_mark(i);
            return 1;
        }
        break;
    case TOOL_SCYTHE:
        if ((plot[i] & P_PLANT) && (plot[i] & 3) == RIPE && energy_use(1)) {
            return pick_plot(px, py, 2);
        }
        break;
    case TOOL_HAND:
        if (harvest_at(px, py)) {
            return 1;
        }
        if ((plot[i] & P_TILL) && !(plot[i] & P_PLANT)) {
            if (!crop_in_season(kind)) {
                toast(TOAST_SEASON);
                return 0;
            }
            if (kind == PEPPER && items[IT_MSEED]) {
                items[IT_MSEED]--;
                plot[i] |= (uint8_t)(P_PLANT | P_MOON);
            } else if (seeds[kind]) {
                seeds[kind]--;
                plot[i] |= P_PLANT;
            } else {
                toast(TOAST_NOSEED);
                return 0;
            }
            plot[i] &= (uint8_t)~3;
            plot_mark(i);
            return 1;
        }
        break;
    }
    return 0;
}

/* ====================================================================== clock and days */

void farm_new_day(void) BANKED {
    uint8_t i, n;
    for (i = 0; i < PLOTS; i++) {
        uint8_t p = plot[i];
        if ((p & P_PLANT) && (p & P_WET) && (p & 3) < RIPE) {
            uint8_t c2, r2, k2;
            plot_cell(i, &c2, &r2, &k2);
            if (crop_in_season(k2)) {
                p++;
            }
        }
        p &= (uint8_t)~P_WET;
        plot[i] = p;
    }
    crew_new_day();
    if (day < 255) day++;
    hour = 6;
    minute = 0;
    minute_tick = 0;
    mine_new_day();
    mill_new_day();
    friends_new_day();
    forage_new_day();
    kitchen_new_day();
    needs_new_day();
    board_new_day();
    if (cal_dom() == 1) {
        season_change();
    }
    cal_weather_roll();
    if (rain) {
        for (i = 0; i < PLOTS; i++) {
            if (plot[i] & P_TILL) {
                plot[i] |= P_WET;
            }
        }
    }
    n = hen_happy >= 4 ? 2 : (hen_happy >= 2 ? 1 : 0);
    items[IT_EGG] = (uint8_t)(items[IT_EGG] + n > 99 ? 99 : items[IT_EGG] + n);
    if (gp_happy) gp_happy--;
    if (hen_happy) hen_happy--;
    energy = passout ? (uint8_t)(energy_cap * 3 / 4) : energy_cap;
    passout = 0;
    hud_dirty = 0xFF;
    set_light();
}

void clock_update(void) BANKED {
    if (++minute_tick < FRAMES_PER_MINUTE) {
        if (minute == 0 && minute_tick == 2) {
            set_light();
            hud_dirty |= HD_SKY;
        }
        return;
    }
    minute_tick = 0;
    if (++minute >= 60) {
        minute = 0;
        if (++hour >= 24) {
            hour = 0;
        }
        if (hour == 2) {
            passout = 1;
        }
        crew_hour();
        needs_hour();
    }
    hud_dirty |= HD_CLOCK;
}
/* ====================================================================== farm creatures (original logic) */

void spray(uint8_t mx, uint8_t my, uint8_t dir) BANKED {
    uint8_t i;
    drop_t *d = drops;
    for (i = 0; i < DROPS; i++, d++) {
        if (d->life) {
            continue;
        }
        d->dx = dir == DIR_LEFT ? -2 : (dir == DIR_RIGHT ? 2 : 0);
        d->dy = dir == DIR_UP ? -2 : (dir == DIR_DOWN ? 2 : 0);
        d->x = (uint8_t)(mx + d->dx * 3);
        d->y = (uint8_t)(my - 4 + d->dy * 3);
        d->life = 20;
        if (shots < 255) {
            shots++;
        }
        return;
    }
}

void shoo(mover_t *c) BANKED {
    c->state = 4;
    if (kills < 255) {
        kills++;
    }
    sound_hit();
}

void drops_update(void) BANKED {
    uint8_t i, j;
    drop_t *d = drops;
    mover_t *c;
    for (i = 0; i < DROPS; i++, d++) {
        if (!d->life) {
            continue;
        }
        d->x = (uint8_t)(d->x + d->dx);
        d->y = (uint8_t)(d->y + d->dy);
        d->life--;
        if (d->x > 180 || d->y > 130) {
            d->life = 0;
            continue;
        }
        for (j = 0, c = crows; j < CROWS; j++, c++) {
            if (c->state && c->state < 4 && (uint8_t)(c->x - d->x + 10) < 20 && (uint8_t)(c->y - d->y + 10) < 20) {
                shoo(c);
                d->life = 0;
                break;
            }
        }
        if (!d->life) {
            water_at((uint8_t)(d->x + 4), (uint8_t)(d->y + 4));
        }
    }
}

void crow_target(mover_t *c, uint8_t mx, uint8_t my) BANKED {
    uint8_t col = (uint8_t)((mx >> 3) + (rt_random() & 3));
    uint8_t row = (uint8_t)(my >> 3);
    if (row >= 10) {
        row = row > 13 ? 13 : row;
        col = col < 12 ? 12 : (col > 18 ? 18 : col);
    } else {
        row = row < 6 ? 6 : (row > 8 ? 8 : row);
        col = col < 11 ? 11 : (col > 18 ? 18 : col);
    }
    c->tx = (uint8_t)(col << 3);
    c->ty = (uint8_t)((row << 3) - 2);
}

void crows_update(uint8_t mx, uint8_t my) BANKED {
    uint8_t i, free = 255;
    mover_t *c = crows;
    for (i = 0; i < CROWS; i++, c++) {
        switch (c->state) {
        case 0:
            free = i;
            break;
        case 1:
            if (--c->timer == 0) {
                crow_target(c, mx, my);
                c->state = 2;
            }
            break;
        case 2:
            if (frame & 1) {
                if (c->x != c->tx) c->x = c->x < c->tx ? c->x + 1 : c->x - 1;
                if (c->y != c->ty) c->y = c->y < c->ty ? c->y + 1 : c->y - 1;
            }
            if (c->x == c->tx && c->y == c->ty) {
                c->state = 3;
                c->timer = 200;
            }
            break;
        case 3:
            if (--c->timer == 0) {
                uint8_t p = plot_at((uint8_t)((c->x + 4) >> 3), (uint8_t)((c->y + 6) >> 3));
                if (p != 255 && (plot[p] & P_PLANT)) {
                    plot[p] = P_TILL;
                    plot_mark(p);
                }
                c->state = 5;
            }
            break;
        default:
            c->x++;
            c->y -= 2;
            if (c->y > 200 || c->y < 4) {
                c->state = 0;
            }
            break;
        }
    }
    if (crow_wait) {
        crow_wait--;
    } else if (free != 255 && !night) {
        c = &crows[free];
        c->x = (uint8_t)(((mx < 88 ? 88 : (mx > 152 ? 152 : mx)) & 0xF8));
        c->y = 38;
        c->state = 1;
        c->timer = 40;
        crow_wait = 90;
    }
}

void buddy_pick(void) BANKED {
    uint8_t i, col, row, kind;
    mover_t *c = crows;
    for (i = 0; i < CROWS; i++, c++) {
        if (c->state == 2 || c->state == 3) {
            buddy.tx = c->tx > 104 ? (uint8_t)(c->tx - 24) : (uint8_t)(c->tx + 24);
            buddy.ty = (uint8_t)(c->ty + 2);
            buddy.state = 1;
            return;
        }
    }
    i = (uint8_t)(rt_random() % PLOTS);
    plot_cell(i, &col, &row, &kind);
    buddy.tx = (uint8_t)(col << 3);
    buddy.ty = (uint8_t)(row << 3);
    buddy.state = 0;
}

void buddy_update(void) BANKED {
    uint8_t i;
    mover_t *c = crows;
    if (buddy_cool) {
        buddy_cool--;
    } else {
        for (i = 0; i < CROWS; i++, c++) {
            if (c->state == 0 || c->state > 3) {
                continue;
            }
            if ((uint8_t)(c->y - buddy.y + 10) < 20 && (uint8_t)(c->x - buddy.x + 44) < 88) {
                buddy_dir = c->x < buddy.x ? DIR_LEFT : DIR_RIGHT;
            } else if ((uint8_t)(c->x - buddy.x + 8) < 16 && (uint8_t)(c->y - buddy.y + 44) < 88) {
                buddy_dir = c->y < buddy.y ? DIR_UP : DIR_DOWN;
            } else {
                continue;
            }
            spray((uint8_t)(buddy.x + 4), buddy.y, buddy_dir);
            buddy_cool = 16;
            break;
        }
    }
    if (buddy.timer) {
        buddy.timer--;
        return;
    }
    if (buddy.x != buddy.tx) {
        buddy_dir = buddy.x < buddy.tx ? DIR_RIGHT : DIR_LEFT;
        buddy.x = buddy.x < buddy.tx ? buddy.x + 1 : buddy.x - 1;
        buddy_step++;
    } else if (buddy.y != buddy.ty) {
        buddy_dir = buddy.y < buddy.ty ? DIR_DOWN : DIR_UP;
        buddy.y = buddy.y < buddy.ty ? buddy.y + 1 : buddy.y - 1;
        buddy_step++;
    } else {
        if (buddy.state == 0 && !harvest_at((uint8_t)(buddy.x + 4), (uint8_t)(buddy.y + 4))) {
            water_at((uint8_t)(buddy.x + 4), (uint8_t)(buddy.y + 4));
        }
        buddy.timer = 24;
        buddy_pick();
    }
}

void pigs_update(void) BANKED {
    uint8_t i;
    mover_t *p = pigs;
    for (i = 0; i < PIGS; i++, p++) {
        if (p->timer) {
            p->timer--;
            continue;
        }
        if (frame % 3) {
            continue;
        }
        if (p->x != p->tx) {
            p->state = p->x > p->tx;
            p->x = p->x < p->tx ? p->x + 1 : p->x - 1;
        } else if (p->y != p->ty) {
            p->y = p->y < p->ty ? p->y + 1 : p->y - 1;
        } else {
            p->tx = (uint8_t)(24 + (rt_random() % 22));
            p->ty = (uint8_t)(36 + i * 7 + (rt_random() & 3));
            p->timer = (uint8_t)(30 + (rt_random() & 63));
        }
    }
    if (bubble_time) {
        bubble_time--;
    } else if (gp_happy >= 3 && (rt_random() & 127) == 0) {
        bubble_pig = (uint8_t)(rt_random() % PIGS);
        bubble_time = 60;
    }
}

void hens_update(void) BANKED {
    uint8_t i;
    mover_t *h = hens;
    for (i = 0; i < HENS; i++, h++) {
        if (h->timer) {
            h->timer--;
            if ((h->timer & 15) == 0) {
                h->state ^= 2;
            }
            continue;
        }
        if (frame & 3) {
            continue;
        }
        if (h->x != h->tx) {
            h->state = (uint8_t)((h->state & 2) | (h->x > h->tx));
            h->x = h->x < h->tx ? h->x + 1 : h->x - 1;
        } else if (h->y != h->ty) {
            h->y = h->y < h->ty ? h->y + 1 : h->y - 1;
        } else {
            h->tx = (uint8_t)(146 + (rt_random() % 12));
            h->ty = (uint8_t)(50 + i * 9 + (rt_random() & 1));
            h->timer = (uint8_t)(40 + (rt_random() & 63));
        }
    }
}

void feed_pigs(void) BANKED {
    static const uint8_t order[4] = {CUKE, LETTUCE, PEPPER, HAY};
    uint8_t i;
    if (gp_happy >= 5) {
        return;
    }
    if (items[IT_GLOW]) {
        items[IT_GLOW]--;
        gp_happy = (uint8_t)(gp_happy + 2 > 5 ? 5 : gp_happy + 2);
        bubble_pig = (uint8_t)(rt_random() % PIGS);
        bubble_time = 90;
        sound_wheek();
        toast(TOAST_GLOW);
        return;
    }
    for (i = 0; i < 4; i++) {
        if (crops[order[i]]) {
            crops[order[i]]--;
            gp_happy++;
            bubble_pig = order[i] == CUKE ? 2 : (uint8_t)(rt_random() % PIGS);
            bubble_time = 90;
            sound_wheek();
            skill_xp(SK_ANIMAL, 2);
            toast(TOAST_WHEEK);
            
            return;
        }
    }
}

void feed_hens(void) BANKED {
    if (hen_happy < 5 && crops[CORN]) {
        crops[CORN]--;
        hen_happy++;
        skill_xp(SK_ANIMAL, 2);
        toast(TOAST_CLUCK);
        
    }
}
/* each roaming hen wears the colour of one of the newest chickens in the Breeding Book */
void flock_refresh(void) BANKED {
    uint8_t i, n = farm_animals_count(ANIMAL_CHICKEN);
    uint8_t start = n > HENS ? (uint8_t)(n - HENS) : 0;
    const animal_record_t *a;
    uint8_t t;
    for (i = 0; i < HENS; i++) {
        a = farm_animals_get(ANIMAL_CHICKEN, (uint8_t)(start + i));
        t = a ? a->traits : CHICKEN_FEATHER_WHITE;
        if (t & CHICKEN_FEATHER_WHITE) {
            hen_pal[i] = 5;
        } else if (t & CHICKEN_BARRING) {
            hen_pal[i] = 4;
        } else if (t & CHICKEN_FEATHER_BLACK) {
            hen_pal[i] = 6;
        } else {
            hen_pal[i] = 5;
        }
    }
}

void farm_creatures_reset(void) BANKED {
    uint8_t i;
    flock_refresh();
    redraws = 0;
    spray_wait = 0;
    for (i = 0; i < DROPS; i++) {
        drops[i].life = 0;
    }
    for (i = 0; i < CROWS; i++) {
        crows[i].state = 1;
        crows[i].x = crows[i].tx = (uint8_t)(96 + i * 32);
        crows[i].y = crows[i].ty = 38;
        crows[i].timer = (uint8_t)(30 + i * 120);
    }
    crows[2].state = 0;
    crow_wait = 150;
    buddy.x = 112;
    buddy.y = 88;
    buddy.timer = 20;
    buddy_cool = 0;
    buddy_dir = DIR_DOWN;
    buddy_pick();
    bubble_pig = 2;
    bubble_time = 120;
}

void plots_redraw(void) BANKED {
    uint8_t i;
    if (area == AREA_FARM) {
        for (i = 0; i < PLOTS; i++) {
            plot_draw(i);
        }
    }
}
