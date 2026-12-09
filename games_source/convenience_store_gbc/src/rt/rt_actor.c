/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>
#include <string.h>

#include "rt/rt.h"

#if defined(__has_include)
#if __has_include("gen/art.h")
#include "gen/art.h"
#endif
#endif

#define LINE_SPRITES 10
#define OAM_SPRITES 40
#define BANDS 19
#define END (rt_actors + RT_ACTORS)

#pragma opt_code_speed

rt_actor_t rt_actors[RT_ACTORS];
static uint8_t live[RT_KINDS];
static rt_actor_t *player;
static uint8_t crowded;
static uint8_t turn;
static uint8_t drawn;
static uint8_t band[BANDS];
#ifdef RT_ART
static uint8_t step;
static uint8_t shown[RT_KINDS];
static const metasprite_t *frame_of[RT_KINDS];
static uint8_t base_of[RT_KINDS];
static uint8_t up_of[RT_KINDS];
static uint8_t cols_of[RT_KINDS];
static uint8_t bands_of[RT_KINDS];
static uint8_t sprites_of[RT_KINDS];

static void art_tables(void) {
    uint8_t kind;
    const rt_art_t *art = rt_art;
    for (kind = 0; kind < RT_KINDS; kind++, art++) {
        shown[kind] = 0;
        frame_of[kind] = art->frames ? art->frames[0] : 0;
        base_of[kind] = art->base;
        up_of[kind] = art->up;
        cols_of[kind] = art->cols;
        bands_of[kind] = art->bands;
        sprites_of[kind] = art->sprites;
    }
}

static void advance(void) {
    uint8_t kind;
    if (++step < RT_ART_STEP) {
        return;
    }
    step = 0;
    for (kind = RT_PLAYER; kind < RT_KINDS; kind++) {
        if (rt_art[kind].count > 1) {
            if (++shown[kind] >= rt_art[kind].count) {
                shown[kind] = 0;
            }
            frame_of[kind] = rt_art[kind].frames[shown[kind]];
        }
    }
}

static uint8_t claim(uint8_t kind, uint8_t line) {
    uint8_t first = line < 16 || line >= 160 ? 0 : (uint8_t)(line - 16) >> 3;
    uint8_t last = (uint8_t)(first + bands_of[kind]);
    uint8_t cols = cols_of[kind];
    uint8_t room = (uint8_t)(LINE_SPRITES - cols);
    uint8_t *at;
    uint8_t *end;
    if (last > BANDS) {
        last = BANDS;
    }
    end = band + last;
    for (at = band + first; at != end; at++) {
        if (*at > room) {
            return 0;
        }
    }
    for (at = band + first; at != end; at++) {
        *at += cols;
    }
    return 1;
}
#endif

void rt_actor_reset(void) {
    uint8_t i;
    memset(rt_actors, 0, sizeof(rt_actors));
    memset(live, 0, sizeof(live));
    player = 0;
    crowded = 0;
    drawn = 0;
#ifdef RT_ART
    art_tables();
#endif
    for (i = 0; i < OAM_SPRITES; i++) {
        move_sprite(i, 0, 0);
    }
}

rt_actor_t *rt_spawn_actor(uint8_t kind, uint8_t x, uint8_t y, uint8_t tile) {
    rt_actor_t *actor;
    if (kind == RT_NONE || kind >= RT_KINDS) {
        return 0;
    }
    for (actor = rt_actors; actor != END; actor++) {
        if (actor->kind != RT_NONE) {
            continue;
        }
        memset(actor, 0, sizeof(rt_actor_t));
        actor->kind = kind;
        actor->x = x;
        actor->y = y;
        actor->tile = tile;
        actor->hp = 1;
        live[kind]++;
        if (kind == RT_PLAYER) {
            player = actor;
        }
        return actor;
    }
    return 0;
}

void rt_kill(rt_actor_t *actor) {
    if (!actor || actor->kind == RT_NONE) {
        return;
    }
    live[actor->kind]--;
    if (actor == player) {
        player = 0;
    }
    actor->kind = RT_NONE;
}

rt_actor_t *rt_player(void) {
    return player;
}

uint8_t rt_count(uint8_t kind) {
    return kind < RT_KINDS ? live[kind] : 0;
}

uint8_t rt_near(const rt_actor_t *a, const rt_actor_t *b, uint8_t size) {
    uint8_t span;
    uint8_t width;
    if (!a || !b || size < 2) {
        return 0;
    }
    span = (uint8_t)(size - 1);
    width = (uint8_t)(size * 2 - 1);
    return (uint8_t)(a->x + span - b->x) < width && (uint8_t)(a->y + span - b->y) < width;
}

typedef char rt_actor_is_ten_bytes[sizeof(rt_actor_t) == 10 && RT_ACTORS == 16 ? 1 : -1];

rt_actor_t *rt_next(uint8_t kind, rt_actor_t *from) __naked {
    (void)kind;
    (void)from;
    __asm
        ld  c, a
        ld  h, d
        ld  l, e
        ld  de, #10
        ld  a, l
        cp  a, #<(_rt_actors + 160)
        jr  nz, 00001$
        ld  a, h
        cp  a, #>(_rt_actors + 160)
        jr  z, 00002$
    00001$:
        ld  a, (hl)
        cp  a, c
        jr  z, 00003$
        add hl, de
        ld  a, l
        cp  a, #<(_rt_actors + 160)
        jr  nz, 00001$
        ld  a, h
        cp  a, #>(_rt_actors + 160)
        jr  nz, 00001$
    00002$:
        ld  bc, #0
        ret
    00003$:
        ld  b, h
        ld  c, l
        ret
    __endasm;
}

#ifndef RT_ART
static uint8_t draw_x;
static uint8_t draw_y;
static uint8_t draw_tile;

static uint8_t sprites(rt_actor_t *start) __naked {
    (void)start;
    __asm
        ld  h, d
        ld  l, e
        ld  de, #_shadow_OAM
        ld  bc, #0x1000
    00001$:
        ld  a, l
        cp  a, #<(_rt_actors + 160)
        jr  nz, 00002$
        ld  a, h
        cp  a, #>(_rt_actors + 160)
        jr  nz, 00002$
        ld  hl, #_rt_actors
    00002$:
        ld  a, (hl)
        or  a, a
        jr  z, 00009$
        push hl
        inc hl
        ld  a, (hl+)
        or  a, a
        jr  z, 00008$
        cp  a, #168
        jr  nc, 00008$
        ld  (#_draw_x), a
        ld  a, (hl)
        cp  a, #16
        jr  c, 00008$
        cp  a, #160
        jr  nc, 00008$
        ld  (#_draw_y), a
        inc hl
        inc hl
        inc hl
        inc hl
        inc hl
        ld  a, (hl)
        ld  (#_draw_tile), a
        ld  a, (#_draw_y)
        sub a, #16
        push af
        srl a
        srl a
        srl a
        add a, #<(_band)
        ld  l, a
        ld  a, #0
        adc a, #>(_band)
        ld  h, a
        ld  a, (hl)
        cp  a, #10
        jr  nc, 00007$
        pop af
        and a, #7
        jr  z, 00003$
        inc hl
        ld  a, (hl)
        cp  a, #10
        jr  nc, 00006$
        inc (hl)
        dec hl
    00003$:
        inc (hl)
        pop hl
        ld  a, (#_draw_y)
        ld  (de), a
        inc de
        ld  a, (#_draw_x)
        ld  (de), a
        inc de
        ld  a, (#_draw_tile)
        ld  (de), a
        inc de
        inc de
        inc c
        jr  00009$
    00007$:
        pop af
    00006$:
        ld  a, #1
        ld  (#_crowded), a
    00008$:
        pop hl
    00009$:
        push bc
        ld  bc, #10
        add hl, bc
        pop bc
        dec b
        jp  nz, 00001$
        ld  a, c
        ret
    __endasm;
}
#endif

void rt_actor_draw(void) {
    uint8_t slot = 0;
    uint8_t n;
    OAM_item_t *oam = shadow_OAM;
    rt_actor_t *actor = crowded ? rt_actors + turn : rt_actors;
#ifdef RT_ART
    uint8_t x;
    uint8_t y;
    uint8_t *top;
    uint8_t *bottom;
    uint8_t kind;
    uint8_t used;
    advance();
#endif
    memset(band, 0, sizeof(band));
    crowded = 0;
    turn = (uint8_t)((turn + 1) & (RT_ACTORS - 1));
#ifndef RT_ART
    slot = sprites(actor);
    oam += slot;
#else
    for (n = RT_ACTORS; n; n--, actor++) {
        if (actor == END) {
            actor = rt_actors;
        }
        if (actor->kind == RT_NONE) {
            continue;
        }
        x = actor->x;
        y = actor->y;
        if (y < 16 || y >= 160 || x == 0 || x >= 168) {
            continue;
        }
        kind = actor->kind;
        if (frame_of[kind]) {
            if ((uint8_t)(slot + sprites_of[kind]) > OAM_SPRITES ||
                !claim(kind, (uint8_t)(y + RT_ART_DY - up_of[kind]))) {
                crowded = 1;
                continue;
            }
            used = move_metasprite_ex(
                frame_of[kind], base_of[kind], 0, slot, (uint8_t)(x + RT_ART_DX), (uint8_t)(y + RT_ART_DY)
            );
            slot += used;
            oam += used;
            continue;
        }
        top = band + ((uint8_t)(y - 16) >> 3);
        bottom = band + ((uint8_t)(y - 9) >> 3);
        if (*top >= LINE_SPRITES || *bottom >= LINE_SPRITES) {
            crowded = 1;
            continue;
        }
        (*top)++;
        if (bottom != top) {
            (*bottom)++;
        }
        oam->y = y;
        oam->x = x;
        oam->tile = actor->tile;
        oam++;
        slot++;
    }
#endif
    for (n = slot; n < drawn; n++, oam++) {
        oam->y = 0;
    }
    drawn = slot;
}
