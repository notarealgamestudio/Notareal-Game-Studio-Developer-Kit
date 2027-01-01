#ifndef MASTERS_H
#define MASTERS_H
/* NORTH MEMPHIS - the eight tapes and the producers who hold them.
 * One producer guards one master in each turf (two producers per district).
 * Beat up the producer and hold R on his body to record his last verse: the master tape and the
 * beat for the TAPE LAB are yours (docs/plan/NORTH_MEMPHIS_REPLAN.md sections 7 and 10). */
typedef struct { const char *prod, *tape, *shortn; int dist; float x, z; } MasterDef;
static const MasterDef MASTERS[8] = {
    { "THE MANIAC", "MANIAC - WORLD OF A PSYCHO 94",   "WORLD OF A PSYCHO",  0, -12.0f, -6.0f },
    { "RAMSEY",     "LIL RAMSEY - GOIN UNDERCOVER 94", "GOIN UNDERCOVER",    0,  14.0f,  8.0f },
    { "PSYCHO",     "PSYCHO - THE RETURN OF PSYCHO 95","THE RETURN OF PSYCHO", 1, -18.0f,  6.0f },
    { "TEN",        "TEN WANTED MEN - WANTED D.O.A. 95","WANTED DEAD OR ALIVE", 4, -30.0f, -9.5f },  /* Whitehaven: Four Corners garage apron */
    { "LIL GRIMM",  "CHILDREN OF CORN - THE SINGLE 95","THE SINGLE",          2, -14.0f, -4.0f },
    { "HOH",        "H.O.H. - LIVIN IN A CASKET 95",   "LIVIN IN A CASKET",  2,  14.0f,  6.0f },
    { "TINI",       "MR TINIMAINE - 19 TINI 5 95",     "19 TINI 5",          6, -12.0f, -9.5f },  /* Pyramid: car park */
    { "N.O.D.",     "N.O.D. - NIGGAZ OF DESTRUCTION 96","NIGGAZ OF DESTRUCTION", 3, 12.0f, 6.0f },
};
#endif
