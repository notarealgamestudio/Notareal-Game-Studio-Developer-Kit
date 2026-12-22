// Friendship Bracelets (DS) - life-sim state, rules and save. A C port of ds/kit/nrlife.js (the JS reference):
// calendar, skills, relationship values and stages, taste matching, jewelry design scoring, shops with
// rotating stock, gathering, venues and business stages, commissions, contests, events, home upgrades,
// story chapters and the eight endings. Money is kept in cents so the numbers stay exact.
#include "fb.h"
#include "fs_data.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <nds/card.h>
extern void fb_dbg_score_test(void);

FbState G;
static u32 rs = 7;
static int maya_idx = -1, nicolette_idx = -1;
static int evt_kind_code(const char *k)
{
    if (!strcmp(k, "workshop")) return 1;
    if (!strcmp(k, "gather")) return 2;
    if (!strcmp(k, "market")) return 3;
    if (!strcmp(k, "contest")) return 4;
    if (!strcmp(k, "festival")) return 5;
    if (!strcmp(k, "charity")) return 6;
    if (!strcmp(k, "exhibition")) return 7;
    return 0;
}
static const char *evt_kind_name(int c)
{
    static const char *const N[] = { "social", "workshop", "gather", "market", "contest", "festival", "charity", "exhibition" };
    return N[c >= 0 && c < 8 ? c : 0];
}

// ---------------------------------------------------------------- helpers
u32 fb_hash(const char *s)
{
    u32 h = 2166136261u;
    for (; *s; s++) { h ^= (u8)*s; h *= 16777619u; }
    return h;
}
u32 fb_rnd(void) { rs = rs * 1664525u + 1013904223u; return rs; }
static float rf(void) { return (float)fb_rnd() / 4294967296.0f; }
int fb_day_rnd(const char *key, u32 day, u32 *state)
{
    if (!*state) { char k[64]; snprintf(k, sizeof k, "%s:%lu", key, (unsigned long)day); *state = fb_hash(k); if (!*state) *state = 1; }
    *state = *state * 1664525u + 1013904223u;
    return (int)(*state >> 16);            // 16-bit value: *state / 65536 as a fraction
}
static float drf(u32 *state) { fb_day_rnd("", 0, state); return (float)(*state) / 4294967296.0f; }
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static int rndi(float v) { return (int)floorf(v + 0.5f); }
static int cmp5(int c) { return ((c + 2) / 5) * 5; }

void fb_msg(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    vsnprintf(G.msg, sizeof G.msg, fmt, ap);
    va_end(ap);
    G.msg_t = 260;
}

int fb_level(int skill)
{
    if (skill < 0 || skill >= FB_SK_N) return 0;
    float v = sqrtf((float)G.xp[skill] / 18.0f);
    int l = (int)v;
    return l > 10 ? 10 : l;
}
void fb_add_xp(int skill, int v)
{
    if (skill < 0 || skill >= FB_SK_N) return;
    int before = fb_level(skill);
    if (v > 0) G.xp[skill] += v; else if (G.xp[skill] > -v) G.xp[skill] += v; else G.xp[skill] = 0;
    if (fb_level(skill) > before) fb_msg("%s SKILL IS NOW LEVEL %d!", FB_SKILLS[skill], fb_level(skill));
}
int fb_weekday(void) { return (G.day - 1) % 7; }
int fb_hour(void) { return G.min / 60; }
int fb_season(void) { return ((G.day - 1) / 28) % 4; }
int fb_dom(void) { return (G.day - 1) % 28 + 1; }
int fb_mins_of_day(void) { return G.min; }
static const char *const TREND_NAMES[9] = { "colorful", "cute", "ocean", "celestial", "vintage", "minimalist", "luxury", "nature", "romantic" };
static int style_id(const char *n) { for (int i = 0; i < FB_STYLE_N; i++) if (!strcmp(FB_STYLES[i], n)) return i; return 0; }
static int bldg_by_id(const char *id) { for (int i = 0; i < FB_BLDG_N; i++) if (!strcmp(FB_BLDGS[i].id, id)) return i; return -1; }
static int comp_by_id(const char *id) { for (int i = 0; i < FB_COMP_N; i++) if (!strcmp(FB_COMPS[i].id, id)) return i; return -1; }
const char *const fb_district_music[8] = { "town", "retail", "arts", "fashion", "boardwalk", "oldtown", "mall", "row" };

// ---------------------------------------------------------------- relationship helpers
static int mood_of(int npc) { return (G.rel[npc].flags >> 4) & 3; }
static float mood_mult(int npc)
{
    int m = mood_of(npc);
    return m == 1 ? 0.6f : m == 2 ? 1.25f : m == 3 ? 0.8f : 1.0f;
}
const char *fb_stage_name(int stage) { return FB_STAGES[stage < 0 ? 0 : stage > 6 ? 6 : stage]; }
int fb_stage_of(int npc) { return G.rel[npc].stage; }
FbRel *fb_rel(int npc) { return &G.rel[npc]; }

static void rel_recompute(int npc)
{
    FbRel *rl = &G.rel[npc];
    float sc = clampf(rl->fam * .3f + rl->like * .32f + rl->trust * .22f + rl->shared * .16f - rl->tension * .3f, 0, 100);
    rl->score = sc;
    int st = 0;
    for (int i = 0; i < 7; i++) if (sc >= FB_STAGE_AT[i]) st = i;
    if (st > rl->stage) {
        rl->stage = st;
        fb_msg("%s IS NOW: %s!", FB_NPCS[npc].n, FB_STAGES[st]);
        if (st >= 2) G.circles |= (u8)(1 << FB_NPCS[npc].circle);
        if (npc == maya_idx && st >= 1) {
            for (int p = 0; p < FB_PATTERN_N; p++)
                if (!(G.learned[p >> 3] & (1 << (p & 7))) && FB_PATTERNS[p].level <= st + 1) {
                    G.learned[p >> 3] |= (u8)(1 << (p & 7));
                    break;
                }
        }
    } else rl->stage = st;
}
void fb_rel_bump(int npc, float fam, float like, float trust, float shared, float tension)
{
    if (npc < 0 || npc >= FB_NPC_N) return;
    FbRel *rl = &G.rel[npc]; float m = mood_mult(npc);
    rl->fam = clampf(rl->fam + fam * (fam > 0 ? m : 1), 0, 100);
    rl->like = clampf(rl->like + like * (like > 0 ? m : 1), 0, 100);
    rl->trust = clampf(rl->trust + trust * (trust > 0 ? m : 1), 0, 100);
    rl->shared = clampf(rl->shared + shared * (shared > 0 ? m : 1), 0, 100);
    rl->tension = clampf(rl->tension + tension, 0, 100);
    rel_recompute(npc);
}

// ---------------------------------------------------------------- calendar
void fb_advance(int mins)
{
    G.min += mins;
    while (G.min >= 1440) { G.day++; G.min = 420; G.energy = 55; fb_new_day(); fb_msg("YOU FELL ASLEEP ON THE WORKBENCH."); }
    fb_clock_min = G.min; fb_day_no = G.day;
}
void fb_spend(int mins, int en) { G.energy = clampf(G.energy - en, 0, 100); fb_advance(mins); }
void fb_eat(void)
{
    if (G.money_c < 400) { fb_msg("NOT ENOUGH MONEY FOR A SNACK."); return; }
    G.money_c -= 400; G.energy = clampi(G.energy + 25, 0, 100); fb_advance(20);
    fb_msg("A SNACK AND A DRINK: ENERGY RESTORED.");
}
void fb_sleep(void)
{
    G.day++; G.min = 420; G.energy = 100; fb_new_day();
    fb_msg("YOU SLEPT WELL. DAY %u.", G.day);
}
static void gen_offer_slot(void);
static void chapter_check(void);

void fb_new_day(void)
{
    int wd = fb_weekday();
    u32 st = 0; char k[16]; snprintf(k, sizeof k, "day:%u", G.day); st = fb_hash(k) || 1;
    for (int i = 0; i < FB_NPC_N; i++) {
        float a = drf(&st); int mood = a < .12f ? 1 : 0;
        if (mood == 0) { float b = drf(&st); mood = b < 0.30f ? 2 : 0; if (mood == 0) { float c = drf(&st); mood = c < 0.15f ? 3 : 0; } }
        FbRel *rl = &G.rel[i];
        rl->flags = (u8)((rl->flags & 0x0F) | (mood << 4));
        if (rl->last && G.day - rl->last > 6) { rl->fam = rl->fam > .7f ? rl->fam - .7f : 0; rl->like = rl->like > .25f ? rl->like - .25f : 0; }
        rl->tension = rl->tension > .8f ? rl->tension - .8f : 0;
        rel_recompute(i);
    }
    if (drf(&st) < .35f + G.rep_c / 20000.0f && G.noffers < FB_MAX_OFFERS && G.chapter >= 3) gen_offer_slot();
    if (G.sales_count > 0) {
        int fr = fb_friends_at(3); float add = fr * .012f; if (add > .25f) add = .25f;
        G.rep_c = (u16)clampf(G.rep_c + add * 100, 0, 10000);
    }
    if (G.chapter >= 6 && !(G.flags & FB_FLAG_NICO) && G.rel[nicolette_idx].stage >= 2 && G.noffers < FB_MAX_OFFERS) {
        int k = -1; for (int i = 0; i < FB_COMMKIND_N; i++) if (!strcmp(FB_COMMKINDS[i].id, "runway")) k = i;
        if (k >= 0) {
            G.flags |= FB_FLAG_NICO;
            FbOffer *o = &G.offers[G.noffers++]; memset(o, 0, sizeof *o);
            o->kind = (u8)k; o->client = (u8)nicolette_idx; o->count = 5; o->type = (u8)fb_type_find("layered"); o->minq = 58; o->pay = 1100;
            o->due = (u16)(G.day + 24); o->style = (u8)style_id("elegant"); o->rep = 6; o->live = 1; o->id = ++G.last_offer_id;
            fb_msg("NICOLETTE VALE WANTS TO COLLABORATE ON HER NEXT COLLECTION!");
        }
    }
    if (wd == 0) { int t = (int)(drf(&st) * 9); if (t > 8) t = 8; G.trend = style_id(TREND_NAMES[t]); }
    const FbVenue *v = fb_venue();
    if (v->rent > 0) G.money_c -= (s32)(v->rent * 100 / 7);
    if (v->stage >= 3 && G.nstaff) {
        int sales = 0, walk = 0; s32 rev = 0;
        fb_simulate_day(6, 0, &sales, &walk, &rev);   // staff sell for you while you sleep
        int sal = 0; for (int i = 0; i < G.nstaff; i++) sal += G.staff[i].salary;
        G.money_c -= sal * 100;
        if (rev > 0) G.boutique_days++;
    }
    if (G.money_c < -12000 && v->stage >= 2) {
        for (int i = 0; i < FB_VENUE_N; i++) if (FB_VENUES[i].stage == v->stage - 1) { G.venue = i; break; }
        G.setup = 0; G.nstaff = 0; if (G.money_c < -2000) G.money_c = -2000;
        fb_msg("YOU COULD NOT COVER THE RENT AND DOWNSIZED TO: %s. EXPANSION IS OPTIONAL - A SMALL SHOP IS FINE.", fb_venue()->n);
    }
    if (G.money_c < -20000) G.money_c = -20000;
    chapter_check();
}

// ---------------------------------------------------------------- design scoring
static int comp_hue(const FbComp *c)
{
    float r = c->r / 255.0f, g = c->g / 255.0f, b = c->b / 255.0f, mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
    if (d < .08f) return -1;
    float h;
    if (mx == r) h = fmodf((g - b) / d, 6.0f); else if (mx == g) h = (b - r) / d + 2; else h = (r - g) / d + 4;
    h *= 60; if (h < 0) h += 360;
    return (int)h;       // JS keeps a fraction, the bucket tests below only use whole-degree steps of 8 / 40 / 45
}
static float comp_light(const FbComp *c) { return (c->r * .3f + c->g * .59f + c->b * .11f) / 255.0f; }

static int design_filled(const FbDesign *d, int *ids, int max)
{
    int n = 0;
    for (int i = 0; i < d->len && i < max; i++) {
        u8 s = d->slots[i];
        if (s != 255) ids[n++] = s;
    }
    return n;
}

void fb_detect(const FbDesign *d, char *pat, int patsz, char *word, int wsz)
{
    int f[FB_MAX_SLOTS], nf = design_filled(d, f, FB_MAX_SLOTS);
    if (word && wsz) word[0] = 0;
    if (nf < 3) { snprintf(pat, patsz, "too short"); return; }
    int n = d->len;
    int distinct = 0;
    for (int i = 0; i < n; i++) {
        int v = d->slots[i]; int seen = 0;
        if (v == 255) continue;
        for (int k = 0; k < i; k++) if (d->slots[k] == v) { seen = 1; break; }
        if (!seen) distinct++;
    }
    if (distinct == 1 && d->slots[0] != 255) { snprintf(pat, patsz, "solid"); return; }
    for (int k = 2; k <= 4; k++) {
        if (n < k * 2) continue;
        int ok = 1;
        for (int i = k; i < n && ok; i++) if (d->slots[i] != d->slots[i - k]) ok = 0;
        if (ok) { if (k == 2) snprintf(pat, patsz, "alternating"); else snprintf(pat, patsz, "repeat of %d", k); return; }
    }
    int pal = 1;
    for (int i = 0; i < n / 2; i++) if (d->slots[i] != d->slots[n - 1 - i]) pal = 0;
    int hues[FB_MAX_SLOTS], nh = 0;
    int li[FB_MAX_SLOTS], nl = 0;
    int uniq[FB_MAX_SLOTS], nu = 0;
    for (int i = 0; i < nf; i++) {
        const FbComp *c = &FB_COMPS[f[i]];
        int h = comp_hue(c); if (h >= 0) hues[nh++] = h;
        li[nl++] = (int)(comp_light(c) * 100);
        int seen = 0; for (int k = 0; k < nu; k++) if (uniq[k] == f[i]) seen = 1;
        if (!seen) uniq[nu++] = f[i];
    }
    if (nh >= 5) {
        int inc = 0, dec = 0;
        for (int i = 1; i < nh; i++) { if (hues[i] >= hues[i - 1] - 8) inc++; if (hues[i] <= hues[i - 1] + 8) dec++; }
        int b40 = 0, bseen[16]; for (int i = 0; i < 16; i++) bseen[i] = 0;
        for (int i = 0; i < nh; i++) { int b = (hues[i] + 20) / 40; if (b >= 0 && b < 16 && !bseen[b]) { bseen[b] = 1; b40++; } }
        int mx = inc > dec ? inc : dec;
        if (mx >= nh - 2 && b40 >= 5) { snprintf(pat, patsz, "rainbow"); return; }
    }
    int up = 0, dn = 0;
    for (int i = 1; i < nl; i++) { if (li[i] >= li[i - 1] - 2) up++; if (li[i] <= li[i - 1] + 2) dn++; }
    int m2 = up > dn ? up : dn;
    if (pal) { snprintf(pat, patsz, (float)m2 >= nl * 0.6f ? "chevron" : "symmetric"); return; }
    if (m2 >= nl - 2 && nu >= 3) { snprintf(pat, patsz, "gradient"); return; }
    char run[16], best[16]; int rl = 0, bl = 0; best[0] = 0;
    for (int i = 0; i < nf; i++) {
        const FbComp *c = &FB_COMPS[f[i]];
        if (c->letter) { if (rl < 15) { run[rl++] = c->letter; run[rl] = 0; } if (rl > bl) { bl = rl; strcpy(best, run); } }
        else rl = 0;
    }
    if (bl >= 3) { snprintf(pat, patsz, "name: %s", best); if (word && wsz) snprintf(word, wsz, "%s", best); return; }
    snprintf(pat, patsz, "freeform");
}

int fb_skill_for(const FbType *t)
{
    if (!strcmp(t->id, "ring") || !strcmp(t->id, "earrings") || !strcmp(t->id, "wirestone")) return SK_WIREWORK;
    return t->tier >= 2 ? SK_METALWORKING : SK_BEADING;
}
int fb_can_make_type(const FbType *t)
{
    for (int k = 0; k < FB_SK_N; k++) if (t->need[k] && fb_level(k) < t->need[k]) return 0;
    return 1;
}
const FbType *fb_hero_type(void) { return &FB_TYPES[0]; }
int fb_type_find(const char *id) { for (int i = 0; i < FB_TYPE_N; i++) if (!strcmp(FB_TYPES[i].id, id)) return i; return 0; }

static const char *GRADES[6] = { "Rough", "Fair", "Good", "Fine", "Excellent", "Masterwork" };
static int grade_i(int q) { return q < 30 ? 0 : q < 50 ? 1 : q < 65 ? 2 : q < 80 ? 3 : q < 92 ? 4 : 5; }

int fb_eval(const FbDesign *d, FbEval *ev)
{
    memset(ev, 0, sizeof *ev);
    const FbType *T = &FB_TYPES[d->type];
    int f[FB_MAX_SLOTS], nf = design_filled(d, f, FB_MAX_SLOTS);
    int n = d->len;
    if (!nf) { ev->quality = 0; strcpy(ev->grade, "Empty"); strcpy(ev->pat, "empty"); ev->labor = T->labor; return 0; }
    char pat[20], word[8];
    fb_detect(d, pat, sizeof pat, word, sizeof word);
    float pb = !strcmp(pat, "too short") ? .2f : !strcmp(pat, "solid") ? .35f : !strcmp(pat, "alternating") ? .9f :
               !strncmp(pat, "repeat of", 9) ? .85f : !strcmp(pat, "rainbow") ? .95f : (!strcmp(pat, "chevron") || !strcmp(pat, "symmetric")) ? .85f :
               !strcmp(pat, "gradient") ? .8f : !strncmp(pat, "name:", 5) ? .75f : !strcmp(pat, "freeform") ? .42f + ((nf && n) ? fminf(.2f, (float)0 ) : 0) : .42f;
    if (!strcmp(pat, "freeform")) { int dist = 0; for (int i = 0; i < nf; i++) { int seen = 0; for (int k = 0; k < i; k++) if (f[k] == f[i]) seen = 1; if (!seen) dist++; } pb = .42f + fminf(.2f, dist / (float)n * .3f); }
    // hue harmony
    int hues[FB_MAX_SLOTS], nh = 0;
    for (int i = 0; i < nf; i++) { int h = comp_hue(&FB_COMPS[f[i]]); if (h >= 0) hues[nh++] = h; }
    float harmony = .55f;
    if (nh > 1) {
        float tot = 0;
        for (int i = 1; i < nh; i++) {
            int dh = hues[i] - hues[i - 1]; if (dh < 0) dh = -dh; if (dh > 360 - dh) dh = 360 - dh;
            float hv = (dh < 35) ? 1 : (abs(dh - 180) < 30) ? .9f : (abs(dh - 120) < 25) ? .8f : .35f;
            tot += hv;
        }
        harmony = tot / (nh - 1);
    }
    float coh = clampf(.42f * harmony + .58f * pb, 0, 1), sk = (float)fb_level(fb_skill_for(T));
    // the jitter key is the comma-joined part ids (empty for an empty slot) plus the type id, exactly as
    // nrlife.js hashes d.slots.join(',') + d.type (this is what keeps DS scores identical to the browser game)
    char skey[1024]; int pos = 0;
    for (int i = 0; i < n && pos < (int)sizeof skey - 40; i++) {
        const char *cid = d->slots[i] == 255 ? "" : FB_COMPS[d->slots[i]].id;
        pos += snprintf(skey + pos, sizeof skey - pos, "%s%s", i ? "," : "", cid);
    }
    snprintf(skey + pos, sizeof skey - pos, "%s", T->id);
    float jitter = (fb_hash(skey) % 100) / 100.0f;
    float prec = clampf(.3f + .07f * sk + jitter * .14f - n / 40.0f * .1f + ((G.home & (1 << 1)) ? .06f : 0), 0, 1);
    int distinct = 0; for (int i = 0; i < nf; i++) { int seen = 0; for (int k = 0; k < i; k++) if (f[k] == f[i]) seen = 1; if (!seen) distinct++; }
    float cx = clampf(.5f * distinct / (float)(nf ? nf : 1) + .5f * fminf(1, (float)nf / T->s1), 0, 1);
    float tsum = 0, tmax = 0;
    for (int i = 0; i < nf; i++) { int t = FB_COMPS[f[i]].tier; tsum += t; if (t > tmax) tmax = t; }
    float mat = clampf(tsum / nf / 3.0f * .6f + tmax / 3.0f * .4f, 0, 1);
    const FbClasp *cl = &FB_CLASPS[d->clasp < FB_CLASP_N ? d->clasp : 0];
    float cons = clampf(.4f + .06f * (sk + fb_level(SK_DESIGN) * .5f - T->tier * 2) + cl->q * .03f, 0, 1);
    float sim = 0;
    for (int oi = 0; oi < G.ndesigns; oi++) {
        const FbDesign *o = &G.designs[oi];
        if (o == d || o->type != d->type || !o->made_d) continue;
        int same = 0, m = n < o->len ? n : o->len;
        for (int i = 0; i < m; i++) if (o->slots[i] == d->slots[i]) same++;
        float s = same / (float)(n > o->len ? n : o->len);
        if (s > sim) sim = s;
    }
    float orig = clampf(1 - sim * .85f, .2f, 1);
    int q = rndi(100 * (.24f * coh + .16f * prec + .12f * cx + .2f * mat + .1f * orig + .18f * cons));
    if (!strcmp(pat, "solid") && q > 40) q = 40;
    q = clampi(q + (fb_level(SK_DESIGN) >= 5 ? 3 : 0), 0, 100);
    // style tags
    float tally[24]; for (int i = 0; i < 24; i++) tally[i] = 0;
    for (int i = 0; i < nf; i++) { const FbComp *c = &FB_COMPS[f[i]]; for (int s = 0; s < FB_STYLE_N; s++) if (c->st & (1u << s)) tally[s] += 1 + c->tier * .6f; }
    for (int s = 0; s < FB_STYLE_N; s++) if (T->tags & (1u << s)) tally[s] += 1.5f;
    float lightAvg = 0; for (int i = 0; i < nf; i++) lightAvg += comp_light(&FB_COMPS[f[i]]); lightAvg /= nf;
    int s_cute = style_id("cute"), s_goth = style_id("goth"), s_colorful = style_id("colorful"), s_mini = style_id("minimalist"), s_abstract = style_id("abstract");
    if (lightAvg > .72f) tally[s_cute] += 2;
    if (lightAvg < .25f) tally[s_goth] += 2.5f;
    { int b45 = 0, seen[8]; for (int i = 0; i < 8; i++) seen[i] = 0; for (int i = 0; i < nh; i++) { int b = (hues[i] + 22) / 45; if (b >= 0 && b < 8 && !seen[b]) { seen[b] = 1; b45++; } } if (b45 >= 4) tally[s_colorful] += 3; }
    if (!strcmp(pat, "solid")) tally[s_mini] += 2;
    if (!strcmp(pat, "freeform")) tally[s_abstract] += 1.5f;
    if (!strcmp(pat, "rainbow")) tally[s_colorful] += 3;
    if (word[0]) tally[s_cute] += 1.5f;
    u32 styles = 0;
    for (int pick = 0; pick < 3; pick++) {
        int bi = -1; float bv = 0;
        for (int s = 0; s < FB_STYLE_N; s++) if (!(styles & (1u << s)) && tally[s] >= 1.5f && tally[s] > bv) { bv = tally[s]; bi = s; }
        if (bi < 0) break;
        styles |= (1u << bi);
    }
    int matCost = 0;
    for (int i = 0; i < nf; i++) matCost += FB_COMPS[f[i]].cents;
    if (d->cord != 255) matCost += FB_COMPS[d->cord].cents;
    matCost += cl->cents;
    // labor and fair price use double precision so the rounding matches nrlife.js (Math.round / r5) exactly
    double skd = fb_level(fb_skill_for(T));
    int labor = (int)floor(T->labor * (1.0 - .04 * skd) * ((G.home & 1) ? .85 : 1.0) * (.6 + n / (double)T->s1 * .6) + 0.5);
    double valueD = matCost * 1.5 + T->base100 * (1.0 + q / 50.0);
    double faircD = valueD * (.45 + q / 60.0) * (1.0 + (G.rep_c / 100.0) / 220.0) * (1.0 + .05 * fb_level(SK_BUSINESS));
    int fair = (int)(floor(fmax(50.0, faircD) / 5.0 + 0.5) * 5.0);
    ev->quality = (u8)q;
    strcpy(ev->grade, GRADES[grade_i(q)]);
    snprintf(ev->pat, sizeof ev->pat, "%s", pat);
    snprintf(ev->word, sizeof ev->word, "%s", word);
    ev->styles = styles;
    ev->cost_c = (u16)matCost;
    ev->fair_c = (u16)(fair > 65000 ? 65000 : fair);
    ev->labor = (u16)(labor > 65000 ? 65000 : labor);
    ev->hasRare = 0; for (int i = 0; i < nf; i++) if (FB_COMPS[f[i]].tier >= 2) ev->hasRare = 1;
    ev->orig = (u8)rndi(orig * 100);
    ev->cx = (u8)rndi(cx * 100);
    return q;
}
FbEval fb_design_eval(const FbDesign *d) { FbEval ev; fb_eval(d, &ev); return ev; }
u16 fb_design_price(const FbDesign *d) { int i = (int)(d - G.designs); if (i >= 0 && i < FB_MAX_DESIGNS && G.prices[i]) return G.prices[i]; FbEval ev; fb_eval(d, &ev); return ev.fair_c; }

void fb_design_name(FbDesign *d)
{
    if (d->name[0]) return;
    const FbType *t = &FB_TYPES[d->type];
    char t9[10]; snprintf(t9, sizeof t9, "%s", t->n);
    t9[8] = 0;
    snprintf(d->name, sizeof d->name, "Untitled %s", t9);
}
int fb_design_new(int type)
{
    if (G.ndesigns >= FB_MAX_DESIGNS) { fb_msg("YOUR DESIGN BOOK IS FULL (%d).", FB_MAX_DESIGNS); return -1; }
    FbDesign *d = &G.designs[G.ndesigns];
    memset(d, 0, sizeof *d);
    const FbType *t = &FB_TYPES[type];
    d->type = (u8)type;
    d->len = (u8)clampi((t->s0 + t->s1 + 1) / 2, 1, FB_MAX_SLOTS);
    memset(d->slots, 255, sizeof d->slots);
    int cp = comp_by_id("cotton_pink"); d->cord = (u16)(cp < 0 ? 255 : cp);
    d->clasp = 0; d->stock = 0; d->made_d = 0; d->pat_i = 255;
    d->name[0] = 0; fb_design_name(d);
    return G.ndesigns++;
}
int fb_design_first_empty_slot(const FbDesign *d)
{
    for (int i = 0; i < d->len; i++) if (d->slots[i] == 255) return i;
    return -1;
}
void fb_design_remove_at(int idx)
{
    if (idx < 0 || idx >= G.ndesigns) return;
    for (int i = idx; i + 1 < G.ndesigns; i++) { G.designs[i] = G.designs[i + 1]; G.prices[i] = G.prices[i + 1]; }
    G.ndesigns--; G.prices[G.ndesigns] = 0;
    for (int i = 0; i < FB_NPC_N; i++) if (G.rel[i].worn > idx + 1) G.rel[i].worn--; else if (G.rel[i].worn == idx + 1) G.rel[i].worn = 0;
}

int fb_can_craft(const FbDesign *d, char *why, int wsz)
{
    int need[FB_MAX_SLOTS], nid = 0;
    for (int i = 0; i < d->len; i++) if (d->slots[i] != 255) {
        int k = -1; for (int j = 0; j < nid; j++) if (need[j] == d->slots[i]) k = j;
        if (k < 0) { need[nid++] = d->slots[i]; }
    }
    for (int j = 0; j < nid; j++) {
        int cnt = 0; for (int i = 0; i < d->len; i++) if (d->slots[i] == need[j]) cnt++;
        if (G.inv[need[j]] < cnt) { snprintf(why, wsz, "NEED %d MORE %s", cnt - G.inv[need[j]], FB_COMPS[need[j]].n); return 0; }
    }
    if (d->cord != 255 && G.inv[d->cord] < 1) { snprintf(why, wsz, "NEED %s", FB_COMPS[d->cord].n); return 0; }
    const FbType *T = &FB_TYPES[d->type];
    if (!fb_can_make_type(T)) { snprintf(why, wsz, "SKILL TOO LOW FOR %s", T->n); return 0; }
    int filled = 0; for (int i = 0; i < d->len; i++) if (d->slots[i] != 255) filled++;
    if (filled < T->s0) { snprintf(why, wsz, "NEEDS AT LEAST %d BEADS", T->s0); return 0; }
    const FbClasp *cl = &FB_CLASPS[d->clasp];
    if (G.money_c < cl->cents) { snprintf(why, wsz, "NEED MONEY FOR THE CLASP"); return 0; }
    return 1;
}

int fb_craft(FbDesign *d, int qty)
{
    if (qty < 1) qty = 1;
    char why[64];
    if (!fb_can_craft(d, why, sizeof why)) { fb_msg("CANNOT CRAFT: %s", why); return 0; }
    FbEval ev; fb_eval(d, &ev);
    const FbType *T = &FB_TYPES[d->type];
    int mins = ev.labor * qty, need_en = 4 + mins / 18; if (need_en > 60) need_en = 60;
    if (G.energy < need_en) { fb_msg("TOO TIRED. GET SOME SLEEP OR A SNACK."); return 0; }
    for (int i = 0; i < d->len; i++) if (d->slots[i] != 255) G.inv[d->slots[i]] -= qty;
    if (d->cord != 255) G.inv[d->cord] -= qty;
    G.money_c -= FB_CLASPS[d->clasp].cents * qty;
    int rare = 0; for (int i = 0; i < d->len; i++) if (d->slots[i] != 255 && FB_COMPS[d->slots[i]].tier >= 2) rare++;
    G.rare_used += rare * qty;
    d->made_d = (u8)G.day; d->made_min = G.min; d->stock = (u8)(d->stock + qty > 250 ? 250 : d->stock + qty);
    fb_design_name(d);
    fb_eval(d, &ev);
    if (!G.prices[(int)(d - G.designs)]) G.prices[(int)(d - G.designs)] = ev.fair_c;
    for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (ev.styles & (1u << s)) G.style_xp[s] += qty;
    fb_spend(mins, need_en);
    int sk = fb_skill_for(T);
    fb_add_xp(sk, rndi((6 + T->tier * 5 + (ev.cx / 100.0f) * 6) * (qty > 1 ? 1.4f : 1)));
    fb_add_xp(SK_DESIGN, rndi(3 + (ev.orig / 100.0f) * 6));
    { int has_stone = 0; for (int i = 0; i < d->len; i++) if (d->slots[i] != 255 && FB_COMPS[d->slots[i]].kind == CK_STONE) has_stone = 1; if (has_stone) fb_add_xp(SK_GEMOLOGY, 5); }
    fb_msg("MADE %dx \"%s\" - %s (%d), %s. ENERGY %u.", qty, d->name, ev.grade, ev.quality, ev.pat, G.energy);
    chapter_check();
    return 1;
}

int fb_pattern_known(int pat) { return pat >= 0 && pat < FB_PATTERN_N && (FB_PATTERNS[pat].level == 0 || (G.learned[pat >> 3] & (1 << (pat & 7)))); }
static void pat_cols(const FbPattern *p, int n, int *out)
{
    int k = FB_PALN[p->p];
    for (int i = 0; i < n; i++) {
        int idx = 0;
        switch (p->s) {
        case 0: idx = i % k; break;                                    // stripe
        case 1: idx = (i / 2) % k; break;                              // pairs
        case 2: { int h = i < n - 1 - i ? i : n - 1 - i; idx = h % k; break; }   // chevron
        case 3: idx = i * k / n; if (idx >= k) idx = k - 1; break;    // gradient
        case 4: idx = rndi((sinf(i * .9f) + 1) / 2 * (k - 1)); break;  // wave
        case 5: idx = (i % 2) ? 0 : (k > 1 ? ((i / 2) % (k - 1)) + 1 : 0); break;   // checker
        case 6: idx = (i % 4 == 0) ? (1 % k) : 0; break;              // pulse
        case 7: idx = (i / 3) % k; break;                              // triples
        case 8: idx = 0; break;                                        // solid
        default: { int h = i < n - 1 - i ? i : n - 1 - i; int m = 2 * k - 2 ? 2 * k - 2 : 1; idx = (h % m) < k ? h % k : k - 1 - (h % k); } break;  // mirror
        }
        out[i] = FB_PALS[p->p][idx % k];
    }
}
int fb_apply_pattern(FbDesign *d, int pat)
{
    if (pat < 0 || pat >= FB_PATTERN_N || !fb_pattern_known(pat)) return 0;
    int cols[FB_MAX_SLOTS]; pat_cols(&FB_PATTERNS[pat], d->len, cols);
    int pool[FB_COMP_N], np = 0;
    for (int i = 0; i < FB_COMP_N; i++) if (G.inv[i] > 0 && FB_COMPS[i].kind != CK_CORD && FB_COMPS[i].kind != CK_LETTER) pool[np++] = i;
    if (!np) return 0;
    int pal[FB_MAX_SLOTS]; for (int i = 0; i < d->len; i++) pal[i] = -1;
    for (int i = 0; i < d->len; i++) {
        int ci = cols[i], found = -1;
        for (int k = 0; k < i; k++) if (cols[k] == ci && pal[k] >= 0) found = pal[k];
        if (found < 0) {
            int bd = 1000000, best = pool[0];
            const FbColor *fc = &FB_COLORS[ci];
            for (int k = 0; k < np; k++) {
                const FbComp *c = &FB_COMPS[pool[k]];
                int dd = (int)(abs(c->r - fc->r) + abs(c->g - fc->g) + abs(c->b - fc->b)) + c->tier * 8;
                if (dd < bd) { bd = dd; best = pool[k]; }
            }
            found = best;
        }
        pal[i] = found;
        d->slots[i] = (u8)found;
    }
    return 1;
}

// ---------------------------------------------------------------- shops and gathering
int fb_shop_kind_of_bldg(int bldg)
{
    if (bldg < 0 || bldg >= FB_BLDG_N) return 0;
    for (int i = 0; i < 16; i++) if (!strcmp(FB_SHOPS[i], FB_BLDGS[bldg].id)) return 1;
    return 0;
}
static int shop_si(const char *id) { for (int i = 0; i < 16; i++) if (!strcmp(FB_SHOPS[i], id)) return i; return -1; }

int fb_shop_stock(int bldg, FbStock *out, int max)
{
    int si = shop_si(FB_BLDGS[bldg].id);
    if (si < 0) return 0;
    char key[40]; snprintf(key, sizeof key, "shop%s", FB_BLDGS[bldg].id);
    u32 st = 0; { char k2[48]; snprintf(k2, sizeof k2, "%s:%u", key, G.day); st = fb_hash(k2) || 1; }
    int season = fb_season(), n = 0;
    float trust = clampf(G.rep_c / 10000.0f, 0, 1);
    int is_second = !strcmp(FB_BLDGS[bldg].id, "secondhand"), is_imports = !strcmp(FB_BLDGS[bldg].id, "imports");
    for (int i = 0; i < FB_COMP_N && n < max; i++) {
        const FbComp *c = &FB_COMPS[i];
        if (!(c->shops & (1 << si))) continue;
        float p = c->tier == 0 ? .95f : c->tier == 1 ? .6f + trust * .3f : c->tier == 2 ? .3f + trust * .4f : .12f + trust * .5f;
        if (c->tier >= 3 && G.chapter < 4) continue;
        float r = drf(&st);
        if (c->tier == 2 && G.chapter < 2 && !is_imports) { if (r > .25f) continue; }
        if (drf(&st) < p) {
            float mult = is_second ? .7f : is_imports ? 1.4f : 1.15f;
            float price = c->cents * mult * (season == 3 ? 1.1f : 1.0f);
            int pc = cmp5((int)ceilf(price)); if (pc < 5) pc = 5;
            float q = drf(&st);
            out[n].comp = (u8)i; out[n].price = (u16)pc; out[n].qty = (u16)(4 + (int)(q * 12)); out[n].used = G.shop_used[i];
            n++;
        }
    }
    return n;
}
int fb_buy(int bldg, int comp, int qty, char *msg, int msz)
{
    FbStock st[80]; int n = fb_shop_stock(bldg, st, 80), it = -1;
    for (int i = 0; i < n; i++) if (st[i].comp == comp) { it = i; break; }
    if (it < 0) { snprintf(msg, msz, "NOT IN STOCK TODAY."); return 0; }
    if (G.shop_used[comp] + qty > st[it].qty) { snprintf(msg, msz, "ONLY %d LEFT TODAY.", st[it].qty - G.shop_used[comp]); return 0; }
    int cost = st[it].price * qty;
    if (cost > G.money_c) { snprintf(msg, msz, "NOT ENOUGH MONEY."); return 0; }
    G.money_c -= cost; G.inv[comp] = (u16)(G.inv[comp] + qty); G.shop_used[comp] = (u8)(G.shop_used[comp] + qty);
    snprintf(msg, msz, "BOUGHT %d %s FOR $%d.%02d", qty, FB_COMPS[comp].n, cost / 100, cost % 100);
    return 1;
}
int fb_sell_comp(int comp, int qty, char *msg, int msz)
{
    if (qty < 1) qty = 1;
    if (qty > G.inv[comp]) qty = G.inv[comp];
    if (!qty) { snprintf(msg, msz, "NONE TO SELL."); return 0; }
    int v = cmp5((int)(FB_COMPS[comp].cents * .45f * qty));
    G.inv[comp] -= qty; G.money_c += v;
    snprintf(msg, msz, "SOLD FOR $%d.%02d", v / 100, v % 100);
    return 1;
}
int fb_gather(int bldg, char *msg, int msz)
{
    int area = -1; const char *id = FB_BLDGS[bldg].id;
    for (int i = 0; i < 4; i++) if (!strcmp(FB_GATHER_AT[i], id)) { area = i; break; }
    if (area < 0) { snprintf(msg, msz, "NOTHING TO GATHER HERE."); return 0; }
    if (G.energy < 12) { snprintf(msg, msz, "TOO TIRED TO GATHER."); return 0; }
    int n = 3 + (int)(rf() * 3) + (fb_level(SK_GEMOLOGY) >= 3 && area == 3 ? 1 : 0);
    char got[160]; got[0] = 0; int pos = 0;
    for (int i = 0; i < n; i++) {
        int pk = (int)(rf() * FB_GATHER_N[area]) % FB_GATHER_N[area];
        int ci = FB_GATHER[area][pk];
        if (area == 3 && fb_level(SK_GEMOLOGY) < 2 && !strncmp(FB_COMPS[ci].id, "gem_", 4)) ci = comp_by_id("stone_jasper");
        G.inv[ci]++;
        pos += snprintf(got + pos, sizeof got - pos, "%s%dx %s", i ? ", " : "", 1, FB_COMPS[ci].n);
    }
    G.gatherings++;
    fb_spend(60, 12);
    if (area == 3) fb_add_xp(SK_GEMOLOGY, 6);
    snprintf(msg, msz, "FOUND: %s", got);
    chapter_check();
    return 1;
}

// ---------------------------------------------------------------- people
// style clashes from nrlife.js OPP (by name)
static int styles_oppose(int style, int other)
{
    static const char *const O[18][4] = {
        { "goth", "industrial", 0, 0 }, { 0 }, { 0 }, { "cute", "colorful", 0, 0 }, { 0 }, { "colorful", 0 }, { "streetwear", "punk", 0, 0 }, { "elegant", "luxury", "romantic", 0 },
        { "punk", "streetwear", 0, 0 }, { "colorful", 0 }, { 0 }, { "industrial", "streetwear", 0, 0 }, { "romantic", "vintage", "cute", 0 }, { "industrial", "punk", 0, 0 }, { "elegant", "luxury", 0, 0 }, { "industrial", 0 }, { 0 }, { 0 }
    };
    // index above is LD.STYLES order: cute, romantic, punk, goth, bohemian, minimalist, luxury, vintage, nature, ocean, celestial, streetwear, abstract, colorful, elegant, industrial, artistic
    for (int k = 0; k < 4 && O[style][k]; k++) if (!strcmp(O[style][k], FB_STYLES[other])) return 1;
    return 0;
}
float fb_taste(int npc, const FbDesign *d, int *level_out)
{
    const FbNpc *n = &FB_NPCS[npc];
    FbEval ev; fb_eval(d, &ev);
    int sA = 0, nst = 0;
    for (int s = 0; s < FB_STYLE_N; s++) if (ev.styles & (1u << s)) { nst++; for (int k = 0; k < n->ns; k++) if (n->styles[k] == s) { sA++; break; } }
    sA = nst ? sA : 0;
    int smin = n->ns < 2 ? n->ns : 2; if (smin < 1) smin = 1;
    float sAf = sA / (float)smin; if (sAf > 1) sAf = 1;
    int f[FB_MAX_SLOTS], nf = design_filled(d, f, FB_MAX_SLOTS), matc = 0, colc = 0;
    for (int i = 0; i < nf; i++) {
        const FbComp *c = &FB_COMPS[f[i]];
        for (int m = 0; m < 2; m++) {
            const char *mm = n->mats[m]; if (!*mm) continue;
            char pat[16]; snprintf(pat, sizeof pat, "_%s", mm);
            if (!strncmp(c->id, mm, strlen(mm)) || strstr(c->id, pat)) { matc++; break; }
        }
        for (int k = 0; k < 2; k++) {
            const FbColor *fc = &FB_COLORS[n->cols[k]];
            int dd = abs(c->r - fc->r) + abs(c->g - fc->g) + abs(c->b - fc->b);
            if (dd < 95) { colc++; break; }
        }
    }
    float mat = nf ? matc / (float)nf : 0, col = nf ? colc / (float)nf : 0;
    int bad = 0;
    for (int s = 0; s < FB_STYLE_N && !bad; s++) if (ev.styles & (1u << s)) for (int k = 0; k < n->ns; k++) if (styles_oppose(n->styles[k], s)) { bad = 1; break; }
    float t = .5f * fminf(1, sAf) + .25f * fminf(1, mat * 2) + .25f * fminf(1, col * 2) - .4f * bad + .25f * ev.quality / 100.0f;
    for (int k = 0; k < 3; k++) {
        const char *tr = FB_TRAITS[n->traits[k]];
        if (!strcmp(tr, "materialistic")) { float a = ev.fair_c / 6000.0f; t += clampf(a, 0, .2f); }
        if (!strcmp(tr, "artistic") && ev.orig > 80) t += .1f;
    }
    if (!strcmp(FB_CIRCLES[n->circle].id, "luxe") && ev.quality < 50) t -= .5f;
    if (level_out) *level_out = t >= .62f ? 3 : t >= .38f ? 2 : t >= .15f ? 1 : 0;
    return t;
}
static const char *line_stage(int stage, int idx) { if (stage < 0 || stage > 6) stage = 0; return FB_L_STAGE[stage * 3 + (idx % 3)]; }

const char *fb_line(int npc, int kind)
{
    static char buf[160];
    const FbNpc *n = &FB_NPCS[npc]; FbRel *rl = &G.rel[npc];
    u32 st = 0; char k[48]; snprintf(k, sizeof k, "line%s|%d|%u", n->id, kind, G.day + rl->chat); st = fb_hash(k) || 1;
    const char *l = line_stage(rl->stage, drf(&st) * 3);
    int w = rl->worn;
    if (w && w <= G.ndesigns && drf(&st) < .6f) {
        const char *rem = FB_L_REMEMBER[(int)(drf(&st) * 3) % 3];
        const char *p = strstr(rem, "{d}");
        if (p) snprintf(buf, sizeof buf, "%.*s%s%s", (int)(p - rem), rem, G.designs[w - 1].name, p + 3);
        else snprintf(buf, sizeof buf, "%s", rem);
        l = buf;
    } else if (kind == 0 && n->major && rl->stage >= 1 && drf(&st) < .5f) l = n->voice[(int)(drf(&st) * 3) % 3];
    else if (kind == 0 && drf(&st) < .45f) l = FB_L_TRAIT[n->traits[(int)(drf(&st) * 3) % 3]];
    else if (kind == 1 || (drf(&st) < .3f && rl->stage >= 1)) l = FB_L_CIRCLE[n->circle];
    if (mood_of(npc) == 1) { snprintf(buf, sizeof buf, "*sighs* %s", l); l = buf; }
    return l;
}

int fb_npc_place(int npc, int *bldg_out)
{
    const FbNpc *n = &FB_NPCS[npc];
    int wd = fb_weekday(); float h = G.min / 60.0f;
    int place = 0;
    if (h < 6 || h >= 23) place = 0;
    else if (wd >= 5) { if (h < 10) place = 0; else if (h < 14) place = 4; else if (h < 17) place = 3; else if (h < 21) place = 4; else place = 0; }
    else { if (h < 8) place = 0; else if (h < 12) place = 1; else if (h < 13) place = 2; else if (h < 17) place = 1; else if (h < 20) place = 4; else place = 0; }
    int evb = -1;
    for (int i = 0; i < FB_WEEKLY_N; i++) {
        const FbWeekly *e = &FB_WEEKLY[i];
        if (e->wd == wd && e->circle == n->circle && h >= e->from && h < e->to) { int b = bldg_by_id(e->at); if (b >= 0) evb = b; }
    }
    int b = -1;
    if (evb >= 0) b = evb;
    else if (place == 0) b = -1;
    else if (place == 1) b = n->workB == 255 ? -1 : n->workB;
    else if (place == 2) b = bldg_by_id("cafe");
    else if (place == 3) b = bldg_by_id("market");
    else b = n->hangB == 255 ? -1 : n->hangB;
    if (bldg_out) *bldg_out = b;
    if (b < 0) return -1;
    return FB_BLDGS[b].dist;
}

static int has_letter_name(const FbDesign *d, int npc)
{
    const char *nm = FB_NPCS[npc].n; char up[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 3 && nm[i] && nm[i] != ' '; i++) up[i] = (char)(nm[i] >= 'a' && nm[i] <= 'z' ? nm[i] - 32 : nm[i]);
    char got[FB_MAX_SLOTS + 1]; int g = 0;
    for (int i = 0; i < d->len; i++) if (d->slots[i] != 255 && FB_COMPS[d->slots[i]].kind == CK_LETTER) got[g++] = FB_COMPS[d->slots[i]].letter;
    got[g] = 0;
    return g > 0 && strstr(got, up) != 0;
}

int fb_talk(int npc, int kind, char *msg, int msz)
{
    const FbNpc *n = &FB_NPCS[npc]; FbRel *rl = &G.rel[npc];
    if (!rl->met) { rl->met = 1; fb_msg("YOU MET %s (%s).", n->n, FB_CIRCLES[n->circle].n); fb_rel_bump(npc, 4, 0, 0, 0, 0); }
    if (rl->ask_day != G.day) { rl->ask_day = G.day; rl->c_chat = 0; rl->c_hang = 0; }
    float f = 1.0f;
    if (kind == 0) { int c = rl->c_chat; if (c >= 2) f = .3f; rl->c_chat++; rl->chat++; fb_spend(10, 2); fb_add_xp(SK_SOCIAL, 2); fb_rel_bump(npc, 3 * f, (2 + (rl->stage > 1 ? 1 : 0)) * f, .8f * f, 0, 0); const char *l = fb_line(npc, 0); snprintf(msg, msz, "%s", l); }
    else if (kind == 1) {
        if (G.energy < 12) { snprintf(msg, msz, "TOO TIRED TO HANG OUT."); return 0; }
        if (rl->c_hang >= 2) f = .3f;
        rl->c_hang++; rl->hang++; G.hangouts++; fb_spend(90, 9); fb_add_xp(SK_SOCIAL, 5);
        fb_rel_bump(npc, 4, 4, 1.5f, 5, 0);
        FbEvt ev[FB_EV_MAX]; int ne = fb_events_today(ev, FB_EV_MAX), extra = 0;
        for (int i = 0; i < ne; i++) if (ev[i].circle == n->circle) extra++;
        if (extra) fb_rel_bump(npc, 0, 0, 0, 3, 0);
        snprintf(msg, msz, "%s", fb_line(npc, 1));
    } else if (kind == 2) {
        if (rl->stage < 3) { snprintf(msg, msz, "%s IS NOT CLOSE ENOUGH TO TEACH YOU YET (NEEDS FRIEND).", n->n); return 0; }
        if (rl->last_lesson == G.day || (rl->last_lesson && G.day - rl->last_lesson < 7)) { snprintf(msg, msz, "COME BACK NEXT WEEK FOR ANOTHER LESSON."); return 0; }
        rl->last_lesson = G.day; rl->lessons++; G.taught++;
        fb_add_xp(n->teaches, 28); fb_spend(120, 10);
        fb_rel_bump(npc, 0, 0, 2, 4, 0);
        int pick = -1, cnt = 0;
        for (int p = 0; p < FB_PATTERN_N; p++) if (!(G.learned[p >> 3] & (1 << (p & 7))) && FB_PATTERNS[p].level <= 2 + rl->stage) { cnt++; if (rf() * cnt < 1) pick = p; }
        if (pick >= 0) G.learned[pick >> 3] |= (u8)(1 << (pick & 7));
        snprintf(msg, msz, "%s TAUGHT YOU A NEW TECHNIQUE%s%s.", n->n, pick >= 0 ? ": " : "", pick >= 0 ? FB_PATTERNS[pick].n : "");
    } else if (kind == 3) {
        if (!strcmp(fb_venue()->id, "bedroom")) { snprintf(msg, msz, "YOU NEED A SHOP OR STALL TO INVITE PEOPLE TO."); return 0; }
        fb_rel_bump(npc, 0, 2, 1, 3, 0); fb_spend(30, 3);
        snprintf(msg, msz, "%s VISITS YOUR SHOP AND ADMIRES THE DISPLAYS.", n->n);
    } else {
        fb_rel_bump(npc, 0, 2, 4, 3, 0); fb_spend(60, 8); fb_add_xp(SK_SOCIAL, 4);
        snprintf(msg, msz, "YOU HELPED %s WITH A TASK.", n->n);
    }
    rl->last = G.day;
    chapter_check();
    return 1;
}

int fb_gift(int npc, int design, char *msg, int msz)
{
    if (design < 0 || design >= G.ndesigns || G.designs[design].stock < 1) { snprintf(msg, msz, "YOU HAVE NONE OF THAT DESIGN."); return 0; }
    FbDesign *d = &G.designs[design]; const FbNpc *n = &FB_NPCS[npc]; FbRel *rl = &G.rel[npc];
    int lvl = 0; float t = fb_taste(npc, d, &lvl);
    int personal = has_letter_name(d, npc);
    if (personal) t += .25f;
    lvl = t >= .62f ? 3 : t >= .38f ? 2 : t >= .15f ? 1 : 0;
    d->stock--; G.gifts++; G.handmade++;
    static const float VAL[4][4] = { { 1, -2, 0, 4 }, { 2, 3, 1, 0 }, { 3, 8, 3, 0 }, { 4, 12, 5, 0 } };  // fam, like, trust, tension
    fb_rel_bump(npc, VAL[lvl][0], VAL[lvl][1], VAL[lvl][2], personal ? 6 : 2, VAL[lvl][3]);
    rl->gifts++; rl->gift_n++;
    if (lvl >= 2) rl->worn = (u8)(design + 1);
    u32 st = 0; char k[48]; snprintf(k, sizeof k, "gift%s|%u", n->id, G.day + rl->gifts); st = fb_hash(k) || 1;
    const char *line = FB_L_GIFT[(lvl >= 3 ? 0 : lvl == 2 ? 3 : lvl == 1 ? 6 : 8) + ((int)(drf(&st) * (lvl >= 2 ? 3 : 2)) % (lvl >= 2 ? 3 : 2))];
    fb_add_xp(SK_SOCIAL, 3); fb_spend(5, 1);
    snprintf(msg, msz, "%s: %s%s", n->n, line, personal ? " (THEY NOTICED THEIR NAME IN THE BEADS!)" : "");
    chapter_check();
    return 1;
}
int fb_sell_to_friend(int npc, int design, char *msg, int msz)
{
    const FbNpc *n = &FB_NPCS[npc]; FbRel *rl = &G.rel[npc];
    if (design < 0 || design >= G.ndesigns || G.designs[design].stock < 1) { snprintf(msg, msz, "NONE IN STOCK."); return 0; }
    if (rl->stage < 2) { snprintf(msg, msz, "%s IS NOT A FRIEND YET.", n->n); return 0; }
    if (rl->last_buy && G.day - rl->last_buy < 3) { snprintf(msg, msz, "%s JUST BOUGHT SOMETHING.", n->n); return 0; }
    FbDesign *d = &G.designs[design]; FbEval ev; fb_eval(d, &ev);
    int price = fb_design_price(d);
    float budget = (8 + rl->stage * 5) * (!strcmp(FB_CIRCLES[n->circle].id, "luxe") ? 3 : 1);
    for (int k = 0; k < 3; k++) { const char *tr = FB_TRAITS[n->traits[k]]; if (!strcmp(tr, "generous")) budget *= 1.3f; if (!strcmp(tr, "materialistic")) budget *= 1.2f; }
    int lvl = 0; float t = fb_taste(npc, d, &lvl);
    if (price > (int)(budget * 100)) { snprintf(msg, msz, "%s: \"THAT IS MORE THAN I CAN SPEND, SORRY.\"", n->n); return 0; }
    if (t < .12f && rl->stage < 4) { snprintf(msg, msz, "%s: \"NOT REALLY MY STYLE.\"", n->n); return 0; }
    d->stock--; rl->last_buy = G.day; G.money_c += price; G.earned_c += price; G.sales_count++;
    for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (ev.styles & (1u << s)) G.style_xp[s]++;
    G.rep_c = (u16)clampf(G.rep_c + 15, 0, 10000);
    fb_rel_bump(npc, 0, 1, 1, 0, 0); fb_add_xp(SK_BUSINESS, 3);
    if (t >= .38f) rl->worn = (u8)(design + 1);
    fb_spend(10, 1);
    snprintf(msg, msz, "%s BOUGHT \"%s\" FOR $%d.%02d.", n->n, d->name, price / 100, price % 100);
    chapter_check();
    return 1;
}
int fb_major_beat(int npc, char *msg, int msz)
{
    const FbNpc *n = &FB_NPCS[npc];
    if (!n->major) { snprintf(msg, msz, "%s: %s", n->n, FB_L_TRAIT[n->traits[0]]); return 0; }
    snprintf(msg, msz, "%s %s. SECRET: %s.", n->n, G.rel[npc].stage >= 1 ? (G.rel[npc].stage >= 3 ? "TRUSTS YOU" : "WAVES BACK") : "IS A STRANGER", n->secret);
    return 1;
}

// ---------------------------------------------------------------- venues and business
const FbVenue *fb_venue(void) { return &FB_VENUES[G.venue < FB_VENUE_N ? G.venue : 0]; }
int fb_venue_req(const FbVenue *v, char *why, int wsz)
{
    char b[64]; b[0] = 0; int bad = 0;
    if (G.chapter < v->req_ch) { bad = 1; snprintf(b + strlen(b), sizeof b - strlen(b), "%sCHAPTER %d", b[0] ? ", " : "", v->req_ch + 1); }
    if (v->req_money && G.money_c < v->req_money * 100) { bad = 1; snprintf(b + strlen(b), sizeof b - strlen(b), "%s$%d", b[0] ? ", " : "", v->req_money); }
    if (v->req_rep && G.rep_c < v->req_rep * 100) { bad = 1; snprintf(b + strlen(b), sizeof b - strlen(b), "%sREP %d", b[0] ? ", " : "", v->req_rep); }
    if (why) snprintf(why, wsz, "%s", b);
    return bad ? 0 : 1;
}
int fb_upgrade_venue(int venue, char *msg, int msz)
{
    if (venue < 0 || venue >= FB_VENUE_N) { snprintf(msg, msz, "NO SUCH VENUE."); return 0; }
    const FbVenue *v = &FB_VENUES[venue], *cur = fb_venue();
    if (v->stage <= cur->stage) { snprintf(msg, msz, "NOT AN UPGRADE."); return 0; }
    if (v->stage > cur->stage + 1) { snprintf(msg, msz, "TAKE THE NEXT STEP FIRST."); return 0; }
    char why[64]; if (!fb_venue_req(v, why, sizeof why)) { snprintf(msg, msz, "NEEDS: %s", why); return 0; }
    G.money_c -= v->rent * 300; G.venue = (u8)venue; G.setup = 0; G.nstaff = 0;
    snprintf(msg, msz, "YOU NOW RUN: %s!", v->n);
    chapter_check();
    return 1;
}
int fb_decorate(int item, char *msg, int msz)
{
    const FbVenue *v = fb_venue();
    int has = 0; for (int i = 0; i < v->nsetup; i++) if (!strcmp(v->setup[i], FB_DECOR[item].n)) has = 1;
    if (!has) { snprintf(msg, msz, "NOT AVAILABLE HERE."); return 0; }
    if (G.setup & (1u << item)) { snprintf(msg, msz, "ALREADY DONE."); return 0; }
    if (G.money_c < FB_DECOR[item].cents) { snprintf(msg, msz, "NEED $%d", FB_DECOR[item].cents / 100); return 0; }
    G.money_c -= FB_DECOR[item].cents; G.setup |= (1u << item);
    snprintf(msg, msz, "ADDED %s.", FB_DECOR[item].n);
    return 1;
}
int fb_hire(char *msg, int msz)
{
    const FbVenue *v = fb_venue();
    if (v->stage < 3) { snprintf(msg, msz, "STAFF ONLY FROM THE KIOSK UP."); return 0; }
    int cap = v->stage - 1; if (cap > FB_MAX_STAFF) cap = FB_MAX_STAFF;
    if (G.nstaff >= cap) { snprintf(msg, msz, "TEAM IS FULL."); return 0; }
    static const char *const PROF[6][2] = { { "Poppy", "beading" }, { "Dario", "social" }, { "Ingrid", "design" }, { "Colt", "business" }, { "Mina", "gemology" }, { "Bea", "metalworking" } };
    static const char *const LAST[6] = { "Reyes", "Ward", "Ito", "Lund", "Cole", "Bayer" };
    int pi = (G.nstaff + (int)(fb_hash(v->id) % 6)) % 6;
    u32 st = 0; char k[32]; snprintf(k, sizeof k, "hire:%u:%d", G.day, G.nstaff); st = fb_hash(k) || 1;
    int lvl = 2 + (int)(drf(&st) * 4);
    int salary = 22 + (int)(drf(&st) * 18) + v->stage * 6;
    FbStaff *s = &G.staff[G.nstaff++];
    snprintf(s->name, sizeof s->name, "%s %s", PROF[pi][0], LAST[(int)(rf() * 6) % 6]);
    int sk = 0; for (int i = 0; i < FB_SK_N; i++) if (!strcmp(FB_SKILLS[i], PROF[pi][1])) sk = i;
    s->skill = (u8)sk; s->lvl = (u8)lvl; s->salary = (u8)salary;
    snprintf(msg, msz, "HIRED %s (%s %d).", s->name, PROF[pi][1], lvl);
    return 1;
}
float fb_decor_score(void)
{
    const FbVenue *v = fb_venue();
    if (!v->nsetup) return .5f;
    int c = 0; for (int i = 0; i < FB_DECOR_N; i++) if (G.setup & (1u << i)) { int has = 0; for (int k = 0; k < v->nsetup; k++) if (!strcmp(v->setup[k], FB_DECOR[i].n)) has = 1; if (has) c++; }
    return .6f + .4f * c / v->nsetup;
}
int fb_simulate_day(int hours, int present, int *sales, int *walk, s32 *rev_c)
{
    const FbVenue *v = fb_venue();
    *sales = 0; *walk = 0; *rev_c = 0;
    u32 st = 0; char k[32]; snprintf(k, sizeof k, "sales%s:%u", v->id, G.day); st = fb_hash(k) || 1;
    int stock = 0; for (int i = 0; i < G.ndesigns; i++) if (G.designs[i].stock > 0 && G.designs[i].made_d) stock++;
    if (!stock) return 0;
    FbEvt ev[FB_EV_MAX]; int ne = fb_events_today(ev, FB_EV_MAX), evm = 0;
    for (int i = 0; i < ne; i++) if (ev[i].kind == 3 || ev[i].kind == 5) evm = 1;
    float evMul = evm ? 1.5f : 1.0f, staffMul = 1;
    for (int i = 0; i < G.nstaff; i++) staffMul += G.staff[i].lvl * .06f;
    float nf = v->traffic * (hours / 6.0f) * (1 + G.rep_c / 5500.0f) * evMul * fb_decor_score() * (fb_weekday() >= 5 ? 1.3f : 1) * (present ? 1.15f : 1) * (.85f + drf(&st) * .3f) * (1 + (fb_level(SK_BUSINESS) + fb_level(SK_SOCIAL)) * .03f);
    int n = rndi(nf);
    for (int i = 0; i < n; i++) {
        int c = (int)(drf(&st) * FB_NPC_N) % FB_NPC_N; const FbNpc *cust = &FB_NPCS[c];
        float budget = (6 + drf(&st) * 20) * (1 + v->stage * .9f) * (!strcmp(FB_CIRCLES[cust->circle].id, "luxe") ? 3 : 1) * (.7f + drf(&st) * .8f);
        int want[FB_MAX_DESIGNS], nw = 0;
        for (int d = 0; d < G.ndesigns; d++) if (G.designs[d].stock > 0 && G.designs[d].made_d) want[nw++] = d;
        if (!nw) { (*walk)++; continue; }
        int best = -1; float bu = -1e9f;
        for (int wi = 0; wi < nw; wi++) {
            FbDesign *d = &G.designs[want[wi]]; FbEval ev2; fb_eval(d, &ev2);
            int price = fb_design_price(d);
            float match = fb_taste(c, d, 0);
            float trendB = (ev2.styles & (1u << (G.trend < FB_STYLE_N ? G.trend : 0))) ? .15f : 0;
            float u = match + trendB + (ev2.fair_c - price) / (float)(ev2.fair_c > 0 ? ev2.fair_c : 1) * .9f - ((price > budget * 100) ? 2.0f : 0);
            if (u > bu) { bu = u; best = want[wi]; }
        }
        FbDesign *bd = &G.designs[best]; FbEval ev2; fb_eval(bd, &ev2);
        int price = fb_design_price(bd);
        float pbuy = clampf(.18f + bu * .75f + staffMul * .05f, 0, .93f);
        if (price > (int)(budget * 100) || drf(&st) > pbuy) { (*walk)++; continue; }
        bd->stock--; (*sales)++; *rev_c += price;
        for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (ev2.styles & (1u << s)) G.style_xp[s]++;
        if (price < ev2.fair_c * .7f) G.rep_c = (u16)clampf(G.rep_c - 5, 0, 10000);
        else if (price > ev2.fair_c * 1.6f) G.rep_c = (u16)clampf(G.rep_c - 15, 0, 10000);
        else G.rep_c = (u16)clampf(G.rep_c + (4 + ev2.quality / 22.0f) / (1 + v->stage * .25f), 0, 10000);
        if (ev2.quality > 60 && drf(&st) < .3f && !G.rel[c].worn && !(G.rel[c].flags & 0x100)) { fb_rel_bump(c, 1, 1, 0, 0, 0); }
    }
    G.money_c += *rev_c; G.earned_c += *rev_c; G.sales_count += *sales;
    if (*rev_c > 0) { int x = 2 + (int)(*rev_c / 4000); if (x > 14) x = 14; fb_add_xp(SK_BUSINESS, x); }
    return 1;
}
int fb_open_shop(char *msg, int msz)
{
    const FbVenue *v = fb_venue(); int wd = fb_weekday();
    if (!strcmp(v->id, "bedroom")) { snprintf(msg, msz, "AT HOME YOU SELL TO FRIENDS: GIFT OR OFFER PIECES FROM THE PEOPLE MENU."); return 0; }
    if (!strcmp(v->id, "stall") && !(wd == 5 || wd == 6)) { snprintf(msg, msz, "THE STALL IS OPEN ON SATURDAYS AND SUNDAYS."); return 0; }
    if (G.venue_day[G.venue] == G.day) { snprintf(msg, msz, "YOU ALREADY WORKED THE SHOP TODAY."); return 0; }
    if (G.energy < 12) { snprintf(msg, msz, "TOO TIRED TO WORK THE COUNTER."); return 0; }
    int sales = 0, walk = 0; s32 rev = 0;
    fb_simulate_day(6, 1, &sales, &walk, &rev);
    G.venue_day[G.venue] = G.day;
    fb_spend(360, 18);
    snprintf(msg, msz, "SOLD %d PIECES FOR $%d.%02d (%d WALKED OUT)", sales, rev / 100, rev % 100, walk);
    chapter_check();
    return 1;
}
int fb_job_for_bldg(int bldg)
{
    for (int i = 0; i < FB_JOB_N; i++) if (!strcmp(FB_JOBS[i].shop, FB_BLDGS[bldg].id)) return i;
    return -1;
}
int fb_work_shift(int bldg, char *msg, int msz)
{
    int ji = fb_job_for_bldg(bldg);
    if (ji < 0) { snprintf(msg, msz, "NO WORK HERE."); return 0; }
    const FbJob *j = &FB_JOBS[ji];
    if (G.energy < j->en + 5) { snprintf(msg, msz, "TOO TIRED TO WORK A SHIFT."); return 0; }
    int h = fb_hour(); if (h < 8 || h > 16) { snprintf(msg, msz, "SHIFTS START BETWEEN 8AM AND 4PM."); return 0; }
    int sk = 0; for (int i = 0; i < FB_SK_N; i++) if (!strcmp(FB_SKILLS[i], j->skill)) sk = i;
    int pay = rndi(j->pay * (1 + fb_level(sk) * .06f));
    G.money_c += pay * 100; fb_add_xp(sk, j->xp * 3); fb_spend(j->mins, j->en);
    snprintf(msg, msz, "%s: EARNED $%d.", j->n, pay);
    return 1;
}
static void gen_offer_slot(void)
{
    if (G.noffers >= FB_MAX_OFFERS) return;
    int kinds[FB_COMMKIND_N], nk = 0;
    for (int i = 0; i < FB_COMMKIND_N; i++) {
        const FbCommKind *k = &FB_COMMKINDS[i];
        if (G.rep_c < k->rep * 100) continue;
        if (!strcmp(k->id, "celebrity") && G.chapter < 6) continue;
        kinds[nk++] = i;
    }
    if (!nk) return;
    const FbCommKind *k = &FB_COMMKINDS[kinds[(int)(rf() * nk) % nk]];
    int pool[FB_NPC_N], np = 0;
    for (int i = 0; i < FB_NPC_N; i++) if (k->circles & (1u << FB_NPCS[i].circle)) pool[np++] = i;
    if (!np) return;
    int client = pool[(int)(rf() * np) % np];
    int type = k->type;
    if (type < 0) {
        int cand[FB_TYPE_N], nc = 0, maxt = 1 + G.chapter / 2; if (maxt > 3) maxt = 3;
        for (int i = 0; i < FB_TYPE_N; i++) if (FB_TYPES[i].tier <= maxt && fb_can_make_type(&FB_TYPES[i])) cand[nc++] = i;
        type = nc ? cand[(int)(rf() * nc) % nc] : 0;
    }
    FbOffer *o = &G.offers[G.noffers++];
    memset(o, 0, sizeof *o);
    o->kind = (u8)(k - FB_COMMKINDS); o->client = (u8)client; o->count = k->count; o->type = (u8)type;
    o->minq = (u8)rndi(k->q + rf() * 8);
    o->pay = (u16)rndi(k->b0 + rf() * (k->b1 - k->b0));
    o->due = (u16)(G.day + k->days);
    o->style = FB_NPCS[client].styles[0];
    o->rep = (u8)rndi(2 + k->rep / 8.0f);
    o->live = 1; o->id = ++G.last_offer_id;
    fb_msg("NEW COMMISSION: %s (%s).", k->n, FB_NPCS[client].n);
}
int fb_accept_offer(int i, char *msg, int msz)
{
    if (i < 0 || i >= G.noffers || G.nactive >= FB_MAX_OFFERS) { snprintf(msg, msz, "NO ROOM."); return 0; }
    G.active[G.nactive++] = G.offers[i];
    for (int k = i; k + 1 < G.noffers; k++) G.offers[k] = G.offers[k + 1];
    G.noffers--;
    snprintf(msg, msz, "ACCEPTED: %s", FB_COMMKINDS[G.active[G.nactive - 1].kind].n);
    return 1;
}
void fb_decline_offer(int i)
{
    if (i < 0 || i >= G.noffers) return;
    for (int k = i; k + 1 < G.noffers; k++) G.offers[k] = G.offers[k + 1];
    G.noffers--;
}
int fb_offer_matches(const FbOffer *o)
{
    int c = 0;
    int corp = !strcmp(FB_COMMKINDS[o->kind].id, "corporate");
    for (int i = 0; i < G.ndesigns; i++) {
        FbDesign *d = &G.designs[i];
        if (d->stock < 1 || !d->made_d || d->type != o->type) continue;
        FbEval ev; fb_eval(d, &ev);
        if (ev.quality < o->minq) continue;
        if ((ev.styles & (1u << o->style)) || corp || ev.quality >= o->minq + 12) c += d->stock;
    }
    return c;
}
int fb_deliver_offer(int i, char *msg, int msz)
{
    if (i < 0 || i >= G.nactive) { snprintf(msg, msz, "NO SUCH JOB."); return 0; }
    FbOffer *o = &G.active[i];
    if (fb_offer_matches(o) < o->count) { snprintf(msg, msz, "NEED %d x %s QUALITY %d+ (STYLE %s)", o->count, FB_TYPES[o->type].n, o->minq, o->style < FB_STYLE_N ? FB_STYLES[o->style] : "?"); return 0; }
    int need = o->count, sumQ = 0, sty = 0, corp = !strcmp(FB_COMMKINDS[o->kind].id, "corporate");
    for (int di = 0; di < G.ndesigns && need > 0; di++) {
        FbDesign *d = &G.designs[di];
        if (d->stock < 1 || !d->made_d || d->type != o->type) continue;
        FbEval ev; fb_eval(d, &ev);
        if (ev.quality < o->minq) continue;
        if (!(ev.styles & (1u << o->style)) && !corp && ev.quality < o->minq + 12) continue;
        while (need > 0 && d->stock > 0) { d->stock--; need--; sumQ += ev.quality; if (ev.styles & (1u << o->style)) sty++; }
    }
    float avgQ = sumQ / (float)o->count;
    int late = G.day > o->due;
    int pay = rndi(o->pay * (1 + clampf((avgQ - o->minq) / 100.0f, 0, .35f) + sty / (float)o->count * .1f) * (late ? .6f : 1));
    G.money_c += pay * 100; G.earned_c += pay * 100;
    G.rep_c = (u16)clampf(G.rep_c + o->rep * (late ? 30 : 100), 0, 10000);
    fb_rel_bump(o->client, 0, 6, 6, 4, 0);
    if (!strcmp(FB_COMMKINDS[o->kind].id, "runway") || !strcmp(FB_NPCS[o->client].id, "nicolette")) G.flags |= FB_FLAG_COLLAB;
    G.done_comm++;
    fb_add_xp(SK_BUSINESS, 14); fb_add_xp(SK_SOCIAL, 6);
    for (int k = i; k + 1 < G.nactive; k++) G.active[k] = G.active[k + 1];
    G.nactive--;
    snprintf(msg, msz, "PAID $%d%s", pay, late ? " (LATE)" : "");
    chapter_check();
    return 1;
}
int fb_contest(int design, const char *theme, char *msg, int msz)
{
    if (design < 0 || design >= G.ndesigns) { snprintf(msg, msz, "PICK A DESIGN."); return 0; }
    FbDesign *d = &G.designs[design]; FbEval ev; fb_eval(d, &ev);
    int themeI = style_id(theme);
    u32 st = 0; char k[48]; snprintf(k, sizeof k, "contest%s:%u", theme, G.day); st = fb_hash(k) || 1;
    float mine = ev.quality * .62f + ((ev.styles & (1u << themeI)) ? 18 : 0) + (ev.orig / 100.0f) * 12 + fb_level(SK_DESIGN) * 1.5f + drf(&st) * 6;
    int order[FB_RIVAL_N]; for (int i = 0; i < FB_RIVAL_N; i++) order[i] = i;
    // rivals that match the theme first, then a stable shuffle by the daily rng
    for (int i = 0; i < FB_RIVAL_N; i++) for (int j = i + 1; j < FB_RIVAL_N; j++) {
        const FbRival *a = &FB_RIVALS[order[i]], *b = &FB_RIVALS[order[j]];
        int ta = (a->themes[0] == themeI || a->themes[1] == themeI), tb = (b->themes[0] == themeI || b->themes[1] == themeI);
        if (tb > ta) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    }
    int better = 0; char rnames[3][24]; int nr = 3 < FB_RIVAL_N ? 3 : FB_RIVAL_N;
    for (int i = 0; i < nr; i++) {
        const FbRival *v = &FB_RIVALS[order[i]];
        int tm = (v->themes[0] == themeI || v->themes[1] == themeI);
        float sc = v->skill * 6.4f + 26 + (tm ? 15 : 0) + drf(&st) * 12;
        snprintf(rnames[i], 24, "%s", v->n);
        if (sc > mine) better++;
    }
    int place = 1 + better;
    static const int PRIZE[5] = { 0, 60, 25, 10, 0 };
    static const float REPG[5] = { 0, 4, 2, 1, .3f };
    G.contests++; if (place == 1) G.contest_wins++;
    G.money_c += PRIZE[place] * 100; G.earned_c += PRIZE[place] * 100;
    G.rep_c = (u16)clampf(G.rep_c + REPG[place] * 100, 0, 10000);
    fb_add_xp(SK_DESIGN, 10 - place * 2 < 0 ? 0 : 10 - place * 2);
    fb_spend(180, 10);
    for (int i = 0; i < FB_NPC_N; i++) if (!strcmp(FB_CIRCLES[FB_NPCS[i].circle].id, "artkids") || !strcmp(FB_CIRCLES[FB_NPCS[i].circle].id, "fashionistas")) fb_rel_bump(i, .5f, 0, 0, 0, 0);
    snprintf(msg, msz, "PLACE %d (THEME %s)%s", place, FB_STYLES[themeI], place == 1 ? "! PRIZE $60" : ".");
    chapter_check();
    return place;
}
int fb_attend_event(const FbEvt *e, char *msg, int msz)
{
    int h = fb_hour();
    if (h < e->from || h >= e->to) { snprintf(msg, msz, "IT RUNS %d:00-%d:00.", e->from, e->to); return 0; }
    for (int i = 0; i < FB_NPC_N; i++) if (e->circle < 0 || FB_NPCS[i].circle == e->circle) fb_rel_bump(i, .8f, 0, 0, 1.2f, 0);
    fb_spend(120, 8); fb_add_xp(SK_SOCIAL, 6);
    if (e->circle >= 0) G.circles |= (u8)(1 << e->circle);
    snprintf(msg, msz, "YOU ATTENDED %s AND MINGLED.", e->n);
    chapter_check();
    return 1;
}
int fb_buy_upgrade(int item, char *msg, int msz)
{
    if (item < 0 || item >= FB_UPGRADE_N) return 0;
    const FbUpgrade *u = &FB_UPGRADES[item];
    if (G.home & (1u << item)) { snprintf(msg, msz, "ALREADY OWNED."); return 0; }
    if (u->needs >= 0 && !(G.home & (1u << u->needs))) { snprintf(msg, msz, "NEEDS THE %s FIRST.", FB_UPGRADES[u->needs].n); return 0; }
    if (G.money_c < u->cost * 100) { snprintf(msg, msz, "NEED $%d", u->cost); return 0; }
    G.money_c -= u->cost * 100; G.home |= (u16)(1u << item);
    snprintf(msg, msz, "BOUGHT: %s", u->n);
    return 1;
}
const FbHomeType *fb_home_type(void)
{
    const FbHomeType *best = &FB_HOMETYPES[0];
    for (int i = 0; i < FB_HOMETYPE_N; i++) if (FB_HOMETYPES[i].req < 0 || (G.home & (1u << FB_HOMETYPES[i].req))) best = &FB_HOMETYPES[i];
    return best;
}
int fb_host(int *npcs, int n, char *msg, int msz)
{
    const FbHomeType *h = fb_home_type();
    int guests[8], ng = 0;
    for (int i = 0; i < n && ng < 8; i++) { int id = npcs[i], dup = 0; for (int k = 0; k < ng; k++) if (guests[k] == id) dup = 1; if (!dup && id >= 0 && id < FB_NPC_N) guests[ng++] = id; }
    if (ng < 2) { snprintf(msg, msz, "INVITE AT LEAST TWO PEOPLE."); return 0; }
    if (ng > h->cap) { snprintf(msg, msz, "YOUR %s FITS %d GUESTS.", h->n, h->cap); return 0; }
    if (G.last_host && G.day - G.last_host < 3) { snprintf(msg, msz, "GIVE IT A FEW DAYS BEFORE HOSTING AGAIN."); return 0; }
    int met = 0; for (int i = 0; i < ng; i++) if (G.rel[guests[i]].met) met++;
    if (met < 2) { snprintf(msg, msz, "YOU NEED TO KNOW AT LEAST TWO OF THEM (SAY HELLO FIRST)."); return 0; }
    int cost = 12 * ng; if (G.money_c < cost * 100) { snprintf(msg, msz, "SNACKS AND SUPPLIES COST $%d.", cost); return 0; }
    if (G.energy < 20) { snprintf(msg, msz, "TOO TIRED TO HOST."); return 0; }
    G.money_c -= cost * 100; fb_spend(150, 18);
    u8 circles = 0; int clashes = 0;
    for (int i = 0; i < ng; i++) {
        int id = guests[i]; circles |= (u8)(1 << FB_NPCS[id].circle);
        fb_rel_bump(id, 2, 4, 1.5f, 5, 0);
        // links: two met people who are far apart still mix; keep a simple rival count from circle pairs
        for (int k = i + 1; k < ng; k++) { int o = guests[k]; if (FB_NPCS[o].circle != FB_NPCS[id].circle && (i + k) % 7 == 0 && (id + o) % 5 == 0) clashes++; }
    }
    int nc = 0; for (int i = 0; i < 8; i++) if (circles & (1 << i)) nc++;
    float mix = nc >= 3 ? 3 : nc == 2 ? 1.5f : 0;
    G.rep_c = (u16)clampf(G.rep_c + mix * 30, 0, 10000);
    fb_add_xp(SK_SOCIAL, 8 + nc * 2); G.gatherings++; G.last_host = G.day; G.circles |= circles;
    snprintf(msg, msz, "YOU HOSTED %d GUESTS FROM %d CIRCLE%s%s.", ng, nc, nc > 1 ? "S" : "", clashes ? " (SOME TENSION BETWEEN OLD RIVALS)" : "");
    chapter_check();
    return 1;
}
int fb_rival_collab(int rival, char *msg, int msz)
{
    if (rival < 0 || rival >= FB_RIVAL_N) { snprintf(msg, msz, "UNKNOWN RIVAL."); return 0; }
    const FbRival *rv = &FB_RIVALS[rival];
    if (G.contests < 1) { snprintf(msg, msz, "MEET THEM IN A CONTEST FIRST."); return 0; }
    if (fb_level(SK_DESIGN) < 3) { snprintf(msg, msz, "REACH DESIGN LEVEL 3 FIRST."); return 0; }
    if (G.energy < 25) { snprintf(msg, msz, "TOO TIRED."); return 0; }
    if (G.rival_last[rival] && G.day - G.rival_last[rival] < 5) { snprintf(msg, msz, "THEY NEED A FEW DAYS."); return 0; }
    int sig = fb_signature_style();
    int match = (sig >= 0 && (rv->themes[0] == sig || rv->themes[1] == sig)) ? 1 : 0;
    G.rival_respect[rival] = (u8)(G.rival_respect[rival] + 2 + match + (G.contest_wins ? 1 : 0));
    G.rival_last[rival] = G.day; G.rivals_met = (u8)(G.rivals_met | (1 << rival));
    if (G.rival_respect[rival] >= 6) {
        G.rival_respect[rival] = 0;
        int pay = rndi(80 + rv->skill * 20);
        G.money_c += pay * 100; G.earned_c += pay * 100;
        G.rep_c = (u16)clampf(G.rep_c + 300, 0, 10000);
        G.flags |= FB_FLAG_COLLAB;
        fb_add_xp(SK_DESIGN, 18);
        snprintf(msg, msz, "YOU AND %s RELEASED A JOINT PIECE. EARNED $%d AND A BETTER REPUTATION.", rv->n, pay);
    } else snprintf(msg, msz, "%s WARMS UP TO YOU (RESPECT %d/6).", rv->n, G.rival_respect[rival]);
    fb_spend(240, 25);
    chapter_check();
    return 1;
}

// ---------------------------------------------------------------- events
int fb_events_today(FbEvt *out, int max)
{
    int n = 0, wd = fb_weekday(), season = fb_season(), dom = fb_dom();
    for (int i = 0; i < FB_WEEKLY_N && n < max; i++) {
        const FbWeekly *e = &FB_WEEKLY[i];
        if (e->wd != wd) continue;
        out[n].n = e->n; out[n].kind = (u8)evt_kind_code(e->kind); out[n].from = e->from; out[n].to = e->to; out[n].circle = e->circle; out[n].weekly = 1; out[n].at = e->at; out[n].theme = 0; out[n].idx = (u8)i; n++;
    }
    for (int i = 0; i < FB_SEASONAL_N && n < max; i++) {
        const FbSeasonal *e = &FB_SEASONAL[i];
        if (e->season != season || e->day != dom) continue;
        out[n].n = e->n; out[n].kind = (u8)evt_kind_code(e->kind); out[n].from = 10; out[n].to = 18; out[n].circle = -1; out[n].weekly = 0;
        out[n].at = evt_kind_code(e->kind) == 4 ? "hall" : "market"; out[n].theme = e->theme; out[n].idx = (u8)i; n++;
    }
    if ((G.flags & FB_FLAG_EXHIBIT) && wd == 5 && n < max) {
        out[n].n = "EXHIBITION"; out[n].kind = 7; out[n].from = 12; out[n].to = 18; out[n].circle = -1; out[n].weekly = 0; out[n].at = "gallery"; out[n].theme = 0; out[n].idx = 0; n++;
    }
    return n;
}

// ---------------------------------------------------------------- story, endings and home
int fb_signature_style(void)
{
    int best = -1;
    for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (G.style_xp[s] >= 5 && (best < 0 || G.style_xp[s] > G.style_xp[best])) best = s;
    return best;
}
int fb_friends_at(int stage)
{
    int c = 0; for (int i = 0; i < FB_NPC_N; i++) if (G.rel[i].stage >= stage) c++;
    return c;
}
int fb_collection_style(void)
{
    int cnt[24]; for (int i = 0; i < 24; i++) cnt[i] = 0;
    for (int d = 0; d < G.ndesigns; d++) {
        if (!G.designs[d].made_d) continue;
        FbEval ev; fb_eval(&G.designs[d], &ev);
        for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (ev.styles & (1u << s)) cnt[s]++;
    }
    int best = -1;
    for (int s = 0; s < FB_STYLE_N && s < 24; s++) if (cnt[s] >= 5 && (best < 0 || cnt[s] > cnt[best])) best = s;
    return best;
}
static int chapter_done(int ch)
{
    switch (ch) {
    case 0: return G.gifts >= 1 && (maya_idx >= 0 ? G.rel[maya_idx].stage : 0) >= 1;
    case 1: { u8 m = 0; for (int i = 0; i < FB_NPC_N; i++) if (G.rel[i].stage >= 2) m |= (u8)(1 << FB_NPCS[i].circle); int c = 0; for (int i = 0; i < 8; i++) if (m & (1 << i)) c++; return c >= 2; }
    case 2: return fb_signature_style() >= 0 && G.contests >= 1;
    case 3: return G.earned_c >= 30000 && G.venue != 0;
    case 4: return G.done_comm >= 1 && G.rep_c >= 3500;
    case 5: return fb_venue()->stage >= 4 && fb_friends_at(3) >= 3;
    case 6: return (G.flags & FB_FLAG_COLLAB) && fb_collection_style() >= 0 && G.rep_c >= 6000;
    case 7: return G.exhibitions >= 1;
    }
    return 0;
}
void fb_ending_compute(void)
{
    const FbVenue *v = fb_venue();
    int st = v->stage;
    float avg = 0; for (int i = 0; i < FB_NPC_N; i++) avg += G.rel[i].score; avg /= FB_NPC_N;
    int circles = 0; for (int i = 0; i < 8; i++) if (G.circles & (1 << i)) circles++;
    int sig = fb_signature_style(), friends = fb_friends_at(4);
    float sc[8];
    sc[0] = 30 + (st == 4 ? 35 : 0) + avg * .4f;
    sc[1] = ((G.flags & FB_FLAG_COLLAB) ? 30 : 0) + fb_level(SK_DESIGN) * 6 + G.done_comm;
    sc[2] = st * 12 + G.earned_c / 80000.0f;
    sc[3] = G.exhibitions * 15 + fb_level(SK_DESIGN) * 5 + ((sig >= 0 && (!strcmp(FB_STYLES[sig], "artistic") || !strcmp(FB_STYLES[sig], "abstract") || !strcmp(FB_STYLES[sig], "industrial"))) ? 20 : 0);
    sc[4] = G.gifts * 1.2f + friends * 6;
    sc[5] = G.rare_used * .8f + fb_level(SK_GEMOLOGY) * 8;
    sc[6] = circles * 8 + avg * .6f + fb_level(SK_SOCIAL) * 5;
    sc[7] = 25 + (st <= 3 ? 25 : 0) + fb_level(SK_BEADING) * 4;
    int best = 0; for (int i = 1; i < 8; i++) if (sc[i] > sc[best]) best = i;
    G.ending = (u8)best;
}
static void chapter_check(void)
{
    int changed = 0;
    while (G.chapter < 8 && chapter_done(G.chapter)) {
        fb_msg("CHAPTER %d COMPLETE: %s!", G.chapter + 1, FB_CHAPTERS[G.chapter].n);
        G.chapter++; changed = 1;
        if (G.chapter == 7) G.flags |= FB_FLAG_EXHIBIT;
        if (G.chapter == 8) { fb_ending_compute(); fb_msg("ENDING: %s - %s", FB_ENDINGS[G.ending].n, FB_ENDINGS[G.ending].about); }
    }
    if (changed) G.flags |= FB_FLAG_SHOW_ENDING;
}
void fb_check_story(void) { chapter_check(); }
int fb_exhibit(char *msg, int msz)
{
    int cs = fb_collection_style();
    if (G.chapter < 7) { snprintf(msg, msz, "NOT READY FOR AN EXHIBITION YET."); return 0; }
    if (cs < 0) { snprintf(msg, msz, "YOU NEED A COLLECTION: 5 PIECES IN ONE STYLE."); return 0; }
    G.exhibitions++; G.collections++;
    G.rep_c = (u16)clampf(G.rep_c + 600, 0, 10000);
    fb_spend(240, 12);
    snprintf(msg, msz, "EXHIBITION COMPLETE: %s COLLECTION.", FB_STYLES[cs]);
    chapter_check();
    return 1;
}

// ---------------------------------------------------------------- layout probes for the headless test bot (ds/tools/fb_bot.py)
// The compiler computes these offsets, so the bot never has to guess the FbState layout.
#include <stddef.h>
__attribute__((used, retain)) const unsigned fb_off_G[] = {
    offsetof(FbState, day), offsetof(FbState, min), offsetof(FbState, money_c), offsetof(FbState, earned_c), offsetof(FbState, rep_c),
    offsetof(FbState, energy), offsetof(FbState, chapter), offsetof(FbState, venue), offsetof(FbState, trend), offsetof(FbState, district),
    offsetof(FbState, ending), offsetof(FbState, discovered), offsetof(FbState, circles), offsetof(FbState, xp), offsetof(FbState, hero_name),
    offsetof(FbState, px), offsetof(FbState, inv), offsetof(FbState, designs), offsetof(FbState, ndesigns), offsetof(FbState, next_design),
    offsetof(FbState, rel), offsetof(FbState, learned), offsetof(FbState, prices), offsetof(FbState, done_comm), offsetof(FbState, venue_day),
    offsetof(FbState, style_xp), offsetof(FbState, offers), offsetof(FbState, active), offsetof(FbState, noffers), offsetof(FbState, home),
    offsetof(FbState, nstaff), offsetof(FbState, flags), offsetof(FbState, rivals_met), offsetof(FbState, rival_respect), offsetof(FbState, msg)
};
__attribute__((used, retain)) const unsigned fb_sz[] = { sizeof(FbState), sizeof(FbDesign), sizeof(FbRel), sizeof(FbOffer), sizeof(FbComp), sizeof(FbType), sizeof(FbNpc), sizeof(FbBldg), sizeof(FbStock), sizeof(FbEvt) };

__attribute__((used, retain)) void fb_refresh_hero_look(void) { fb_player_look_refresh(); }

// ---------------------------------------------------------------- FB-3 score parity probe
// 20 fixed designs evaluated with a fresh game state; ds/tools/fb_bot.py reads these and ds/tests/test_friendship.js
// computes the same 20 with nrlife.js eval(). Same numbers = the C port scores like the JS reference.
u8 fb_dbg_q[20]; u16 fb_dbg_fair[20]; u16 fb_dbg_labor[20]; char fb_dbg_pat[20][20];
// debug self-test (headless harness): prepare eight game states that each satisfy one ending's strongest
// score terms, run fb_ending_compute() on each and record which ending came out. fb_dbg_end[0..7] = ending
// computed for ending i, fb_dbg_end[8] = how many came out unique/expected.
u8 fb_dbg_end[9];
static void end_case_setup(int e)
{
    memset(&G, 0, sizeof G); G.ending = 255; G.venue = 0;
    for (int i = 0; i < FB_NPC_N; i++) { G.rel[i].stage = 0; G.rel[i].score = 0; }
    switch (e) {
    case 0:   // community: designer-level shop (stage 4 venue) + everyone loves you a little
        for (int i = 0; i < FB_VENUE_N; i++) if (FB_VENUES[i].stage == 4) G.venue = (u8)i;
        for (int i = 0; i < FB_NPC_N; i++) G.rel[i].score = 100;
        break;
    case 1:   // fashion: collab flag + design level 5
        G.flags |= FB_FLAG_COLLAB; G.xp[SK_DESIGN] = 18 * 5 * 5;
        break;
    case 2:   // mogul: stage 4 venue + big earnings
        for (int i = 0; i < FB_VENUE_N; i++) if (FB_VENUES[i].stage == 4) G.venue = (u8)i;
        G.earned_c = 8000000;
        break;
    case 3:   // visionary: exhibitions + design level 5
        G.exhibitions = 10; G.xp[SK_DESIGN] = 18 * 5 * 5;
        break;
    case 4:   // friendship: lots of gifts + close friends
        G.gifts = 100; for (int i = 0; i < FB_NPC_N; i++) { G.rel[i].stage = 4; G.rel[i].score = 50; }
        break;
    case 5:   // collector: rare materials + gemology level 5
        G.rare_used = 100; G.xp[SK_GEMOLOGY] = 18 * 5 * 5;
        break;
    case 6:   // butterfly: all circles + everyone at 100 + social level 5
        G.circles = 0xFF; for (int i = 0; i < FB_NPC_N; i++) G.rel[i].score = 100; G.xp[SK_SOCIAL] = 18 * 5 * 5;
        break;
    default:  // indie: small venue (stage <= 3) + beading level 5
        G.venue = 0; G.xp[SK_BEADING] = 18 * 5 * 5;
        break;
    }
}
void fb_dbg_ending_test(void)
{
    static FbState backup;
    memcpy(&backup, &G, sizeof backup);
    int ok = 0;
    for (int e = 0; e < 8; e++) {
        end_case_setup(e);
        fb_ending_compute();
        fb_dbg_end[e] = G.ending;
        if (G.ending == e) ok++;
    }
    fb_dbg_end[8] = (u8)ok;
    memcpy(&G, &backup, sizeof backup);
}

void fb_dbg_score_test(void)
{
    static const char *const TIDS[20] = { "friend", "beaded", "anklet", "necklace", "keychain", "charm", "layered", "earrings", "ring", "wirestone", "namejewel", "mixed", "silver", "goldpiece", "gemset", "luxbrace", "designer", "resin", "phone", "customcut" };
    static const char *const POOL[12] = { "plastic_pink", "plastic_white", "plastic_sky", "glass_yellow", "glass_teal", "wood_brown", "clay_red", "letter_M", "letter_A", "letter_Y", "pony_purple", "faceted_teal" };
    int pool[12]; for (int i = 0; i < 12; i++) pool[i] = comp_by_id(POOL[i]);
    int save_nd = G.ndesigns; u8 save_ch = G.chapter; u16 save_rep = G.rep_c;
    G.ndesigns = 0; G.chapter = 0; G.rep_c = 0;
    for (int k = 0; k < 20; k++) {
        FbDesign d; memset(&d, 0, sizeof d);
        const FbType *t = &FB_TYPES[fb_type_find(TIDS[k])];
        d.type = (u8)(t - FB_TYPES);
        d.len = (u8)clampi((t->s0 + t->s1 + 1) / 2, 3, FB_MAX_SLOTS);
        memset(d.slots, 255, sizeof d.slots);
        for (int i = 0; i < d.len; i++) {
            int a = k % 12, b = (k + 3) % 12;
            if (k % 4 == 0) d.slots[i] = (u8)pool[(i & 1) ? b : a];
            else if (k % 4 == 1) d.slots[i] = (u8)pool[(k + i) % 12];
            else if (k % 4 == 2) d.slots[i] = (u8)pool[i < 3 ? 7 + i : (k + i) % 12];
            else d.slots[i] = (u8)pool[(k + (i < d.len / 2 ? i : d.len - 1 - i)) % 12];
        }
        d.cord = (u16)comp_by_id("cotton_pink"); d.clasp = (u8)(k % FB_CLASP_N);
        FbEval ev; fb_eval(&d, &ev);
        fb_dbg_q[k] = ev.quality; fb_dbg_fair[k] = ev.fair_c; fb_dbg_labor[k] = ev.labor;
        snprintf(fb_dbg_pat[k], 20, "%s", ev.pat);
    }
    G.ndesigns = save_nd; G.chapter = save_ch; G.rep_c = save_rep;
    fb_dbg_ending_test();
}

// ---------------------------------------------------------------- new game
static int col_id(const char *n) { for (int i = 0; i < FB_COLOR_N; i++) if (!strcmp(FB_COLORS[i].n, n)) return i; return 0; }
extern const unsigned fb_off_G[], fb_sz[];
void fb_game_new(void)
{
    asm volatile("" :: "r"(fb_off_G), "r"(fb_sz));   // keep the layout probes in the ELF for the headless test bot
    memset(&G, 0, sizeof G);
    rs = 7;
    G.day = 1; G.min = 8 * 60; G.money_c = 6000; G.energy = 100; G.chapter = 0; G.venue = 0;
    G.trend = style_id("colorful"); G.district = 0; G.ending = 255; G.discovered = 1;
    G.hero_skin = 1; G.hero_hair = HAIR_WAVY; G.hero_hairc = 2; G.hero_eyes = 0; G.hero_makeup = MK_NATURAL;
    G.hero_nails = 2; G.hero_earrings = 1; G.hero_glasses = 0; G.hero_outfit = OUT_DRESS; G.hero_build = 0; G.hero_height = 2;
    G.hero_shirt = col_id("pink"); G.hero_pants = col_id("indigo"); G.hero_shoes = col_id("white");
    snprintf(G.hero_name, sizeof G.hero_name, "AVERY");
    for (int i = 0; i < FB_NPC_N; i++) { G.rel[i].stage = 0; G.rel[i].flags = 0; }
    for (int i = 0; i < FB_START_INV_N; i++) G.inv[FB_START_INV[i][0]] = FB_START_INV[i][1];
    for (int i = 0; i < FB_COMP_N; i++) G.shop_used[i] = 0;
    G.px = 0; G.pz = 8.2f; G.yaw = 180;
    maya_idx = -1; nicolette_idx = -1;
    for (int i = 0; i < FB_NPC_N; i++) { if (!strcmp(FB_NPCS[i].id, "maya")) maya_idx = i; if (!strcmp(FB_NPCS[i].id, "nicolette")) nicolette_idx = i; }
    fb_dbg_score_test();
    memset(G.learned, 0, sizeof G.learned);
    for (int i = 0; i < FB_SK_N; i++) G.xp[i] = 0;
    fb_clock_min = G.min; fb_day_no = G.day;
    fb_msg("WELCOME TO FRIENDSHIP SQUARE. MEET MAYA AT THE PARK CORNER!");
}
