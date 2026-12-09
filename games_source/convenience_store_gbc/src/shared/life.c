/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "shared/life.h"
#include "lw/lw.h"
#include "shared/sound.h"
#include "shared/style.h"

life_t life;
static uint8_t hunger_clock;
static uint8_t energy_clock;
static uint8_t msg_clock;
static uint8_t talk_wait;
uint8_t life_talking;

static const char *const talk_lines[6][3] = {
    {"MAYA - Hi Austin.", "Rain again, cozy.", "Love your shop."},
    {"MAYA - Friends.", "Tacos after your", "shift, neighbor."},
    {"LEO - Hey Austin.", "Got any snacks.", "I saved 5 dollars."},
    {"LEO - You are my", "hero. Race you to", "the park later."},
    {"RAY - Yo Austin.", "Come lift with me", "at the GYM."},
    {"RAY - Gym buddy.", "Your arms look", "bigger every day."},
};

void life_init(void) {
    if (life.ready) {
        return;
    }
    life.ready = 1;
    life.money = 120;
    life.hunger = 18;
    life.energy = 20;
    life.fitness = 4;
    life.boxes = 4;
    life.price = 5;
    life.rep = 10;
    life.town_x = CELL_X_START;
    life.town_y = CELL_Y_START;
}

uint8_t life_friends(void) {
    uint8_t n = 0;
    uint8_t i;
    for (i = 0; i < 3; i++) {
        if (life.friends[i] >= 3) {
            n++;
        }
    }
    return n;
}

void life_hud(void) {
    style_number(2, 0, life.money, 3);
    style_bar(6, 0, life.hunger);
    style_bar(10, 0, life.energy);
    style_bar(14, 0, life.fitness);
    style_number(18, 0, (uint16_t)(life.friends[0] + life.friends[1] + life.friends[2]), 2);
    style_number(1, 1, life.boxes, 2);
    style_number(5, 1, life.price, 2);
    style_number(9, 1, life.rep, 2);
}

void life_msg(const char *text) {
    style_text(12, 1, text, 8);
    msg_clock = 150;
}

void life_add(uint8_t amount) {
    life.money += amount;
    if (life.money > 999) {
        life.money = 999;
    }
}

uint8_t life_pay(uint8_t amount) {
    if (life.money < amount) {
        life_msg("NO CASH");
        return 0;
    }
    life.money -= amount;
    return 1;
}

void life_rep(int8_t delta) {
    int16_t value = (int16_t)life.rep + delta;
    life.rep = value < 0 ? 0 : value > 99 ? 99 : (uint8_t)value;
}

void life_tick(uint8_t frame) {
    if (++hunger_clock >= 150) {
        hunger_clock = 0;
        if (life.hunger) {
            life.hunger--;
        }
        if (life.hunger == 6) {
            life_msg("HUNGRY");
        }
    }
    if (++energy_clock >= 200) {
        energy_clock = 0;
        if (life.energy) {
            life.energy--;
        }
        if (life.energy == 6) {
            life_msg("TIRED");
        }
    }
    if (msg_clock && --msg_clock == 0) {
        style_text(12, 1, "", 8);
    }
    switch (frame & 7) {
    case 0:
        style_number(2, 0, life.money, 3);
        break;
    case 1:
        style_bar(6, 0, life.hunger);
        break;
    case 2:
        style_bar(10, 0, life.energy);
        break;
    case 3:
        style_bar(14, 0, life.fitness);
        break;
    case 4:
        style_number(18, 0, (uint16_t)(life.friends[0] + life.friends[1] + life.friends[2]), 2);
        break;
    case 5:
        style_number(1, 1, life.boxes, 2);
        break;
    case 6:
        style_number(5, 1, life.price, 2);
        break;
    default:
        style_number(9, 1, life.rep, 2);
        break;
    }
}

void life_talk(uint8_t who) {
    uint8_t i;
    const char *const *lines = talk_lines[who * 2 + (life.friends[who] >= 3)];
    for (i = 0; i < 4; i++) {
        style_win_row(i, FONT_TILE);
    }
    for (i = 0; i < 3; i++) {
        rt_text_window(1, i, lines[i], FONT_TILE);
    }
    /* after the Dani incident, women are 25% less friendly: every fourth talk with Maya earns nothing */
    i = (uint8_t)(who == 0 && FLAG(F_DANI_HIT) && (++gs.cold_count & 3) == 0);
    if (!i && life.friends[who] < 9) {
        life.friends[who]++;
    }
    rt_text_window(1, 3, "FRIENDSHIP", FONT_TILE);
    set_win_tile_xy(12, 3, (uint8_t)(FONT_TILE + 53 + life.friends[who]));
    move_win(7, 112);
    SHOW_WIN;
    life_talking = 1;
    talk_wait = 10;
    life_msg(i ? "COLD" : life.friends[who] == 3 ? "NEW PAL" : "FRIEND 1");
    sound_chime();
}

uint8_t life_talk_update(void) {
    if (!life_talking) {
        return 0;
    }
    if (talk_wait) {
        talk_wait--;
    } else if (rt_pressed(RT_A | RT_B)) {
        life_talking = 0;
        HIDE_WIN;
    }
    return 1;
}
