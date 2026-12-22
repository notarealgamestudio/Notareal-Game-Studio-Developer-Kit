// MEMPHIS SIGIL: THE HOLLOW - the Crypt Studio, behind the red door on The Hollow.
// Top screen: the studio at night on the DS 3D hardware (one dark room, the control-room window, the red
// RECORDING lamp and the CRYPT STUDIO sign on the wall). Bottom screen: the Memphis Sigil drum machine -
// 8 rows x 16 steps, five patterns, four kits, 12 sounds synthesised at boot, the Korg M01 groove bank
// and the 808 bass piano roll. The synth, project format and groove bank are the same files as the
// Memphis Sigil music ROM (copied from ds/engine/sigil/source).
// Sound goes through the town's ARM7 mailbox (snd.c): channels 0-7 carry the eight rows.
#include "icw.h"
#include <string.h>
#include <stdio.h>
#include "synth.h"
#include "msig.h"
#include "groove_bank.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "fa_crypt_bin.h"

#define C_BLK   RGB15(1, 1, 2)
#define C_CHAR  RGB15(5, 5, 7)
#define C_CHAR2 RGB15(8, 8, 10)
#define C_PURP  RGB15(6, 3, 10)
#define C_PURPH RGB15(11, 6, 17)
#define C_GOLD  RGB15(21, 17, 6)
#define C_GOLDH RGB15(29, 25, 11)
#define C_SILV  RGB15(20, 20, 23)
#define C_WHITE RGB15(30, 30, 30)

static Proj P;
static int8_t wav[80000] __attribute__((aligned(32)));
static int wavoff[SY_N];
static int playing, step, acc, flash[8], editpat;
static int view808, selrow, grv;
static int msg_t;
static char msg[40];
static u16 *fb;
static int tSign, inited;
static unsigned rngs = 0x1234567;

static const uint8_t ROWPAN[8] = { 64, 64, 80, 40, 90, 100, 30, 64 };
// the four drum kits (same order and numbers as kit/nrsigil.js KIT_LIST); row 7 is always the 808 bass
static const uint8_t KIT_SND[4][8] = {
    { S_KICK808,   S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_RIM,  S_BASS808 },
    { S_KICKPUNCH, S_SNARE2, S_CLAP, S_CHAT, S_OHAT, S_RIM,     S_PERC, S_BASS808 },
    { S_KICK808,   S_SNARE,  S_CLAP, S_METALHAT, S_OHAT, S_PERC, S_COWBELL, S_BASS808 },
    { S_KICKPUNCH, S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_PERC, S_BASS808 }
};
static const char *const KIT_NAME[MS_KITS] = { "GRAVEYARD", "CASSETTE", "HOLLOW", "CLUB" };

static int rnd(void) { rngs ^= rngs << 13; rngs ^= rngs >> 17; rngs ^= rngs << 5; return rngs & 0x7fffffff; }
static void say(const char *s) { strncpy(msg, s, 39); msg[39] = 0; msg_t = 150; }
static void kit_apply(int k) { if (k < 0 || k >= MS_KITS) k = 0; P.kit = (uint8_t)k; for (int r = 0; r < 8; r++) P.snd[r] = KIT_SND[k][r]; }
static void set_bpm(int b) { if (b < 40) b = 40; if (b > 240) b = 240; P.bpm = (uint16_t)b; }

// The first pattern is the 808 / snare / clap backbeat of the music ROM; patterns C-E start as M01 grooves.
static void default_project(void)
{
    memset(&P, 0, sizeof P);
    strcpy(P.name, "CRYPT SESSION");
    P.bpm = 92; P.swing = 3; P.master = 110; P.npat = MS_PATS; P.bassnote = 33; P.tape = 0; P.bassv = 0xFF;
    kit_apply(0);
    for (int r = 0; r < 8; r++) { P.vol[r] = 100; P.pitch[r] = 0; }
    P.vol[0] = 118; P.vol[3] = 80; P.vol[5] = 70; P.vol[7] = 115;
    static const uint8_t kA[16] = { 1,0,0,0, 0,0,1,0, 0,0,1,0, 0,0,0,0 }, kB[16] = { 1,0,0,1, 0,0,0,0, 1,0,1,0, 0,0,0,1 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) {
        const uint8_t *k = p ? kB : kA; if (k[s]) P.pat[p][0][s] = s == 0 ? 127 : 100;
        if (s == 4 || s == 12) { P.pat[p][1][s] = 118; P.pat[p][2][s] = 80; }
        if (!(s & 1)) P.pat[p][3][s] = (s & 3) ? 64 : 90; else if (p) P.pat[p][3][s] = 40;
        if (s == 14) P.pat[p][4][s] = 90;
        if (p && s == 7) P.pat[p][5][s] = 90;
        if (s == 10 && p) P.pat[p][6][s] = 90;
    }
    static const uint8_t bs[16] = { 1,0,0,0, 0,0,0,1, 0,0,1,0, 0,0,0,0 }; static const int8_t bn[16] = { 0,0,0,0, 0,0,0,7, 0,0,3,0, 0,0,0,0 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) if (bs[s]) { P.pat[p][7][s] = 105; P.note[p][s] = (uint8_t)(bn[s] + (p && s == 10 ? 2 : 0)); }
    for (int p = 2; p < MS_PATS; p++) for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++) P.pat[p][r][s] = GRV[(p * 7 + 1) % GRV_N][r][s];
    for (int s = 0; s < 16; s++) P.pat[2][7][s] = 0;
    for (int p = 3; p < MS_PATS; p++) for (int s = 0; s < 16; s++) P.pat[p][7][s] = 0;
}
static void load_groove(void)
{
    for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++) P.pat[editpat][r][s] = GRV[grv][r][s];
    for (int s = 0; s < 16; s++) P.note[editpat][s] = 0;
    say("M01 GROOVE");
}
static void rand_pattern(int p)
{
    memset(P.pat[p], 0, sizeof P.pat[p]); memset(P.note[p], 0, 32);
    for (int s = 0; s < 16; s++) {
        if (s == 0 || (!(s & 3) && rnd() % 3 == 0) || (s & 1 && rnd() % 7 == 0) || (s == 10 && rnd() & 1)) P.pat[p][0][s] = s ? 100 : 127;
        if (s == 4 || s == 12) { P.pat[p][1][s] = 118; if (rnd() & 1) P.pat[p][2][s] = 85; } else if (rnd() % 11 == 0) P.pat[p][1][s] = 50;
        if (!(s & 1)) P.pat[p][3][s] = (uint8_t)(55 + (rnd() % 4) * 14); else if (rnd() % 4 == 0) P.pat[p][3][s] = 40;
        if (s == 14 && rnd() % 3 == 0) P.pat[p][4][s] = 90;
        if (rnd() % 14 == 0) P.pat[p][5][s] = 80;
        if (rnd() % 16 == 0) P.pat[p][6][s] = 80;
        if (rnd() % 5 == 0) { static const uint8_t bn[7] = { 0, 0, 3, 5, 7, 10, 12 }; P.pat[p][7][s] = 100; P.note[p][s] = bn[rnd() % 7]; }
    }
}

// ---------------------------------------------------------------- sequencer (one frame at a time, like the town music)
// 900 / bpm frames for a 16th at 60 Hz = the same tempo as the music ROM's timer (bpm * 8/5 ticks a second, 24 a 16th).
static void fire(int row, int vel, int semis)
{
    int s = P.snd[row]; if (s >= SY_N) s = 0;
    int hz = sy_rate(P.pitch[row] + semis);
    int v = vel * P.vol[row] / 127; if (v > 127) v = 127;
    if (row == 3) snd_stop(4);                                   // closed hat chokes the open hat
    snd_sample_ch(row, wav + wavoff[s], SY_LEN[s] & ~3, 0, hz, v, ROWPAN[row], 0);
    flash[row] = 10;
}
static void trig_step(int pp, int st)
{
    for (int r = 0; r < 8; r++) {
        int v = P.pat[pp][r][st];
        if (v) fire(r, v, r == 7 ? P.note[pp][st] + (P.bassnote - SY_ROOT_MIDI) : 0);
    }
}
static void transport(int on)
{
    if (on) { step = 15; acc = 0; playing = 1; }
    else { playing = 0; for (int c = 0; c < 8; c++) snd_stop(c); }
}
static int seq_tick_frame(void)
{
    if (!playing) return 0;
    acc += P.bpm;
    int sw = P.swing * 900 / 24;                                  // swing is in 96 PPQ ticks, 24 to a 16th
    int need = 900 + ((step & 1) ? -sw : sw);
    if (acc < need) return 0;
    acc -= need;
    step = (step + 1) & 15;
    trig_step(editpat, step);
    return 1;
}

// ---------------------------------------------------------------- bottom screen
static int hit(int x, int y, int w, int h, int ax, int ay) { return ax >= x && ax < x + w && ay >= y && ay < y + h; }
static void btn(int x, int y, int w, int h, const char *lab, int on)
{
    fill_rect(fb, x, y, x + w, y + h, on ? C_PURPH : C_CHAR);
    fill_rect(fb, x, y, x + w, y + 1, on ? C_GOLD : C_PURP);
    fill_rect(fb, x, y + h - 1, x + w, y + h, on ? C_GOLD : C_PURP);
    fill_rect(fb, x, y, x + 1, y + h, on ? C_GOLD : C_PURP);
    fill_rect(fb, x + w - 1, y, x + w, y + h, on ? C_GOLD : C_PURP);
    draw_text_fit(fb, font_ui_bin, x + w / 2, y + (h - font_ui_bin[0]) / 2, lab, on ? C_GOLDH : C_SILV, w - 6);
}
static void note_name(int midi, char *o)
{
    static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    sprintf(o, "%s%d", N[midi % 12], midi / 12 - 1);
}
static void draw_bottom(void)
{
    char b[48];
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
    btn(2, 0, 34, 15, "SEQ", !view808);
    btn(38, 0, 44, 15, "808 BASS", view808);
    if (view808) {
        btn(86, 0, 34, 15, "OCT-", 0); btn(122, 0, 34, 15, "OCT+", 0);
        note_name(P.bassnote, b); char c[64]; sprintf(c, "ROOT %s", b); draw_text(fb, font_ui_bin, 162, 4, c, C_GOLD);
    } else {
        sprintf(b, "KIT %s", KIT_NAME[P.kit]);
        btn(86, 0, 102, 15, b, 0);
    }
    btn(216, 0, 38, 15, "OUT", 0);

    btn(2, 17, 50, 16, playing ? "STOP" : "PLAY", playing);
    btn(54, 17, 18, 16, "-", 0);
    sprintf(b, "%d BPM", P.bpm); draw_text_c(fb, font_ui_bin, 94, 21, b, C_GOLDH);
    btn(118, 17, 18, 16, "+", 0);
    for (int i = 0; i < MS_PATS; i++) { char l[2] = { (char)('A' + i), 0 }; btn(140 + i * 23, 17, 21, 16, l, editpat == i); }

    int cur = playing ? step : -1;
    if (!view808) {
        for (int r = 0; r < 8; r++) {
            int y = 36 + r * 14;
            fill_rect(fb, 0, y, 30, y + 13, r == selrow ? C_PURPH : C_CHAR);
            draw_text(fb, font_ui_bin, 2, y + 3, SY_SHORT[P.snd[r]], r == selrow ? C_GOLDH : C_SILV);
            for (int s = 0; s < 16; s++) {
                int x = 31 + s * 14, v = P.pat[editpat][r][s];
                fill_rect(fb, x, y, x + 13, y + 13, v ? (v > 110 ? C_GOLDH : v > 75 ? C_GOLD : C_PURPH) : ((s >> 2) & 1 ? C_CHAR : C_CHAR2));
                if (v) fill_rect(fb, x + 1, y + 12 - v * 10 / 127, x + 12, y + 13, C_BLK);
                if (s == cur) {
                    fill_rect(fb, x, y, x + 13, y + 1, C_WHITE); fill_rect(fb, x, y + 12, x + 13, y + 13, C_WHITE);
                    fill_rect(fb, x, y, x + 1, y + 13, C_WHITE); fill_rect(fb, x + 12, y, x + 13, y + 13, C_WHITE);
                }
            }
        }
    } else {
        for (int k = 12; k >= 0; k--) {
            int y = 36 + (12 - k) * 8, midi = P.bassnote + k;
            int blk = midi % 12 == 1 || midi % 12 == 3 || midi % 12 == 6 || midi % 12 == 8 || midi % 12 == 10;
            fill_rect(fb, 0, y, 30, y + 7, blk ? C_CHAR2 : C_SILV);
            note_name(midi, b); draw_text(fb, font_ui_bin, 2, y, b, C_BLK);
            for (int s = 0; s < 16; s++) {
                int x = 31 + s * 14, on = P.pat[editpat][7][s] && P.note[editpat][s] == k;
                fill_rect(fb, x, y, x + 13, y + 7, on ? C_GOLDH : blk ? C_CHAR : C_CHAR2);
                if (s == cur) fill_rect(fb, x, y, x + 13, y + 1, C_WHITE);
            }
        }
    }
    btn(2, 152, 46, 16, "GRV-", 0); btn(50, 152, 46, 16, "GRV+", 0);
    sprintf(b, "M01 %02d", grv + 1); draw_text(fb, font_ui_bin, 100, 156, b, C_GOLD);
    btn(142, 152, 52, 16, "CLEAR", 0); btn(196, 152, 56, 16, "RANDOM", 0);
    btn(2, 171, 44, 16, "SWG-", 0); btn(48, 171, 44, 16, "SWG+", 0);
    sprintf(b, "SWG %d", P.swing); draw_text(fb, font_ui_bin, 96, 175, b, C_SILV);
    draw_text_fit(fb, font_ui_bin, 195, 175, msg_t > 0 ? msg : "TAP A CELL TO SET IT", C_GOLDH, 112);
}
// returns 1 when the screen needs a redraw, 2 when OUT was tapped
static int handle_tap(int x, int y)
{
    if (y < 16) {
        if (hit(2, 0, 34, 15, x, y)) { view808 = 0; return 1; }
        if (hit(38, 0, 44, 15, x, y)) { view808 = 1; return 1; }
        if (view808) {
            if (hit(86, 0, 34, 15, x, y)) { if (P.bassnote > 21) P.bassnote -= 12; return 1; }
            if (hit(122, 0, 34, 15, x, y)) { if (P.bassnote < 57) P.bassnote += 12; return 1; }
        } else if (hit(86, 0, 102, 15, x, y)) {
            kit_apply((P.kit + 1) % MS_KITS); say(KIT_NAME[P.kit]); return 1;
        }
        if (hit(216, 0, 38, 15, x, y)) return 2;
        return 0;
    }
    if (y >= 17 && y < 33) {
        if (hit(2, 17, 50, 16, x, y)) { transport(!playing); return 1; }
        if (hit(54, 17, 18, 16, x, y)) { set_bpm(P.bpm - 2); return 1; }
        if (hit(118, 17, 18, 16, x, y)) { set_bpm(P.bpm + 2); return 1; }
        for (int i = 0; i < MS_PATS; i++) if (hit(140 + i * 23, 17, 21, 16, x, y)) { editpat = i; say("PATTERN"); return 1; }
        return 0;
    }
    if (!view808) {
        if (y >= 36 && y < 148) {
            int r = (y - 36) / 14, s = (x - 31) / 14;
            if (x < 30) { selrow = r; fire(r, 110, r == 7 ? P.bassnote - SY_ROOT_MIDI : 0); return 1; }
            if (x >= 31 && x < 255) {
                int v = P.pat[editpat][r][s];
                if (v) P.pat[editpat][r][s] = 0;
                else { P.pat[editpat][r][s] = r == 0 ? 127 : 105; fire(r, 105, r == 7 ? P.note[editpat][s] + (P.bassnote - SY_ROOT_MIDI) : 0); }
                selrow = r; return 1;
            }
        }
    } else if (y >= 36 && y < 140 && x >= 31 && x < 255) {
        int k = 12 - (y - 36) / 8, s = (x - 31) / 14;
        if (P.pat[editpat][7][s] && P.note[editpat][s] == k) P.pat[editpat][7][s] = 0;
        else { P.pat[editpat][7][s] = 105; P.note[editpat][s] = (uint8_t)k; fire(7, 105, k + (P.bassnote - SY_ROOT_MIDI)); }
        return 1;
    }
    if (y >= 152 && y < 168) {
        if (hit(2, 152, 46, 16, x, y)) { grv = (grv + GRV_N - 1) % GRV_N; load_groove(); return 1; }
        if (hit(50, 152, 46, 16, x, y)) { grv = (grv + 1) % GRV_N; load_groove(); return 1; }
        if (hit(142, 152, 52, 16, x, y)) { memset(P.pat[editpat], 0, sizeof P.pat[editpat]); memset(P.note[editpat], 0, 32); say("PATTERN CLEARED"); return 1; }
        if (hit(196, 152, 56, 16, x, y)) { rand_pattern(editpat); say("NEW PATTERN"); return 1; }
        return 0;
    }
    if (y >= 171 && y < 187) {
        if (hit(2, 171, 44, 16, x, y)) { if (P.swing > 0) P.swing--; return 1; }
        if (hit(48, 171, 44, 16, x, y)) { if (P.swing < 10) P.swing++; return 1; }
    }
    return 0;
}

// ---------------------------------------------------------------- top screen: the studio room
static int load_pal16(const void *bin, int w, int h)
{
    int id;
    glGenTextures(1, &id);
    glBindTexture(0, id);
    glTexImage2D(0, 0, GL_RGB16, w, h, 0, TEXGEN_TEXCOORD, (const u8 *)bin + 32);
    glColorTableEXT(0, 0, 16, 0, 0, (const u16 *)bin);
    return id;
}
static void room_draw(void)
{
    static const uint8_t LED[8][3] = { { 230, 60, 60 }, { 255, 190, 70 }, { 70, 190, 255 }, { 190, 90, 255 }, { 90, 220, 120 }, { 255, 130, 50 }, { 255, 80, 150 }, { 235, 195, 70 } };
    float t = frame * 0.008f;
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt((-0.6f + sinf(t) * 0.26f) * SC, 1.68f * SC, (3.6f + cosf(t * 0.6f) * 0.15f) * SC,
              1.3f * SC, 1.25f * SC, -2.8f * SC, 0, 1, 0);
    poly(31, 0);
    /* the shell: floor, ceiling, back wall and two side walls */
    box(-4.0f, -0.06f, -4.5f, 4.0f, 0.0f, 4.5f, 36, 27, 40);
    box(-4.0f, 3.0f, -4.6f, 4.0f, 3.12f, 4.5f, 17, 13, 25);
    box(-4.0f, 0.0f, -4.62f, 4.0f, 3.0f, -4.5f, 48, 39, 58);
    box(-4.14f, 0.0f, -4.6f, -4.0f, 3.0f, 4.5f, 40, 32, 50);
    box(4.0f, 0.0f, -4.6f, 4.14f, 3.0f, 4.5f, 40, 32, 50);
    /* control-room window: dark glass in a heavy frame */
    box(-2.2f, 1.15f, -4.56f, 2.2f, 2.5f, -4.50f, 5, 5, 10);
    box(-2.34f, 1.02f, -4.58f, 2.34f, 1.15f, -4.48f, 56, 48, 64);
    box(-2.34f, 2.50f, -4.58f, 2.34f, 2.63f, -4.48f, 56, 48, 64);
    box(-2.34f, 1.15f, -4.58f, -2.2f, 2.50f, -4.48f, 56, 48, 64);
    box(2.2f, 1.15f, -4.58f, 2.34f, 2.50f, -4.48f, 56, 48, 64);
    box(-0.04f, 1.15f, -4.57f, 0.04f, 2.50f, -4.49f, 46, 40, 54);
    /* the red RECORDING lamp over the glass, breathing, and brighter on a kick */
    {
        int p = (int)(sinf(frame * 0.11f) * 26.0f) + 20 + flash[0] * 5;
        if (p > 120) p = 120;
        box(-0.32f, 2.68f, -4.60f, 0.32f, 2.92f, -4.54f, 16, 12, 20);
        box(-0.22f, 2.72f, -4.55f, 0.22f, 2.88f, -4.50f, 255, 16 + p, 20);
    }
    /* the CRYPT STUDIO sign on the right wall, in view from the desk */
    if (tSign) {
        BIND(tSign); BEGIN(GL_QUADS); C(255, 255, 255);
        T(0, 64); V(3.98f, 1.05f, -4.0f); T(128, 64); V(3.98f, 1.05f, -1.2f); T(128, 0); V(3.98f, 2.45f, -1.2f); T(0, 0); V(3.98f, 2.45f, -4.0f);
        END(); BIND(0);
    }
    /* mixing desk with eight channel strips, their LEDs answer the eight rows */
    box(-2.05f, 0.0f, -3.4f, 2.05f, 0.80f, -2.5f, 54, 45, 66);
    box(-2.10f, 0.80f, -3.45f, 2.10f, 0.88f, -2.42f, 72, 62, 88);
    for (int i = 0; i < 8; i++) {
        float x = -1.8f + i * 0.46f;
        int on = flash[i] > 0;
        box(x, 0.88f, -3.3f, x + 0.05f, 0.91f, -2.9f, 30, 26, 38);
        box(x - 0.06f, 0.88f, -2.84f, x + 0.11f, 0.94f, -2.70f, on ? 200 : 96, on ? 170 : 88, on ? 60 : 104);
        box(x + 0.14f, 0.88f, -3.3f, x + 0.22f, 0.93f, -3.2f, LED[i][0], LED[i][1], LED[i][2]);
    }
    /* two studio monitors either side of the desk, red cones */
    box(-3.65f, 0.0f, -3.2f, -2.55f, 1.5f, -2.35f, 24, 21, 30);
    box(-3.40f, 0.25f, -2.36f, -2.80f, 0.75f, -2.30f, 70, 62, 80);
    box(-3.25f, 0.95f, -2.36f, -2.95f, 1.25f, -2.30f, 150, 34, 40);
    box(2.55f, 0.0f, -3.2f, 3.65f, 1.5f, -2.35f, 24, 21, 30);
    box(2.80f, 0.25f, -2.36f, 3.40f, 0.75f, -2.30f, 70, 62, 80);
    box(2.95f, 0.95f, -2.36f, 3.25f, 1.25f, -2.30f, 150, 34, 40);
    /* the worn red couch on the left wall */
    box(-3.95f, 0.0f, -1.9f, -2.95f, 0.42f, 0.3f, 78, 20, 30);
    box(-3.98f, 0.42f, -1.9f, -3.75f, 0.95f, 0.3f, 96, 26, 36);
    box(-3.70f, 0.42f, -1.75f, -3.00f, 0.55f, -0.85f, 104, 28, 38);
    box(-3.70f, 0.42f, -0.70f, -3.00f, 0.55f, 0.20f, 104, 28, 38);
    /* microphone stand and boom in the middle of the floor */
    box(0.42f, 0.0f, -0.83f, 0.75f, 0.05f, -0.50f, 30, 30, 40);
    box(0.55f, 0.0f, -0.70f, 0.62f, 1.65f, -0.63f, 46, 46, 58);
    box(0.10f, 1.80f, -0.68f, 0.60f, 1.84f, -0.64f, 40, 40, 52);
    box(0.06f, 1.66f, -0.74f, 0.18f, 1.84f, -0.60f, 100, 96, 110);
    /* dark red rug under the desk and the lead running to the tape machine */
    box(-1.6f, 0.005f, -2.35f, 1.6f, 0.02f, -0.6f, 46, 16, 26);
    box(-1.4f, 0.01f, -2.15f, 1.4f, 0.025f, -0.8f, 30, 12, 20);
    box(-0.9f, 0.02f, -2.5f, -0.84f, 0.045f, -0.2f, 16, 14, 20);
    box(-0.9f, 0.02f, -0.26f, 2.5f, 0.045f, -0.2f, 16, 14, 20);
    /* reel-to-reel tape machine, front right */
    box(2.6f, 0.0f, 0.6f, 3.7f, 1.0f, 1.7f, 34, 30, 44);
    box(2.85f, 1.0f, 0.95f, 3.15f, 1.05f, 1.25f, 96, 88, 106);
    box(3.30f, 1.0f, 0.95f, 3.60f, 1.05f, 1.25f, 96, 88, 106);
    box(3.05f, 1.02f, 1.20f, 3.40f, 1.08f, 1.62f, 28, 24, 34);
    /* one neon bar on the left wall, cold and low */
    box(-3.98f, 2.35f, -2.6f, -3.90f, 2.42f, 0.4f, 50, 150, 200);
    glFlush(0);
}

// ---------------------------------------------------------------- entry point (world.c calls this from the Crypt Studio door)
void studio_run(u16 *sub, int player)
{
    (void)player;
    int dimWas = night_dim;
    night_dim = 0;                                               // the studio has its own light: no street dimming
    fb = ui_back;
    if (!inited) {
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
        draw_text_c(fb, font_big_bin, 128, 62, "CRYPT STUDIO", RGB15(31, 26, 8));
        draw_text_c(fb, font_ui_bin, 128, 84, "RENDERING THE 808...", RGB15(20, 20, 23));
        ui_flip(sub);
        sy_init();
        int off = 0;
        for (int i = 0; i < SY_N; i++) { wavoff[i] = off; off += (sy_render(i, wav + off) + 3) & ~3; }
        DC_FlushRange(wav, sizeof wav);
        default_project(); grv = 0; inited = 1;
    }
    tSign = load_pal16(fa_crypt_bin, 128, 64);
    snd_master(P.master);
    glClearColor(2, 1, 4, 31);
    int dirty = 1, quit = 0;
    while (!quit) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        if (kd & (KEY_B | KEY_START)) break;
        if (kd & KEY_X) { transport(!playing); dirty = 1; }
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            int r = handle_tap(tp.px, tp.py);
            if (r == 2) quit = 1;
            if (r) dirty = 1;
        }
        if (seq_tick_frame()) dirty = 1;
        if (playing) dirty = 1;
        for (int i = 0; i < 8; i++) if (flash[i] > 0) { flash[i]--; dirty = 1; }
        if (msg_t > 0 && --msg_t == 0) dirty = 1;
        room_draw();
        if (dirty) { draw_bottom(); ui_flip(sub); dirty = 0; }
        swiWaitForVBlank();
    }
    playing = 0;
    for (int c = 0; c < 8; c++) snd_stop(c);
    if (tSign) { glDeleteTextures(1, &tSign); tSign = 0; }
    snd_master(127);
    night_dim = dimWas;
    glClearColor(4, 4, 8, 31);
}
