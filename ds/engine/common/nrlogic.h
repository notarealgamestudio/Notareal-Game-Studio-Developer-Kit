/* nrlogic.h - the C interpreter for the studio's visual logic (the LOGC section of NRGDATA1; format and meaning in kit/nrlogic.js, ADR 0003).
   No allocation, no libc beyond nothing: it reads the section bytes in place, keeps 32 numbers, 32 switches, 32 items, up to 16 waiting "delay" lists.
   It must behave exactly like the reference interpreter NRLogic.run in the studio; tests/logic_c_diff.js feeds both the same random scripts and events.

     lg_init(bytes, effect_fn)        point at the LOGC payload (first byte = version 1); returns 1 when it is usable
     lg_fire(trigger, a, b, c, d)     an event happened; trigger codes below; see the table for what a..d mean
     lg_tick()                        call once per logic tick (the studio uses the frame counter, 60 per second)
   The effect callback gets the action code (same numbers as the action table) and up to three arguments:
     1 show(object) 2 hide(object) 3 move(object,x,y) 4 sound(sfx) 6 item(item) 7 dialogue(id) 8 level(n) 9 spawn(kind,x,y) 10 score(amount) 11 checkpoint
   Numbers, switches and items change inside the interpreter; read them with lg_var / lg_switch / lg_item. */
#ifndef NRLOGIC_H
#define NRLOGIC_H
typedef signed char lg_s8; typedef unsigned char lg_u8; typedef short lg_s16; typedef int lg_s32; typedef unsigned lg_u32;
enum { LG_LEVEL_START = 1, LG_ENTER_AREA = 2, LG_TOUCH = 3, LG_BUTTON = 4, LG_TIMER = 5, LG_DEFEATED = 6, LG_DIALOGUE = 7 };
typedef void (*lg_fx_fn)(int kind, int a, int b, int c);
#define LG_MAXRULES 64
#define LG_MAXPEND 16
typedef struct { lg_s32 at; const lg_u8 *p; int left; } lg_pend;
static const lg_u8 *lg_data; static lg_fx_fn lg_fx; static int lg_nrules, lg_tickn, lg_score, lg_npend;
static lg_s32 lg_vars[32]; static lg_u8 lg_sw[32]; static lg_u32 lg_items; static lg_u8 lg_fired[LG_MAXRULES]; static lg_pend lg_pe[LG_MAXPEND]; static const lg_u8 *lg_rule[LG_MAXRULES];

static int lg_i16(const lg_u8 *p) { return (lg_s16)(p[0] | p[1] << 8); }
/* walk the section once to find where each rule starts; returns 0 when it is truncated or the wrong version */
static int lg_init(const lg_u8 *d, lg_fx_fn fx)
{
    int i, k; lg_data = d; lg_fx = fx; lg_nrules = 0; lg_tickn = 0; lg_score = 0; lg_npend = 0; lg_items = 0;
    for (i = 0; i < 32; i++) { lg_vars[i] = 0; lg_sw[i] = 0; } for (i = 0; i < LG_MAXRULES; i++) lg_fired[i] = 0;
    if (!d || d[0] != 1 || d[1] > LG_MAXRULES) return 0;
    { const lg_u8 *p = d + 2; int n = d[1];
      for (i = 0; i < n; i++) { lg_rule[i] = p; p += 9; k = *p++; p += k * 5; k = *p++; p += k * 7; k = *p++; p += k * 7; }
      lg_nrules = n; }
    return 1;
}
static void lg_exec(const lg_u8 *p, int n)
{
    int i;
    for (i = 0; i < n; i++, p += 7)
    {   int code = p[0], x = lg_i16(p + 1), y = lg_i16(p + 3), z = lg_i16(p + 5);
        switch (code)
        {   case 1: case 2: lg_fx(code, x, 0, 0); break;
            case 3: lg_fx(3, x, y, z); break;
            case 4: lg_fx(4, x, 0, 0); break;
            case 5: if ((lg_u32)x < 32) lg_vars[x] = y == 1 ? lg_vars[x] + z : z; break;
            case 6: if ((lg_u32)x < 32) lg_items |= 1u << x; lg_fx(6, x, 0, 0); break;
            case 7: lg_fx(7, x, 0, 0); break;
            case 8: lg_fx(8, x, 0, 0); return;
            case 9: lg_fx(9, x, y, z); break;
            case 10: lg_score += x; lg_fx(10, x, 0, 0); break;
            case 11: lg_fx(11, 0, 0, 0); break;
            case 12: if ((lg_u32)x < 32) lg_sw[x] = y != 0; break;
            case 13: if (lg_npend < LG_MAXPEND) { lg_pe[lg_npend].at = lg_tickn + x; lg_pe[lg_npend].p = p + 7; lg_pe[lg_npend].left = n - i - 1; lg_npend++; } return;
        }
    }
}
static int lg_holds(const lg_u8 *c)
{
    int a = c[1], op = c[2], x = lg_i16(c + 3);
    if (c[0] == 1) { lg_s32 v = (lg_u32)a < 32 ? lg_vars[a] : 0; switch (op) { case 0: return v == x; case 1: return v != x; case 2: return v < x; case 3: return v <= x; case 4: return v > x; default: return v >= x; } }
    if (c[0] == 2) return (lg_u32)a < 32 && (lg_items >> a & 1);
    return (lg_u32)a < 32 && lg_sw[a];
}
/* run rule r: its conditions decide between the two action lists */
static void lg_run_rule(int r)
{
    const lg_u8 *p = lg_rule[r] + 9; int nc = *p++, i, ok = 1; const lg_u8 *conds = p; p += nc * 5;
    for (i = 0; i < nc; i++) if (!lg_holds(conds + i * 5)) { ok = 0; break; }
    { int na = *p++; const lg_u8 *acts = p; p += na * 7; { int ne = *p++; if (ok) lg_exec(acts, na); else lg_exec(p, ne); } }
}
static void lg_fire(int type, int a, int b, int c, int d)
{
    int r; (void)c; (void)d;
    for (r = 0; r < lg_nrules; r++)
    {   const lg_u8 *t = lg_rule[r]; int m, t0, t1, t2, t3;
        if (t[0] != type) continue; t0 = lg_i16(t + 1); t1 = lg_i16(t + 3); t2 = lg_i16(t + 5); t3 = lg_i16(t + 7);
        switch (type)
        {   case LG_ENTER_AREA: m = a >= t0 && b >= t1 && a < t0 + t2 && b < t1 + t3; break;
            case LG_TOUCH: case LG_DEFEATED: m = a == t0; break;
            case LG_BUTTON: m = a == t0; break;
            case LG_DIALOGUE: m = a == t0 && b == t1; break;
            case LG_TIMER: m = 0; break;
            default: m = 1; break; }
        if (m) lg_run_rule(r);
    }
}
static void lg_tick(void)
{
    int r, i; lg_tickn++;
    for (r = 0; r < lg_nrules; r++) { const lg_u8 *t = lg_rule[r]; if (t[0] == LG_TIMER && !lg_fired[r] && lg_tickn >= lg_i16(t + 1)) { lg_fired[r] = 1; lg_run_rule(r); } }
    for (i = lg_npend - 1; i >= 0; i--) if (i < lg_npend && lg_tickn >= lg_pe[i].at)
    {   lg_pend q = lg_pe[i]; int k; for (k = i; k < lg_npend - 1; k++) lg_pe[k] = lg_pe[k + 1]; lg_npend--; lg_exec(q.p, q.left); }
}
static int lg_var(int i) { return (lg_u32)i < 32 ? lg_vars[i] : 0; }
static int lg_switch(int i) { return (lg_u32)i < 32 && lg_sw[i]; }
static int lg_item(int i) { return (lg_u32)i < 32 && (lg_items >> i & 1); }
static int lg_get_score(void) { return lg_score; }
#endif
