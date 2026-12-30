#ifndef ECON_H
#define ECON_H
/* NORTH MEMPHIS - the sigil recipe numbers: dubs, price, FEAR, HEAT, gear, samples, masters.
 * No NDS calls here, so ds/tests/test_econ.c builds the same file on the host. */
#define EC_DIST 4
#define EC_MAX_DUBS 32
enum { EC_GEAR_MIC, EC_GEAR_4TRACK, EC_GEAR_DRUMBOX, EC_GEAR_DUP, EC_GEAR_CAR, EC_GEAR_N };
enum { EC_SAMPLE_NONE, EC_SAMPLE_VERSE, EC_SAMPLE_TRAIN, EC_SAMPLE_SIREN, EC_SAMPLE_RAIN,
       EC_SAMPLE_CANDLE, EC_SAMPLE_PYRAMID, EC_SAMPLE_SHOT, EC_SAMPLE_N };

extern int ec_fear[EC_DIST];            /* 0..5 per district */
extern int ec_sold[EC_DIST];            /* cursed dubs sold in that district (drives FEAR) */
extern int ec_heat;                     /* MPD stars 0..5 */
extern int ec_plain, ec_cursed;         /* dub stock: plain dubs and sampled (cursed) dubs */
extern int ec_cstack[EC_MAX_DUBS];      /* sample value of each cursed dub, in press order */
extern int ec_sample_val, ec_sample_kind;   /* the recorded sample waiting on the deck (val 0 = none) */
extern int ec_masters;                  /* bit i: master tape i captured */
extern int ec_upgrades;                 /* bit g: studio gear g owned */

void econ_new_game(void);
int  econ_has(int g);
int  econ_fear_price(int dist);         /* percent: 100 125 150 200 250 300 */
int  econ_price(int dist, int cursed, int val);
int  econ_press_plain(void);            /* returns how many dubs were pressed */
int  econ_press_sample(void);           /* returns the pressed sample value, 0 = no sample */
int  econ_sell(int dist, int *was_cursed);      /* sells cursed first, returns cash, -1 = no dubs */
int  econ_sell_kind(int dist, int cursed, int *val_out);   /* sells one kind only, -1 if none */
int  econ_record(int kind, int val);
int  econ_buy(int g, int *cash);        /* 1 when bought */
int  econ_heat_add(int n);              /* GTA-style crime: +n stars, capped at 5; returns the new HEAT */
int  econ_heat_decay(void);             /* one star off; 1 if it changed */
int  econ_fear_decay(int dist);         /* one step off; 1 if FEAR fell */
void econ_set_fear(int dist, int fear);
void econ_set_stock(int plain, int cursed);
int  econ_gear_cost(int g);
const char *econ_gear_name(int g);
const char *econ_sample_name(int kind);
int  econ_masters_count(void);
#endif
