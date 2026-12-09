/* Goodwill - the job: the interview, the time clock, lunch, and the work stations.
   Shift 8:00-4:30 with a 30-minute lunch at noon; arrive by 7:30.  minutes count from 6:00 (8:00 = 120). */
#include <snes.h>
#include <string.h>
#include "game.h"

job_t job;
static u16 told_lunch, told_end, told_late_lunch, clock_in_min, lunch_out_min, reviewed_week;
void hired_say(void);
void clock_out_now(void);
static const u16 role_msg[ROLE_N] = {MSG_ROLE_0, MSG_ROLE_1, MSG_ROLE_2, MSG_ROLE_3, MSG_ROLE_4};

#define T_SHIFT 120     /* 8:00 */
#define T_EARLY 90      /* 7:30: the time clock lets you punch in */
#define T_LUNCH 360     /* noon */
#define T_LUNCH_END 390 /* 12:30 */
#define T_END 630       /* 4:30 */

static const u16 role_words[ROLE_N] = {W_DONATION_SORTER, W_CLOTHING_SORTER, W_CLOTHING_PRICER, W_WARES_PRICER, W_CASHIER};
static const u8 role_station[ROLE_N] = {ST_DONATIONS, ST_CLOTHES_SORT, ST_CLOTHES_PRICE, ST_WARES, ST_REGISTER};

u16 role_word(u16 r) {
    return role_words[r];
}

void job_new(void) {
    memset(&job, 0, sizeof(job));
    job.wage = 11;
    job.rating = 500;
}

/* ------------------------------------------------------------------ the interview */
void interview(void) {
    u16 labels[4], a, warmth = 0, lift = 0, want;
    ui_say(MSG_INTERVIEW_HI, npc_name[NPC_CLIFF]);
    ui_say(MSG_INTERVIEW_Q1, npc_name[NPC_CLIFF]);
    labels[0] = W_TO_HELP_PEOPLE;
    labels[1] = W_I_NEED_A_JOB;
    labels[2] = W_I_LOVE_THRIFTING;
    a = ui_menu(3, labels, 0);
    if (a != 1) warmth++;
    ui_say(MSG_INTERVIEW_Q2, npc_name[NPC_CLIFF]);
    labels[0] = W_STAY_CALM__HELP;
    labels[1] = W_CALL_A_MANAGER;
    labels[2] = W_GIVE_A_DISCOUNT;
    a = ui_menu(3, labels, 0);
    if (a == 0) warmth += 2;
    ui_say(MSG_INTERVIEW_Q3, npc_name[NPC_CLIFF]);
    labels[0] = W_LOVE_IT;
    labels[1] = W_I_M_OKAY_WITH_IT;
    labels[2] = W_NOT_MY_THING;
    lift = 2 - ui_menu(3, labels, 0);
    ui_say(MSG_INTERVIEW_Q4, npc_name[NPC_CLIFF]);
    labels[0] = W_SORTING;
    labels[1] = W_PRICING;
    labels[2] = W_CASHIER;
    labels[3] = W_ANYTHING;
    want = ui_menu(4, labels, 0);
    /* the answers pick where you start */
    if (want == 0) job.role = lift >= 1 ? ROLE_DONATIONS : ROLE_SORTER;
    else if (want == 1) {
        if (rnd() & 1) job.role = ROLE_PRICER;
        else job.role = ROLE_WARES;
    }
    else if (want == 2) job.role = warmth >= 2 ? ROLE_CASHIER : ROLE_SORTER;
    else job.role = lift == 2 ? ROLE_DONATIONS : ROLE_SORTER;
    job.hired = 1;
    met[NPC_CLIFF] = 1;
    friend_pts[NPC_CLIFF] = 10 + warmth * 5;
    sfx(SFX_FANFARE);
    say_item = 0;
    {
        extern u16 say_num;
        say_num = 0;
    }
    ui_say(MSG_INTERVIEW_BADGE, npc_name[NPC_CLIFF]);
    hired_say();
    ui_say(MSG_INTRO_DONE, 0);
    new_day();
}

/* "You're hired! You'll start as <role>." (the role word goes in through the name slot) */
void hired_say(void) {
    ui_say(MSG_INTERVIEW_HIRED, npc_name[NPC_CLIFF]);
    ui_say(role_msg[job.role], npc_name[NPC_CLIFF]);
}

/* ------------------------------------------------------------------ the time clock */
void job_clock(u16 p) {
    if (!job.hired) return;
    if (weekday() >= 5) {
        ui_say(MSG_DAYOFF, 0);
        return;
    }
    if (!job.clocked) {
        if (job.on_lunch) {
            /* back from lunch */
            job.on_lunch = 0;
            job.clocked = 1;
            job.lunch_done = 1;
            if (minutes > T_LUNCH_END + 5) {
                job.late = 1;
                job.rating = job.rating > 40 ? job.rating - 40 : 0;
            }
            sfx(SFX_MENU_OK);
            ui_say(MSG_LUNCH_BACK, 0);
            hud_dirty = 1;
            return;
        }
        if (job.clock_out_done) {
            ui_say(MSG_CLOCK_OUT, 0);
            return;
        }
        if (minutes < T_EARLY) {
            ui_say(MSG_CLOCK_IN_EARLY, 0);
            return;
        }
        job.clocked = 1;
        clock_in_min = minutes < T_SHIFT ? T_SHIFT : minutes;
        sfx(SFX_MENU_OK);
        if (minutes > T_SHIFT + 5) {
            job.late = 1;
            job.rating = job.rating > 60 ? job.rating - 60 : 0;
            ui_say(MSG_CLOCK_IN_LATE, 0);
        } else {
            ui_say(MSG_CLOCK_IN, 0);
        }
        hud_dirty = 1;
        return;
    }
    /* on the clock: lunch, or the end of the day */
    if (!job.lunch_done && minutes >= T_LUNCH - 15 && minutes < T_END) {
        if (ui_yesno(MSG_LUNCH_ASK)) {
            job.clocked = 0;
            job.on_lunch = 1;
            lunch_out_min = minutes;
            ui_say(MSG_LUNCH_START, 0);
            hud_dirty = 1;
        }
        return;
    }
    if (minutes < T_END) {
        ui_say(MSG_CLOCK_OUT_EARLY, 0);
        return;
    }
    clock_out_now();
}

void clock_out_now(void) {
    u16 worked, pay;
    job.clocked = 0;
    job.clock_out_done = 1;
    worked = minutes > clock_in_min ? minutes - clock_in_min : 0;
    if (worked > 30) worked -= 30;      /* the lunch half hour is unpaid */
    if (worked > 600) worked = 600;
    job.week_minutes += worked;
    pay = (worked * job.wage) / 60;
    gold += pay;
    sfx(SFX_COIN);
    ui_say(MSG_CLOCK_OUT, 0);
    {
        extern u16 say_num;
        say_num = pay;
    }
    ui_say_num(MSG_PAYDAY, 0, pay);
    hud_dirty = 1;
}

/* ------------------------------------------------------------------ the day */
static u16 gf_call_at = 0xFFFF;

/* Cody's girlfriend calls the store, convinced he's cheating (he isn't) */
static void gf_call(void) {
    u16 labels[3], k;
    gf_call_at = 0xFFFF;
    sfx(SFX_BELL);
    ui_say(MSG_PHONE_RING, 0);
    ui_say(MSG_GF_CALL, 0);
    labels[0] = W_HE_S_NOT_CHEATING;
    labels[1] = W_I_LL_GET_CODY;
    labels[2] = W_HANG_UP;
    k = ui_menu(3, labels, 0);
    if (k == 0) ui_say(MSG_GF_NOT, 0);
    else if (k == 1) ui_say(MSG_GF_GET, 0);
    else ui_say(MSG_GF_HANGUP, 0);
    if (k < 2) {
        friend_pts[NPC_CODY] = friend_pts[NPC_CODY] > 230 ? 250 : friend_pts[NPC_CODY] + 20;
        ui_say(MSG_GF_CODY, npc_name[NPC_CODY]);
    }
}

void job_frame(void) {
    if (!job.hired) return;
    if (job.clocked && !job.on_lunch && area == AREA_GOODWILL && minutes >= gf_call_at && !ui_busy) gf_call();
    if (job.clocked && !job.lunch_done && minutes >= T_LUNCH && !told_lunch) {
        told_lunch = 1;
        sfx(SFX_BELL);
        ui_say(MSG_LUNCH_START, 0);
    }
    if (job.on_lunch && minutes > T_LUNCH_END && !told_late_lunch) {
        told_late_lunch = 1;
        ui_say(MSG_LUNCH_LATE, 0);
    }
    if (job.clocked && minutes >= T_END + 10 && !told_end) {
        told_end = 1;
        ui_say(MSG_CLOCK_OUT, 0);
        clock_out_now();
    }
}

void job_new_day(void) {
    job.clocked = 0;
    job.on_lunch = 0;
    job.lunch_done = 0;
    job.late = 0;
    job.clock_out_done = 0;
    job.done_today = 0;
    job.mistakes_today = 0;
    told_lunch = told_end = told_late_lunch = 0;
    gf_call_at = 0xFFFF;
    if ((rnd() & 3) == 0) gf_call_at = 150 + (rnd() % 330);     /* some days, between 8:30 and 2pm */
}

/* called at bedtime: how did today go? */
void job_end_of_day(void) {
    u16 good = 0;
    if (!job.hired) return;
    if (weekday() >= 5) return;
    if (job.done_today) job.days_worked++;
    if (job.done_today >= 20) {
        if (job.mistakes_today * 5 <= job.done_today) {
            if (!job.late) good = 1;
        }
    }
    if (good) {
        job.good_days++;
        job.rating = job.rating + 30 > 1000 ? 1000 : job.rating + 30;
    } else if (job.done_today < 10) {
        job.rating = job.rating > 30 ? job.rating - 30 : 0;
    }
    job.lifetime_items += job.done_today;
}

/* Cliff's Friday review, and a chance to change jobs */
u16 job_npc_talk(u16 p, u16 n) {
    u16 labels[ROLE_N + 1], k, wk;
    if (n != NPC_CLIFF || !job.hired) return 0;
    wk = (season * 28 + day - 1) / 7;
    if (weekday() != 4 || minutes < T_LUNCH_END || reviewed_week == wk + 1) return 0;
    reviewed_week = wk + 1;
    if (job.rating >= 650) ui_say(MSG_REVIEW_GOOD, npc_name[n]);
    else if (job.rating >= 400) ui_say(MSG_REVIEW_OK, npc_name[n]);
    else ui_say(MSG_REVIEW_BAD, npc_name[n]);
    if (job.rating >= 600) {
        if (job.rating >= 800) job.wage++;
        if (ui_yesno(MSG_PROMOTE_ASK)) {
            for (k = 0; k < ROLE_N; k++) labels[k] = role_words[k];
            labels[ROLE_N] = W_BACK;
            k = ui_menu(ROLE_N + 1, labels, 0);
            if (k < ROLE_N) {
                job.role = k;
                hired_say();
            }
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ the stations */
#define C_LIKENEW 0
#define C_GOOD 1
#define C_WORN 2
#define C_STAINED 3
#define C_TORN 4
#define C_CHIPPED 5
#define C_BROKEN 6
static const u16 cond_word[7] = {W_LIKE_NEW, W_GOOD_SHAPE, W_A_BIT_WORN, W_STAINED, W_TORN, W_CHIPPED, W_BROKEN};
static u16 cur_item, cur_cond, cur_price, opt_price[4], opt_n, opt_sel;
static u16 sess_done, sess_bad;

static const u16 cust_lines[12] = {MSG_CUST_0, MSG_CUST_1, MSG_CUST_2, MSG_CUST_3, MSG_CUST_4, MSG_CUST_5,
                                   MSG_CUST_6, MSG_CUST_7, MSG_CUST_8, MSG_CUST_9, MSG_CUST_10, MSG_CUST_11};

static u16 pick(u8 *tab, u16 n) {
    u16 r = rnd() & 255, k;
    for (k = 0; k < n; k++) {
        if (r < tab[k * 2 + 1]) return tab[k * 2];
        r -= tab[k * 2 + 1];
    }
    return tab[0];
}

static u16 is_cloth(u16 it) {
    u16 k = item_kind[it];
    if (k == IK_CLOTHES) return 1;
    if (k == IK_BAG) return 1;
    if (k == IK_LINEN) return 1;
    return 0;
}

/* a donated item and its condition: about 1 in 4 is too used to sell */
static void new_item(u8 *tab, u16 n) {
    u16 r = rnd() & 15;
    cur_item = pick(tab, n);
    if (r < 4) {
        if (is_cloth(cur_item)) cur_cond = (r & 1) ? C_STAINED : C_TORN;
        else cur_cond = (r & 1) ? C_CHIPPED : C_BROKEN;
    } else {
        cur_cond = r < 9 ? C_LIKENEW : (r < 13 ? C_GOOD : C_WORN);
    }
    cur_price = item_price[cur_item];
}

/* four price tags, one of them right */
static void make_options(void) {
    u16 k, right = rnd() & 3, p = cur_price;
    static const u8 mul[4] = {2, 3, 6, 8};       /* x/4: half, three quarters, 1.5x, 2x */
    opt_n = 4;
    for (k = 0; k < 4; k++) {
        u16 v = (p * mul[(k + right) & 3]) / 4;
        v = (v / 100) * 100 + 99;               /* end in .99 like real tags */
        if (v == p) v += 100;
        opt_price[k] = v;
    }
    opt_price[right] = p;
    opt_sel = 0;
}

static void frame_screen(u16 title) {
    clear_rect(0, 0, 32, 28);
    ui_box(1, 1, 30, 22);
    ui_text_at(3, 2, title, 0);
    ui_text_at(3, 3, W_ITEMS, 0);
    ui_num_at(9, 3, job.done_today, 3, 0);
    ui_text_at(14, 3, W_MISTAKES, 0);
    ui_num_at(23, 3, job.mistakes_today, 2, 0);
}

static void show_item(u16 with_cond) {
    ui_icon_show(2, 26, 40, 56, cur_item);
    ui_text_at(9, 6, item_name[cur_item], 0);
    if (with_cond) ui_text_at(9, 8, cond_word[cur_cond], cur_cond >= C_STAINED ? 3 : 2);
    if (item_rare[cur_item] && cur_cond < C_STAINED) ui_text_at(9, 10, W_SET_ASIDE, 1);
}

static void show_options(void) {
    u16 k;
    for (k = 0; k < opt_n; k++) {
        ui_put(4 + k * 7, 14, k == opt_sel ? UI_ARROW : UI_PAPER, 0);
        ui_price_at(5 + k * 7, 14, opt_price[k], k == opt_sel ? 2 : 0);
    }
}

static void paper(u16 x, u16 y, u16 w, u16 h) {
    u16 i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) ui_put(x + i, y + j, UI_PAPER, 0);
}

static void keys_line(u16 a, u16 b, u16 c, u16 d) {
    paper(2, 17, 28, 5);
    if (a) {
        ui_text_at(2, 18, W_LEFT, 1);
        ui_text_at(7, 18, a, 0);
    }
    if (b) {
        ui_text_at(16, 18, W_RIGHT, 1);
        ui_text_at(22, 18, b, 0);
    }
    if (c) {
        ui_text_at(2, 20, W_DOWN, 1);
        ui_text_at(7, 20, c, 0);
    }
    if (d) {
        ui_text_at(16, 20, W_UP, 1);
        ui_text_at(19, 20, d, 0);
    }
    ui_text_at(20, 22, W_B_QUIT, 0);
}

static u16 wait_keys(u16 mask) {
    u16 h;
    do {
        wait_frame();
        h = pad_hit[ui_pad];
    } while (!(h & (mask | KEY_B)));
    return h;
}

static void verdict(u16 ok) {
    if (ok) {
        job.done_today++;
        sess_done++;
        sfx(SFX_PICKUP);
    } else {
        job.mistakes_today++;
        sess_bad++;
        sfx(SFX_ERROR);
        job.rating = job.rating > 2 ? job.rating - 2 : 0;
    }
    hud_dirty = 1;
    use_energy(ui_pad, 2);
    clock_add(4);
}

static u16 can_work(void) {
    if (pl[ui_pad].energy < 10) {
        ui_say(MSG_TOO_TIRED, 0);
        return 0;
    }
    if (minutes >= T_END) return 0;
    if (!job.lunch_done && minutes >= T_LUNCH && minutes < T_LUNCH + 20) return 0;    /* the lunch bell */
    return 1;
}

/* the drive-thru: clothes to the clothing box, everything else to wares, junk to the trash */
static void st_donations(void) {
    u16 h, want;
    while (can_work()) {
        new_item(don_all, DON_ALL_N);
        frame_screen(W_DRIVE_THRU_DONATIONS);
        show_item(1);
        keys_line(W_CLOTHING_BOX, W_WARES_BOX, W_TRASH, 0);
        h = wait_keys(KEY_LEFT | KEY_RIGHT | KEY_DOWN);
        if (h & KEY_B) break;
        want = KEY_RIGHT;
        if (is_cloth(cur_item)) want = KEY_LEFT;
        if (cur_cond >= C_STAINED) want = KEY_DOWN;
        verdict((h & want) != 0);
    }
}

/* clothing: hang the good stuff on the Z rack, the too-used goes to the compactor, rare finds set aside */
static void st_sort(void) {
    u16 h, want;
    while (can_work()) {
        new_item(don_clothes, DON_CLOTHES_N);
        frame_screen(W_SORT_CLOTHES);
        show_item(1);
        keys_line(W_HANG_IT, 0, W_COMPACTOR, W_SET_ASIDE);
        h = wait_keys(KEY_LEFT | KEY_DOWN | KEY_UP);
        if (h & KEY_B) break;
        want = KEY_LEFT;
        if (cur_cond >= C_STAINED) want = KEY_DOWN;
        else if (item_rare[cur_item]) want = KEY_UP;
        if (want == KEY_UP && (h & KEY_UP)) {
            job.rares++;
            ui_say(MSG_RARE_FIND, 0);
        }
        verdict((h & want) != 0);
    }
}

/* price a run of items: choose the right tag with LEFT/RIGHT, A to tag (wares: junk to the trash first) */
static void st_price(u16 wares) {
    u16 h, ok;
    while (can_work()) {
        if (wares) new_item(don_wares, DON_WARES_N);
        else {
            new_item(don_clothes, DON_CLOTHES_N);
            if (cur_cond >= C_STAINED) cur_cond = C_GOOD;   /* the sorter already pulled the bad ones */
        }
        make_options();
        while (1) {
            frame_screen(wares ? W_WARES : W_PRICE_CLOTHES);
            show_item(wares);
            show_options();
            keys_line(W_PRICE, W_PRICE, wares ? W_TRASH : 0, 0);
            ui_text_at(3, 22, wares ? W_CART_IT : W_TAG_IT, 0);
            h = wait_keys(KEY_LEFT | KEY_RIGHT | KEY_A | KEY_DOWN);
            if (h & KEY_B) return;
            if (h & KEY_LEFT) {
                opt_sel = opt_sel ? opt_sel - 1 : opt_n - 1;
                sfx(SFX_MENU_MOVE);
                continue;
            }
            if (h & KEY_RIGHT) {
                opt_sel = opt_sel + 1 < opt_n ? opt_sel + 1 : 0;
                sfx(SFX_MENU_MOVE);
                continue;
            }
            if (h & KEY_DOWN) {
                if (!wares) continue;
                verdict(cur_cond >= C_STAINED);
                break;
            }
            /* A: tag it */
            ok = opt_price[opt_sel] == cur_price;
            if (cur_cond >= C_STAINED) ok = 0;        /* priced a broken one */
            verdict(ok);
            break;
        }
    }
}

/* the register: ring up each item, take the money, count back the change */
static void st_register(void) {
    u16 h, k, n, total, paid, items[4], change, opts[3], sel, right;
    while (can_work()) {
        n = 1 + (rnd() & 3);
        total = 0;
        for (k = 0; k < n; k++) {
            items[k] = pick(don_all, DON_ALL_N);
            total += item_price[items[k]];
        }
        frame_screen(W_REGISTER);
        ui_text_at(3, 4, W_CUSTOMER, 0);
        for (k = 0; k < n; k++) {
            ui_icon_show(2 + k, 26 + k, 32, 48 + k * 18, items[k]);
            ui_text_at(7, 6 + k * 2 + 0, item_name[items[k]], 0);
        }
        /* scan each item: press A for each one */
        keys_line(0, 0, 0, 0);
        ui_text_at(3, 18, W_A, 1);
        ui_text_at(5, 18, W_SCAN, 0);
        for (k = 0; k < n; k++) {
            h = wait_keys(KEY_A);
            if (h & KEY_B) {
                icons_hide(2, 6);
                return;
            }
            sfx(SFX_MENU_MOVE);
            ui_price_at(22, 6 + k * 2, item_price[items[k]], 0);
            clock_add(1);
        }
        ui_text_at(14, 15, W_TOTAL, 0);
        ui_price_at(22, 15, total, 2);
        /* they pay with the next bill up */
        paid = 500;
        while (paid <= total) paid += paid < 2000 ? 500 : 1000;
        ui_text_at(14, 16, W_PAID, 0);
        ui_price_at(22, 16, paid, 0);
        change = paid - total;
        right = rnd() % 3;
        opts[0] = change + 100;
        opts[1] = change + 25;
        opts[2] = change >= 100 ? change - 100 : change + 200;
        opts[right] = change;
        if (right == 0) opts[0] = change;
        sel = 0;
        while (1) {
            paper(2, 18, 28, 4);
            ui_text_at(3, 18, W_CHANGE, 0);
            for (k = 0; k < 3; k++) {
                ui_put(3 + k * 9, 20, k == sel ? UI_ARROW : UI_PAPER, 0);
                ui_price_at(4 + k * 9, 20, opts[k], k == sel ? 2 : 0);
            }
            h = wait_keys(KEY_LEFT | KEY_RIGHT | KEY_A);
            if (h & KEY_B) {
                icons_hide(2, 6);
                return;
            }
            if (h & KEY_LEFT) sel = sel ? sel - 1 : 2;
            if (h & KEY_RIGHT) sel = sel < 2 ? sel + 1 : 0;
            if (h & KEY_A) break;
            sfx(SFX_MENU_MOVE);
        }
        if (opts[sel] == change) sfx(SFX_COIN);
        verdict(opts[sel] == change);
        icons_hide(2, 6);
        /* customers: sometimes rude, sometimes gossiping, sometimes just funny */
        if ((rnd() & 255) < 90) ui_say(cust_lines[rnd() % 12], 0);
    }
}

/* fitting room returns: back to the right section */
static void st_fitting(void) {
    u16 h, sec, ok;
    while (can_work()) {
        new_item(don_clothes, DON_CLOTHES_N);
        cur_cond = C_GOOD;
        frame_screen(W_FITTING_ROOM_RETURNS);
        show_item(0);
        keys_line(W_WOMEN_S, W_MEN_S, W_KIDS, 0);
        h = wait_keys(KEY_LEFT | KEY_RIGHT | KEY_DOWN);
        if (h & KEY_B) break;
        sec = item_section[cur_item];
        ok = 0;
        if (sec == 0) ok = (h & KEY_LEFT) != 0;
        else if (sec == 1) ok = (h & KEY_RIGHT) != 0;
        else if (sec == 2) ok = (h & KEY_DOWN) != 0;
        else ok = (h & (KEY_LEFT | KEY_RIGHT)) != 0;
        verdict(ok);
    }
}

void job_station(u16 p, u16 st) {
    if (!job.hired) return;
    if (!job.clocked) {
        ui_say(MSG_NOT_ON_SHIFT, 0);
        return;
    }
    /* cashiers also do the fitting room; everyone else works their own station */
    if (st != role_station[job.role]) {
        if (!(st == ST_FITTING && job.role == ROLE_CASHIER)) {
            ui_say(MSG_WRONG_STATION, 0);
            ui_say(role_msg[job.role], 0);
            return;
        }
    }
    ui_pad = p;
    ui_busy = 1;
    sess_done = sess_bad = 0;
    icons_hide(0, 8);
    if (st == ST_DONATIONS) st_donations();
    else if (st == ST_CLOTHES_SORT) st_sort();
    else if (st == ST_CLOTHES_PRICE) st_price(0);
    else if (st == ST_WARES) st_price(1);
    else if (st == ST_REGISTER) st_register();
    else st_fitting();
    icons_hide(0, 8);
    clear_rect(0, 0, 32, 28);
    ui_busy = 0;
    ui_hud_force();
    if (sess_done) ui_say_num(MSG_WORK_DONE, 0, sess_done);
}
