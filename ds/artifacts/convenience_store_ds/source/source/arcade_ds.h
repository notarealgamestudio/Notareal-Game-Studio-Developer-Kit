/* arcade_ds.h - the three Holo Hits cabinets, borrowed from the Game Boy Color expansion and the DS ICW arcade:
 *   VIPER BROS   - side-scrolling platformer (run, jump, stomp snakes, tail shot, coins, goal)
 *   PILLMAN      - dot-maze chase (4 ghosts, power pellets, extra levels)
 *   LAST DAYDREAM- top-down dream RPG (collect 3 shards, random battles, FIGHT / SKILL / GUARD / RUN)
 * Open the cabinets in Holo Hits (room 11) with B. Drawn into fb (256x192). High scores live in arc_hi[3] and are saved. */
#pragma once

static int arc_state;          /* 0 closed, 1 cabinet menu, 2 Viper Bros, 3 Pillman, 4 Last Daydream */
static int arc_sel;
static int arc_t;
static void arcade_open(void) { arc_state = 1; arc_sel = 0; arc_t = 0; }

/* ================= shared cabinet menu ================= */
static void a_score_hi(int idx, const char *name)
{
    char b[32], n[12]; strcpy(b, name); strcat(b, "  HI "); itoa_(arc_hi[idx], n); strcat(b, n); txt(18, 132 + idx * 12, b, RGB15(22, 22, 28), 1);
}
static void arc_draw_menu(void)
{
    rect(0, 0, SW, SH, RGB15(2, 2, 7));
    for (int i = 0; i < 24; i++) rect(0, 150 + i, SW, 1, RGB15(2 + i / 6, 2, 5 + i / 4));
    txt_c(SW / 2, 8, "HOLO HITS", RGB15(31, 30, 22), 3);
    txt_c(SW / 2, 34, "LAKEWOOD ARCADE CABINETS", RGB15(24, 14, 26), 1);
    static const char *NM[4] = { "VIPER BROS", "PILLMAN", "LAST DAYDREAM", "BACK TO THE STORE" };
    for (int i = 0; i < 4; i++)
    {   int y = 56 + i * 20; rect(36, y - 4, 184, 17, i == arc_sel ? RGB15(28, 10, 10) : RGB15(6, 6, 12));
        txt(48, y, i == arc_sel ? "> " : "  ", RGB15(31, 30, 20), 1); txt(64, y, NM[i], i == arc_sel ? RGB15(31, 30, 22) : RGB15(20, 20, 26), 1);
    }
    a_score_hi(0, "VIPER HI"); a_score_hi(1, "PILL HI"); a_score_hi(2, "DREAM HI");
    txt_c(SW / 2, 180, "A: PLAY   B: LEAVE   D-PAD: PICK", RGB15(18, 22, 26), 1);
}

/* ================= VIPER BROS ================= */
#define VB_W 1400.0f
static float vb_px, vb_py, vb_vx, vb_vy, vb_cam, vb_ex[6], vb_ey[6], vb_ed[6];
static int vb_on, vb_face, vb_lives, vb_state, vb_inv, vb_shoot, vb_hit, vb_cgot[12], vb_score, vb_t;
static const float VB_PLAT[7][3] = { {200,132,64}, {330,108,56}, {500,126,70}, {640,104,48}, {840,132,60}, {980,112,60}, {1120,128,70} };
static const float VB_COIN[12][2] = { {120,140},{230,116},{350,94},{520,110},{660,88},{860,116},{1000,98},{1150,112},{40,140},{600,140},{920,140},{1240,140} };
static const float VB_ENX[6] = { 260, 560, 700, 900, 1060, 1210 };
static const float VB_ENSPD[6] = { 0.7f, 0.8f, 0.6f, 0.85f, 0.7f, 0.9f };
static float vb_enx0[6], vb_enx1[6];
static float vb_ground_top(float x)
{
    if (x > 0 && x < 420) return 166; if (x > 470 && x < 760) return 166; if (x > 820 && x < VB_W) return 166; return -1;
}
static void vb_init(void)
{
    vb_lives = 3; vb_score = 0; vb_state = 0; vb_t = 0;
    memset(vb_cgot, 0, sizeof vb_cgot);
    for (int i = 0; i < 6; i++) { vb_ex[i] = VB_ENX[i]; vb_ey[i] = 159; vb_ed[i] = (i & 1) ? -1 : 1; vb_enx0[i] = VB_ENX[i] - 50; vb_enx1[i] = VB_ENX[i] + 50; }
    vb_px = 24; vb_py = 150; vb_vx = vb_vy = 0; vb_on = 0; vb_face = 1; vb_inv = 0; vb_shoot = 0; vb_hit = 0; vb_cam = 0;
}
static void vb_hurt(void)
{
    if (vb_inv > 0) return;
    vb_lives--; h_blip(180, 1);
    if (vb_lives <= 0) { vb_state = 2; vb_hit = 1; if (vb_score > arc_hi[0]) arc_hi[0] = vb_score; return; }
    vb_px = 24; vb_py = 150; vb_vy = 0; vb_inv = 80;
}
static int vb_step(unsigned kd, unsigned kh)
{
    vb_t++;
    if (vb_state != 0)
    {   rect(0, 0, SW, SH, RGB15(2, 2, 6)); txt_c(SW / 2, 60, vb_state == 1 ? "CASE CLEARED!" : "GAME OVER", vb_state == 1 ? RGB15(31, 28, 8) : RGB15(31, 8, 8), 2);
        char b[32]; strcpy(b, "SCORE "); itoa_(vb_score, b + 6); txt_c(SW / 2, 92, b, RGB15(31, 31, 31), 1);
        strcpy(b, "HI "); itoa_(arc_hi[0], b + 3); txt_c(SW / 2, 106, b, RGB15(22, 26, 31), 1);
        txt_c(SW / 2, 132, "A: BACK TO CABINETS   START: MENU", RGB15(18, 22, 26), 1);
        if (kd & K_KICK) { h_blip(700, 0); return 1; }
        return 0;
    }
    if (kh & K_LEFT) { vb_vx = -1.8f; vb_face = -1; } else if (kh & K_RIGHT) { vb_vx = 1.8f; vb_face = 1; } else vb_vx = 0;
    if ((kd & K_KICK) && vb_on) { vb_vy = -5.3f; vb_on = 0; h_blip(620, 0); }
    if ((kd & K_RELOAD) && vb_shoot <= 0) { vb_shoot = 26; h_blip(1400, 0); }
    if (vb_inv > 0) vb_inv--;
    if (vb_hit > 0) vb_hit--;
    /* tail shot */
    if (vb_shoot > 0)
    {   float sx = vb_px + vb_face * (12 + (26 - vb_shoot) * 3.2f); int hit = 0;
        for (int i = 0; i < 6; i++) if (vb_ex[i] > -100 && f_abs(sx - vb_ex[i]) < 10 && f_abs(vb_py - vb_ey[i]) < 12) { vb_ex[i] = -999; vb_score += 100; vb_hit = 8; h_blip(1500, 0); hit = 1; }
        vb_shoot--; if (hit) vb_shoot = 0;
    }
    /* move */
    vb_px += vb_vx; if (vb_px < 8) vb_px = 8; if (vb_px > VB_W - 8) vb_px = VB_W - 8;
    float prevb = vb_py + 7; vb_vy += 0.28f; if (vb_vy > 8) vb_vy = 8; vb_py += vb_vy; vb_on = 0;
    float land = 1e9f;
    float gt = vb_ground_top(vb_px); if (gt > 0 && vb_py + 7 >= gt && prevb <= gt + 2 && vb_vy >= 0) land = gt;
    for (int i = 0; i < 7; i++) if (vb_px + 6 > VB_PLAT[i][0] && vb_px - 6 < VB_PLAT[i][0] + VB_PLAT[i][2] && vb_py + 7 >= VB_PLAT[i][1] && prevb <= VB_PLAT[i][1] + 2 && vb_vy >= 0) { if (VB_PLAT[i][1] < land) land = VB_PLAT[i][1]; }
    if (land < 1e8f) { vb_py = land - 7; vb_vy = 0; vb_on = 1; }
    if (vb_py > 210) vb_hurt();
    /* enemies */
    for (int i = 0; i < 6; i++)
    {   if (vb_ex[i] < -100) continue;
        vb_ex[i] += vb_ed[i] * VB_ENSPD[i]; if (vb_ex[i] < vb_enx0[i]) vb_ed[i] = 1; if (vb_ex[i] > vb_enx1[i]) vb_ed[i] = -1;
        if (f_abs(vb_px - vb_ex[i]) < 10 && f_abs(vb_py - vb_ey[i]) < 12)
        {   if (vb_vy > 0 && vb_py < vb_ey[i] - 2) { vb_ex[i] = -999; vb_vy = -4.4f; vb_score += 200; vb_hit = 8; h_blip(900, 0); }
            else vb_hurt();
        }
    }
    /* coins */
    for (int i = 0; i < 12; i++) if (!vb_cgot[i] && f_abs(vb_px - VB_COIN[i][0]) < 8 && f_abs(vb_py - VB_COIN[i][1]) < 10) { vb_cgot[i] = 1; vb_score += 50; h_blip(1568, 0); }
    if (vb_px > 1340) { vb_state = 1; vb_score += 1000; if (vb_score > arc_hi[0]) arc_hi[0] = vb_score; h_blip(1046, 0); }
    /* ---- draw ---- */
    vb_cam = vb_px - 100; if (vb_cam < 0) vb_cam = 0; if (vb_cam > VB_W - SW) vb_cam = VB_W - SW;
    for (int i = 0; i < 12; i++) rect(0, i * 16, SW, 16, RGB15(9, 14, 26 - i));
    for (int i = 0; i < 9; i++) { int mx = (int)((i * 190 - vb_cam * 0.3f)); mx = ((mx % 600) + 600) % 600 - 60; fillpoly2((int[]){ mx, mx + 60, mx + 120 }, (int[]){ 120, 62 + (i & 3) * 10, 120 }, 3, RGB15(7, 9, 14)); }
    rect(0, 150, SW, 42, RGB15(3, 12, 5));
    /* ground segments */
    { float gx[3][2] = { {0, 420}, {470, 760}, {820, VB_W} }; for (int i = 0; i < 3; i++) { int x0 = (int)(gx[i][0] - vb_cam), x1 = (int)(gx[i][1] - vb_cam); if (x1 < 0 || x0 > SW) continue; rect(x0, 166, x1 - x0, 26, RGB15(12, 8, 4)); rect(x0, 166, x1 - x0, 4, RGB15(6, 22, 7)); } }
    for (int i = 0; i < 7; i++) { int x = (int)(VB_PLAT[i][0] - vb_cam), y = (int)VB_PLAT[i][1], w = (int)VB_PLAT[i][2]; if (x + w < 0 || x > SW) continue; rect(x, y, w, 8, RGB15(14, 12, 10)); rect(x, y, w, 2, RGB15(24, 22, 14)); }
    for (int i = 0; i < 12; i++) if (!vb_cgot[i]) { int x = (int)(VB_COIN[i][0] - vb_cam), y = (int)VB_COIN[i][1]; if (x > -8 && x < SW) { rect(x - 3, y - 4, 6, 8, RGB15(31, 26, 6)); rect(x - 1, y - 2, 2, 4, RGB15(31, 31, 22)); } }
    /* goal */
    { int x = (int)(1340 - vb_cam); if (x > -8 && x < SW + 8) { rect(x, 92, 4, 74, RGB15(22, 22, 26)); rect(x + 4, 94, 30, 18, ((vb_t >> 3) & 1) ? RGB15(31, 8, 8) : RGB15(28, 26, 6)); } }
    for (int i = 0; i < 6; i++) if (vb_ex[i] > -100)
    {   int x = (int)(vb_ex[i] - vb_cam), y = (int)vb_ey[i];
        if (x < -16 || x > SW + 16) continue;
        rect(x - 6, y - 6, 12, 9, RGB15(8, 26, 8)); rect(x - 6 + (vb_ed[i] > 0 ? 5 : 0), y - 9, 7, 4, RGB15(12, 30, 10)); rect(x - 4 + (vb_ed[i] > 0 ? 5 : 0), y - 8, 2, 2, RGB15(31, 31, 4)); rect(x - 2, y + 3, 4, 3, RGB15(28, 20, 4));
    }
    if (vb_shoot > 0) { int x = (int)(vb_px + vb_face * (12 + (26 - vb_shoot) * 3.2f) - vb_cam), y = (int)vb_py; rect(x - 4, y - 2, 8, 4, RGB15(31, 26, 6)); }
    if (vb_state == 0 && !((vb_inv > 0) && ((vb_t >> 2) & 1)))
    {   int x = (int)(vb_px - vb_cam), y = (int)vb_py;
        rect(x - 5, y - 7, 10, 6, RGB15(26, 22, 16));          /* head */
        rect(x - 5, y - 7, 10, 2, RGB15(6, 16, 8));            /* cap */
        rect(x - 4 + (vb_face > 0 ? 4 : 0), y - 4, 2, 2, RGB15(2, 2, 2));
        rect(x - 5, y - 1, 10, 6, RGB15(6, 20, 10));           /* body */
        rect(x - 5, y - 1, 10, 2, RGB15(28, 22, 8));           /* belt */
        int leg = (vb_vx != 0 && (vb_t >> 2) & 1) ? 2 : 0;
        rect(x - 4, y + 5, 3, 3 - leg, RGB15(12, 8, 6)); rect(x + 1, y + 5, 3, 3, RGB15(12, 8, 6));
    }
    rect(0, 0, SW, 14, RGB15(2, 2, 6)); txt(4, 3, "VIPER BROS", RGB15(12, 28, 12), 1);
    { char b[32]; strcpy(b, "SCORE "); itoa_(vb_score, b + 6); txt(92, 3, b, RGB15(31, 31, 31), 1); strcpy(b, "LIVES "); itoa_(vb_lives, b + 6); txt(188, 3, b, RGB15(31, 20, 12), 1); }
    return 0;
}

/* ================= PILLMAN ================= */
static const char *PM_ROWS[13] = {
    "#####################",
    "#.........#.........#",
    "#o##.###..#..###.##o#",
    "#...................#",
    "#.##.#.#####.#.#.##.#",
    "#....#...#...#....#.#",
    "#.####.##...##.####.#",
    "#....#...#...#....#.#",
    "#.##.#.#####.#.#.##.#",
    "#...................#",
    "#o##.###..#..###.##o#",
    "#.........#.........#",
    "#####################"
};
#define PM_X0 44
#define PM_Y0 34
static char pm_map[13][22];
static int pm_rem, pm_score, pm_lives, pm_lvl, pm_state, pm_t, pm_power, pm_combo, pm_freeze, pm_sel;
static float pm_x, pm_y, pm_dx, pm_dy, pm_wx, pm_wy;
static float pm_gx[4], pm_gy[4]; static int pm_gtx[4], pm_gty[4], pm_gdx[4], pm_gdy[4], pm_geaten[4];
static const int PM_GHX[4] = { 1, 19, 9, 11 }, PM_GHY[4] = { 1, 1, 11, 11 };
static int pm_can(int cx, int cy) { return cx >= 0 && cy >= 0 && cx < 21 && cy < 13 && pm_map[cy][cx] != '#'; }
static int pm_free(float x, float y, float r)
{   int x0 = (int)((x - r) / 8), x1 = (int)((x + r) / 8), y0 = (int)((y - r) / 8), y1 = (int)((y + r) / 8);
    for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) if (!pm_can(cx, cy)) return 0;
    return 1;
}
static void pm_place_actors(void)
{
    pm_x = 10 * 8 + 4; pm_y = 9 * 8 + 4; pm_dx = -1; pm_dy = 0; pm_wx = pm_wy = 0; pm_power = 0; pm_combo = 0; pm_freeze = 0;
    for (int i = 0; i < 4; i++) { pm_gtx[i] = PM_GHX[i]; pm_gty[i] = PM_GHY[i]; pm_gx[i] = pm_gtx[i] * 8 + 4; pm_gy[i] = pm_gty[i] * 8 + 4; pm_gdx[i] = (i & 1) ? -1 : 1; pm_gdy[i] = (i == 1) ? 0 : 0; pm_geaten[i] = 0; }
}
static void pm_init_level(int fresh)
{
    if (fresh) { pm_lives = 3; pm_score = 0; pm_lvl = 0; pm_state = 0; pm_t = 0; }
    pm_rem = 0;
    for (int y = 0; y < 13; y++) for (int x = 0; x < 21; x++) { pm_map[y][x] = PM_ROWS[y][x]; if (pm_map[y][x] == '.' || pm_map[y][x] == 'o') pm_rem++; }
    pm_place_actors(); pm_sel = 0;
}
static void pm_ghost_pick(int i)
{
    static const int DX[4] = { 0, 0, -1, 1 }, DY[4] = { -1, 1, 0, 0 };
    int tx = pm_gtx[i], ty = pm_gty[i], px = (int)(pm_x / 8), py = (int)(pm_y / 8);
    int opts[4], n = 0;
    for (int d = 0; d < 4; d++)
    {   if (DX[d] == -pm_gdx[i] && DY[d] == -pm_gdy[i]) continue;
        if (pm_can(tx + DX[d], ty + DY[d])) opts[n++] = d;
    }
    if (!n) { for (int d = 0; d < 4; d++) if (pm_can(tx + DX[d], ty + DY[d])) opts[n++] = d; }
    if (!n) { pm_gdx[i] = pm_gdy[i] = 0; return; }
    int pick = opts[rndi(n)];
    if (rndi(100) >= 25)
    {   int best = opts[0], bd = pm_power > 0 ? -1 : 99999;
        for (int k = 0; k < n; k++)
        {   int d = opts[k], nx = tx + DX[d], ny = ty + DY[d], dist = (nx - px) * (nx - px) + (ny - py) * (ny - py);
            if (pm_power > 0 ? dist > bd : dist < bd) { bd = dist; best = d; }
        }
        pick = best;
    }
    pm_gdx[i] = DX[pick]; pm_gdy[i] = DY[pick];
}
static void pm_ghost_move(int i, float sp)
{
    if (pm_geaten[i]) { pm_gtx[i] = 10; pm_gty[i] = 7; pm_gx[i] = 10 * 8 + 4; pm_gy[i] = 7 * 8 + 4; pm_gdx[i] = 1; pm_gdy[i] = 0; pm_geaten[i] = 0; return; }
    if (pm_gdx[i] == 0 && pm_gdy[i] == 0) { pm_ghost_pick(i); return; }
    float tx = (pm_gtx[i] + pm_gdx[i]) * 8 + 4, ty = (pm_gty[i] + pm_gdy[i]) * 8 + 4;
    float dx = tx - pm_gx[i], dy = ty - pm_gy[i], d = f_sqrt(dx * dx + dy * dy);
    if (d <= sp) { pm_gx[i] = tx; pm_gy[i] = ty; pm_gtx[i] += pm_gdx[i]; pm_gty[i] += pm_gdy[i]; pm_ghost_pick(i); }
    else { pm_gx[i] += dx / d * sp; pm_gy[i] += dy / d * sp; }
}
static int pm_step(unsigned kd, unsigned kh)
{
    pm_t++;
    if (pm_state != 0)
    {   rect(0, 0, SW, SH, RGB15(1, 1, 4)); txt_c(SW / 2, 58, pm_state == 1 ? "MAZE CLEARED!" : "GAME OVER", pm_state == 1 ? RGB15(31, 28, 8) : RGB15(31, 8, 8), 2);
        char b[32]; strcpy(b, "SCORE "); itoa_(pm_score, b + 6); txt_c(SW / 2, 90, b, RGB15(31, 31, 31), 1);
        strcpy(b, "HI "); itoa_(arc_hi[1], b + 3); txt_c(SW / 2, 104, b, RGB15(22, 26, 31), 1);
        txt_c(SW / 2, 132, "A: BACK TO CABINETS   START: MENU", RGB15(18, 22, 26), 1);
        if (kd & K_KICK) { h_blip(700, 0); return 1; }
        return 0;
    }
    if (kd & K_UP) { pm_wx = 0; pm_wy = -1; } else if (kd & K_DOWN) { pm_wx = 0; pm_wy = 1; } else if (kd & K_LEFT) { pm_wx = -1; pm_wy = 0; } else if (kd & K_RIGHT) { pm_wx = 1; pm_wy = 0; }
    if (pm_freeze > 0) { pm_freeze--; }
    else
    {
        float sp = 1.3f + pm_lvl * 0.08f; if (sp > 1.8f) sp = 1.8f;
        int cx = (int)(pm_x / 8), cy = (int)(pm_y / 8); float ccx = cx * 8 + 4, ccy = cy * 8 + 4;
        int atc = (f_abs(pm_x - ccx) < 1.2f && f_abs(pm_y - ccy) < 1.2f);
        if (atc)
        {   pm_x = ccx; pm_y = ccy;
            if ((pm_wx || pm_wy) && (pm_wx != pm_dx || pm_wy != pm_dy) && pm_can(cx + (int)pm_wx, cy + (int)pm_wy)) { pm_dx = pm_wx; pm_dy = pm_wy; }
            if (!pm_can(cx + (int)pm_dx, cy + (int)pm_dy)) { pm_dx = 0; pm_dy = 0; }
            char t = pm_map[cy][cx];
            if (t == '.' || t == 'o')
            {   pm_map[cy][cx] = ' '; pm_rem--;
                if (t == '.') { pm_score += 10; h_blip(1200, 0); } else { pm_score += 50; pm_power = 300; pm_combo = 0; h_blip(1500, 0); }
                if (pm_rem <= 0) { pm_lvl++; pm_score += 500; h_blip(1046, 0); if (pm_score > arc_hi[1]) arc_hi[1] = pm_score; pm_init_level(0); return 0; }
            }
        }
        if (pm_dx || pm_dy)
        {   float nx = pm_x + pm_dx * sp, ny = pm_y + pm_dy * sp;
            if (pm_free(nx, ny, 3.0f)) { pm_x = nx; pm_y = ny; }
            else { pm_x = ccx; pm_y = ccy; pm_dx = 0; pm_dy = 0; }
        }
        if (pm_power > 0) { pm_power--; if (pm_power == 0) pm_combo = 0; }
        float gsp = 0.75f + pm_lvl * 0.12f; if (gsp > 1.3f) gsp = 1.3f;
        for (int i = 0; i < 4; i++)
        {   pm_ghost_move(i, gsp);
            if (i > 0 && pm_gtx[i] == 10 && pm_gty[i] == 7 && pm_geaten[i] == 0 && pm_gdx[i] == 0 && pm_gdy[i] == 0) pm_gdx[i] = 1;
            float dx = pm_x - pm_gx[i], dy = pm_y - pm_gy[i];
            if (dx * dx + dy * dy < 30.0f)
            {   if (pm_power > 0) { pm_combo++; pm_score += 200 * pm_combo; pm_geaten[i] = 1; h_blip(1800, 0); if (pm_score > arc_hi[1]) arc_hi[1] = pm_score; }
                else if (pm_freeze == 0)
                {   pm_lives--; h_blip(180, 1); if (pm_lives <= 0) { pm_state = 2; if (pm_score > arc_hi[1]) arc_hi[1] = pm_score; return 0; }
                    pm_freeze = 60; pm_place_actors(); break; }
            }
        }
    }
    /* ---- draw ---- */
    rect(0, 0, SW, SH, RGB15(1, 1, 3));
    rect(0, 0, SW, 26, RGB15(4, 4, 12));
    txt(6, 4, "PILLMAN", RGB15(31, 26, 6), 1);
    { char b[32]; strcpy(b, "SCORE "); itoa_(pm_score, b + 6); txt(82, 4, b, RGB15(31, 31, 31), 1); strcpy(b, "LIVES "); itoa_(pm_lives, b + 6); txt(178, 4, b, RGB15(31, 20, 12), 1); strcpy(b, "LV "); itoa_(pm_lvl + 1, b + 3); txt(114, 16, b, RGB15(20, 24, 31), 1); }
    for (int y = 0; y < 13; y++) for (int x = 0; x < 21; x++)
    {   char t = pm_map[y][x]; int sx = PM_X0 + x * 8, sy = PM_Y0 + y * 8;
        if (t == '#') { rect(sx, sy, 8, 8, RGB15(4, 8, 26)); rect(sx + 1, sy + 1, 6, 2, RGB15(10, 18, 40)); }
        else if (t == '.') rect(sx + 3, sy + 3, 2, 2, RGB15(28, 26, 20));
        else if (t == 'o') { int r = ((pm_t >> 3) & 1) ? 4 : 3; rect(sx + 4 - r / 2, sy + 4 - r / 2, r, r, RGB15(31, 28, 10)); }
    }
    for (int i = 0; i < 4; i++)
    {   static const int GC[4][3] = { {31, 8, 8}, {31, 20, 24}, {8, 26, 31}, {31, 18, 6} };
        int x = (int)(PM_X0 + pm_gx[i]) - 3, y = (int)(PM_Y0 + pm_gy[i]) - 3;
        int ev = pm_geaten[i] || (pm_power > 0 && ((pm_t >> 3) & 1) && !(pm_gtx[i] == 10 && pm_gty[i] == 7 && pm_gx[i] == 84 && pm_gy[i] == 60));
        rect(x, y, 7, 6, ev ? RGB15(6, 8, 30) : RGB15(GC[i][0], GC[i][1], GC[i][2]));
        rect(x + 1, y + 5, 2, 2, ev ? RGB15(6, 8, 30) : RGB15(GC[i][0], GC[i][1], GC[i][2])); rect(x + 4, y + 5, 2, 2, ev ? RGB15(6, 8, 30) : RGB15(GC[i][0], GC[i][1], GC[i][2]));
        rect(x + 1, y + 2, 2, 2, RGB15(31, 31, 31)); rect(x + 4, y + 2, 2, 2, RGB15(31, 31, 31));
    }
    if (pm_freeze == 0 || ((pm_t >> 2) & 1))
    {   int x = (int)(PM_X0 + pm_x) - 4, y = (int)(PM_Y0 + pm_y) - 4; int open = 2 + ((pm_t >> 2) & 1) * 2;
        rect(x, y, 8, 8, RGB15(31, 26, 4)); rect(x + open, y, 8 - open, 2, RGB15(1, 1, 3)); rect(x + open, y + 6, 8 - open, 2, RGB15(1, 1, 3));
    }
    txt_c(SW / 2, 148, "D-PAD: MOVE   START: MENU", RGB15(18, 22, 26), 1);
    txt_c(SW / 2, 164, "EAT EVERY DOT - POWER PELLETS TURN THE GHOSTS", RGB15(14, 14, 20), 1);
    return 0;
}

/* ================= LAST DAYDREAM ================= */
static const char *LD_ROWS[12] = {
    "################",
    "#S....#.....#1.#",
    "#.##....##...#.#",
    "#..g.#.#....#..#",
    "#..###.##..#.#.#",
    "#........#1#..g#",
    "#.##.###.#.#.#.#",
    "#..#.....#...#.#",
    "#..#.###.###.#.#",
    "#g...#....1..#.#",
    "#.####.###.#.#.#",
    "#.....X....#...#"
};
#define LD_T 16
static char ld_map[12][17];
static int ld_shards, ld_hp, ld_mhp, ld_mp, ld_mmp, ld_xp, ld_score, ld_state, ld_sel;
static float ld_x, ld_y;
static int ld_battle, ld_ei, ld_ehp, ld_emhp, ld_msg_t; static char ld_msg[44];
static int ld_guard, ld_tile_was, ld_t;
static const char *LD_EN[3] = { "DREAM MOTE", "STATIC CAT", "LATE SHIFT" };
static const int LD_EHP[3] = { 14, 20, 26 }, LD_EATK[3] = { 4, 6, 8 }, LD_EXP[3] = { 6, 9, 12 };
static int ld_can(int cx, int cy) { return cx >= 0 && cy >= 0 && cx < 16 && cy < 12 && ld_map[cy][cx] != '#'; }
static int ld_free(float x, float y, float r)
{   int x0 = (int)((x - r) / LD_T), x1 = (int)((x + r) / LD_T), y0 = (int)((y - r) / LD_T), y1 = (int)((y + r) / LD_T);
    for (int cy = y0; cy <= y1; cy++) for (int cx = x0; cx <= x1; cx++) if (!ld_can(cx, cy)) return 0;
    return 1;
}
static void ld_say(const char *s) { strncpy(ld_msg, s, 43); ld_msg[43] = 0; ld_msg_t = 120; }
static void ld_init(void)
{
    for (int y = 0; y < 12; y++) for (int x = 0; x < 16; x++) ld_map[y][x] = LD_ROWS[y][x];
    ld_shards = 0; ld_hp = ld_mhp = 24; ld_mp = ld_mmp = 9; ld_xp = 0; ld_score = 0; ld_state = 0; ld_sel = 0;
    ld_x = 1 * LD_T + 8; ld_y = 1 * LD_T + 8; ld_battle = 0; ld_msg_t = 0; ld_guard = 0; ld_tile_was = -1; ld_t = 0; ld_msg[0] = 0;
}
static void ld_start_battle(void)
{
    ld_ei = rndi(3); ld_ehp = ld_emhp = LD_EHP[ld_ei] + (ld_score / 400) * 3; ld_battle = 1; ld_sel = 0; ld_guard = 0; ld_msg_t = 0;
    h_blip(300, 1);
}
static void ld_battle_act(void)
{
    char b[44], n[8]; int dmg = 0;
    if (ld_sel == 0) { dmg = 6 + rndi(7); strcpy(ld_msg, "FIGHT! "); itoa_(dmg, n); strcat(ld_msg, n); strcat(ld_msg, " DAMAGE"); }
    else if (ld_sel == 1)
    {   if (ld_mp >= 3) { ld_mp -= 3; dmg = 14 + rndi(9); strcpy(ld_msg, "DREAM BURST! "); itoa_(dmg, n); strcat(ld_msg, n); strcat(ld_msg, " DAMAGE"); h_blip(1600, 0); }
        else { ld_say("NOT ENOUGH MP"); return; }
    }
    else if (ld_sel == 2) { ld_guard = 1; if (ld_mp < ld_mmp) ld_mp++; ld_say("YOU GUARD. +1 MP"); }
    else
    {   if (rndi(2)) { ld_battle = 0; ld_say("YOU SLIP OUT OF THE DREAM"); return; }
        ld_say("CAN'T ESCAPE"); }
    if (dmg > 0)
    {   ld_ehp -= dmg; h_blip(900, 0);
        if (ld_ehp <= 0)
        {   ld_score += 100; ld_xp += LD_EXP[ld_ei]; strcpy(ld_msg, "THE ENEMY FADED");
            if (ld_xp >= 20) { ld_xp -= 20; ld_mhp += 4; ld_hp = ld_mhp; strcat(ld_msg, " - YOU GREW!"); }
            ld_msg_t = 120; ld_battle = 0; if (ld_score > arc_hi[2]) arc_hi[2] = ld_score; return; }
    }
    int ed = LD_EATK[ld_ei] + rndi(4); if (ld_guard) ed /= 2;
    ld_hp -= ed; strcat(ld_msg, "  YOU TAKE "); itoa_(ed, n); strcat(ld_msg, n);
    ld_msg_t = 120; ld_guard = 0;
    if (ld_hp <= 0) { ld_hp = ld_mhp; ld_battle = 0; ld_x = 1 * LD_T + 8; ld_y = 1 * LD_T + 8; strcpy(ld_msg, "YOU WAKE AT THE START"); ld_msg_t = 150; h_blip(180, 1); }
    (void)b;
}
static int ld_step(unsigned kd, unsigned kh)
{
    ld_t++;
    if (ld_state != 0)
    {   rect(0, 0, SW, SH, RGB15(2, 1, 5)); txt_c(SW / 2, 52, "YOU WOKE UP", RGB15(31, 28, 10), 2);
        txt_c(SW / 2, 80, "THE DAYDREAM LETS YOU GO", RGB15(24, 22, 30), 1);
        char b[32]; strcpy(b, "SCORE "); itoa_(ld_score, b + 6); txt_c(SW / 2, 100, b, RGB15(31, 31, 31), 1);
        strcpy(b, "HI "); itoa_(arc_hi[2], b + 3); txt_c(SW / 2, 114, b, RGB15(22, 26, 31), 1);
        txt_c(SW / 2, 140, "A: BACK TO CABINETS   START: MENU", RGB15(18, 22, 26), 1);
        if (kd & K_KICK) { h_blip(700, 0); return 1; }
        return 0;
    }
    if (ld_battle)
    {   /* --- battle --- */
        if (ld_msg_t > 0) { ld_msg_t--; if (kd & K_KICK) ld_msg_t = 0; }
        else
        {   if (kd & (K_LEFT | K_UP)) { ld_sel = (ld_sel + 3) % 4; h_blip(700, 0); }
            if (kd & (K_RIGHT | K_DOWN)) { ld_sel = (ld_sel + 1) % 4; h_blip(700, 0); }
            if (kd & K_KICK) ld_battle_act();
            if (!ld_battle && ld_state == 0 && ld_score > arc_hi[2]) arc_hi[2] = ld_score;
        }
        rect(0, 0, SW, SH, RGB15(4, 2, 10));
        for (int i = 0; i < 8; i++) rect(0, 24 + i * 8, SW, 8, RGB15(4 + i / 2, 2 + i / 3, 10 + i));
        /* enemy */
        {   int ex = 128, ey = 76;
            if (ld_ei == 0) { rect(ex - 18, ey - 14, 36, 28, RGB15(24, 14, 34)); rect(ex - 12, ey - 8, 8, 8, RGB15(6, 6, 14)); rect(ex + 4, ey - 8, 8, 8, RGB15(6, 6, 14)); rect(ex - 8, ey + 4, 16, 4, RGB15(6, 6, 14)); }
            else if (ld_ei == 1) { rect(ex - 20, ey - 10, 40, 22, RGB15(26, 20, 8)); fillpoly2((int[]){ ex - 16, ex - 22, ex - 12 }, (int[]){ ey - 10, ey - 24, ey - 10 }, 3, RGB15(26, 20, 8)); fillpoly2((int[]){ ex + 16, ex + 22, ex + 12 }, (int[]){ ey - 10, ey - 24, ey - 10 }, 3, RGB15(26, 20, 8)); rect(ex - 12, ey - 4, 6, 4, RGB15(8, 30, 8)); rect(ex + 6, ey - 4, 6, 4, RGB15(8, 30, 8)); }
            else { rect(ex - 14, ey - 16, 28, 34, RGB15(10, 14, 26)); rect(ex - 8, ey - 24, 16, 8, RGB15(16, 20, 34)); rect(ex - 8, ey - 10, 6, 4, RGB15(31, 28, 8)); rect(ex + 2, ey - 10, 6, 4, RGB15(31, 28, 8)); }
        }
        txt_c(SW / 2, 14, LD_EN[ld_ei], RGB15(31, 24, 16), 1);
        rect(88, 28, 80, 5, RGB15(4, 4, 8)); rect(89, 29, (ld_ehp < 0 ? 0 : ld_ehp) * 78 / (ld_emhp > 0 ? ld_emhp : 1), 3, RGB15(31, 8, 8));
        txt(12, 108, "AUSTIN", RGB15(30, 30, 30), 1);
        { char b[28]; strcpy(b, "HP "); itoa_(ld_hp, b + 3); strcat(b, "/"); itoa_(ld_mhp, b + strlen(b)); txt(12, 120, b, RGB15(14, 30, 14), 1); strcpy(b, "MP "); itoa_(ld_mp, b + 3); strcat(b, "/"); itoa_(ld_mmp, b + strlen(b)); txt(132, 120, b, RGB15(16, 20, 31), 1); }
        rect(12, 132, 110, 4, RGB15(4, 4, 8)); rect(13, 133, (ld_hp < 0 ? 0 : ld_hp) * 108 / (ld_mhp > 0 ? ld_mhp : 1), 2, RGB15(10, 28, 10));
        rect(132, 132, 110, 4, RGB15(4, 4, 8)); rect(133, 133, (ld_mp < 0 ? 0 : ld_mp) * 108 / (ld_mmp > 0 ? ld_mmp : 1), 2, RGB15(14, 16, 30));
        if (ld_msg_t > 0)
        {   rect(12, 144, 232, 40, RGB15(2, 2, 6)); rect(12, 144, 232, 1, RGB15(24, 20, 10)); txt_c(SW / 2, 158, ld_msg, RGB15(30, 30, 30), 1); txt_c(SW / 2, 172, "A: OK", RGB15(18, 18, 24), 1); }
        else
        {   static const char *OP[4] = { "FIGHT", "SKILL", "GUARD", "RUN" };
            for (int i = 0; i < 4; i++) { int x = 12 + i * 58; rect(x, 146, 54, 18, i == ld_sel ? RGB15(28, 10, 10) : RGB15(6, 6, 12)); txt(x + (i == ld_sel ? 10 : 12), 151, OP[i], i == ld_sel ? RGB15(31, 30, 22) : RGB15(22, 22, 28), 1); }
            rect(12, 170, 232, 18, RGB15(2, 2, 6)); txt(16, 175, ld_ei == 0 ? "A MOTE OF SOMEONE ELSE'S DREAM" : ld_ei == 1 ? "IT KNOCKS THE CLOCK OFF THE WALL" : "IT WANTS YOU TO STAY PAST 2 AM", RGB15(18, 20, 28), 1);
        }
        return 0;
    }
    /* --- explore --- */
    if (ld_msg_t > 0) ld_msg_t--;
    if ((kd & K_KICK) && ld_msg_t > 0) ld_msg_t = 0;
    float sp = 1.5f, nx = ld_x, ny = ld_y;
    if (kh & K_LEFT) nx -= sp; if (kh & K_RIGHT) nx += sp; if (kh & K_UP) ny -= sp; if (kh & K_DOWN) ny += sp;
    if (ld_free(nx, ld_y, 3)) ld_x = nx; if (ld_free(ld_x, ny, 3)) ld_y = ny;
    int tx = (int)(ld_x / LD_T), ty = (int)(ld_y / LD_T); int ti = ty * 16 + tx;
    if (ti != ld_tile_was)
    {   ld_tile_was = ti; char t = ld_map[ty][tx];
        if (t == '1') { ld_map[ty][tx] = '.'; ld_shards++; ld_score += 50; h_blip(1500, 0); ld_say(ld_shards == 3 ? "3 SHARDS - THE STAIRS OPEN" : "A DREAM SHARD"); }
        else if (t == 'g' && rndi(3) == 0) ld_start_battle();
        else if (t == 'X')
        {   if (ld_shards >= 3) { ld_state = 1; ld_score += 500; if (ld_score > arc_hi[2]) arc_hi[2] = ld_score; h_blip(1046, 0); }
            else ld_say("SEALED: FIND 3 DREAM SHARDS"); }
    }
    /* ---- draw ---- */
    rect(0, 0, SW, SH, RGB15(1, 1, 3));
    for (int y = 0; y < 12; y++) for (int x = 0; x < 16; x++)
    {   char t = ld_map[y][x]; int sx = x * LD_T, sy = y * LD_T;
        if (t == '#') { rect(sx, sy, LD_T, LD_T, RGB15(16, 8, 24)); rect(sx + 2, sy + 2, LD_T - 4, 2, RGB15(26, 14, 36)); }
        else if (t == 'g') { rect(sx, sy, LD_T, LD_T, RGB15(3, 12, 6)); rect(sx + 3, sy + 9, 2, 4, RGB15(8, 22, 10)); rect(sx + 9, sy + 7, 2, 6, RGB15(8, 22, 10)); }
        else if (t == '.') { rect(sx + 7, sy + 7, 2, 2, RGB15(8, 8, 16)); }
        else if (t == 'S') rect(sx + 4, sy + 4, 8, 8, RGB15(4, 6, 12));
        if (t == '1') { int b = (ld_t >> 3) & 1; rect(sx + 5, sy + 2 + b, 6, 12, RGB15(12, 30, 34)); rect(sx + 2 + b, sy + 5, 12, 6, RGB15(12, 30, 34)); rect(sx + 6, sy + 6, 4, 4, RGB15(28, 31, 31)); }
        if (t == 'X') { rect(sx + 2, sy + 2, 12, 12, ld_shards >= 3 ? RGB15(31, 26, 8) : RGB15(10, 10, 14)); rect(sx + 4, sy + 4, 8, 8, RGB15(2, 2, 4)); }
    }
    {   int px = (int)ld_x, py = (int)ld_y;
        rect(px - 5, py - 4, 10, 8, RGB15(8, 20, 10)); rect(px - 4, py - 9, 8, 6, RGB15(26, 22, 16)); rect(px - 4, py - 9, 8, 2, RGB15(4, 14, 8));
        rect(px - 4 + ((ld_t >> 3) & 1 ? 2 : 0), py - 6, 2, 2, RGB15(2, 2, 2));
    }
    rect(0, 0, SW, 22, RGB15(2, 2, 8));
    {   char b[40]; strcpy(b, "LAST DAYDREAM  SHARDS "); itoa_(ld_shards, b + strlen(b)); strcat(b, "/3"); txt(4, 3, b, RGB15(30, 28, 20), 1);
        strcpy(b, "HP "); itoa_(ld_hp, b + 3); strcat(b, "/"); itoa_(ld_mhp, b + strlen(b)); txt(4, 12, b, RGB15(12, 30, 14), 1);
        strcpy(b, "MP "); itoa_(ld_mp, b + 3); txt(92, 12, b, RGB15(16, 20, 31), 1);
        strcpy(b, "SCORE "); itoa_(ld_score, b + 6); txt(164, 12, b, RGB15(31, 31, 31), 1);
    }
    if (ld_msg_t > 0) { int n = (int)strlen(ld_msg); rect(6, 158, n * 8 + 12, 14, RGB15(2, 2, 6)); txt(12, 161, ld_msg, RGB15(31, 30, 18), 1); }
    txt_c(SW / 2, 180, "D-PAD: WALK   TOUCH GREEN GRASS FOR BATTLES", RGB15(18, 22, 26), 1);
    return 0;
}

/* ================= per-frame dispatcher ================= */
static void arcade_step(unsigned kd, unsigned kh)
{
    if (arc_state == 0) return;
    arc_t++;
    if (arc_state == 1)
    {   if (kd & (K_UP | K_LEFT)) { arc_sel = (arc_sel + 3) % 4; h_blip(700, 0); }
        if (kd & (K_DOWN | K_RIGHT)) { arc_sel = (arc_sel + 1) % 4; h_blip(700, 0); }
        if (kd & (K_KICK | K_START))
        {   if (arc_sel == 0) { vb_init(); arc_state = 2; }
            else if (arc_sel == 1) { pm_init_level(1); arc_state = 3; }
            else if (arc_sel == 2) { ld_init(); arc_state = 4; }
            else { arc_state = 0; save_game(); return; }
            h_blip(1046, 0);
        }
        else if (kd & K_RELOAD) { arc_state = 0; save_game(); return; }
        if (arc_state == 1) arc_draw_menu();
        return;
    }
    if (kd & K_START) { arc_state = 1; arc_sel = 0; h_blip(500, 0); save_game(); return; }
    if (arc_state == 2) { if (vb_step(kd, kh)) { arc_state = 1; arc_sel = 0; save_game(); } }
    else if (arc_state == 3) { if (pm_step(kd, kh)) { arc_state = 1; arc_sel = 0; save_game(); } }
    else if (arc_state == 4) { if (ld_step(kd, kh)) { arc_state = 1; arc_sel = 0; save_game(); } }
}
