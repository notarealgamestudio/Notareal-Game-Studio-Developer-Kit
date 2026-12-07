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
static CObj cplant[24], cprey[8], cpred[8];
static int cnplant, cnprey, cnpred;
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
    return r < 4 ? 4 : r;
}
static void cell_apply(void) { cell_stats(&ccfg.build, &cst); cell_abilities_apply(&cst, cabil); }
static const CellLevel *clv(void) { return &CELL_RT[clevel < NLEV ? clevel : NLEV - 1]; }   /* runtime table: the static one, overlaid by a CLVL section */
static int cell_has_weapon(void) { return cst.toxin || cst.shock; }
static int cell_part_open(int i) { return i >= 0 && i < 11 && CELL_UNLOCK[i] <= clevel; }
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

// ---- placing things
static void cspot(CObj *o, int pad)
{
    o->x = pad + crnd() % (256 - pad * 2); o->y = 36 + crnd() % (130 - pad); o->vx = o->vy = 0; o->on = 1; o->cd = 0; o->hp = 1; o->rt = 0;
}
static void cspot_far(CObj *o, int pad)   // never on top of the player
{
    for (int k = 0; k < 20; k++) { cspot(o, pad); if (iabs(o->x - cpx) + iabs(o->y - cpy) > 90) break; }
}
static void cplace_plant(CObj *o)
{
    const CellLevel *L = clv();
    if (L->nvent && (crnd() % 10) < 7)
    {
        int v = crnd() % L->nvent, a = crnd() % 64;
        o->x = L->vx[v] + ((cosLerp(a * 512) * (26 + crnd() % 18)) >> 12);
        o->y = L->vy[v] + ((sinLerp(a * 512) * (26 + crnd() % 18)) >> 12);
        if (o->x < 12) o->x = 12; else if (o->x > 244) o->x = 244;
        if (o->y < 38) o->y = 38; else if (o->y > 164) o->y = 164;
        o->vx = o->vy = 0; o->on = 1; o->hp = 1; o->rt = 0;
    }
    else cspot(o, 14);
    o->r = 2 + crnd() % 2;
}
static int in_kelp(int x, int y)
{
    const CellLevel *L = clv();
    for (int i = 0; i < L->nkelp; i++) if (x >= L->kx[i] - 16 && x < L->kx[i] + 16 && y >= L->ky[i] - 26 && y < L->ky[i] + 26) return 1;
    return 0;
}
static int in_vent(int x, int y, int extra)
{
    const CellLevel *L = clv();
    for (int i = 0; i < L->nvent; i++) { int dx = x - L->vx[i], dy = y - L->vy[i]; if (dx * dx + dy * dy < (14 + extra) * (14 + extra)) return 1; }
    return 0;
}
static u16 cbody_col(int kind)
{
    static const u16 t[CELL_BODY_COUNT] = { CRGB(28, 18, 8), CRGB(26, 10, 10), CRGB(28, 16, 22), CRGB(20, 22, 10), CRGB(14, 24, 28), CRGB(18, 10, 24) };
    return kind >= 0 && kind < CELL_BODY_COUNT ? t[kind] : t[0];
}
#include "cellmodes.h"   // humanoid sperm/womb/creature screens (after the helpers they call)

static void cell_level_start(int lv)
{
    const CellLevel *L;
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_start(); return; }
    clevel = lv < NLEV ? lv : NLEV - 1; L = clv();
    cmode = CM_POOL; cresult = 0; ct = 0; ccd = 0; cmsgt = 0; cdir = 1; cpending = 0; cvent_t = 0;
    cpx = 128; cpy = 100; cvx = cvy = 0; chp = 100; cen = 10000; cgr = clevel * 4; cmut = 0; chidden = 0;
    cell_apply();
    cgoal = L->gm ? ccfg.goal * L->gm / 100 : 0; if (L->gm && cgoal < 4) cgoal = 4;
    cnplant = cnprey = cnpred = 0; cbossmax = 0;
    {   int np = clevel == 0 ? ccfg.plants : L->plants, ny = clevel == 0 ? ccfg.prey : L->prey;
        for (int i = 0; i < np && i < 24; i++) { cplace_plant(&cplant[i]); cnplant++; }
        for (int i = 0; i < ny && i < 8; i++) { cspot(&cprey[i], 20); cprey[i].r = 4; cprey[i].hp = 2; cprey[i].kind = i % CELL_BODY_COUNT; cnprey++; }
        for (int i = 0; i < L->preds && i < 7; i++) { cspot_far(&cpred[i], 30); cpred[i].r = 8; cpred[i].hp = cpred[i].mhp = L->phpt; cpred[i].cd = 60; cpred[i].flash = 0; cnpred++; }
        if (L->boss) { CObj *b = &cpred[cnpred]; cspot_far(b, 40); b->x = 128; b->y = 60; b->r = 18; b->hp = b->mhp = 14; b->cd = 90; b->flash = 0; cbossmax = 14; cnpred++; }
    }
    csay(clevel == 0 ? "TOUCH TO SWIM, B TO STING" : L->boss ? "SLAY THE LEVIATHAN" : "GROW. SURVIVE.");
}
// pool is ready for play only after the intro card; this builds the level and shows its card
static void cell_show_intro(int lv) { cell_level_start(lv); cmode = CM_CARD; ckind = CK_INTRO; cpage = 0; }
static void cell_campaign_new(void) { clevel = 0; cdna = 0; cdeaths = 0; cframes = 0; cworkfirst = 0; cabil = 0; cbodies = 0; cmode = CM_CARD; ckind = CK_PROLOGUE; cpage = 0; cell_level_start(0); cmode = CM_CARD; }
static void cell_campaign_continue(void)
{
    if (ccfg.mode == CELL_MODE_HUMANOID) { if (clevel >= NLEV) cell_campaign_new(); else { cell_level_start(0); cmode = CM_POOL; } return; }
    if (clevel >= NLEV) { cell_campaign_new(); return; }
    cell_show_intro(clevel);
}
static void cell_gain(int kind) { int g = cell_mutation_gain(kind); cmut += g; cdna += g; }

// ---- the pool
static void cell_tick(int tx, int ty, int down, int b)
{
    const CellLevel *L = clv();
    int reach;
    b = b || cpending; cpending = 0;
    if (cmode != CM_POOL) return;
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_tick(tx, ty, down, b); return; }
    if (ckd & KEY_START) { cmode = CM_WORK; cell_apply(); beep(800, 1200); return; }
    ct++; cframes++; if (cmsgt) cmsgt--; if (ccd) ccd--;
    if (ckh & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN))   // d-pad steering for consoles without a usable stylus
    {
        tx = cpx + ((ckh & KEY_RIGHT) ? 30 : 0) - ((ckh & KEY_LEFT) ? 30 : 0); ty = cpy + ((ckh & KEY_DOWN) ? 30 : 0) - ((ckh & KEY_UP) ? 30 : 0); down = 1;
    }
    if (down && ty < 164)
    {
        int dx = tx - cpx, dy = ty - cpy, d = iabs(dx) + iabs(dy);
        if (d > 1) { dx = dx * 2 / d; dy = dy * 2 / d; }
        cvx += dx * (2 + cst.turn / 25); cvy += dy * (2 + cst.turn / 25);
    }
    cvx = cvx * 12 / 13; cvy = cvy * 12 / 13;
    {   int cap = cst.speed / 60;
        if (cap < 1) cap = 1;
        if (cap > 5) cap = 5;
        if (cvx > cap) cvx = cap; else if (cvx < -cap) cvx = -cap;
        if (cvy > cap) cvy = cap; else if (cvy < -cap) cvy = -cap; }
    cpx += cvx; cpy += cvy; if (cvx) cdir = cvx < 0 ? -1 : 1;
    if (L->cur && (ct % (4 - L->cur)) == 0) cpx += ((cpy / 46) & 1) ? -1 : 1;   // the current
    if (cpx < 10) cpx = 10; else if (cpx > 246) cpx = 246;
    if (cpy < 34) cpy = 34; else if (cpy > 166) cpy = 166;
    reach = cradius() + cst.reach / 2;
    chidden = L->nkelp && in_kelp(cpx, cpy);
    if (in_vent(cpx, cpy, cradius() / 2) && (++cvent_t % 30) == 0) { chp -= cell_damage(&cst, 3); csay("VENT BURNS"); thud(); }
    if (cen > 6000 && (ct % 45) == 0 && chp < 100) chp++;   // a well fed cell heals

    for (int i = 0; i < cnplant; i++)
    {
        if (!cplant[i].on) { if (cplant[i].rt && --cplant[i].rt == 0) cplace_plant(&cplant[i]); continue; }
        int d = iabs(cplant[i].x - cpx) + iabs(cplant[i].y - cpy);
        if (d < reach + cplant[i].r)
        {
            cplant[i].on = 0; cplant[i].rt = 600 + crnd() % 240; cen += 12 * cst.plant / 100 + 700; if (cen > 10000) cen = 10000;
            cgr += 1; cell_gain(CELL_GAIN_PLANT); if (chp < 100) chp += 1;
            if (ccfg.mode == CELL_MODE_NUDIBRANCH) { cabil |= CELL_AB_PLANT; cell_apply(); csay("ATE ALGAE - PHOTOSYNTHESIS"); }
            else csay("ATE ALGAE");
            beep(1200, 1600);
        }
    }
    for (int i = 0; i < cnprey; i++)
    {
        if (!cprey[i].on) { if (cprey[i].rt && --cprey[i].rt == 0) { cspot_far(&cprey[i], 20); cprey[i].r = 4; cprey[i].hp = 2; } continue; }
        int ddx = cpx - cprey[i].x, ddy = cpy - cprey[i].y, d = iabs(ddx) + iabs(ddy);
        if (d < 48) { cprey[i].vx -= ddx * (cst.meat + 20) / 400; cprey[i].vy -= ddy * (cst.meat + 20) / 400; }
        if (b && cst.bite && d < reach + cprey[i].r)
        {
            cprey[i].hp -= 1 + cst.bite;
            if (cprey[i].hp <= 0)
            {
                cprey[i].on = 0; cprey[i].rt = 600; cen += 16 * cst.meat / 100 + 1000; if (cen > 10000) cen = 10000;
                cgr += 2; cell_gain(CELL_GAIN_PREY); chp += 10; if (chp > 100) chp = 100;
                if (ccfg.mode == CELL_MODE_NUDIBRANCH)
                {   // every meal is a body plan: keep its ability for the rest of the run
                    cabil |= cell_body_ability(cprey[i].kind); cbodies++; cell_apply(); cgr += 2;
                    csay(cell_body_name(cprey[i].kind));
                }
                else csay("HUNTED");
                beep(1400, 800);
            }
        }
        cprey[i].vx = cprey[i].vx * 9 / 10; cprey[i].vy = cprey[i].vy * 9 / 10;
        cprey[i].x += cprey[i].vx; cprey[i].y += cprey[i].vy;
        if (L->cur && (ct % (4 - L->cur)) == 0) cprey[i].x += ((cprey[i].y / 46) & 1) ? -1 : 1;
        if (cprey[i].x < 10) cprey[i].x = 10; else if (cprey[i].x > 246) cprey[i].x = 246;
        if (cprey[i].y < 36) cprey[i].y = 36; else if (cprey[i].y > 168) cprey[i].y = 168;
    }
    if (b && ccd == 0 && cell_fire_cooldown(&cst))
    {
        int best = -1, bd = cst.toxin ? 36 : 54;
        ccd = cell_fire_cooldown(&cst);
        for (int i = 0; i < cnpred; i++) if (cpred[i].on)
        {
            int d = iabs(cpx - cpred[i].x) + iabs(cpy - cpred[i].y);
            if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0)
        {
            cpred[best].hp -= cst.shock ? 3 : 2; cpred[best].flash = 8;
            if (cpred[best].hp <= 0)
            {
                cpred[best].on = 0;
                if (cpred[best].r >= 18) { csay("THE LEVIATHAN FALLS"); }
                else { cell_gain(CELL_GAIN_PREDATOR); csay(cst.shock ? "SHOCKED ONE" : "POISONED ONE"); }
            }
            else { cpred[best].cd = 45; csay("HIT IT"); }
            beep(700, 400);
        }
    }
    for (int i = 0; i < cnpred; i++) if (cpred[i].on)
    {
        CObj *p = &cpred[i]; int boss = p->r >= 18;
        int ddx = cpx - p->x, ddy = cpy - p->y, d = iabs(ddx) + iabs(ddy), sp = 1;
        if (clevel == 0 && (ct & 1)) sp = 0;                       // the first pool's hunter is slow
        else if (clevel == 1 && (ct & 3) == 3) sp = 0;             // the reef's patrols are a little slower than you
        if (boss && (ct % 200) > 170) sp = 2;                    // the Leviathan lunges
        if (d < 130 && !chidden && (!boss || (ct % 3) != 0 || sp == 2))
        { p->x += (ddx > 0 ? sp : ddx < 0 ? -sp : 0); p->y += (ddy > 0 ? sp : ddy < 0 ? -sp : 0); }
        else if (d >= 130 || chidden) { if ((ct % 40) == (i * 7) % 40) { p->vx = (crnd() % 3) - 1; p->vy = (crnd() % 3) - 1; } p->x += p->vx; p->y += p->vy; }
        if (p->x < 12) p->x = 12; else if (p->x > 244) p->x = 244;
        if (p->y < 36) p->y = 36; else if (p->y > 166) p->y = 166;
        if (p->cd) p->cd--;
        if (p->flash) p->flash--;
        if (!chidden && d < p->r + cradius() && p->cd == 0)
        {
            p->cd = boss ? 60 : 45; chp -= cell_damage(&cst, boss ? 24 : clevel <= 1 ? 10 : 16);
            if (cst.thorns) { p->hp -= 1; p->flash = 8; if (p->hp <= 0) { p->on = 0; if (!boss) { cell_gain(CELL_GAIN_PREDATOR); } csay("SPIKED ONE"); } else csay("SPIKES BITE BACK"); }
            else csay("BITTEN");
            thud();
        }
    }
    if (ccfg.mode == CELL_MODE_NUDIBRANCH)
    {
        cen += cell_photosynthesis(cabil); if (cen > 10000) cen = 10000;
        if (cell_regeneration(cabil) && (ct % 14) == 0 && chp < 100) chp++;
    }
    cen -= ccfg.drain + (cvx || cvy ? 1 : 0);
    if (cen <= 0) { cen = 0; if ((ct % 3) == 0 && chp > 0) chp--; }
    if (chp <= 0) { chp = 0; cmode = CM_RES; cresult = 0; cdeaths++; csay("CONSUMED"); thud(); }
    else
    {
        int won = L->boss ? 1 : cmut >= cgoal;
        if (L->boss) for (int i = 0; i < cnpred; i++) if (cpred[i].r >= 18 && cpred[i].on) won = 0;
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
static void cell_draw_pool(void)
{
    const CellLevel *L = clv(); int r, col;
    grad(0, 192, RGB(L->bg_a[0], L->bg_a[1], L->bg_a[2]), RGB(L->bg_b[0], L->bg_b[1], L->bg_b[2]));
    for (int i = 0; i < 7; i++)
    {   u16 wc = RGB(L->bg_a[0] + 1, L->bg_a[1] + 2, L->bg_a[2] + 3);
        for (int x = 0; x < 256; x += 4)
            if (((x + i * 40 + ct / 6) / 10) % 3 == 0) { int wy = 44 + i * 16 + ((sinLerp(x * 60 + i * 900 + ct * 20) * 2) >> 12); px(x, wy, wc); px(x + 1, wy, wc); } }
    if (L->cur) for (int i = 0; i < 12; i++) { int by = 44 + i * 11, dir = ((by / 46) & 1) ? -1 : 1; int x = (i * 53 + ct * L->cur * dir + 4096) % 256; rect(x, by, 6, 1, RGB(8, 20, 24)); }
    for (int i = 0; i < L->nvent; i++)
    {
        int vx = L->vx[i], vy = L->vy[i];
        disc(vx, vy, 18 + (ct / 8) % 3, RGB(12, 3, 2)); disc(vx, vy, 14, RGB(26, 8, 3)); disc(vx, vy, 7, RGB(31, 20, 6));
        for (int k = 0; k < 4; k++) px(vx - 6 + (k * 5 + ct / 3) % 12, vy - 14 - ((ct / 2 + k * 9) % 22), RGB(24, 14, 8));
    }
    for (int i = 0; i < cnplant; i++) if (cplant[i].on) disc(cplant[i].x, cplant[i].y, cplant[i].r, RGB(6, 20, 8));
    for (int i = 0; i < cnprey; i++) if (cprey[i].on) { disc(cprey[i].x, cprey[i].y, cprey[i].r, ccfg.mode == CELL_MODE_NUDIBRANCH ? cbody_col(cprey[i].kind) : RGB(14, 20, 26)); px(cprey[i].x - 1, cprey[i].y - 1, C_WHITE); }
    for (int i = 0; i < cnpred; i++) if (cpred[i].on)
    {
        CObj *p = &cpred[i]; int boss = p->r >= 18;
        disc(p->x, p->y, p->r, p->flash ? C_WHITE : boss ? RGB(14, 3, 14) : RGB(20, 5, 8)); ring(p->x, p->y, p->r + 1, boss ? RGB(26, 6, 26) : RGB(28, 8, 10));
        px(p->x - 2, p->y - 2, C_GOLD); px(p->x + 2, p->y - 2, C_GOLD);
        if (boss) { disc(p->x - 6, p->y - 5, 2, C_GOLD); disc(p->x + 6, p->y - 5, 2, C_GOLD); for (int k = -2; k <= 2; k++) rect(p->x + k * 4, p->y + 6, 2, 4, C_WHITE); }
    }
    r = cradius(); col = CELLPAL[ccfg.build.color & 7];
    for (int i = 0; i < ccfg.build.n; i++)
    {
        const CellPartDef *p = &CELL_PARTS[ccfg.build.id[i]];
        switch (p->slot)
        {
        case CELL_SLOT_MOVE: for (int k = 0; k < 3; k++) rect(cpx - cdir * (r + 2 + k * 3), cpy - 2 + k * 2, 3, 2, col); break;
        case CELL_SLOT_MOUTH: rect(cpx + cdir * (r / 2), cpy - 1, cdir * (r / 2 + 2), 3, C_WHITE); break;
        case CELL_SLOT_ARMOR: ring(cpx, cpy, r + 1, mix(col, C_WHITE, 1, 3)); break;
        case CELL_SLOT_SENSE: px(cpx + cdir * 2, cpy - 2, C_WHITE); px(cpx + cdir * 3, cpy - 2, C_WHITE); break;
        case CELL_SLOT_WEAPON: disc(cpx - cdir * (r / 2), cpy + 1, 1, C_GOLD); break;
        default: for (int k = 0; k < 3; k++) px(cpx - 2 + k * 2, cpy - r - 1 - (k == 1), col); break;
        }
    }
    disc(cpx, cpy, r, col);
    if (ccfg.build.pattern == 1) { px(cpx - 2, cpy - 1, C_BG); px(cpx + 2, cpy + 2, C_BG); }
    else if (ccfg.build.pattern == 2) rect(cpx - r / 2, cpy, r, 1, C_BG);
    else if (ccfg.build.pattern == 3) ring(cpx, cpy, r / 2, C_BG);
    if (chp < 30 && (ct % 20) < 10) ring(cpx, cpy, r + 2, C_RED);
    if (ccd > 0 && cst.toxin) ring(cpx, cpy, r + 4 + ccd / 10, RGB(10, 28, 10));
    for (int i = 0; i < L->nkelp; i++)   // kelp is drawn over the creatures so a hidden cell really is behind it
        for (int k = -3; k <= 3; k++)
        {
            int sx = L->kx[i] + k * 4 + ((sinLerp((ct * 14 + k * 700 + i * 300)) * 3) >> 12);
            rect(sx, L->ky[i] - 26, 2, 52, k & 1 ? RGB(2, 12, 5) : RGB(3, 16, 7));
        }
    rect(0, 0, 256, 30, RGB(1, 3, 6));
    { char a[32]; sprintf(a, "LV%d %s", clevel + 1, L->name); text(4, 2, a, C_GOLD); }
    text(4, 12, ccfg.build.name, C_WHITE);
    {   char a[32];
        if (L->boss) sprintf(a, "BOSS");
        else sprintf(a, "MUT %d/%d", cmut, cgoal);
        text(248 - (int)strlen(a) * 8, 2, a, C_GRN);
        sprintf(a, "HP %d", chp); text(248 - (int)strlen(a) * 8, 12, a, chp > 35 ? C_WHITE : C_RED); }
    rect(0, 22, 256, 4, RGB(1, 3, 6));
    if (L->boss) { int bh = 0; for (int i = 0; i < cnpred; i++) if (cpred[i].r >= 18 && cpred[i].on) bh = cpred[i].hp; rect(0, 22, 256 * bh / (cbossmax ? cbossmax : 1), 4, RGB(26, 6, 26)); }
    else rect(0, 22, 256 * (cmut > cgoal ? cgoal : cmut) / (cgoal ? cgoal : 1), 4, C_GRN);
    if (chidden) textc(128, 158, "HIDDEN IN THE KELP", C_ACC);
    if (cmsgt) textc(128, 170, cmsg, C_GOLD);
    rect(0, 176, 256, 16, RGB(1, 3, 6));
    if (ccfg.mode == CELL_MODE_NUDIBRANCH) { char b[24]; sprintf(b, "BODIES %d", cbodies); text(4, 182, b, C_ACC); }
    else { int d = cell_diet(&cst); text(4, 182, d == CELL_DIET_PLANT ? "PLANT EATER" : d == CELL_DIET_MEAT ? "MEAT EATER" : "MIXED DIET", C_ACC); }
    {   char e[16]; sprintf(e, "FOOD %d", cen / 100); text(248 - (int)strlen(e) * 8, 182, e, C_GREY); }
}
static void cell_draw_top(void)
{
    if (cmode == CM_CARD || cmode == CM_END) { cell_draw_card(); return; }
    if (ccfg.mode == CELL_MODE_HUMANOID) { cell_humanoid_draw(); return; }
    cell_draw_pool();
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
    text(4, 20, ccfg.build.name, C_WHITE);
    {   char a[48];
        sprintf(a, "PARTS %d SPD %d ARM %d BITE %d", cst.parts, cst.speed, cst.armor, cst.bite); text(4, 32, a, C_ACC);
        if (clv()->boss) strcpy(a, "SLAY THE LEVIATHAN"); else sprintf(a, "MUTATIONS %d / %d", cmut, cgoal);
        text(4, 44, a, C_GRN); }
    rect(4, 56, 248, 6, C_BTN); if (!clv()->boss) rect(4, 56, 248 * (cmut > cgoal ? cgoal : cmut) / (cgoal ? cgoal : 1), 6, C_GRN);
    text(4, 68, "FOOD", C_GREY); rect(46, 68, 206, 6, C_BTN); rect(46, 68, 206 * (cen > 10000 ? 10000 : cen) / 10000, 6, C_ACC);
    text(4, 80, "HEALTH", C_GREY); rect(62, 80, 190, 6, C_BTN); rect(62, 80, 190 * chp / 100, 6, chp > 35 ? C_GRN : C_RED);
    textc(128, 100, "DRAG HERE TO SWIM TOWARD", C_GREY);
    textc(128, 112, "THE DIRECTION YOU TOUCH", C_GREY);
    textc(128, 124, ccfg.mode == CELL_MODE_NUDIBRANCH ? "D-PAD SWIMS. B = BITE" : "D-PAD ALSO SWIMS. B = STING", C_GREY);
    textc(128, 136, ccfg.mode == CELL_MODE_NUDIBRANCH ? "EVERY MEAL IS A BODY PLAN" : "SPIKES HURT WHAT BITES YOU", C_GREY);
    textc(128, 150, cmsg, cmsgt ? C_GOLD : C_ACC);
    if (button(4, 166, 120, 24, ccfg.mode == CELL_MODE_NUDIBRANCH ? "BITE" : "STING", 0, 0)) cpending = 1;
    if (button(132, 166, 120, 24, "WORKSHOP", 0, 0)) { cmode = CM_WORK; cworkfirst = 0; cell_apply(); beep(800, 1200); }
}
