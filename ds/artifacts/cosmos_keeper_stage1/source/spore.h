/* spore.h - COSMOS KEEPER Stages II-V: CREATURE, TRIBE, CIVILIZATION, SPACE.
 *
 * The same rules kit/nrspore.js runs headlessly: a map of places joined by two-way roads, one contact
 * at most of them, and replies that move trust. Enough trust plus an ally reply recruits that contact;
 * enough allies clear the stage and hand on to the next.
 *
 * Portable C with no DS headers, so ds/tests/test_spore_c.c and ds/tests/test_spore_rom.js compile and
 * run it here. sporegame.h draws the two screens and calls these; main.c reads the SPOR section.
 *
 * The stage data is the SPOR section of the ROM's data block, packed by kit/nrspore.js. All strings are
 * fixed NUL-padded ASCII fields, so this file points into the section and never allocates.
 */
#pragma once
#include <stdint.h>

#define SPORE_STAGES 4
#define SPORE_MAX_PLACES 16
#define SPORE_MAX_CONTACTS 16
#define SPORE_MAX_OPTIONS 8
#define SPORE_STAGE_NAME 20
#define SPORE_NAME 16
#define SPORE_SPECIES 12
#define SPORE_LABEL 28
#define SPORE_GREETING 96
#define SPORE_RESPONSE 96
#define SPORE_MAX_LINKS 4
#define SPORE_PLAYER_NAME 16
#define SPORE_STAGE_HEADER 56
#define SPORE_CONTACT_HEADER 136
#define SPORE_SECTION_HEADER 16
#define SPORE_NO_PLACE 255
#define SPORE_SAVE_SIZE 256
#define SPORE_VERSION 1

enum { SPORE_MODE_MAP, SPORE_MODE_TALK };
enum { SPORE_PLAY, SPORE_CLEAR };
enum { SPORE_OK, SPORE_ERR_SHORT, SPORE_ERR_VERSION, SPORE_ERR_LAYOUT, SPORE_ERR_RANGE, SPORE_ERR_TEXT };

typedef struct {
    const char *label, *response;
    int8_t trust;
    uint8_t ally, end, unlock;      /* unlock is a place index, SPORE_NO_PLACE when the reply opens nothing */
} SporeOption;

typedef struct {
    const char *name, *species, *greeting;
    uint8_t body, node, trust, allyAt, nopts, color[3];
    SporeOption opt[SPORE_MAX_OPTIONS];
} SporeContact;

typedef struct {
    const char *name;
    uint8_t x, y, kind, locked, nlinks, links[SPORE_MAX_LINKS];
} SporePlace;

/* The creature you play: carried out of a cleared Stage I cell (evolve.h) or taken from the stage data. */
typedef struct {
    char name[SPORE_PLAYER_NAME];
    uint8_t color[3], body;
} SporeLook;

typedef struct {
    const char *name, *player;   /* stage name, and the starting creature's name */
    uint8_t number, theme, body, goal, start, nplaces, ncontacts, color[3];
    uint8_t player_color[3], player_body;   /* the creature carried in from Stage I (0/0 = none) */
    SporePlace place[SPORE_MAX_PLACES];
    SporeContact contact[SPORE_MAX_CONTACTS];
} SporeStage;

typedef struct {
    SporeStage stage[SPORE_STAGES];
    int loaded;
} SporeWorld;

typedef struct {
    uint8_t stage;                                        /* 0..3: which stage is being played */
    uint8_t node[SPORE_STAGES];                           /* place you stand on, per stage */
    uint8_t mode, talk, lastOpt;                          /* mode SPORE_MODE_*, contact index, last reply + 1 */
    uint8_t allies[SPORE_STAGES], status[SPORE_STAGES];   /* status SPORE_PLAY / SPORE_CLEAR */
    uint8_t visited[SPORE_STAGES][SPORE_MAX_PLACES];
    uint8_t unlocked[SPORE_STAGES][SPORE_MAX_PLACES];
    uint8_t ally[SPORE_STAGES][SPORE_MAX_CONTACTS];
    int8_t trust[SPORE_STAGES][SPORE_MAX_CONTACTS];
    SporeLook look;                                       /* the player creature (see spore_default_look) */
} SporeGame;

/* SPOR section -> the four stages. Returns SPORE_OK, or SPORE_ERR_* and leaves the world unloaded. */
int spore_unpack(SporeWorld *w, const uint8_t *sec, int len);
/* A fresh run of all four stages (so advancing has every stage ready). stage is 0..3. */
void spore_reset(SporeWorld *w, SporeGame *g, int stage);

/* The look a stage starts with (its player name/colour/body), and one carried in from Stage I. */
void spore_default_look(const SporeStage *st, SporeLook *out);
int  spore_carry_look(SporeGame *g, const SporeLook *look);   /* 1 = accepted, 0 = a body plan the engine cannot draw */

const SporeStage *spore_stage_at(const SporeWorld *w, const SporeGame *g);
const SporePlace *spore_here(const SporeWorld *w, const SporeGame *g);
const SporeContact *spore_contact_here(const SporeWorld *w, const SporeGame *g);   /* the contact standing here */
int spore_link(const SporePlace *from, int to);                                     /* 1 = a road from here to to */

/* 1 when the move happened (or you are already there), 0 when refused: no road, or still locked. */
int spore_travel(SporeWorld *w, SporeGame *g, int node);
int spore_talk(SporeWorld *w, SporeGame *g);                 /* 1 = conversation opened */
int spore_choose(SporeWorld *w, SporeGame *g, int opt);      /* 1 = reply applied */
void spore_leave(SporeGame *g);
/* 1 = moved to the next stage, 0 = this stage is not clear, -1 = the campaign is complete. */
int spore_advance(SporeWorld *w, SporeGame *g);
int spore_progress(const SporeWorld *w, const SporeGame *g); /* allies recruited in the current stage */

uint32_t spore_checksum(const uint8_t *data, int len);
/* 256-byte save: current stage plus node, visited/unlocked bits, trust and allies of all four stages. */
int spore_save_record(uint8_t out[SPORE_SAVE_SIZE], const SporeWorld *w, const SporeGame *g);
int spore_load_record(const uint8_t in[SPORE_SAVE_SIZE], const SporeWorld *w, SporeGame *g);  /* 1 = loaded, 0 = refused */
