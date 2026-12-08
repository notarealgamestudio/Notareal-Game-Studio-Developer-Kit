// Somari Maker - test-play runtime: physics, power-ups, enemies, bosses, goal. Works on the play copy `pt` of the level.
#pragma once

#define FXS 8
typedef struct { s32 x, y, vx, vy; int w, h; } Body;
enum { E_NONE, E_WALK, E_SHELL, E_FLY, E_SPIKER, E_BHOP, E_BTHR, E_BCHG, E_BFLM, E_BOLT, E_EPROJ, E_ITEM, E_PODO };
typedef struct { Body b; u8 type, state, dir, sub; s16 timer, hp, inv; s32 hx, hy; } En;   // hx/hy: home position (swoopers)
#define MAXE 56
typedef struct { s16 x, y, vx, vy, life; u16 c; } Part;
#define MAXP 28

static u8 pt[LH][LW], po[LH][LW];
static En en[MAXE]; static Part pa[MAXP];
static int prng = 12345; static int rnd(void) { prng = prng * 1103515245 + 12345; return (prng >> 16) & 0x7fff; }

typedef struct { Body b; int pw, star, inv, dir, ground, coy, jbuf, dj, anim, coins, dead, deadt, win, wint, shootcd, frames, onspr; } Pl;
static Pl P; static int ptheme, phero, bosses, boss_total, boss_hpmax, pmsg_t; static char pmsg[28]; static int camx, play_clear, frm;
static int sx0, sy0;   // start position

static void say_p(const char *s, int t) { strncpy(pmsg, s, 27); pmsg[27] = 0; pmsg_t = t; }
static int tile_at(int tx, int ty) { if (tx < 0 || tx >= LW) return T_HARD; if (ty < 0 || ty >= LH) return T_AIR; return pt[ty][tx]; }
static void part(int x, int y, int vx, int vy, int life, u16 c) { for (int i = 0; i < MAXP; i++) if (pa[i].life <= 0) { pa[i].x = x; pa[i].y = y; pa[i].vx = vx; pa[i].vy = vy; pa[i].life = life; pa[i].c = c; return; } }
static void burst(int x, int y, int n, u16 c) { for (int i = 0; i < n; i++) part(x, y, (rnd() % 7 - 3) * 40, -(rnd() % 5) * 60 - 60, 22 + rnd() % 8, c); }

// sound hooks (defined in main.c)
static void sfx_jump(void); static void sfx_coin(void); static void sfx_stomp(void); static void sfx_hurt(void); static void sfx_goal(void); static void sfx_power(void); static void sfx_boss(void); static void sfx_spring(void); static void sfx_shoot(void); static void sfx_bump(void);

typedef struct { int hitx, ground, ceil, cx, cy; } Mv;
static void move_body(Body *b, Mv *m, int oneway)
{
    int oldbottom;
    m->hitx = m->ground = m->ceil = 0; m->cx = m->cy = -1;
    b->x += b->vx;
    { int x0 = b->x >> FXS, y0 = b->y >> FXS, x1 = x0 + b->w - 1, y1 = y0 + b->h - 1, ty0 = y0 >> 4, ty1 = y1 >> 4;
      if (b->vx > 0) { int tx = x1 >> 4; for (int ty = ty0; ty <= ty1; ty++) if (solid_t(tile_at(tx, ty))) { b->x = ((tx << 4) - b->w) << FXS; b->vx = 0; m->hitx = 1; break; } }
      else if (b->vx < 0) { int tx = x0 >> 4; for (int ty = ty0; ty <= ty1; ty++) if (solid_t(tile_at(tx, ty))) { b->x = ((tx + 1) << 4) << FXS; b->vx = 0; m->hitx = -1; break; } } }
    oldbottom = (b->y >> FXS) + b->h; b->y += b->vy;
    { int x0 = b->x >> FXS, y0 = b->y >> FXS, x1 = x0 + b->w - 1, y1 = y0 + b->h - 1, tx0 = x0 >> 4, tx1 = x1 >> 4;
      if (b->vy > 0) { int ty = y1 >> 4; for (int tx = tx0; tx <= tx1; tx++) { int t = tile_at(tx, ty); if (solid_t(t) || (oneway && t == T_ONEWAY && oldbottom <= (ty << 4))) { b->y = ((ty << 4) - b->h) << FXS; b->vy = 0; m->ground = 1; m->cx = tx; m->cy = ty; break; } } }
      else if (b->vy < 0) { int ty = y0 >> 4, best = -1, bd = 999, cxm = (x0 + x1) / 2; for (int tx = tx0; tx <= tx1; tx++) if (solid_t(tile_at(tx, ty))) { int d = abs(tx * 16 + 8 - cxm); if (d < bd) { bd = d; best = tx; } }
          if (best >= 0) { b->y = ((ty + 1) << 4) << FXS; b->vy = 0; m->ceil = 1; m->cx = best; m->cy = ty; } } }
}

static int boxhit(const Body *a, const Body *b) { int ax = a->x >> FXS, ay = a->y >> FXS, bx = b->x >> FXS, by = b->y >> FXS; return ax < bx + b->w && bx < ax + a->w && ay < by + b->h && by < ay + a->h; }

static En *spawn(int type, int x, int y, int w, int h)
{
    for (int i = 0; i < MAXE; i++) if (!en[i].type) { En *e = &en[i]; memset(e, 0, sizeof *e); e->type = type; e->b.x = (s32)x << FXS; e->b.y = (s32)y << FXS; e->b.w = w; e->b.h = h; e->dir = 0; e->hx = e->b.x; e->hy = e->b.y; return e; }
    return 0;
}
static void spawn_item(int tx, int ty, int sub)
{
    En *e = spawn(E_ITEM, tx * 16 + 1, ty * 16, 14, 14); if (!e) return; e->sub = sub; e->state = 16; e->dir = 1;
}
static const s8 BHP[4] = { 5, 5, 5, 5 };

static void spawn_level(void)
{
    memset(en, 0, sizeof en); memset(pa, 0, sizeof pa); bosses = 0; boss_total = 0; boss_hpmax = 5;
    for (int ty = 0; ty < LH; ty++) for (int tx = 0; tx < LW; tx++)
    {
        int o = po[ty][tx]; En *e = 0;
        if (pt[ty][tx] == T_START) { sx0 = tx * 16 + 2; sy0 = ty * 16 + 16 - 14; pt[ty][tx] = T_AIR; }
        switch (o)
        {
        case O_WALK: e = spawn(E_WALK, tx * 16 + 1, ty * 16 + 2, 14, 14); break;
        case O_SHELL: e = spawn(E_SHELL, tx * 16 + 1, ty * 16, 14, 16); break;
        case O_FLY: e = spawn(E_FLY, tx * 16 + 1, ty * 16 + 2, 14, 12); if (e) e->timer = rnd() & 255; break;
        case O_SPIKER: e = spawn(E_SPIKER, tx * 16 + 1, ty * 16 + 2, 14, 14); break;
        case O_BHOP: e = spawn(E_BHOP, tx * 16 - 5, ty * 16 - 10, 26, 26); break;
        case O_BTHR: e = spawn(E_BTHR, tx * 16 - 5, ty * 16 - 10, 26, 26); break;
        case O_BCHG: e = spawn(E_BCHG, tx * 16 - 5, ty * 16 - 10, 26, 26); break;
        case O_BFLM: e = spawn(E_BFLM, tx * 16 - 5, ty * 16 - 10, 26, 26); break;
        }
        if (e) { e->dir = 0; e->hp = (o >= O_BHOP) ? BHP[0] : 1; if (o >= O_BHOP) { bosses++; boss_total++; } }
    }
    memset(&P, 0, sizeof P); P.b.w = 12; P.b.h = 14; P.b.x = (s32)sx0 << FXS; P.b.y = (s32)sy0 << FXS; P.dir = 1; P.inv = 30;
    camx = 0; play_clear = 0;
}

static void p_size(int big)
{
    if (big && P.b.h == 14) { P.b.h = 28; P.b.y -= (s32)14 << FXS; }
    else if (!big && P.b.h == 28) { P.b.h = 14; P.b.y += (s32)14 << FXS; }
}
static void p_hurt(void)
{
    if (P.star > 0 || P.inv > 0 || P.dead || P.win) return;
    if (P.pw > 0) { P.pw = P.pw == 2 ? 1 : 0; if (P.pw == 0) p_size(0); P.inv = 100; sfx_hurt(); return; }
    P.dead = 1; P.deadt = 0; P.b.vy = -(5 << FXS) / 1; P.b.vx = 0; sfx_hurt(); say_p("OUCH!", 60);
}
static void p_kill_now(void) { if (P.dead) return; P.pw = 0; P.star = 0; P.inv = 0; p_hurt(); }

static void p_bump(int tx, int ty)
{
    int t = tile_at(tx, ty);
    if (t >= T_QCOIN && t <= T_QSTAR)
    {
        pt[ty][tx] = T_USED; sfx_bump();
        if (t == T_QCOIN) { P.coins++; sfx_coin(); part(tx * 16 + 6, ty * 16 - 4, 0, -260, 24, CRGB(31, 26, 4)); }
        else if (t == T_QGROW) spawn_item(tx, ty - 1, 0);
        else if (t == T_QSHOOT) spawn_item(tx, ty - 1, 1);
        else spawn_item(tx, ty - 1, 2);
    }
    else if (t == T_BRICK) { if (P.pw > 0) { pt[ty][tx] = T_AIR; burst(tx * 16 + 8, ty * 16 + 8, 8, TH[ptheme].brk); sfx_stomp(); } else sfx_bump(); }
}

static void en_die(En *e, int pts) { (void)pts; burst((e->b.x >> FXS) + e->b.w / 2, (e->b.y >> FXS) + e->b.h / 2, 5, CRGB(30, 28, 20)); e->type = E_NONE; }
static void boss_hit(En *e, int dmg)
{
    if (e->inv > 0) return;
    e->hp -= dmg; e->inv = 45; sfx_boss();
    if (e->hp <= 0)
    {
        burst((e->b.x >> FXS) + 13, (e->b.y >> FXS) + 13, 16, CRGB(31, 24, 6)); e->type = E_NONE; bosses--;
        if (bosses <= 0) say_p("BOSS DOWN! GOAL OPEN", 120); else say_p("BOSS DOWN!", 80);
        sfx_goal();
    }
}

static int pmaxrun, pgrav;
static void p_update(int kh, int kd)
{
    Mv m; int run = (kh & (KEY_B | KEY_Y)) != 0, fast = phero == 1;
    int g = ptheme == TH_SKY ? 0x1a : 0x34, accel = 0x1c, fric = ptheme == TH_CAVERN ? 0x04 : 0x1a, maxs = run ? 0x2a0 : 0x1a0;
    if (fast) { maxs = maxs * 6 / 5; accel += 4; }
    P.frames++; if (P.inv > 0) P.inv--; if (P.star > 0) P.star--; if (P.shootcd > 0) P.shootcd--;
    if (P.dead)
    {
        P.deadt++; P.b.vy += 0x30; if (P.b.vy > 0x600) P.b.vy = 0x600; P.b.y += P.b.vy; if (P.deadt > 100) { spawn_level(); }
        return;
    }
    if (P.win) { P.wint++; P.b.vx = 0x100; P.b.x += P.b.vx / 2; if (P.wint > 140) play_clear = 1; return; }
    // horizontal
    if (kh & KEY_LEFT) { P.b.vx -= accel; P.dir = -1; } else if (kh & KEY_RIGHT) { P.b.vx += accel; P.dir = 1; }
    else { if (P.b.vx > fric) P.b.vx -= fric; else if (P.b.vx < -fric) P.b.vx += fric; else P.b.vx = 0; }
    if (P.b.vx > maxs) P.b.vx = maxs; if (P.b.vx < -maxs) P.b.vx = -maxs;
    // jump: coyote time + buffer, variable height, hero B double jump
    if (P.ground) { P.coy = 6; P.dj = fast; } else if (P.coy > 0) P.coy--;
    if (kd & KEY_A) P.jbuf = 6; else if (P.jbuf > 0) P.jbuf--;
    if (P.jbuf > 0 && P.coy > 0) { P.b.vy = ptheme == TH_SKY ? -0x4c0 : -0x520; if (fast) P.b.vy -= 0x20; P.coy = 0; P.jbuf = 0; P.ground = 0; sfx_jump(); }
    else if (P.jbuf > 0 && P.dj && !P.ground) { P.b.vy = -0x480; P.dj = 0; P.jbuf = 0; sfx_jump(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h, 4, CRGB(24, 28, 31)); }
    P.b.vy += g; if (P.b.vy < 0 && !(kh & KEY_A)) P.b.vy += g; if (P.b.vy > 0x600) P.b.vy = 0x600;
    // bolts
    if (P.pw == 2 && (kd & (KEY_B | KEY_Y)) && P.shootcd == 0)
    {
        int n = 0; for (int i = 0; i < MAXE; i++) if (en[i].type == E_BOLT) n++;
        if (n < 2) { En *e = spawn(E_BOLT, (P.b.x >> FXS) + (P.dir > 0 ? 12 : -4), (P.b.y >> FXS) + 8, 6, 6); if (e) { e->b.vx = P.dir * 0x380; e->b.vy = 0x100; e->timer = 90; P.shootcd = 12; sfx_shoot(); } }
    }
    move_body(&P.b, &m, 1);
    P.ground = m.ground;
    if (m.ceil) p_bump(m.cx, m.cy);
    if (m.ground && m.cy >= 0 && tile_at(m.cx, m.cy) == T_SPRING) { P.b.vy = -0x780; P.ground = 0; P.coy = 0; sfx_spring(); }
    // tile contacts: coins, spikes, goal, lava, pit
    { int x0 = P.b.x >> FXS, y0 = P.b.y >> FXS, x1 = x0 + P.b.w - 1, y1 = y0 + P.b.h - 1;
      for (int ty = y0 >> 4; ty <= (y1 >> 4); ty++) for (int tx = x0 >> 4; tx <= (x1 >> 4); tx++)
      {
          int t = tile_at(tx, ty);
          if (t == T_COIN) { pt[ty][tx] = T_AIR; P.coins++; sfx_coin(); }
          else if (t == T_SPIKE && y1 > ty * 16 + 7) p_hurt();
          else if (t == T_GOAL) { if (bosses > 0) { if (pmsg_t < 20) say_p("DEFEAT THE BOSS!", 70); } else { P.win = 1; P.wint = 0; sfx_goal(); say_p("LEVEL CLEAR!", 200); } }
      }
      if (y0 > LH * 16 + 20) { p_kill_now(); }
      if (ptheme == TH_FORT && y1 > (LH - 1) * 16 + 10 && tile_at((x0 + x1) / 2 >> 4, LH - 1) == T_AIR) { P.pw = 0; P.inv = 0; P.star = 0; p_kill_now(); } }
    if (P.ground && P.b.vx) P.anim += abs(P.b.vx) >> 6; else if (!P.ground) P.anim = 0;
}

static void en_update(En *e, int idx)
{
    Mv m; Body *b = &e->b; int pxc = (P.b.x >> FXS) + 6, exc = (b->x >> FXS) + b->w / 2, toward = pxc > exc ? 1 : -1;
    (void)idx;
    if (abs(exc - ((camx) + 128)) > 330 && e->type != E_BOLT && e->type != E_PODO) return;   // dormant when far from the screen
    if (e->inv > 0) e->inv--; e->timer++;
    switch (e->type)
    {
    case E_WALK: case E_SPIKER: case E_SHELL:
        if (e->type == E_SHELL && e->state == 1) { b->vx = 0; if (e->timer > 400) { e->state = 0; e->b.h = 16; e->b.y -= 4 << FXS; } }
        if (e->dir == 0) e->dir = 2; { int d = e->dir == 2 ? -1 : 1; int sp = e->type == E_SPIKER ? 0x70 : 0x80; if (e->type == E_SHELL && e->state == 2) sp = 0x380; if (!(e->type == E_SHELL && e->state == 1)) b->vx = d * sp; }
        b->vy += 0x30; if (b->vy > 0x600) b->vy = 0x600; move_body(b, &m, 0);
        if (m.hitx) e->dir = m.hitx > 0 ? 1 : 2; else if (b->vx == 0 && !(e->type == E_SHELL && e->state == 1)) e->dir = e->dir == 2 ? 1 : 2;
        // sliding shells flatten other enemies
        if (e->type == E_SHELL && e->state == 2) for (int i = 0; i < MAXE; i++) { En *o = &en[i]; if (o != e && o->type >= E_WALK && o->type <= E_SPIKER && boxhit(b, &o->b)) en_die(o, 100); }
        break;
    case E_FLY: { int t = e->timer; b->x = e->hx + ((s32)(sinLerp(t * 150) * 60 >> 12) << FXS); b->y = e->hy + ((s32)(sinLerp(t * 300) * 14 >> 12) << FXS); e->dir = cosLerp(t * 150) > 0 ? 1 : 2; break; }
    case E_BHOP:
        b->vy += 0x30; if (b->vy > 0x600) b->vy = 0x600; move_body(b, &m, 0);
        if (m.ground) { b->vx = 0; if (e->state == 1) { e->state = 0; e->timer = 0; sfx_stomp(); } if (e->timer > 50) { e->state = 1; e->sub++; b->vy = (e->sub % 3 == 0) ? -0x680 : -0x500; b->vx = toward * 0x180; e->dir = toward > 0 ? 1 : 2; } }
        break;
    case E_BTHR:
        e->dir = toward > 0 ? 1 : 2; { int home = (e->hx >> FXS); int cur = b->x >> FXS; b->vx = (e->timer / 90 & 1) ? 0x80 : -0x80; if (cur < home - 48) b->vx = 0x80; if (cur > home + 48) b->vx = -0x80; }
        b->vy += 0x30; move_body(b, &m, 0);
        if (e->timer % 90 == 60) { En *p = spawn(E_EPROJ, exc - 4, (b->y >> FXS) + 2, 8, 8); if (p) { p->b.vx = toward * 0x190; p->b.vy = -0x400; p->sub = 0; p->timer = 0; sfx_shoot(); } }
        break;
    case E_BCHG:
        b->vy += 0x30; if (b->vy > 0x600) b->vy = 0x600;
        if (e->state == 0) { b->vx = 0; e->dir = toward > 0 ? 1 : 2; if (e->timer > 55) { e->state = 1; e->timer = 0; } }
        else if (e->state == 1) { b->vx = (e->dir == 1 ? 1 : -1) * 0x340; }
        else { b->vx = 0; if (e->timer > 80) { e->state = 0; e->timer = 0; } }
        move_body(b, &m, 0);
        if (e->state == 1 && m.hitx) { e->state = 2; e->timer = 0; sfx_stomp(); }
        break;
    case E_BFLM:
        e->dir = toward > 0 ? 1 : 2; b->vy += 0x30; move_body(b, &m, 0);
        if (e->timer % 110 == 70) for (int k = 0; k < 3; k++) { En *p = spawn(E_EPROJ, exc + toward * (14 + k * 14), (b->y >> FXS) + 8, 8, 8); if (p) { p->b.vx = toward * 0x1c0; p->sub = 1; p->timer = -k * 6; } }
        if (e->timer % 110 == 70) sfx_shoot();
        b->vx = (e->timer % 110 < 60) ? toward * 0x40 : 0; break;
    case E_BOLT:
        b->vy += 0x28; move_body(b, &m, 0); if (m.ground) b->vy = -0x2c0; if (m.hitx || e->timer <= 0) { burst(b->x >> FXS, b->y >> FXS, 3, CRGB(12, 28, 31)); e->type = E_NONE; return; } e->timer--;
        if (e->b.vx == 0) e->type = E_NONE;
        for (int i = 0; i < MAXE; i++) { En *o = &en[i]; if (o->type >= E_WALK && o->type <= E_BFLM && boxhit(b, &o->b)) { if (o->type >= E_BHOP) boss_hit(o, 1); else en_die(o, 200); e->type = E_NONE; sfx_stomp(); return; } }
        break;
    case E_EPROJ:
        if (e->timer < 0) { e->timer++; return; } if (e->sub == 0) b->vy += 0x30;
        move_body(b, &m, 0); if (m.hitx || m.ground || m.ceil || e->timer > 200 || (b->y >> FXS) > LH * 16 + 20) { e->type = E_NONE; return; } e->timer++;
        if (boxhit(b, &P.b)) { if (P.star <= 0) p_hurt(); e->type = E_NONE; }
        break;
    case E_PODO:
        b->vy += 0x1c; b->y += b->vy; if ((b->y >> FXS) > LH * 16 + 16) { e->type = E_NONE; return; }
        if (boxhit(b, &P.b)) p_hurt(); break;
    case E_ITEM:
        if (e->state > 0) { b->y -= 1 << FXS; e->state--; return; }
        if (e->sub == 2) { b->vx = e->dir ? 0x180 : -0x180; b->vy += 0x30; move_body(b, &m, 0); if (m.ground) b->vy = -0x480; if (m.hitx) e->dir = !e->dir; }
        else { b->vx = e->dir ? 0x90 : -0x90; b->vy += 0x30; move_body(b, &m, 0); if (m.hitx) e->dir = !e->dir; }
        if ((b->y >> FXS) > LH * 16 + 20) { e->type = E_NONE; return; }
        if (!P.dead && boxhit(b, &P.b))
        {
            if (e->sub == 0) { if (P.pw == 0) { P.pw = 1; p_size(1); } else P.coins++; }
            else if (e->sub == 1) { if (P.pw == 0) p_size(1); P.pw = 2; }
            else P.star = 600;
            sfx_power(); e->type = E_NONE;
        }
        return;
    }
    if (b->y >> FXS > LH * 16 + 40 && e->type != E_FLY) { e->type = E_NONE; return; }
    // player contact
    if (e->type >= E_WALK && e->type <= E_BFLM && !P.dead && !P.win && boxhit(b, &P.b))
    {
        int pbot = (P.b.y >> FXS) + P.b.h, etop = b->y >> FXS, stomp = P.b.vy > 0 && pbot - etop < 12;
        int boss = e->type >= E_BHOP;
        if (P.star > 0) { if (boss) boss_hit(e, 1); else en_die(e, 100); return; }
        if (e->type == E_SHELL && e->state == 1) { e->state = 2; e->timer = 0; e->dir = toward > 0 ? 2 : 1; e->inv = 12; sfx_stomp(); return; }
        if (e->type == E_SHELL && e->state == 2 && e->inv > 0) return;
        if (e->type == E_SPIKER) { p_hurt(); return; }
        if (stomp)
        {
            P.b.vy = (P.dj ? -0x400 : -0x400); sfx_stomp();
            if (boss) { if (e->type == E_BCHG && e->state == 2) boss_hit(e, 2); else boss_hit(e, 1); if (e->type == E_BCHG && e->state != 2) { e->state = 0; e->timer = 0; } }
            else if (e->type == E_SHELL) { if (e->state == 0) { e->state = 1; e->timer = 0; e->b.h = 12; e->b.y += 4 << FXS; } else if (e->state == 2) { e->state = 1; e->timer = 0; } }
            else en_die(e, 100);
        }
        else if (e->inv <= 0 || !boss) p_hurt();
    }
}

static void world_update(int kh, int kd)
{
    frm++; if (pmsg_t > 0) pmsg_t--;
    p_update(kh, kd);
    for (int i = 0; i < MAXE; i++) if (en[i].type) en_update(&en[i], i);
    for (int i = 0; i < MAXP; i++) if (pa[i].life > 0) { pa[i].x += pa[i].vx >> 6; pa[i].y += pa[i].vy >> 6; pa[i].vy += 20; pa[i].life--; }
    // fortress: lava fireballs from the pits
    if (ptheme == TH_FORT && frm % 80 == 0) { int tx = ((camx >> 4) + rnd() % 16); if (tile_at(tx, LH - 1) == T_AIR) { En *e = spawn(E_PODO, tx * 16 + 4, LH * 16, 8, 8); if (e) e->b.vy = -(0x6a0 + (rnd() & 0x60)); } }
    // camera
    { int want = (P.b.x >> FXS) - 120; if (want < 0) want = 0; if (want > LW * 16 - 256) want = LW * 16 - 256; camx += (want - camx) / 4; if (abs(want - camx) < 2) camx = want; }
}
