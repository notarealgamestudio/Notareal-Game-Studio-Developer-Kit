/* pwr.c - see pwr.h. No DS headers: this compiles and is tested on the host. */
#include "pwr.h"

static const uint8_t PWR_CAPS[PW_KINDS] = { 3, 2, 3, 2, 1, 1, 1 };   /* speed, rapid, shield, option, missile, spread, nova */

void pwr_rack_reset(PwrRack *r) {
    int i;
    if (!r) return;
    for (i = 0; i < PW_KINDS; i++) r->n[i] = 0;
}

int pwr_cap(int kind) {
    if (kind < 0 || kind >= PW_KINDS) return 0;
    return PWR_CAPS[kind];
}

int pwr_gain(PwrRack *r, int kind, int amount) {
    int before, cap;
    if (!r || kind < 0 || kind >= PW_KINDS) return 0;
    if (amount <= 0) amount = 1;
    cap = PWR_CAPS[kind];
    before = r->n[kind] > cap ? cap : r->n[kind];
    if (before >= cap) { r->n[kind] = (uint8_t)cap; return 0; }   /* full: nothing added, nothing wasted */
    if (before + amount > cap) amount = cap - before;
    r->n[kind] = (uint8_t)(before + amount);
    return amount;
}

int pwr_count(const PwrRack *r, int kind) {
    if (!r || kind < 0 || kind >= PW_KINDS) return 0;
    return r->n[kind] > PWR_CAPS[kind] ? PWR_CAPS[kind] : r->n[kind];
}

int pwr_fire_interval(const PwrRack *r, int base) {
    int v;
    if (base < 1) base = 1;
    v = base - 2 * pwr_count(r, PW_RAPID);
    return v < 4 ? 4 : v;
}

int pwr_ship_speed(const PwrRack *r, int base) {
    int v;
    if (base < 1) base = 1;
    v = base + pwr_count(r, PW_SPEED);
    return v > base + 3 ? base + 3 : v;
}

int pwr_shield_take(PwrRack *r) {
    if (!r || !r->n[PW_SHIELD]) return 0;
    r->n[PW_SHIELD]--;
    return 1;
}

int pwr_nova_take(PwrRack *r) {
    if (!r || !r->n[PW_NOVA]) return 0;
    r->n[PW_NOVA] = 0;
    return 1;
}

int pwr_cost(PwrRack *r, int kind) {
    (void)r;
    if (kind < 0 || kind >= PW_KINDS) return 0;
    return kind == PW_SHIELD ? 2 : 1;      /* a shield bubble is worth two hits */
}

int pwr_common_next(int *cycle) {
    int c = cycle ? (*cycle)++ : 0;
    if (c < 0) c = 0;
    return c % 3 == 0 ? PW_SPEED : c % 3 == 1 ? PW_RAPID : PW_SHIELD;
}

int pwr_carrier_kind(int carrier, int stage_special, int *cycle) {
    if (carrier == PWR_CARRIER_COMMON) return pwr_common_next(cycle);
    if (carrier == PWR_CARRIER_SPECIAL) {
        if (stage_special < 0 || stage_special >= PW_KINDS) return -1;
        return stage_special;               /* the stage's exclusive, and nothing else drops it */
    }
    return -1;                              /* a plain enemy */
}

int pwr_spawn(PwrDrop *d, int n, int x, int y, int kind) {
    int i;
    if (!d || n <= 0 || kind < 0 || kind >= PW_KINDS) return -1;
    for (i = 0; i < n; i++) if (!d[i].on) {
        d[i].x = (int16_t)x; d[i].y = (int16_t)y; d[i].on = 1; d[i].kind = (uint8_t)kind; d[i].t = 0;
        return i;
    }
    return -1;                              /* full: the drop is lost, never a crash */
}

void pwr_step(PwrDrop *d, int n, int floor_y) {
    int i;
    if (!d) return;
    for (i = 0; i < n; i++) if (d[i].on) {
        d[i].y = (int16_t)(d[i].y + 1);
        if (d[i].t < 255) d[i].t++;
        if (d[i].y > floor_y) d[i].on = 0;
    }
}

int pwr_collect(PwrDrop *d, int n, int px, int py, PwrRack *r) {
    int i, dx, dy, gained;
    if (!d || !r) return -1;
    for (i = 0; i < n; i++) if (d[i].on) {
        dx = d[i].x - px; if (dx < 0) dx = -dx;
        dy = d[i].y - py; if (dy < 0) dy = -dy;
        if (dx <= 12 && dy <= 12) {
            d[i].on = 0;
            gained = pwr_gain(r, d[i].kind, pwr_cost(r, d[i].kind));
            if (gained) return d[i].kind;
            return -2;                      /* touched, but the rack was already full */
        }
    }
    return -1;
}
