/* Jointed wrestlers for the N64 engine: a skeleton posed from keyframed move clips, built into tapered prisms and
 * handed to a polygon callback. Nothing here depends on libdragon or on the rasteriser, so the host test
 * (ds/tests/fig_sheet.c) draws the same figures into a PNG contact sheet. */
#ifndef FIG_H
#define FIG_H
#include "wr64.h"

typedef struct __attribute__((aligned(8))) { float x, y, z, w_; } FV;   /* 16 bytes, 8-aligned: a 12-byte float triple passed by value was moved with ldl/ldr/lwu, which the RG DS Plus core's ARM recompiler mistranslates (it crashed Bmac, Get Away Drivers, Richmond 64) */

/* Degrees and metres. Zero is a person standing straight with arms at the sides. Index 0 of a pair is the right
 * side (+x), index 1 the left. */
typedef struct {
    float lean, twist, bank, flip;       /* torso lean forward / twist, whole-body roll, whole-body pitch about the hips */
    float ry;                            /* extra height above the mat */
    float head, turn;                    /* nod (+ down) and turn */
    float sh[2], roll[2], el[2];         /* arm swing forward (0 down, 90 forward, 180 up), out to the side, elbow bend */
    float hip[2], knee[2], spread;       /* thigh swing forward, knee bend, legs apart */
    float spin;                          /* whole-body yaw about the vertical */
} FigPose;

/* Where a held opponent is relative to the attacker, in the attacker's frame (x right, y up, z forward) */
typedef struct { float w, dx, dy, dz, yaw, pitch, bank; } FigRel;   /* w: 1 = the point (dx,dz) in the attacker's frame, 0 = the defender's own sim spot */

typedef struct {
    FigPose pose;
    float ox, oy, oz;                    /* world offset on top of the sim position (x, y, z) */
    float yaw_off, pitch, bank;          /* whole-body orientation added to the sim facing (radians) */
    float mouth;                         /* 0 closed .. 1 shouting */
    int eyes_shut;
} FigState;

typedef struct { int sweat, bruise[4], tear; } FigWear;   /* 0..100; bruise by WR_HEAD/BODY/ARM/LEG */

typedef struct {
    unsigned short skin, hair, top, pants, boots, accent;
    int hairstyle, female, topkind;      /* topkind: 0 bare, 1 vest/bra */
    float bulk, height;
    float muscle;                        /* 0 = default; 0.85 lean .. 1.35 massive (body build from the create screen) */
    int pkind;                           /* printed shirt / body art: 0 none, 1 chest block, 2 chest stripe, 3 chest and back */
    unsigned short pcol;
    const unsigned short *trunkimg;      /* SHIRT_W x SHIRT_H RGB555 trunks/tights texture wrapped round the hips */
    const unsigned short *shirtimg;      /* SHIRT_W x SHIRT_H RGB555 clothing image laid on the chest (0 = clear); NULL = none */
    int facetw;                          /* faceimg is facetw x facetw (0 = FACE_W) */
    const unsigned short *faceimg;       /* FACE_W x FACE_H RGB555 image laid over the face (0 = transparent); NULL = plain face */
} FigLook;
#define FACE_W 32
#define FACE_H 32
#define SHIRT_W 32
#define SHIRT_H 32

typedef void (*FigEmit)(const FV *p, int n, unsigned short col, void *ud);
/* optional textured-polygon sink: p[n] with uv[n][2] into a tw x th RGB555 texture (0 = clear). When it is set, fig_draw lays the face and shirt images as real textures. */
typedef void (*FigEmitTex)(const FV *p, const float (*uv)[2], const int *lit, int n, const unsigned short *tex, int tw, int th, void *ud);
extern FigEmitTex fig_tex_hook;
/* Level of detail, set by the front end from how tall the figure projects on screen: 2 = full (10-sided limbs,
 * face and shirt textures), 1 = mid (8 sides, painted face instead of the face image), 0 = low (6 sides, flat
 * shading, no clothing image). The default is full, so the host sheet (ds/tests/fig_sheet.c) and any other caller
 * keep the detailed model. */
extern int fig_detail;
/* optional smooth-shaded sink: p[n] with lit[n] (0..31) per vertex and one colour */
typedef void (*FigEmitGou)(const FV *p, const int *lit, int n, unsigned short col, void *ud);
extern FigEmitGou fig_gou_hook;

void fig_state(const WrMatch *m, int who, FigState *out);
void fig_draw(const FigLook *lk, const FigWear *wr, const FigState *st, float x, float z, float yaw,
              const float cam[3], FigEmit emit, void *ud);
int fig_archetype(int move_index);       /* the animation family of a move (exposed for the sheet test) */
int fig_archetype_count(void);
void fig_move_pose(int arch, const WrMove *mv, int t, FigPose *out);
void fig_rel_pose(int arch, const WrMove *mv, int t, FigRel *rel, FigPose *def);
#endif
