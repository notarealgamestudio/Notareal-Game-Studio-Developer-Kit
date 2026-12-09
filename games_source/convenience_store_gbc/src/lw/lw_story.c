/* Lakewood, Chapter 1 ("Rain on South Tacoma Way"): who stands where, what they say, what things do.
 *
 * Stage 0  Steve outside the store: Sharma Spice got robbed again.
 * Stage 1  Mr. Sharma asks Austin to stop 3 shoplifters at his own store first ("show them we fight back").
 * Stage 2  ...3 thieves caught (rt_stats.kills) -> Sharma pays $50 and sends him to the mandir.
 * Stage 3  Pandit-ji: the shop owners want a network. The Hindu Defense League is founded.
 * Stage 4  Chapter 1 done; Tacoma (Chapter 2) is teased at the bus stop and the I-5 on-ramp.
 */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "lw/story_int.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/life.h"
#include "shared/sound.h"

uint8_t story_stage;
uint8_t story_dream_ctx;


/* Dani wears palette 5 in Lakewood; the pandit wears it (saffron) in the mandir */
static const palette_color_t dani_pal[4] = {0, RGB(3, 2, 3), RGB(27, 19, 14), RGB(6, 22, 10)};
static const palette_color_t saffron_pal[4] = {0, RGB(3, 2, 2), RGB(22, 14, 8), RGB(30, 15, 3)};
static const palette_color_t rhett_pal[4] = {0, RGB(3, 2, 3), RGB(25, 19, 14), RGB(26, 26, 28)};

void story_spawn(uint8_t map) BANKED {
    lw_actor_t *a;
    set_sprite_palette(SPAL_SAFFRON, 1, map == MAP_TEMPLE ? saffron_pal : IN_ATLANTA(map) ? rhett_pal : dani_pal);
    ch9_spawn(map);          /* the Extra (Chapter 9) repaints palette 5 where it appears */
    side_spawn(map);         /* Mrs. Okafor, Anjali */
    ch11_spawn(map);         /* blacksite contractors */
    places_spawn(map);       /* residents, clerks, the D&D group */
    switch (map) {
    case MAP_LAKEWOOD:
        if (gs.chapter >= 6 && !FLAG(F_DANI_GONE) && !FLAG(F_DANI_HIT)) {
            /* Austin's ex, waiting by her car in the Towne Center lot */
            a = actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_MALL_LOT_X, SPOT_LAKEWOOD_MALL_LOT_Y), SPAL_SAFFRON, T_DANI);
            if (a) a->dir = DIR_LEFT;
        }
        a = actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_STEVE_X, SPOT_LAKEWOOD_STEVE_Y), SPAL_STEVE, T_STEVE);
        a = actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_MH_STAND_X + 1, SPOT_LAKEWOOD_MH_STAND_Y), SPAL_PED_B, T_LUNA);
        if (a) a->dir = DIR_LEFT;
        if (gs.chapter == 6 && FLAG(F_M1_DONE) && !FLAG(F_M2_DONE)) {
            actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_STORE_DOOR_X + 2, SPOT_LAKEWOOD_STORE_DOOR_Y + 2), SPAL_PED_A, T_PRICE);
        }
        if (gs.chapter == 5) {
            /* faction contacts wait outside Quick Mart: neutral ground */
            if (!FLAG(F_MET_TEO)) actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_STORE_DOOR_X - 2, SPOT_LAKEWOOD_STORE_DOOR_Y + 2), SPAL_PED_B, T_TEO);
            if (!FLAG(F_MET_PRICE)) actor_add(A_STORY, MPOS(SPOT_LAKEWOOD_STORE_DOOR_X + 2, SPOT_LAKEWOOD_STORE_DOOR_Y + 2), SPAL_PED_A, T_PRICE);
        }
        if (gs.chapter >= 3) {
            /* the windowless van from the pedestrians' gossip, parked on Steilacoom Blvd */
            a = actor_add(A_CAR, (uint16_t)SPOT_LAKEWOOD_VAN_X * 16 + 16, (uint16_t)SPOT_LAKEWOOD_VAN_Y * 16 + 8, SPAL_CAR_B, T_VAN);
            if (a) a->dir = DIR_RIGHT;
        }
        break;
    case MAP_SPICE:
        actor_add(A_STORY, MPOS(SPOT_SPICE_REGISTER_X, SPOT_SPICE_REGISTER_Y - 1), SPAL_PED_A, T_SHARMA);
        break;
    case MAP_CLINIC:
        actor_add(A_STORY, MPOS(SPOT_CLINIC_DOCTOR_X, SPOT_CLINIC_DOCTOR_Y), SPAL_COP, T_DOCTOR);
        break;
    case MAP_TEMPLE:
        actor_add(A_STORY, MPOS(SPOT_TEMPLE_PRIEST_X, SPOT_TEMPLE_PRIEST_Y), SPAL_SAFFRON, T_PANDIT);
        break;
    case MAP_HOME:
        actor_add(A_STORY, MPOS(5, 3), SPAL_PED_B, T_MOM);
        break;
    case MAP_QM2:
        actor_add(A_STORY, MPOS(SPOT_QM2_REGISTER_X, SPOT_QM2_REGISTER_Y - 1), SPAL_PED_B, T_KEMI);
        if (!FLAG(F_RHETT_STAY)) actor_add(A_STORY, MPOS(SPOT_QM2_RHETT_X, SPOT_QM2_RHETT_Y), SPAL_SAFFRON, T_RHETT);
        break;
    case MAP_LOFT:
        if (!FLAG(F_ESCAPED)) actor_add(A_STORY, MPOS(SPOT_LOFT_RHETT_X, SPOT_LOFT_RHETT_Y), SPAL_SAFFRON, T_RHETT);
        break;
    case MAP_HOTEL:
        ch8_spawn();
        break;
    case MAP_BASEMENT:
        actor_add(A_STORY, MPOS(SPOT_BASEMENT_GRAVE_X, SPOT_BASEMENT_GRAVE_Y), SPAL_PED_A, T_GRAVE);
        break;
    case MAP_OFFICE:
        if (FLAG(F_ANALYSTS_GONE)) break;
        actor_add(A_STORY, MPOS(SPOT_OFFICE_VANE_X, SPOT_OFFICE_VANE_Y), SPAL_CAR_A, T_VANE);
        ch10_spawn();
        break;
    case MAP_SET:
        end_spawn();
        break;
    }
}

static const char *const ped_lines[16] = {
    "Traffic on Bridgeport is the real crime in this city.",
    "Moonlight Holler tomatoes. Changed my life. Not even joking.",
    "JBLM jets again. My windows are rattling.",
    "I'm not lost. I'm exploring Lakewood. On purpose.",
    "Some online therapist told my cousin his whole life was wrong. Charged him two hundred bucks for it.",
    "Rain again. Must be a day ending in Y.",
    "Did you see that van with no windows on Steilacoom? Twice today.",
    "Sharma Spice got hit again. Somebody needs to do something.",
    "Quick Mart has the Moonlight Holler stuff now. Best produce in the state.",
    "I swear the traffic cameras blinked at me.",
    "Taco truck by the spice shop. Trust me.",
    "Watch your pockets on South Tacoma Way after dark.",
    "My grandma only buys Moonlight Holler okra. She's 94 and still beats me at cards.",
    "Gravelly Lake is pretty. Don't swim in it.",
    "Heard Steve knows everybody. Like, everybody.",
    "You ever feel like you're in a video game? No? Just me?",
};


/* Atlanta strangers get their own lines (the Lakewood ones still play in Lakewood) */
static const char *const atl_lines[8] = {
    "The Connector at five o'clock is a spiritual test.",
    "Moonlight Holler ships here now? My aunt drove to the park just for the okra.",
    "Hartsfield is the busiest airport in the world and I've never once been on time.",
    "Don't call it Hotlanta. Nobody here calls it Hotlanta.",
    "Westside's changed. Got a loft on every corner and nobody I know can afford one.",
    "There's a guy in a white mask in the park every day. Just standing. Waiting for a cue.",
    "Somebody's filming on Peachtree again. Movie, I think. Always a movie.",
    "Quick Mart number two? The one with the weird shelf? I like that place.",
};

void reality_add(int8_t d) BANKED {
    int16_t r = (int16_t)gs.reality + d;
    gs.reality = r < 0 ? 0 : r > 99 ? 99 : (uint8_t)r;
    ui_hud();
}

/* the menu behind st_choose(): ui_name / ui_text were filled by the caller, in the caller's own bank */
uint8_t st_menu(void) BANKED {
    uint8_t c = ui_menu();
    return c == 255 ? 0 : c;
}

void st_restore(int8_t r) BANKED {
    if (gs.reality < 70) reality_add(r);
}

void st_backdrop(void) BANKED {
    far_load_ui();
    ui_load();
    ui_bg_clear(0x0F);
    HIDE_SPRITES;
    SHOW_BKG;
    DISPLAY_ON;
}

void story_talk(lw_actor_t *a) BANKED {
    switch (a->talk) {
    case T_STEVE: steve_talk(); break;
    case T_SHARMA:
        if (gs.inv[IT_CUKE]) {
            SAY("MR. SHARMA", "Cucumbers? Moonlight Holler seed, I can tell by the color. $15 each, cash.");
            items_sell_cukes();
        } else if (gs.chapter >= 10 && !FLAG(F_BASQ_HINT)) side_sharma_hint();
        else sharma_talk();
        break;
    case T_MARROW:
        if (map_id == MAP_SET) end_talk();
        else ch10_marrow();
        break;
    case T_OKAFOR: side_okafor(); break;
    case T_ANJALI: side_anjali(); break;
    case T_DOCTOR: doctor_talk(); break;
    case T_PANDIT: pandit_talk(); break;
    case T_MOM:
        SAY("MOM", "Did you eat? Take these Moonlight Holler apples. From the good farm, not the store-brand junk.");
        life.hunger = LIFE_MAX;
        st_restore(3);
        MSG("FED");
        break;
    case T_VANE:
        if (map_id == MAP_SET) end_talk();
        else if (gs.chapter == 11 && !FLAG(F_SESSION4)) ch11_vane();
        else if (gs.chapter >= 10) ch10_vane();
        else vane_talk();
        break;
    case T_RESIDENT:
    case T_CLERK:
    case T_DM:
    case T_PLAYER:
        places_talk(a->talk);
        break;
    case T_GUARD:
    case T_GUARD + 1:
    case T_GUARD + 2:
        ch11_guard((uint8_t)(a->talk - T_GUARD));
        break;
    case T_TEO:
        teo_talk();
        break;
    case T_DANI:
        dani_talk();
        break;
    case T_RHETT:
        rhett_talk();
        break;
    case T_KEMI:
        SAY("KEMI", FLAG(F_QM2_SEEN) ? "Welcome to Quick Mart number two. Same as number one. Don't ask about the shelf."
                                     : "Welcome to Quick Mart.");
        break;
    case T_EXTRA:
        ch9_extra();
        break;
    case T_GRAVE:
        if (ch9_grave()) break;
        SAY("GRAVE", "You found the Basement. Most people just find the chat. Sit anywhere. Everybody here is watching somebody.");
        break;
    case T_PRICE:
        price_talk();
        break;
    case T_BEN:
    case T_SAMURAI:
        ch8_talk(a->talk);
        break;
    case T_VAN:
        SAY("", "A van with no windows. Engine running. Washington plates you can't quite read.");
        SAY("AUSTIN", "Same van as Tuesday. Same spot. Same nobody inside.");
        if (!FLAG(C_FIRST + 1)) {
            FLAG_SET(C_FIRST + 1);
            reality_add(-3);
            MSG("CLUE: VAN");
        }
        break;
    case T_LUNA:
        SAY("LUNA", "Moonlight Holler Farms! Grown in the holler, picked by moonlight. Best produce you will ever eat.");
        break;
    default:
        strcpy(ui_name, "");
        if (gs.watched) {
            SAY("", "They hold up a phone instead of answering. The little red light is on.");
            reality_add(-1);
            break;
        }
        if (FLAG(F_SCRIPT_ON)) {
            static const char *const roles[5] = {"STRANGER", "BARISTA", "LOVER", "ENEMY", "EXTRA"};
            strcpy(ui_name, roles[gta_role(a->talk)]);
            strcat(ui_name, " L");
            ui_name[strlen(ui_name) + 1] = 0;
            ui_name[strlen(ui_name)] = (char)('0' + (a->talk & 7) + 1);
            if (!FLAG(F_BET_BEN)) reality_add(-1);     /* Ben's Interpretation: read the cards without losing yourself */
        } else if (gs.reality < 40) {
            /* low Reality: Austin starts seeing the script behind people */
            strcpy(ui_name, "(LINE 4)");
            reality_add(-1);
        }
        if (FLAG(F_DETECT_ON)) {
            ch9_scan(a->talk);
            strcpy(ui_name, "");
        }
        strcpy(ui_text, map_id == MAP_ATLANTA ? atl_lines[a->talk & 7] : ped_lines[a->talk & 15]);
        ui_dialog();
        if (FLAG(F_DETECT_ON)) {
            ch9_break(a->talk);
            break;
        }
        if ((gs.chapter >= 3 && !FLAG(C_FIRST)) || (gs.reality < 50 && (sys_time & 3) == 0)) {
            /* manufactured coincidences: the exact same line, twice */
            strcpy(ui_name, "");
            strcpy(ui_text, map_id == MAP_ATLANTA ? atl_lines[a->talk & 7] : ped_lines[a->talk & 15]);
            ui_dialog();
            SAY("AUSTIN", "...They just said that twice. Word for word.");
            reality_add(-2);
            if (gs.chapter >= 3 && !FLAG(C_FIRST)) {
                FLAG_SET(C_FIRST);
                MSG("CLUE: SAME LINE");
            }
        }
        break;
    }
}

void st_buy_food(uint8_t price, uint8_t food, uint8_t energy, const char *done) BANKED {
    if (life.money < price) {
        MSG("NO CASH");
        return;
    }
    life.money -= price;
    life.hunger = life.hunger + food > LIFE_MAX ? LIFE_MAX : life.hunger + food;
    life.energy = life.energy + energy > LIFE_MAX ? LIFE_MAX : life.energy + energy;
    strcpy(ui_text, done);
    ui_hud_msg();
    sound_chime();
}

uint8_t story_use(uint8_t mx, uint8_t my, uint8_t meta) BANKED {
    uint8_t c;
    (void)mx;
    (void)my;
    if (places_use(mx, my, meta)) return 0;     /* arcade cabinets, the claw, the vault, the garden */
    switch (meta) {
    case MT_PRODUCE_STAND:
        SAY("LUNA", "Bag of Moonlight Holler veggies, three bucks. Fills you up and clears your head.");
        st_buy_food(3, 14, 4, "MH FRESH");
        st_restore(3);
        break;
    case MT_TACO_TRUCK:
        SAY("TACO TRUCK", "Al pastor, four dollars. Best in Pierce County.");
        st_buy_food(4, LIFE_MAX, 0, "YUM TACO");
        break;
    case MT_BENCH:
        life.energy = life.energy + 6 > LIFE_MAX ? LIFE_MAX : life.energy + 6;
        MSG("RESTED");
        break;
    case MT_BUS_STOP:
        if (map_id == MAP_ATLANTA) {
            c = st_choose("FLY HOME?", "Fly to SeaTac $100\nStay");
            if (c == 0) return fly(0);
            break;
        }
        if (gs.chapter >= 7 || FLAG(F_M2_DONE)) {
            c = st_choose("LINK TO SEATAC", "Fly to Atlanta\nStay");
            if (c == 0) return fly(1);
            break;
        }
        SAY("BUS STOP", "Route 2 - Tacoma Dome Station.\n(Chapter 2: the bus is not running yet.)");
        break;
    case MT_BED:
        if (FLAG(F_SESSION1) && gs.chapter == 1) {
            SAY("AUSTIN", "Just close your eyes. Don't think about the couch. Don't think about the cameras.");
            life.energy = LIFE_MAX;
            return start_chapter2();
        }
        st_restore(4);
        SAY("AUSTIN", "Just a couple hours. The shop can wait.");
        life.energy = LIFE_MAX;
        if (sv_save(gs.slot < 3 ? gs.slot : 0)) MSG("SAVED");
        else MSG("SLEPT");
        break;
    case MT_MH_CRATE:
        SAY("CRATE", "MOONLIGHT HOLLER FARMS. Grown slow, picked by moonlight. Best produce in the Northwest.");
        break;
    case MT_REGISTER:
    case MT_COUNTER:
        if (map_id == MAP_SPICE) sharma_talk();
        else if (map_id == MAP_CLINIC) doctor_talk();
        break;
    case MT_CAM_POLE:
        SAY("", "A camera on a pole across the street from Quick Mart. Pointed straight at your door.");
        if (gs.chapter >= 3 && !FLAG(C_FIRST + 2)) {
            SAY("AUSTIN", "Who put that there? The city? The landlord? Nobody asked me.");
            FLAG_SET(C_FIRST + 2);
            reality_add(-3);
            MSG("CLUE: CAMERA");
        }
        break;
    case MT_COUCH:
        if (map_id == MAP_LOFT) loft_couch();
        if (map_id == MAP_OFFICE) {
            if (gs.chapter >= 10 && !FLAG(F_ANALYSTS_GONE)) ch10_vane();
            else vane_talk();
        }
        break;
    case MT_CANVAS:
        side_canvas();
        break;
    case MT_BASE_GATE:
        return ch11_base_gate();
    case MT_THRONE:
        if (gs.chapter >= 13) end_talk();
        else SAY("", "A throne made of folding chairs, velvet and gaffer tape. It's waiting for someone.");
        break;
    case MT_PAINTING:
        SAY("", "A painting of an eye. Underneath, in small letters: CECI N'EST PAS MOI.");
        reality_add(-1);
        break;
    case MT_EXAM_BED:
        doctor_talk();
        break;
    case MT_ALTAR:
        SAY("", "A small Shiva lingam, fresh marigolds, a bowl of Moonlight Holler fruit. You feel calmer.");
        st_restore(2);
        life.energy = life.energy + 2 > LIFE_MAX ? LIFE_MAX : life.energy + 2;
        break;
    case MT_SPICE_SHELF:
        if (map_id == MAP_QM2) {
            SAY("", "One shelf at Quick Mart #2 is wrong. Spices where the chips should be. Like someone built the set from memory.");
            reality_add(-1);
            break;
        }
        SAY("", "Turmeric, hing, kasuri methi. Half the jars are empty since the robbery.");
        break;
    case MT_FRIDGE:
        SAY("", "Mostly Moonlight Holler yogurt and leftover dal.");
        break;
    case MT_WALL_TV:
        if (map_id == MAP_LOFT) {
            SAY("", "The TV shows this room. From above. The little red light is on.");
            reality_add(-2);
            break;
        }
        if (map_id == MAP_BASEMENT) {
            SAY("", "Forty feeds. Quick Mart. Quick Mart #2. A loft. A couch. Someone's kitchen.");
            break;
        }
        SAY("TV", "...Lakewood police report a string of robberies along South Tacoma Way. Officials urge calm...");
        break;
    case MT_DESK:
        if (map_id == MAP_LOFT) {
            loft_desk();
            break;
        }
        if (FLAG(F_ISLAND_CARD)) {
            SAY("", "The black card sits on the laptop. THE ISLAND CLUB. You are on the list. No address. No phone number.");
            break;
        }
        SAY("", "Austin's laptop. Unread email from Dr. Odile Vane: \"Your next session is confirmed. Fee: $200. Let's play.\"");
        break;
    case MT_TABLE:
        if (map_id == MAP_HOTEL && gs.chapter >= 8) {
            ch8_table();
            break;
        }
        SAY("", "A stack of bills and a Moonlight Holler farm calendar.");
        break;
    }
    ui_hud();
    return 0;
}

uint8_t story_door(uint8_t mx, uint8_t my) BANKED {
    if (map_id == MAP_LOFT && FLAG(F_PHONE_BACK) && !FLAG(F_ESCAPED)) return loft_escape();
    if (map_id == MAP_HOTEL) ch8_hotel_exit();
    if (map_id == MAP_LAKEWOOD && mx == SPOT_LAKEWOOD_ESTATE_DOOR_X && my == SPOT_LAKEWOOD_ESTATE_DOOR_Y) {
        uint8_t r = side_estate_door();
        if (r) return r;
    }
    if (map_id == MAP_ATLANTA) {
        if (mx == SPOT_ATLANTA_QM2_DOOR_X && my == SPOT_ATLANTA_QM2_DOOR_Y) gs.watched = 0;   /* neutral ground */
        if (mx == SPOT_ATLANTA_QM2_DOOR_X && my == SPOT_ATLANTA_QM2_DOOR_Y && !FLAG(F_QM2_SEEN)) {
            FLAG_SET(F_QM2_SEEN);
            strcpy(ui_text, "QUICK MART #2.||Same layout.|One shelf is wrong.||The cameras came|with me.");
            text_card(1);
            reality_add(-3);
            world_place(MAP_QM2, SPOT_QM2_IN_X, SPOT_QM2_IN_Y);
            return SECTION_RELOAD;
        }
        if (mx == SPOT_ATLANTA_LOFT_DOOR_X && my == SPOT_ATLANTA_LOFT_DOOR_Y && !FLAG(F_RHETT_STAY)) {
            SAY("THE LOFTS", "A keypad. You don't know anyone here. Yet.");
            return 0xFE;
        }
        if (mx == SPOT_ATLANTA_LOFT_DOOR_X && my == SPOT_ATLANTA_LOFT_DOOR_Y && FLAG(F_ESCAPED)) {
            SAY("THE LOFTS", "You're not going back in there.");
            return 0xFE;
        }
        return 0;
    }
    if (map_id != MAP_LAKEWOOD) return 0;
    if (mx == SPOT_LAKEWOOD_STORE_DOOR_X && my == SPOT_LAKEWOOD_STORE_DOOR_Y) {
        world_place(MAP_LAKEWOOD, mx, (uint8_t)(my + 1));
        if (gs.chapter == 2 && !FLAG(F_HALLU1)) {
            /* the first hallucination: a Last Daydream boss is waiting in the store */
            SAY("", "The lights in Quick Mart flicker. Something huge is standing behind the register.");
            SAY("AUSTIN", "...That's the forest boss. From the phone. That's not possible.");
            reality_add(-10);
            world_active = 0;
            life.town_x = 48;
            life.town_y = 96;
            dream_mode = 1;
            dream_area = 0;
            return SECTION_DAYDREAM;
        }
        world_active = 0;
        gs.watched = 0;         /* neutral ground: nobody is Watched inside Quick Mart */
        life.town_x = 48;       /* in front of the shop door in the store scene */
        life.town_y = 96;
        return SECTION_TOWN;
    }
    if (mx == SPOT_LAKEWOOD_GYM_DOOR_X && my == SPOT_LAKEWOOD_GYM_DOOR_Y) {
        world_place(MAP_LAKEWOOD, mx, (uint8_t)(my + 1));
        return SECTION_GYM;
    }
    if (mx == SPOT_LAKEWOOD_PD_DOOR_X && my == SPOT_LAKEWOOD_PD_DOOR_Y) {
        SAY("LAKEWOOD PD", "Front desk is closed. Please file your report online.");
        return 0;
    }
    return 0;
}

void story_edge(uint8_t mx, uint8_t my) BANKED {
    (void)mx;
    if (my < 2 && mx >= 72) {
        SAY("I-5 NORTH", "Tacoma is up the freeway.\n(Chapter 2 is still being built.)");
    } else if (my >= map_h - 3) {
        SAY("BASE GATE", "Joint Base Lewis-McChord. Authorized personnel only.");
    } else {
        return;
    }
    hero_y += my < 2 ? 12 : -12;
}
