/* PC test host for CONVENIENCE STORE 64: gcc -O1 host.c -o sthost -lm ; ./sthost frames [shots...] ; env ST_KEYS="a-b:UP+LEFT;.." ST_AT=x,z (start position in cells) ST_MIN=minutes
 * Writes /tmp/st_<frame>.ppm for each shot frame. */
#include <stdlib.h>
#include "../source/store.c"
int ds_hook(unsigned kd, unsigned kh, int *steps) { (void)kd; (void)kh; (void)steps; return 0; }
static int frame, total, nshots, shots[32], nk, ka[64], kb[64]; static unsigned km[64];
static u16 host_fb[SW * SH] __attribute__((aligned(8)));
pix_t *h_frame(void) { return host_fb; }
int h_steps(void) { return 1; }
void h_blip(int hz, int ch) { (void)hz; (void)ch; }
int host_song = -1; void h_mus_song(int id) { if (id != host_song) { host_song = id; if (getenv("ST_MUSLOG")) fprintf(stderr, "song %d\n", id); } }
void h_stick(int *sx, int *sy) { *sx = 0; *sy = 0; }
int h_save_read(void *b, int n) { const char *p = getenv("ST_SAVE"); FILE *f = p ? fopen(p, "rb") : 0; if (!f) return 0; int r = (int)fread(b, 1, n, f); fclose(f); return r == n; }
void h_save_write(const void *b, int n) { const char *p = getenv("ST_SAVE"); FILE *f = p ? fopen(p, "wb") : 0; if (!f) return; fwrite(b, 1, n, f); fclose(f); }
int h_save_media(void) { return getenv("ST_SAVE") ? 2 : 0; }
void h_start(void) { const char *e = getenv("ST_AT"); if (e) { float x, z, y = 0; if (sscanf(e, "%f,%f,%f", &x, &z, &y) >= 2) { p_x = x * CS; p_z = z * CS; p_yaw = cam_yaw = y; } } }
static int bot_on, bot_t, bot_last = -1, bot_pick;
static unsigned bot_keys(void)
{
    unsigned k = 0; bot_t++;
    if (gs_state == GS_TITLE) return (bot_t & 8) ? K_START : 0;
    if (gs_state == GS_CARD || gs_state == GS_END) return (bot_t & 8) ? K_KICK : 0;
    if (dialog_active()) { if (dq[dq_h].nopt && bot_pick >= 0) dsel = bot_pick % dq[dq_h].nopt; return (bot_t & 4) ? K_KICK : 0; }
    if (cur_beat != bot_last) { bot_last = cur_beat; fprintf(stderr, "beat %d/%d t=%d cash=%d day=%d: %s\n", cur_beat, NBEATS, bot_t, cash, game_day, cur_beat < NBEATS ? BEATS[cur_beat].obj : "DONE"); }
    if (cur_beat >= NBEATS) return 0; const Beat *b = &BEATS[cur_beat]; float tx, tz;
    if (room >= 0) { if (b->kind == BK_THIEVES && room == b->where) { caught3 = b->arg; return 0; } if (!sc_cur) leave_room(); return 0; }
    if (b->kind != BK_DRIVE && in_car >= 0) { cars[in_car].driver = -1; in_car = -1; }
    if (b->kind == BK_DRIVE && in_car < 0) { cars[0].driver = 0; in_car = 0; }
    if (beat_target(&tx, &tz)) { if (b->kind == BK_DRIVE) { cars[0].x = tx; cars[0].z = tz - 2; cars[0].speed = 0; } else { p_x = tx; p_z = tz + (b->kind == BK_SPOT ? 0 : 0.3f); } if (b->kind == BK_SPOT && b->where == SP_BUS && cash < b->arg) cash = b->arg; return (bot_t & 2) ? K_KICK : 0; }
    if (b->kind == BK_STARS) { wanted = 0; return 0; }
    return k;
}
static float hit_ped_x, hit_ped_z;
static void tp_hook(void)
{
    if (getenv("ST_STEAL") && gs_state != GS_TITLE) { int f0 = atoi(getenv("ST_STEAL"));
        if (frame == f0) { in_car = -1; room = -1; place_player((SPOT_START_X + 0.5f) * CS, (SPOT_START_Y + 8.5f) * CS, 0.0f); for (int i = 0; i < MAX_CARS; i++) if (i) cars[i].active = 0; cars[0].active = 1; cars[0].parked = 1; cars[0].driver = -1; cars[0].locked = 0; cars[0].speed = 0; cars[0].a = 0.7f; cars[0].x = p_x + 2.5f; cars[0].z = p_z; }
        if (frame == f0 + 60 || frame == f0 + 64 || frame == f0 + 70 || frame == f0 + 90 || frame == f0 + 160) fprintf(stderr, "STEAL f+%d in_car %d enter_t %d speed %.1f view %d camdiff %.2f wanted %.1f dlg %d near_car %d pause %d sc %d gs %d room %d car %.1f,%.1f p %.1f,%.1f act %d\n", frame - f0, in_car, enter_t, in_car >= 0 ? cars[in_car].speed : -1.0f, view_first, f_wrap(cam_yaw - p_yaw), wanted, dialog_active(), near_car, pause_t, sc_cur != 0, gs_state, room, cars[0].x, cars[0].z, p_x, p_z, cars[0].active); }
    if (getenv("ST_TURN") && frame == atoi(getenv("ST_TURN"))) fprintf(stderr, "TURN yaw %.2f cam %.2f diff %.2f view %d\n", p_yaw, cam_yaw, f_wrap(cam_yaw - p_yaw), view_first);
    if (getenv("ST_CARPUSH") && gs_state != GS_TITLE) { int f0 = atoi(getenv("ST_CARPUSH"));
        if (frame == f0) { in_car = -1; cars[0].active = 1; cars[0].parked = 1; cars[0].driver = -1; cars[0].speed = 0; cars[0].a = 0.7f; cars[0].x = p_x + 3; cars[0].z = p_z; }
        if (frame == f0 + 1) { p_x = cars[0].x + 0.6f; p_z = cars[0].z + 0.2f; }
        if (frame == f0 + 3) { float dx = p_x - cars[0].x, dz = p_z - cars[0].z, ca = f_cos(cars[0].a), sa = f_sin(cars[0].a);
            fprintf(stderr, "CARPUSH along %.2f side %.2f\n", dx * ca + dz * sa, -dx * sa + dz * ca); } }
    if (getenv("ST_CRASH") && frame == atoi(getenv("ST_CRASH")) && gs_state != GS_TITLE)
    {   /* ram a wall: find a free cell with a blocked cell to its east, put car 0 two metres short at speed */
        for (int cz = 4; cz < 60; cz++) for (int cx = 4; cx < 76; cx++) if (!blocked((cx + 0.5f) * CS, (cz + 0.5f) * CS, 1.3f) && !blocked((cx + 1.5f) * CS, (cz + 0.5f) * CS, 1.3f) && !blocked((cx + 2.5f) * CS, (cz + 0.5f) * CS, 1.3f) && blocked((cx + 3.5f) * CS, (cz + 0.5f) * CS, 1.3f) && !blocked((cx - 0.5f) * CS, (cz + 0.5f) * CS, 1.3f))\
        {   cars[0].active = 1; cars[0].driver = 0; cars[0].parked = 0; cars[0].dmg = 0; in_car = 0; cars[0].x = (cx + 1.0f) * CS; cars[0].z = (cz + 0.5f) * CS; cars[0].a = 0; cars[0].speed = 26; health = 100; car_crashes = 0; fprintf(stderr, "CRASHSET %d,%d\n", cx, cz); goto done; }
        done:;
    }
    if (getenv("ST_CRASH") && frame == atoi(getenv("ST_CRASH")) + 90) fprintf(stderr, "CRASHRESULT crashes %d health %d dmg %d speed %.1f\n", car_crashes, health, cars[0].dmg, cars[0].speed);
    /* --- crash tests: one car into the player, one car into a pedestrian, one car into a stopped car --- */
    if (getenv("ST_HITCAR") && frame == atoi(getenv("ST_HITCAR")) && gs_state != GS_TITLE)
    {   in_car = -1; room = -1; p_down = 0; fx_clear();
        for (int cy = 3; cy < WORLD_H - 3; cy++) for (int cx = 3; cx < WORLD_W - 4; cx++)
        {   int ld = lane_dir(world_grid[cy][cx]); if (ld < 0) continue; int dx = DXI[ld], dz = DZI[ld];
            if (lane_dir(world_grid[cy + dz][cx + dx]) != ld || lane_dir(world_grid[cy + 2 * dz][cx + 2 * dx]) != ld) continue;
            p_x = (cx + 2 * dx + 0.5f) * CS; p_z = (cy + 2 * dz + 0.5f) * CS; p_yaw = cam_yaw = f_atan2((float)dz, (float)dx);
            Car *c = &cars[5]; memset(c, 0, sizeof *c); c->x = (cx + 0.5f) * CS; c->z = (cy + 0.5f) * CS; c->dir = ld; c->a = f_atan2((float)dz, (float)dx);
            c->speed = 22; c->active = 1; c->driver = 1; c->color = 1; health = 100;
            fprintf(stderr, "HITSET lane %d cell %d,%d car %.1f,%.1f player %.1f,%.1f\n", ld, cx, cy, c->x, c->z, p_x, p_z); goto hitset; } hitset:;
    }
    if (getenv("ST_HITCAR") && frame >= atoi(getenv("ST_HITCAR")) && frame <= atoi(getenv("ST_HITCAR")) + 90 && frame % 10 == 0)
        fprintf(stderr, "HITRESULT f+%d down %d health %d fx %d carspeed %.1f player %.1f,%.1f gs %d pause %d sc %d room %d dial %d\n", frame - atoi(getenv("ST_HITCAR")), p_down, health, fx_alive(), cars[5].speed, p_x, p_z, gs_state, pause_t, sc_cur != 0, room, dialog_active());
    if (getenv("ST_HITPED") && frame == atoi(getenv("ST_HITPED")) && gs_state != GS_TITLE)
    {   room = -1; fx_clear();
        for (int cy = 3; cy < WORLD_H - 3; cy++) for (int cx = 3; cx < WORLD_W - 4; cx++)
        {   int ld = lane_dir(world_grid[cy][cx]); if (ld < 0) continue; int dx = DXI[ld], dz = DZI[ld];
            if (lane_dir(world_grid[cy][cx + dx]) != ld || lane_dir(world_grid[cy][cx + 2 * dx]) != ld) continue;
            Car *c = &cars[0]; memset(c, 0, sizeof *c); c->x = (cx + 0.5f) * CS; c->z = (cy + 0.5f) * CS; c->a = f_atan2((float)dz, (float)dx);
            c->speed = 20; c->driver = 0; c->active = 1; in_car = 0; p_x = c->x; p_z = c->z;
            Ped *q = &peds[0]; memset(q, 0, sizeof *q); q->x = (cx + dx + 0.5f) * CS; q->z = (cy + dz + 0.5f) * CS; q->active = 1; q->look = random_look();
            hit_ped_x = q->x; hit_ped_z = q->z; goto pedset; } pedset:;
    }
    if (getenv("ST_HITPED") && frame == atoi(getenv("ST_HITPED")) + 25)
    {   float mv = f_sqrt((peds[0].x - hit_ped_x) * (peds[0].x - hit_ped_x) + (peds[0].z - hit_ped_z) * (peds[0].z - hit_ped_z));
        fprintf(stderr, "PEDRESULT down %d moved %.2f fx %d pedspeed %.1f\n", peds[0].down, mv, fx_alive(), peds[0].speed); }
    if (getenv("ST_CARPASS") && frame == atoi(getenv("ST_CARPASS")) && gs_state != GS_TITLE)
    {   room = -1; fx_clear();
        for (int cy = 3; cy < WORLD_H - 3; cy++) for (int cx = 3; cx < WORLD_W - 4; cx++)
        {   int ld = lane_dir(world_grid[cy][cx]); if (ld < 0) continue; int dx = DXI[ld], dz = DZI[ld];
            if (lane_dir(world_grid[cy + dz][cx + dx]) != ld || lane_dir(world_grid[cy + 2 * dz][cx + 2 * dx]) != ld) continue;
            Car *p = &cars[0]; memset(p, 0, sizeof *p); p->x = (cx + 2 * dx + 0.5f) * CS; p->z = (cy + 2 * dz + 0.5f) * CS; p->a = f_atan2((float)dz, (float)dx); p->active = 1; p->parked = 1; p->driver = -1; in_car = -1; p_x = p->x; p_z = p->z;
            Car *c = &cars[5]; memset(c, 0, sizeof *c); c->x = (cx + 0.5f) * CS; c->z = (cy + 0.5f) * CS; c->dir = ld; c->a = p->a; c->speed = 22; c->active = 1; c->driver = 1;
            goto carpass; } carpass:;
    }
    if (getenv("ST_CARPASS") && frame == atoi(getenv("ST_CARPASS")) + 30)
        fprintf(stderr, "PASSRESULT gap %.2f dmg %d fx %d npcspeed %.1f\n", f_sqrt(d2(cars[0].x, cars[0].z, cars[5].x, cars[5].z)), cars[5].dmg, fx_alive(), cars[5].speed);
    /* --- personality test: one pedestrian of a chosen personality, one metre and a half in front --- */
    if (getenv("ST_NPC") && frame == atoi(getenv("ST_NPC")) && gs_state != GS_TITLE)
    {   const char *e2 = getenv("ST_PERS"); int pers = e2 ? atoi(e2) : 0;
        in_car = -1; room = -1; p_down = 0; fx_clear(); dq_n = 0; sc_cur = 0; health = 100;
        { float wx, wz; if (find_cell(1, p_x, p_z, 6, 24, &wx, &wz, 0)) { p_x = wx; p_z = wz; } }   /* away from the store door */
        Ped *q = &peds[0]; memset(q, 0, sizeof *q);
        q->x = p_x + f_sin(p_yaw) * 1.6f; q->z = p_z + f_cos(p_yaw) * 1.6f; q->a = p_yaw + 3.14159f;
        q->active = 1; q->kind = 0; q->pers = pers; q->hp = 2; q->look = random_look(); q->talk = 0;
        fprintf(stderr, "NPCSET pers %d hp %d at %.1f,%.1f player %.1f,%.1f yaw %.2f\n", pers, q->hp, q->x, q->z, p_x, p_z, p_yaw);
    }
    if (getenv("ST_NPC") && frame == atoi(getenv("ST_NPC")) + 100)
        fprintf(stderr, "NPCRESULT fight %d cower %d down %d hp %d health %d who [%s] line [%s]\n", peds[0].fight, peds[0].cower, peds[0].down, peds[0].hp, health, dq_n ? dq[dq_h].who : "-", dq_n ? dq[dq_h].text : "-");
    const char *e = getenv("ST_TP"); int f; float x, z; if (e && sscanf(e, "%d,%f,%f", &f, &x, &z) == 3 && frame == f) { p_x = x * CS; p_z = z * CS; if (getenv("ST_WANT")) { wanted = (float)atof(getenv("ST_WANT")); crime_clock = 0; } if (getenv("ST_YAW")) { p_yaw = cam_yaw = (float)atof(getenv("ST_YAW")); } if (getenv("ST_MINTP")) game_min = (float)atof(getenv("ST_MINTP")); if (getenv("ST_CASH")) cash = atoi(getenv("ST_CASH")); }
}
unsigned h_keys(void) { unsigned k = 0; tp_hook(); if (bot_on) return bot_keys(); for (int i = 0; i < nk; i++) if (frame >= ka[i] && frame <= kb[i]) k |= km[i]; return k; }
void h_present(const pix_t *buf)
{
    for (int i = 0; i < nshots; i++) if (shots[i] == frame) { char n[64]; sprintf(n, "/tmp/st_%d.ppm", frame); FILE *f = fopen(n, "wb"); fprintf(f, "P6 320 240 255\n"); for (int p = 0; p < SW * SH; p++) { u16 c = buf[p]; fputc((c & 31) * 255 / 31, f); fputc(((c >> 5) & 31) * 255 / 31, f); fputc(((c >> 10) & 31) * 255 / 31, f); } fclose(f); }
    if (frame % 300 == 0) fprintf(stderr, "f%d pos %.1f,%.1f cell %d,%d min %.0f polys %d\n", frame, p_x, p_z, (int)(p_x / CS), (int)(p_z / CS), game_min, poly_count);
    if (++frame >= total) exit(0);
}
static unsigned keyname(const char *t) { static const char *nm[] = { "UP", "DOWN", "LEFT", "RIGHT", "SL", "SR", "FIRE", "KICK", "RELOAD", "GREN", "ABIL", "WEAP", "USE", "START" }; for (int i = 0; i < 14; i++) if (!strcmp(t, nm[i])) return 1u << i; return 0; }
int main(int argc, char **argv)
{
    total = argc > 1 ? atoi(argv[1]) : 300; for (int i = 2; i < argc; i++) shots[nshots++] = atoi(argv[i]);
    const char *e = getenv("ST_KEYS"); if (e) { char buf[512]; strncpy(buf, e, 511); buf[511] = 0; char *sv1; for (char *s = strtok_r(buf, ";", &sv1); s; s = strtok_r(0, ";", &sv1)) { int a, b; char nm[64]; if (sscanf(s, "%d-%d:%63s", &a, &b, nm) == 3) { unsigned m = 0; char *sv2; for (char *t = strtok_r(nm, "+", &sv2); t; t = strtok_r(0, "+", &sv2)) m |= keyname(t); ka[nk] = a; kb[nk] = b; km[nk++] = m; } } }
    if (getenv("ST_BOT")) { bot_on = 1; bot_pick = getenv("ST_PICK") ? atoi(getenv("ST_PICK")) : 0; }
    if (getenv("ST_MIN")) game_min = (float)atof(getenv("ST_MIN"));
    if (getenv("ST_CHECK")) { for (int i = 0; i < SP_N; i++) { int x = SPOT_XY[i][0], y = SPOT_XY[i][1]; printf("%s (%d,%d) kind %d blocked %d | ", SPOT_NAME[i], x, y, cell_kind(x, y), blocked((x + 0.5f) * CS, (y + 0.5f) * CS, P_R)); for (int dy = -1; dy <= 1; dy++) { for (int dx = -1; dx <= 1; dx++) printf("%2d ", cell_kind(x + dx, y + dy)); printf("/ "); } printf("\n"); } return 0; }
    store_run(); return 0;
}
