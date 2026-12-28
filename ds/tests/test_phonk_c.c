// Host checks for the North Memphis phonk pattern bank (ds/engine/northmemphis/source/phonk_bank.h).
// Build and run: gcc -O2 -Wall -Wextra -o /tmp/test_phonk ds/tests/test_phonk_c.c && /tmp/test_phonk
#include <stdio.h>
#include <string.h>
#include "../engine/northmemphis/source/phonk_bank.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// A minor / C major white keys, the cowbell and keys scale for every song (transposed per song)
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
    // ghost snares exist in the grooves (quiet snare hits off the backbeat) and the build has a run of hat rolls
    CHECK(B.dvel[PH_D_HOOK][1][15] > 0 && B.dvel[PH_D_HOOK][1][15] < 80, "hook has a ghost snare");
    CHECK(B.dvel[PH_D_HOOK2][1][31] > 0 && B.dvel[PH_D_HOOK2][1][31] < 80, "hook2 has a ghost snare");
    { int rolls = 0; for (int s = 0; s < PH_STEPS; s++) rolls += B.droll[PH_D_BUILD][s] > 0; CHECK(rolls >= 4, "build has %d roll steps", rolls); }
    CHECK(B.dvel[PH_D_SPARSE][0][0] && !B.dvel[PH_D_SPARSE][1][8], "sparse groove has kick and no backbeat snare");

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
        CHECK(slides >= 2, "bass %d has %d slides", b, slides);
    }

    // cowbell hooks: on the white-key scale, in range, real tunes
    for (int c = 0; c < PH_NCOW; c++) {
        int notes = 0;
        for (int s = 0; s < PH_STEPS; s++) if (B.cnote[c][s] != PH_REST) {
            int n = B.cnote[c][s];
            notes++;
            CHECK(white_key(n), "cowbell %d step %d note %d off scale", c, s, n);
            CHECK(n >= 4 && n <= 30, "cowbell %d step %d note %d out of range", c, s, n);
        }
        CHECK(notes >= 8, "cowbell %d has %d notes", c, notes);
    }

    // Crypt Keys hooks: voice, level, hold and notes in range, on the white-key scale
    for (int k = 0; k < PH_NKEYS; k++) {
        int notes = 0;
        CHECK(B.kvoice[k] < 12, "keys %d voice %u", k, B.kvoice[k]);
        CHECK(B.kvol[k] >= 20 && B.kvol[k] <= 90, "keys %d level %u", k, B.kvol[k]);
        CHECK(B.khold[k] >= 8 && B.khold[k] <= 60, "keys %d hold %u", k, B.khold[k]);
        for (int s = 0; s < PH_STEPS; s++) if (B.knote[k][s] != PH_REST) {
            int n = B.knote[k][s];
            notes++;
            CHECK(white_key(n), "keys %d step %d note %d off scale", k, s, n);
            CHECK(n >= 0 && n <= 31, "keys %d step %d note %d out of range", k, s, n);
        }
        CHECK(notes >= 4, "keys %d has %d notes", k, notes);
    }
    // piano and bell hooks are real 8th/16th melodic lines, not single droning notes
    for (int k = 1; k <= 4; k++) {
        int notes = 0;
        for (int s = 0; s < PH_STEPS; s++) notes += B.knote[k][s] != PH_REST;
        CHECK(notes >= 12, "keys hook %d has %d notes", k, notes);
    }

    // each song: valid pattern indices, real arrangement, enough of every layer
    for (int s = 0; s < PH_NSONG; s++) {
        const PhSong *g = &PH_SONGS[s];
        CHECK(g->bpm >= 138 && g->bpm <= 156, "song %d bpm %u", s, g->bpm);
        CHECK(g->swing >= 1 && g->swing <= 4, "song %d swing %u", s, g->swing);
        CHECK(g->snr >= -5 && g->snr <= 0, "song %d snr %d", s, g->snr);
        int kicks = 0, snares = 0, bells = 0, bas = 0, slides = 0, rolls = 0, hardroll = 0, keynotes = 0, breaks = 0, builds = 0, fills = 0, sparse = 0;
        int used_d = 0, used_ba = 0, used_c = 0, used_k = 0, piano = 0, bellk = 0;
        for (int b = 0; b < PH_BARS; b++) {
            const PhBlk *k = &g->blk[b];
            CHECK(k->drum != PH_REST && k->drum < PH_NDRUM, "song %d block %d drum index %u", s, b, k->drum);
            CHECK(k->bass != PH_REST && k->bass < PH_NBASS, "song %d block %d bass index %u", s, b, k->bass);
            CHECK(k->cow == PH_REST || k->cow < PH_NCOW, "song %d block %d cow index %u", s, b, k->cow);
            CHECK(k->key == PH_REST || k->key < PH_NKEYS, "song %d block %d keys index %u", s, b, k->key);
            used_d |= 1 << k->drum; used_ba |= 1 << k->bass;
            if (k->cow != PH_REST) used_c |= 1 << k->cow;
            if (k->key != PH_REST) used_k |= 1 << k->key;
            if (k->drum == PH_D_BREAK) breaks++;
            if (k->drum == PH_D_BUILD) builds++;
            if (k->drum == PH_D_FILL) fills++;
            if (k->drum == PH_D_SPARSE) sparse++;
            if (k->key == PH_K_PIANO_A || k->key == PH_K_PIANO_B) piano++;
            if (k->key == PH_K_BELLS_A || k->key == PH_K_BELLS_B) bellk++;
            for (int st = 0; st < PH_STEPS; st++) {
                kicks += B.dvel[k->drum][0][st] > 0;
                snares += B.dvel[k->drum][1][st] > 0;
                if (B.droll[k->drum][st]) { rolls++; hardroll += B.droll[k->drum][st] >= 2; }
                if (k->cow != PH_REST && B.cnote[k->cow][st] != PH_REST) {
                    bells++;
                    int n = B.cnote[k->cow][st] + g->trans;
                    CHECK(n >= 0 && n <= 30, "song %d block %d cowbell note %d (trans %d) out of range", s, b, B.cnote[k->cow][st], g->trans);
                }
                if (B.bvel[k->bass][st]) {
                    bas++; slides += B.bslide[k->bass][st];
                    int n = B.bnote[k->bass][st] + g->trans;
                    CHECK(n >= -12 && n <= 24, "song %d block %d bass note %d (trans %d) out of range", s, b, B.bnote[k->bass][st], g->trans);
                }
                if (k->key != PH_REST && B.knote[k->key][st] != PH_REST) {
                    keynotes++;
                    int midi = 48 + B.knote[k->key][st] + g->trans;
                    CHECK(midi >= 36 && midi <= 84, "song %d block %d keys midi %d out of range", s, b, midi);
                }
            }
        }
        CHECK(kicks >= 40, "song %d has %d kicks", s, kicks);
        CHECK(snares >= 10, "song %d has %d half-time snares", s, snares);
        CHECK(bells >= 30, "song %d has %d cowbell notes", s, bells);
        CHECK(bas >= 40, "song %d has %d bass notes", s, bas);
        CHECK(slides >= 10, "song %d has %d 808 slides", s, slides);
        CHECK(rolls >= 6 && hardroll >= 2, "song %d has hat rolls (%d, hard %d)", s, rolls, hardroll);
        CHECK(keynotes >= 24, "song %d has %d keys notes", s, keynotes);
        CHECK(breaks >= 1 && builds >= 1 && fills >= 1 && sparse >= 1, "song %d sections: %d break %d build %d fill %d sparse", s, breaks, builds, fills, sparse);
        CHECK(piano >= 2 && bellk >= 1, "song %d keys hooks: %d piano %d bells", s, piano, bellk);
        int nd = 0, nb = 0, nc = 0, nk = 0;
        for (int i = 0; i < PH_NDRUM; i++) nd += (used_d >> i) & 1;
        for (int i = 0; i < PH_NBASS; i++) nb += (used_ba >> i) & 1;
        for (int i = 0; i < PH_NCOW; i++) nc += (used_c >> i) & 1;
        for (int i = 0; i < PH_NKEYS; i++) nk += (used_k >> i) & 1;
        CHECK(nd >= 5, "song %d uses %d drum patterns", s, nd);
        CHECK(nb >= 4, "song %d uses %d bass patterns", s, nb);
        CHECK(nc >= 3, "song %d uses %d cowbell patterns", s, nc);
        CHECK(nk >= 4, "song %d uses %d keys patterns", s, nk);
    }
    // the districts each have their own key: all five transposes differ
    int keys = 0;
    for (int s = 0; s < PH_NSONG; s++) { int first = 1; for (int t = 0; t < s; t++) if (PH_SONGS[t].trans == PH_SONGS[s].trans) first = 0; keys += first; }
    CHECK(keys == PH_NSONG, "only %d distinct song keys", keys);

    if (fails) { printf("PHONK BANK TEST FAILED: %d checks\n", fails); return 1; }
    printf("PHONK BANK TEST OK: %d songs of %d blocks, %d drum / %d bass / %d cowbell / %d keys patterns\n",
           PH_NSONG, PH_BARS, PH_NDRUM, PH_NBASS, PH_NCOW, PH_NKEYS);
    return 0;
}
