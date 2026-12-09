/* Chapter 3, "The Conspiracy Revealed": the Journal case board and the Tinychat room (panels 3 and the chat panel).
 *
 * Clues are found in Lakewood (story flags C_*). On the case board the player links two clues: the right pairs
 * open leads, wrong pairs cost Reality. Two leads trigger the cliffhanger ("But why?" / "And who's watching?") and
 * the choice to investigate alone or tell Steve, which opens Chapter 4. */
#pragma bank 255
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>

#include "lw/lw.h"
#include "shared/sound.h"

static const palette_color_t board_pal[4] = {RGB(12, 7, 3), RGB(18, 11, 5), RGB(28, 6, 5), RGB(30, 28, 20)};
static const palette_color_t pin_pal[4] = {RGB(12, 7, 3), RGB(18, 11, 5), RGB(28, 6, 5), RGB(31, 10, 8)};
static const palette_color_t chat_pal[4] = {RGB(3, 5, 11), RGB(6, 9, 17), RGB(14, 18, 26), RGB(29, 30, 31)};
static const palette_color_t name_pal[4] = {RGB(3, 5, 11), RGB(6, 9, 17), RGB(14, 18, 26), RGB(10, 24, 31)};

#define A_TEXT 0x0E    /* palette 6 */
#define A_ACCENT 0x0D  /* palette 5 */

static const char *const clue_name[6] = {
    "SAME LINE TWICE", "WINDOWLESS VAN", "CAMERA ON A POLE", "MELTDOWN VIDEO", "VANE'S LEDGER", "THE STORE BOSS",
};

static uint8_t found(uint8_t c) { return FLAG(C_FIRST + c) ? 1 : 0; }

static void board_draw(void) {
    uint8_t i, y = 3, n = 0;
    ui_bg_clear(A_TEXT);
    strcpy(ui_text, "- CASE BOARD -");
    ui_bg_text(255, 0, A_ACCENT);
    strcpy(ui_text, "MY LIFE IS A LIVE");
    ui_bg_text(255, 1, A_TEXT);
    strcpy(ui_text, "BROADCAST?");
    ui_bg_text(255, 2, A_TEXT);
    for (i = 0; i < 6; i++) {
        if (!found(i)) continue;
        strcpy(ui_text, "* ");
        strcat(ui_text, clue_name[i]);
        ui_bg_text(1, y, A_ACCENT);
        y++;
        n++;
    }
    strcpy(ui_text, "LEADS:");
    ui_bg_text(1, 9, A_TEXT);
    y = 10;
    if (FLAG(F_BOARD_KEPT) && !FLAG(F_BOARD_DOWN)) {
        /* the red string from the Rhett weeks, until Austin cuts it */
        strcpy(ui_text, "RED STRING: EVERYONE");
        ui_bg_text(0, y++, A_ACCENT);
    }
    if (FLAG(L_WATCHED)) {
        strcpy(ui_text, "SOMEONE FILMS ME");
        ui_bg_text(2, y++, A_ACCENT);
    }
    if (FLAG(L_CASTING)) {
        strcpy(ui_text, "SAME FACES. CASTING");
        ui_bg_text(1, y++, A_ACCENT);
    }
    if (FLAG(L_VANE)) {
        strcpy(ui_text, "VANE KNEW FIRST");
        ui_bg_text(2, y++, A_ACCENT);
    }
    if (!n) {
        strcpy(ui_text, "(nothing pinned yet)");
        ui_bg_text(0, 6, A_TEXT);
    }
}

/* menu of found clues; returns clue index or 255 */
static uint8_t pick(const char *title, uint8_t skip) {
    uint8_t map[6], i, n = 0, c;
    strcpy(ui_name, title);
    ui_text[0] = 0;
    for (i = 0; i < 6; i++) {
        if (!found(i) || i == skip) continue;
        if (n) strcat(ui_text, "\n");
        strcat(ui_text, clue_name[i]);
        map[n++] = i;
    }
    if (!n) return 255;
    c = ui_menu();
    return c < n ? map[c] : 255;
}

static uint8_t pair(uint8_t a, uint8_t b, uint8_t x, uint8_t y) {
    return (uint8_t)((a == x && b == y) || (a == y && b == x));
}

static void cliffhanger(void) {
    uint8_t c;
    strcpy(ui_text, "PAID ACTORS.|MANUFACTURED|COINCIDENCES.");
    text_card(1);
    strcpy(ui_text, "MY LIFE IS A|LIVE BROADCAST.");
    text_card(1);
    strcpy(ui_text, "BUT WHY?");
    text_card(0);
    strcpy(ui_text, "AND WHO'S WATCHING?");
    text_card(1);
    far_load_ui();
    set_bkg_palette(6, 1, board_pal);
    set_bkg_palette(5, 1, pin_pal);
    board_draw();
    DISPLAY_ON;
    SAY("AUSTIN", "If I'm right, nobody can know. If I'm wrong, I need somebody to tell me.");
    strcpy(ui_name, "DECIDE");
    strcpy(ui_text, "Go it alone\nTell Steve");
    c = ui_menu();
    if (c == 1) {
        FLAG_SET(F_TOLD_STEVE);
        SAY("AUSTIN", "I'll tell Steve. And the neighbors. Somebody has to be on my side.");
        reality_add(4);
    } else {
        SAY("AUSTIN", "Alone. Anyone could be on the payroll.");
        reality_add(-5);
    }
    FLAG_SET(F_CH3_DONE);
    gs.chapter = 4;      /* "Factions Form": the card shows when the world reloads */
    sv_autosave();
}

void case_board(void) BANKED {
    uint8_t a, b, leads;
    DISPLAY_OFF;
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, board_pal);
    set_bkg_palette(5, 1, pin_pal);
    board_draw();
    SHOW_BKG;
    DISPLAY_ON;
    for (;;) {
        strcpy(ui_name, "BOARD");
        if (FLAG(F_BOARD_KEPT) && !FLAG(F_BOARD_DOWN)) {
            strcpy(ui_text, "Link two clues\nDone\nCut red string");
            a = ui_menu();
            if (a == 2) {
                ch8_cut_string();
                board_draw();
                continue;
            }
            if (a != 0) break;
        } else {
            strcpy(ui_text, "Link two clues\nDone");
            if (ui_menu() != 0) break;
        }
        a = pick("FIRST CLUE", 255);
        if (a == 255) {
            SAY("", "Nothing pinned yet. Go look around Lakewood. Every repeated line. Every face twice.");
            continue;
        }
        b = pick("LINK IT TO", a);
        if (b == 255) {
            SAY("", "You need at least two clues to pull string between them.");
            continue;
        }
        sound_effect();
        if (pair(a, b, 2, 3)) {
            if (!FLAG(L_WATCHED)) reality_add(-4);
            FLAG_SET(L_WATCHED);
            SAY("AUSTIN", "The pole camera points at my door. The video is from that angle. Someone is filming me. On purpose.");
        } else if (pair(a, b, 0, 1)) {
            if (!FLAG(L_CASTING)) reality_add(-4);
            FLAG_SET(L_CASTING);
            SAY("AUSTIN", "Same line, same block, same van. It's not random. It's casting.");
        } else if (pair(a, b, 4, 3) || pair(a, b, 4, 5)) {
            if (!FLAG(L_VANE)) reality_add(-4);
            FLAG_SET(L_VANE);
            SAY("AUSTIN", "Vane called it 'the Imaginary breaking into the shop' before the video was even up. She knew first.");
        } else {
            reality_add(-3);
            SAY("AUSTIN", "...No. That doesn't connect. Does it? Everything connects if you stare long enough.");
        }
        board_draw();
        leads = (uint8_t)((FLAG(L_WATCHED) ? 1 : 0) + (FLAG(L_CASTING) ? 1 : 0) + (FLAG(L_VANE) ? 1 : 0));
        if (leads >= 2 && !FLAG(F_CH3_DONE)) {
            cliffhanger();
            break;
        }
    }
    DISPLAY_OFF;
}

/* ---------------------------------------------------------------- Tinychat */
#define CHAT_ROWS 10
#define CHAT_TOP 3
static char chat_row[CHAT_ROWS][21];
static uint8_t chat_name_len[CHAT_ROWS];   /* leading characters drawn in the name colour */
static uint8_t chat_used;

static void chat_push(const char *text, uint8_t name_len) {
    uint8_t i;
    if (chat_used == CHAT_ROWS) {
        for (i = 1; i < CHAT_ROWS; i++) {
            memcpy(chat_row[i - 1], chat_row[i], 21);
            chat_name_len[i - 1] = chat_name_len[i];
        }
        chat_used--;
    }
    strncpy(chat_row[chat_used], text, 20);
    chat_row[chat_used][20] = 0;
    chat_name_len[chat_used] = name_len;
    chat_used++;
}

static void chat_redraw(void) {
    uint8_t i, n;
    for (i = 0; i < CHAT_ROWS; i++) {
        strcpy(ui_text, "                    ");
        ui_bg_text(0, (uint8_t)(CHAT_TOP + i), A_TEXT);
        if (i >= chat_used) continue;
        n = chat_name_len[i];
        strcpy(ui_text, chat_row[i]);
        ui_bg_text(0, (uint8_t)(CHAT_TOP + i), A_TEXT);
        if (n) {
            memcpy(ui_text, chat_row[i], n);
            ui_text[n] = 0;
            ui_bg_text(0, (uint8_t)(CHAT_TOP + i), A_ACCENT);
        }
    }
}

static void chat_line(const char *who, const char *text) {
    char line[21];
    uint8_t n, len, cut;
    uint16_t t;
    strcpy(line, who);
    strcat(line, ":");
    n = (uint8_t)strlen(line);
    len = (uint8_t)strlen(text);
    if (n + len <= 20) {
        strcat(line, text);
        chat_push(line, n);
    } else {
        chat_push(line, n);
        /* message under the name, wrapped at a space into 19-column lines */
        while (len) {
            cut = len > 19 ? 19 : len;
            if (cut < len) {
                while (cut && text[cut] != ' ') cut--;
                if (!cut) cut = 19;
            }
            line[0] = ' ';
            memcpy(line + 1, text, cut);
            line[cut + 1] = 0;
            chat_push(line, 0);
            text += cut;
            len -= cut;
            while (*text == ' ') {
                text++;
                len--;
            }
        }
    }
    chat_redraw();
    sound_effect();
    for (t = 0; t < 40; t++) wait_vbl_done();
}

/* the epilogue: the room one last time (design doc: "you good?" / "lol" / "no" / "but who is?") */
void tinychat_ending(void) BANKED {
    uint16_t t;
    uint8_t last;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, chat_pal);
    set_bkg_palette(5, 1, name_pal);
    ui_bg_clear(A_TEXT);
    strcpy(ui_text, "tinychat     LIVE");
    ui_bg_text(1, 0, A_ACCENT);
    strcpy(ui_text, "room: schizo crew");
    ui_bg_text(1, 1, A_TEXT);
    SHOW_BKG;
    DISPLAY_ON;
    chat_used = 0;
    chat_line("watcher", "is it over");
    chat_line("ponyboy", "credits rolling lol");
    chat_line("grave", "nothing is ever over");
    chat_line("triplord", "you good?");
    chat_line("me", "lol");
    chat_line("triplord", "for real");
    chat_line("me", "no");
    chat_line("me", "but who is?");
    chat_line("watcher", "[still watching]");
    last = joypad();
    for (t = 0; t < 600; t++) {
        wait_vbl_done();
        if (t > 60 && (joypad() & ~last & (J_A | J_START))) break;
        last = joypad();
    }
    DISPLAY_OFF;
}

void tinychat_run(void) BANKED {
    uint8_t c;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, chat_pal);
    set_bkg_palette(5, 1, name_pal);
    ui_bg_clear(A_TEXT);
    strcpy(ui_text, "tinychat     LIVE");
    ui_bg_text(1, 0, A_ACCENT);
    strcpy(ui_text, "room: schizo crew");
    ui_bg_text(1, 1, A_TEXT);
    SHOW_BKG;
    DISPLAY_ON;
    chat_used = 0;
    if (gs.chapter < 3) {
        chat_line("ponyboy", "dead in here");
        chat_line("grave", "wait for it");
        chat_line("watcher", "always waiting");
    } else if (!FLAG(C_FIRST + 3)) {
        chat_line("watcher", "lol is this the store guy");
        chat_line("guest-666", "QUICKMART_MELTDOWN.mp4");
        chat_line("ponyboy", "bro was fighting AIR");
        chat_line("grave", "or something we cant see");
        chat_line("sickfuck22", "its staged. look at the angle");
        chat_line("triplord", "delete that. thats my boy");
        strcpy(ui_name, "TYPE");
        strcpy(ui_text, "Who filmed it?\nIt was real.\nStop broadcast");
        c = ui_menu();
        if (c == 0) {
            chat_line("me", "who filmed it");
            chat_line("watcher", "cameras everywhere");
            chat_line("watcher", "nobody knows whos watching");
            reality_add(-3);
        } else if (c == 1) {
            chat_line("me", "it was real");
            chat_line("grave", "we believe you");
            chat_line("ponyboy", "lol");
            reality_add(-2);
        } else {
            chat_line("me", "[stopped broadcasting]");
        }
        FLAG_SET(C_FIRST + 3);
        chat_line("triplord", "for real tho. you good?");
        strcpy(ui_name, "REPLY");
        strcpy(ui_text, "yeah\nno");
        c = ui_menu();
        chat_line("me", c == 1 ? "no" : "yeah");
        if (c == 1) {
            chat_line("triplord", "pulling up. 10 min");
            reality_add(5);
        } else {
            chat_line("triplord", "ok. im here tho");
        }
        SAY("", "Clue pinned: MELTDOWN VIDEO. Check the case board in your Journal.");
    } else if (gs.chapter >= 5 && !FLAG(F_TINY_JOIN)) {
        chat_line("grave", "store guy. you ok?");
        chat_line("sickfuck22", "he's famous now lol");
        chat_line("watcher", "we can make you trend");
        chat_line("watcher", "or make you disappear");
        chat_line("ponyboy", "join the crew bro");
        strcpy(ui_name, "TYPE");
        strcpy(ui_text, "I'm in\nNo thanks\nWho runs this?");
        c = ui_menu();
        if (c == 0) {
            chat_line("me", "im in");
            chat_line("watcher", "welcome to the show");
            FLAG_SET(F_TINY_MEMBER);
            rep_add(FAC_TINYCHAT, 20);
            reality_add(-3);
        } else if (c == 1) {
            chat_line("me", "no thanks");
            chat_line("sickfuck22", "boring");
            rep_add(FAC_TINYCHAT, -10);
        } else {
            chat_line("me", "who runs this");
            chat_line("grave", "nobody. thats the point");
            chat_line("watcher", "...");
        }
        chat_line("triplord", "dont let them in ur head");
        FLAG_SET(F_TINY_JOIN);
        story_factions_check();
    } else {
        chat_line("sickfuck22", "everybody's an actor");
        chat_line("grave", "follow the cameras");
        chat_line("ponyboy", "touch grass lol");
        chat_line("triplord", "ignore them. call me");
    }
    SAY("", "Press A to leave the room.");
    DISPLAY_OFF;
}

/* Chapter 7: Austin gets his phone back in Rhett's loft */
void tinychat_escape(void) BANKED {
    uint8_t c;
    DISPLAY_OFF;
    HIDE_SPRITES;
    HIDE_WIN;
    memset(shadow_OAM, 0, 160);
    far_load_ui();
    ui_load();
    set_bkg_palette(6, 1, chat_pal);
    set_bkg_palette(5, 1, name_pal);
    ui_bg_clear(A_TEXT);
    strcpy(ui_text, "tinychat     DM");
    ui_bg_text(1, 0, A_ACCENT);
    strcpy(ui_text, "triplord (14 new)");
    ui_bg_text(1, 1, A_TEXT);
    SHOW_BKG;
    DISPLAY_ON;
    chat_used = 0;
    chat_line("triplord", "yo");
    chat_line("triplord", "you been dark 3 days");
    chat_line("triplord", "where are you");
    chat_line("triplord", "send me your location");
    strcpy(ui_name, "TYPE");
    strcpy(ui_text, "[send location]\nim fine");
    c = ui_menu();
    if (c == 0) {
        FLAG_SET(F_SENT_LOCATION);
        chat_line("me", "[location: The Lofts]");
        chat_line("triplord", "ok. stay on the line");
        chat_line("triplord", "walk out the front door");
        chat_line("triplord", "now. dont pack. go");
        reality_add(6);
    } else {
        chat_line("me", "im fine");
        chat_line("triplord", "you said that last time");
        chat_line("triplord", "im not going anywhere");
    }
    SAY("", "Your phone is back. The front door is right there.");
    DISPLAY_OFF;
}
