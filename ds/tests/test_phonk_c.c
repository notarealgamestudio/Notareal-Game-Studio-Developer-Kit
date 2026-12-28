// Host checks for the North Memphis phonk pattern bank (ds/engine/northmemphis/source/phonk_bank.h).
// Build and run: gcc -O2 -Wall -Wextra -o /tmp/test_phonk ds/tests/test_phonk_c.c && /tmp/test_phonk
#include <stdio.h>
#include <string.h>
#include "../engine/northmemphis/source/phonk_bank.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// A minor / C major white keys, the cowbell and pad scale for every song (transposed per song)
static int white_key(int n) { n %= 12; if (n < 0) n += 12; return n == 0 || n == 2 || n == 4 || n == 5 || n == 7 || n == 9 || n == 11; }

int main(void)
{
    static PhBank B;
    phonk_bank_build(&B);

    // drum patterns: velocities and rolls in range, half-time backbeat on step 8 of each bar for the main grooves
    for (int d = 0; d < PH_NDRUM; d++) {
        for (int r = 0; r < 8; r++) for (int s = 0; s < PH_STEPS; s++) CHECK(B.dvel[d][r][s] <= 127, "drum %d row %d step %d vel", d, r, s);
        for (int s = 0; s < PH_STEPS; s++) CHECK(B.droll[d][s] <= 4, "drum %d step %d roll %u", d, s, B.droll[d][s]);
        static const int half[3] = { PH_D_HOOK, PH_D_HOOK2, PH_D_VERSE };
        for (int i = 0; i < 3; i++) if (d == half[i]) {
            CHECK(B.dvel[d][1][8] && B.dvel[d][1][24], "drum %d snare on steps 8 and 24", d);
            CHECK(B.dvel[d][2][8] && B.dvel[d][2][24], "drum %d clap on steps 8 and 24", d);
            CHECK(!B.dvel[d][1][4] && !B.dvel[d][1][12] && !B.dvel[d][1][20] && !B.dvel[d][1][28], "drum %d no snare on the half-time 4/12", d);
        }
        // the step right after an open hat has no closed hat (the open hat is not choked)
        for (int s = 0; s < PH_STEPS; s++)
            if (B.dvel[d][4][s]) CHECK(!B.dvel[d][3][(s + 1) % PH_STEPS], "drum %d closed hat after open hat at %d", d, s);
    }

    // 808 bass patterns: every note in range, slides only on notes, at least one slide per line, downbeat hit
    for (int b = 0; b < PH_NBASS; b++) {
        int notes = 0, slides = 0, kick = 0;
        for (int s = 0; s < PH_STEPS; s++) {
            if (B.bvel[b][s]) {
                notes++; kick += B.bvel[b][s] >= 110;
                CHECK(B.bnote[b][s] >= 0 && B.bnote[b][s] <= 12, "bass %d step %d note %d", b, s, B.bnote[b][s]);
                CHECK(B.bslide[b][s] <= 1, "bass %d step %d slide flag", b, s);
                slides += B.bslide[b][s];
            } else CHECK(!B.bslide[b][s], "bass %d step %d slide without a note", b, s);
        }
        CHECK(notes >= 4, "bass %d has %d notes", b, notes);
        CHECK(kick >= 1, "bass %d has a downbeat accent", b);
        CHECK(slides >= 1, "bass %d has %d slides", b, slides);
    }

    // cowbell hooks and pad lines: in the white-key scale, audible range, real tunes
    for (int c = 0; c < PH_NCOW; c++) {
        int notes = 0, lo = 127, hi = 0;
        for (int s = 0; s < PH_STEPS; s++) {
            int n = B.cnote[c][s];
            if (n == PH_REST) continue;
            notes++; if (n < lo) lo = n; if (n > hi) hi = n;
            CHECK(n >= 9 && n <= 24, "cowbell %d step %d note %d out of range", c, s, n);
            CHECK(white_key(n), "cowbell %d step %d note %d off scale", c, s, n);
        }
        CHECK(notes >= 6, "cowbell %d has %d notes", c, notes);
        CHECK(hi - lo >= 3, "cowbell %d has a tune (range %d)", c, hi - lo);
    }
    for (int p = 0; p < PH_NPAD; p++) {
        int notes = 0;
        for (int s = 0; s < PH_STEPS; s++) {
            int n = B.pnote[p][s];
            if (n == PH_REST) continue;
            notes++;
            CHECK(n >= 0 && n <= 24, "pad %d step %d note %d out of range", p, s, n);
            CHECK(white_key(n), "pad %d step %d note %d off scale", p, s, n);
        }
        CHECK(notes >= 2 && notes <= 8, "pad %d is a sparse line (%d notes)", p, notes);
        CHECK(B.pvoice[p] < 20, "pad %d voice %u", p, B.pvoice[p]);
    }

    // songs: 8 blocks, valid bank indices, phonk tempo, and every groove element present somewhere
    CHECK(PH_NSONG == 5, "%d songs", PH_NSONG);
    for (int s = 0; s < PH_NSONG; s++) {
        const PhSong *g = &PH_SONGS[s];
        CHECK(g->name && g->name[0], "song %d name", s);
        CHECK(g->bpm >= 130 && g->bpm <= 160, "song %d bpm %u outside phonk range", s, g->bpm);
        CHECK(g->swing <= 4, "song %d swing %u", s, g->swing);
        CHECK(g->trans >= -6 && g->trans <= 6, "song %d trans %d", s, g->trans);
        CHECK(g->padvol > 0 && g->padvol < 80, "song %d pad level %u", s, g->padvol);
        int kicks = 0, snares = 0, bells = 0, bas = 0, slides = 0, rolls = 0, hardroll = 0, pads = 0, breaks = 0;
        for (int b = 0; b < PH_BARS; b++) {
            const PhBlk *k = &g->blk[b];
            CHECK(k->drum != PH_REST && k->drum < PH_NDRUM, "song %d block %d drum index %u", s, b, k->drum);
            CHECK(k->bass != PH_REST && k->bass < PH_NBASS, "song %d block %d bass index %u", s, b, k->bass);
            CHECK(k->cow == PH_REST || k->cow < PH_NCOW, "song %d block %d cow index %u", s, b, k->cow);
            CHECK(k->pad == PH_REST || k->pad < PH_NPAD, "song %d block %d pad index %u", s, b, k->pad);
            if (k->drum == PH_D_BREAK) breaks++;
            for (int st = 0; st < PH_STEPS; st++) {
                kicks += B.dvel[k->drum][0][st] > 0;
                snares += B.dvel[k->drum][1][st] > 0;
                if (B.droll[k->drum][st]) { rolls++; hardroll += B.droll[k->drum][st] >= 2; }
                if (k->cow != PH_REST && B.cnote[k->cow][st] != PH_REST) {
                    bells++;
                    int n = B.cnote[k->cow][st] + g->trans;
                    CHECK(white_key(B.cnote[k->cow][st]), "song %d block %d cowbell note %d off scale", s, b, B.cnote[k->cow][st]);
                    CHECK(n >= 0 && n <= 30, "song %d block %d cowbell note %d (trans %d) out of range", s, b, B.cnote[k->cow][st], g->trans);
                }
                if (B.bvel[k->bass][st]) {
                    bas++; slides += B.bslide[k->bass][st];
                    int n = B.bnote[k->bass][st] + g->trans;
                    CHECK(n >= -12 && n <= 24, "song %d block %d bass note %d (trans %d) out of range", s, b, B.bnote[k->bass][st], g->trans);
                }
                if (k->pad != PH_REST && B.pnote[k->pad][st] != PH_REST) {
                    pads++;
                    int midi = 48 + B.pnote[k->pad][st] + g->trans;
                    CHECK(midi >= 36 && midi <= 84, "song %d block %d pad midi %d out of range", s, b, midi);
                }
            }
        }
        CHECK(kicks >= 16, "song %d has %d kicks", s, kicks);
        CHECK(snares >= 4, "song %d has %d half-time snares", s, snares);
        CHECK(bells >= 12, "song %d has %d cowbell notes", s, bells);
        CHECK(bas >= 16, "song %d has %d bass notes", s, bas);
        CHECK(slides >= 4, "song %d has %d 808 slides", s, slides);
        CHECK(rolls >= 2 && hardroll >= 1, "song %d has hat rolls (%d, hard %d)", s, rolls, hardroll);
        CHECK(pads >= 8, "song %d has %d pad notes", s, pads);
        CHECK(breaks >= 1, "song %d has %d break blocks", s, breaks);
    }
    // the districts do not all share one key: at least 3 different transposes across the five songs
    int keys = 0;
    for (int s = 0; s < PH_NSONG; s++) { int first = 1; for (int t = 0; t < s; t++) if (PH_SONGS[t].trans == PH_SONGS[s].trans) first = 0; keys += first; }
    CHECK(keys >= 3, "only %d distinct song keys", keys);

    if (fails) { printf("PHONK BANK TEST FAILED: %d checks\n", fails); return 1; }
    printf("PHONK BANK TEST OK: %d songs, %d drum / %d bass / %d cowbell / %d pad patterns\n", PH_NSONG, PH_NDRUM, PH_NBASS, PH_NCOW, PH_NPAD);
    return 0;
}
