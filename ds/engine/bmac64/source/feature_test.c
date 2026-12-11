/* Headless regression test for the Bmac N64 engine's combat and movement features.
 *   gcc -O1 -w feature_test.c -o /tmp/bmft -lm && /tmp/bmft
 * It includes the game source, builds a mission, and drives the same game_tick() a cartridge runs with scripted key
 * presses, then asserts what happened. Prints "ok  <name>" / "FAIL <name>" per check; exit status is the fail count. */
#include <stdlib.h>
#include "bmac.c"
static u16 fb_[SW * SH];
pix_t *h_frame(void) { return fb_; }
int h_steps(void) { return 1; }
void h_blip(int hz, int ch) { (void)hz; (void)ch; }
void h_shot(int big) { (void)big; }
void h_stick(int *sx, int *sy) { *sx = 0; *sy = 0; }
unsigned h_keys(void) { return 0; }
void h_present(const pix_t *buf) { (void)buf; }
static int fails, checks;
#define CHECK(name, cond) do { checks++; if (cond) printf("ok   %s\n", name); else { fails++; printf("FAIL %s\n", name); } } while (0)
#define CHECKF(cond, ...) do { checks++; if (cond) { printf("ok   "); } else { fails++; printf("FAIL "); } printf(__VA_ARGS__); printf("\n"); } while (0)
static unsigned kheld;
static void tick(unsigned kd, unsigned kh) { game_tick(kd, kh, 0, 0); }
static void run(int n, unsigned kh) { unsigned prev = kheld; for (int i = 0; i < n; i++) { tick(kh & ~prev, kh); prev = kh; } kheld = kh; }
static void press(unsigned k) { tick(k, k | kheld); kheld |= 0; }
static void arena(int mission, int diff)
{
    g_diff = diff; g_surv = 0; mi_cur = mission; rng_s = 777u; begin_mission(); nen = 0; npk = 0; p_score = 0; kheld = 0;
    for (int j = 1; j < 9; j++) for (int i = 1; i < 9; i++) map[j][i] = T_FLOOR;
    p_x = 3.0f * CELL; p_z = 3.0f * CELL; p_yaw = 0; cam_ys = 0; cam_ps = 0; cam_lookacc = 0; p_vkick = 0; p_sway = 0; p_wyaw = 0; p_move = 0; p_vx = p_vz = 0; p_gx = p_x; p_gz = p_z; p_wep = W_FISTS; p_own = 1; p_hp = P_HP; p_sh = P_SHIELD;
    al[0].st = 2; al[1].st = 2; al[0].hp = al[1].hp = 0;        /* squad down: they do not interfere */
}
static En *mk(int type, float x, float z)
{
    spawn_enemy(type, 1, 1); En *e = &en[nen - 1]; e->x = x; e->z = z; e->st = ES_ALERT; e->cd = 9999; e->yaw = 3.14159f; return e;   /* he faces the player and holds fire */
}
int main(void)
{
    /* ---- first person: the Halo and Call of Duty movement model (the left stick walks, the d-pad looks, and the
     * view never turns by itself). These four checks are the ones that were wrong when play felt strange: the camera
     * used to be dragged round by the walk, and there was no look control at all. ---- */
    arena(0, D_NORMAL); { float z0 = p_z, x0 = p_x;
        run(40, K_UP);
        CHECK("the stick walks him forward and the view stays where he put it", p_z > z0 + 1.0f && cam_ys == 0.0f);
        run(40, K_RIGHT);
        CHECK("the stick strafes sideways and the view still does not follow", p_x > x0 + 0.6f && cam_ys == 0.0f); }
    arena(0, D_NORMAL); { run(20, K_LR); float turned = cam_ys;
        CHECK("the look control turns the view (and the body with it)", turned > 0.10f && p_yaw == cam_ys);
        for (int i = 0; i < 400; i++) tick(0, K_LU);
        CHECK("the head tilts up and the tilt stops at the limit", cam_ps == PITCH_MAX);
        for (int i = 0; i < 400; i++) tick(0, K_LD);
        CHECK("... and down at the other one", cam_ps == -PITCH_MAX); }
    arena(0, D_NORMAL); { float z0 = p_z; run(60, K_UP); float fwd = p_z - z0;
        arena(0, D_NORMAL); float x1 = p_x, z1 = p_z; run(60, K_UP | K_RIGHT);
        float diag = f_sqrt((p_x - x1) * (p_x - x1) + (p_z - z1) * (p_z - z1));
        CHECK("a diagonal walk is not faster than walking straight ahead", diag <= fwd + 0.05f && diag > fwd * 0.7f);
        arena(0, D_NORMAL); float z2 = p_z; run(60, K_DOWN);
        CHECK("backpedalling is slower than walking forward", p_z < z2 && z2 - p_z < fwd * BACK_MUL + 0.05f); }
    arena(0, D_NORMAL); { p_wep = W_MA5B; p_own |= 1 << W_MA5B; p_mag[W_MA5B] = 60; p_res[W_MA5B] = 240;
        tick(K_FIRE, K_FIRE); float up = p_vkick;
        CHECK("a shot lifts the view", up > 0.0f);
        for (int i = 0; i < 40; i++) tick(0, 0);
        CHECK("... and the view settles back down", p_vkick == 0.0f); }
    /* ---- exo rig ---- */
    arena(0, D_NORMAL); { float x0 = p_x; p_yaw = 0; kheld = 0;
        /* a boost dodge: C-right held, tap L */
        tick(K_ABIL, K_ABIL | K_SR); for (int i = 0; i < 12; i++) tick(0, 0);
        float moved = f_sqrt((p_x - x0) * (p_x - x0) + (p_z - 9.0f) * (p_z - 9.0f));
        CHECK("boost dodge moves Bmac several units sideways", moved > 2.0f);
        CHECK("boost dodge spends exo charge", p_exo < EXO_MAX); }
    arena(0, D_NORMAL); { tick(K_ABIL, K_ABIL | K_SR); int inv = p_inv > 0; int hp0 = p_hp + p_sh; hurt_player(30);
        CHECK("boost dodge is invulnerable at the start", inv && p_hp + p_sh == hp0); for (int i = 0; i < EXO_DODGE_INV + 2; i++) tick(0, 0); hurt_player(10); CHECK("... and vulnerable again afterwards", p_hp + p_sh < hp0); }
    arena(0, D_NORMAL); { tick(K_ABIL, K_ABIL); float top = 0; tick(K_ABIL, K_ABIL); /* sprint, then L again */
        for (int i = 0; i < 60; i++) { tick(0, 0); if (p_y > top) top = p_y; }
        CHECK("boost jump rises above crate height", top > CRATE_H); CHECK("boost jump lands again", p_y == 0.0f); }
    arena(0, D_NORMAL); { map[3][3 + 0] = T_FLOOR; /* a crate wall one cell wide across his path */
        for (int j = 2; j < 8; j++) map[j][5] = T_CRATE; p_x = 3.0f * CELL + 1.0f; p_z = 3.0f * CELL; p_yaw = 1.5708f; cam_ys = p_yaw; /* facing +x */
        run(30, K_UP); float walked = p_x;
        CHECK("walking is stopped by the crate row", walked < 5.0f * CELL);
        arena(0, D_NORMAL); for (int j = 2; j < 8; j++) map[j][5] = T_CRATE; p_x = 3.0f * CELL + 1.0f; p_z = 3.0f * CELL; p_yaw = 1.5708f; cam_ys = p_yaw; p_gx = p_x; p_gz = p_z;
        tick(K_ABIL, K_ABIL | K_UP); tick(K_ABIL, K_ABIL | K_UP); for (int i = 0; i < 80; i++) tick(0, K_ABIL | K_UP);
        CHECK("a boost jump lands on the crate row or clears it", p_x > 5.0f * CELL); }
    arena(0, D_NORMAL); { for (int j = 2; j < 8; j++) map[j][5] = T_CRATE; p_x = 3.0f * CELL + 1.0f; p_z = 3.0f * CELL; p_yaw = 1.5708f; cam_ys = p_yaw; p_gx = p_x; p_gz = p_z;
        tick(K_ABIL, K_ABIL | K_UP); tick(K_ABIL, K_ABIL | K_UP); for (int i = 0; i < 60; i++) tick(0, K_ABIL | K_UP); for (int i = 0; i < 30; i++) tick(0, K_UP | K_ABIL);
        CHECK("Bmac can stand on a crate and walk across it", p_x > 5.0f * CELL && p_y > 0.5f || p_x > 6.0f * CELL);
        for (int i = 0; i < 160; i++) tick(0, K_UP); CHECK("walking off the far side drops him back to the floor", p_y == 0.0f && p_x > 6.0f * CELL); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 3.0f); e->hp = 99; tick(K_ABIL, K_ABIL); /* sprint */
        tick(K_USE, K_ABIL | K_USE); CHECK("sprint + C-down starts a slide", p_slide > 0);
        for (int i = 0; i < 25; i++) tick(0, K_ABIL); CHECK("a slide knocks a man down", e->st == ES_DOWN || e->hp < 99); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x + 1.0f, p_z + 1.0f); e->hp = 99; p_y = 0.9f; p_vy = 0.0f; tick(K_USE, K_USE); CHECK("C-down in the air starts a slam", p_slam == 1);
        for (int i = 0; i < 20; i++) tick(0, 0); CHECK("the slam lands", p_y == 0.0f && p_slam == 0); CHECK("the slam hurts a man at the landing", e->hp < 99); }
    /* ---- Tekken 6 ---- */
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->yaw = 0; p_mk = M_JAB; p_combo = 1; p_hp = P_HP; p_mt = 1; p_mhit = 0;
        float a = e->hp; player_melee_hits(); float normal = a - e->hp;
        arena(0, D_NORMAL); e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->yaw = 0; p_mk = M_JAB; p_combo = 1; p_hp = 20; tick(0, 0); CHECK("under 25% health is rage", p_rage == 1);
        float b = e->hp; player_melee_hits(); float raged = b - e->hp; CHECK("rage hits harder", raged > normal * 1.3f); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->st = ES_AIR; e->y = 1.0f; e->jug = 3; e->bound = 0; e->yaw = 0; p_mk = M_STRAIGHT; p_combo = 1; player_melee_hits();
        CHECK("a 2-limb blow deep in a juggle is a bound", e->bound == 1 && e->st == ES_AIR && e->vy >= BOUND_VY - 0.001f); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->yaw = 0; /* a wall right behind him */
        for (int j = 1; j < 9; j++) map[j][(int)((p_x) / CELL)] = T_FLOOR; int cj = (int)((p_z + 1.4f) / CELL); map[cj + 1][(int)(p_x / CELL)] = T_WALL; e->z = (cj + 1) * CELL - 0.5f; p_z = e->z - 1.4f; p_mk = M_UPPER; p_combo = 1; p_wep = W_FISTS;
        float h0 = e->hp; player_melee_hits(); CHECK("a heavy blow near a wall is a wall splat", h0 - e->hp > MELEE[M_UPPER].dmg + SPLAT_DMG - 0.5f && e->st == ES_DOWN); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->yaw = 0; e->pose = 5; p_mk = M_JAB; p_combo = 1; float h0 = e->hp; player_melee_hits(); float counter = h0 - e->hp;
        arena(0, D_NORMAL); e = mk(E_GRUNT, p_x, p_z + 1.4f); e->hp = 99; e->yaw = 0; p_mk = M_JAB; p_combo = 1; h0 = e->hp; player_melee_hits();
        CHECK("hitting a man mid-swing is a counter hit", counter > (h0 - e->hp) * 1.4f); }
    arena(0, D_NORMAL); { En *e = mk(E_BERSERK, p_x, p_z + 1.2f); e->cd = 0; e->yaw = 3.14159f; int hp0 = p_hp + p_sh;
        for (int i = 0; i < 8; i++) tick(0, 0); CHECK("a Berserker next to Bmac starts a grab", e->grab > 0);
        for (int i = 0; i < 40 && e->grab > GRAB_TICKS - BREAK_OPEN; i++) tick(0, 0); tick(K_FIRE, K_FIRE);
        CHECK("pressing 1 inside the window breaks the throw", e->grab == 0 && e->st == ES_DOWN && p_hp + p_sh == hp0); }
    arena(0, D_NORMAL); { En *e = mk(E_BERSERK, p_x, p_z + 1.2f); e->cd = 0; int hp0 = p_hp + p_sh; for (int i = 0; i < GRAB_TICKS + 12; i++) tick(0, 0);
        CHECK("an unbroken grab lands and hurts", p_hp + p_sh < hp0); }
    arena(0, D_NORMAL); { En *e = mk(E_BERSERK, p_x, p_z + 1.2f); e->cd = 0; int hp0 = p_hp + p_sh; for (int i = 0; i < 4; i++) tick(0, 0); tick(K_ABIL, K_ABIL | K_SR);
        for (int i = 0; i < GRAB_TICKS; i++) tick(0, K_SR);
        CHECK("a boost dodge escapes the grab", p_hp + p_sh == hp0); }
    /* ---- Halo 2 ---- */
    arena(0, D_NORMAL); { En *v = mk(E_VANG, p_x, p_z + 4.0f); float sh0 = v->sh, hp0 = v->hp; hit_enemy(v, 5.0f, 40, 1, 0, 0);
        CHECK("a Vanguard's shield soaks the first hits", v->sh < sh0 && v->hp == hp0 && v->st != ES_AIR);
        hit_enemy(v, 30.0f, 0, 0, 0, 0); CHECK("... and the next blow reaches his health", v->hp < hp0); }
    arena(0, D_NORMAL); { En *v = mk(E_VANG, p_x + 6, p_z + 6); En *s = mk(E_SCAV, p_x + 8, p_z + 6); s->hp = 3; kill_enemy(v); CHECK("when a leader falls the scavengers run", s->flee > 100);
        float d0 = f_sqrt((s->x - p_x) * (s->x - p_x) + (s->z - p_z) * (s->z - p_z)); for (int i = 0; i < 60; i++) { tick(0, 0); } float d1 = f_sqrt((s->x - p_x) * (s->x - p_x) + (s->z - p_z) * (s->z - p_z));
        CHECK("... and they move away from the player", d1 > d0); }
    arena(0, D_NORMAL); { p_wep = W_M6D; p_own |= 1 << W_M6D; p_mag[W_M6D] = 12; p_res[W_M6D] = 72; add_pk(p_x, p_z, PK_WEAPON, W_M7); pickup_update();
        CHECK("a second one-handed gun is wielded in the other hand", p_off == W_M7);
        int m1 = p_mag[W_M6D], m2 = p_mag[W_M7]; tick(K_FIRE | K_KICK, K_FIRE | K_KICK); CHECK("Z fires the main gun and A fires the off hand", p_mag[W_M6D] == m1 - 1 && p_mag[W_M7] == m2 - 1); }
    arena(0, D_NORMAL); { En *e = mk(E_GRUNT, p_x, p_z + 6.0f); e->hp = 40; p_yaw = 0; p_plas = 1; tick(K_GREN, K_GREN | K_WEAP); CHECK("R with C-up throws a sticky plasma grenade", p_plas == 0 && gr[0].kind == 1);
        for (int i = 0; i < 160; i++) { tick(0, 0); e->cd = 9999; } CHECK("the plasma grenade sticks and detonates", e->hp < 40 || e->st == ES_DEAD); }
    /* ---- difficulty ---- */
    arena(0, D_EASY); { En *a = mk(E_HEAVY, p_x + 5, p_z + 5); float easy = a->hp; arena(0, D_LEGENDARY); En *b = mk(E_HEAVY, p_x + 5, p_z + 5); CHECK("Legendary enemies have more health than Easy ones", b->hp > easy * 1.8f); }
    { int dm_e, dm_l; arena(0, D_EASY); p_sh = 0; p_hp = 1000; En *e = mk(E_SNIPER, p_x, p_z + 5); for (int k = 0; k < 40; k++) enemy_fire(e, p_x, p_z, 0); dm_e = 1000 - p_hp; p_inv = 0;
        arena(0, D_LEGENDARY); p_sh = 0; p_hp = 1000; e = mk(E_SNIPER, p_x, p_z + 5); for (int k = 0; k < 40; k++) enemy_fire(e, p_x, p_z, 0); dm_l = 1000 - p_hp; CHECK("Legendary enemy fire hurts more than Easy", dm_l > dm_e); }
    /* ---- shield flare ---- */
    arena(0, D_NORMAL); { p_sh = 10; hurt_player(15); CHECK("the shield popping starts the flare", p_sh == 0 && p_shpop > 0); p_hurt = 0; for (int i = 0; i < DIFFS[D_NORMAL].shdelay + 200; i++) tick(0, 0); CHECK("the shield recharges after the delay", p_sh > 0); }
    /* ---- checkpoints ---- */
    arena(0, D_NORMAL); { p_x = 4.0f * CELL; p_z = 4.0f * CELL; cp_save(); int n0 = nen; p_hp = 0; p_dead = 1; p_x = 1.0f; cp_load();
        CHECK("a checkpoint restores position and life", cp.valid && p_dead == 0 && p_hp >= 60 && f_abs(p_x - 4.0f * CELL) < 0.01f && nen == n0); }
    arena(1, D_NORMAL); { int moved = 0; for (int k = 0; k < 4000 && !cp.valid; k++) { /* walk the mission diagonal until the first area change */ p_x += 0.05f; p_z += 0.05f; if ((k % 40) == 0 && count_alive() >= 0) { p_hp = P_HP; } tick(0, 0); moved++; }
        CHECK("walking into the next area saves a checkpoint", cp.valid && g_cpa >= 1); }
    /* ---- survival ---- */
    g_diff = D_NORMAL; g_surv = 1; mi_cur = SURV_MISSION; rng_s = 5u; begin_mission(); kheld = 0; al[0].st = 2; al[1].st = 2; g_god = 1;
    for (int i = 0; i < 200; i++) tick(0, 0); CHECK("holdout spawns the first wave", g_wave == 1 && count_alive() > 4);
    for (int i = 0; i < nen; i++) kill_enemy(&en[i]); for (int i = 0; i < 400; i++) tick(0, 0); CHECK("clearing a wave brings a bigger one", g_wave == 2 && count_alive() > 6);
    g_god = 0; g_surv = 0;
    /* ---- the shell state machine: title -> four missions cleared -> ending. The feature checks above drive
     * game_tick() only, so the screens between the missions were never played by this harness: a wrong state
     * transition, a career record out of range or a mission counter running off the end would not be caught. ---- */
    {
        memset(&SV, 0, sizeof SV); kheld = 0; g_surv = 0; mi_cur = 0; p_score = 0; g_diff = D_NORMAL;
        goto_state(GS_TITLE);
        for (int i = 0; i < 25; i++) bm_update(0, 0, 0, 0);
        bm_update(K_START, K_START, 0, 0);
        CHECKF(gs == GS_PROLOGUE, "START on the title opens the prologue (state %d)", gs);
        for (int i = 0; i < 25; i++) bm_update(0, 0, 0, 0);
        bm_update(K_START, K_START, 0, 0);
        CHECKF(gs == GS_BRIEF && mi_cur == 0, "the prologue leads to mission 1's briefing (state %d, mission %d)", gs, mi_cur + 1);
        for (int m = 0; m < 4; m++)
        {
            for (int i = 0; i < 25; i++) bm_update(0, 0, 0, 0);
            bm_update(K_START, K_START, 0, 0);
            CHECKF(gs == GS_PLAY && mi_cur == m && nen > 0, "mission %d starts in play with men on the map (state %d, %d enemies)", m + 1, gs, nen);
            /* take the objective: every hostile down, the intel read, and stand on the extraction point */
            for (int i = 0; i < nen; i++) kill_enemy(&en[i]);
            p_intel = 1;
            if (MISSIONS[mi_cur].need_exit) { p_x = exit_x; p_z = exit_z; }
            int f = 0;
            while (gs == GS_PLAY && f++ < 4000) { p_hp = P_HP; p_sh = P_SHIELD; bm_update(0, 0, 0, 0); }
            CHECKF(gs == GS_CLEAR, "mission %d reaches the mission-complete card (state %d after %d ticks)", m + 1, gs, f);
            CHECKF(p_score > 0, "mission %d paid a score (%d)", m + 1, p_score);
            CHECKF((SV.cleared >> m) & 1, "mission %d is written to the career as cleared", m + 1);
            CHECKF(last_medal >= MEDAL_BRONZE && last_medal <= MEDAL_GOLD, "mission %d's card awards a real medal (%d)", m + 1, last_medal);
            for (int i = 0; i < 25; i++) bm_update(0, 0, 0, 0);
            bm_update(K_START, K_START, 0, 0);
            if (m < 3) CHECKF(gs == GS_BRIEF && mi_cur == m + 1, "mission %d hands over to mission %d's briefing (state %d, mission %d)", m + 1, m + 2, gs, mi_cur + 1);
        }
        CHECKF(gs == GS_ENDING, "clearing all four missions reaches the ending (state %d)", gs);
        CHECKF(career_cleared() == 4, "the career records four missions cleared (%d)", career_cleared());
        for (int i = 0; i < 25; i++) bm_update(0, 0, 0, 0);
        bm_update(K_START, K_START, 0, 0);
        CHECKF(gs == GS_TITLE, "the ending returns to the title screen (state %d)", gs);
        memset(&SV, 0, sizeof SV);
    }
    printf("\n%d checks, %d failed\n", checks, fails); return fails;
}
