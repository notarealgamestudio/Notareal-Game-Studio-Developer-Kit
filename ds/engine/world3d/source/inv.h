// inv.h - inventory core for the DS engines. Deliberately free of libnds: slots, use/remove and the
// save record are plain C so they can be compiled and tested with the host compiler (tests/test_inv_c.c).
// The engine keeps the drawing, keys and file I/O in main.c.
#pragma once
#include <stdint.h>

#define INV_SLOTS 8
#define INV_NAME 10
/* magic(4) + version(1) + slots(1) + table signature(2) + slots id/count (2 each) */
#define INV_PACK_SIZE (8 + INV_SLOTS * 2)
#define INV_SAVE_VERSION 2

enum { INV_USE_NONE, INV_USE_HEAL, INV_USE_RAD, INV_USE_AMMO };
enum { INV_ERR_CLOSED = -2, INV_ERR_EMPTY = -3, INV_ERR_UNUSABLE = -4, INV_ERR_FULL = -5, INV_ERR_ARG = -6,
       INV_ERR_NOEFFECT = -7 };                    /* would do nothing: the item is NOT consumed */

typedef struct { char name[INV_NAME]; uint8_t kind, amount; } InvItem;   // 12 bytes, matches the INVT section
typedef struct { uint8_t id, count; } InvSlot;                           // id is 1-based (0 = empty slot)

typedef struct {
    const InvItem *items;
    int nitems;
    InvSlot slots[INV_SLOTS];
    int cursor;
    int open;
} Inv;

void inv_init(Inv *v, const InvItem *items, int nitems);      // resets slots and cursor
const InvItem *inv_item(const Inv *v, int id);                 // NULL unless 1..nitems
int inv_add(Inv *v, int id, int count);                        // stacks, else first free slot; slot index or negative error
int inv_take(Inv *v, int slot);                                // removes one; clears the slot at zero
const InvSlot *inv_slot(const Inv *v, int slot);               // NULL when the slot is empty or out of range
int inv_open(Inv *v);                                          // -> open flag
int inv_close(Inv *v);
int inv_move(Inv *v, int delta);                               // moves over filled slots, clamps at both ends
int inv_select(Inv *v, int slot);                              // -> slot index, or negative error
/* -> INV_USE_* or a negative error. A use that would change nothing (heal at full health, rads away
 * when there are no rads) returns INV_ERR_NOEFFECT and leaves the stack alone: the player keeps the item. */
int inv_use(Inv *v, int *hp, int maxhp, int *rads, int *ammo);
int inv_count(const Inv *v);                                   // filled slots
uint16_t inv_table_signature(const Inv *v);                    // FNV-1a of the item table: which game this save belongs to
int inv_pack(const Inv *v, uint8_t *out, int cap);             // -> bytes written or negative error
int inv_unpack(Inv *v, const uint8_t *in, int len);            // -> filled slots or negative error; rejects a foreign table
