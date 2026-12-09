// sporegame.h - COSMOS KEEPER Stages II-V: CREATURE, TRIBE, CIVILIZATION, SPACE on the DS.
// Included by main.c beside cellgame.h. The rules are in spore.c (host-tested); this file draws the
// 3D-looking world on the top screen and the touch map / conversation on the bottom one.
// Stage data is the SPOR section of the data block (kit/nrspore.js), never compiled-in text.
#include "spore.h"
#include "evolve.h"

static SporeGame sgame;
static int spore_havesave, spore_msg_t, spore_shake;
static char spore_msg[40];

typedef struct { u8 skyA[3], skyB[3], ground[3], ground2[3], accent[3]; } STheme;
static const STheme SPORE_THEMES[4] = {
    { { 11, 20, 27 }, { 26, 29, 27 }, { 9, 17, 9 }, { 12, 19, 10 }, { 25, 23, 16 } },   /* forest */
    { { 30, 22, 11 }, { 31, 28, 19 }, { 23, 18, 10 }, { 25, 21, 12 }, { 18, 11, 6 } },  /* savanna */
    { { 8, 13, 20 }, { 24, 26, 28 }, { 12, 13, 14 }, { 15, 15, 16 }, { 25, 23, 15 } },  /* city */
    { { 1, 1, 3 }, { 5, 4, 9 }, { 6, 6, 9 }, { 9, 8, 12 }, { 16, 26, 28 } }             /* space */
};
static const char *const SPORE_STAGE_WORD[4] = { "CREATURE", "TRIBE", "CIVILIZATION", "SPACE" };
static const char *const SPORE_GOAL_WORD[4] = { "ALLIES", "ALLIED TRIBES", "PACTS", "CONTACTS" };

static const SporeStage *sst(void) { return spore_stage_at(&sworld, &sgame); }
static const SporePlace *shere(void) { return spore_here(&sworld, &sgame); }
static const SporeContact *stalkat(void) { const SporeStage *st = sst(); return st && sgame.talk < st->ncontacts ? &st->contact[sgame.talk] : 0; }
static u16 sp_col(const u8 *c) { return RGB(c[0] >> 3, c[1] >> 3, c[2] >> 3); }
static int spx(const SporePlace *p) { return 8 + (p->x * 240) / 100; }
static int spy(const SporePlace *p) { return 30 + (p->y * 118) / 100; }
static void ssay(const char *m) { if (!m) return; strncpy(spore_msg, m, 39); spore_msg[39] = 0; spore_msg_t = 120; }
static void sline(int x0, int y0, int x1, int y1, u16 c)
{
    int dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    int i;
    if (n < 1) { px(x0, y0, c); return; }
    for (i = 0; i <= n; i++) px(x0 + dx * i / n, y0 + dy * i / n, c);
}
static int sagoal(void) { const SporeStage *st = sst(); return st ? st->goal : 0; }
static int saillies(void) { return spore_progress(&sworld, &sgame); }

/* Stage II has its own slot beside Stage I's .sav: the two records have different sizes and a cleared cell
   must not be lost when Stage I writes its 48-byte record. */
static void spore_slot(char *out, int cap)
{
    int n;
    char *dot;
    if (!out || cap < 6) return;
    out[0] = 0;
    for (n = 0; csave[n] && n < cap - 1; n++) out[n] = csave[n];
    out[n] = 0;
    dot = strrchr(out, '.');
    if (dot && dot != out) { dot[1] = 's'; dot[2] = 'p'; dot[3] = '2'; dot[4] = 0; }
    else if (n + 4 < cap) strcat(out, ".sp2");
}
static void spore_save(void)
{
    uint8_t r[SPORE_SAVE_SIZE];
    char slot[128];
    FILE *f;
    if (!csaveok || !csave[0]) return;
    if (!spore_save_record(r, &sworld, &sgame)) return;
    spore_slot(slot, sizeof slot); if (!slot[0]) return;
    f = fopen(slot, "wb"); if (!f) return;
    fwrite(r, 1, SPORE_SAVE_SIZE, f); fclose(f);
}
static void spore_load(void)
{
    uint8_t r[SPORE_SAVE_SIZE];
    char slot[128];
    FILE *f;
    int got;
    spore_reset(&sworld, &sgame, 0); spore_havesave = 0; spore_msg_t = 0;
    if (!csaveok || !csave[0]) return;
    spore_slot(slot, sizeof slot); if (!slot[0]) return;
    f = fopen(slot, "rb"); if (!f) return;
    got = (int)fread(r, 1, SPORE_SAVE_SIZE, f); fclose(f);
    if (got == SPORE_SAVE_SIZE && spore_load_record(r, &sworld, &sgame)) spore_havesave = 1;
}

/* Called by the Stage I ending: the cell you cleared becomes the creature you play. */
static void spore_begin_from_cell(void)
{
    SporeLook look;
    evolve_from_cell(&ccfg.build, ccfg.mode, &look);
    if (!spore_havesave) spore_reset(&sworld, &sgame, 0);   /* a Stage II run already in progress keeps its progress */
    spore_carry_look(&sgame, &look);
    spore_havesave = 1;
    spore_on = 1; cell_on = 0; scr = S_PLAY;
    ssay("STAGE II  CREATURE");
    spore_save();
    beep(900, 1300);
}
static void spore_resume(void) { spore_on = 1; cell_on = 0; scr = S_PLAY; }
static void spore_new(void)
{
    spore_reset(&sworld, &sgame, 0);
    ssay("TAP A CONNECTED PLACE TO TRAVEL");
    spore_save();
}

/* ---- a body drawn from the stage's shape, so a quadruped, a brute, a biped and a bird read differently */
static void spore_body(int x, int y, int body, u16 col, int face)
{
    u16 dk = mix(col, C_BG, 1, 3), lt = mix(col, C_WHITE, 1, 4);
    if (body == 2)                                   /* quadruped */
    {
        disc(x, y - 2, 7, col); rect(x - 9, y + 3, 4, 7, dk); rect(x - 1, y + 4, 4, 6, dk);
        rect(x + 8, y + 3, 4, 7, dk); rect(x + 15, y + 2, 4, 8, dk);
        rect(x + 4, y - 4, 10, 3, dk); px(x + 13, y - 5, lt); px(x + 8, y - 8, col);
        if (face) { px(x + 14, y - 6, C_WHITE); px(x + 15, y - 6, C_BG); }
    }
    else if (body == 1)                              /* brute */
    {
        disc(x, y + 2, 11, col); disc(x + 1, y - 9, 6, col); rect(x - 7, y - 3, 16, 4, dk);
        rect(x - 10, y - 8, 5, 8, dk); rect(x + 10, y - 8, 5, 8, dk);
        rect(x - 7, y + 8, 5, 8, dk); rect(x + 6, y + 8, 5, 8, dk);
        if (face) { px(x + 4, y - 10, C_WHITE); px(x + 7, y - 10, C_WHITE); }
    }
    else if (body == 3)                              /* bird */
    {
        disc(x, y - 1, 6, col); disc(x - 7, y - 4, 4, dk); disc(x + 7, y - 4, 4, dk);
        rect(x - 2, y + 4, 2, 7, dk); rect(x + 2, y + 4, 2, 7, dk);
        if (face) { rect(x + 7, y - 2, 5, 2, C_GOLD); px(x + 5, y - 3, C_WHITE); }
        px(x, y - 9, lt);
    }
    else                                             /* biped */
    {
        disc(x, y + 3, 8, col); disc(x, y - 8, 6, col);
        rect(x - 6, y - 6, 3, 9, dk); rect(x + 6, y - 6, 3, 9, dk);
        rect(x - 5, y + 9, 3, 8, dk); rect(x + 4, y + 9, 3, 8, dk);
        if (face) { px(x - 2, y - 9, C_WHITE); px(x + 2, y - 9, C_WHITE); }
    }
}

/* a handful of landmarks per theme, seeded by the place so a place looks the same every time */
static void spore_props(int theme, int seed)
{
    unsigned s = (unsigned)seed * 2654435761u + 12345u;
    int i;
    for (i = 0; i < 7; i++)
    {
        int x = 14 + (int)((s = s * 1664525u + 1013904223u) >> 24) * 232 / 255;
        int z = 40 + i * 20 + (int)((s = s * 1664525u + 1013904223u) >> 24) % 12;
        if (theme == 0)
        {
            rect(x, z - 26, 2, 26, RGB(6, 4, 2));
            disc(x, z - 30, 9 + i % 3, RGB(4, 12, 6)); disc(x + 5, z - 36, 5, RGB(6, 16, 8));
        }
        else if (theme == 1)
        {
            rect(x, z - 24, 2, 24, RGB(10, 6, 3));
            rect(x - 12, z - 26, 26, 3, RGB(12, 15, 5)); disc(x - 4, z - 30, 5, RGB(14, 17, 6));
        }
        else if (theme == 2)
        {
            int h = 12 + (i * 7) % 26;
            rect(x, z - h, 10, h, RGB(11, 12, 14)); rect(x + 2, z - h + 3, 2, 2, C_GOLD);
        }
        else
        {
            if (i & 1) disc(x, 20 + (i * 13) % 70, 1, C_WHITE);
            else { disc(x, z - 18, 4 + i % 3, RGB(9, 11, 18)); ring(x, z - 18, 5 + i % 3, RGB(14, 16, 24)); }
        }
    }
}


/* backdrop layers behind the props: sun/moon, clouds or stars, far hills or a skyline, ground texture, so no stage is a flat band */
static void spore_backdrop(int theme, int seed)
{
    unsigned s = (unsigned)seed * 2246822519u + 99u;
    int i, x, h;
    if (theme == 3)
    {
        for (i = 0; i < 46; i++) { x = (int)((s = s * 1664525u + 1013904223u) >> 24); h = (int)((s = s * 1664525u + 1013904223u) >> 24) * 112 / 255; px(x, 22 + h, i % 5 == 0 ? C_WHITE : RGB(18, 20, 26)); }
        disc(196, 52, 22, RGB(7, 9, 20)); disc(190, 47, 18, RGB(10, 13, 26)); ring(196, 52, 26, RGB(14, 18, 30)); rect(166, 51, 60, 1, RGB(13, 16, 28));
        disc(44, 40, 6, RGB(20, 12, 8));
    }
    else
    {
        int sunx = 40 + (seed & 127) + (theme == 2 ? 20 : 0);
        disc(sunx, 44, 13, theme == 0 ? RGB(14, 22, 20) : theme == 1 ? RGB(31, 24, 8) : RGB(26, 24, 18));
        disc(sunx, 44, 9, theme == 0 ? RGB(18, 28, 26) : theme == 1 ? RGB(31, 29, 14) : RGB(30, 28, 22));
        for (i = 0; i < 3; i++) { x = 10 + (int)((s = s * 1664525u + 1013904223u) >> 24) * 200 / 255; h = 26 + i * 17;
            rect(x, h, 34, 4, mix(sp_col(SPORE_THEMES[theme].skyB), C_WHITE, 1, 3)); rect(x + 6, h - 3, 20, 4, mix(sp_col(SPORE_THEMES[theme].skyB), C_WHITE, 1, 3)); }
    }
    if (theme == 2)
    {
        for (x = 0; x < 256; x += 14) { h = 22 + (int)((s = s * 1664525u + 1013904223u) >> 24) % 46; rect(x, 120 - h, 13, h, RGB(3, 5, 9));
            for (i = 0; i < h / 7; i++) { if ((s = s * 1664525u + 1013904223u) >> 29 > 2) rect(x + 2 + (i & 1) * 5, 124 - h + i * 7, 3, 3, RGB(28, 25, 8)); } }
    }
    else
    {
        for (x = 0; x < 256; x += 2) { h = 14 + (int)(8.0 * ((x * 37 + seed) % 29) / 29.0) + (x % 90 < 45 ? x % 45 / 4 : (90 - x % 90) / 4); if (theme == 3) h = h / 2;
            rect(x, 120 - h, 2, h, mix(sp_col(SPORE_THEMES[theme].skyB), sp_col(SPORE_THEMES[theme].ground), 2, 3)); }
    }
    for (i = 0; i < 60; i++) { x = (int)((s = s * 1664525u + 1013904223u) >> 24); h = 124 + (int)((s = s * 1664525u + 1013904223u) >> 24) % 66;
        rect(x, h, 1 + i % 3, 1, mix(sp_col(SPORE_THEMES[theme].ground2), C_WHITE, 1, 5)); }
    rect(0, 120, 256, 1, mix(sp_col(SPORE_THEMES[theme].ground), C_WHITE, 1, 3));
}

static void spore_draw_top(void)
{
    const SporeStage *st = sst();
    const SporePlace *here;
    const STheme *th;
    int theme, seed, i;
    if (!st) return;
    here = shere(); theme = st->theme < 4 ? st->theme : 0; th = &SPORE_THEMES[theme];
    seed = 7;
    if (here) for (i = 0; here->name[i]; i++) seed = seed * 31 + here->name[i];
    grad(0, 120, sp_col(th->skyA), sp_col(th->skyB));
    rect(0, 120, 256, 72, sp_col(th->ground));
    rect(0, 152, 256, 40, sp_col(th->ground2));
    spore_backdrop(theme, seed);
    spore_props(theme, seed);
    if (sgame.mode == SPORE_MODE_TALK)
    {
        const SporeContact *c = stalkat();
        rect(112, 150, 34, 3, RGB(1, 2, 3));
        if (c) spore_body(128, 132, c->body, sp_col(c->color), 1);
    }
    else
    {
        u16 pc = sp_col(sgame.look.color);
        rect(92, 148, 28, 3, RGB(1, 2, 3)); rect(160, 150, 30, 3, RGB(1, 2, 3));
        spore_body(104, 130, sgame.look.body, pc, 0);
        if (spore_contact_here(&sworld, &sgame)) { const SporeContact *c = spore_contact_here(&sworld, &sgame); spore_body(170, 132, c->body, sp_col(c->color), 1); }
    }
    /* HUD */
    rect(0, 0, 256, 20, RGB(1, 3, 6));
    text(4, 2, st->name, C_GOLD);
    text(4, 11, sgame.look.name, C_WHITE);
    { char a[24]; sprintf(a, "%d/%d %s", saillies(), sagoal(), SPORE_GOAL_WORD[sgame.stage]); text(248 - (int)strlen(a) * 8, 2, a, C_GOLD); }
    { char a[24]; sprintf(a, "AT %.10s", here ? here->name : ""); text(248 - (int)strlen(a) * 8, 11, a, C_ACC); }
    if (sgame.mode == SPORE_MODE_TALK)
    {
        const SporeContact *c = stalkat();
        if (c)
        {
            const u8 *cc = c->color;
            rect(0, 168, 256, 24, RGB(1, 3, 6));
            text(4, 171, c->name, sp_col(cc));
            text(4, 181, c->species, C_GREY);
            { char a[20]; int tr = sgame.trust[sgame.stage][sgame.talk]; sprintf(a, sgame.ally[sgame.stage][sgame.talk] ? "ALLY" : "TRUST %d", sgame.ally[sgame.stage][sgame.talk] ? 0 : tr);
              text(248 - (int)strlen(a) * 8, 171, a, sgame.ally[sgame.stage][sgame.talk] ? C_GRN : C_GOLD); }
            rect(150, 182, 98, 4, C_BTN);
            { int tr = sgame.trust[sgame.stage][sgame.talk]; if (tr < 0) tr = 0; if (tr > 100) tr = 100; rect(150, 182, 98 * tr / 100, 4, C_GRN); }
        }
    }
    else if (spore_msg_t) textc(128, 181, spore_msg, C_GOLD);
    if (spore_shake > 0) spore_shake--;
}

static void spore_map(void)
{
    const SporeStage *st = sst();
    int i, k;
    if (!st) return;
    grad(0, 192, RGB(2, 5, 9), RGB(4, 8, 12));
    rect(0, 0, 256, 20, RGB(1, 3, 6));
    text(4, 2, "MAP", C_GOLD);
    { char a[32]; sprintf(a, "%s %d/%d", SPORE_GOAL_WORD[sgame.stage], saillies(), sagoal()); text(248 - (int)strlen(a) * 8, 2, a, C_WHITE); }
    for (i = 0; i < st->nplaces; i++)
    {
        const SporePlace *a = &st->place[i];
        for (k = 0; k < a->nlinks; k++)
        {
            const SporePlace *b = &st->place[a->links[k]];
            int on = i == sgame.node[sgame.stage];
            sline(spx(a), spy(a), spx(b), spy(b), on ? C_GOLD : RGB(4, 9, 10));
        }
    }
    for (i = 0; i < st->nplaces; i++)
    {
        const SporePlace *a = &st->place[i];
        int x = spx(a), y = spy(a), here = i == sgame.node[sgame.stage];
        int locked = a->locked && !sgame.unlocked[sgame.stage][i], seen = sgame.visited[sgame.stage][i];
        int npc = -1;
        for (k = 0; k < st->ncontacts; k++) if (st->contact[k].node == i) { npc = k; break; }
        disc(x, y, here ? 9 : 7, RGB(1, 3, 6));
        ring(x, y, here ? 9 : 7, here ? C_GOLD : locked ? RGB(9, 8, 10) : seen ? RGB(10, 20, 16) : RGB(6, 11, 12));
        if (locked) { text(x - 2, y - 4, "X", RGB(14, 12, 14)); }
        else disc(x, y, 3, here ? C_GOLD : seen ? RGB(12, 24, 20) : RGB(7, 14, 14));
        { int lx = x + 11, w = (int)strlen(a->name) * 8; char nm[17]; int j;
          for (j = 0; j < 16 && a->name[j]; j++) nm[j] = a->name[j];
          nm[j] = 0;
          if (lx + w > 252) lx = x - 11 - w;
          if (lx < 2) lx = 2;
          text(lx, y - 3, nm, here ? C_GOLD : locked ? RGB(11, 10, 12) : RGB(14, 23, 22)); }
        if (npc >= 0)
        {
            rect(x - 12, y - 12, 4, 4, sp_col(st->contact[npc].color));
            if (sgame.ally[sgame.stage][npc]) frame(x - 13, y - 13, 6, 6, C_GRN);
        }
    }
    {   const SporeContact *c = spore_contact_here(&sworld, &sgame);
        char a[48];
        sprintf(a, "%s", spore_msg_t ? spore_msg : c ? "TAP TALK TO SPEAK" : "TAP A CONNECTED PLACE TO TRAVEL");
        text(4, 146, a, spore_msg_t ? C_GOLD : C_GREY); }
    if (spore_contact_here(&sworld, &sgame))
    {
        const SporeContact *c = spore_contact_here(&sworld, &sgame);
        char lab[24];
        sprintf(lab, "TALK TO %.12s", c->name);
        if (button(132, 168, 120, 22, lab, 0, 0) && spore_talk(&sworld, &sgame)) { spore_shake = 6; }
    }
    { const SporePlace *h = shere(); char a[40]; if (h) { sprintf(a, "AT %s", h->name); text(4, 158, a, RGB(10, 20, 18)); } }
    text(4, 180, "START SAVES AND RETURNS", C_GREY);
}

static void spore_talk_screen(void)
{
    const SporeContact *c = stalkat();
    const SporeOption *o;
    const char *body;
    int i, tr;
    if (!c) return;
    grad(0, 192, RGB(2, 4, 9), RGB(4, 6, 12));
    rect(0, 0, 256, 22, RGB(1, 3, 6));
    text(4, 2, c->name, sp_col(c->color));
    text(4, 12, c->species, C_GREY);
    tr = sgame.trust[sgame.stage][sgame.talk];
    { char a[20]; sprintf(a, sgame.ally[sgame.stage][sgame.talk] ? "ALLY" : "TRUST %d", sgame.ally[sgame.stage][sgame.talk] ? 0 : tr);
      text(248 - (int)strlen(a) * 8, 2, a, sgame.ally[sgame.stage][sgame.talk] ? C_GRN : C_GOLD); }
    rect(150, 13, 98, 4, C_BTN); { int t2 = tr < 0 ? 0 : tr > 100 ? 100 : tr; rect(150, 13, 98 * t2 / 100, 4, C_GRN); }
    o = sgame.lastOpt && sgame.lastOpt <= c->nopts ? &c->opt[sgame.lastOpt - 1] : 0;
    body = o ? o->response : c->greeting;
    {   int n = (int)strlen(body), k = 0, line = 0, x = 4;
        while (k < n && line < 3)
        {
            char ln[36]; int j = 0;
            while (k < n && j < 32) { if (body[k] == ' ' && j > 18 && (n - k) > 8) break; ln[j++] = body[k++]; }
            ln[j] = 0; text(x, 26 + line * 9, ln, C_WHITE); line++;
            while (k < n && body[k] == ' ') k++;
        }
    }
    if (sgame.ally[sgame.stage][sgame.talk]) textc(128, 58, "THEY ARE WITH YOU NOW", C_GRN);
    else { char a[40]; sprintf(a, "BUILD TRUST TO %d FOR AN ALLY", c->allyAt); textc(128, 58, a, C_ACC); }
    for (i = 0; i < c->nopts; i++)
    {
        int y = 66 + i * 13, on = sgame.lastOpt == i + 1, t = c->opt[i].trust;
        const char *lab = c->opt[i].label;
        char a[8];
        rect(2, y, 252, 12, on ? RGB(7, 15, 12) : (i & 1) ? RGB(3, 6, 9) : RGB(4, 8, 11));
        text(6, y + 2, lab, c->opt[i].ally ? C_GOLD : t < 0 ? C_RED : C_WHITE);
        a[0] = t < 0 ? '-' : '+'; sprintf(a + 1, "%d", t < 0 ? -t : t);
        text(246 - (int)strlen(a) * 8, y + 2, a, t >= 0 ? C_GRN : C_RED);
        if (hit(2, y, 252, 12, tx_, ty_) && pdown)
        {
            if (spore_choose(&sworld, &sgame, i)) { spore_shake = 5; beep(c->opt[i].trust >= 0 ? 900 : 400, 0); }
        }
    }
    /* saved on the way out, not on every reply: an SD write per tap would stall the conversation */
    if (button(4, 176, 90, 14, "LEAVE", 0, 0)) { spore_leave(&sgame); spore_save(); }
    if (sgame.status[sgame.stage] == SPORE_CLEAR) text(100, 180, "STAGE CLEAR", C_GRN);
}

static void spore_clear_screen(void)
{
    const SporeStage *st = sst();
    char a[40];
    if (!st) return;
    grad(0, 192, RGB(2, 4, 9), RGB(5, 8, 6));
    textc(128, 28, "STAGE CLEAR", C_GOLD);
    sprintf(a, "%d/%d %s", saillies(), sagoal(), SPORE_GOAL_WORD[sgame.stage]);
    textc(128, 46, a, C_WHITE);
    if (sgame.stage + 1 < SPORE_STAGES) { sprintf(a, "NEXT: STAGE %d  %s", sgame.stage + 3, SPORE_STAGE_WORD[sgame.stage + 1]); textc(128, 64, a, C_ACC); }
    else textc(128, 64, "THE EVOLUTION CAMPAIGN IS COMPLETE", C_ACC);
    textc(128, 82, "EVERY ROAD WAS WALKED IN PEACE", C_GREY);
    if (button(40, 108, 176, 26, sgame.stage + 1 < SPORE_STAGES ? "ADVANCE" : "CAMPAIGN COMPLETE", 0, 0))
    {
        int r = spore_advance(&sworld, &sgame);
        if (r == 1) { spore_save(); beep(900, 1300); ssay("A NEW STAGE BEGINS"); }
        else if (r < 0) { textc(128, 150, "THANK YOU FOR PLAYING", C_GOLD); }
    }
    if (button(40, 150, 176, 24, "NEW CAMPAIGN", 0, 0)) { spore_new(); scr = S_PLAY; }
}

static void spore_bottom(void)
{
    if (!sworld.loaded) { grad(0, 192, C_BG, C_BG); textc(128, 80, "NO STAGE DATA", C_RED); return; }
    if (sgame.status[sgame.stage] == SPORE_CLEAR && sgame.mode == SPORE_MODE_MAP) { spore_clear_screen(); return; }
    if (sgame.mode == SPORE_MODE_TALK) { spore_talk_screen(); return; }
    spore_map();
}

/* Stylus on the map: a place within reach of the tap is walked to; anything else says why not. */
static void spore_tick(int tx, int ty, int down)
{
    const SporeStage *st = sst();
    int i;
    if (spore_msg_t > 0) spore_msg_t--;
    if (!st || !down) return;
    if (sgame.mode == SPORE_MODE_TALK) return;
    if (sgame.status[sgame.stage] == SPORE_CLEAR) return;
    for (i = 0; i < st->nplaces; i++)
    {
        int x = spx(&st->place[i]), y = spy(&st->place[i]), dx = tx - x, dy = ty - y;
        if (dx * dx + dy * dy > 13 * 13) continue;
        if (spore_travel(&sworld, &sgame, i)) { spore_save(); ssay("YOU TRAVEL ON"); }
        else ssay(st->place[i].locked && !sgame.unlocked[sgame.stage][i] ? "THIS ROAD IS CLOSED" : "THERE IS NO ROAD");
        return;
    }
}
