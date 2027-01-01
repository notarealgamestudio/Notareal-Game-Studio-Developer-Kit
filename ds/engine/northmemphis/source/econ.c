// NORTH MEMPHIS - the sigil recipe numbers (see docs/plan/NORTH_MEMPHIS_REPLAN.md section 4a).
// Plain dub is a flat $15. Sampled dub $15 x (1 + sample value); FEAR 0..5 multiplies the sampled
// dub's price by 1.0 .. 3.0 (and 4-TRACK pays x1.5 on it).
// A cursed sale raises FEAR at 2 / 4 / 7 / 10 / 14 cursed dubs sold in that district and adds one HEAT star.
#include "econ.h"
#include <string.h>

int ec_fear[EC_DIST], ec_sold[EC_DIST];
int ec_heat, ec_plain, ec_cursed, ec_cstack[EC_MAX_DUBS];
int ec_sample_val, ec_sample_kind, ec_masters, ec_upgrades, ec_recorded;
int ec_ending, ec_kept;

static const int FEAR_AT[5] = { 2, 4, 7, 10, 14 };
static const int PRICE_PCT[6] = { 100, 125, 150, 200, 250, 300 };
static const int GEAR_COST[EC_GEAR_N] = { 80, 150, 120, 200, 300 };
static const char *const GEAR_NAME[EC_GEAR_N] = { "MIC", "4-TRACK", "DRUM BOX", "DUPLICATOR", "CAR" };
static const char *const SAMPLE_NAME[EC_SAMPLE_N] = { "NONE", "LAST VERSE", "TRAIN", "SIREN", "RAIN", "CANDLE", "PYRAMID", "SHOT",
    "GRUNT", "SCREAM", "GURGLE", "COUGH", "WAIL", "YELP", "THUD", "GASP" };
static const char *const SAMPLE_SHORT[EC_SAMPLE_N] = { "NONE", "VERSE", "TRAIN", "SIREN", "RAIN", "CANDL", "PYRAM", "SHOT",
    "GRUNT", "SCREM", "GRGL", "COUGH", "WAIL", "YELP", "THUD", "GASP" };

void econ_new_game(void)
{
    memset(ec_fear, 0, sizeof ec_fear);
    memset(ec_sold, 0, sizeof ec_sold);
    memset(ec_cstack, 0, sizeof ec_cstack);
    ec_heat = ec_plain = ec_cursed = 0;
    ec_sample_val = 0; ec_sample_kind = EC_SAMPLE_NONE; ec_recorded = 0;
    ec_masters = 0; ec_upgrades = 0; ec_ending = 0; ec_kept = 0;
}

int econ_has(int g) { return g >= 0 && g < EC_GEAR_N && (ec_upgrades & (1 << g)) != 0; }

int econ_fear_price(int dist)
{
    if (dist < 0 || dist >= EC_DIST) dist = 0;
    int f = ec_fear[dist];
    if (f < 0) f = 0; if (f > 5) f = 5;
    return PRICE_PCT[f];
}

int econ_price(int dist, int cursed, int val)
{
    if (ec_ending == 1) return ec_kept ? 30 : 15;        /* burned tapes: the curse bonus is gone; kept tapes double every dub */
    if (!cursed) return ec_kept ? 30 : 15;              /* a plain dub pays $15, or $30 on the kept-tape street */
    if (val < 0) val = 0;
    int p = 15 * (1 + val) * econ_fear_price(dist) / 100;
    if (econ_has(EC_GEAR_4TRACK)) p = p * 3 / 2;
    if (ec_kept) p *= 2;                                /* KEEP ending: the hustle doubles street prices */
    return p < 1 ? 1 : p;
}

void econ_set_ending(int ending)
{
    if (ending < 0 || ending > 2) ending = 0;
    ec_ending = ending; ec_kept = ending == 2;
    if (ending == 1) {                                  /* BURN: fear and heat fall, the block gets quiet */
        memset(ec_fear, 0, sizeof ec_fear); memset(ec_sold, 0, sizeof ec_sold);
        ec_heat = 0;
    } else if (ending == 2) {                           /* KEEP: the whole city stays at full fear and heat */
        for (int d = 0; d < EC_DIST; d++) { ec_fear[d] = 5; ec_sold[d] = FEAR_AT[4]; }
        if (ec_heat < 5) ec_heat = 5;
    }
}

int econ_press_plain(void)
{
    int n = econ_has(EC_GEAR_DUP) ? 2 : 1;
    if (ec_plain + n > 255) n = 255 - ec_plain;
    if (n <= 0) return 0;
    ec_plain += n;
    return n;
}

int econ_press_sample(void)
{
    if (ec_sample_val <= 0) return 0;
    int v = ec_sample_val; if (v > 9) v = 9;
    int n = econ_has(EC_GEAR_DUP) ? 2 : 1;
    int room = EC_MAX_DUBS - ec_cursed;
    if (room <= 0) return 0;                        /* a full rack keeps the sample on the deck */
    if (n > room) n = room;
    for (int i = 0; i < n; i++) ec_cstack[ec_cursed++] = v;
    ec_sample_val = 0; ec_sample_kind = EC_SAMPLE_NONE;
    return v;
}

int econ_sell_kind(int dist, int cursed, int *val_out)
{
    if (dist < 0 || dist >= EC_DIST) dist = 0;
    if (cursed) {
        if (ec_cursed <= 0) return -1;
        int v = ec_cstack[--ec_cursed]; if (v < 1) v = 1;
        if (val_out) *val_out = v;
        int cash = econ_price(dist, 1, v);
        if (ec_ending != 1) { ec_sold[dist]++; }
        int f = 0; while (f < 5 && ec_sold[dist] >= FEAR_AT[f]) f++;
        if (f > ec_fear[dist]) ec_fear[dist] = f;
        if (ec_ending != 1 && ec_heat < 5) ec_heat++;
        return cash;
    }
    if (ec_plain <= 0) return -1;
    ec_plain--;
    if (val_out) *val_out = 0;
    return econ_price(dist, 0, 0);
}

int econ_sell(int dist, int *was_cursed)
{
    int cash;
    if (ec_cursed > 0) { cash = econ_sell_kind(dist, 1, 0); if (was_cursed) *was_cursed = 1; return cash; }
    cash = econ_sell_kind(dist, 0, 0);
    if (was_cursed) *was_cursed = 0;
    return cash;
}

int econ_record(int kind, int val)
{
    if (val < 1) val = 1; if (val > 9) val = 9;
    if (kind <= EC_SAMPLE_NONE || kind >= EC_SAMPLE_N) kind = EC_SAMPLE_SHOT;
    ec_sample_kind = kind; ec_sample_val = val;
    ec_recorded |= 1 << kind;                       /* the studio can now use this recorded sound as an instrument */
    return 0;
}

int econ_buy(int g, int *cash)
{
    if (g < 0 || g >= EC_GEAR_N || !cash) return 0;
    if (econ_has(g) || *cash < GEAR_COST[g]) return 0;
    *cash -= GEAR_COST[g];
    ec_upgrades |= 1 << g;
    return 1;
}

int econ_heat_add(int n)
{
    if (n <= 0) return ec_heat;
    ec_heat += n;
    if (ec_heat > 5) ec_heat = 5;
    return ec_heat;
}

int econ_heat_decay(void)
{
    if (ec_heat > 0) { ec_heat--; return 1; }
    return 0;
}

int econ_fear_decay(int dist)
{
    if (dist < 0 || dist >= EC_DIST) dist = 0;
    if (ec_fear[dist] <= 0 || ec_sold[dist] <= 0) return 0;
    ec_fear[dist]--;                                /* exactly one step per quiet minute, even after extra sales */
    ec_sold[dist] = ec_fear[dist] > 0 ? FEAR_AT[ec_fear[dist] - 1] : 0;
    return 1;
}

void econ_set_fear(int dist, int fear)
{
    if (dist < 0 || dist >= EC_DIST) return;
    if (fear < 0) fear = 0; if (fear > 5) fear = 5;
    ec_fear[dist] = fear;
    ec_sold[dist] = fear > 0 ? FEAR_AT[fear - 1] : 0;
}

void econ_set_stock(int plain, int cursed)
{
    if (plain < 0) plain = 0; if (plain > 255) plain = 255;
    if (cursed < 0) cursed = 0; if (cursed > EC_MAX_DUBS) cursed = EC_MAX_DUBS;
    ec_plain = plain; ec_cursed = cursed;
    for (int i = 0; i < ec_cursed; i++) ec_cstack[i] = 2;
}

int econ_gear_cost(int g) { return (g >= 0 && g < EC_GEAR_N) ? GEAR_COST[g] : 0; }
const char *econ_gear_name(int g) { return (g >= 0 && g < EC_GEAR_N) ? GEAR_NAME[g] : ""; }
const char *econ_sample_name(int kind) { return (kind >= 0 && kind < EC_SAMPLE_N) ? SAMPLE_NAME[kind] : "SAMPLE"; }
const char *econ_sample_short(int kind) { return (kind >= 0 && kind < EC_SAMPLE_N) ? SAMPLE_SHORT[kind] : "SMPL"; }
int econ_recorded_has(int kind) { return kind > 0 && kind < EC_SAMPLE_N && (ec_recorded & (1 << kind)) != 0; }

int econ_masters_count(void)
{
    int n = 0; for (int i = 0; i < 8; i++) if (ec_masters & (1 << i)) n++;
    return n;
}
