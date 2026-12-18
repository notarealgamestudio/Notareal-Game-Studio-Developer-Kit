// Somari Maker - test-play runtime: physics, power-ups, enemies, bosses, goal. Works on the play copy `pt` of the level.
#pragma once

#define FXS 8
typedef struct { s32 x, y, vx, vy; int w, h; } Body;
enum { E_NONE, E_WALK, E_SHELL, E_FLY, E_SPIKER, E_BHOP, E_BTHR, E_BCHG, E_BFLM, E_BGAT, E_BOLT, E_EPROJ, E_ITEM, E_PODO };
typedef struct { Body b; u8 type, state, dir, sub; s16 timer, hp, inv; s32 hx, hy; s8 dying; } En;   // hx/hy: home position (swoopers)
#define MAXE 56
typedef struct { s16 x, y, vx, vy, life; u16 c; } Part;
#define MAXP 28

static u8 pt[LH][LW], po[LH][LW]; static int nloop, loopc[8], loopr[8], ntube, tubec[16], tuber[16], plen = 160, pscroll, ptimer, ptime_left, cp_x, cp_y, deaths, tcount, hid_up, nfb, fbx[16], fby[16], camfx, last_hit_t; static s16 trail_x[300], trail_y[300]; static int trail_n;
typedef struct { s16 x0, x, dx; s32 fy; s16 vy, timer; u8 type, on, gone; } Lf;   // lifts: type 0 slides sideways, type 1 falls after you stand on it
#define MAXL 12
static Lf lf[MAXL]; static int nlf, nwarp, wx[8], wy[8];
static En en[MAXE]; static Part pa[MAXP];
static int prng = 12345; static int rnd(void) { prng = prng * 1103515245 + 12345; return (prng >> 16) & 0x7fff; }

typedef struct { Body b; int keys, onlift, skid, roll, jspin, crouch, sdc, inloop, lang, lspd, ldir, lidx, intube, tidx, tidir, tprog, tspd, slope, pw, star, inv, dir, ground, coy, jbuf, dj, anim, coins, dead, deadt, win, wint, shootcd, frames, onspr, spark, glide, dive, drop, shield, score, combo, combot; } Pl;   // spark: SONICHU's spark; drop: air drop dash; shield: blocks one hit
static Pl P; static int ptheme, phero, bosses, boss_total, boss_hpmax, pmsg_t; static char pmsg[28]; static int camx, play_clear, frm;
static int fx_lc = -1, fx_lr = -1, fx_trig;   // placed sound effects: the FX cell the hero is touching, trigger count (debug)
static int sx0, sy0;   // start position

// ---- course rules: the clear condition, the run counters it uses, the intro card, and the optional sub area
// (a second room behind a warp pipe, Mario Maker style). main.c sets all of these in begin_play().
static int pcond, pcondv, p_kills, p_hits, p_doors, intro_t, in_sub;
static int coin_total;                 // coins in the course: the hidden second medal and the ALL COINS goal use it
static char ptitle[16];
static u8 p2t[LH][LW], p2o[LH][LW]; static int p2len, p2ok, p2_btx = -1, p2_bty = -1;   // the other area while playing
static char cond_buf[28];
static const char *cond_text(void)
{
    if (pcond == CT_COINS) { sprintf(cond_buf, "GOAL: %d COINS", pcondv); return cond_buf; }
    if (pcond == CT_KILLS) { sprintf(cond_buf, "GOAL: %d ENEMIES", pcondv); return cond_buf; }
    if (pcond == CT_NOHIT) return "GOAL: FINISH WITH NO HITS";
    if (pcond == CT_DOOR) return "GOAL: OPEN THE DOOR";
    if (pcond == CT_ALLC) return "GOAL: ALL COINS";
    if (pcond == CT_NODEATH) return "GOAL: NO DEATHS";
    if (pcond == CT_FAST) { sprintf(cond_buf, "GOAL: IN %d SEC", pcondv); return cond_buf; }
    return "GOAL: REACH THE FLAG";
}
static int cond_met(void)
{
    if (pcond == CT_COINS) return P.coins >= pcondv;
    if (pcond == CT_KILLS) return p_kills >= pcondv;
    if (pcond == CT_NOHIT) return p_hits == 0;
    if (pcond == CT_DOOR) return p_doors != 0;
    if (pcond == CT_ALLC) return coin_total > 0 && P.coins >= coin_total;
    if (pcond == CT_NODEATH) return deaths == 0;
    if (pcond == CT_FAST) return tcount <= pcondv * 60;
    return 1;
}
static void pg_area(int to_sub);   // main.c swaps the play layers between the main area and the sub area

static u16 brk_col(void);
static void say_p(const char *s, int t) { strncpy(pmsg, s, 27); pmsg[27] = 0; pmsg_t = t; }
static int tile_at(int tx, int ty) { if (tx < 0 || tx >= plen) return T_HARD; if (ty < 0 || ty >= LH) return T_AIR; return pt[ty][tx]; }
// solid for this frame: an ON block is solid only while the switch is on, an OFF block only while it is off
static int solid_g(int t) { if (t == T_BLOCK_ON) return sw_on; if (t == T_BLOCK_OFF) return !sw_on; return solid_t(t); }
static u16 brk_col(void) { return ((const u16 *)pal_bin)[(ptheme * NSTYLE + 1) * 128 + 11]; }
static void part(int x, int y, int vx, int vy, int life, u16 c) { for (int i = 0; i < MAXP; i++) if (pa[i].life <= 0) { pa[i].x = x; pa[i].y = y; pa[i].vx = vx; pa[i].vy = vy; pa[i].life = life; pa[i].c = c; return; } }
static void burst(int x, int y, int n, u16 c) { for (int i = 0; i < n; i++) part(x, y, (rnd() % 7 - 3) * 40, -(rnd() % 5) * 60 - 60, 22 + rnd() % 8, c); }

// sound hooks (defined in main.c)
static void sfx_rev(int c); static void sfx_dash(void); static void sfx_roll(void); static void sfx_jump(void); static void sfx_coin(void); static void sfx_stomp(void); static void sfx_hurt(void); static void sfx_goal(void); static void sfx_power(void); static void sfx_boss(void); static void sfx_spring(void); static void sfx_shoot(void); static void sfx_bump(void);
static void fx_play(int id);   // play a placed sound effect (Soundfrog), defined in main.c

typedef struct { int hitx, ground, ceil, cx, cy; } Mv;
static void move_body(Body *b, Mv *m, int oneway)
{
    int oldbottom;
    m->hitx = m->ground = m->ceil = 0; m->cx = m->cy = -1;
    b->x += b->vx;
    { int x0 = b->x >> FXS, y0 = b->y >> FXS, x1 = x0 + b->w - 1, y1 = y0 + b->h - 1, ty0 = y0 >> 4, ty1 = y1 >> 4;
      if (b->vx > 0) { int tx = x1 >> 4; for (int ty = ty0; ty <= ty1; ty++) if (solid_g(tile_at(tx, ty))) { b->x = ((tx << 4) - b->w) << FXS; b->vx = 0; m->hitx = 1; break; } }
      else if (b->vx < 0) { int tx = x0 >> 4; for (int ty = ty0; ty <= ty1; ty++) if (solid_g(tile_at(tx, ty))) { b->x = ((tx + 1) << 4) << FXS; b->vx = 0; m->hitx = -1; break; } } }
    oldbottom = (b->y >> FXS) + b->h; b->y += b->vy;
    { int x0 = b->x >> FXS, y0 = b->y >> FXS, x1 = x0 + b->w - 1, y1 = y0 + b->h - 1, tx0 = x0 >> 4, tx1 = x1 >> 4;
      if (b->vy > 0) { int ty = y1 >> 4; for (int tx = tx0; tx <= tx1; tx++) { int t = tile_at(tx, ty); if (solid_g(t) || (oneway && t == T_ONEWAY && oldbottom <= (ty << 4))) { b->y = ((ty << 4) - b->h) << FXS; b->vy = 0; m->ground = 1; m->cx = tx; m->cy = ty; break; } } }
      else if (b->vy < 0) { int ty = y0 >> 4, best = -1, bd = 999, cxm = (x0 + x1) / 2; for (int tx = tx0; tx <= tx1; tx++) if (solid_g(tile_at(tx, ty)) || (hid_up && tile_at(tx, ty) == T_HIDDEN)) { int d = abs(tx * 16 + 8 - cxm); if (d < bd) { bd = d; best = tx; } }
          if (best >= 0) { b->y = ((ty + 1) << 4) << FXS; b->vy = 0; m->ceil = 1; m->cx = best; m->cy = ty; } } 
      if (!m->ground && b->vy >= 0) { int ty = (y1 + 1) >> 4; for (int tx = tx0; tx <= tx1; tx++) { int t = tile_at(tx, ty); if (solid_g(t) || (oneway && t == T_ONEWAY && oldbottom <= (ty << 4))) { b->y = ((ty << 4) - b->h) << FXS; b->vy = 0; m->ground = 1; m->cx = tx; m->cy = ty; break; } } } }   // resting probe: stay 'grounded' while standing (gravity alone only crosses a pixel every few frames)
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
static const s8 BHP[5] = { 5, 5, 5, 5, 5 };

static void area_scan(void)   // read the play layers (pt/po) into enemies, lifts, warps, fire bars and loops
{
    memset(en, 0, sizeof en); memset(pa, 0, sizeof pa); nlf = 0; nwarp = 0; nfb = 0; nloop = 0; ntube = 0; bosses = 0; boss_total = 0; boss_hpmax = 5;
    for (int ty = 0; ty < LH; ty++) for (int tx = 0; tx < LW; tx++)
    {
        int o = po[ty][tx] >= O_LOOPMARK ? 0 : po[ty][tx] & 63, wing = po[ty][tx] >= O_LOOPMARK ? 0 : po[ty][tx] & O_WING; if (po[ty][tx] == O_LOOPMARK && nloop < 8) { loopc[nloop] = tx; loopr[nloop++] = ty; }
        if (pt[ty][tx] == T_TUNNEL && ntube < 16 && ty - TUBE_H + 1 >= 0 && (ty + 1 >= LH || solid_t(pt[ty + 1][tx])) && !(tx > 0 && pt[ty][tx - 1] == T_TUNNEL)) { tubec[ntube] = tx; tuber[ntube++] = ty; }   // bottom-left cell of a tube
        En *e = 0; if (pt[ty][tx] == T_FIREBAR && nfb < 16) { fbx[nfb] = tx; fby[nfb++] = ty; }
        if ((pt[ty][tx] == T_LIFT || pt[ty][tx] == T_FALL) && nlf < MAXL) { Lf *l = &lf[nlf++]; memset(l, 0, sizeof *l); l->x0 = l->x = tx * 16; l->fy = (s32)(ty * 16) << 8; l->type = pt[ty][tx] == T_FALL; pt[ty][tx] = T_AIR; }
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
        case O_BGAT: e = spawn(E_BGAT, tx * 16 - 5, ty * 16 - 10, 26, 26); break;
        }
        if (e) { if (wing) e->sub |= 1; e->dir = 0; e->hp = o == O_BGAT ? BHP[4] : (o >= O_BHOP) ? BHP[0] : 1; if (o >= O_BHOP) { bosses++; boss_total++; } }
    }
    for (int tx = 0; tx < plen; tx++) for (int ty = 0; ty < LH; ty++) if (pt[ty][tx] == T_WARP && nwarp < 8) { wx[nwarp] = tx; wy[nwarp++] = ty; }
}
static void spawn_level(void)
{
    area_scan();
    sw_on = 0;   // every course starts with the switch OFF
    memset(&P, 0, sizeof P); P.b.w = 12; P.b.h = 14; P.b.x = (s32)sx0 << FXS; P.b.y = (s32)sy0 << FXS; P.dir = 1; P.inv = 30;
    P.spark = phero == 1;   // SONICHU starts each level with one spark; SOMARI has none
    camx = 0; camfx = 0; play_clear = 0; ptime_left = ptimer ? ptimer * 60 : 0; fx_lc = fx_lr = -1;
    if (cp_set) { P.b.x = (s32)cp_x << FXS; P.b.y = (s32)cp_y << FXS; camx = cp_x - 100; if (camx < 0) camx = 0; if (camx > plen * 16 - 256) camx = plen * 16 - 256; camfx = camx << 8; }
}

static void p_size(int big)
{
    if (big && P.b.h == 14) { P.b.h = 28; P.b.y -= (s32)14 << FXS; }
    else if (!big && P.b.h == 28) { P.b.h = 14; P.b.y += (s32)14 << FXS; }
}
static int score_mult(void) { int m = P.combo > 0 ? P.combo : 1; return m > 8 ? 8 : m; }
static void add_score(int base)
{
    P.combo = P.combot > 0 ? P.combo + 1 : 1;
    P.combot = 150;
    P.score += base * score_mult();
}
static void p_hurt(void)
{
    if (P.star > 0 || P.inv > 0 || P.dead || P.win) return;
    if (P.shield) { P.shield = 0; P.inv = 100; P.combo = 0; P.combot = 0; sfx_bump(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h / 2, 8, CRGB(10, 26, 31)); say_p("SHIELD BROKE!", 70); return; }
    p_hits++;
    if (P.pw > 0) { P.pw = P.pw >= 2 ? 1 : 0; P.glide = P.dive = 0; if (P.pw == 0) p_size(0); P.inv = 100; sfx_hurt(); return; }
    P.dead = 1; deaths++; P.deadt = 0; P.b.vy = -(5 << FXS) / 1; P.b.vx = 0; sfx_hurt(); say_p("OUCH!", 60);
}
static void p_kill_now(void) { if (P.dead) return; P.pw = 0; P.star = 0; P.inv = 0; p_hurt(); }

static void p_bump(int tx, int ty)
{
    int t = tile_at(tx, ty);
    if (t >= T_QCOIN && t <= T_QSTAR)
    {
        pt[ty][tx] = T_USED; sfx_bump();
        if (t == T_QCOIN) { P.coins++; add_score(100); sfx_coin(); part(tx * 16 + 6, ty * 16 - 4, 0, -260, 24, CRGB(31, 26, 4)); }
        else if (t == T_QGROW) spawn_item(tx, ty - 1, 0);
        else if (t == T_QSHOOT) spawn_item(tx, ty - 1, 1);
        else spawn_item(tx, ty - 1, 2);
    }
    else if (t == T_HIDDEN) { pt[ty][tx] = T_USED; sfx_bump(); P.coins++; add_score(100); sfx_coin(); part(tx * 16 + 6, ty * 16 - 4, 0, -260, 24, CRGB(31, 26, 4)); }
    else if (t == T_BRICK) { if (P.pw > 0) { pt[ty][tx] = T_AIR; burst(tx * 16 + 8, ty * 16 + 8, 8, brk_col()); sfx_stomp(); } else sfx_bump(); }
    else if (t == T_SWITCH)
    {   // bump the lever from below: every ON/OFF block in the course changes state, and a block that turns
        // solid around the hero lifts him clear instead of trapping him inside it
        sw_on = !sw_on; sfx_power(); part(tx * 16 + 8, ty * 16 + 14, 0, -200, 20, CRGB(31, 28, 8));
        say_p(sw_on ? "SWITCH ON" : "SWITCH OFF", 60);
        int x0 = P.b.x >> FXS, x1 = x0 + P.b.w - 1, y0 = P.b.y >> FXS, y1 = y0 + P.b.h - 1, row = -1;
        for (int yy = y0 >> 4; yy <= y1 >> 4; yy++) for (int xx = x0 >> 4; xx <= x1 >> 4; xx++) if (solid_g(tile_at(xx, yy))) row = yy;
        if (row >= 0) { P.b.y = (s32)(row * 16 - P.b.h) << FXS; P.b.vy = 0; P.ground = 1; P.coy = 0; }
    }
}

static void en_die(En *e, int pts) { (void)pts; if (e->type >= E_WALK && e->type <= E_BGAT) { p_kills++; add_score(200); } burst((e->b.x >> FXS) + e->b.w / 2, (e->b.y >> FXS) + e->b.h / 2, 5, CRGB(30, 28, 20)); e->type = E_NONE; }
static void boss_hit(En *e, int dmg)
{
    if (e->inv > 0) return;
    e->hp -= dmg; e->inv = 45; sfx_boss();
    if (e->hp <= 0)
    {
        burst((e->b.x >> FXS) + 13, (e->b.y >> FXS) + 13, 16, CRGB(31, 24, 6)); e->type = E_NONE; bosses--; p_kills++; add_score(1000);
        if (bosses <= 0) say_p("BOSS DOWN! GOAL OPEN", 120); else say_p("BOSS DOWN!", 80);
        sfx_goal();
    }
}

// Feather dive: a dive that lands on bricks smashes them and the hero drops through the hole. The cells checked are his
// own row and the few pixels below his feet, so the break is always the floor he just hit.
static void dive_break(Mv *m)
{
    if (P.pw != 3 || !P.dive) return;
    int x0 = P.b.x >> FXS, x1 = x0 + P.b.w - 1, y1 = (P.b.y >> FXS) + P.b.h - 1, n = 0;
    for (int ty = y1 >> 4; ty <= (y1 + 5) >> 4; ty++) for (int tx = x0 >> 4; tx <= x1 >> 4; tx++)
        if (tile_at(tx, ty) == T_BRICK) { pt[ty][tx] = T_AIR; burst(tx * 16 + 8, ty * 16 + 8, 6, brk_col()); n++; }
    if (n) { P.ground = 0; P.b.y += (s32)2 << FXS; P.b.vy = 0x300; if (m) m->ground = 0; sfx_stomp(); }
}
static int slope_snap(int wasg)   // 45-degree slopes: snap the feet to the slope surface (non-solid tiles, so they are walkable in both directions)
{
    int fx = (P.b.x >> FXS) + P.b.w / 2, by = (P.b.y >> FXS) + P.b.h; if (P.b.vy < 0) return 0;
    for (int k = 0; k < 2; k++)
    {
        int r = k == 0 ? (by - 1) >> 4 : by >> 4, t = tile_at(fx >> 4, r);
        if (t == T_SLOPER || t == T_SLOPEL)
        {
            int lx = fx & 15, surf = r * 16 + (t == T_SLOPER ? 16 - lx : 1 + lx);
            if (by >= surf || (wasg && surf - by <= 6)) { P.b.y = (s32)(surf - P.b.h) << FXS; P.b.vy = 0; return t; }
        }
    }
    return 0;
}
// SONICHU's spark (R): one a level, and it hits every enemy on the screen at once with a bolt storm. Bosses take one hit.
static int spark_flash;   // frames the play screen draws the white flash for
static void do_spark(void)
{
    int n = 0;
    P.spark = 0;
    for (int i = 0; i < MAXE; i++)
    {
        En *e = &en[i]; if (!e->type || e->type == E_ITEM) continue;
        int ex = (e->b.x >> FXS) + e->b.w / 2, ey = (e->b.y >> FXS) + e->b.h / 2;
        if (ex < camx - 8 || ex > camx + 264) continue;          // on screen only; off-screen enemies keep going
        burst(ex, ey, 8, CRGB(31, 31, 20));
        if (e->type >= E_BHOP && e->type <= E_BGAT) boss_hit(e, 1); else en_die(e, 100);
        n++;
    }
    for (int k = 0; k < 56; k++) part(camx + rnd() % 256, 4 + rnd() % 150, (rnd() % 7 - 3) * 70, (rnd() % 7 - 3) * 70, 12 + rnd() % 10, CRGB(31, 31, 18));
    for (int k = 0; k < 10; k++) burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + 6, 2, CRGB(31, 30, 12));
    spark_flash = 6; sfx_boss();
    say_p(n > 1 ? "SPARK! SCREEN CLEAR" : "SPARK!", 70);
}
// Loops: a 5x5-tile footprint (80 x 80 px) so the ring art has room and the hero fits inside the hole. With enough
// speed the hero is carried once round the inside of the ring - in at the bottom, up the near side, over the top, down
// the far side and out on the floor past the ring, still rolling, like a Sonic loop. Climbing costs speed, the drop
// down the far side gives it back, and a hero who is too slow near the top falls out of the loop.
// The old 4x4 footprint was smaller than the ring art and dropped him back on the entry spot, so the entry check
// caught him again next frame and the loop went round for ever (the owner's report).
#define LOOP_R 33          // radius: 66 px across, inside the 80 px ring art
#define LOOP_MIN 0x240
#define LOOP_FULL 65536    // one full turn: the binary angle wraps every 65536, so 2*pi
static void loop_step(void)
{
    int cx = loopc[P.lidx] * 16 + 40, floorY = (loopr[P.lidx] + 5) * 16, cy = floorY - LOOP_R, x, y, a, s, c;
    int dang = (P.lspd * 41) / LOOP_R; if (dang < 1) dang = 1;   // angle per frame: the arc it covers matches the speed he came in at
    if (P.lang < 32768) P.lspd -= P.lspd >> 7; else P.lspd += 20;   // up the near side: lose speed; down the far side: gain it
    if (P.lspd < 0) P.lspd = 0; if (P.lspd > 0x600) P.lspd = 0x600;
    P.lang += dang;
    // sinLerp/cosLerp take a half turn, so fold the angle and negate both in the second half
    a = P.lang & 32767; s = (sinLerp(a) * LOOP_R) >> 12; c = (cosLerp(a) * LOOP_R) >> 12;
    if (P.lang & 32768) { s = -s; c = -c; }
    x = cx + P.ldir * s; y = cy + c;
    P.b.x = (s32)(x - P.b.w / 2) << FXS; P.b.y = (s32)(y - P.b.h) << FXS;   // feet on the ring, body inside it
    P.b.vx = P.b.vy = 0; P.anim++;
    if (P.lang >= LOOP_FULL)
    {   // full turn done: out on the floor PAST the far side of the ring, still rolling at the speed he left the loop with
        int ex = cx + P.ldir * (LOOP_R + 10) - P.b.w / 2; if (ex < 0) ex = 0; if (ex > plen * 16 - P.b.w) ex = plen * 16 - P.b.w;
        P.inloop = 0; P.b.x = (s32)ex << FXS; P.b.y = (s32)(floorY - P.b.h) << FXS; P.b.vx = P.ldir * P.lspd; P.b.vy = 0; P.ground = 1; P.roll = 1; P.dir = P.ldir; return;
    }
    if (P.lang > 14000 && P.lang < 24000 && P.lspd < 0x120) { P.inloop = 0; P.b.vx = -P.ldir * 0x60; P.b.vy = 0x80; P.roll = 0; P.jspin = 1; P.ground = 0; say_p("TOO SLOW", 40); }   // stalled near the top: drop back down
}
// Tunnels (Sonic style): a 2x5 tube standing on the floor. Run into the bottom mouth with speed and it carries the hero
// up the inside and fires him out of the top; drop into the top mouth and it carries him down and fires him out of the
// bottom, still rolling. The tube itself is not solid, so a slow hero simply walks through it.
#define TUBE_MIN 0x1a0
static void tube_step(void)
{
    int cx = tubec[P.tidx] * 16 + 16, top = (tuber[P.tidx] - TUBE_H + 1) * 16, bot = (tuber[P.tidx] + 1) * 16, span = bot - top, feet;
    P.b.x = (s32)(cx - P.b.w / 2) << FXS; P.b.vx = P.b.vy = 0; P.anim++; P.anim++; P.anim++;
    if (P.tidir < 0) P.tprog += 0x1000; else P.tprog -= 0x1400;
    if (P.tprog < 0) P.tprog = 0; if (P.tprog > 65536) P.tprog = 65536;
    feet = bot - ((span * P.tprog) >> 16);
    P.b.y = (s32)(feet - P.b.h) << FXS;
    if (P.tidir < 0 && P.tprog >= 65536)   // out of the top mouth, fired upward
    {
        P.intube = 0; P.b.y = (s32)(top - P.b.h) << FXS; P.b.vy = -0x5c0; P.b.vx = P.dir * (P.tspd >> 1);
        P.ground = 0; P.roll = 0; P.jspin = 1; P.coy = 0; burst(cx, top, 4, CRGB(24, 28, 31)); sfx_spring();
    }
    else if (P.tidir > 0 && P.tprog <= 0)   // out of the bottom mouth, kicked forward along the floor
    {
        P.intube = 0; P.b.y = (s32)(bot - P.b.h) << FXS; P.b.vx = P.dir * 0x400; P.b.vy = 0;
        P.ground = 1; P.roll = 1; burst(cx, bot, 4, CRGB(24, 28, 31)); sfx_dash();
    }
}
static int pmaxrun, pgrav;
static void lift_update(void)
{
    for (int i = 0; i < nlf; i++)
    {
        Lf *l = &lf[i]; if (l->gone) continue;
        if (!l->type) { int ph = (frm + (l->x0 >> 4) * 13) % 240, pos = ph < 120 ? ph : 240 - ph, nx = l->x0 + pos / 2; l->dx = nx - l->x; l->x = nx; }
        else { if (!l->vy && l->on && ++l->timer >= 24) l->vy = 1; if (l->vy) { l->fy += l->vy; if (l->vy < 0x600) l->vy += 0x28; if ((l->fy >> 8) > LH * 16 + 40) l->gone = 1; } }
        l->on = 0;
    }
}
// A key opens the whole gate, not only the door cells the hero touched. The old code cleared one column and left the
// wall above it standing, so on a level where the door sat under the boss arch the way through closed again the moment
// the door went. Now the door run, doors beside it and the hard blocks stacked above them all go together.
static void clear_gate(int tx, int ty)
{
    int a = ty, b = ty, l = tx, r = tx;
    while (a > 0 && pt[a - 1][tx] == T_DOOR) a--;
    while (b < LH - 1 && pt[b + 1][tx] == T_DOOR) b++;
    for (int n = 0; n < 3; n++)   // a gate can be more than one column wide: take the doors beside it too
    {
        if (l > 0 && (pt[a][l - 1] == T_DOOR || pt[b][l - 1] == T_DOOR)) l--; else break;
    }
    for (int n = 0; n < 3; n++)
    {
        if (r < plen - 1 && (pt[a][r + 1] == T_DOOR || pt[b][r + 1] == T_DOOR)) r++; else break;
    }
    for (int c = l; c <= r; c++) for (int y = a; y <= b; y++) if (pt[y][c] == T_DOOR)
    {
        pt[y][c] = T_AIR; po[y][c] = 0; burst(c * 16 + 8, y * 16 + 8, 5, CRGB(24, 20, 4));
    }
    for (int y = a - 1, k = 0; y >= 0 && k < 6; y--, k++)   // the wall the door is set into
    {
        int t = pt[y][tx];
        if (t != T_HARD && t != T_BRICK && t != T_USED) break;
        pt[y][tx] = T_AIR; po[y][tx] = 0; burst(tx * 16 + 8, y * 16 + 8, 4, CRGB(24, 20, 4));
    }
}
static void open_doors(void)
{
    int x0 = (P.b.x >> FXS) - 1, x1 = (P.b.x >> FXS) + P.b.w, y0 = P.b.y >> FXS, y1 = y0 + P.b.h - 1;
    for (int tx = x0 >> 4; tx <= x1 >> 4; tx++) for (int ty = y0 >> 4; ty <= y1 >> 4; ty++) if (tile_at(tx, ty) == T_DOOR)
    {
        clear_gate(tx, ty);
        P.keys--; sfx_power(); say_p("DOOR OPEN", 50); p_doors = 1; return;
    }
}
static void do_warp(int cx, int cy)
{
    if (p2ok)   // a pipe with the O_ALT mark leads to the sub area; any pipe inside the sub area leads back out
    {
        if (in_sub) { pg_area(0); return; }
        if (po[cy][cx] & O_ALT) { p2_btx = cx; p2_bty = cy; pg_area(1); return; }
    }
    int i = -1; for (int k = 0; k < nwarp; k++) if (wx[k] == cx && wy[k] == cy) i = k;
    if (i < 0) return; int j = i ^ 1; if (j >= nwarp) { say_p("NO EXIT PIPE", 50); return; }
    burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + 8, 6, CRGB(24, 28, 31));
    P.b.x = (s32)(wx[j] * 16 + 2) << FXS; P.b.y = (s32)(wy[j] * 16 - P.b.h) << FXS; P.b.vx = P.b.vy = 0; P.roll = 0; P.inv = 20;
    if (!pscroll) { int mx = plen * 16 - 256; camx = wx[j] * 16 - 120; if (camx < 0) camx = 0; if (camx > mx) camx = mx; camfx = camx << 8; }
    burst(wx[j] * 16 + 8, wy[j] * 16, 6, CRGB(24, 28, 31)); sfx_power(); say_p("WARP", 40);
}
static void p_update(int kh, int kd)
{
    Mv m; int run = (kh & (KEY_B | KEY_Y)) != 0, fast = phero == 1;
    // Speed and grip tuned to the owner's ask ("move like Sonic"): a slower build-up, much higher top speed while a run
    // button is held, and low ground friction so momentum carries between presses instead of stopping dead.
    int g = ptheme == TH_SKY ? 0x1a : ptheme == TH_WATER ? 0x1c : ptheme == TH_HAUNT ? 0x2c : 0x34, tf = ptheme == TH_WATER ? 0x2c0 : 0x600, accel = run ? 0x22 : 0x18, fric = ptheme == TH_CAVERN ? 0x03 : 0x0c, maxs = run ? 0x400 : 0x180;
    if (fast) { maxs = maxs * 6 / 5; accel += 4; }
    P.frames++; if (P.inv > 0) P.inv--; if (P.star > 0) P.star--; if (P.shootcd > 0) P.shootcd--; if (P.combot > 0 && --P.combot == 0) P.combo = 0;
    if (phero == 1 && P.spark && (kd & KEY_R) && !P.dead && !P.win) do_spark();   // R: the spark, once a level
    if (P.dead)
    {
        P.deadt++; P.b.vy += 0x30; if (P.b.vy > 0x600) P.b.vy = 0x600; P.b.y += P.b.vy; if (P.deadt > 100) { spawn_level(); }
        return;
    }
    if (P.win) { P.wint++; P.b.vx = 0x100; P.b.x += P.b.vx / 2; if (P.wint > 140) play_clear = 1; return; }
    if (P.inloop) { loop_step(); return; }
    if (P.intube) { tube_step(); return; }
    // spin dash: hold DOWN and tap A to charge (each tap adds, up to 60); release DOWN to launch.
    // DOWN alone while running still drops into a roll, but an A tap cancels that roll and starts the charge,
    // so the move works at any speed - before this, the charge only started below 0x50 and A while rolling jumped.
    int down = (kh & KEY_DOWN) != 0, wasg = P.ground;
    if (P.ground && !P.inloop && !P.intube)
    {
        if (down && !P.crouch && (kd & KEY_A)) { P.crouch = 1; P.roll = 0; }   // a tap starts the charge, even mid-roll or at speed
        else if (down && !P.crouch && abs(P.b.vx) < 0x50) P.crouch = 1;          // standing still + DOWN still crouches
        if (P.crouch && down) { if (kd & KEY_A) { P.sdc = P.sdc + 10 > 60 ? 60 : P.sdc + 10; sfx_rev(P.sdc); } kd &= ~KEY_A; }
        else if (P.crouch) { P.crouch = 0; if (P.sdc > 0) { int v = 0x3c0 + P.sdc * 0x10; if (v > 0x600) v = 0x600; P.b.vx = P.dir * v; P.roll = 1; sfx_dash(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h, 5, CRGB(28, 26, 20)); } P.sdc = 0; }   // even one tap goes past the normal run top speed (0x400)
        else if (down && !P.roll && abs(P.b.vx) >= 0x50) { P.roll = 1; sfx_roll(); }
    }
    else if (!P.ground) { P.crouch = 0; P.sdc = 0; }
    int rolling = P.roll && P.ground;
    if (P.crouch) { if (P.b.vx > fric) P.b.vx -= fric; else if (P.b.vx < -fric) P.b.vx += fric; else P.b.vx = 0; if (kh & KEY_LEFT) P.dir = -1; else if (kh & KEY_RIGHT) P.dir = 1; }
    else if (rolling) { int fr = ptheme == TH_CAVERN ? 0x02 : 0x04; if (kh & KEY_LEFT) P.b.vx -= P.b.vx > 0 ? 0x10 : 0x06; else if (kh & KEY_RIGHT) P.b.vx += P.b.vx < 0 ? 0x10 : 0x06; if (P.b.vx > fr) P.b.vx -= fr; else if (P.b.vx < -fr) P.b.vx += fr; if (P.b.vx) P.dir = P.b.vx > 0 ? 1 : -1; maxs = 0x600; }
    else if (kh & KEY_LEFT) { P.b.vx -= accel; P.dir = -1; } else if (kh & KEY_RIGHT) { P.b.vx += accel; P.dir = 1; }
    else { if (P.b.vx > fric) P.b.vx -= fric; else if (P.b.vx < -fric) P.b.vx += fric; else P.b.vx = 0; }
    if (!rolling) { if (P.b.vx > maxs) P.b.vx = P.b.vx - 8 < maxs ? maxs : P.b.vx - 8; if (P.b.vx < -maxs) P.b.vx = P.b.vx + 8 > -maxs ? -maxs : P.b.vx + 8; }   // momentum above top speed bleeds off, it is not clamped
    else { if (P.b.vx > 0x600) P.b.vx = 0x600; if (P.b.vx < -0x600) P.b.vx = -0x600; }
    // jump: coyote time + buffer, variable height, hero B double jump
    if (P.ground) { P.coy = 6; P.dj = fast; } else if (P.coy > 0) P.coy--;
    if (kd & KEY_A) P.jbuf = 6; else if (P.jbuf > 0) P.jbuf--;
    if (P.jbuf > 0 && P.coy > 0) { P.b.vy = ptheme == TH_SKY ? -0x4c0 : -0x520; if (fast) P.b.vy -= 0x20; P.coy = 0; P.jbuf = 0; P.ground = 0; P.jspin = 1; P.roll = 0; P.drop = 0; sfx_jump(); }
    else if (P.jbuf > 0 && ptheme == TH_WATER && !P.ground) { P.b.vy = -0x3a0; P.jbuf = 0; P.drop = 0; sfx_jump(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h, 3, CRGB(20, 28, 31)); }
    else if (P.jbuf > 0 && P.dj && !P.ground) { P.b.vy = -0x480; P.dj = 0; P.jbuf = 0; P.drop = 0; sfx_jump(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h, 4, CRGB(24, 28, 31)); }
    if (!P.ground && (kd & KEY_DOWN) && !P.drop && !P.dead && !P.win) { P.drop = 1; P.dive = 0; P.jspin = 1; P.roll = 1; if (P.b.vy < 0x600) P.b.vy = 0x600; sfx_roll(); }   // air DOWN: drop dash, launches when he lands
    P.b.vy += g; if (P.b.vy < 0 && !(kh & KEY_A)) P.b.vy += g; if (P.b.vy > tf) P.b.vy = tf;
    // feather: hold A in the air to glide down slowly, press DOWN to dive. A dive smashes the bricks it lands on.
    P.glide = 0;
    if (P.pw == 3 && !P.ground)
    {
        if (down) { P.dive = 1; P.b.vy += 0x98; }
        else if (!P.dive && (kh & KEY_A) && P.b.vy > 0) { P.b.vy = 0x70; P.glide = 1; }
        if (P.b.vy > 0x900) P.b.vy = 0x900;
    }
    else P.dive = 0;
    // bolts
    if (P.pw == 2 && (kd & (KEY_B | KEY_Y)) && P.shootcd == 0)
    {
        int n = 0; for (int i = 0; i < MAXE; i++) if (en[i].type == E_BOLT) n++;
        if (n < 2) { En *e = spawn(E_BOLT, (P.b.x >> FXS) + (P.dir > 0 ? 12 : -4), (P.b.y >> FXS) + 8, 6, 6); if (e) { e->b.vx = P.dir * 0x380; e->b.vy = 0x100; e->timer = 90; P.shootcd = 12; sfx_shoot(); } }
    }
    if (P.keys > 0) open_doors();
    int ob = (P.b.y >> FXS) + P.b.h; if (P.onlift) P.b.x += (s32)lf[P.onlift - 1].dx << FXS; P.onlift = 0;
    hid_up = 1; move_body(&P.b, &m, 1); hid_up = 0;
    P.ground = m.ground; P.slope = 0; { int st = slope_snap(wasg); if (st) { P.slope = st; P.ground = 1; m.ground = 1; if (P.roll || abs(P.b.vx) > 0x30) P.b.vx += st == T_SLOPER ? -(P.roll ? 0x14 : 0x0c) : (P.roll ? 0x14 : 0x0c); } }
    if (P.drop && P.ground) { P.drop = 0; P.b.vx = P.dir * 0x480; P.roll = 1; P.crouch = 0; P.sdc = 0; sfx_dash(); burst((P.b.x >> FXS) + 6, (P.b.y >> FXS) + P.b.h, 6, CRGB(24, 28, 31)); }   // drop dash launch
    if (P.pw == 3 && P.dive) dive_break(&m);
    if (P.ground) P.jspin = 0; if (P.roll && P.ground && abs(P.b.vx) < 0x30 && !P.slope) P.roll = 0;
    if (P.b.vy >= 0) for (int i = 0; i < nlf; i++)
    {
        Lf *l = &lf[i]; if (l->gone) continue; int lt = (l->fy >> 8) + 2, px0 = P.b.x >> FXS, px1 = px0 + P.b.w - 1, nbm = (P.b.y >> FXS) + P.b.h;
        if (px1 >= l->x && px0 <= l->x + 47 && ob <= lt + 3 && nbm >= lt - 6 && nbm <= lt + 8) { P.b.y = (s32)(lt - P.b.h) << FXS; P.b.vy = 0; P.ground = 1; m.ground = 1; P.onlift = i + 1; l->on = 1; break; }
    }
    P.skid = P.ground && ((P.b.vx > 0x80 && (kh & KEY_LEFT)) || (P.b.vx < -0x80 && (kh & KEY_RIGHT)));
    if (P.skid) { if (P.b.vx > 0x40) P.b.vx -= 0x38; else if (P.b.vx < -0x40) P.b.vx += 0x38; else P.b.vx = 0; }   // turning round at speed scrubs off fast, like a skid
    if (m.ceil) p_bump(m.cx, m.cy);
    if (P.ground && (kd & KEY_DOWN) && !P.inloop && !P.dead && !P.win && m.cy >= 0 && tile_at(m.cx, m.cy) == T_WARP) do_warp(m.cx, m.cy);
    if (m.ground && m.cy >= 0 && tile_at(m.cx, m.cy) == T_SPRING) { P.b.vy = (po[m.cy][m.cx] & O_ALT) ? -0xa80 : -0x780; P.ground = 0; P.coy = 0; sfx_spring(); }   // O_ALT: high spring
    if (m.ground && m.cy >= 0) { int gt = tile_at(m.cx, m.cy);
        if (gt == T_BOOSTR || gt == T_BOOSTL) { int sg = gt == T_BOOSTR ? 1 : -1; if (P.b.vx * sg < 0x4c0) { P.b.vx = sg * 0x500; P.dir = sg; P.roll = 1; sfx_dash(); } }
        else if (gt == T_NOTE) { P.b.vy = -0x700; P.ground = 0; P.coy = 0; sfx_spring(); }
        else if (gt == T_CONVL || gt == T_CONVR) { int sp_ = (po[m.cy][m.cx] & O_ALT) ? 0xc0 : 0x60; int dx = gt == T_CONVR ? sp_ : -sp_, nx = P.b.x + dx, xe = ((nx >> FXS) + (dx > 0 ? P.b.w - 1 : 0)) >> 4, y0 = (P.b.y >> FXS) >> 4, y1 = ((P.b.y >> FXS) + P.b.h - 1) >> 4; if (!solid_g(tile_at(xe, y0)) && !solid_g(tile_at(xe, y1))) P.b.x = nx; } }
    if (P.ground && !P.inloop) for (int i = 0; i < nloop; i++)
    {
        int cx = loopc[i] * 16 + 40, floorY = (loopr[i] + 5) * 16, pcx = (P.b.x >> FXS) + P.b.w / 2, pb = (P.b.y >> FXS) + P.b.h, sp = abs(P.b.vx);
        if (abs(pb - floorY) > 2 || abs(pcx - cx) > 10 + (sp >> 7) || sp < 0x20) continue;
        if (sp >= LOOP_MIN) { P.inloop = 1; P.lidx = i; P.lang = 0; P.lspd = sp; P.ldir = P.b.vx > 0 ? 1 : -1; P.roll = 1; sfx_dash(); break; }
        else if ((P.b.vx > 0 && pcx < cx) || (P.b.vx < 0 && pcx > cx)) { P.b.vx = P.b.vx > 0 ? -0x120 : 0x120; P.roll = 0; if (pmsg_t < 20) say_p("NEED MORE SPEED", 50); sfx_bump(); break; }
    }
    // tunnels: run in at the bottom mouth with speed (ride up), or drop into the top mouth (ride down)
    for (int i = 0; i < ntube; i++)
    {
        int cx = tubec[i] * 16 + 16, top = (tuber[i] - TUBE_H + 1) * 16, bot = (tuber[i] + 1) * 16;
        int pcx = (P.b.x >> FXS) + P.b.w / 2, pb = (P.b.y >> FXS) + P.b.h, sp = abs(P.b.vx);
        if (abs(pcx - cx) > 13) continue;
        if (P.ground && abs(pb - bot) <= 2 && sp >= TUBE_MIN) { P.intube = 1; P.tidx = i; P.tidir = -1; P.tprog = 0; P.tspd = sp; P.roll = 1; P.dir = P.b.vx > 0 ? 1 : -1; sfx_dash(); break; }
        if (!P.ground && P.b.vy > 0 && pb >= top && pb <= top + 18) { P.intube = 1; P.tidx = i; P.tidir = 1; P.tprog = 65536; P.tspd = 0; P.roll = 1; sfx_roll(); break; }
    }
    // tile contacts: coins, spikes, goal, lava, pit, and the placed sound effects (trigger once per touch)
    { int x0 = P.b.x >> FXS, y0 = P.b.y >> FXS, x1 = x0 + P.b.w - 1, y1 = y0 + P.b.h - 1, fxc = -1, fxr = -1;
      for (int ty = y0 >> 4; ty <= (y1 >> 4); ty++) for (int tx = x0 >> 4; tx <= (x1 >> 4); tx++)
      {
          int t = tile_at(tx, ty);
          if (t == T_KEY) { pt[ty][tx] = T_AIR; P.keys++; sfx_power(); say_p("GOT KEY", 50); }
          else if (t == T_COIN) { pt[ty][tx] = T_AIR; P.coins++; add_score(100); sfx_coin(); }
          else if (t == T_FEATHER) { pt[ty][tx] = T_AIR; if (P.b.h == 14) p_size(1); P.pw = 3; P.dive = 0; P.inv = 30; sfx_power(); say_p("FEATHER! HOLD A TO GLIDE", 100); }
          else if (t == T_SHIELD) { pt[ty][tx] = T_AIR; P.shield = 1; P.inv = 30; sfx_power(); say_p("SHIELD! BLOCKS ONE HIT", 110); burst(tx * 16 + 8, ty * 16 + 8, 8, CRGB(12, 28, 31)); }
          else if (t == T_SPIKE && y1 > ty * 16 + 7) p_hurt();
          else if (t == T_CHECK) { if (!(cp_set && cp_tx == tx && cp_ty == ty)) { cp_set = 1; cp_tx = tx; cp_ty = ty; cp_x = tx * 16 + 2; cp_y = ty * 16 + 16 - 14; say_p("CHECKPOINT", 60); sfx_power(); } }
          else if (((tile_at(tx, ty + 1) == T_BURNER) || (tile_at(tx, ty + 2) == T_BURNER && tile_at(tx, ty + 1) != T_BURNER)) && ((frm + tx * 17) % 150) < 80) p_hurt();
          if (t == T_GOAL) { if (bosses > 0) { if (pmsg_t < 20) say_p("DEFEAT THE BOSS!", 70); } else if (!cond_met()) { if (pmsg_t < 20) say_p(cond_text(), 70); } else { P.win = 1; P.wint = 0; P.score += 1000 + (ptimer && ptime_left > 0 ? (ptime_left / 60) * 10 : 0) + (p_hits == 0 ? 500 : 0); sfx_goal(); say_p("LEVEL CLEAR!", 200); } }
          if (ty >= 0 && ty < LH && tx >= 0 && tx < plen && po[ty][tx] >= O_FX && fxc < 0) { fxc = tx; fxr = ty; }
      }
      if (fxc < 0) fx_lc = fx_lr = -1;
      else if (fxc != fx_lc || fxr != fx_lr) { int id = po[fxr][fxc] - O_FX; if (id >= FX_N) id = 0; fx_lc = fxc; fx_lr = fxr; fx_trig++; fx_play(id); say_p(FX_NAME[id], 45); burst(fxc * 16 + 8, fxr * 16 + 8, 6, CRGB(31, 31, 20)); }
      if (y0 > LH * 16 + 20) { p_kill_now(); }
      if (ptheme == TH_FORT && y1 > (LH - 1) * 16 + 10 && tile_at((x0 + x1) / 2 >> 4, LH - 1) == T_AIR) { P.pw = 0; P.inv = 0; P.star = 0; p_kill_now(); } }
    for (int i = 0; i < nfb && !P.dead; i++) for (int k = 1; k <= 5; k++) { int a = frm * 3 * 0x80 / 8 + 0, r = k * 6; int ox = fbx[i] * 16 + 8 + ((cosLerp(frm * 280) * r) >> 12) - 3, oy = fby[i] * 16 + 8 + ((sinLerp(frm * 280) * r) >> 12) - 3; (void)a; int x0 = P.b.x >> FXS, y0 = P.b.y >> FXS; if (ox < x0 + P.b.w && x0 < ox + 6 && oy < y0 + P.b.h && y0 < oy + 6) p_hurt(); }
    if (pscroll && !P.dead && !P.win) { int px_ = P.b.x >> FXS; if (px_ < camx) { P.b.x = (s32)camx << FXS; px_ = camx; int y0 = (P.b.y >> FXS) >> 4, y1 = ((P.b.y >> FXS) + P.b.h - 1) >> 4; if (solid_g(tile_at((px_ + P.b.w - 1) >> 4, y0)) || solid_g(tile_at((px_ + P.b.w - 1) >> 4, y1))) p_kill_now(); } if (px_ + P.b.w > camx + 256) P.b.x = (s32)(camx + 256 - P.b.w) << FXS; }
    if (P.ground && P.b.vx) P.anim += abs(P.b.vx) >> 6; else if (!P.ground) P.anim = 0;
}

static void en_update(En *e, int idx)
{
    Mv m; Body *b = &e->b; int pxc = (P.b.x >> FXS) + 6, exc = (b->x >> FXS) + b->w / 2, toward = pxc > exc ? 1 : -1;
    (void)idx;
    if (e->dying) { if (--e->dying == 0) e->type = E_NONE; return; }
    if (abs(exc - ((camx) + 128)) > 330 && e->type != E_BOLT && e->type != E_PODO) return;   // dormant when far from the screen
    if (e->inv > 0) e->inv--; e->timer++;
    switch (e->type)
    {
    case E_WALK: case E_SPIKER: case E_SHELL:
        if (e->type == E_SHELL && e->state == 1) { b->vx = 0; if (e->timer > 400) { e->state = 0; e->b.h = 16; e->b.y -= 4 << FXS; } }
        if (e->dir == 0) e->dir = 2; { int d = e->dir == 2 ? -1 : 1; int sp = e->type == E_SPIKER ? 0x70 : 0x80; if (e->type == E_SHELL && e->state == 2) sp = 0x380; if (!(e->type == E_SHELL && e->state == 1) && !(e->sub & 2)) b->vx = d * sp; }   // sub 2: thrown by a boss, keep the throw speed until it lands
        b->vy += 0x30; if (b->vy > 0x600) b->vy = 0x600; move_body(b, &m, 0);
        if ((e->sub & 2) && m.ground) e->sub &= ~2;
        if ((e->sub & 1) && m.ground && (e->timer & 63) == 0) b->vy = -0x500;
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
    case E_BGAT:
    {   // Dr. Gatorman: the metal-cup copter hovers above the floor he was placed on, drifts at the hero, dips low now and
        // then so a jump can reach him, and lobs small enemies out of the cup. The shell takes the hit while he is flashing.
        int curx = b->x >> FXS, homex = e->hx >> FXS, hover = ((e->hy >> FXS) - 46) + (((e->timer % 300) > 210) ? 30 : 0);
        e->dir = toward > 0 ? 1 : 2;
        b->vx = toward * 0x50; if (curx < homex - 56) b->vx = 0x60; if (curx > homex + 56) b->vx = -0x60;
        b->x += b->vx; b->vy = 0;
        { int ny = hover + ((sinLerp(e->timer * 190) * 9) >> 12); if (ny < 8) ny = 8; b->y = (s32)ny << FXS; }
        if (e->timer % 130 == 36) sfx_shoot();
        if (e->timer % 130 == 40)   // a small enemy thrown out of the cup
        {
            En *p = spawn(E_WALK, curx + 10 + toward * 8, (b->y >> FXS) + 8, 14, 14);
            if (p) { p->b.vx = toward * 0x1d0; p->b.vy = -0x140; p->dir = toward > 0 ? 2 : 1; p->sub |= 2; }
        }
        break;
    }
    case E_BOLT:
        b->vy += 0x28; move_body(b, &m, 0); if (m.ground) b->vy = -0x2c0; if (m.hitx || e->timer <= 0) { burst(b->x >> FXS, b->y >> FXS, 3, CRGB(12, 28, 31)); e->type = E_NONE; return; } e->timer--;
        if (e->b.vx == 0) e->type = E_NONE;
        for (int i = 0; i < MAXE; i++) { En *o = &en[i]; if (o->type >= E_WALK && o->type <= E_BGAT && boxhit(b, &o->b)) { if (o->type >= E_BHOP) boss_hit(o, 1); else en_die(o, 200); e->type = E_NONE; sfx_stomp(); return; } }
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
    if (e->type >= E_WALK && e->type <= E_BGAT && !e->dying && !P.dead && !P.win && boxhit(b, &P.b))
    {
        int pbot = (P.b.y >> FXS) + P.b.h, etop = b->y >> FXS, stomp = P.b.vy > 0 && pbot - etop < 12;
        int boss = e->type >= E_BHOP;
        if (P.star > 0 || P.roll || P.jspin || P.inloop) { if (boss) { boss_hit(e, 1); if (!P.inloop) P.b.vx = -toward * 0x200; } else { en_die(e, 100); if (!P.ground && !P.inloop && P.star <= 0) P.b.vy = -0x300; } return; }
        if (e->type == E_SHELL && e->state == 1) { e->state = 2; e->timer = 0; e->dir = toward > 0 ? 2 : 1; e->inv = 12; sfx_stomp(); return; }
        if (e->type == E_SHELL && e->state == 2 && e->inv > 0) return;
        if (e->type == E_SPIKER) { p_hurt(); return; }
        if (stomp)
        {
            P.b.vy = (P.dj ? -0x400 : -0x400); sfx_stomp();
            if (boss) { if (e->type == E_BCHG && e->state == 2) boss_hit(e, 2); else boss_hit(e, 1); if (e->type == E_BCHG && e->state != 2) { e->state = 0; e->timer = 0; } }
            else if (e->type == E_SHELL) { if (e->state == 0) { e->state = 1; e->timer = 0; e->b.h = 12; e->b.y += 4 << FXS; } else if (e->state == 2) { e->state = 1; e->timer = 0; } }
            else if (e->type == E_WALK && (e->sub & 1)) { e->sub &= ~1; }
            else if (e->type == E_WALK) { e->dying = 14; b->vx = 0; }
            else en_die(e, 100);
        }
        else if (e->inv <= 0 || !boss) p_hurt();
    }
}

static void world_update(int kh, int kd)
{
    frm++; if (pmsg_t > 0) pmsg_t--; if (spark_flash > 0) spark_flash--;
    lift_update(); p_update(kh, kd);
    for (int i = 0; i < MAXE; i++) if (en[i].type) en_update(&en[i], i);
    for (int i = 0; i < MAXP; i++) if (pa[i].life > 0) { pa[i].x += pa[i].vx >> 6; pa[i].y += pa[i].vy >> 6; pa[i].vy += 20; pa[i].life--; }
    // fortress: lava fireballs from the pits
    if (ptheme == TH_FORT && frm % 80 == 0) { int tx = ((camx >> 4) + rnd() % 16); if (tile_at(tx, LH - 1) == T_AIR) { En *e = spawn(E_PODO, tx * 16 + 4, LH * 16, 8, 8); if (e) e->b.vy = -(0x6a0 + (rnd() & 0x60)); } }
    // camera: follows the hero, or auto-scrolls (course setting)
    { int mx = plen * 16 - 256; if (pscroll) { static const int SP[4] = { 0, 0x80, 0xB0, 0x100 }; if (!P.dead && !P.win) camfx += SP[pscroll]; camx = camfx >> 8; if (camx > mx) camx = mx; if (camx < 0) camx = 0; }
      else { int want = (P.b.x >> FXS) - 120; if (want < 0) want = 0; if (want > mx) want = mx; camx += (want - camx) / 4; if (abs(want - camx) < 2) camx = want; } }
    if (ptimer && ptime_left > 0 && !P.dead && !P.win) { if (--ptime_left == 0) { say_p("TIME UP!", 90); p_kill_now(); ptime_left = -1; } }
    if (!P.dead && !P.win && (frm & 7) == 0 && trail_n < 300) { trail_x[trail_n] = (P.b.x >> FXS) + 6; trail_y[trail_n++] = (P.b.y >> FXS) + P.b.h / 2; }
}
