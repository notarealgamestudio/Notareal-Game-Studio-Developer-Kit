// cellmodes.h - Stage I's HUMANOID mode: sperm race -> womb -> creature, and the ending card.
// Included by cellgame.h after the pool helpers; the rules it calls live in cell.c (host-tested).
#pragma once

enum { CH_SPERM = CELL_HUMANOID_SPERM, CH_WOMB = CELL_HUMANOID_WOMB, CH_CREATURE = CELL_HUMANOID_CREATURE };

static const char *const CELL_HUMANOID_ENDING[] = {
    "BORN INTO THE WORLD",
    "",
    "YOU ABSORBED THE RIVALS,",
    "GREW IN THE WOMB AND",
    "WALKED OUT ONTO THE LAND.",
    "",
    "STAGE II: CREATURE"
};

static void chplace(CObj *o, int pad, int w, int h)
{
    o->x = pad + crnd() % (w - pad * 2);
    o->y = pad + crnd() % (h - pad * 2);
    o->vx = o->vy = 0; o->r = 4; o->hp = 1; o->on = 1; o->cd = 0; o->rt = 0; o->kind = 0;
}

static void cell_humanoid_start(void)
{
    cmode = CM_POOL; cresult = 0; ct = 0; ccd = 0; cmsgt = 0; cdir = 1; cpending = 0;
    cpx = 34; cpy = 96; cvx = cvy = 0; chp = 100; cen = 10000; cgr = 0; cmut = 0;
    chphase = CH_SPERM; chabs = 0; chwomb = 0; ceggx = 226; ceggy = 96; ccam = 0; cworldw = 256;
    cabil = 0; cbodies = 0; cell_apply();
    cgoal = ccfg.goal / 3; if (cgoal < 6) cgoal = 6; if (cgoal > 24) cgoal = 24;
    clevel = 0; cnplant = cnprey = cnpred = 0; cbossmax = 0;
    for (int i = 0; i < 8; i++) { chplace(&cprey[i], 18, 256, 192); cprey[i].kind = i % CELL_BODY_COUNT; cnprey++; }
    csay("ABSORB RIVALS. REACH THE EGG.");
}

static void cell_humanoid_womb(void)
{
    chphase = CH_WOMB; cpx = 128; cpy = 96; cvx = cvy = 0; chwomb = 0;
    cnprey = cnpred = 0; cnplant = 0;
    for (int i = 0; i < 8; i++) { chplace(&cplant[i], 18, 256, 192); cnplant++; }
    csay("THE EGG. EAT AND GROW.");
    beep(900, 900);
}

static void cell_humanoid_born(void)
{
    chphase = CH_CREATURE; cpx = 192; cpy = 200; cvx = cvy = 0; ccam = 64; cworldw = 384;
    cnprey = 0; cnplant = 0; cmut = 0;
    for (int i = 0; i < 12; i++) { chplace(&cplant[i], 14, 384, 288); cplant[i].kind = i % 3 == 0 ? 1 : 0; cnplant++; }
    csay("BORN. FIND FOOD ON THE LAND.");
    beep(1200, 1600);
}

static void cell_humanoid_tick(int tx, int ty, int down, int b)
{
    int cap, dx, dy, d;
    (void)b;
    if (cmode != CM_POOL) return;
    ct++; if (cmsgt) cmsgt--;
    dx = tx - cpx; dy = ty - cpy; d = iabs(dx) + iabs(dy);
    if (down && d > 1) { dx = dx * 2 / d; dy = dy * 2 / d; cvx += dx * (2 + cst.turn / 25); cvy += dy * (2 + cst.turn / 25); }
    cvx = cvx * 12 / 13; cvy = cvy * 12 / 13;
    cap = cst.speed / 60; if (cap < 1) cap = 1; if (cap > 6) cap = 6;
    if (cvx > cap) cvx = cap; else if (cvx < -cap) cvx = -cap;
    if (cvy > cap) cvy = cap; else if (cvy < -cap) cvy = -cap;
    cpx += cvx; cpy += cvy; if (cvx) cdir = cvx < 0 ? -1 : 1;

    if (chphase == CH_CREATURE)
    {
        if (cpx < 8) cpx = 8; else if (cpx > cworldw - 8) cpx = cworldw - 8;
        if (cpy < 8) cpy = 8; else if (cpy > 280) cpy = 280;
        ccam = cpx - 128; if (ccam < 0) ccam = 0; if (ccam > cworldw - 256) ccam = cworldw - 256;
        for (int i = 0; i < cnplant; i++) if (cplant[i].on && iabs(cplant[i].x - cpx) + iabs(cplant[i].y - cpy) < cradius() + 7)
        {
            cplant[i].on = 0; cmut++; cgr += 2; cen += 800; if (cen > 10000) cen = 10000;
            csay(cplant[i].kind ? "ATE MEAT" : "ATE FRUIT"); beep(1300, 900);
        }
        if (cell_humanoid_next(chphase, chwomb, cmut, cgoal) == CELL_HUMANOID_DONE)
        { cmode = CM_RES; cresult = 1; csay("BORN INTO THE WORLD"); beep(1500, 1800); }
        return;
    }

    if (cpy < 34) cpy = 34; else if (cpy > 166) cpy = 166;
    if (cpx < 8) cpx = 8; else if (cpx > 248) cpx = 248;

    if (chphase == CH_SPERM)
    {
        for (int i = 0; i < cnprey; i++)
        {
            CObj *q = &cprey[i]; int ax, ay;
            if (!q->on) continue;
            ax = ceggx - q->x; ay = ceggy - q->y;
            if ((ct + i) % 2 == 0) { q->x += ax > 0 ? 1 : ax < 0 ? -1 : 0; q->y += ay > 0 ? 1 : ay < 0 ? -1 : 0; }
            q->x += (crnd() % 3) - 1; q->y += (crnd() % 3) - 1;
            if (q->x < 10) q->x = 10; else if (q->x > 246) q->x = 246;
            if (q->y < 34) q->y = 34; else if (q->y > 166) q->y = 166;
            if (iabs(q->x - cpx) + iabs(q->y - cpy) < cradius() + q->r + 2)
            {
                q->on = 0; chabs++; cabil |= cell_body_ability(q->kind); cell_apply(); cgr += 1;
                csay("ABSORBED A RIVAL"); beep(1100, 1000);
            }
        }
        if (iabs(ceggx - cpx) + iabs(ceggy - cpy) < 16 + cradius()) cell_humanoid_womb();
        return;
    }

    for (int i = 0; i < cnplant; i++) if (cplant[i].on && iabs(cplant[i].x - cpx) + iabs(cplant[i].y - cpy) < cradius() + 7)
    {
        cplant[i].on = 0; chwomb++; cgr += 2; cen += 600;
        csay("WOMB NUTRIENT"); beep(1000, 700);
    }
    if (cell_humanoid_next(chphase, chwomb, cmut, cgoal) == CELL_HUMANOID_CREATURE) cell_humanoid_born();
}

static void cell_humanoid_draw(void)
{
    int left = ccam, col = CELLPAL[ccfg.build.color & 7];
    char a[32];
    if (chphase == CH_CREATURE)
    {
        grad(0, 192, RGB(7, 18, 11), RGB(2, 8, 5));
        rect(0, 150, 256, 42, RGB(4, 11, 6));
        for (int i = 0; i < 14; i++)
        {
            int x = (i * 97 + 23) % 384;
            if (x < left - 12 || x > left + 268) continue;
            int y = 56 + (i * 71) % 86;
            if (i % 3 == 0) { rect(x - left - 1, y, 3, 26, RGB(8, 4, 2)); disc(x - left, y - 4, 7, RGB(3, 15, 7)); }
            else if (i % 3 == 1) disc(x - left, y, 6, RGB(9, 10, 11));
            else { rect(x - left, y, 5, 3, RGB(3, 13, 5)); rect(x - left + 2, y - 3, 1, 3, RGB(3, 13, 5)); }
        }
        for (int i = 0; i < cnplant; i++) if (cplant[i].on && cplant[i].x > left - 8 && cplant[i].x < left + 264)
        {
            int x = cplant[i].x - left;
            disc(x, cplant[i].y, 4, cplant[i].kind ? RGB(24, 8, 6) : RGB(27, 22, 4));
            px(x, cplant[i].y - 1, C_WHITE);
        }
        // the creature: legs, body, head, eye; the body plan comes from the Stage I build's colour
        disc(cpx - left, cpy, 5, col);
        rect(cpx - left - 3, cpy + 3, 2, 7, col); rect(cpx - left + 2, cpy + 3, 2, 7, col);
        disc(cpx - left + cdir * 6, cpy - 5, 3, col); px(cpx - left + cdir * 7, cpy - 6, C_WHITE);
        if (cabil & CELL_AB_GIANT) ring(cpx - left, cpy, 9, RGB(22, 16, 4));
    }
    else if (chphase == CH_WOMB)
    {
        grad(0, 192, RGB(21, 4, 8), RGB(8, 2, 4));
        for (int i = 0; i < 5; i++) ring(128, 100, 22 + i * 17 + (ct / 20) % 4, RGB(26, 8, 12));
        for (int i = 0; i < cnplant; i++) if (cplant[i].on) { disc(cplant[i].x, cplant[i].y, 4, RGB(26, 20, 6)); px(cplant[i].x, cplant[i].y - 1, C_WHITE); }
        disc(cpx, cpy, 4 + chwomb, col);
        px(cpx + cdir * 2, cpy - 2, C_WHITE);
    }
    else
    {
        grad(0, 192, RGB(4, 8, 20), RGB(1, 3, 10));
        for (int i = 0; i < 8; i++) { int y = 40 + i * 15 + ((sinLerp(ct * 10 + i * 500) * 2) >> 12); rect(0, y, 256, 1, RGB(6, 12, 26)); }
        disc(ceggx, ceggy, 16, RGB(30, 24, 10)); ring(ceggx, ceggy, 17, RGB(26, 18, 6)); disc(ceggx, ceggy, 8, RGB(30, 30, 18));
        for (int i = 0; i < cnprey; i++) if (cprey[i].on)
        {
            int bx = cprey[i].x, by = cprey[i].y;
            rect(bx - 5, by, 3, 1, RGB(20, 20, 24)); disc(bx, by, 3, RGB(20, 20, 24)); px(bx - 1, by - 1, C_WHITE);
        }
        rect(cpx - cdir * 5, cpy, 5, 1, col); disc(cpx, cpy, 3, col); px(cpx + cdir, cpy - 1, C_WHITE);
        if (cabil & CELL_AB_FAST) rect(cpx - cdir * 8, cpy + 1, 4, 1, C_ACC);
    }
    rect(0, 0, 256, 30, RGB(1, 3, 6));
    sprintf(a, "STAGE I: %s", cell_mode_name(ccfg.mode)); text(4, 2, a, C_GOLD);
    if (chphase == CH_SPERM) sprintf(a, "ABSORBED %d", chabs);
    else if (chphase == CH_WOMB) sprintf(a, "WOMB %d/%d", chwomb, CELL_WOMB_GOAL);
    else sprintf(a, "FOOD %d/%d", cmut, cgoal);
    text(248 - (int)strlen(a) * 8, 2, a, C_GRN);
    text(4, 12, ccfg.build.name, C_WHITE);
    sprintf(a, "%s", chphase == CH_SPERM ? "SPERM" : chphase == CH_WOMB ? "WOMB" : "CREATURE");
    text(248 - (int)strlen(a) * 8, 12, a, C_ACC);
    if (cmsgt) textc(128, 170, cmsg, C_GOLD);
    rect(0, 176, 256, 16, RGB(1, 3, 6));
    text(4, 182, chphase == CH_CREATURE ? "TAP TO WALK. EAT TO GROW." : "TAP TO SWIM. TOUCH TO ABSORB.", C_ACC);
}
