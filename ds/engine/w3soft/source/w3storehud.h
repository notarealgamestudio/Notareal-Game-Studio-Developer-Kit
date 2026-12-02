// STORE MODE HUD + overlays (included by w3core.c after the HUD helpers).
static void ov_box(int x, int y, int w, int h) { rect(x, y, w, h, RGB15(3, 2, 6)); for (int i = x; i < x + w; i++) { px2(i, y, RGB15(24, 20, 6)); px2(i, y + h - 1, RGB15(24, 20, 6)); } for (int j = y; j < y + h; j++) { px2(x, j, RGB15(24, 20, 6)); px2(x + w - 1, j, RGB15(24, 20, 6)); } }
// ---------------------------------------------------------------- MISSION 1 screens
static void m1_title_hud(void)
{
    rect(0, 0, 320, 240, RGB15(2, 2, 4));
    for (int i = 0; i < 8; i++) rect(i * 40 + 2, 54, 36, 12, i & 1 ? RGB15(26, 20, 6) : RGB15(20, 15, 5));
    rect(0, 66, 320, 3, RGB15(4, 3, 3));
    for (int i = 0; i < 12; i++) rect(30 + i * 22, 150, 16, 26, RGB15(10, 12, 16));
    text((320 - 160) / 2, 88, "CONVENIENCE STORE 64", RGB15(31, 26, 8));
    text((320 - 128) / 2, 106, "A NOTAREAL GAME", RGB15(18, 18, 22));
    text((320 - 208) / 2, 124, "MISSION 1: THE NIGHT SHIFT", RGB15(24, 22, 18));
    text((320 - 88) / 2, 186, "PRESS START", RGB15(28, 26, 14));
    text((320 - 296) / 2, 228, "UP/DOWN WALK - LEFT/RIGHT TURN - A DO", RGB15(12, 12, 14));
}
static void m1_cut_hud(void)
{
    const char *(*P)[3] = m1_step == M1_CUT1 ? M1_SCENE1 : M1_SCENE2;
    int page = m1_page < 0 ? 0 : m1_page > 2 ? 2 : m1_page;
    rect(0, 0, 320, 28, RGB15(1, 1, 2)); rect(0, 190, 320, 50, RGB15(1, 1, 2));
    rect(14, 66, 292, 108, RGB15(2, 2, 4));
    for (int i = 0; i < 3; i++)
    {   const char *t = P[page][i]; int w = (int)strlen(t);
        text(w * 8 > 300 ? 6 : (320 - w * 8) / 2, 82 + i * 22, t, RGB15(26, 24, 20)); }
    for (int i = 0; i < 3; i++) rect(146 + i * 10, 160, 6, 4, i == page ? RGB15(26, 22, 8) : RGB15(10, 10, 12));
    text(6, 198, m1_step == M1_CUT1 ? "THE ACCIDENT" : "DR. VANE", RGB15(18, 18, 20));
    text(248, 198, "A: NEXT", RGB15(24, 22, 12));
}
static void m1_brief_hud(void)
{
    int page = m1_page < 0 ? 0 : m1_page > 2 ? 2 : m1_page;
    rect(0, 0, 320, 240, RGB15(2, 2, 4));
    for (int i = 0; i < 3; i++)
    {   const char *t = M1_BRIEF_TXT[page][i]; int w = (int)strlen(t);
        text(w * 8 > 300 ? 6 : (320 - w * 8) / 2, 62 + i * 24, t, RGB15(26, 24, 20)); }
    text((320 - 88) / 2, 198, "A: CONTINUE", RGB15(24, 22, 12));
    text(6, 228, "MISSION 1 - THE NIGHT SHIFT", RGB15(14, 14, 16));
}
static void store_hud(void)
{
    if (s_m1 && m1_step == M1_TITLE) { m1_title_hud(); return; }
    if (s_m1 && m1_step == M1_BRIEF) { m1_brief_hud(); return; }
    if (s_m1 && (m1_step == M1_CUT1 || m1_step == M1_CUT2)) { m1_cut_hud(); return; }
    u16 gold = RGB15(26, 22, 8), wh = RGB15(28, 28, 28), gr = RGB15(14, 14, 16), gn = RGB15(8, 26, 10); char b[48], t[20];
    rect(0, 192, 320, 48, RGB15(2, 2, 5)); text(4, 195, H->title, gold); clock_s(t, s_min); text(200, 195, t, wh);
    strcpy(b, "SALES "); money(t, s_sales); strcat(b, t); strcat(b, "/"); money(t, s_goal); strcat(b, t); text(4, 206, b, s_sales >= s_goal ? gn : wh);
    text(180, 206, "REP", gr); bar(206, 208, 58, s_rep, 100, s_rep > 35 ? RGB15(8, 22, 10) : RGB15(24, 5, 5));
    strcpy(b, "TILL "); money(t, s_cash); strcat(b, t); text(4, 218, b, wh); strcpy(b, "WALLET "); money(t, s_wallet); strcat(b, t); text(104, 218, b, gr);
    { char w[12]; static const char *SN[4] = { "FIST", "BAT", "SPRAY", "TASER" }; strcpy(w, SN[wcur]); if (wcur >= 2) { char n[6]; itoa_(n, ammo[wcur]); strcat(w, " "); strcat(w, n); } text(212, 218, w, gold); }
    if (carry_q) { strcpy(b, "CARRY "); strcat(b, PR[carry_p].n); text(4, 230, b, PR[carry_p].col | BIT(15)); } else if (prompt) text(4, 230, prompt, gold);
    int mx = 270, my = 194, ms = 44; float half = 45, k = ms / (half * 2); rect(mx, my, ms, ms, RGB15(3, 3, 6));
    for (int i = 0; i < nb; i++) { const Cb *c = &cb[i]; if (B[i].kind == 3) continue; int x0 = mx + (int)((c->x0 + half) * k), z0 = my + (int)((c->z0 + half) * k + 6), w = (int)((c->x1 - c->x0) * k) + 1, d = (int)((c->z1 - c->z0) * k) + 1; if (z0 + d > my + ms) continue; rect(x0, z0, w, d, c->y1 > 6 ? RGB15(8, 8, 10) : RGB15(11, 10, 9)); }
    for (int i = 0; i < 8; i++) if (cu[i].alive) rect(mx + (int)((cu[i].x + half) * k), my + 6 + (int)((cu[i].z + half) * k), 2, 2, cu[i].role ? RGB15(28, 4, 4) : RGB15(8, 24, 8));
    rect(mx + (int)((px + half) * k) - 1, my + 6 + (int)((pz + half) * k) - 1, 3, 3, wh);
    if (drv >= 0) { char sb[24], nb[8]; itoa_(nb, (int)(fabsf(cr[drv].v) * 3.6f)); strcpy(sb, "SPEED "); strcat(sb, nb); text(104, 206 + 0, "", gold); rect(100, 160, 120, 12, RGB15(3, 2, 6)); text(104, 162, sb, gold); text(168, 162, "KMH", gr); }
    if (s_msgt) { int n = (int)strlen(s_msg); rect(160 - n * 4 - 4, 176, n * 8 + 8, 11, RGB15(3, 2, 6)); text(160 - n * 4, 178, s_msg, gold); }
    if (regm)
    {   ov_box(28, 36, 264, 122); text(124, 42, "REGISTER", gold); strcpy(b, "TOTAL  "); money(t, reg_total); strcat(b, t); text(44, 62, b, wh); strcpy(b, "PAID   "); money(t, reg_paid); strcat(b, t); text(44, 76, b, wh);
        strcpy(b, "CHANGE "); money(t, reg_give); strcat(b, t); text(44, 94, b, gold); text(40, 114, "UP/DOWN $1  L/R 5C (R=25C)", gr); text(40, 126, "A: GIVE CHANGE   B: BACK", gr); text(40, 138, "SHORT CHANGE COSTS REP", gr); }
    if (shopm)
    {   ov_box(50, 30, 220, 130); text(104, 36, "MACK'S TRUNK", gold); static const char *NM[5] = { "", "ALUMINUM BAT", "PEPPER SPRAY", "TASER", "REFILL CHARGES" }; static const int PRC[5] = { 0, 2500, 4000, 6000, 1000 };
        for (int i = 1; i <= 4; i++) { strcpy(b, i == mk_sel ? "> " : "  "); strcat(b, NM[i]); text(58, 56 + (i - 1) * 16, b, i == mk_sel ? gold : wh); money(t, PRC[i]); text(210, 56 + (i - 1) * 16, i < 4 && owned[i] ? "OWNED" : t, gr); }
        strcpy(b, "WALLET "); money(t, s_wallet); strcat(b, t); text(58, 128, b, wh); text(58, 142, "UP/DOWN  A BUY  B LEAVE", gr); }
    if (s_m1 && m1_step >= M1_CLOCKIN && m1_step < M1_DONE)
    {   char ob[64]; strcpy(ob, M1_OBJ[m1_step]);
        if (m1_step == M1_THIEVES) { char n[8]; itoa_(n, m1_caught3); strcat(ob, " ("); strcat(ob, n); strcat(ob, "/3)"); }
        rect(0, 0, 268, 11, RGB15(3, 2, 6)); text(3, 1, ob, gold); }
    else if (s_m1 && m1_step == M1_DONE && m1_done_t > 0) { rect(0, 0, 268, 11, RGB15(3, 2, 6)); text(3, 1, "THE NIGHT SHIFT - MISSION COMPLETE", gold); }
    if (s_state == 1)
    {   ov_box(50, 24, 220, 150); text(104, 30, "SHIFT OVER", gold); strcpy(b, "SALES  "); money(t, s_sales); strcat(b, t); text(60, 50, b, wh); strcpy(b, "GOAL   "); money(t, s_goal); strcat(b, t); text(60, 62, b, s_sales >= s_goal ? gn : RGB15(28, 8, 8));
        strcpy(b, "LOSSES "); money(t, s_loss); strcat(b, t); text(60, 74, b, gr); cat_int(b, "CUSTOMERS ", s_done, "  CAUGHT ", s_caught); text(60, 86, b, wh); cat_int(b, "STOCKED ", s_stocked, "  MOPPED ", s_mopped); text(60, 98, b, wh);
        strcpy(b, "PAY    "); money(t, s_pay); strcat(b, t); text(60, 114, b, gold); text(60, 128, s_sales >= s_goal ? "GOAL MET - BONUS PAID" : "GOAL MISSED - NO BONUS", gr); text(60, 150, "A: NEXT SHIFT", gold); }
}
