/* Host tests for the DS .msig project codec (engine/sigil/source/msig.h) - v4 plus the v1/v2/v3 files older saves still use.
 * Build: cc -std=c99 -Wall -Wextra -Werror -I ds/engine/sigil/source ds/tests/test_sigil_c.c -o /tmp/t_sigil_c
 */
#include <stdio.h>
#include <string.h>
#include "msig.h"

static int pass, fail;
static void ck(const char *n, int c) { if (c) pass++; else { fail++; printf("FAIL %s\n", n); } }

static void demo(Proj *P)
{
    memset(P, 0, sizeof *P);
    strcpy(P->name, "HOST TEST");
    P->bpm = 92; P->swing = 3; P->master = 110; P->npat = MS_PATS; P->chainlen = 2;
    P->chain[0] = 0; P->chain[1] = 1; P->songmode = 0; P->bassnote = 33;
    for (int r = 0; r < 8; r++) { P->snd[r] = (uint8_t)(r == 7 ? 10 : r % 6); P->pitch[r] = (int8_t)(r == 2 ? -3 : 0); P->vol[r] = (uint8_t)(100 + r); }
    P->tape = 1; P->bassv = 255; P->kit = 2; P->melv = 3; P->meloct = 4;
    memset(P->mel, 255, sizeof P->mel);
    P->pat[0][0][0] = 127; P->pat[0][1][4] = 118; P->pat[0][7][0] = 105; P->note[0][0] = 7;
    P->mel[0][0] = 12; P->mel[0][3] = 15; P->mel[0][6] = MS_MEL - 1;
    P->vocal_slot = 1; P->vocal_rate_mode = 2; P->vocal_trim_start = 15; P->vocal_trim_end = 480;
    P->vocal_pitch = -5; P->vocal_flags = 0x15; P->grid_mode = 1; P->grit_mode = 2; P->screwed_speed = 1;
    for (int r = 0; r < 8; r++) P->row_fx_send[r] = (uint8_t)(r * 17 + 3);
}

/* write an old-version file from the same project, so compatibility is tested against real v1/v2/v3 bytes */
static int pack_v(int ver, const Proj *P, uint8_t *b)
{
    int o = 0; b[o++] = 'M'; b[o++] = 'S'; b[o++] = 'I'; b[o++] = 'G'; b[o++] = (uint8_t)ver; b[o++] = 0; int sz = o; o += 2;
    memcpy(b + o, P->name, 16); o += 16; b[o++] = P->bpm & 255; b[o++] = P->bpm >> 8; b[o++] = P->swing; b[o++] = P->master; b[o++] = P->npat; b[o++] = P->chainlen;
    memcpy(b + o, P->chain, 16); o += 16; b[o++] = P->songmode; b[o++] = P->bassnote; memcpy(b + o, P->snd, 8); o += 8;
    for (int i = 0; i < 8; i++) b[o++] = (uint8_t)P->pitch[i];
    memcpy(b + o, P->vol, 8); o += 8;
    if (ver >= 2) { b[o++] = P->tape; b[o++] = P->bassv; }
    for (int p = 0; p < MS_PATS; p++) { memcpy(b + o, P->pat[p], MS_ROWS * MS_STEPS); o += MS_ROWS * MS_STEPS; memcpy(b + o, P->note[p], MS_STEPS); o += MS_STEPS; }
    if (ver >= 3) { b[o++] = P->kit; b[o++] = P->melv; b[o++] = P->meloct; for (int p = 0; p < MS_PATS; p++) { memcpy(b + o, P->mel[p], MS_STEPS); o += MS_STEPS; } }
    int pay = o - (sz + 2); b[sz] = pay & 255; b[sz + 1] = pay >> 8; uint32_t c = ms_crc(b, o); b[o++] = c; b[o++] = c >> 8; b[o++] = c >> 16; b[o++] = c >> 24; return o;
}

int main(void)
{
    Proj A, B, C;
    uint8_t b[MS_SIZE + 64];

    /* ---- v4 write ---- */
    demo(&A);
    int n = ms_pack(&A, b);
    ck("pack writes the v4 size", n == MS_SIZE && MS_SIZE == 1700);
    ck("magic and version", !memcmp(b, "MSIG", 4) && b[4] == 4);
    ck("payload size is 1688", (b[6] | b[7] << 8) == MS_PAY_V4);
    ck("the crc covers the payload", ms_crc(b, n - 4) == (uint32_t)(b[n - 4] | b[n - 3] << 8 | b[n - 2] << 16 | (uint32_t)b[n - 1] << 24));

    /* ---- v4 read ---- */
    memset(&B, 0xAA, sizeof B);
    ck("a v4 file loads", ms_unpack(&B, b, n) == 0);
    ck("name and tempo survive", !strcmp(B.name, "HOST TEST") && B.bpm == 92 && B.swing == 3 && B.master == 110);
    ck("chain survives", B.chainlen == 2 && B.chain[1] == 1 && B.songmode == 0);
    ck("drum rows survive", B.snd[0] == 0 && B.snd[7] == 10 && B.pitch[2] == -3 && B.vol[7] == 107);
    ck("tape and bass voice survive", B.tape == 1 && B.bassv == 255);
    ck("the kit and melody presets survive", B.kit == 2 && B.melv == 3 && B.meloct == 4);
    ck("the drum pattern survives", B.pat[0][0][0] == 127 && B.pat[0][1][4] == 118 && B.note[0][0] == 7);
    ck("the melody survives", B.mel[0][0] == 12 && B.mel[0][3] == 15 && B.mel[0][6] == MS_MEL - 1);
    ck("untouched melody steps are rests", B.mel[0][1] == MS_MEL_REST && B.mel[4][31] == MS_MEL_REST);
    ck("the v4 vocal reference survives", B.vocal_slot == 1 && B.vocal_rate_mode == 2 && B.vocal_trim_start == 15 && B.vocal_trim_end == 480 && B.vocal_pitch == -5);
    ck("the v4 flags and gear fields survive", B.vocal_flags == 0x15 && B.grid_mode == 1 && B.grit_mode == 2 && B.screwed_speed == 1);
    ck("the v4 row fx sends survive", B.row_fx_send[0] == 3 && B.row_fx_send[7] == 122);
    ck("a v4 file round-trips byte for byte", ms_pack(&B, b + MS_SIZE) == n && !memcmp(b, b + MS_SIZE, (size_t)n));

    /* ---- refusals ---- */
    uint8_t bad[MS_SIZE + 64];
    memcpy(bad, b, (size_t)n); bad[100] ^= 1; ck("a flipped byte is refused", ms_unpack(&C, bad, n) == 4);
    ck("a truncated file is refused", ms_unpack(&C, b, 40) == 1);
    memcpy(bad, b, (size_t)n); bad[0] = 'X'; ck("bad magic is refused", ms_unpack(&C, bad, n) == 2);
    memcpy(bad, b, (size_t)n); bad[4] = 5; ck("a newer version is refused", ms_unpack(&C, bad, n) == 3);
    memcpy(bad, b, (size_t)n); bad[4] = 0; ck("version 0 is refused", ms_unpack(&C, bad, n) == 3);
    {   uint8_t wrong[MS_SIZE + 64]; memcpy(wrong, b, (size_t)n); wrong[6] = 0; wrong[7] = 0;
        uint32_t c = ms_crc(wrong, 8); wrong[8] = c & 255; wrong[9] = c >> 8; wrong[10] = c >> 16; wrong[11] = c >> 24;
        ck("a payload size that disagrees with the version is refused", ms_unpack(&C, wrong, 12) == 1 || ms_unpack(&C, wrong, 12) == 5); }
    ck("an impossible tempo is refused", (demo(&A), A.bpm = 300, ms_pack(&A, b), ms_unpack(&C, b, ms_pack(&A, b))) == 5);
    ck("a melody note out of range is turned into a rest", (demo(&A), A.bpm = 92, A.mel[1][2] = 40, ms_pack(&A, b), ms_unpack(&C, b, ms_pack(&A, b)) == 0 && C.mel[1][2] == MS_MEL_REST));

    /* ---- old saves still load ---- */
    demo(&A);
    {   int n3 = pack_v(3, &A, b);
        ck("a v3 file has its own size", n3 == MS_SIZE_V3 && MS_SIZE_V3 == 1681);
        ck("a v3 file loads", ms_unpack(&C, b, n3) == 0 && !strcmp(C.name, "HOST TEST") && C.bpm == 92);
        ck("a v3 file keeps its kit and melody", C.kit == 2 && C.melv == 3 && C.mel[0][0] == 12);
        ck("a v3 file gets the v4 defaults", C.vocal_slot == 255 && C.vocal_rate_mode == 0 && C.vocal_trim_start == 0 && C.vocal_trim_end == 600 && C.vocal_pitch == 0 && C.vocal_flags == 0 && C.grid_mode == 0 && C.grit_mode == 0 && C.screwed_speed == 0 && C.row_fx_send[3] == 0); }
    {   int n2 = pack_v(2, &A, b);
        ck("a v2 file has its own size", n2 == MS_SIZE_V2 && MS_SIZE_V2 == 1518);
        ck("a v2 file loads", ms_unpack(&C, b, n2) == 0 && !strcmp(C.name, "HOST TEST") && C.bpm == 92);
        ck("a v2 file keeps its tape and bass voice", C.tape == 1 && C.bassv == 255);
        ck("a v2 file gets the default kit and an empty melody", C.kit == 0 && C.melv == 0 && C.meloct == 4 && C.mel[0][0] == MS_MEL_REST);
        ck("a v2 file keeps its drum pattern", C.pat[0][0][0] == 127 && C.note[0][0] == 7); }
    {   int n1 = pack_v(1, &A, b);
        ck("a v1 file has its own size", n1 == MS_SIZE_V1 && MS_SIZE_V1 == 1516);
        ck("a v1 file loads", ms_unpack(&C, b, n1) == 0 && C.bpm == 92 && C.pat[0][0][0] == 127);
        ck("a v1 file gets the v2 defaults", C.tape == 0 && C.bassv == 255);
        ck("a v1 file gets the v3 defaults", C.kit == 0 && C.meloct == 4 && C.mel[3][9] == MS_MEL_REST);
        ck("a v1 file gets the v4 defaults", C.vocal_slot == 255 && C.vocal_trim_end == 600 && C.grid_mode == 0); }

    /* ---- clamps ---- */
    {   Proj W; demo(&W); W.kit = 9; W.melv = 44; W.meloct = 2; ms_pack(&W, b);
        ck("a bad kit or voice is clamped on load", ms_unpack(&C, b, ms_pack(&W, b)) == 0 && C.kit == 0 && C.melv == 0 && C.meloct == 2); }
    {   Proj W; demo(&W); W.vocal_slot = 9; W.vocal_rate_mode = 7; W.vocal_trim_start = 900; W.vocal_trim_end = 200; W.vocal_pitch = 99; W.vocal_flags = 0xFF; W.grid_mode = 5; W.grit_mode = 9; W.screwed_speed = 4;
        ms_pack(&W, b);
        ck("bad v4 fields are clamped on load", ms_unpack(&C, b, ms_pack(&W, b)) == 0 && C.vocal_slot == 255 && C.vocal_rate_mode == 0 && C.vocal_trim_start == 600 && C.vocal_trim_end == 600 && C.vocal_pitch == 12 && C.vocal_flags == 0x1F && C.grid_mode == 0 && C.grit_mode == 0 && C.screwed_speed == 0); }
    {   Proj W; demo(&W); W.vocal_pitch = -99; W.vocal_slot = 3; ms_pack(&W, b);
        ck("a valid v4 slot and low pitch survive", ms_unpack(&C, b, ms_pack(&W, b)) == 0 && C.vocal_pitch == -12 && C.vocal_slot == 3); }

    printf("%d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
