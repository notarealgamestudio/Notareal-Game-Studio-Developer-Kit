/* Built with love and passion on retroable.dev */

#include <gb/gb.h>
#include <stdint.h>

#include "art.h"
#include "chrome.h"
#include "lw/lw.h"
#include "probe.h"
#include "rt/rt.h"
#include "scenes/scenes.h"
#include "shared/sound.h"
#include "shared/style.h"
#include "ldv/ldv_play.h"

static uint8_t playing;
static uint8_t section;
static uint8_t prev;

static void enter(uint8_t which) {
    switch (which) {
    case SECTION_GYM:
        section = SECTION_GYM;
        gym_enter();
        break;
    case SECTION_DAYDREAM:
        section = SECTION_DAYDREAM;
        daydream_enter();
        break;
    case SECTION_WORLD:
        section = SECTION_WORLD;
        world_active = 1;
        world_enter();
        break;
    case SECTION_RELOAD:
        section = SECTION_WORLD;
        world_enter();
        break;
    case SECTION_PAUSE:
        enter(pause_run(section));
        return;
    case SECTION_TITLE:
        world_active = 0;
        enter(title_run());
        return;
    case SECTION_REBOOT:
        world_active = 0;
        splash_run();
        production_run();
        enter(title_run());
        return;
    case SECTION_TOWN:
    default:
        section = SECTION_TOWN;
        town_enter();
        break;
    }
}

static uint8_t run(uint8_t keys) {
    switch (section) {
    case SECTION_GYM:
        return gym_frame(keys, prev);
    case SECTION_DAYDREAM:
        return daydream_frame(keys, prev);
    case SECTION_WORLD:
        return world_frame(keys, prev);
    default:
        return town_frame(keys, prev);
    }
}

void main(void) {
    uint8_t next;
    style_boot();
    sound_boot();
    style_fill(0);
#ifdef ARC_TEST
    /* test builds only: boot straight into one arcade cabinet (0 Space Force, 1 Pillman, 2 Viper Bros) */
    if (_cpu == CGB_TYPE) {
        for (;;) {
            if (ARC_TEST == 3) ldv_play();
            else if (ARC_TEST == 0) arcade_space();
            else if (ARC_TEST == 1) arcade_pill();
            else arcade_viper();
        }
    }
#endif
    HIDE_SPRITES;
    SHOW_BKG;
    style_paint();
    DISPLAY_ON;
    if (_cpu == CGB_TYPE) {
        /* boot: NOTAREAL Game Studio logo, then the HDL poster, production card and title screen */
        logo_run();
        splash_run();
        production_run();
        enter(title_run());
        playing = 1;
    }
    while (1) {
        uint8_t keys = joypad();
        if (!playing) {
            if (chrome_frame(keys)) {
                playing = 1;
                if (_cpu == CGB_TYPE) {
                    /* v2 boot flow: HDL poster, production card, title screen, Sessions */
                    splash_run();
                    production_run();
                    enter(title_run());
                } else {
                    enter(chrome_start());
                }
            }
        } else {
            next = run(keys);
            /* phone apps (gym, Last Daydream) opened from the open world hand you back to the world */
            if (next == SECTION_TOWN && world_active && section != SECTION_WORLD) {
                next = SECTION_WORLD;
            }
            if (section == SECTION_DAYDREAM && next != SECTION_DAYDREAM && dream_result) {
                story_after_dream();
            }
            if (next != section) {
                enter(next);
            }
            forge_section = section;
            if (_cpu == CGB_TYPE) {
                sv_clock();
            }
        }
        prev = keys;
        forge_state = playing;
        forge_scene = playing;
        if (playing && rt_down(rt_bindings.fire) && forge_interact < 255) {
            forge_interact++;
        }
        vsync();
    }
}
