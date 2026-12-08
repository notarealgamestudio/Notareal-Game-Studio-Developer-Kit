#ifndef SNES_AREAS_H
#define SNES_AREAS_H
#define MH_NAREAS 29
typedef struct { unsigned char x, z, w, d, h; unsigned short col; } MhBlk;        /* h in 0.2 m steps; 0 = flat solid (water) */
typedef struct { unsigned char x, z, w, d; unsigned short col; } MhGq;
typedef struct { unsigned char x, y, w, h, dest, dx, dy, face; } MhWarp;
typedef struct { unsigned char x, y, kind, arg; } MhSpot;
typedef struct { const char *name; unsigned char w, h, music, flags; unsigned short nb, ng; unsigned char nw, ns; const MhBlk *b; const MhGq *g; const MhWarp *warp; const MhSpot *spot; } MhArea;
extern const MhArea MH_AREAS[MH_NAREAS];
#endif
