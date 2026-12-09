#pragma bank 255
/*
 * The full-screen menus: the START menu (bag, farm report, crew, book, save, sound) and the shop counter.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "art.h"
#include "bank.h"
#include "game.h"
#include "scenes/scenes.h"
#include "shared/sound.h"
#include "shared/style.h"

#define SC_MAIN 0
#define SC_BAG 1
#define SC_FARM 2
#define SC_CREW 3
#define SC_SOUND 4
#define SC_SHOP 5
#define SC_FURN 6
#define SC_HIRE 7
#define SC_SKILL 8
#define SC_PIGS 9
#define SC_FRIENDS 10
#define SC_HUTCH 11
#define SC_KITCHEN 12
#define SC_MOOD 13
#define SC_BOARD 14
#define SC_FAIR 15
#define SC_HELP 16
#define SC_HELPPAGE 17
static uint8_t help_top, help_page, help_topic, help_lib;
static uint8_t fair_state;
static uint8_t kmsg;
static uint8_t first_pick = 255;

static uint8_t screen;
static uint8_t sel;
static uint8_t msg;

static const char *const crop_name[CROPS] = {"Cucumber", "Pepper", "Lettuce", "Corn", "Hay"};
static const uint8_t crop_sell[CROPS] = {9, 12, 8, 10, 4};
static const uint8_t seed_cost[CROPS] = {4, 5, 4, 5, 3};
static uint8_t bag_ids[ITEMS];
static uint8_t bag_n, bag_top;
static const char *const main_items[8] = {"Bag", "Farm report", "Crew", "Bunkhouse", "Breeding book", "Save game", "Sound", "Guide"};
static const char *const crew_name[2] = {"DAISY", "WENDELL"};
static const char *const task_name[6] = {"Water crops", "Harvest", "Plant + hoe", "Feed animals", "Forage", "Rest up"};
static const char *const furn_name[6] = {"Radio", "Table", "Lamp", "Plant", "Fossil case", "Sofa"};
static const char *const furn_perk[6] = {"fun", "food", "cheer", "cheer", "cheer+", "rest fun"};
static const uint8_t furn_gold[6] = {40, 60, 25, 15, 50, 90};
static const uint8_t furn_mat_item[6] = {0, IT_STONE, IT_AMBER, 0, IT_FOSSIL, IT_QUARTZ};
static const uint8_t furn_mat_n[6] = {0, 3, 1, 0, 1, 2};
static uint8_t who;
static const char *const msgs[18] = {"", "Sold!", "Thank you!", "Too poor", "Nothing to sell", "Full up", "Saved!", "Save failed", "Welcome!", "Already own", "Need materials", "Not unlocked", "Yum! Energy up", "Not edible", "Upgraded!", "Max level", "Need 5 ore", "Pick a tool"};

static void text(uint8_t x, uint8_t y, const char *t) {
    style_text(x, y, t, 1, 0);
}

static void num(uint8_t x, uint8_t y, uint16_t v, uint8_t digits) {
    uint16_t p = 1;
    uint8_t i;
    style_number16(x, y, v, digits, 1, 0);
    for (i = 1; i < digits; i++) {
        p = (uint16_t)(p * 10);
    }
    for (i = 0; i + 1 < digits && v < p; i++, p /= 10) {
        style_cell((uint8_t)(x + i), y, 128, 1, 0);
    }
}

static void icon(uint8_t x, uint8_t y, uint8_t tile) {
    style_cell(x, y, tile, (uint8_t)(1 | 0x08), 0);
}

static void clear_rows(uint8_t from, uint8_t to) {
    uint8_t x, y;
    for (y = from; y < to; y++) {
        for (x = 0; x < 20; x++) {
            style_cell(x, y, 128, 1, 0);
        }
    }
}

static void cursor(uint8_t row0, uint8_t count, uint8_t step) {
    uint8_t i;
    for (i = 0; i < count; i++) {
        style_text(0, (uint8_t)(row0 + i * step), i == sel ? ">" : " ", 1, 0);
    }
}

static void message(void) {
    clear_rows(16, 17);
    text(1, 16, msgs[msg]);
}

static void message_now(void) {
    clear_rows(17, 18);
    text(1, 17, msgs[msg]);
}

static void title(const char *t) {
    clear_rows(0, 2);
    text(1, 0, t);
    icon(15, 0, UI_COIN);
    num(16, 0, gold, 4);
}

static void draw_main(void) {
    uint8_t i;
    clear_rows(0, 18);
    title("MENU");
    for (i = 0; i < 8; i++) {
        text(2, (uint8_t)(2 + i * 2), main_items[i]);
    }
    cursor(2, 8, 2);
    text(1, 17, "Day");
    num(5, 17, cal_dom(), 2);
    text(8, 17, "B-close");
    icon(14, 17, weather == WX_SNOW ? UI_CLOUD : (rain ? UI_RAIN : UI_SUN));
}

static void bag_build(void) {
    uint8_t i;
    bag_n = 0;
    for (i = 0; i < ITEMS; i++) {
        if (items[i]) {
            bag_ids[bag_n++] = i;
        }
    }
    if (sel >= bag_n) {
        sel = bag_n ? (uint8_t)(bag_n - 1) : 0;
    }
    if (sel < bag_top) bag_top = sel;
    if (sel >= bag_top + 8) bag_top = (uint8_t)(sel - 7);
}

static void bag_cursor(void) {
    uint8_t i;
    for (i = 0; i < 8; i++) {
        style_text(0, (uint8_t)(9 + i), (uint8_t)(bag_top + i) == sel ? ">" : " ", 1, 0);
    }
}

static void draw_bag(void) {
    uint8_t i, id;
    char nm[14];
    clear_rows(0, 18);
    title("BAG");
    text(11, 2, "Crop Seed");
    for (i = 0; i < CROPS; i++) {
        text(1, (uint8_t)(3 + i), crop_name[i]);
        num(11, (uint8_t)(3 + i), crops[i], 2);
        num(17, (uint8_t)(3 + i), seeds[i], 2);
    }
    bag_build();
    for (i = 0; i < 8 && (uint8_t)(bag_top + i) < bag_n; i++) {
        id = bag_ids[bag_top + i];
        icon(1, (uint8_t)(9 + i), id);
        item_name(id, nm);
        text(3, (uint8_t)(9 + i), nm);
        num(17, (uint8_t)(9 + i), items[id], 2);
    }
    if (bag_n == 0) {
        text(3, 10, "Nothing yet...");
    }
    bag_cursor();
    text(1, 17, msg ? msgs[msg] : "A-eat  B-back");
}

static void draw_farm(void) {
    uint8_t i;
    clear_rows(0, 18);
    title("FARM REPORT");
    text(1, 3, "Piggies");
    text(1, 5, "Hens");
    for (i = 0; i < 5; i++) {
        if (i < gp_happy) icon((uint8_t)(10 + i), 3, UI_HEART_SM); else text((uint8_t)(10 + i), 3, "-");
        if (i < hen_happy) icon((uint8_t)(10 + i), 5, UI_HEART_SM); else text((uint8_t)(10 + i), 5, "-");
    }
    text(1, 7, "Day");
    num(10, 7, day, 3);
    text(1, 9, "Harvests");
    num(10, 9, harvested, 3);
    text(1, 11, "Earned");
    num(10, 11, earned, 5);
    text(1, 13, "Energy");
    num(10, 13, energy, 3);
    text(1, 15, weather == WX_SNOW ? "Snowing" : (weather == WX_STORM ? "Storm!" : (rain ? "Rain today" : "Fair weather")));
    text(1, 17, "A-skills B-back");
}

static void draw_skill(void) {
    static const char *const nm[SKILLS] = {"Farming", "Mining", "Foraging", "Animals", "Fishing"};
    uint8_t i, l, k;
    clear_rows(0, 18);
    title("SKILLS");
    for (i = 0; i < SKILLS; i++) {
        l = skill_level(i);
        text(1, (uint8_t)(3 + i * 2), nm[i]);
        for (k = 0; k < 10; k++) {
            if (k < l) icon((uint8_t)(9 + k), (uint8_t)(3 + i * 2), UI_HEART_SM); else text((uint8_t)(9 + k), (uint8_t)(3 + i * 2), "-");
        }
    }
    text(1, 14, "Max energy");
    num(12, 14, energy_cap, 3);
    text(1, 17, "A-pig book");
}

static void draw_pigs(void) {
    uint8_t i, x, y;
    char nm[12];
    clear_rows(0, 18);
    title("PIG BOOK");
    for (i = 0; i < 11; i++) {
        x = (uint8_t)(i < 6 ? 0 : 10);
        y = (uint8_t)(3 + (i % 6) * 2);
        if (pig_dex & (1u << i)) {
            icon(x, y, UI_HEART_SM);
        } else if (pig_feral & (1u << i)) {
            text(x, y, "w");
        }
        if ((pig_dex | pig_feral) & (1u << i)) {
            mill_name(i, nm);
            text((uint8_t)(x + 2), y, nm);
        } else {
            text((uint8_t)(x + 2), y, "?????");
        }
    }
    text(1, 15, "Home");
    num(6, 15, home_pigs, 2);
    text(10, 15, "Wild");
    num(15, 15, mill_feral_count(), 2);
    text(1, 17, "A-next  w=wild");
}

static void draw_friends(void) {
    uint8_t i, k;
    char nm[16];
    clear_rows(0, 18);
    title("FRIENDS");
    for (i = 0; i < 6; i++) {
        friend_name(i, nm);
        text(1, (uint8_t)(2 + i * 2), nm);
        text(10, (uint8_t)(2 + i * 2), "Lore");
        num(15, (uint8_t)(2 + i * 2), lore_count(i), 1);
        text(16, (uint8_t)(2 + i * 2), "/5");
        for (k = 0; k < 10; k++) {
            if (friendship[i] >= (k + 1) * 10) icon((uint8_t)(1 + k), (uint8_t)(3 + i * 2), UI_HEART_SM); else text((uint8_t)(1 + k), (uint8_t)(3 + i * 2), "-");
        }
    }
    text(1, 15, "Talk and give gifts");
    text(1, 16, "to learn stories.");
    text(1, 17, "A-next");
}

static void bar(uint8_t x, uint8_t y, uint8_t v) {
    uint8_t i;
    for (i = 0; i < 5; i++) {
        icon((uint8_t)(x + i), y, v >= (i + 1) * 12 ? UI_EN_FULL : (v >= i * 12 + 6 ? UI_EN_HALF : UI_EN_EMPTY));
    }
}

static void draw_crew(void) {
    uint8_t i, y;
    clear_rows(0, 18);
    title("CREW");
    for (i = 0; i < 2; i++) {
        y = (uint8_t)(3 + i * 7);
        text(2, y, crew_name[i]);
        if (!crew_hired[i]) {
            text(2, (uint8_t)(y + 2), crew_can_hire(i) ? "Ready to hire!" : "Grow the farm...");
            text(2, (uint8_t)(y + 3), crew_can_hire(i) ? "Ask in the village" : "to earn their trust");
            continue;
        }
        icon(10, y, crew_mood(i) == 2 ? UI_FACE_HAPPY : (crew_mood(i) == 1 ? UI_FACE_OK : UI_FACE_SAD));
        num(13, y, crew_wage[i], 2);
        text(15, y, "g/day");
        text(2, (uint8_t)(y + 1), task_name[crew_task[i]]);
        text(1, (uint8_t)(y + 2), "F");
        bar(2, (uint8_t)(y + 2), crew_need[i][0]);
        text(8, (uint8_t)(y + 2), "R");
        bar(9, (uint8_t)(y + 2), crew_need[i][1]);
        text(14, (uint8_t)(y + 2), "U");
        bar(15, (uint8_t)(y + 2), crew_need[i][2]);
    }
    text(1, 16, "A-change task");
    if (crew_unpaid[0] || crew_unpaid[1]) {
        text(1, 17, "Wages are overdue!");
    } else {
        text(1, 17, "B-back");
    }
    style_text(0, (uint8_t)(3 + sel * 7), ">", 1, 0);
}

static void draw_furn(void) {
    uint8_t i;
    clear_rows(0, 18);
    title("BUNKHOUSE");
    for (i = 0; i < 6; i++) {
        text(2, (uint8_t)(3 + i * 2), furn_name[i]);
        if (furn & (1 << i)) {
            text(13, (uint8_t)(3 + i * 2), "owned");
        } else {
            num(12, (uint8_t)(3 + i * 2), furn_gold[i], 2);
            text(14, (uint8_t)(3 + i * 2), "g");
            if (furn_mat_n[i]) {
                text(16, (uint8_t)(3 + i * 2), "+");
                icon(17, (uint8_t)(3 + i * 2), furn_mat_item[i]);
                num(18, (uint8_t)(3 + i * 2), furn_mat_n[i], 1);
            }
        }
        text(2, (uint8_t)(4 + i * 2), furn_perk[i]);
    }
    cursor(3, 6, 2);
    text(1, 17, msgs[msg]);
}

static void draw_hire(void) {
    clear_rows(0, 18);
    title("NEW HIRE");
    text(2, 4, crew_name[who]);
    text(2, 7, "Sign-on");
    num(11, 7, crew_fee[who], 3);
    text(14, 7, "g");
    text(2, 9, "Daily wage");
    num(13, 9, crew_wage[who], 2);
    text(15, 9, "g");
    text(2, 12, "They bunk in the");
    text(2, 13, "barn and work the");
    text(2, 14, "farm each day.");
    text(1, 16, "A-hire  B-not now");
    text(1, 17, msgs[msg]);
}

static void draw_sound(void) {
    uint8_t i;
    clear_rows(0, 18);
    title("SOUND");
    text(1, 5, "Music volume");
    for (i = 0; i < 4; i++) {
        if (i < volume) icon((uint8_t)(3 + i * 3), 8, UI_HEART_SM); else text((uint8_t)(3 + i * 3), 8, "-");
    }
    text(1, 11, "L/R to change");
    text(1, 17, "B-back");
}

static void draw_shop(void) {
    uint8_t i;
    char nm[20];
    clear_rows(0, 18);
    title("HOBBS GENERAL");
    text(2, 2, "Sell crops");
    text(2, 3, "Sell finds");
    for (i = 0; i < CROPS; i++) {
        text(2, (uint8_t)(4 + i), crop_name[i]);
        text(11, (uint8_t)(4 + i), "seed");
        num(16, (uint8_t)(4 + i), seed_cost[i], 2);
        style_text(18, (uint8_t)(4 + i), "g", 1, 0);
    }
    text(2, 9, "Pig treat");
    num(16, 9, 15, 2);
    text(18, 9, "g");
    text(2, 10, "Hen feed");
    num(16, 10, 12, 2);
    text(18, 10, "g");
    text(2, 11, "Upgrade tool");
    upgrade_label(nm);
    text(2, 13, nm);
    num(14, 13, upgrade_cost(), 3);
    text(2, 12, "Leave");
    text(1, 14, "A-choose  B-leave");
    cursor(2, 11, 1);
    message();
}

static void hutch_preview(void) {
    uint8_t i, t;
    for (i = 0; i < 40; i++) shadow_OAM[i].y = 0;
    if (sel < ROSTER_MAX && roster_a[sel]) {
        t = roster_look(sel);
        shadow_OAM[0].y = 140; shadow_OAM[0].x = 150; shadow_OAM[0].tile = t; shadow_OAM[0].prop = 7;
        shadow_OAM[1].y = 140; shadow_OAM[1].x = 158; shadow_OAM[1].tile = (uint8_t)(t + 1); shadow_OAM[1].prop = 7;
    }
}

static void hutch_status(void) {
    clear_rows(15, 18);
    if (baby_news) {
        text(1, 15, "A baby was born!");
    } else if (preg_days) {
        text(1, 15, "Baby in");
        num(9, 15, preg_days, 1);
        text(11, 15, "days");
    } else if (first_pick != 255) {
        text(1, 15, "Pick the other");
    } else {
        text(1, 15, "Pick a parent");
    }
    text(1, 16, "L/R name");
    text(1, 17, "A-pick SEL-free");
    hutch_preview();
}

static void draw_hutch(void) {
    uint8_t i;
    char nm[20];
    clear_rows(0, 18);
    title("HUTCH");
    for (i = 0; i < ROSTER_MAX; i++) {
        if (roster_a[i]) {
            roster_nick(i, nm);
            text(2, (uint8_t)(3 + i * 2), nm);
            roster_name(i, nm);
            
            text(3, (uint8_t)(4 + i * 2), nm);
            if (i == first_pick) text(19, (uint8_t)(3 + i * 2), "1");
        } else {
            text(2, (uint8_t)(3 + i * 2), "empty");
        }
    }
    cursor(3, ROSTER_MAX, 2);
    hutch_status();
    SHOW_SPRITES;
}

static void draw_mood(void) {
    uint8_t a;
    char nm[20];
    clear_rows(0, 18);
    title("MOOD");
    text(1, 3, "Hunger");
    bar(8, 3, hunger);
    text(1, 5, "Fun");
    bar(8, 5, fun);
    icon(15, 4, mood_tier() == 2 ? UI_FACE_HAPPY : (mood_tier() == 1 ? UI_FACE_OK : UI_FACE_SAD));
    text(1, 7, "Today's whim");
    whim_line(nm);
    text(1, 8, nm);
    if (whim_ok) text(16, 8, "OK");
    text(1, 10, "Aspirations");
    for (a = 0; a < 3; a++) {
        asp_line(a, nm);
        text(1, (uint8_t)(11 + a), nm);
        num(10, (uint8_t)(11 + a), asp_prog(a), 3);
        if (asp_goal(a)) {
            text(13, (uint8_t)(11 + a), "/");
            num(14, (uint8_t)(11 + a), asp_goal(a), 3);
        } else {
            text(14, (uint8_t)(11 + a), "MAX");
        }
    }
    text(1, 17, "A-hutch");
}

static void draw_kitchen(void) {
    static const char *const km[7] = {"", "Yum, cooked!", "Missing food", "Jar emptied!", "Jar started!", "Jar is busy", "No crop"};
    uint8_t i;
    char nm[20];
    clear_rows(0, 18);
    title("KITCHEN");
    for (i = 0; i < 4; i++) {
        recipe_line(i, 0, nm);
        text(2, (uint8_t)(3 + i * 2), nm);
    }
    jar_label(nm);
    text(2, 11, nm);
    recipe_line(sel < 4 ? sel : 0, 1, nm);
    if (sel < 4) {
        text(1, 14, nm);
    } else {
        text(1, 14, "1 crop, 2 days");
    }
    text(1, 15, km[kmsg]);
    text(1, 17, "A-do  B-back");
    cursor(3, 5, 2);
}

static void draw_board(void) {
    static const char *const bm[4] = {"", "Delivered!", "Missing items", "Already done"};
    uint8_t i;
    char nm[20];
    clear_rows(0, 18);
    title("BULLETIN");
    for (i = 0; i < 3; i++) {
        board_line(i, nm);
        text(2, (uint8_t)(3 + i * 3), nm);
        if (bq_done & (1 << i)) {
            text(3, (uint8_t)(4 + i * 3), "DONE");
        } else {
            text(3, (uint8_t)(4 + i * 3), "Pays");
            num(8, (uint8_t)(4 + i * 3), board_reward(i), 4);
        }
    }
    text(1, 14, bm[kmsg]);
    text(1, 17, "A-deliver B-leave");
    cursor(3, 3, 3);
}

static void draw_fair(void) {
    uint8_t i;
    char nm[20];
    clear_rows(0, 18);
    fair_name(nm);
    title(nm);
    if (fair_state) {
        text(1, 4, "Your score");
        num(13, 4, f_score, 3);
        text(1, 6, "Rivals");
        num(8, 6, f_r[0], 3);
        num(12, 6, f_r[1], 3);
        num(16, 6, f_r[2], 3);
        text(1, 9, "You placed");
        num(12, 9, f_rank, 1);
        text(1, 11, f_rank == 1 ? "BLUE RIBBON! 200" : (f_rank == 2 ? "Red ribbon. 100" : (f_rank == 3 ? "Yellow ribbon. 40" : "No prize this year")));
        text(1, 14, "Ribbons");
        num(9, 14, ribbons, 2);
        text(1, 17, "A-done");
        return;
    }
    if (cal_season() == 0) {
        for (i = 0; i < ROSTER_MAX; i++) {
            if (roster_a[i]) {
                roster_nick(i, nm);
                text(2, (uint8_t)(3 + i * 2), nm);
                roster_name(i, nm);
                text(3, (uint8_t)(4 + i * 2), nm);
            } else {
                text(2, (uint8_t)(3 + i * 2), "empty");
            }
        }
        cursor(3, ROSTER_MAX, 2);
        text(1, 15, "Pick your best pig!");
    } else {
        text(1, 5, cal_season() == 1 ? "Enter your best fish" : (cal_season() == 2 ? "Show off your crops" : "Bring your cooking"));
        text(1, 8, "Press A to enter");
    }
    text(1, kmsg ? 16 : 17, kmsg ? "Nothing to enter!" : "A-enter  B-skip");
}

static void show(void);

static void draw_help_list(void) {
    uint8_t i, n = help_count(), id;
    char buf[20];
    clear_rows(0, 18);
    text(1, 0, "GUIDE");
    num(12, 0, n, 2);
    text(15, 0, "tips");
    if (sel >= n) sel = (uint8_t)(n ? n - 1 : 0);
    if (sel < help_top) help_top = sel;
    if (sel >= help_top + 13) help_top = (uint8_t)(sel - 12);
    for (i = 0; i < 13 && help_top + i < n; i++) {
        id = help_nth((uint8_t)(help_top + i));
        help_title(id, buf);
        text(3, (uint8_t)(2 + i), buf);
        if (help_is_new(id)) {
            text(1, (uint8_t)(2 + i), "!");
        }
    }
    text(0, (uint8_t)(2 + sel - help_top), ">");
    text(1, 16, "A-read  B-back");
    text(1, 17, "! new tip");
}

static void draw_help_page(void) {
    uint8_t i;
    char buf[20];
    clear_rows(0, 18);
    help_title(help_topic, buf);
    text(1, 0, buf);
    for (i = 0; i < 13; i++) {
        help_line(help_topic, help_page, i, buf);
        text(1, (uint8_t)(2 + i), buf);
    }
    text(1, 16, help_page + 1 < help_page_count(help_topic) ? "A-next  B-list" : "A-done  B-list");
    num(15, 17, (uint8_t)(help_page + 1), 1);
    text(16, 17, "/");
    num(17, 17, help_page_count(help_topic), 1);
}

static uint8_t help_input(uint8_t pressed) {
    uint8_t n = help_count();
    if (screen == SC_HELPPAGE) {
        if (pressed & J_B) {
            screen = SC_HELP;
            draw_help_list();
        } else if (pressed & (J_A | J_START | J_RIGHT)) {
            sound_effect();
            if (help_page + 1 < help_page_count(help_topic)) {
                help_page++;
                draw_help_page();
            } else {
                screen = SC_HELP;
                draw_help_list();
            }
        } else if ((pressed & J_LEFT) && help_page > 0) {
            help_page--;
            draw_help_page();
        }
        return SECTION_MENU;
    }
    if (pressed & J_B) {
        if (help_lib) {
            return SECTION_TOWN;
        }
        screen = SC_MAIN;
        sel = 7;
        show();
    } else if ((pressed & J_UP) && sel > 0) {
        sel--;
        draw_help_list();
    } else if ((pressed & J_DOWN) && sel + 1 < n) {
        sel++;
        draw_help_list();
    } else if (pressed & (J_A | J_START)) {
        help_topic = help_nth(sel);
        help_mark_seen(help_topic);
        help_page = 0;
        screen = SC_HELPPAGE;
        sound_effect();
        draw_help_page();
    }
    return SECTION_MENU;
}

static void show(void) {
    HIDE_SPRITES;
    if (screen == SC_HELP) {
        draw_help_list();
        return;
    }
    if (screen == SC_HELPPAGE) {
        draw_help_page();
        return;
    }
    if (screen == SC_BOARD) {
        draw_board();
        return;
    }
    if (screen == SC_FAIR) {
        draw_fair();
        return;
    }
    if (screen == SC_MOOD) {
        draw_mood();
        return;
    }
    if (screen == SC_KITCHEN) {
        draw_kitchen();
        return;
    }
    switch (screen) {
    case SC_HUTCH: draw_hutch(); break;
    case SC_BAG: draw_bag(); break;
    case SC_FARM: draw_farm(); break;
    case SC_CREW: draw_crew(); break;
    case SC_SOUND: draw_sound(); break;
    case SC_SHOP: draw_shop(); break;
    case SC_FURN: draw_furn(); break;
    case SC_HIRE: draw_hire(); break;
    case SC_SKILL: draw_skill(); break;
    case SC_PIGS: draw_pigs(); break;
    case SC_FRIENDS: draw_friends(); break;
    default: draw_main(); break;
    }
}

void menu_enter(void) BANKED {
    static const palette_color_t pal[4] = {RGB(18, 26, 31), RGB(31, 31, 31), RGB(28, 5, 4), RGB(3, 5, 14)};
    static const uint8_t blank[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t row[20];
    uint8_t y;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    move_bkg(0, 0);
    set_bkg_palette(1, 1, pal);
    VBK_REG = 1;
    set_bkg_data(128, FONT_TILE_COUNT, font_tiles);
    set_bkg_data(0, ICON_COUNT, icon_tiles);
    VBK_REG = 0;
    set_bkg_data(128, 1, blank);
    memset(row, 1, sizeof(row));
    for (y = 0; y < 18; y++) {
        VBK_REG = 1;
        set_bkg_tiles(0, y, 20, 1, row);
        VBK_REG = 0;
    }
    style_fill(128);
    sel = 0;
    msg = 0;
    screen = menu_request == MENU_SHOP ? SC_SHOP : (menu_request == MENU_BOARD ? SC_BOARD : (menu_request == MENU_FAIR ? SC_FAIR : SC_MAIN));
    fair_state = 0;
    kmsg = 0;
    help_lib = 0;
    if (menu_request == MENU_HELP) {
        screen = SC_HELP;
        help_lib = 1;
        help_top = 0;
    }
    if (menu_request == MENU_KITCHEN) {
        screen = SC_KITCHEN;
    }
    if (menu_request == MENU_HIRE0 || menu_request == MENU_HIRE1) {
        screen = SC_HIRE;
        who = (uint8_t)(menu_request - MENU_HIRE0);
    }
    show();
    SHOW_BKG;
    DISPLAY_ON;
}

static void sell_crops(void) {
    uint16_t total = 0;
    uint8_t k;
    for (k = 0; k < CROPS; k++) {
        total = (uint16_t)(total + crops[k] * crop_sell[k]);
        crops[k] = 0;
    }
    if (total) {
        gold_add(total);
        msg = 1;
        sound_chime();
    } else {
        msg = 4;
    }
}

static uint16_t item_sell_of(uint8_t k) {
    return item_sell(k);
}

static void sell_finds(void) {
    uint16_t total = 0;
    uint8_t k;
    for (k = 0; k < ITEMS; k++) {
        if (k == IT_PELLET || k == IT_GLOW || k == IT_MSEED) {
            continue;
        }
        total = (uint16_t)(total + items[k] * item_sell_of(k));
        if (item_sell_of(k)) {
            items[k] = 0;
        }
    }
    if (total) {
        gold_add(total);
        msg = 1;
        sound_chime();
    } else {
        msg = 4;
    }
}

static uint8_t shop_action(void) {
    if (sel == 0) {
        sell_crops();
    } else if (sel == 1) {
        sell_finds();
    } else if (sel < 7) {
        uint8_t k = (uint8_t)(sel - 2);
        if (gold < seed_cost[k]) {
            msg = 3;
        } else if (seeds[k] >= 99) {
            msg = 5;
        } else {
            gold -= seed_cost[k];
            seeds[k]++;
            msg = 2;
        }
    } else if (sel == 7) {
        if (gp_happy >= 5) msg = 5; else if (gold < 15) msg = 3; else { gold -= 15; gp_happy++; msg = 2; }
    } else if (sel == 8) {
        if (hen_happy >= 5) msg = 5; else if (gold < 12) msg = 3; else { gold -= 12; hen_happy++; msg = 2; }
    } else if (sel == 9) {
        uint8_t r = upgrade_try();
        msg = r == 0 ? 14 : (r == 1 ? 15 : (r == 2 ? 16 : (r == 3 ? 3 : 17)));
        draw_shop();
    } else {
        return SECTION_TOWN;
    }
    title("HOBBS GENERAL");
    message();
    return SECTION_MENU;
}

static uint8_t furn_buy(void) {
    if (furn & (1 << sel)) {
        msg = 9;
    } else if (gold < furn_gold[sel]) {
        msg = 3;
    } else if (furn_mat_n[sel] && items[furn_mat_item[sel]] < furn_mat_n[sel]) {
        msg = 10;
    } else {
        gold -= furn_gold[sel];
        if (furn_mat_n[sel]) {
            items[furn_mat_item[sel]] -= furn_mat_n[sel];
        }
        furn |= (uint8_t)(1 << sel);
        msg = 2;
        sound_chime();
    }
    draw_furn();
    return SECTION_MENU;
}

uint8_t menu_frame(uint8_t keys, uint8_t prev) BANKED {
    uint8_t pressed = (uint8_t)(keys & ~prev);
    uint8_t count = 0, top = 2, step = 1;
    sound_music(0);
    if (screen == SC_HELP || screen == SC_HELPPAGE) {
        return help_input(pressed);
    }
    switch (screen) {
    case SC_MAIN: count = 8; top = 2; step = 2; break;
    case SC_SHOP: count = 10; top = 2; step = 1; break;
    case SC_FURN: count = 6; top = 3; step = 2; break;
    case SC_CREW: count = 2; top = 3; step = 7; break;
    case SC_BAG: count = bag_n; top = 9; step = 1; break;
    case SC_HUTCH: count = ROSTER_MAX; top = 3; step = 2; break;
    case SC_BOARD: count = 3; top = 3; step = 3; break;
    case SC_FAIR: count = cal_season() == 0 ? ROSTER_MAX : 1; top = 3; step = 2; break;
    case SC_KITCHEN: count = 5; top = 3; step = 2; break;
    default: break;
    }
    if (pressed & (J_UP | J_DOWN)) {
        if (count && (pressed & J_UP) && sel > 0) {
            sel--;
        } else if (count && (pressed & J_DOWN) && sel + 1 < count) {
            sel++;
        } else {
            return SECTION_MENU;
        }
        msg = 0;
        if (screen == SC_BOARD) { cursor(3, 3, 3); }
        else if (screen == SC_FAIR && !fair_state && cal_season() == 0) { cursor(3, ROSTER_MAX, 2); }
        else if (screen == SC_KITCHEN) { kmsg = 0; draw_kitchen(); }
        else if (screen == SC_HUTCH) { cursor(3, ROSTER_MAX, 2); hutch_preview(); }
        else if (screen == SC_SHOP) { cursor(2, 10, 1); message(); }
        else if (screen == SC_FURN) { cursor(3, 6, 2); clear_rows(17, 18); }
        else if (screen == SC_CREW) { cursor(3, 2, 7); }
        else if (screen == SC_BAG) {
            uint8_t old = bag_top;
            bag_build();
            if (old != bag_top) draw_bag(); else { bag_cursor(); clear_rows(17, 18); text(1, 17, "A-eat  B-back"); }
        }
        else cursor(top, count, step);
    } else if (screen == SC_KITCHEN && sel == 4 && (pressed & (J_LEFT | J_RIGHT))) {
        if ((pressed & J_LEFT) && jar_pick > 0) jar_pick--;
        if ((pressed & J_RIGHT) && jar_pick < 3) jar_pick++;
        kmsg = 0;
        draw_kitchen();
    } else if (screen == SC_HUTCH && (pressed & (J_LEFT | J_RIGHT)) && roster_a[sel]) {
        roster_rename(sel, (int8_t)((pressed & J_LEFT) ? -1 : 1));
        draw_hutch();
    } else if (screen == SC_HUTCH && (pressed & J_SELECT)) {
        if (roster_a[sel]) {
            roster_release(sel);
            first_pick = 255;
            draw_hutch();
        }
    } else if (screen == SC_SOUND && (pressed & (J_LEFT | J_RIGHT))) {
        if ((pressed & J_LEFT) && volume > 0) volume--;
        if ((pressed & J_RIGHT) && volume < 4) volume++;
        music_volume(volume);
        sound_effect();
        draw_sound();
    } else if (pressed & J_B) {
        if (screen == SC_MAIN || screen == SC_SHOP || screen == SC_HIRE || screen == SC_KITCHEN || screen == SC_BOARD || screen == SC_FAIR) {
            return SECTION_TOWN;
        }
        screen = SC_MAIN;
        sel = 0;
        show();
    } else if (pressed & (J_A | J_START)) {
        if (screen == SC_SHOP) {
            return shop_action();
        }
        if (screen == SC_FURN) {
            return furn_buy();
        }
        if (screen == SC_BAG) {
            uint8_t id = sel < bag_n ? bag_ids[sel] : 255;
            if (id != 255 && item_energy(id) && items[id]) {
                items[id]--;
                energy_gain(item_energy(id));
                needs_eat((uint8_t)(item_energy(id) / 2 + 5));
                msg = 12;
                sound_chime();
            } else {
                msg = 13;
            }
            draw_bag();
            return SECTION_MENU;
        }
        if (screen == SC_CREW) {
            if (crew_hired[sel]) {
                crew_task[sel] = (uint8_t)(crew_task[sel] >= 5 ? 0 : crew_task[sel] + 1);
                sound_effect();
                draw_crew();
            }
            return SECTION_MENU;
        }
        if (screen == SC_HIRE) {
            if (crew_hired[who]) {
                return SECTION_TOWN;
            }
            if (gold < crew_fee[who]) {
                msg = 3;
            } else {
                gold -= crew_fee[who];
                crew_hire(who);
                msg = 8;
                sound_chime();
            }
            draw_hire();
            return SECTION_MENU;
        }
        if (screen == SC_BOARD) {
            {
                uint8_t r = board_turn(sel);
                kmsg = r == 0 ? 1 : (r == 1 ? 2 : 3);
            }
            draw_board();
            return SECTION_MENU;
        }
        if (screen == SC_FAIR) {
            if (fair_state) {
                return SECTION_TOWN;
            }
            if (fair_run(sel)) {
                fair_state = 1;
                kmsg = 0;
            } else {
                kmsg = 1;
            }
            draw_fair();
            return SECTION_MENU;
        }
        if (screen == SC_KITCHEN) {
            kmsg = sel < 4 ? (uint8_t)(cook(sel) ? 1 : 2) : jar_action();
            draw_kitchen();
            return SECTION_MENU;
        }
        if (screen == SC_HUTCH) {
            if (roster_a[sel]) {
                if (first_pick == 255) {
                    first_pick = sel;
                } else {
                    if (roster_breed(first_pick, sel)) sound_chime();
                    first_pick = 255;
                }
                draw_hutch();
            }
            return SECTION_MENU;
        }
        if (screen == SC_MAIN) {
            sound_effect();
            switch (sel) {
            case 0: screen = SC_BAG; sel = 0; bag_top = 0; msg = 0; break;
            case 1: screen = SC_FARM; break;
            case 2: screen = SC_CREW; sel = 0; break;
            case 3: screen = SC_FURN; sel = 0; msg = 0; break;
            case 4: return SECTION_BOOK;
            case 5: msg = save_game() ? 6 : 7; message_now(); break;
            case 6: screen = SC_SOUND; break;
            default: screen = SC_HELP; sel = 0; help_top = 0; break;
            }
            if (sel != 5 || screen != SC_MAIN) {
                show();
            }
        } else if (screen == SC_FARM) {
            screen = SC_SKILL;
            show();
        } else if (screen == SC_SKILL) {
            screen = SC_PIGS;
            show();
        } else if (screen == SC_PIGS) {
            screen = SC_FRIENDS;
            show();
        } else if (screen == SC_FRIENDS) {
            screen = SC_MOOD;
            show();
        } else if (screen == SC_MOOD) {
            screen = SC_HUTCH;
            sel = 0;
            first_pick = 255;
            show();
        } else {
            screen = SC_MAIN;
            sel = 0;
            show();
        }
    }
    return SECTION_MENU;
}
