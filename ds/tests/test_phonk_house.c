/* Host tests for MS-29: the Phonk Producer Toolkit pass in the North Memphis studio.
 * Covers engine/northmemphis/source/phonk_house.h (template, hooks, 808 grooves, vinyl loop) and synth.h S_RISER.
 * Build: cc -std=c99 -O2 -Wall -Wextra -I ds/engine/northmemphis/source ds/tests/test_phonk_house.c -o /tmp/test_phonk_house
 */
#include <stdio.h>
#include <string.h>
#include "phonk_house.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }
static uint32_t fnv(const void *p, int n)
{
    const uint8_t *b = (const uint8_t *)p; uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; }
    return h;
}
static double rms(const int8_t *a, int n)
{
    double s = 0; for (int i = 0; i < n; i++) s += (double)a[i] * a[i]; return s / (n ? n : 1);
}

int main(void)
{
    sy_init();
    Proj P, Q;
    phk_build(&P);

    ck("template name, tempo, F minor root and WARM tape", !strcmp(P.name, "PHONK HOUSE 132") && P.bpm == 132 && P.swing == 0 &&
       P.bassnote == PHK_ROOT && PHK_ROOT == 29 && P.tape == 1);
    ck("template gear: master 112, 5 patterns, 8-bar song chain", P.master == 112 && P.npat == MS_PATS && P.chainlen == 8 && P.songmode == 1);
    ck("chain A A B C C D C E (Intro/Drums/Bass/Cowbell Lead/Drop/Variation/Drop/Outro)",
       P.chain[0] == 0 && P.chain[1] == 0 && P.chain[2] == 1 && P.chain[3] == 2 && P.chain[4] == 2 &&
       P.chain[5] == 3 && P.chain[6] == 2 && P.chain[7] == 4 && P.chain[8] == 0 && P.chain[15] == 0);
    ck("row sounds: kick, clap, snare, chat, ohat, cowbell, riser, 808 bass",
       P.snd[0] == S_KICK808 && P.snd[1] == S_CLAP && P.snd[2] == S_SNARE && P.snd[3] == S_CHAT &&
       P.snd[4] == S_OHAT && P.snd[5] == S_COWBELL && P.snd[6] == S_RISER && P.snd[7] == S_BASS808);
    ck("all eight rows have levels and no pitch offset", P.pitch[0] == 0 && P.pitch[7] == 0 && P.vol[0] == 122 && P.vol[7] == 118);
    ck("808 sample bass with LONG decay, phrygian cowbell lock, meloct 4, vocal defaults",
       P.bassv == 0xFF && P.meloct == 4 && P.vocal_slot == 255 && P.vocal_trim_end == 600 && P.grid_mode == 0);

    /* drums: 4-on-the-floor kick, clap on beats 2 and 4 (steps 4 and 12), 1/8 hats, open hat at step 14 */
    int drums_ok = 1;
    for (int p = 0; p < 4; p++) {
        if (!(P.pat[p][0][0] == 127 && P.pat[p][0][4] == 112 && P.pat[p][0][8] == 112 && P.pat[p][0][12] == 112)) drums_ok = 0;
        if (!(P.pat[p][1][4] == 112 && P.pat[p][1][12] == 112)) drums_ok = 0;
        for (int s = 0; s < 16; s++) {
            if (P.pat[p][0][s] && (s & 3)) drums_ok = 0;
            if (P.pat[p][1][s] && s != 4 && s != 12) drums_ok = 0;
            if (P.pat[p][3][s] && (s & 1) && !(p >= 2 && (s == 3 || s == 11))) drums_ok = 0;   // C/D add 16th hat pickups at 3 and 11
        }
        if (!(P.pat[p][3][0] && P.pat[p][3][2] && P.pat[p][3][4] && P.pat[p][3][6] && P.pat[p][3][8] && P.pat[p][3][10] && P.pat[p][3][12])) drums_ok = 0;
        if (P.pat[p][4][14] != 88) drums_ok = 0;
    }
    ck("A/B/C/D: kick on every beat, clap on 2 and 4, 1/8 closed hats, open hat at step 14", drums_ok);
    ck("E outro: softer kick and clap, 1/8 hats, open hat, no snare", P.pat[4][0][4] == 108 && P.pat[4][1][4] == 90 && P.pat[4][2][15] == 0 && P.pat[4][4][14] == 82);
    ck("A intro is drums only (no bass, riser, snare or melody)", P.pat[0][7][0] == 0 && P.pat[0][6][8] == 0 && P.pat[0][2][15] == 0 && P.mel[0][0] == 255);

    /* bass grooves */
    ck("B/C/E bass groove F F F C on steps 0/4/8/12", P.note[1][0] == 0 && P.note[1][4] == 0 && P.note[1][8] == 0 && P.note[1][12] == 7 &&
       P.pat[1][7][0] && P.pat[1][7][4] && P.pat[1][7][8] && P.pat[1][7][12] && !P.pat[1][7][2]);
    ck("C bass groove F F F C", P.note[2][0] == 0 && P.note[2][4] == 0 && P.note[2][8] == 0 && P.note[2][12] == 7);
    ck("D bass groove F G Ab F", P.note[3][0] == 0 && P.note[3][4] == 2 && P.note[3][8] == 3 && P.note[3][12] == 0);
    ck("E bass groove F F F C at outro level", P.note[4][0] == 0 && P.note[4][12] == 7 && P.pat[4][7][0] == 112 && P.pat[4][7][12] == 106);

    /* riser on the second half of Bass, Variation and Outro */
    ck("riser row 6 at step 8 in B, D and E only", P.pat[1][6][8] == 96 && P.pat[3][6][8] == 96 && P.pat[4][6][8] == 92 &&
       P.pat[0][6][8] == 0 && P.pat[2][6][8] == 0 && P.pat[1][6][0] == 0);

    /* cowbell hooks on the melody layer: C F F G Ab, D F G Ab C, E F Ab G F; F minor set (C phrygian lock) */
    ck("C hook F F G Ab on the melody layer", P.mel[2][0] == 17 && P.mel[2][2] == 17 && P.mel[2][4] == 19 && P.mel[2][6] == 20 &&
       P.mel[2][8] == 17 && P.mel[2][10] == 17 && P.mel[2][12] == 19 && P.mel[2][14] == 20 && P.mel[2][1] == 255);
    ck("D hook F G Ab C on the melody layer", P.mel[3][0] == 17 && P.mel[3][2] == 19 && P.mel[3][4] == 20 && P.mel[3][6] == 24 &&
       P.mel[3][8] == 17 && P.mel[3][10] == 19 && P.mel[3][12] == 20 && P.mel[3][14] == 24);
    ck("E hook F Ab G F on the melody layer", P.mel[4][0] == 17 && P.mel[4][2] == 20 && P.mel[4][5] == 19 && P.mel[4][8] == 17 &&
       P.mel[4][10] == 17 && P.mel[4][12] == 20 && P.mel[4][14] == 19 && P.mel[4][15] == 17);
    ck("A and B have no melody", P.mel[0][0] == 255 && P.mel[1][0] == 255);
    int notes_ok = 1, notes = 0;
    static const uint8_t scale[12] = { 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0 };   // C phrygian = F minor pitch set
    for (int p = 0; p < MS_PATS; p++) for (int s = 0; s < 32; s++) {
        uint8_t m = P.mel[p][s]; if (m == MS_MEL_REST) continue; notes++;
        if (m >= MS_MEL || !scale[m % 12]) notes_ok = 0;
    }
    ck("24 melody notes, all inside the C phrygian / F minor set", notes == 24 && notes_ok);
    ck("hook notes sound F5, G5, Ab5, C6 at meloct 4", P.meloct == 4 && 12 * (P.meloct + 1) + 17 == 77 && 12 * (P.meloct + 1) + 24 == 84);

    /* hooks and bass groove helpers on another pattern */
    phk_apply_hook(&Q, 1, 1);
    ck("helper: hook 2 writes F G Ab C in the first 16 steps and rests in the tail", Q.mel[1][0] == 17 && Q.mel[1][6] == 24 && Q.mel[1][16] == 255 && Q.mel[1][31] == 255);
    phk_apply_bass(&Q, 1, 1);
    ck("helper: groove 2 writes F G Ab F and clears old notes", Q.note[1][4] == 2 && Q.note[1][8] == 3 && Q.note[1][12] == 0 && Q.pat[1][7][2] == 0);
    phk_apply_bass(&Q, 1, 0); phk_apply_hook(&Q, 2, 2);
    ck("helpers clamp bad pattern and index to 0 (hook 0 step 6 = 20, groove 0 step 12 = 7)", (phk_apply_bass(&Q, 9, 9), Q.pat[0][7][12] == 112 && Q.note[0][12] == 7) && (phk_apply_hook(&Q, -1, 5), Q.mel[0][0] == 17 && Q.mel[0][6] == 20 && Q.mel[0][15] == 255));

    /* .msig round trip + packed hash for JS parity */
    uint8_t b[MS_SIZE + 32], b2[MS_SIZE + 32]; int n = ms_pack(&P, b);
    uint32_t packed = fnv(b, n);
    ck("template packs to v4 and loads back", n == MS_SIZE && ms_unpack(&Q, b, n) == 0);
    int n2 = ms_pack(&Q, b2);
    ck("loaded template packs to the same bytes", n2 == n && !memcmp(b, b2, n) && Q.chainlen == 8 && Q.snd[6] == S_RISER);
    ck("packed template hash is stable", fnv(b2, n2) == packed);
    ck("template fits the .msig validation ranges", P.bpm >= 40 && P.bpm <= 240 && P.bassnote < 128 && P.snd[6] == 12 && P.snd[6] < SY_N);

    /* S_RISER: 0.9 s rising FX */
    int8_t riser[SY_LEN[S_RISER]], riser2[SY_LEN[S_RISER]];
    int rn = sy_render(S_RISER, riser); sy_render(S_RISER, riser2);
    double r0 = rms(riser, rn / 4), r1 = rms(riser + rn * 3 / 4, rn - rn * 3 / 4);
    int pk = 0; for (int i = 0; i < rn; i++) { int v = riser[i] < 0 ? -riser[i] : riser[i]; if (v > pk) pk = v; }
    int zc0 = 0, zc1 = 0;
    for (int i = 1; i < rn / 4; i++) if ((riser[i] < 0) != (riser[i - 1] < 0)) zc0++;
    for (int i = rn * 3 / 4 + 1; i < rn; i++) if ((riser[i] < 0) != (riser[i - 1] < 0)) zc1++;
    ck("riser: 0.9 s (19845 samples), 13th sound, deterministic", rn == 19845 && SY_N == 13 && SY_LEN[S_RISER] == 19845 && !memcmp(riser, riser2, rn));
    ck("riser: audible peak", pk > 60 && pk <= 128);
    ck("riser: swell rises from the first quarter to the last", r1 > r0 * 4.0);
    ck("riser: noise/tone zero crossings rise with the swell", zc1 > zc0);
    ck("riser: quiet start and soft end", (int)(riser[0] < 0 ? -riser[0] : riser[0]) < 8 && (int)(riser[rn - 1] < 0 ? -riser[rn - 1] : riser[rn - 1]) < 8);
    ck("the first 12 sounds keep their old lengths", SY_LEN[0] == 11025 && SY_LEN[10] == 19845 && SY_LEN[11] == 4410);

    /* vinyl bed */
    int8_t vinyl[PHK_VINYL_N], vinyl2[PHK_VINYL_N];
    phk_vinyl_render(vinyl); phk_vinyl_render(vinyl2);
    double vr = rms(vinyl, PHK_VINYL_N); int vpk = 0, pops = 0;
    for (int i = 0; i < PHK_VINYL_N; i++) { int v = vinyl[i] < 0 ? -vinyl[i] : vinyl[i]; if (v > vpk) vpk = v; if (v > 32) pops++; }
    ck("vinyl: 4096-sample loop, deterministic", !memcmp(vinyl, vinyl2, PHK_VINYL_N));
    ck("vinyl: hiss floor with crackle pops", vr > 100 && vr < 900 && vpk > 48 && pops > 100 && pops < 500);

    printf("PHONK HOUSE HASH packed=%u riser=%u vinyl=%u\n", packed, fnv(riser, rn), fnv(vinyl, PHK_VINYL_N));
    printf("phonk house: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
