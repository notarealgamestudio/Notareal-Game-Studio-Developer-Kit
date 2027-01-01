#ifndef ECON_H
#define ECON_H
/* NORTH MEMPHIS - the sigil recipe numbers: dubs, price, FEAR, HEAT, gear, samples, masters.
 * No NDS calls here, so ds/tests/test_econ.c builds the same file on the host. */
#define EC_DIST 7
#define EC_MAX_DUBS 32
enum { EC_GEAR_MIC, EC_GEAR_4TRACK, EC_GEAR_DRUMBOX, EC_GEAR_DUP, EC_GEAR_CAR, EC_GEAR_N };
enum { EC_SAMPLE_NONE, EC_SAMPLE_VERSE, EC_SAMPLE_TRAIN, EC_SAMPLE_SIREN, EC_SAMPLE_RAIN,
       EC_SAMPLE_CANDLE, EC_SAMPLE_PYRAMID, EC_SAMPLE_SHOT,
       EC_SAMPLE_GRUNT, EC_SAMPLE_SCREAM, EC_SAMPLE_GURGLE, EC_SAMPLE_COUGH,
       EC_SAMPLE_WAIL, EC_SAMPLE_YELP, EC_SAMPLE_THUD, EC_SAMPLE_GASP, EC_SAMPLE_N };
#define EC_SAMPLE_DEATH EC_SAMPLE_GRUNT   /* the 8 death sounds recorded from crew bodies (death_sfx.h order) */
#define EC_SAMPLE_NDEATH 8

extern int ec_fear[EC_DIST];            /* 0..5 per district */
extern int ec_sold[EC_DIST];            /* cursed dubs sold in that district (drives FEAR) */
extern int ec_heat;                     /* MPD stars 0..5 */
extern int ec_plain, ec_cursed;         /* dub stock: plain dubs and sampled (cursed) dubs */
extern int ec_cstack[EC_MAX_DUBS];      /* sample value of each cursed dub, in press order */
extern int ec_sample_val, ec_sample_kind;   /* the recorded sample waiting on the deck (val 0 = none) */
extern int ec_recorded;                 /* bit k: sample kind k was recorded at least once (unlocks it in the studio) */
extern int ec_masters;                  /* bit i: master tape i captured */
extern int ec_upgrades;                 /* bit g: studio gear g owned */
extern int ec_ending;                   /* 0 none, 1 burned the tapes, 2 kept the hustle */
extern int ec_kept;                     /* 1 when the tapes were kept: prices double after the ending */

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
void econ_set_ending(int ending);       /* 1 burn: calm street, no cursed bonus; 2 keep: full fear, x2 prices */
int  econ_gear_cost(int g);
const char *econ_gear_name(int g);
const char *econ_sample_name(int kind);
const char *econ_sample_short(int kind);   /* 5-letter label for the sequencer rows */
int  econ_recorded_has(int kind);          /* 1 when kind k was recorded in this run or an earlier save */
int  econ_masters_count(void);
#endif
