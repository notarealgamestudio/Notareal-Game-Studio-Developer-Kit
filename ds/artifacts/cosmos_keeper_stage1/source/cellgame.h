// cellgame.h - COSMOS KEEPER Stage I: CELL, the playable campaign (6 levels, story, workshop unlocks, boss, saves).
// Included by main.c at the place the old one-pool prototype lived. Level data is in cellcamp.h; rules in cell.c.
// Screens: CM_POOL swim/eat/fight, CM_WORK workshop, CM_RES result, CM_CARD story card, CM_END ending.
// Life modes (ccfg.mode, packed in the CELL section): CELL tide pool, NUDIBRANCH eat-bodies reef,
// HUMANOID sperm -> womb -> creature (cellmodes.h).
#include "cellcamp.h"   // (already included by main.c; the guard keeps this harmless)

enum { CM_POOL, CM_WORK, CM_RES, CM_CARD, CM_END };
enum { CK_PROLOGUE, CK_INTRO, CK_OUTRO };
static int cmode, cresult;
static CellStats cst;
static int cpx, cpy, cvx, cvy, chp, cen, cgr, cmut, ct, ccd, cmsgt, cdir, cpending;
static int clevel, cdna, cdeaths, cframes, ckind, cpage, chidden, cvent_t, cworkfirst, ckd, ckh, cgoal, cbossmax;
static uint16_t cabil;                       // nudibranch abilities (CELL_AB_*), kept across the six levels
static int cbodies;                          // bodies devoured this run
static int chphase, chabs, chwomb, ceggx, ceggy, ccam, cworldw;   // humanoid phases (cellmodes.h)
static char cmsg[32];
typedef struct { int x, y, vx, vy, r, hp, mhp, cd, on, rt, flash, kind; } CObj;
// The ocean is many screens wide (Spore's cell stage): the touch screen is a window on it that follows the cell.
#define CW 1024
#define CH 768
#define NPLANT 64
#define NPREY 24
#define NPRED 12
#define NMEAT 24
#define NTOK 3
static CObj cplant[NPLANT], cprey[NPREY], cpred[NPRED], cmeat[NMEAT], ctok[NTOK];
static int cnplant, cnprey, cnpred;
static int chud_phase;   // which slice of the top-screen HUD main.c asks for this frame
static int camx, camy, ctgx, ctgy, cgoing, cfx, cfy, cfvx, cfvy, cbitecd, ctokbits, cnomouth;
static const u16 CELLPAL[8] = {
    CRGB(26, 29, 27), CRGB(18, 30, 13), CRGB(27, 29, 11), CRGB(18, 12, 26),
    CRGB(26, 16, 9), CRGB(12, 27, 28), CRGB(3, 3, 5), CRGB(25, 9, 10)
};

static int crnd(void) { static unsigned s = 20260101u; s = s * 1664525u + 1013904223u; return (int)((s >> 8) & 0xffff); }
static void csay(const char *m) { strncpy(cmsg, m, 31); cmsg[31] = 0; cmsgt = 120; }
static int cradius(void)
{
    int r;
    if (ccfg.mode == CELL_MODE_HUMANOID) return chphase == CELL_HUMANOID_CREATURE ? 8 : 4;
    r = cell_radius_mode_x10(cgr, ccfg.mode, cabil) / 10;
    if (r < 4) r = 4;
    return r + r / 2;   // the open sea is seen close up (Spore's zoom): every body in it is drawn and hit at 1.5x
}
static void cell_apply(void) { cell_stats(&ccfg.build, &cst); cell_abilities_apply(&cst, cabil); }
static const CellLevel *clv(void) { return &CELL_RT[clevel < NLEV ? clevel : NLEV - 1]; }   /* runtime table: the static one, overlaid by a CLVL section */
static int cell_has_weapon(void) { return cst.toxin || cst.shock; }
static int cell_part_open(int i) { return i >= 0 && i < 11 && (CELL_UNLOCK[i] <= clevel || ((ctokbits >> i) & 1)); }
static int iabs(int v) { return v < 0 ? -v : v; }

// ---- save: the 48-byte record keeps the build, and the campaign position rides in its 16-bit mutation field
// (level in the top 4 bits, total DNA in the low 12). The record format and checksum are the tested cell.c ones.
static void cell_save(void)
{
    uint8_t r[CELL_SAVE_SIZE];
    uint16_t code = (uint16_t)(((clevel & 15) << 12) | (cdna > 4095 ? 4095 : cdna));
    if (!csaveok || !csave[0]) return;
    if (!cell_save_record(r, &ccfg.build, code)) return;
    FILE *f = fopen(csave, "wb"); if (!f) return;
    fwrite(r, 1, CELL_SAVE_SIZE, f); fclose(f);
}
static void cell_load(void)
{
    uint8_t r[CELL_SAVE_SIZE]; CellBuild b; uint16_t m = 0; int got;
    FILE *f;
    chavesave = 0;
    if (!csaveok || !csave[0]) return;
    f = fopen(csave, "rb"); if (!f) return;
    got = (int)fread(r, 1, CELL_SAVE_SIZE, f); fclose(f);
    if (got == CELL_SAVE_SIZE && cell_load_record(r, &b, &m))
    {
        ccfg.build = b; cell_apply(); clevel = (m >> 12) & 15; cdna = m & 4095;
        if (clevel > NLEV) clevel = NLEV;
        chavesave = clevel > 0 || cdna > 0;
    }
}
static void cell_path(int argc, char **argv)
{
    char *dot;
    csave[0] = 0;
    if (argc < 1 || !argv[0] || strlen(argv[0]) < 4 || strlen(argv[0]) > 120) return;
    strcpy(csave, argv[0]); dot = strrchr(csave, '.');
    if (dot) strcpy(dot, ".sav"); else strcat(csave, ".sav");
}

// ---- placing things (world coordinates; the level table was drawn for one screen, so it is scaled x4)
#define WX(v) ((v) * 4)
static void cspot(CObj *o, int pad)
{
    o->x = pad + crnd() % (CW - pad * 2); o->y = pad + crnd() % (CH - pad * 2);
    o->vx = o->vy = 0; o->on = 1; o->cd = 0; o->hp = 1; o->rt = 0; o->flash = 0;
}
static void cspot_far(CObj *o, int pad)   // never near the player
{
    for (int k = 0; k < 24; k++) { cspot(o, pad); if (iabs(o->x - cpx) + iabs(o->y - cpy) > 220) break; }
}
static void cclamp(CObj *o, int pad)
{
    if (o->x < pad) o->x = pad; else if (o->x > CW - pad) o->x = CW - pad;
    if (o->y < pad) o->y = pad; else if (o->y > CH - pad) o->y = CH - pad;
}
static void cplace_plant(CObj *o)
{
    const CellLevel *L = clv(); int roll = crnd() % 10;
    if (L->nvent && roll < 5)
    {   // algae grows thick around the vents
        int v = crnd() % L->nvent, a = crnd() % 64, d = 40 + crnd() % 70;
        o->x = WX(L->vx[v]) + ((cosLerp(a * 512) * d) >> 12); o->y = WX(L->vy[v]) + ((sinLerp(a * 512) * d) >> 12);
        o->vx = o->vy = 0; o->on = 1; o->hp = 1; o->rt = 0;
    }
    else
    {   // and in clumps everywhere else: most new algae sprouts beside living algae
        CObj *n = cnplant > 4 ? &cplant[crnd() % cnplant] : 0;
        if (n && n != o && n->on && roll < 8) { o->x = n->x + crnd() % 41 - 20; o->y = n->y + crnd() % 41 - 20; o->vx = o->vy = 0; o->on = 1; o->hp = 1; o->rt = 0; }
        else cspot(o, 20);
    }
    cclamp(o, 14);
    o->r = 3 + crnd() % 2;
}
static int in_kelp(int x, int y)
{
    const CellLevel *L = clv();
    for (int i = 0; i < L->nkelp; i++) if (x >= WX(L->kx[i]) - 40 && x < WX(L->kx[i]) + 40 && y >= WX(L->ky[i]) - 80 && y < WX(L->ky[i]) + 80) return 1;
    return 0;
}
static int in_vent(int x, int y, int extra)
{
    const CellLevel *L = clv();
    for (int i = 0; i < L->nvent; i++) { int dx = x - WX(L->vx[i]), dy = y - WX(L->vy[i]); if (dx * dx + dy * dy < (22 + extra) * (22 + extra)) return 1; }
    return 0;
}
static u16 cbody_col(int kind)
{
    static const u16 t[CELL_BODY_COUNT] = { CRGB(28, 18, 8), CRGB(26, 10, 10), CRGB(28, 16, 22), CRGB(20, 22, 10), CRGB(14, 24, 28), CRGB(18, 10, 24) };
    return kind >= 0 && kind < CELL_BODY_COUNT ? t[kind] : t[0];
}
// Spore's part pickups: meteor shards drift in the sea; each one unlocks a workshop part early.
static void ctok_place(void)
{
    int k = 0;
    for (int i = 0; i < NTOK; i++) ctok[i].on = 0;
    for (int i = 0; i < CELL_PART_COUNT && i < 11 && k < NTOK; i++)
        if (!cell_part_open(i) && CELL_UNLOCK[i] <= clevel + 2) { cspot_far(&ctok[k], 60); ctok[k].kind = i; ctok[k].r = 5; k++; }
}
// a dead cell breaks into meat chunks (Spore: three of them)
static void cdrop_meat(int x, int y, int n)
{
    for (int i = 0; i < NMEAT && n > 0; i++) if (!cmeat[i].on)
    { CObj *m = &cmeat[i]; m->x = x + crnd() % 9 - 4; m->y = y + crnd() % 9 - 4; m->vx = crnd() % 5 - 2; m->vy = crnd() % 5 - 2; m->r = 2; m->on = 1; m->rt = 900; n--; }
}
static void ccam_update(void)
{
    camx = cpx - 128; camy = cpy - 104;
    if (camx < 0) camx = 0; else if (camx > CW - 256) camx = CW - 256;
    if (camy < 0) camy = 0; else if (camy > CH - 192) camy = CH - 192;
}
static int cell_on_button(int x, int y) { return y >= 166 && (x < 60 || x >= 196); }
#include "cellmodes.h"   // humanoid sperm/womb/creature screens (after the helpers they call)

static void cell_level_start(int lv)
{
    const CellLevel *L;
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_start(); return; }
    clevel = lv < NLEV ? lv : NLEV - 1; L = clv();
    cmode = CM_POOL; cresult = 0; ct = 0; ccd = 0; cmsgt = 0; cdir = 1; cpending = 0; cvent_t = 0; cbitecd = 0; cnomouth = 0;
    cpx = CW / 2; cpy = CH / 2; cfx = cpx << 4; cfy = cpy << 4; cfvx = cfvy = 0; cvx = cvy = 0; cgoing = 0;
    chp = 100; cen = 10000; cgr = clevel * 4; cmut = 0; chidden = 0;
    cell_apply();
    cgoal = L->gm ? ccfg.goal * L->gm / 100 : 0; if (L->gm && cgoal < 4) cgoal = 4;
    cnplant = cnprey = cnpred = 0; cbossmax = 0;
    memset(cmeat, 0, sizeof cmeat);
    {   // the level table counts things for one screen; the open sea is sixteen of them, so there is more of everything
        int np = (clevel == 0 ? ccfg.plants : L->plants) * 4, ny = (clevel == 0 ? ccfg.prey : L->prey) * 3, nd = L->preds * 2;
        if (np < 44) np = 44;
        if (np > NPLANT) np = NPLANT;
        if (ny < 9) ny = 9;
        if (ny > NPREY) ny = NPREY;
        if (nd > NPRED - 1) nd = NPRED - 1;
        for (int i = 0; i < np; i++) { cplace_plant(&cplant[i]); cnplant++; }
        for (int i = 0; i < ny; i++) { cspot(&cprey[i], 20); cprey[i].r = 6; cprey[i].hp = 2; cprey[i].kind = i % CELL_BODY_COUNT; cnprey++; }
        for (int i = 0; i < nd; i++)
        {   // hunters come in sizes: the small ones become food once you outgrow them
            CObj *p = &cpred[i]; cspot_far(p, 30);
            p->r = clevel == 0 ? 11 : 9 + crnd() % 7; p->hp = p->mhp = L->phpt + (p->r > 12); p->cd = 60; p->flash = 0; p->kind = 0; cnpred++;
        }
        if (L->boss) { CObj *b = &cpred[cnpred]; cspot(b, 40); b->x = CW / 2; b->y = 110; b->r = 27; b->hp = b->mhp = 14; b->cd = 90; b->flash = 0; cbossmax = 14; cnpred++; }
    }
    ctok_place(); ccam_update();
    csay(clevel == 0 ? "TAP THE SEA TO SWIM THERE" : L->boss ? "FIND AND SLAY THE LEVIATHAN" : "GROW. SURVIVE.");
}
// pool is ready for play only after the intro card; this builds the level and shows its card
static void cell_show_intro(int lv) { cell_level_start(lv); cmode = CM_CARD; ckind = CK_INTRO; cpage = 0; }
static void cell_campaign_new(void) { clevel = 0; cdna = 0; cdeaths = 0; cframes = 0; cworkfirst = 0; cabil = 0; cbodies = 0; ctokbits = 0; cmode = CM_CARD; ckind = CK_PROLOGUE; cpage = 0; cell_level_start(0); cmode = CM_CARD; }
static void cell_campaign_continue(void)
{
    if (ccfg.mode == CELL_MODE_HUMANOID) { if (clevel >= NLEV) cell_campaign_new(); else { cell_level_start(0); cmode = CM_POOL; } return; }
    if (clevel >= NLEV) { cell_campaign_new(); return; }
    cell_show_intro(clevel);
}
static void cell_gain(int kind) { int g = cell_mutation_gain(kind); cmut += g; cdna += g; }

// ---- the open sea
static void cell_tick(int tx, int ty, int down, int b)
{
    const CellLevel *L = clv();
    int reach, myr, diet;
    b = b || cpending; cpending = 0;
    if (cmode != CM_POOL) return;
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_tick(tx, ty, down, b); return; }
    if (ckd & KEY_START) { cmode = CM_WORK; cell_apply(); beep(800, 1200); return; }
    ct++; cframes++; if (cmsgt) cmsgt--; if (ccd) ccd--; if (cbitecd) cbitecd--; if (cnomouth) cnomouth--;
    // Tap (or hold) anywhere on the touch screen: the cell swims to that spot of the sea and keeps going until it gets there.
    if (down && tx >= 0 && !cell_on_button(tx, ty)) { ctgx = camx + tx; ctgy = camy + ty; cgoing = 1; }
    if (ckh & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))   // the d-pad steers too
    {
        ctgx = cpx + ((ckh & KEY_RIGHT) ? 40 : 0) - ((ckh & KEY_LEFT) ? 40 : 0); ctgy = cpy + ((ckh & KEY_DOWN) ? 40 : 0) - ((ckh & KEY_UP) ? 40 : 0); cgoing = 1;
    }
    myr = cradius(); diet = cell_diet(&cst);
    if (cgoing)
    {
        int dx = ctgx - cpx, dy = ctgy - cpy, d = iabs(dx) + iabs(dy), acc = 4 + cst.turn / 6;
        if (d <= 2 + myr / 2) cgoing = 0;
        else { if (d < 24) acc = acc * d / 24 + 1; cfvx += dx * acc / d; cfvy += dy * acc / d; }
    }
    cfvx = cfvx * 29 / 32; cfvy = cfvy * 29 / 32;   // water drag (1/16 pixel units)
    {   int cap = cst.speed * 40 / 100, m = iabs(cfvx) + iabs(cfvy);
        if (cap < 16) cap = 16;
        if (cap > 96) cap = 96;
        if (m > cap) { cfvx = cfvx * cap / m; cfvy = cfvy * cap / m; } }
    cfx += cfvx; cfy += cfvy;
    if (L->cur && (ct % (4 - L->cur)) == 0) cfx += ((cpy / 96) & 1) ? -16 : 16;   // the current, alternating by band
    if (cfx < 10 << 4) cfx = 10 << 4; else if (cfx > (CW - 10) << 4) cfx = (CW - 10) << 4;
    if (cfy < 10 << 4) cfy = 10 << 4; else if (cfy > (CH - 10) << 4) cfy = (CH - 10) << 4;
    cpx = cfx >> 4; cpy = cfy >> 4; cvx = cfvx / 16; cvy = cfvy / 16;
    if (cfvx > 3 || cfvx < -3) cdir = cfvx < 0 ? -1 : 1;
    ccam_update();
    reach = myr + cst.reach / 2;
    chidden = L->nkelp && in_kelp(cpx, cpy);
    if (in_vent(cpx, cpy, myr / 2) && (++cvent_t % 30) == 0) { chp -= cell_damage(&cst, 3); csay("VENT BURNS"); thud(); }
    if (cen > 6000 && (ct % 45) == 0 && chp < 100) chp++;   // a well fed cell heals

    // algae: filter mouths only (a pure jaw cannot eat plants)
    for (int i = 0; i < cnplant; i++)
    {
        if (!cplant[i].on) { if (cplant[i].rt && --cplant[i].rt == 0) cplace_plant(&cplant[i]); continue; }
        int d = iabs(cplant[i].x - cpx) + iabs(cplant[i].y - cpy);
        if (d < reach + cplant[i].r)
        {
            if (diet == CELL_DIET_MEAT) { if (!cnomouth) { csay("A FILTER MOUTH EATS ALGAE"); cnomouth = 240; } continue; }
            cplant[i].on = 0; cplant[i].rt = 600 + crnd() % 240; cen += 12 * cst.plant / 100 + 1100; if (cen > 10000) cen = 10000;
            cgr += 1; cell_gain(CELL_GAIN_PLANT); if (chp < 100) chp += 1;
            if (ccfg.mode == CELL_MODE_NUDIBRANCH) { cabil |= CELL_AB_PLANT; cell_apply(); csay("ATE ALGAE - PHOTOSYNTHESIS"); }
            else csay("ATE ALGAE");
            beep(1200, 1600);
        }
    }
    // meat chunks: jaws only; they drift, then rot away
    for (int i = 0; i < NMEAT; i++) if (cmeat[i].on)
    {
        CObj *m = &cmeat[i]; int d;
        if ((ct & 7) == 0) { m->x += m->vx; m->y += m->vy; m->vx = m->vx * 3 / 4; m->vy = m->vy * 3 / 4; cclamp(m, 10); }
        if (--m->rt <= 0) { m->on = 0; continue; }
        d = iabs(m->x - cpx) + iabs(m->y - cpy);
        if (d < reach + 3)
        {
            if (diet == CELL_DIET_PLANT) { if (!cnomouth) { csay("A JAW EATS MEAT"); cnomouth = 240; } continue; }
            m->on = 0; cen += 16 * cst.meat / 100 + 1000; if (cen > 10000) cen = 10000;
            cgr += 1; cell_gain(CELL_GAIN_PLANT); chp += 3; if (chp > 100) chp = 100; csay("ATE MEAT"); beep(1000, 1400);
        }
    }
    // part shards
    for (int i = 0; i < NTOK; i++) if (ctok[i].on && iabs(ctok[i].x - cpx) + iabs(ctok[i].y - cpy) < myr + 8)
    {
        char a[32], *p; ctok[i].on = 0; ctokbits |= 1 << ctok[i].kind;
        sprintf(a, "NEW PART: %s", CELL_PARTS[ctok[i].kind].id); for (p = a; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
        csay(a); beep(1600, 2000);
    }
    // drifters: wander, flee what can eat them; a jaw bites them on contact
    for (int i = 0; i < cnprey; i++)
    {
        CObj *q = &cprey[i];
        if (!q->on) { if (q->rt && --q->rt == 0) { cspot_far(q, 20); q->r = 6; q->hp = 2; } continue; }
        int ddx = cpx - q->x, ddy = cpy - q->y, d = iabs(ddx) + iabs(ddy);
        if (d < 70 && cst.bite) { q->vx -= ddx * (cst.meat + 20) / 500; q->vy -= ddy * (cst.meat + 20) / 500; }
        else if ((ct + i * 13) % 50 == 0) { q->vx = crnd() % 3 - 1; q->vy = crnd() % 3 - 1; }
        if (cst.bite && cbitecd == 0 && d < reach + q->r)
        {
            q->hp -= 1 + cst.bite; cbitecd = 18; q->flash = 6;
            if (q->hp <= 0)
            {
                q->on = 0; q->rt = 600; cdrop_meat(q->x, q->y, 2); cen += 8 * cst.meat / 100 + 500; if (cen > 10000) cen = 10000;
                cgr += 2; cell_gain(CELL_GAIN_PREY); chp += 10; if (chp > 100) chp = 100;
                if (ccfg.mode == CELL_MODE_NUDIBRANCH)
                {   // every meal is a body plan: keep its ability for the rest of the run
                    cabil |= cell_body_ability(q->kind); cbodies++; cell_apply(); cgr += 2;
                    csay(cell_body_name(q->kind));
                }
                else csay("HUNTED");
                beep(1400, 800);
            }
        }
        if (q->flash) q->flash--;
        if (q->vx > 3) q->vx = 3; else if (q->vx < -3) q->vx = -3;
        if (q->vy > 3) q->vy = 3; else if (q->vy < -3) q->vy = -3;
        if ((ct & 1) == 0) { q->x += q->vx; q->y += q->vy; }
        if (d < 70) { q->vx = q->vx * 9 / 10; q->vy = q->vy * 9 / 10; }
        if (L->cur && (ct % (4 - L->cur)) == 0) q->x += ((q->y / 96) & 1) ? -1 : 1;
        cclamp(q, 10);
    }
    // stinger / shock: fires at the nearest hunter in range
    if (b && ccd == 0 && cell_fire_cooldown(&cst))
    {
        int best = -1, bd = cst.toxin ? 60 : 90;
        ccd = cell_fire_cooldown(&cst);
        for (int i = 0; i < cnpred; i++) if (cpred[i].on)
        {
            int d = iabs(cpx - cpred[i].x) + iabs(cpy - cpred[i].y);
            if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0)
        {
            CObj *p = &cpred[best];
            p->hp -= cst.shock ? 3 : 2; p->flash = 8;
            if (p->hp <= 0)
            {
                p->on = 0; cdrop_meat(p->x, p->y, p->r >= 27 ? 8 : 3);
                if (p->r >= 27) { csay("THE LEVIATHAN FALLS"); }
                else { cell_gain(CELL_GAIN_PREDATOR); csay(cst.shock ? "SHOCKED ONE" : "POISONED ONE"); }
            }
            else { p->cd = 45; csay("HIT IT"); }
            beep(700, 400);
        }
    }
    for (int i = 0; i < cnpred; i++) if (cpred[i].on)
    {
        CObj *p = &cpred[i]; int boss = p->r >= 27, small = !boss && p->r < myr;   // outgrown: it flees and you can eat it
        int ddx = cpx - p->x, ddy = cpy - p->y, d = iabs(ddx) + iabs(ddy), sp = 1;
        if (clevel == 0 && (ct & 1)) sp = 0;                       // the first pool's hunters are slow
        else if (clevel == 1 && (ct & 3) == 3) sp = 0;             // the reef's patrols are a little slower than you
        if (boss && (ct % 200) > 170) sp = 2;                      // the Leviathan lunges
        if (small && d < 90) { if (ct & 1) { p->x -= (ddx > 0 ? sp : ddx < 0 ? -sp : 0); p->y -= (ddy > 0 ? sp : ddy < 0 ? -sp : 0); } }
        else if (!small && d < (boss ? 220 : 150) && !chidden && (!boss || (ct % 3) != 0 || sp == 2))
        { p->x += (ddx > 0 ? sp : ddx < 0 ? -sp : 0); p->y += (ddy > 0 ? sp : ddy < 0 ? -sp : 0); }
        else { if ((ct % 40) == (i * 7) % 40) { p->vx = (crnd() % 3) - 1; p->vy = (crnd() % 3) - 1; } if (ct & 1) { p->x += p->vx; p->y += p->vy; } }
        cclamp(p, 12);
        if (p->cd) p->cd--;
        if (p->flash) p->flash--;
        if (small)
        {
            if (cst.bite && cbitecd == 0 && d < reach + p->r)
            {
                p->hp -= 1 + cst.bite; p->flash = 6; cbitecd = 18;
                if (p->hp <= 0) { p->on = 0; cdrop_meat(p->x, p->y, 3); cell_gain(CELL_GAIN_PREDATOR); cgr += 2; csay("YOU ATE A HUNTER"); }
                else csay("BIT IT");
                beep(1300, 700);
            }
        }
        else if (!chidden && d < p->r + myr && p->cd == 0)
        {
            p->cd = boss ? 60 : 45; chp -= cell_damage(&cst, boss ? 24 : clevel <= 1 ? 10 : 16);
            if (cst.thorns) { p->hp -= 1; p->flash = 8; if (p->hp <= 0) { p->on = 0; cdrop_meat(p->x, p->y, 3); if (!boss) { cell_gain(CELL_GAIN_PREDATOR); } csay("SPIKED ONE"); } else csay("SPIKES BITE BACK"); }
            else csay("BITTEN");
            thud();
        }
    }
    if (ccfg.mode == CELL_MODE_NUDIBRANCH)
    {
        cen += cell_photosynthesis(cabil); if (cen > 10000) cen = 10000;
        if (cell_regeneration(cabil) && (ct % 14) == 0 && chp < 100) chp++;
    }
    if (ct & 1) cen -= ccfg.drain + (cgoing ? 1 : 0);   // half the one-screen pool's drain: food is spread over a whole sea now
    if (cen <= 0) { cen = 0; if ((ct % 3) == 0 && chp > 0) chp--; }
    if (chp <= 0) { chp = 0; cmode = CM_RES; cresult = 0; cdeaths++; csay("CONSUMED"); thud(); }
    else
    {
        int won = L->boss ? 1 : cmut >= cgoal;
        if (L->boss) for (int i = 0; i < cnpred; i++) if (cpred[i].r >= 27 && cpred[i].on) won = 0;
        if (won) { cmode = CM_RES; cresult = 1; csay(L->boss ? "THE SEA IS YOURS" : "LEVEL CLEAR"); beep(1200, 1800); }
    }
}

// ---- top screen
static void cell_draw_card(void)
{
    const CellLevel *L = clv();
    const char *const *lines = ccfg.mode == CELL_MODE_HUMANOID && ckind == CK_OUTRO ? CELL_HUMANOID_ENDING
        : ckind == CK_PROLOGUE ? CELL_PROLOGUE : ckind == CK_INTRO ? L->intro : L->boss ? CELL_ENDING : L->outro;
    grad(0, 192, RGB(1, 3, 10), RGB(3, 8, 18));
    for (int i = 0; i < 40; i++) px((i * 83 + cframes / 9) % 256, (i * 57) % 192, mix(RGB(2, 6, 14), C_WHITE, 1 + i % 3, 6));
    int y = 22;
    for (int i = 0; lines[i]; i++)
    {
        u16 c = (i == 0 && ckind != CK_OUTRO) ? C_GOLD : C_WHITE;
        if (lines[i][0]) textc(128, y, lines[i], c);
        y += 14;
    }
    {   int r = 10 + (ct / 12) % 3; disc(128, 150, r, CELLPAL[ccfg.build.color & 7]); disc(128 + r / 3, 148, 2, C_BG); }
    ct++;
}
static int cvis(int x, int y, int pad) { return x > camx - pad && x < camx + 256 + pad && y > camy - pad && y < camy + 192 + pad; }
static int cwrap(int v, int m) { v %= m; return v < 0 ? v + m : v; }
static u16 cwater(int wy)   // water colour at a world depth
{
    const CellLevel *L = clv();
    return mix(RGB(L->bg_a[0], L->bg_a[1], L->bg_a[2]), RGB(L->bg_b[0], L->bg_b[1], L->bg_b[2]), wy < 0 ? 0 : wy > CH ? CH : wy, CH);
}
static void cell_draw_self(int X, int Y)
{
    int r = cradius(), col = CELLPAL[ccfg.build.color & 7];
    int wig = ((sinLerp(ct * 700) * 2) >> 12);
    for (int i = 0; i < ccfg.build.n; i++)
    {
        const CellPartDef *p = &CELL_PARTS[ccfg.build.id[i]];
        switch (p->slot)
        {
        case CELL_SLOT_MOVE: for (int k = 0; k < 4; k++) rect(X - cdir * (r + 1 + k * 3), Y - 1 + (k & 1 ? wig : -wig), 3, 2, col); break;
        case CELL_SLOT_MOUTH: rect(X + cdir * (r / 2), Y - 1, cdir * (r / 2 + 3), 3, C_WHITE); if (p->bite) { px(X + cdir * (r + 3), Y - 2, C_WHITE); px(X + cdir * (r + 3), Y + 2, C_WHITE); } break;
        case CELL_SLOT_ARMOR: ring(X, Y, r + 1, mix(col, C_WHITE, 1, 3)); if (p->thorns) for (int k = 0; k < 8; k++) px(X + ((cosLerp(k * 4096) * (r + 3)) >> 12), Y + ((sinLerp(k * 4096) * (r + 3)) >> 12), C_WHITE); break;
        case CELL_SLOT_SENSE: rect(X + cdir * 2, Y - r - 2, 1, 3, col); px(X + cdir * 2, Y - r - 3, C_WHITE); break;
        case CELL_SLOT_WEAPON: disc(X - cdir * (r / 2), Y + 1, 1, C_GOLD); break;
        default: for (int k = 0; k < 3; k++) px(X - 2 + k * 2, Y - r - 1 - (k == 1), col); break;
        }
    }
    disc(X, Y, r, col);
    disc(X - r / 3, Y - r / 3, r / 3, mix(col, C_WHITE, 1, 2));   // a lit side so it reads as a body, not a dot
    disc(X + cdir * (r / 3), Y - 1, 1, C_BG); px(X + cdir * (r / 3), Y - 2, C_WHITE);   // eye
    if (ccfg.build.pattern == 1) { px(X - 2, Y + 1, C_BG); px(X + 2, Y + 2, C_BG); }
    else if (ccfg.build.pattern == 2) rect(X - r / 2, Y + 1, r, 1, C_BG);
    else if (ccfg.build.pattern == 3) ring(X, Y, r / 2, C_BG);
    if (chp < 30 && (ct % 20) < 10) ring(X, Y, r + 2, C_RED);
    if (ccd > 0 && cst.toxin) ring(X, Y, r + 4 + ccd / 10, RGB(10, 28, 10));
}
// The touch screen: the sea around the cell, three depth layers deep.
static void cell_draw_ocean(void)
{
    const CellLevel *L = clv();
    grad(0, 192, cwater(camy), cwater(camy + 192));
    {   // far layer: the giants of the next size up drift in the dark below (they move at a third of your speed)
        u16 sc = mix(cwater(camy + 96), RGB(0, 0, 0), 1, 6);
        for (int i = 0; i < 2; i++)
        {   // a long body, a tail and a slow fin beat, barely darker than the water
            int sx = cwrap(i * 211 + ct / 6 - camx / 3, 460) - 102, sy = cwrap(i * 173 + 50 - camy / 3, 380) - 94, r = 16 + i * 6;
            int fl = (sinLerp(ct * 60 + i * 9000) * 4) >> 12;
            for (int k = 0; k < 4; k++) disc(sx - k * (r * 2 / 3), sy + (k * fl) / 3, r - k * r / 5, sc);
            rect(sx - r * 3, sy - r / 2 + fl, r / 2, r, sc);
        }
        u16 dc = mix(cwater(camy + 96), C_WHITE, 1, 6);
        for (int i = 0; i < 48; i++) px(cwrap(i * 89 - camx / 2, 256), cwrap(i * 53 + i * i - camy / 2, 192), dc);
    }
    if (L->cur) for (int i = 0; i < 12; i++)
    {   int sy = 12 + i * 15, dir = (((camy + sy) / 96) & 1) ? -1 : 1, x = cwrap(i * 53 + ct * L->cur * dir - camx, 256);
        rect(x, sy, 7, 1, mix(cwater(camy + sy), C_WHITE, 1, 4)); }
    // the edge of the sea: dark rock walls
    {   u16 rk = RGB(1, 2, 3);
        if (camx < 10) rect(0, 0, 10 - camx, 192, rk);
        if (camx + 256 > CW - 10) rect(CW - 10 - camx, 0, 256, 192, rk);
        if (camy < 10) rect(0, 0, 256, 10 - camy, rk);
        if (camy + 192 > CH - 10) rect(0, CH - 10 - camy, 256, 192, rk); }
    for (int i = 0; i < L->nvent; i++)
    {
        int vx = WX(L->vx[i]) - camx, vy = WX(L->vy[i]) - camy;
        if (vx < -40 || vx > 296 || vy < -60 || vy > 232) continue;
        disc(vx, vy, 26 + (ct / 8) % 3, RGB(12, 3, 2)); disc(vx, vy, 20, RGB(26, 8, 3)); disc(vx, vy, 10, RGB(31, 20, 6));
        for (int k = 0; k < 6; k++) px(vx - 8 + (k * 5 + ct / 3) % 16, vy - 20 - ((ct / 2 + k * 9) % 34), RGB(24, 14, 8));
    }
    for (int i = 0; i < cnplant; i++) if (cplant[i].on && cvis(cplant[i].x, cplant[i].y, 4))
    {   int X = cplant[i].x - camx, Y = cplant[i].y - camy;
        disc(X, Y, cplant[i].r, RGB(6, 20, 8)); px(X - 1, Y - 1, RGB(14, 28, 12)); }
    for (int i = 0; i < NMEAT; i++) if (cmeat[i].on && cvis(cmeat[i].x, cmeat[i].y, 4) && (cmeat[i].rt > 120 || (ct & 4)))
    {   int X = cmeat[i].x - camx, Y = cmeat[i].y - camy;
        rect(X - 2, Y - 1, 4, 3, RGB(24, 6, 6)); px(X - 1, Y - 1, RGB(31, 18, 16)); }
    for (int i = 0; i < NTOK; i++) if (ctok[i].on && cvis(ctok[i].x, ctok[i].y, 12))
    {   int X = ctok[i].x - camx, Y = ctok[i].y - camy, s = 3 + (ct / 6) % 2;
        ring(X, Y, 8 + (ct / 4) % 4, mix(C_GOLD, cwater(ctok[i].y), 1, 2));
        for (int k = -s; k <= s; k++) rect(X - (s - iabs(k)), Y + k, (s - iabs(k)) * 2 + 1, 1, k < 0 ? C_GOLD : RGB(22, 14, 4)); }
    for (int i = 0; i < cnprey; i++) if (cprey[i].on && cvis(cprey[i].x, cprey[i].y, 6))
    {   int X = cprey[i].x - camx, Y = cprey[i].y - camy;
        u16 c = cprey[i].flash ? C_WHITE : ccfg.mode == CELL_MODE_NUDIBRANCH ? cbody_col(cprey[i].kind) : RGB(14, 20, 26);
        disc(X, Y, cprey[i].r, c); rect(X - cprey[i].r - 2, Y + ((ct / 5 + i) & 1) - 1, 2, 1, c); px(X - 1, Y - 1, C_WHITE); }
    {   int myr = cradius();
        for (int i = 0; i < cnpred; i++) if (cpred[i].on && cvis(cpred[i].x, cpred[i].y, 24))
        {
            CObj *p = &cpred[i]; int boss = p->r >= 27, small = !boss && p->r < myr, X = p->x - camx, Y = p->y - camy;
            u16 body = p->flash ? C_WHITE : boss ? RGB(14, 3, 14) : small ? RGB(24, 16, 10) : RGB(20, 5, 8);
            for (int k = 0; k < 5; k++) px(X + ((cosLerp(k * 6553 + ct * 90) * (p->r + 2)) >> 12), Y + ((sinLerp(k * 6553 + ct * 90) * (p->r + 2)) >> 12), body);   // waving cilia
            disc(X, Y, p->r, body); ring(X, Y, p->r + 1, boss ? RGB(26, 6, 26) : small ? RGB(28, 22, 14) : RGB(28, 8, 10));
            px(X - 2, Y - 2, small ? C_WHITE : C_GOLD); px(X + 2, Y - 2, small ? C_WHITE : C_GOLD);
            if (!small && !boss) for (int k = -1; k <= 1; k++) px(X + k * 2, Y + p->r / 2, C_WHITE);   // teeth: this one eats you
            if (boss) { disc(X - 6, Y - 5, 2, C_GOLD); disc(X + 6, Y - 5, 2, C_GOLD); for (int k = -2; k <= 2; k++) rect(X + k * 4, Y + 6, 2, 4, C_WHITE); }
        }
    }
    cell_draw_self(cpx - camx, cpy - camy);
    if (cgoing) ring(ctgx - camx, ctgy - camy, 3 + (ct / 4) % 3, mix(C_WHITE, cwater(ctgy), 1, 2));   // where you tapped
    for (int i = 0; i < L->nkelp; i++)   // kelp is drawn over the creatures so a hidden cell really is behind it
    {
        int kx = WX(L->kx[i]) - camx, ky = WX(L->ky[i]) - camy;
        if (kx < -50 || kx > 306 || ky < -90 || ky > 282) continue;
        for (int k = -6; k <= 6; k++)
        {
            int sx = kx + k * 6 + ((sinLerp((ct * 14 + k * 700 + i * 300)) * 4) >> 12);
            rect(sx, ky - 80 + iabs(k) * 3, 3, 160 - iabs(k) * 6, k & 1 ? RGB(2, 12, 5) : RGB(3, 16, 7));
        }
    }
    // thin bars along the top: health, food, mutations (or the Leviathan's health)
    rect(0, 0, 256, 8, RGB(1, 3, 6));
    rect(2, 2, 82, 4, C_BTN); rect(2, 2, 82 * chp / 100, 4, chp > 35 ? C_GRN : C_RED);
    rect(88, 2, 80, 4, C_BTN); rect(88, 2, 80 * (cen > 10000 ? 10000 : cen) / 10000, 4, C_ACC);
    rect(172, 2, 82, 4, C_BTN);
    if (L->boss) { int bh = 0; for (int i = 0; i < cnpred; i++) if (cpred[i].r >= 27 && cpred[i].on) bh = cpred[i].hp; rect(172, 2, 82 * bh / (cbossmax ? cbossmax : 1), 4, RGB(26, 6, 26)); }
    else rect(172, 2, 82 * (cmut > cgoal ? cgoal : cmut) / (cgoal ? cgoal : 1), 4, C_GOLD);
    if (button(4, 170, 52, 20, "EDIT", 0, 0)) { cmode = CM_WORK; cworkfirst = 0; cell_apply(); beep(800, 1200); }
    if (cell_has_weapon() && button(200, 170, 52, 20, "STING", 0, 0)) cpending = 1;
}
// The top screen while you swim: the numbers and a sonar of the whole sea, out to what your senses reach.
static void cell_draw_hud(void)
{
    const CellLevel *L = clv(); char a[40];
    const int MX = 43, MY = 34, S = 6;   // 1024 x 768 sea -> 170 x 128 map
    int sense = 170 + cst.sense * 3, myr = cradius();
    // drawn in three slices on three frames (chud_phase 0,1,2; the screen is copied after slice 2) so no frame pays for all of it
    // It is drawn straight into the top screen's VRAM (no 98 KB copy), so each slice only paints its own region, never the whole screen.
    if (chud_phase == 0) {
    rect(0, 0, 256, 32, RGB(1, 3, 6));
    rect(0, 32, MX - 2, 132, RGB(2, 4, 10)); rect(MX + CW / S + 2, 32, 256 - (MX + CW / S + 2), 132, RGB(2, 4, 10));
    sprintf(a, "LV%d %s", clevel + 1, L->name); text(4, 2, a, C_GOLD);
    text(4, 12, ccfg.build.name, C_WHITE);
    if (L->boss) strcpy(a, "BOSS"); else sprintf(a, "MUT %d/%d", cmut, cgoal);
    text(248 - (int)strlen(a) * 8, 2, a, C_GRN);
    sprintf(a, "HP %d", chp); text(248 - (int)strlen(a) * 8, 12, a, chp > 35 ? C_WHITE : C_RED);
    rect(0, 22, 256, 4, RGB(1, 3, 6));
    if (L->boss) { int bh = 0; for (int i = 0; i < cnpred; i++) if (cpred[i].r >= 27 && cpred[i].on) bh = cpred[i].hp; rect(0, 22, 256 * bh / (cbossmax ? cbossmax : 1), 4, RGB(26, 6, 26)); }
    else rect(0, 22, 256 * (cmut > cgoal ? cgoal : cmut) / (cgoal ? cgoal : 1), 4, C_GRN);
    return; }
    if (chud_phase == 1) {
    frame(MX - 2, MY - 2, CW / S + 4, CH / S + 4, C_ACC);
    rect(MX, MY, CW / S, CH / S / 2, mix(cwater(0), RGB(0, 0, 0), 1, 2)); rect(MX, MY + CH / S / 2, CW / S, CH / S - CH / S / 2, mix(cwater(CH), RGB(0, 0, 0), 1, 2));
    for (int i = 0; i < L->nvent; i++) disc(MX + WX(L->vx[i]) / S, MY + WX(L->vy[i]) / S, 3, RGB(20, 6, 3));
    for (int i = 0; i < L->nkelp; i++) rect(MX + (WX(L->kx[i]) - 40) / S, MY + (WX(L->ky[i]) - 80) / S, 80 / S, 160 / S, RGB(2, 10, 4));
#define SEEN(o) (iabs((o).x - cpx) + iabs((o).y - cpy) < sense)
    for (int i = 0; i < cnplant; i++) if (cplant[i].on && SEEN(cplant[i])) px(MX + cplant[i].x / S, MY + cplant[i].y / S, RGB(8, 26, 10));
    for (int i = 0; i < NMEAT; i++) if (cmeat[i].on && SEEN(cmeat[i])) px(MX + cmeat[i].x / S, MY + cmeat[i].y / S, RGB(28, 10, 8));
    for (int i = 0; i < cnprey; i++) if (cprey[i].on && SEEN(cprey[i])) rect(MX + cprey[i].x / S, MY + cprey[i].y / S, 2, 1, RGB(14, 22, 30));
    for (int i = 0; i < cnpred; i++) if (cpred[i].on && (SEEN(cpred[i]) || cpred[i].r >= 27))
    {   int boss = cpred[i].r >= 27, small = !boss && cpred[i].r < myr, s = boss ? 4 : 2;
        rect(MX + cpred[i].x / S - s / 2, MY + cpred[i].y / S - s / 2, s, s, boss ? RGB(28, 8, 28) : small ? RGB(28, 22, 12) : C_RED); }
    for (int i = 0; i < NTOK; i++) if (ctok[i].on && (ct & 16)) rect(MX + ctok[i].x / S - 1, MY + ctok[i].y / S - 1, 3, 3, C_GOLD);
#undef SEEN
    ring(MX + cpx / S, MY + cpy / S, sense / S / 2 + sense / S / 4, RGB(4, 10, 14));
    frame(MX + camx / S, MY + camy / S, 256 / S + 1, 192 / S + 1, RGB(16, 18, 22));
    rect(MX + cpx / S - 1, MY + cpy / S - 1, 3, 3, C_WHITE);
    return; }
    rect(0, 164, 256, 14, RGB(2, 4, 10));
    if (chidden) textc(128, 166, "HIDDEN IN THE KELP", C_ACC);
    else if (cmsgt) textc(128, 166, cmsg, C_GOLD);
    else textc(128, 166, cell_has_weapon() ? "TAP TO SWIM  B STINGS" : "TAP THE SEA TO SWIM", C_GREY);
    rect(0, 178, 256, 14, RGB(1, 3, 6));
    if (ccfg.mode == CELL_MODE_NUDIBRANCH) { sprintf(a, "BODIES %d", cbodies); text(4, 181, a, C_ACC); }
    else { int d = cell_diet(&cst); text(4, 181, d == CELL_DIET_PLANT ? "PLANT EATER" : d == CELL_DIET_MEAT ? "MEAT EATER" : "MIXED DIET", C_ACC); }
    sprintf(a, "FOOD %d", cen / 100); text(248 - (int)strlen(a) * 8, 181, a, C_GREY);
}
static void cell_draw_top(void)
{
    if (cmode == CM_CARD || cmode == CM_END) { cell_draw_card(); return; }
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_draw(); return; }
    cell_draw_hud();
}

// ---- bottom screen
static const char *rank_name(void) { return cdeaths == 0 ? "FLAWLESS ORIGIN" : cdeaths <= 2 ? "APEX CELL" : cdeaths <= 5 ? "HUNTER" : "SURVIVOR"; }
static void cell_card_next(void)
{
    if (ckind == CK_PROLOGUE)
    {
        if (ccfg.mode == CELL_MODE_HUMANOID) { cell_level_start(0); cmode = CM_POOL; beep(900, 1300); }
        else cell_show_intro(clevel);
        return;
    }
    if (ckind == CK_INTRO) { cmode = CM_POOL; ct = 0; beep(900, 1300); return; }
    // outro of a cleared level; the humanoid run is one life, so it ends the campaign
    if (ccfg.mode == CELL_MODE_HUMANOID) { clevel = NLEV; cell_save(); cmode = CM_END; return; }
    if (clv()->boss) { clevel = NLEV; cell_save(); cmode = CM_END; return; }
    clevel++; cell_save(); cworkfirst = 1; cell_level_start(clevel); cmode = CM_WORK; beep(800, 1200);
}
static void cell_bottom(void)
{
    if (cmode == CM_POOL && ccfg.mode != CELL_MODE_HUMANOID) { cell_draw_ocean(); return; }
    grad(0, 192, RGB(2, 3, 8), RGB(5, 4, 12));
    { char mt[32]; sprintf(mt, "STAGE I: %s", cell_mode_name(ccfg.mode)); textc(128, 4, mt, C_GOLD); }
    if (cmode == CM_CARD)
    {
        textc(128, 100, ckind == CK_OUTRO ? "LEVEL COMPLETE" : "", C_GOLD);
        if (button(48, 120, 160, 30, ckind == CK_INTRO ? "BEGIN" : "CONTINUE", 0, 0) || (ckd & KEY_A)) { cell_card_next(); }
        return;
    }
    if (cmode == CM_END)
    {
        char a[40];
        textc(128, 18, "THE FIRST SPARK", C_GOLD);
        sprintf(a, "CELL  %s", ccfg.build.name); textc(128, 36, a, C_WHITE);
        sprintf(a, "DNA %d   TIME %d MIN", cdna, cframes / 3600); textc(128, 52, a, C_ACC);
        sprintf(a, "LOSSES %d", cdeaths); textc(128, 66, a, C_GREY);
        sprintf(a, "RANK  %s", rank_name()); textc(128, 82, a, C_GOLD);
        textc(128, 104, spore_ready ? "YOU ARE READY TO EVOLVE" : "STAGE II  CREATURE AWAITS", C_GRN);
        if (spore_ready)
        {
            // The cleared cell becomes the creature: its name, palette colour and a body plan from its parts.
            if (button(40, 116, 176, 26, "CONTINUE: STAGE II", 0, 0)) { spore_begin_from_cell(); return; }
            if (button(40, 146, 176, 20, "PLAY AGAIN", 0, 0)) { cell_campaign_new(); }
            if (button(40, 170, 176, 18, "WORKSHOP", 0, 0)) { cworkfirst = 0; cmode = CM_WORK; }
        }
        else
        {
            if (button(40, 130, 176, 28, "PLAY AGAIN", 0, 0)) { cell_campaign_new(); }
            if (button(40, 162, 176, 22, "WORKSHOP", 0, 0)) { cworkfirst = 0; cmode = CM_WORK; }
        }
        return;
    }
    if (cmode == CM_WORK)
    {
        if (cmsgt) { cmsgt--; textc(128, 18, cmsg, C_RED); }
        else textc(128, 18, cworkfirst ? "EVOLVE FOR THE NEXT LEVEL" : "CELL WORKSHOP", C_WHITE);
        for (int i = 0; i < CELL_PART_COUNT; i++)
        {
            int x = 2 + (i % 2) * 126, y = 30 + (i / 2) * 22, on = cell_build_has(&ccfg.build, i), open = cell_part_open(i);
            char lab[24]; if (open) strcpy(lab, CELL_PARTS[i].id); else sprintf(lab, "LOCKED L%d", CELL_UNLOCK[i]);
            if (button(x, y, 124, 20, lab, on, 0) && open)
            {
                if (on) { cell_build_remove(&ccfg.build, i); beep(600, 0); }
                else if (!cell_build_add(&ccfg.build, i)) { thud(); csay("EIGHT PARTS IS THE LIMIT"); }
                else beep(1500, 0);
                cell_apply();
            }
            else if (!open && hit(x, y, 124, 20, tx_, ty_) && pdown) { thud(); csay("CLEAR EARLIER LEVELS"); }
        }
        {   char a[48]; sprintf(a, "PARTS %d/8 SPD %d ARM %d", ccfg.build.n, cst.speed, cst.armor); text(4, 162, a, C_ACC); }
        if (button(2, 172, 58, 18, "DONE", 0, 0) || (ckd & KEY_START))
        {
            if (cell_build_valid(&ccfg.build) != CELL_OK) { thud(); csay("A CELL NEEDS A NAME AND A PART"); }
            else if (clv()->boss && !cell_has_weapon()) { thud(); csay("NEEDS TOXIN OR SHOCK"); }
            else
            {   cell_apply(); cell_save(); beep(1200, 1600);
                if (cworkfirst) { cworkfirst = 0; cmode = CM_CARD; ckind = CK_INTRO; cpage = 0; }
                else if (clevel >= NLEV) cmode = CM_END;
                else cmode = CM_POOL;
            }
        }
        if (button(64, 172, 60, 18, "COLOUR", 0, 0)) { ccfg.build.color = (uint8_t)((ccfg.build.color + 1) % CELL_PALETTE); beep(900, 0); }
        if (button(128, 172, 60, 18, "PATTERN", 0, 0)) { ccfg.build.pattern = (uint8_t)((ccfg.build.pattern + 1) % CELL_PATTERNS); beep(1000, 0); }
        if (button(192, 172, 58, 18, "RESET", 0, 0)) { cell_build_default(&ccfg.build); cell_apply(); thud(); }
        return;
    }
    if (cmode == CM_RES)
    {
        char a[32];
        textc(128, 30, cresult ? "LEVEL CLEAR" : "THE WATER WINS", cresult ? C_GOLD : C_RED);
        sprintf(a, "MUTATIONS %d", cmut); textc(128, 52, a, C_WHITE);
        sprintf(a, "SIZE %d%%", cell_radius_x10(cgr)); textc(128, 66, a, C_ACC);
        sprintf(a, "TOTAL DNA %d", cdna); textc(128, 80, a, C_GRN);
        if (cresult)
        {
            if (button(48, 110, 160, 30, "CONTINUE", 0, 0) || (ckd & KEY_A)) { cmode = CM_CARD; ckind = CK_OUTRO; cpage = 0; }
        }
        else
        {
            if (button(48, 104, 160, 28, "TRY AGAIN", 0, 0) || (ckd & KEY_A)) { cell_level_start(clevel); cmode = CM_POOL; }
            if (button(48, 140, 160, 26, "WORKSHOP", 0, 0)) { cworkfirst = 0; cell_level_start(clevel); cmode = CM_WORK; }
        }
        return;
    }
    if (ccfg.mode == CELL_MODE_HUMANOID)
    {
        char a[40];
        textc(128, 26, chphase == CH_SPERM ? "SPERM RACE" : chphase == CH_WOMB ? "THE WOMB" : "THE CREATURE STAGE", C_GOLD);
        if (chphase == CH_SPERM) { sprintf(a, "RIVALS ABSORBED %d", chabs); textc(128, 46, a, C_WHITE); textc(128, 64, "REACH THE EGG", C_ACC); }
        else if (chphase == CH_WOMB) { sprintf(a, "NUTRIENTS %d/%d", chwomb, CELL_WOMB_GOAL); textc(128, 46, a, C_WHITE); textc(128, 64, "GROW UNTIL YOU ARE BORN", C_ACC); }
        else { sprintf(a, "FOOD %d/%d", cmut, cgoal); textc(128, 46, a, C_WHITE); textc(128, 64, "EAT TO GROW UP", C_ACC); }
        textc(128, 96, "DRAG ANYWHERE TO MOVE", C_GREY);
        textc(128, 110, chphase == CH_CREATURE ? "WALK INTO FOOD TO EAT" : "TOUCH A RIVAL TO ABSORB IT", C_GREY);
        textc(128, 150, cmsg, cmsgt ? C_GOLD : C_ACC);
        return;
    }
}
