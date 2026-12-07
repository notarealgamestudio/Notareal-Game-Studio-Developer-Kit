/* spore.c - see spore.h. No DS headers: this compiles and is tested on the host. */
#include "spore.h"
#include <string.h>

static int zstr(const uint8_t *p, int cap)
{
    int i;
    for (i = 0; i < cap; i++) if (!p[i]) return 1;
    return 0;
}

static const SporeStage *stage_of(const SporeWorld *w, const SporeGame *g)
{
    if (!w || !g || !w->loaded || g->stage >= SPORE_STAGES) return 0;
    return &w->stage[g->stage];
}

int spore_unpack(SporeWorld *w, const uint8_t *sec, int len)
{
    int at, s;
    if (!w) return SPORE_ERR_SHORT;
    memset(w, 0, sizeof *w);
    if (!sec || len < SPORE_SECTION_HEADER) return SPORE_ERR_SHORT;
    if (sec[0] != SPORE_VERSION) return SPORE_ERR_VERSION;
    /* The caps are part of the format: a section written for different record sizes is refused, not guessed at. */
    if (sec[1] != SPORE_STAGES || sec[2] != SPORE_MAX_PLACES || sec[3] != SPORE_MAX_CONTACTS || sec[4] != SPORE_MAX_OPTIONS) return SPORE_ERR_LAYOUT;
    at = SPORE_SECTION_HEADER;
    for (s = 0; s < SPORE_STAGES; s++)
    {
        SporeStage *st = &w->stage[s];
        int size, n, i, p, c;
        if (at + SPORE_STAGE_HEADER > len) return SPORE_ERR_SHORT;
        size = sec[at] | sec[at + 1] << 8;
        if (size < SPORE_STAGE_HEADER || at + size > len) return SPORE_ERR_SHORT;
        if (!zstr(sec + at + 16, SPORE_STAGE_NAME) || !zstr(sec + at + 36, SPORE_PLAYER_NAME)) return SPORE_ERR_TEXT;
        st->name = (const char *)(sec + at + 16);
        st->player = (const char *)(sec + at + 36);
        st->player_color[0] = sec[at + 52]; st->player_color[1] = sec[at + 53]; st->player_color[2] = sec[at + 54];
        if (sec[at + 55] >= 4) return SPORE_ERR_TEXT;
        st->player_body = sec[at + 55];
        st->number = sec[at + 2]; st->theme = sec[at + 3]; st->body = sec[at + 4];
        st->goal = sec[at + 5]; st->nplaces = sec[at + 6]; st->ncontacts = sec[at + 7];
        st->start = sec[at + 8];
        st->color[0] = sec[at + 9]; st->color[1] = sec[at + 10]; st->color[2] = sec[at + 11];
        if (st->number != (uint8_t)(s + 2)) return SPORE_ERR_RANGE;
        if (st->theme >= 4 || st->body >= 4) return SPORE_ERR_RANGE;
        if (st->nplaces < 1 || st->nplaces > SPORE_MAX_PLACES) return SPORE_ERR_RANGE;
        if (st->ncontacts < 1 || st->ncontacts > SPORE_MAX_CONTACTS) return SPORE_ERR_RANGE;
        if (st->start >= st->nplaces) return SPORE_ERR_RANGE;
        if (st->goal < 1 || st->goal > st->ncontacts) return SPORE_ERR_RANGE;
        n = at + SPORE_STAGE_HEADER;
        for (p = 0; p < st->nplaces; p++)
        {
            SporePlace *pl = &st->place[p];
            const uint8_t *q;
            if (n + 28 > at + size) return SPORE_ERR_SHORT;
            q = sec + n;
            if (!zstr(q, SPORE_NAME)) return SPORE_ERR_TEXT;
            pl->name = (const char *)q;
            pl->x = q[16]; pl->y = q[17]; pl->kind = q[18]; pl->locked = q[19] ? 1 : 0; pl->nlinks = q[20];
            if (pl->kind >= 5 || pl->nlinks > SPORE_MAX_LINKS) return SPORE_ERR_RANGE;
            if (pl->x < 8 || pl->x > 92 || pl->y < 12 || pl->y > 88) return SPORE_ERR_RANGE;
            for (i = 0; i < SPORE_MAX_LINKS; i++)
            {
                pl->links[i] = q[21 + i];
                if (i < pl->nlinks && (pl->links[i] >= st->nplaces || pl->links[i] == p)) return SPORE_ERR_RANGE;
            }
            n += 28;
        }
        for (c = 0; c < st->ncontacts; c++)
        {
            SporeContact *ct = &st->contact[c];
            const uint8_t *q;
            if (n + SPORE_CONTACT_HEADER > at + size) return SPORE_ERR_SHORT;
            q = sec + n;
            if (!zstr(q, SPORE_NAME) || !zstr(q + 16, SPORE_SPECIES) || !zstr(q + 40, SPORE_GREETING)) return SPORE_ERR_TEXT;
            ct->name = (const char *)q; ct->species = (const char *)(q + 16); ct->greeting = (const char *)(q + 40);
            ct->body = q[28]; ct->node = q[29]; ct->trust = q[30]; ct->allyAt = q[31]; ct->nopts = q[32];
            ct->color[0] = q[33]; ct->color[1] = q[34]; ct->color[2] = q[35];
            if (ct->body >= 4 || ct->node >= st->nplaces || ct->nopts < 1 || ct->nopts > SPORE_MAX_OPTIONS) return SPORE_ERR_RANGE;
            if (ct->trust > 90) ct->trust = 90;
            if (ct->allyAt < 10) ct->allyAt = 10;
            if (ct->allyAt > 100) ct->allyAt = 100;
            n += SPORE_CONTACT_HEADER;
            for (p = 0; p < ct->nopts; p++)
            {
                SporeOption *o = &ct->opt[p];
                if (n + 132 > at + size) return SPORE_ERR_SHORT;
                q = sec + n;
                if (!zstr(q, SPORE_LABEL) || !zstr(q + 32, SPORE_RESPONSE)) return SPORE_ERR_TEXT;
                o->label = (const char *)q; o->response = (const char *)(q + 32);
                o->trust = (int8_t)q[28];
                if (o->trust < -50) o->trust = -50;
                if (o->trust > 50) o->trust = 50;
                o->ally = q[29] & 1; o->end = (q[29] >> 1) & 1;
                o->unlock = q[30];
                if (o->unlock != SPORE_NO_PLACE && o->unlock >= st->nplaces) return SPORE_ERR_RANGE;
                n += 132;
            }
        }
        at += size;
    }
    w->loaded = 1;
    return SPORE_OK;
}

void spore_reset(SporeWorld *w, SporeGame *g, int stage)
{
    int s, p, c;
    if (!g) return;
    memset(g, 0, sizeof *g);
    g->stage = (uint8_t)(stage < 0 ? 0 : stage >= SPORE_STAGES ? SPORE_STAGES - 1 : stage);
    if (!w || !w->loaded) return;
    for (s = 0; s < SPORE_STAGES; s++)
    {
        const SporeStage *st = &w->stage[s];
        if (!st->nplaces) continue;
        g->node[s] = st->start;
        g->status[s] = SPORE_PLAY;
        for (p = 0; p < st->nplaces && p < SPORE_MAX_PLACES; p++) if (!st->place[p].locked) g->unlocked[s][p] = 1;
        g->unlocked[s][st->start] = 1;
        g->visited[s][st->start] = 1;
        for (c = 0; c < st->ncontacts && c < SPORE_MAX_CONTACTS; c++) g->trust[s][c] = (int8_t)st->contact[c].trust;
    }
    spore_default_look(&w->stage[0], &g->look);
}

void spore_default_look(const SporeStage *st, SporeLook *out)
{
    int i;
    if (!out) return;
    memset(out, 0, sizeof *out);
    if (st && st->player && st->player[0])
    {
        for (i = 0; i < SPORE_PLAYER_NAME - 1 && st->player[i]; i++) out->name[i] = st->player[i];
    }
    else strcpy(out->name, "YOU");
    if (st && (st->player_color[0] || st->player_color[1] || st->player_color[2] || st->player_body))
    {
        out->color[0] = st->player_color[0]; out->color[1] = st->player_color[1]; out->color[2] = st->player_color[2];
        out->body = st->player_body < 4 ? st->player_body : 0;
    }
    else if (st)
    {
        out->color[0] = st->color[0]; out->color[1] = st->color[1]; out->color[2] = st->color[2];
        out->body = st->body < 4 ? st->body : 0;
    }
}

int spore_carry_look(SporeGame *g, const SporeLook *look)
{
    if (!g || !look || look->body >= 4) return 0;
    g->look = *look;
    g->look.name[SPORE_PLAYER_NAME - 1] = 0;
    if (!g->look.name[0]) strcpy(g->look.name, "YOU");
    return 1;
}

const SporeStage *spore_stage_at(const SporeWorld *w, const SporeGame *g) { return stage_of(w, g); }

const SporePlace *spore_here(const SporeWorld *w, const SporeGame *g)
{
    const SporeStage *st = stage_of(w, g);
    if (!st || g->node[g->stage] >= st->nplaces) return 0;
    return &st->place[g->node[g->stage]];
}

const SporeContact *spore_contact_here(const SporeWorld *w, const SporeGame *g)
{
    const SporeStage *st = stage_of(w, g);
    int c;
    if (!st) return 0;
    for (c = 0; c < st->ncontacts && c < SPORE_MAX_CONTACTS; c++) if (st->contact[c].node == g->node[g->stage]) return &st->contact[c];
    return 0;
}

int spore_link(const SporePlace *from, int to)
{
    int i;
    if (!from || to < 0) return 0;
    for (i = 0; i < from->nlinks && i < SPORE_MAX_LINKS; i++) if (from->links[i] == to) return 1;
    return 0;
}

int spore_travel(SporeWorld *w, SporeGame *g, int node)
{
    const SporeStage *st = stage_of(w, g);
    const SporePlace *from, *to;
    if (!st) return 0;
    if (node < 0 || node >= st->nplaces) return 0;
    from = spore_here(w, g);
    if (!from) return 0;
    g->mode = SPORE_MODE_MAP; g->talk = 0; g->lastOpt = 0;
    if (node == g->node[g->stage]) return 1;
    if (!spore_link(from, node)) return 0;
    to = &st->place[node];
    if (to->locked && !g->unlocked[g->stage][node]) return 0;
    g->node[g->stage] = (uint8_t)node;
    g->visited[g->stage][node] = 1;
    return 1;
}

int spore_talk(SporeWorld *w, SporeGame *g)
{
    const SporeStage *st = stage_of(w, g);
    const SporeContact *c;
    if (!st || g->mode == SPORE_MODE_TALK) return 0;
    c = spore_contact_here(w, g);
    if (!c) return 0;
    g->mode = SPORE_MODE_TALK;
    g->talk = (uint8_t)(c - st->contact);
    g->lastOpt = 0;
    return 1;
}

int spore_choose(SporeWorld *w, SporeGame *g, int opt)
{
    SporeStage *st;
    SporeContact *c;
    const SporeOption *o;
    int t;
    if (!w || !g || !w->loaded || g->mode != SPORE_MODE_TALK) return 0;
    st = &w->stage[g->stage];
    if (g->talk >= st->ncontacts) return 0;
    c = &st->contact[g->talk];
    if (opt < 0 || opt >= c->nopts) return 0;
    o = &c->opt[opt];
    t = g->trust[g->stage][g->talk] + o->trust;
    if (t < -50) t = -50;
    if (t > 100) t = 100;
    g->trust[g->stage][g->talk] = (int8_t)t;
    if (o->unlock != SPORE_NO_PLACE && o->unlock < st->nplaces) g->unlocked[g->stage][o->unlock] = 1;
    if (o->ally && !g->ally[g->stage][g->talk] && t >= c->allyAt)
    {
        g->ally[g->stage][g->talk] = 1;
        if (g->allies[g->stage] < 255) g->allies[g->stage]++;
        if (g->allies[g->stage] >= st->goal) g->status[g->stage] = SPORE_CLEAR;
    }
    g->lastOpt = (uint8_t)(opt + 1);
    if (o->end) spore_leave(g);
    return 1;
}

void spore_leave(SporeGame *g)
{
    if (!g) return;
    g->mode = SPORE_MODE_MAP; g->talk = 0;
}

int spore_advance(SporeWorld *w, SporeGame *g)
{
    if (!w || !g || !w->loaded) return 0;
    if (g->status[g->stage] != SPORE_CLEAR) return 0;
    if (g->stage + 1 >= SPORE_STAGES) return -1;
    g->stage++;
    g->mode = SPORE_MODE_MAP; g->talk = 0; g->lastOpt = 0;
    return 1;
}

int spore_progress(const SporeWorld *w, const SporeGame *g)
{
    if (!w || !g || !w->loaded) return 0;
    return g->allies[g->stage];
}

uint32_t spore_checksum(const uint8_t *data, int len)
{
    uint32_t h = 2166136261u;
    int i;
    if (!data) return h;
    for (i = 0; i < len; i++) h = (h ^ (uint32_t)data[i]) * 16777619u;
    return h;
}

/* 256 bytes: header, then 4 x 56 of stage state, then an FNV-1a checksum over the first 252. */
int spore_save_record(uint8_t out[SPORE_SAVE_SIZE], const SporeWorld *w, const SporeGame *g)
{
    uint32_t sum;
    int s, i, at;
    if (!out || !w || !g || !w->loaded || g->stage >= SPORE_STAGES) return 0;
    memset(out, 0, SPORE_SAVE_SIZE);
    out[0] = SPORE_VERSION; out[1] = SPORE_STAGES; out[2] = g->stage;
    for (s = 0; s < SPORE_STAGES; s++)
    {
        at = 8 + s * 56;
        out[at] = g->node[s]; out[at + 1] = g->status[s]; out[at + 2] = g->allies[s];
        for (i = 0; i < SPORE_MAX_PLACES; i++)
        {
            if (g->visited[s][i]) out[at + 4 + (i >> 3)] |= (uint8_t)(1 << (i & 7));
            if (g->unlocked[s][i]) out[at + 6 + (i >> 3)] |= (uint8_t)(1 << (i & 7));
        }
        for (i = 0; i < SPORE_MAX_CONTACTS; i++)
        {
            out[at + 8 + i] = (uint8_t)g->trust[s][i];
            out[at + 24 + i] = g->ally[s][i] ? 1 : 0;
        }
    }
    /* the player creature rides in the last 20 bytes before the checksum, so a hand-off survives a reboot */
    for (i = 0; i < SPORE_PLAYER_NAME; i++) out[232 + i] = (uint8_t)g->look.name[i];
    out[248] = g->look.color[0]; out[249] = g->look.color[1]; out[250] = g->look.color[2]; out[251] = g->look.body;
    sum = spore_checksum(out, SPORE_SAVE_SIZE - 4);
    out[SPORE_SAVE_SIZE - 4] = (uint8_t)(sum & 255);
    out[SPORE_SAVE_SIZE - 3] = (uint8_t)((sum >> 8) & 255);
    out[SPORE_SAVE_SIZE - 2] = (uint8_t)((sum >> 16) & 255);
    out[SPORE_SAVE_SIZE - 1] = (uint8_t)((sum >> 24) & 255);
    return 1;
}

int spore_load_record(const uint8_t in[SPORE_SAVE_SIZE], const SporeWorld *w, SporeGame *g)
{
    uint32_t want, sum;
    SporeGame t;
    int s, i, at;
    if (!in || !w || !g || !w->loaded) return 0;
    if (in[0] != SPORE_VERSION || in[1] != SPORE_STAGES || in[2] >= SPORE_STAGES) return 0;
    if (!zstr(in + 232, SPORE_PLAYER_NAME) || in[251] >= 4) return 0;
    want = (uint32_t)in[252] | (uint32_t)in[253] << 8 | (uint32_t)in[254] << 16 | (uint32_t)in[255] << 24;
    sum = spore_checksum(in, SPORE_SAVE_SIZE - 4);
    if (sum != want) return 0;                       /* a save from another build, or a damaged one */
    memset(&t, 0, sizeof t);
    t.stage = in[2];
    for (s = 0; s < SPORE_STAGES; s++)
    {
        const SporeStage *st = &w->stage[s];
        at = 8 + s * 56;
        if (at + 40 > SPORE_SAVE_SIZE - 4) return 0;
        t.node[s] = in[at]; t.status[s] = in[at + 1]; t.allies[s] = in[at + 2];
        if (t.node[s] >= st->nplaces || t.status[s] > SPORE_CLEAR || t.allies[s] > st->ncontacts) return 0;
        for (i = 0; i < SPORE_MAX_PLACES; i++)
        {
            int bit = in[at + 4 + (i >> 3)] >> (i & 7) & 1, bit2 = in[at + 6 + (i >> 3)] >> (i & 7) & 1;
            if (i >= st->nplaces && (bit || bit2)) return 0;     /* bits for places this stage does not have */
            if (bit) t.visited[s][i] = 1;
            if (bit2) t.unlocked[s][i] = 1;
        }
        for (i = 0; i < SPORE_MAX_CONTACTS; i++)
        {
            int8_t tr = (int8_t)in[at + 8 + i];
            if (i >= st->ncontacts && (tr || in[at + 24 + i])) return 0;
            if (tr < -50 || tr > 100) return 0;
            t.trust[s][i] = tr;
            t.ally[s][i] = in[at + 24 + i] ? 1 : 0;
        }
        t.unlocked[s][st->start] = 1;                    /* never leave a run unable to move */
        t.visited[s][t.node[s]] = 1;
    }
    memcpy(t.look.name, in + 232, SPORE_PLAYER_NAME);
    t.look.name[SPORE_PLAYER_NAME - 1] = 0;
    t.look.color[0] = in[248]; t.look.color[1] = in[249]; t.look.color[2] = in[250]; t.look.body = in[251];
    if (!t.look.name[0]) spore_default_look(&w->stage[0], &t.look);   /* a save from before the hand-off existed */
    *g = t;
    return 1;
}
