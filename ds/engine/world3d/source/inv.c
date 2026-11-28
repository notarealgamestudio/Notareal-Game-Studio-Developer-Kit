// inv.c - see inv.h. No libnds, no globals: one Inv per game, so the same code runs on the DS and in the host tests.
#include "inv.h"
#include <string.h>

static const uint8_t MAGIC[4] = { 'N', 'R', 'I', 'V' };
#define INV_VERSION INV_SAVE_VERSION

static int valid_slot(const Inv *v, int slot) { return slot >= 0 && slot < INV_SLOTS && v->slots[slot].count > 0; }

void inv_init(Inv *v, const InvItem *items, int nitems)
{
    memset(v, 0, sizeof *v);
    v->items = items;
    v->nitems = nitems > 0 ? nitems : 0;
}

const InvItem *inv_item(const Inv *v, int id) { return id >= 1 && id <= v->nitems ? &v->items[id - 1] : 0; }

const InvSlot *inv_slot(const Inv *v, int slot) { return valid_slot(v, slot) ? &v->slots[slot] : 0; }

int inv_count(const Inv *v) { int n = 0; for (int i = 0; i < INV_SLOTS; i++) if (v->slots[i].count) n++; return n; }

/* Which game a save belongs to: the item table it was written against. A save from a different
 * project (or from a build whose items changed) is refused instead of loading wrong ids. */
uint16_t inv_table_signature(const Inv *v)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < v->nitems; i++) {
        const InvItem *it = &v->items[i];
        for (int c = 0; c < INV_NAME && it->name[c]; c++) { h ^= (uint8_t)it->name[c]; h *= 16777619u; }
        h ^= it->kind; h *= 16777619u;
        h ^= it->amount; h *= 16777619u;
        h ^= 0xff; h *= 16777619u;                 // separator, so "AB"+"C" cannot equal "A"+"BC"
    }
    return (uint16_t)((h ^ (h >> 16)) & 0xffff);
}

int inv_add(Inv *v, int id, int count)
{
    if (id < 1 || id > v->nitems || count <= 0 || !inv_item(v, id)) return INV_ERR_ARG;
    for (int i = 0; i < INV_SLOTS; i++)
        if (v->slots[i].count && v->slots[i].id == id) {
            int s = v->slots[i].count + count; v->slots[i].count = (uint8_t)(s > 255 ? 255 : s); return i;
        }
    for (int i = 0; i < INV_SLOTS; i++)
        if (!v->slots[i].count) { v->slots[i].id = (uint8_t)id; v->slots[i].count = (uint8_t)(count > 255 ? 255 : count); return i; }
    return INV_ERR_FULL;
}

static void clamp_cursor(Inv *v)            // keep the cursor on a filled slot, nearest to where it was
{
    if (valid_slot(v, v->cursor)) return;
    int at = v->cursor < 0 ? 0 : v->cursor > INV_SLOTS - 1 ? INV_SLOTS - 1 : v->cursor;
    for (int d = 1; d < INV_SLOTS; d++) {
        if (at + d < INV_SLOTS && valid_slot(v, at + d)) { v->cursor = at + d; return; }
        if (at - d >= 0 && valid_slot(v, at - d)) { v->cursor = at - d; return; }
    }
    v->cursor = 0;
}

int inv_take(Inv *v, int slot)
{
    if (!valid_slot(v, slot)) return INV_ERR_EMPTY;
    if (--v->slots[slot].count == 0) v->slots[slot].id = 0;
    clamp_cursor(v);
    return v->slots[slot].count;
}

int inv_open(Inv *v) { v->open = 1; return v->open; }
int inv_close(Inv *v) { v->open = 0; return v->open; }

int inv_move(Inv *v, int delta)
{
    int dir = delta > 0 ? 1 : delta < 0 ? -1 : 0;
    if (!dir || !inv_count(v)) { if (!inv_count(v)) v->cursor = 0; return v->cursor; }
    if (!valid_slot(v, v->cursor)) v->cursor = dir > 0 ? -1 : INV_SLOTS;
    for (int n = 0; n < (delta > 0 ? delta : -delta); n++) {
        int i = v->cursor;
        for (;;) { i += dir; if (i < 0 || i >= INV_SLOTS) break; if (valid_slot(v, i)) { v->cursor = i; break; } }
    }
    return v->cursor;                       // clamps at the ends (no wrap)
}

int inv_select(Inv *v, int slot)
{
    if (!valid_slot(v, slot)) return INV_ERR_EMPTY;
    v->cursor = slot; return slot;
}

int inv_use(Inv *v, int *hp, int maxhp, int *rads, int *ammo)
{
    if (!v->open) return INV_ERR_CLOSED;
    const InvSlot *s = inv_slot(v, v->cursor); if (!s) return INV_ERR_EMPTY;
    const InvItem *it = inv_item(v, s->id); if (!it) return INV_ERR_EMPTY;
    switch (it->kind) {
    case INV_USE_HEAL:
        if (!hp) return INV_ERR_UNUSABLE;                 // no target for this effect: do not burn the item
        if (*hp >= maxhp) return INV_ERR_NOEFFECT;        // already full: keep it for when it matters
        { int h = *hp + it->amount; *hp = h > maxhp ? maxhp : h; } break;
    case INV_USE_RAD:
        if (!rads) return INV_ERR_UNUSABLE;
        if (*rads <= 0) return INV_ERR_NOEFFECT;
        { int r = *rads - it->amount; *rads = r < 0 ? 0 : r; } break;
    case INV_USE_AMMO:
        if (!ammo) return INV_ERR_UNUSABLE;
        *ammo += it->amount;
        break;
    default:
        return INV_ERR_UNUSABLE;            // quest items, keys and weapon parts
    }
    inv_take(v, v->cursor);
    return it->kind;
}

int inv_pack(const Inv *v, uint8_t *out, int cap)
{
    if (!out || cap < INV_PACK_SIZE) return INV_ERR_ARG;
    uint16_t sig = inv_table_signature(v);
    out[0] = MAGIC[0]; out[1] = MAGIC[1]; out[2] = MAGIC[2]; out[3] = MAGIC[3];
    out[4] = INV_VERSION; out[5] = (uint8_t)INV_SLOTS;
    out[6] = (uint8_t)(sig & 255); out[7] = (uint8_t)(sig >> 8);
    for (int i = 0; i < INV_SLOTS; i++) { out[8 + i * 2] = v->slots[i].id; out[9 + i * 2] = v->slots[i].count; }
    return INV_PACK_SIZE;
}

int inv_unpack(Inv *v, const uint8_t *in, int len)
{
    if (!in || len < INV_PACK_SIZE) return INV_ERR_ARG;
    if (memcmp(in, MAGIC, 4) != 0 || in[4] != INV_VERSION || in[5] != INV_SLOTS) return INV_ERR_ARG;
    uint16_t sig = (uint16_t)(in[6] | (in[7] << 8));
    if (sig != inv_table_signature(v)) return INV_ERR_ARG;                 // a save for a different item table
    InvSlot next[INV_SLOTS]; memset(next, 0, sizeof next);
    for (int i = 0; i < INV_SLOTS; i++) {
        uint8_t id = in[8 + i * 2], count = in[9 + i * 2];
        if (!id && !count) continue;
        if (id < 1 || id > v->nitems || !count) return INV_ERR_ARG;       // unknown item or count 0 with an id
        for (int j = 0; j < i; j++) if (next[j].count && next[j].id == id) return INV_ERR_ARG;
        next[i].id = id; next[i].count = count;
    }
    memcpy(v->slots, next, sizeof next);
    v->cursor = 0;
    clamp_cursor(v);
    return inv_count(v);
}
