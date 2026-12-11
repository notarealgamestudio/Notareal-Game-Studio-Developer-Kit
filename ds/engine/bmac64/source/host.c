/* PC test host for BMAC GOES TO WAR: gcc -O1 host.c -o bmhost -lm ; ./bmhost frames [shots...] ; env BM_START=n BM_GOD=1 BM_BOT=1 BM_KEYS="a-b:UP+FIRE;.."
 * Writes /tmp/bm_<frame>.ppm for each shot frame and prints a state line every 600 frames. The bot plays with the same keys a person has. */
#include <stdlib.h>
#include "bmac.c"
static int frame, total, nshots, shots[32], nk, ka[64], kb[64]; static unsigned km[64];
static int bot_on; static unsigned bot_keys; static int bot_toggle, host_fin_i = -1;
static u16 host_fb[SW * SH];
pix_t *h_frame(void) { return host_fb; }
int h_steps(void) { return 2; }
void h_blip(int hz, int ch) { (void)hz; (void)ch; }
void h_shot(int big) { (void)big; }
void h_stick(int *sx, int *sy) { *sx = 0; *sy = 0; }
static short tmp[MAXN][MAXN];
static int path_dir(float tx, float tz, float *wx, float *wz)     /* next waypoint on the way from the player to (tx,tz) */
{
    int ti = (int)(tx / CELL), tj = (int)(tz / CELL); if (solid_cell(ti, tj)) return 0; bfs(tmp, ti, tj);
    int ci = (int)(p_x / CELL), cj = (int)(p_z / CELL); if (tmp[cj][ci] < 0) return 0; if (tmp[cj][ci] == 0) { *wx = tx; *wz = tz; return 1; }
    int best = tmp[cj][ci], bi = ci, bj = cj; static const int ox[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, oz[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    for (int k = 0; k < 8; k++) { int ni = ci + ox[k], nj = cj + oz[k]; if (solid_cell(ni, nj) || tmp[nj][ni] < 0) continue; if (k >= 4 && (solid_cell(ci + ox[k], cj) || solid_cell(ci, cj + oz[k]))) continue; if (tmp[nj][ni] < best) { best = tmp[nj][ni]; bi = ni; bj = nj; } }
    cell_center(bi, bj, wx, wz); return 1;
}
static unsigned bot(void)
{
    unsigned k = 0; if (gs == GS_TITLE || gs == GS_PROLOGUE || gs == GS_BRIEF || gs == GS_CLEAR || gs == GS_ENDING || gs == GS_SELECT || gs == GS_OVER) { bot_toggle++; return (bot_toggle / 6) & 1 ? K_START : 0; }
    if (gs != GS_PLAY) return 0;
    const MissionDef *m = &MISSIONS[mi_cur]; float tx = p_x, tz = p_z; int have = 0, fight = -1; float bd = 1e9f;
    for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD) { float dx = en[i].x - p_x, dz = en[i].z - p_z, d = dx * dx + dz * dz; if (d < bd) { bd = d; fight = i; } }
    int melee_wep = (p_wep == W_FISTS || p_wep == W_SWORD);
    if (melee_wep) { float b2 = 1e9f; for (int i = 0; i < npk; i++) if (pk[i].on && pk[i].kind == PK_WEAPON) { float dx = pk[i].x - p_x, dz = pk[i].z - p_z, d = dx * dx + dz * dz; if (d < b2) { b2 = d; tx = pk[i].x; tz = pk[i].z; have = 1; } } }
    if (!have && p_hp < 45) { float b2 = 1e9f; for (int i = 0; i < npk; i++) if (pk[i].on && pk[i].kind == PK_HEALTH) { float dx = pk[i].x - p_x, dz = pk[i].z - p_z, d = dx * dx + dz * dz; if (d < b2 && d < 400) { b2 = d; tx = pk[i].x; tz = pk[i].z; have = 1; } } }
    int engaged = 0; float ex = 0, ez = 0, ed = 0;
    if (!have && fight >= 0 && (m->need_kill || g_surv || (fight >= 0 && bd < 20 * 20))) { ex = en[fight].x; ez = en[fight].z; ed = f_sqrt(bd); tx = ex; tz = ez; have = 1; engaged = 1; }
    if (!have && m->need_intel && !p_intel) for (int i = 0; i < npk; i++) if (pk[i].on && pk[i].kind == PK_INTEL) { tx = pk[i].x; tz = pk[i].z; have = 1; }
    if (!have) { tx = exit_x; tz = exit_z; }
    float wx = tx, wz = tz; int vis = engaged && los(p_x, p_z, ex, ez); if (!vis) path_dir(tx, tz, &wx, &wz);
    if (vis) { wx = ex; wz = ez; }
    /* the camera is the aim, so the bot turns the LOOK control onto the waypoint and then walks forward: the same two
     * hands a person uses on the pad (left stick walks, d-pad looks). It never strafes to a waypoint. */
    float dx = wx - p_x, dz = wz - p_z, want = f_atan2(dx, dz), rel = f_wrap(want - cam_ys);
    if (rel > 0.06f) k |= K_LR; else if (rel < -0.06f) k |= K_LL;
    int facing = f_abs(rel) < 0.35f;
    if (engaged && vis)
    {
        if (melee_wep) { if (ed > 2.2f) { if (facing || f_abs(rel) < 1.2f) k |= K_UP; }
            else if (facing || ed < 1.6f) {
                /* unarmed: walk the ten-hit string with the limb the next blow asks for, like a person reading the move list */
                int nxt = (p_cw > 0 && p_combo > 0) ? MELEE[p_mk].next : M_JAB;
                const char *lb = MELEE[nxt].limb;
                if (!strcmp(lb, "1")) k |= K_FIRE; else if (!strcmp(lb, "2")) k |= K_KICK; else if (!strcmp(lb, "3")) k |= K_SL; else if (!strcmp(lb, "4")) k |= K_SR; else { k |= K_FIRE; k |= K_KICK; }
            } }
        else { float stand = ETYPES[en[fight].type].range < 20 ? 7.0f : 12.0f; if (ed > stand && (facing || f_abs(rel) < 1.2f)) k |= K_UP; if (facing || f_abs(rel) < 0.4f || ed < 4) { bot_toggle++; if (!(WEAPONS[p_wep].autofire == 0 && (bot_toggle & 1))) k |= K_FIRE; } if (ed < 3.0f) k |= K_DOWN; }
        if (ed < 2.5f && !melee_wep) { bot_toggle++; if ((bot_toggle / 5) & 1) k |= K_KICK; }
    }
    else if (f_abs(rel) < 1.2f) k |= K_UP;
    if (!engaged && (g_ticks & 63) < 40 && p_sprintcd == 0) k |= K_ABIL;
    if (p_gren > 0 && engaged && vis && ed > 6 && ed < 12 && (g_ticks % 120) == 0) k |= K_GREN;
    if (p_wep != W_FISTS && p_mag[p_wep] < 2 && p_res[p_wep] > 0) k |= K_RELOAD;
    if (p_wep == W_FISTS && (p_own & ~1) && !melee_wep) k |= K_WEAP;
    return k & ~((g_ticks & 1) ? 0 : 0);
}
unsigned h_keys(void)
{
    unsigned k = bot_on ? bot() : 0; for (int i = 0; i < nk; i++) if (frame >= ka[i] && frame <= kb[i]) k |= km[i]; return k;
}
void h_present(const pix_t *buf)
{
    for (int i = 0; i < nshots; i++) if (shots[i] == frame) { char n[64]; sprintf(n, "/tmp/bm_%d.ppm", frame); FILE *f = fopen(n, "wb"); fprintf(f, "P6 320 240 255\n"); for (int p = 0; p < SW * SH; p++) { u16 c = buf[p]; fputc((c & 31) << 3, f); fputc(((c >> 5) & 31) << 3, f); fputc(((c >> 10) & 31) << 3, f); } fclose(f); }
    if (frame % 600 == 0 || (frame % 60 == 0 && getenv("BM_V"))) fprintf(stderr, "f%d gs %d m%d hp %d sh %d wep %d mag %d/%d kills %d alive %d intel %d done %d ticks %d exec %d/%d pos %.1f,%.1f yaw %.2f tilt %.2f polys %d\n", frame, gs, mi_cur, p_hp, p_sh, p_wep, p_mag[p_wep], p_res[p_wep], p_kills, count_alive(), p_intel, g_done, g_ticks, p_exec, p_execT, p_x, p_z, cam_ys, cam_ps, poly_count);
    if (getenv("BM_DUMP") && (gs == GS_ENDING || frame == total - 1)) { for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD) { int ci = (int)(en[i].x / CELL), cj = (int)(en[i].z / CELL); fprintf(stderr, "  en %d type %d st %d hp %.1f pos %.1f,%.1f cell %d,%d dmap %d pkts %d\n", i, en[i].type, en[i].st, en[i].hp, en[i].x, en[i].z, ci, cj, dmap[cj][ci], npk); } }
    if (gs == GS_ENDING || (getenv("BM_STOPCLEAR") && gs == GS_CLEAR)) { fprintf(stderr, "END state %d at frame %d mission %d kills %d score %d ticks %d\n", gs, frame, mi_cur, p_kills, p_score, g_ticks); exit(0); }
    if (gs == GS_OVER && getenv("BM_STOPOVER")) { fprintf(stderr, "FAILED mission %d at frame %d kills %d alive %d\n", mi_cur, frame, p_kills, count_alive()); exit(2); }
    if (++frame >= total) exit(0);
}
/* UP/DOWN/LEFT/RIGHT are the WALK (left stick); LU/LD/LL/LR are the LOOK (the d-pad) */
static unsigned keyname(const char *t) { static const char *nm[] = { "UP", "DOWN", "LEFT", "RIGHT", "SL", "SR", "FIRE", "KICK", "RELOAD", "GREN", "ABIL", "WEAP", "USE", "START", "LU", "LD", "LL", "LR" }; for (int i = 0; i < 18; i++) if (!strcmp(t, nm[i])) return 1u << i; return 0; }
int main(int argc, char **argv)
{
    total = argc > 1 ? atoi(argv[1]) : 600; for (int i = 2; i < argc; i++) shots[nshots++] = atoi(argv[i]);
    const char *e = getenv("BM_KEYS"); if (e) { char buf[512]; strncpy(buf, e, 511); buf[511] = 0; char *sv1; for (char *s = strtok_r(buf, ";", &sv1); s; s = strtok_r(0, ";", &sv1)) { int a, b; char names[128]; if (sscanf(s, "%d-%d:%s", &a, &b, names) < 3) continue; unsigned m = 0; char *sv2; for (char *t = strtok_r(names, "+", &sv2); t; t = strtok_r(0, "+", &sv2)) m |= keyname(t); ka[nk] = a; kb[nk] = b; km[nk++] = m; } }
    if (getenv("BM_V") && nk) fprintf(stderr, "keys: %d hold(s), first frames %d-%d mask %x\n", nk, ka[0], kb[0], km[0]);
    g_god = getenv("BM_GOD") != 0; bot_on = getenv("BM_BOT") != 0;
    if (getenv("BM_DIFF")) g_diff = atoi(getenv("BM_DIFF")) % D_COUNT;
    if (getenv("BM_SURV")) { g_surv = 1; mi_cur = SURV_MISSION; rng_s = 777u; begin_mission(); }
    if (getenv("BM_START")) { mi_cur = atoi(getenv("BM_START")); rng_s = 777u; begin_mission(); if (getenv("BM_FISTS") == 0 && getenv("BM_GUN")) { int w = atoi(getenv("BM_GUN")); p_own |= 1 << w; p_wep = w; p_mag[w] = WEAPONS[w].mag; p_res[w] = WEAPONS[w].reserve; } }
    /* BM_SPAWN="4,5,6" clears the mission's men and stands one of each listed type in front of Bmac, holding fire, so a screenshot can show them */
    if (getenv("BM_SPAWN")) { char buf[64]; strncpy(buf, getenv("BM_SPAWN"), 63); buf[63] = 0; nen = 0; int k = 0; for (char *t = strtok(buf, ","); t; t = strtok(0, ",")) { spawn_enemy(atoi(t), 1, 1); En *q = &en[nen - 1]; float d = 2.6f + k * 1.9f, lat = (k % 2 ? 1.0f : -1.0f) * 0.9f; q->x = p_x + f_sin(p_yaw) * d + f_cos(p_yaw) * lat; q->z = p_z + f_cos(p_yaw) * d - f_sin(p_yaw) * lat; q->yaw = p_yaw + 3.14159f; q->st = ES_ALERT; q->cd = ETYPES[q->type].melee ? 0 : 9999; k++; } }
    /* BM_FINISH=air|ground|wall|stand stages one enemy in that state and presses 1+2, so the four finishes can be looked at */
    const char *fin = getenv("BM_FINISH");
    if (fin)
    {
        p_wep = W_FISTS; p_own |= 1;              /* the finish is an unarmed move */
        for (int i = 0; i < nen; i++)
        {
            En *q = &en[i]; if (q->st == ES_DEAD || q->type == E_KANE || i == 0) continue;   /* 0 is the scripted demo kill */
            host_fin_i = i;
            q->st = ES_ALERT; q->x = p_x + f_sin(p_yaw) * 0.8f; q->z = p_z + f_cos(p_yaw) * 0.8f; q->yaw = p_yaw;   /* facing away: his back to Bmac */
            if (!strcmp(fin, "air")) { q->st = ES_AIR; q->y = 1.0f; q->vy = 0; q->t = 0; }
            else if (!strcmp(fin, "ground")) { q->st = ES_DOWN; q->t = 400; q->fall = 1.45f; }
            else if (!strcmp(fin, "wall"))
            {
                int done = 0;
                for (int ci = 2; ci < N - 2 && !done; ci++) for (int cj = 2; cj < N - 2 && !done; cj++)
                    if (!solid_cell(ci, cj) && solid_cell(ci + 1, cj)) { cell_center(ci, cj, &q->x, &q->z); p_x = q->x - 0.9f; p_z = q->z; p_yaw = 1.5708f; q->yaw = 1.5708f; done = 1; }
            }
            break;
        }
        ka[nk] = 1; kb[nk] = 8; km[nk++] = K_FIRE | K_KICK;
    }
    bm_run(); return 0;
}
