// MEMPHIS SIGIL: NORTH MEMPHIS - the Crypt Studio, behind the red door in Smokey City.
// Top screen: the studio at night on the DS 3D hardware (one dark room, the control-room window, the red
// RECORDING lamp and the CRYPT STUDIO sign on the wall). Bottom screen: the whole Memphis Sigil studio gear,
// ten tabs, the same tools the Memphis rap records were cut on:
//   SEQ  8 rows x 16 or 12 step grid, M01 grooves, swing, hat ROLL
//   PAD  eight drum pads: sound, pitch and level per row, four drum kits
//   808  bass roll, nine bass voices (808 bass sample, eight Black Bass voices), 808 decay, Phonk toolkit bass grooves
//   MEL  melody roll (25 notes, 12 Crypt Keys voices, octave, 808 cowbell scale lock), Phonk toolkit cowbell hooks
//   SNG  song chain of up to 16 pattern slots (A-E), PHONK 132 template button (MS-29)
//   MIX  nine levels (eight rows + master), per-row mute/solo, Tape Dirt and Slapback sends, 12/8-bit grit, VINYL texture toggle
//   FIL  eight .msig track slots on SD (fat:/MEMPHIS_SIGIL/PROJECTS), the same files the music ROM writes
//   TPE  tape deck: CLEAN / WARM / WORN / RADIO / DEAD tape colours and screwed speed 100/85/75
//   KEY  live instruments: Crypt Keys (12 voices), Black Bass (8 voices), Bone Sampler (12 pads), live REC
//   VOC  DS microphone vocal takes: 4-bit IMA-ADPCM, trim, pitch, reverse, screwed speed, SD/RAM save
// The synth, project format, keys, gear helpers, vocal codec and groove bank are the same files as the
// Memphis Sigil music ROM (copied from ds/engine/sigil/source).
// Sound goes through the town's ARM7 mailbox (snd.c): channels 0-7 carry the eight rows, 8 live keys,
// 9 melody, 10 vocal take, 11 slapback echo, 12 Tape Dirt send, 13 press dub, 14 Bone Sampler, 15 vinyl texture loop.
#include "icw.h"
#include "econ.h"
#include "tape_dsp.h"
#include "masters.h"
#include <fat.h>
#include <nds/arm9/dldi.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include "synth.h"
#include "msig.h"
#include "groove_bank.h"
#include "gear.h"
#include "keys.h"
#include "voc.h"
#include "death_sfx.h"
#include "phonk_house.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "fa_crypt_bin.h"
#include "../../../shared/mailbox.h"

#define C_BLK   RGB15(1, 1, 2)
#define C_CHAR  RGB15(5, 5, 7)
#define C_CHAR2 RGB15(8, 8, 10)
#define C_PURP  RGB15(6, 3, 10)
#define C_PURPH RGB15(11, 6, 17)
#define C_GOLD  RGB15(21, 17, 6)
#define C_GOLDH RGB15(29, 25, 11)
#define C_SILV  RGB15(20, 20, 23)
#define C_RED   RGB15(24, 3, 3)
#define C_WHITE RGB15(30, 30, 30)

// ---------------------------------------------------------------- memory: the whole studio fits in the 3D game's RAM
static Proj P;
static int8_t wav[100000] __attribute__((aligned(32)));     // the tape-coloured sounds: 12 drum/bass voices + MS-29 S_RISER (WAV data for the ARM7)
static int8_t clean[20000] __attribute__((aligned(32)));    // one clean rendered sound while the tape deck colours it
static int8_t dirtpl[20000] __attribute__((aligned(32)));   // hot Tape Dirt copy of the sound being fired
static int wavoff[SY_N];
#define VINYL_N PHK_VINYL_N
#define VINYL_VOL 28
static int8_t vinylpcm[VINYL_N] __attribute__((aligned(32)));
static int vinyl_on;                                         // MS-29: looping vinyl texture bed on channel 15 (live switch)
static void vinyl_boot(void) { phk_vinyl_render(vinylpcm); DC_FlushRange(vinylpcm, sizeof vinylpcm); }
static void vinyl_start(void) { if (vinyl_on) snd_sample_ch(15, vinylpcm, VINYL_N, 0, SY_HZ, VINYL_VOL, 64, 1); else snd_stop(15); }
#define KW 128
#define BN 4200
static int8_t kw[20][KW] __attribute__((aligned(32)));      // 12 Crypt Keys voices + 8 Black Bass voices
static int8_t bone[12 * BN] __attribute__((aligned(32)));   // Bone Sampler: 12 one-shot found sounds

// ---------------------------------------------------------------- studio state
enum { V_PRESS, V_SEQ, V_PAD, V_808, V_MEL, V_SNG, V_MIX, V_FILES, V_TAPE, V_KEY, V_VOC, V_N };
static int view = V_SEQ, selrow, grv, editpat, playing, rec, step, acc, flash[8], msg_t, first_wrap;
static int chainpos, vstep = -1, vpat;
/* Real-time studio clock: the ARM7 counts real DS frames in the mailbox. The sequencer used to advance
 * once per rendered frame, so a slow 3D room made every song drag. seq_dt is the real frame time since
 * the last scan (60 Hz units), clamped so a long stall cannot fire a burst of missed steps. */
static u32 seq_last7;
static int seq_dt = 1, seq_started, last_make = V_SEQ, last_mix = V_MIX, last_live = V_KEY, mixpage, trkpage;
static int bass_decay = 2, mel_cb, melpage;                 // 808 decay (0 SHRT, 1 MID, 2 LONG); cowbell lock (0 off, 1 minor, 2 phrygian)
static int row_mute, row_solo;                              // MIX mute / solo bit masks (live switches, not stored in v4)
static int hook_sel;                                        // MS-29: MEL hook button cycles the 3 toolkit cowbell hooks (live switch)
static int roll_on, roll_left, roll_vel, roll_acc;
static int bass_idle = 1000, bass_last_hz, bass_slide_n, bass_slide_from, bass_slide_to;   // 808 slide (sample bass, row 7)
static char msg[48];
static u16 *fb, *subfb;
static int tSign, inited, leave_now;
static unsigned rngs = 0x1234567;
static int gx, gy, gdown, gheld;                            // pen: gdown = tap edge, gheld = pen still down, gx/gy = position
static int voc_play;                                          // vocal take playing on channel 10 (VOC tab)
static void room_draw(void);
static void transport(int on);
static void voc_leave(void);
#define SAMP_N 8000
#define INS_SMP 0x80
static void make_sample(int kind);
static short sbuf[SAMP_N];

static void say(const char *s) { strncpy(msg, s, 47); msg[47] = 0; msg_t = 150; }
static int rnd(void) { rngs ^= rngs << 13; rngs ^= rngs >> 17; rngs ^= rngs << 5; return rngs & 0x7fffffff; }
static int cur_pp(void) { int pp = P.songmode ? P.chain[chainpos] : editpat; if (pp >= MS_PATS) pp = 0; return pp; }
static int hit(int x, int y, int w, int h, int ax, int ay) { return ax >= x && ax < x + w && ay >= y && ay < y + h; }
static void bframe(int x, int y, int w, int h, u16 col)
{
    fill_rect(fb, x, y, x + w, y + 1, col); fill_rect(fb, x, y + h - 1, x + w, y + h, col);
    fill_rect(fb, x, y, x + 1, y + h, col); fill_rect(fb, x + w - 1, y, x + w, y + h, col);
}
// an on-screen button: draws itself and returns 1 on the frame the pen lands inside it
static int btn(int x, int y, int w, int h, const char *lab, int on)
{
    int inside = hit(x, y, w, h, gx, gy) && gheld;
    fill_rect(fb, x, y, x + w, y + h, on ? C_PURPH : inside ? C_CHAR2 : C_CHAR);
    bframe(x, y, w, h, on ? C_GOLD : C_PURP);
    draw_text_fit(fb, font_ui_bin, x + w / 2, y + (h - font_ui_bin[0]) / 2, lab, on ? C_GOLDH : C_SILV, w - 4);
    return gdown && hit(x, y, w, h, gx, gy);
}
static void note_name(int midi, char *o)
{
    static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (midi < 0) midi = 0;
    if (midi > 127) midi = 127;
    snprintf(o, 7, "%s%d", N[midi % 12], midi / 12 - 1);
}

static const uint8_t ROWPAN[8] = { 64, 64, 80, 40, 90, 100, 30, 64 };
// the four drum kits (same order and numbers as kit/nrsigil.js KIT_LIST); row 7 is always the bass
static const uint8_t KIT_SND[4][8] = {
    { S_KICK808,   S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_RIM,  S_BASS808 },
    { S_KICKPUNCH, S_SNARE2, S_CLAP, S_CHAT, S_OHAT, S_RIM,     S_PERC, S_BASS808 },
    { S_KICK808,   S_SNARE,  S_CLAP, S_METALHAT, S_OHAT, S_PERC, S_COWBELL, S_BASS808 },
    { S_KICKPUNCH, S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_PERC, S_BASS808 }
};
static const char *const KIT_NAME[MS_KITS] = { "GRAVEYARD", "CASSETTE", "NORTHSIDE", "CLUB" };
static const char *const KEY_NAME[12] = { "MINOR PIANO", "HAUNTED ORGAN", "CHOIR PAD", "COLD STRINGS", "DETUNED BELLS", "BLACK CANDLE", "CHAPEL CHOIR", "RADIO GHOST", "CHURCH ORGAN", "VINYL KEYS", "FOG PAD", "FUNK CLAV" };
static const char *const BASSV_NAME[8] = { "SUB 808", "BLACK BASS", "REVEREND DRONE", "CASSETTE WOBBLE", "NORTH SQUARE", "DISTORTED LOW", "SERPENT FUNK", "GRAVEYARD GROWL" };
static const char *const BONE_NAME[12] = { "CRACKLE", "RADIO", "CHOIR HIT", "BELL TOLL", "TAPE STOP", "DOOR CREAK", "WHISPER", "ORGAN STAB", "HORROR DRONE", "CANDLE HISS", "GHOST VOX", "CHAIN" };
static const char *const TAPE_NAMES[5] = { "CLEAN", "WARM", "WORN", "RADIO", "DEAD" };
static const char *const TAPE_DESC[5] = { "CLEAN HEAD - FULL RANGE", "WARM TAPE - SAT + CLIP (DRUMS)", "WORN TAPE - DULL AND HISSY", "RADIO DUB - THIN AND NOISY", "DEAD TAPE - 4-BIT GHOST" };

// ---------------------------------------------------------------- tracks: the same .msig files the music ROM writes
// fat:/MEMPHIS_SIGIL/PROJECTS/SONG_001..008.msig - a track saved in the Memphis Sigil ROM loads here, and the
// other way round. Without an SD card (no DLDI) the eight slots still work for this run in RAM.
#define MS_TRACKS 8
static uint8_t ramtrk[MS_TRACKS][MS_SIZE + 16];
static int ramlen[MS_TRACKS];
static char trkname[MS_TRACKS][16];
static int trkused[MS_TRACKS];
static int trkslot, sd_state;                               // sd_state: 0 untried, 1 SD works, -1 no SD
static int sd_ok(void)
{
    if (!sd_state) {
        dldiSetMode(DLDI_MODE_ARM9);
        sd_state = fatInitDefault() ? 1 : -1;
        if (sd_state > 0) { mkdir("fat:/MEMPHIS_SIGIL", 0777); mkdir("fat:/MEMPHIS_SIGIL/PROJECTS", 0777); }
    }
    return sd_state > 0;
}
static void trk_path(char *o, int n, const char *ext) { sprintf(o, "fat:/MEMPHIS_SIGIL/PROJECTS/SONG_%03d%s", n + 1, ext); }
static int trk_read(const char *p, Proj *t)
{
    FILE *f = fopen(p, "rb"); if (!f) return 9;
    static uint8_t b[MS_SIZE + 16]; int n = fread(b, 1, sizeof b, f); fclose(f); return ms_unpack(t, b, n);
}
static void trk_name(int i, const Proj *t) { trkused[i] = 1; snprintf(trkname[i], 16, "%.15s", t->name); }
static void trk_scan(void)
{
    for (int i = 0; i < MS_TRACKS; i++) {
        Proj t; trkused[i] = 0; trkname[i][0] = 0;
        if (sd_ok()) {
            char p[64]; trk_path(p, i, ".msig");
            if (!trk_read(p, &t)) { trk_name(i, &t); continue; }
            trk_path(p, i, ".bak");
            if (!trk_read(p, &t)) { trk_name(i, &t); continue; }
        }
        if (ramlen[i] && !ms_unpack(&t, ramtrk[i], ramlen[i])) trk_name(i, &t);
    }
}
static void trk_save(int n)
{
    static uint8_t b[MS_SIZE + 16];
    int len = ms_pack(&P, b);
    memcpy(ramtrk[n], b, len); ramlen[n] = len;
    trkused[n] = 1; snprintf(trkname[n], 16, "%.15s", P.name);
    if (!sd_ok()) { say("SAVED - THIS RUN ONLY"); return; }
    char p[64], tmp[64], bak[64]; trk_path(p, n, ".msig"); trk_path(tmp, n, ".tmp"); trk_path(bak, n, ".bak");
    FILE *f = fopen(tmp, "wb"); if (!f) { say("SD WRITE ERROR"); return; }
    int w = fwrite(b, 1, len, f); fclose(f);
    if (w != len) { remove(tmp); say("SD WRITE ERROR"); return; }
    Proj chk; if (trk_read(tmp, &chk)) { remove(tmp); say("VERIFY FAILED"); return; }   // check before replacing the good file
    remove(bak); rename(p, bak); if (rename(tmp, p)) { say("SD WRITE ERROR"); return; }
    say("SAVED TO SD");
}
static void after_load(void);
static void trk_load(int n)
{
    transport(0);
    Proj t; int ok = 0, p2, r, s;
    if (sd_ok()) {
        char p[64]; trk_path(p, n, ".msig");
        if (!trk_read(p, &t)) ok = 1;
        else { trk_path(p, n, ".bak"); if (!trk_read(p, &t)) ok = 1; }
    }
    if (!ok && ramlen[n] && !ms_unpack(&t, ramtrk[n], ramlen[n])) ok = 1;
    if (!ok) { say("NOTHING IN THAT SLOT"); return; }
    P = t; after_load();
    // the SEQ grid here shows 16 steps; a 32-step track from the music ROM keeps its first 16
    int longp = 0;
    for (p2 = 0; p2 < MS_PATS && !longp; p2++) {
        for (r = 0; r < 8 && !longp; r++) for (s = 16; s < 32; s++) if (P.pat[p2][r][s]) { longp = 1; break; }
        for (s = 16; s < 32; s++) if (P.mel[p2][s] != MS_MEL_REST && P.mel[p2][s] < MS_MEL) longp = 1;
    }
    say(longp ? "LOADED - 16 STEP VIEW" : "LOADED");
}
static void rename_track(void)
{
    char nm[16];
    strncpy(nm, P.name, 15); nm[15] = 0;
    if (keyboard(subfb, nm, 15, "TRACK NAME", room_draw)) {
        strncpy(P.name, nm, 15); P.name[15] = 0;
        say("TRACK RENAMED");
    }
}

// ---------------------------------------------------------------- gear: grit, keys, tape deck, Bass, melody, sequencer
static void apply_grit(int8_t *d, int n)
{
    if (!P.grit_mode) return;
    int prev = 0;
    for (int i = 0; i < n; i++) { int v = d[i]; if (!(i & 1)) prev = gear_grit_quant(v, P.grit_mode); d[i] = (int8_t)prev; }   // quantise + 11025 Hz sample-and-hold
}
static void keys_init(void)
{   keys_build(kw);
    for (int id = 0; id < 12; id++)
    {   SyRng q = { 0xB0E5u + id * 7919u }; uint32_t p1 = 0, p2 = 0; int lp = 0, px = 0, e = 32767; int8_t *o = bone + id * BN;
        for (int i = 0; i < BN; i++)
        {   int v = 0, nz = sy_noise(&q), fade = (BN - i) * 32767 / BN, rise = i * 32767 / BN, sw = i < BN / 2 ? rise * 2 : fade * 2; if (sw > 32767) sw = 32767;
            switch (id)
            {   case 0: v = (i % 53 == 0 || (nz & 255) < 3) ? ((nz >> 6) * 3) : (nz >> 9); v = (int)((int64_t)v * fade >> 15) * 2; break;
                case 1: lp += (nz - lp) >> 2; p1 += sy_inc(1000 << 8); v = (lp >> 1) + (sy_osc(p1) >> 4); v = (int)((int64_t)v * sw >> 15); break;
                case 2: p1 += sy_inc(220 << 8); p2 += sy_inc(223 << 8); v = (sy_osc(p1) + sy_osc(p2) + sy_osc(p1 * 2) / 2 + sy_osc(p2 * 3) / 3) / 2; v = (int)((int64_t)v * e >> 15); e = e * 32752 >> 15; break;
                case 3: p1 += sy_inc(262 << 8); p2 += sy_inc(655 << 8); v = (int)(((int64_t)sy_osc(p1) * 2 + sy_osc(p2)) * e >> 15) / 2; e = e * 32762 >> 15; break;
                case 4: p1 += sy_inc((int)((int64_t)fade * 300 >> 15) << 8) + 1; v = ((p1 >> 24) < 128 ? 12000 : -12000); v = (int)((int64_t)v * fade >> 15); break;
                case 5: p1 += sy_inc((90 + (sy_osc(i << 20) >> 11) + (i >> 7)) << 8); v = ((p1 >> 24) - 128) * 90; v += nz >> 5; v = (int)((int64_t)v * sw >> 15); break;
                case 6: { int hp = nz - px; px = nz; lp += (hp - lp) >> 1; v = (int)((int64_t)lp * sw >> 15); break; }
                case 7: p1 += sy_inc(196 << 8); p2 += sy_inc(294 << 8); v = ((p1 >> 31) ? 9000 : -9000) + ((p2 >> 31) ? 6000 : -6000); v = (int)((int64_t)v * e >> 15); e = e * 32700 >> 15; break;
                case 8: p1 += sy_inc(55 << 8); p2 += sy_inc(58 << 8); v = ((p1 >> 24) - 128) * 80 + ((p2 >> 24) - 128) * 80; v = (int)((int64_t)v * sw >> 15); break;
                case 9: { int hp = nz - px; px = nz; v = (int)((int64_t)hp * fade >> 15) >> 1; break; }
                case 10: p1 += sy_inc((330 + (sy_osc(i << 21) >> 10)) << 8); p2 += sy_inc(990 << 8); v = (sy_osc(p1) + sy_osc(p2) / 3 + (nz >> 4)); v = (int)((int64_t)v * sw >> 15); break;
                default: { int g = ((i >> 9) & 3) ? 0 : 1; if (g && (i & 511) == 0) e = 32767; p1 += sy_inc(2200 << 8); v = (int)(((int64_t)(nz >> 1) + sy_osc(p1)) * (g ? e : 0) >> 15); e = e * 32600 >> 15; break; }
            }
            o[i] = (int8_t)sy_sat(v >> 8);
        }
    }
    DC_FlushRange(kw, sizeof kw); DC_FlushRange(bone, sizeof bone);
}
// The drums and the Crypt Keys cycles are rendered once for the whole game: the Crypt Studio plays with them and
// so does the block's soundtrack (phonk.c), so the world has its music before the player finds the red door.
static void default_project(void);
static int booted;
void studio_boot(void)
{
    if (booted) return;
    booted = 1;
    sy_init();
    int off = 0;
    for (int i = 0; i < SY_N; i++) { wavoff[i] = off; off += (sy_render(i, wav + off) + 3) & ~3; }
    DC_FlushRange(wav, sizeof wav);
    keys_init();
    vinyl_boot();
    default_project(); grv = 0; view = V_SEQ; editpat = 0; selrow = 0; rec = 0; playing = 0;
}
static void keys_refresh(void)
{
    keys_init();
    if (P.grit_mode) { apply_grit((int8_t *)kw, sizeof kw); apply_grit(bone, sizeof bone); DC_FlushRange(kw, sizeof kw); DC_FlushRange(bone, sizeof bone); }
}
static void tape_apply(int fx)
{   // per tape mode: lowpass, quantise bits, drive (x16), soft-clip knee, hiss bits, wow/flutter depth (samples) and cycle speed
    static const uint8_t lp[5] = { 255, 150, 110, 70, 90 }, bits[5] = { 8, 8, 6, 5, 4 }, gain[5] = { 16, 22, 26, 18, 34 };
    static const uint8_t clip[5] = { 127, 92, 78, 70, 60 }, hiss[5] = { 0, 1, 2, 3, 4 }, wob[5] = { 0, 4, 10, 6, 26 };
    static const uint32_t wob_inc[5] = { 0, 780000u, 1170000u, 520000u, 1450000u };
    P.tape = (uint8_t)fx;
    for (int i = 0; i < SY_N; i++)
    {   int n = SY_LEN[i], y = 0; int8_t *d = wav + wavoff[i];
        sy_render(i, clean);                                     // clean render, then the tape deck colours it on the way into wav
        SyRng r = { 0x7A9E1234u + (uint32_t)i * 977u }; uint32_t ph = 0;
        for (int k = 0; k < n; k++)
        {   int pos = k; if (wob[fx]) { ph += wob_inc[fx]; pos += (int)((int64_t)sy_lut[ph >> 24] * wob[fx] >> 15); if (pos < 0) pos = 0; if (pos >= n) pos = n - 1; }
            int v = clean[pos]; v = (v * gain[fx]) >> 4;
            if (fx) { int t = clip[fx]; v = v > t ? t + (v - t) / 4 : v < -t ? -t + (v + t) / 4 : v; }   // soft-clip saturation
            y += ((v - y) * lp[fx]) >> 8; v = fx ? y : v;
            if (fx) v += sy_noise(&r) >> (15 - hiss[fx]);   // gentle tape hiss floor
            if (v > 127) v = 127; if (v < -128) v = -128;
            v &= ~((1 << (8 - bits[fx])) - 1); d[k] = (int8_t)v;
        }
    }
    apply_grit(wav, sizeof wav);
    DC_FlushRange(wav, sizeof wav);
    keys_refresh();
}
static void gear_refresh(void) { tape_apply(P.tape); }

static int key_hz(int m) { int s = m - 60, oct = 0; while (s >= 12) { s -= 12; oct++; } while (s < 0) { s += 12; oct--; } int hz = (33489 * SY_SEMI_Q8[s]) >> 8; return oct >= 0 ? hz << oct : hz >> -oct; }

// live instruments (KEYS tab): Crypt Keys, Black Bass and the Bone Sampler
static int kmode, kvoice[2], koct[2] = { 4, 2 }, keyhold = -1, bpitch;
static const uint8_t WKEY[8] = { 0, 2, 4, 5, 7, 9, 11, 12 }, BKEY_AT[5] = { 1, 2, 4, 5, 6 }, BKEY_SEMI[5] = { 1, 3, 6, 8, 10 };
static void bass_fire(int semis, int vel);
static void mel_fire(int m);
static int kenv_on, kenv_t, kenv_rel, kenv_perc, kenv_v;
static int bass_stop, mel_stop;
static void key_on(int semis)
{   int m = 12 * (koct[kmode] + 1) + semis, v = kmode ? 12 + kvoice[1] : kvoice[0]; kenv_on = 1; kenv_t = 0; kenv_rel = 0; kenv_v = 0;
    kenv_perc = kmode ? 1 : (kvoice[0] == 0 || kvoice[0] == 4 || kvoice[0] == 9 || kvoice[0] == 11);
    snd_sample_ch(8, kw[v], KW, 0, key_hz(m) * gear_speed_pct(P.screwed_speed) / 100, 15, 64, 1);
    if (rec && playing)
    {   int pp = cur_pp(), s = step; if (s < 0 || s >= MS_STEPS) return;
        if (kmode == 0) { int n = m - 12 * (P.meloct + 1); if (n >= 0 && n < MS_MEL) { P.mel[pp][s] = (uint8_t)n; P.melv = (uint8_t)kvoice[0]; } }   // KEYS -> melody
        else if (kmode == 1) { int n = m - P.bassnote; if (n >= 0 && n <= 12) { P.pat[pp][7][s] = 100; P.note[pp][s] = (uint8_t)n; } } }                    // BASS -> row 7
}
static void keys_env(void)
{
    int d = seq_dt > 0 ? seq_dt : 1;
    if (kenv_on) { kenv_t += d; int v = kenv_t < 5 ? kenv_t * 20 : 100; if (kenv_perc && kenv_t >= 5) { v = 100 - (kenv_t - 5) * 100 / 70; if (v < 0) v = 0; } kenv_v = v; snd_vol(8, v); }
    else if (kenv_rel > 0) { kenv_rel -= d; if (kenv_rel < 0) kenv_rel = 0; snd_vol(8, kenv_v * kenv_rel / 8); if (!kenv_rel) snd_stop(8); }
}
static void keys_stop(void) { if (keyhold >= 0) { kenv_on = 0; kenv_rel = 8; keyhold = -1; } }

static void bass_fire(int semis, int vel)
{
    int m = semis + SY_ROOT_MIDI; if (vel > 127) vel = 127; if (P.bassv >= 8) return;
    snd_sample_ch(7, kw[12 + P.bassv], KW, 0, key_hz(m) * gear_speed_pct(P.screwed_speed) / 100, vel, 64, 1);
    bass_stop = bass_decay == 0 ? 8 : bass_decay == 1 ? 14 : 21;
}
// the melody layer: one voice on channel 9, so it never steals the bass or the live keys; mel_cb = 808 cowbell scale lock
static void mel_fire(int m)
{
    int spd = gear_speed_pct(P.screwed_speed);
    if (mel_cb) { int hz = sy_rate(m - 60) * spd / 100; if (hz < 200) hz = 200; snd_sample_ch(9, wav + wavoff[S_COWBELL], SY_LEN[S_COWBELL] & ~3, 0, hz, 105, 74, 0); mel_stop = 34; return; }
    int v = P.melv > 11 ? 0 : P.melv; snd_sample_ch(9, kw[v], KW, 0, key_hz(m) * spd / 100, 105, 74, 1); mel_stop = 16;   // loop the 128-sample cycle until mel_stop stops it
}

// slapback echo + Tape Dirt sends (MIX tab): two repeats on channel 11, an overdriven copy of the sound on channel 12
typedef struct { uint8_t row, vel; int8_t semis; uint16_t frames; } Echo;
#define NECHO 32
static Echo echoes[NECHO];
static int necho;
static void echo_add(int row, int vel, int semis, int ticks)
{
    if (necho >= NECHO || vel < 1) return;
    Echo *e = &echoes[necho++]; e->row = (uint8_t)row; e->vel = (uint8_t)vel; e->semis = (int8_t)semis;
    int f = (ticks * 75 + P.bpm) / (2 * P.bpm); e->frames = (uint16_t)(f < 1 ? 1 : f);
}
static void echo_play(int row, int vel, int semis)
{
    int s = P.snd[row]; if (s & INS_SMP) return; if (s >= SY_N) s = 0;
    int hz = sy_rate(P.pitch[row] + semis) * gear_speed_pct(P.screwed_speed) / 100;
    snd_sample_ch(11, wav + wavoff[s], SY_LEN[s] & ~3, 0, hz, vel, ROWPAN[row], 0);    // channel 11 = slapback echo bus
}
static void dirt_send(int row, int s, int hz, int vol)
{
    int n = SY_LEN[s] & ~3; const int8_t *c = wav + wavoff[s];
    for (int k = 0; k < n; k++) { int v = c[k] * 2; v = v > 80 ? 80 + (v - 80) / 4 : v < -80 ? -80 + (v + 80) / 4 : v; dirtpl[k] = (int8_t)(v > 127 ? 127 : v < -128 ? -128 : v); }
    DC_FlushRange(dirtpl, (u32)n);
    snd_sample_ch(12, dirtpl, (u32)n, 0, hz, vol, ROWPAN[row], 0);                    // channel 12 = Tape Dirt aux send
}
/* MS-28: a recorded street sound (a death cry) as a song instrument. P.snd[row] = INS_SMP | sample kind;
 * recorded kinds are unlocked by holding R on a body; the sound is cached in samp_one (1 bar, tape pass). */
static int8_t samp_one[SAMP_N] __attribute__((aligned(32)));
static int samp_one_kind = -1;
static void sample_fire(int row, int kind, int v, int semis)
{
    if (kind <= 0 || kind >= EC_SAMPLE_N) return;
    if (samp_one_kind != kind) {
        TapeDsp d; tape_dsp_params(street_fear(street_district()), &d);
        unsigned st = 0x51F0E5u + (unsigned)kind * 7919u;
        make_sample(kind);
        tape_dsp_run(sbuf, SAMP_N, &d, &st);
        for (int i = 0; i < SAMP_N; i++) { int x = sbuf[i] >> 8; if (x > 127) x = 127; if (x < -128) x = -128; samp_one[i] = (int8_t)x; }
        DC_FlushRange(samp_one, SAMP_N);
        samp_one_kind = kind;
    }
    int hz = sy_rate(P.pitch[row] + semis) * 8000 / SY_HZ; if (hz < 500) hz = 500;
    hz = hz * gear_speed_pct(P.screwed_speed) / 100;
    snd_sample_ch(row, samp_one, SAMP_N & ~3, 0, hz, v, ROWPAN[row], 0);
    flash[row] = 10;
}
static const char *ins_short(int sv) { if (sv & INS_SMP) return econ_sample_short(sv & 0x7f); return SY_SHORT[sv >= 0 && sv < SY_N ? sv : 0]; }
static const char *ins_name(int sv) { if (sv & INS_SMP) return econ_sample_name(sv & 0x7f); return SY_NAME[sv >= 0 && sv < SY_N ? sv : 0]; }
static int ins_cycle(int cur, int dir)
{
    int list[SY_N + EC_SAMPLE_NDEATH], n = 0;
    for (int i = 0; i < SY_N; i++) list[n++] = i;
    for (int k = EC_SAMPLE_DEATH; k < EC_SAMPLE_N; k++) if (ec_recorded & (1 << k)) list[n++] = INS_SMP | k;
    int at = -1;
    for (int i = 0; i < n; i++) if (list[i] == cur) { at = i; break; }
    if (at < 0) { if (cur & INS_SMP) return dir > 0 ? list[0] : list[n - 1]; at = dir > 0 ? -1 : 0; }
    return list[(at + dir + n) % n];
}
static void fire(int row, int vel, int semis)
{
    if ((row_mute >> row) & 1) return; if (row_solo && !((row_solo >> row) & 1)) return;
    int v = vel * P.vol[row] / 127; if (v > 127) v = 127;
    int s = P.snd[row];
    if (s & INS_SMP) { sample_fire(row, s & 0x7f, v, semis); return; }   /* MS-28: the recorded street sample as a row */
    if (s >= SY_N) s = 0;
    int hz = sy_rate(P.pitch[row] + semis) * gear_speed_pct(P.screwed_speed) / 100;
    if (row == 7 && P.bassv < 8) { bass_fire(semis, v); flash[row] = 10; return; }
    if (row == 3) snd_stop(4);                                   // closed hat chokes the open hat
    snd_sample_ch(row, wav + wavoff[s], SY_LEN[s] & ~3, 0, hz, v, ROWPAN[row], 0);
    if (row == 7) {
        bass_stop = P.bassv < 8 ? 0 : bass_decay == 0 ? 10 : bass_decay == 1 ? 22 : 0;   // 808 decay
        if (P.bassv >= 8) {                                   // 808 slide: a new note close to the last one glides in
            bass_slide_n = 0;
            if (bass_last_hz && bass_idle < 44 && hz != bass_last_hz) { bass_slide_from = bass_last_hz; bass_slide_to = hz; bass_slide_n = 5; snd_pitch(7, bass_slide_from); }
            bass_last_hz = hz; bass_idle = 0;
        }
    }
    int d = gear_send_dirt(P.row_fx_send[row]), e = gear_send_echo(P.row_fx_send[row]);
    if (d) dirt_send(row, s, hz, (v * d + 9) / 18);
    if (e) { echo_add(row, (v * e + 9) / 18, semis, 19); echo_add(row, (v * e + 18) / 36, semis, 37); }   // slapback: two repeats
    flash[row] = 10;
}
static void trig_step(int pp, int st)
{
    for (int r = 0; r < 8; r++) { int v = P.pat[pp][r][st]; if (v) fire(r, v, r == 7 ? P.note[pp][st] + (P.bassnote - SY_ROOT_MIDI) : 0); }
    { int m = P.mel[pp][st]; if (m != MS_MEL_REST && m < MS_MEL) mel_fire(12 * (P.meloct + 1) + m); }   // the melody layer, channel 9
}
static void clock_reset(void)
{
    Mailbox *mb = MAILBOX;
    seq_last7 = mb->magic == MB_MAGIC_ARM7 ? mb->frame7 : 0;
    seq_started = mb->magic == MB_MAGIC_ARM7;
    seq_dt = 1;
}
static void clock_poll(void)
{
    Mailbox *mb = MAILBOX;
    if (mb->magic != MB_MAGIC_ARM7) { seq_dt = 1; return; }
    u32 now = mb->frame7;
    if (!seq_started) { seq_last7 = now; seq_started = 1; seq_dt = 0; return; }
    u32 d = now - seq_last7;
    seq_last7 = now;
    if (d > 4) d = 4;                 /* a pause or screen change must not fire a burst of missed steps */
    seq_dt = (int)d;
}
static void env_tick(void)
{
    int d = seq_dt > 0 ? seq_dt : 1;
    if (bass_stop > 0) { bass_stop -= d; if (bass_stop <= 0) { bass_stop = 0; snd_stop(7); } }
    if (mel_stop > 0) { mel_stop -= d; if (mel_stop <= 0) { mel_stop = 0; snd_stop(9); } }
}
static void transport(int on)
{
    if (on) { step = gear_steps(P.grid_mode) - 1; acc = 0; chainpos = 0; first_wrap = 1; roll_left = 0; necho = 0; vstep = -1; playing = 1; bass_idle = 1000; bass_last_hz = 0; bass_slide_n = 0; clock_reset(); vinyl_start(); }
    else { playing = 0; for (int c = 0; c < 16; c++) snd_stop(c); keyhold = -1; kenv_on = 0; kenv_rel = 0; roll_left = 0; necho = 0; vstep = -1; voc_play = 0; bass_stop = 0; mel_stop = 0; bass_idle = 1000; bass_last_hz = 0; bass_slide_n = 0; }
}
// real-time clock: tempo is 900/bpm real 60 Hz frames per 16th, 1200/bpm in the 12-step triplet grid.
// The phrase follows DS frame time, not the render rate, so 30/45/60 fps all give the same tempo.
static void seq_frame(void)
{
    clock_poll();
    int dt = seq_dt; if (dt <= 0) return;
    if (bass_idle < 1000) { bass_idle += dt; if (bass_idle > 1000) bass_idle = 1000; }
    for (int k = 0; k < dt && bass_slide_n > 0; k++) { bass_slide_n--; snd_pitch(7, bass_slide_from + (bass_slide_to - bass_slide_from) * (5 - bass_slide_n) / 5); }   // 808 pitch glide
    for (int i = 0; i < necho; ) {
        if (echoes[i].frames <= dt) { echo_play(echoes[i].row, echoes[i].vel, echoes[i].semis); echoes[i] = echoes[--necho]; }
        else { echoes[i].frames -= (uint16_t)dt; i++; }
    }
    if (roll_left > 0) {
        int gap = P.grid_mode ? 600 : 450;
        roll_acc += P.bpm * dt;
        while (roll_left > 0 && roll_acc >= gap) { roll_acc -= gap; fire(3, roll_vel * 3 / 4, 0); roll_left--; }
    }
    if (!playing) return;
    acc += P.bpm * dt;
    int ns = gear_steps(P.grid_mode);
    for (int guard = 0; guard < 4; guard++) {
        int sw = P.grid_mode ? 0 : P.swing * 900 / 24;
        int need = (P.grid_mode ? 1200 : 900) + ((step & 1) ? -sw : sw);
        if (acc < need) break;
        acc -= need;
        if (++step >= ns) { step = 0; if (P.songmode && P.chainlen) { if (!first_wrap) { if (++chainpos >= P.chainlen) chainpos = 0; } } first_wrap = 0; }
        if (chainpos >= P.chainlen) chainpos = 0;
        int pp = cur_pp();
        vstep = step; vpat = pp;
        trig_step(pp, step);
        if (roll_on && P.pat[pp][3][step]) { roll_left = 3; roll_vel = P.pat[pp][3][step]; roll_acc = 0; }
    }
    if (acc > 1800) acc = 1800;       /* keep a long hitch from skipping a whole bar next scan */
}

// ---------------------------------------------------------------- drums info / project defaults
static void kit_apply(int k) { if (k < 0 || k >= MS_KITS) k = 0; P.kit = (uint8_t)k; for (int r = 0; r < 8; r++) P.snd[r] = KIT_SND[k][r]; }
static void set_bpm(int b) { if (b < 40) b = 40; if (b > 240) b = 240; P.bpm = (uint16_t)b; }

// The default project is a Memphis phonk starter (150 BPM, half-time backbeat on step 8, worn tape, pitched 808
// cowbell hook on the melody layer, 808 sample bass with slides). It is the track the street radio plays first,
// so the block sounds like phonk before the player touches a pad. Patterns C-E start as M01 grooves.
static void default_project(void)
{
    memset(&P, 0, sizeof P);
    strcpy(P.name, "NORTH PHONK 97");
    P.bpm = 150; P.swing = 2; P.master = 112; P.npat = MS_PATS; P.chainlen = 4; P.chain[0] = 0; P.chain[1] = 1; P.chain[2] = 0; P.chain[3] = 1; P.songmode = 0;
    P.bassnote = 33; P.bassv = 0xFF; P.tape = 2; P.kit = 0; P.melv = 0; P.meloct = 4;
    memset(P.mel, MS_MEL_REST, sizeof P.mel);
    P.vocal_slot = 255; P.vocal_rate_mode = 0; P.vocal_trim_start = 0; P.vocal_trim_end = 600; P.vocal_pitch = 0; P.vocal_flags = 0;
    P.grid_mode = 0; P.grit_mode = 1; P.screwed_speed = 0; memset(P.row_fx_send, 0, sizeof P.row_fx_send);
    bass_decay = 2; mel_cb = 1; roll_on = 0; row_mute = 0; row_solo = 0; melpage = 0; vinyl_on = 0; hook_sel = 0;
    kit_apply(0);
    for (int r = 0; r < 8; r++) { P.vol[r] = 100; P.pitch[r] = 0; }
    P.vol[0] = 118; P.vol[3] = 82; P.vol[5] = 70; P.vol[7] = 115;
    {   // pitched 808 cowbell hook, A bar and B answer (semitones above C4, 255 = rest)
        static const uint8_t melA[16] = { 12,255,255,19, 255,255,17,255, 16,255,255,12, 255,255,14,255 };
        static const uint8_t melB[16] = { 12,255,255,19, 255,255,21,255, 19,255,17,16, 255,255,12,255 };
        for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) P.mel[p][s] = p ? melB[s] : melA[s]; }
    static const uint8_t kA[16] = { 1,0,0,0, 0,0,1,0, 0,0,0,1, 0,0,1,0 }, kB[16] = { 1,0,0,1, 0,0,1,0, 0,0,0,1, 0,0,1,0 };
    static const uint8_t hat16[16] = { 88,32,54,32, 78,32,54,32, 84,32,54,32, 78,32,56,0 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) {
        const uint8_t *k = p ? kB : kA; if (k[s]) P.pat[p][0][s] = s == 0 ? 127 : s == 6 ? 100 : 86;
        if (s == 8) { P.pat[p][1][s] = 118; P.pat[p][2][s] = 92; }        // half-time snare + clap
        P.pat[p][3][s] = hat16[s];
        if (s == 14) P.pat[p][4][s] = 86;
        if (s == 11) P.pat[p][6][s] = p ? 66 : 70;
        if (s == 15 && p) P.pat[p][6][s] = 58;
    }
    static const uint8_t bsA[16] = { 1,0,0,0, 0,0,1,0, 0,0,1,0, 0,0,1,0 }, bsB[16] = { 1,0,0,0, 1,0,0,1, 0,0,1,0, 1,0,1,0 };
    static const int8_t bnA[16] = { 0,0,0,0, 0,0,0,0, 0,0,3,0, 0,0,0,0 }, bnB[16] = { 0,0,0,0, 0,0,0,3, 0,0,5,0, 3,0,0,0 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) if ((p ? bsB : bsA)[s]) { P.pat[p][7][s] = s == 0 ? 118 : 104; P.note[p][s] = (uint8_t)((p ? bnB : bnA)[s]); }
    for (int p = 2; p < MS_PATS; p++) for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++) P.pat[p][r][s] = GRV[(p * 7 + 1) % GRV_N][r][s];
    for (int s = 0; s < 16; s++) P.pat[2][7][s] = 0;
    for (int p = 3; p < MS_PATS; p++) for (int s = 0; s < 16; s++) P.pat[p][7][s] = 0;
    tape_apply(2);
}

// ---------------------------------------------------------------- the eight tape beats and the PRESS desk (MS-21/22/24)
// Beat 0 is the free NORTH PHONK 97 beat. Beat 1..8 are the eight masters: the producer who guards a tape
// goes down, his last verse is recorded on the street, and that tape's beat opens here (econ.c: ec_masters).
static int press_spd = 100, press_hiss = 10, press_loop = 1, press_beat = 0;
static const char *const BEAT_NAME[9] = { "NORTH PHONK 97", "WORLD OF A PSYCHO", "GOIN UNDERCOVER", "RETURN OF PSYCHO", "WANTED D.O.A.", "THE SINGLE", "LIVIN IN A CASKET", "19 TINI 5", "NIGGAZ OF DESTRUCTION" };
static const char *const BEAT_SHORT[9] = { "N.PHONK 97", "MANIAC", "RAMSEY", "PSYCHO", "TEN", "GRIMM", "HOH", "TINI", "N.O.D." };
static int beat_unlocked(int id) { return id == 0 || (id >= 1 && id <= 8 && (ec_masters & (1 << (id - 1))) != 0); }
static void beat_load(int id)
{
    if (id < 0) id = 0; if (id > 8) id = 8;
    static const uint16_t BPM[9] = { 150, 146, 138, 142, 132, 158, 144, 136, 140 };
    static const uint8_t KIT[9] = { 0, 1, 2, 3, 1, 0, 2, 1, 3 };
    static const uint8_t TAPE[9] = { 2, 4, 1, 3, 2, 4, 1, 2, 0 };
    static const uint8_t GR[9] = { 0, 3, 5, 7, 2, 6, 4, 8, 1 };
    static const int8_t TR[9] = { 0, 0, 3, 5, 7, -2, 0, -5, -3 };
    /* only the pattern/groove slots and the tempo/kit/tape change: the player's mix and chain stay */
    P.bpm = BPM[id]; kit_apply(KIT[id]); P.tape = TAPE[id];
    strncpy(P.name, BEAT_NAME[id], 15); P.name[15] = 0;
    for (int p = 0; p < 2; p++)
        for (int r = 0; r < 7; r++) for (int s = 0; s < 16; s++)
            P.pat[p][r][s] = GRV[(GR[id] + p) % GRV_N][r][s];
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) {
        int m = P.mel[p][s];
        if (m != MS_MEL_REST && m < MS_MEL) {
            int q = m + TR[id]; if (q < 0) q += 12; if (q >= MS_MEL) q -= 12;
            P.mel[p][s] = (uint8_t)q;
        }
    }
    for (int p = 2; p < MS_PATS; p++) for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++)
        P.pat[p][r][s] = GRV[(p * 5 + id + 1) % GRV_N][r][s];
    for (int p = 2; p < MS_PATS; p++) for (int s = 0; s < 16; s++) P.pat[p][7][s] = 0;
    tape_apply(P.tape);
}

// the recorded street sample is a real 1 s sound: made per kind, then crushed and warped by the tape chain.
#define SAMP_N 8000
#define SAMP_MAXBARS 7
static int8_t samp_pcm[SAMP_N * SAMP_MAXBARS] __attribute__((aligned(32)));   /* LOOP 1..7 bars of the sample */
static void make_sample(int kind)
{
    if (kind >= EC_SAMPLE_DEATH && kind < EC_SAMPLE_N) {   /* MS-28: the 8 death sounds are the street samples now */
        dsfx_render(kind - EC_SAMPLE_DEATH, (int16_t *)sbuf, SAMP_N);
        return;
    }
    unsigned s = 0x13579BDFu + (unsigned)(kind + 1) * 2654435761u; float ph = 0;
    for (int i = 0; i < SAMP_N; i++) {
        unsigned r = s = s * 1664525u + 1013904223u; int nz = (int)(r >> 19) - 4096;
        float t = (float)i / 8000.0f; int v = 0;
        switch (kind) {
        case EC_SAMPLE_VERSE: ph += 6.2831853f * 95.0f / 8000.0f; v = (int)(sinf(ph) * 9000 + sinf(ph * 2.0f) * 4500) + nz; break;
        case EC_SAMPLE_TRAIN: v = (int)((0.5f + 0.5f * sinf(t * 6.2831853f * 2.2f)) * 11000) + (int)(sinf(t * 6.2831853f * 48.0f) * 3000) + nz / 2; break;
        case EC_SAMPLE_SIREN: { float f = 600.0f + 260.0f * sinf(t * 6.2831853f * 1.3f); ph += 6.2831853f * f / 8000.0f; v = (int)(sinf(ph) * 10000); } break;
        case EC_SAMPLE_RAIN: v = nz * 6; break;
        case EC_SAMPLE_CANDLE: v = (int)(sinf(t * 6.2831853f * 120.0f) * 3200) + ((r & 255) < 7 ? nz * 9 : nz / 2); break;
        case EC_SAMPLE_PYRAMID: v = (int)(sinf(t * 6.2831853f * 62.0f) * 8000 + sinf(t * 6.2831853f * 124.5f) * 3600) + nz / 2; break;
        default: v = ((i < 300 ? nz * 5 : nz / 2)) + (int)(sinf(t * 6.2831853f * 1800.0f) * sinf(t * 6.2831853f * 40.0f) * 5000); break;
        }
        if (v > 30000) v = 30000; if (v < -30000) v = -30000;
        sbuf[i] = (short)v;
    }
}
static void press_play_sample(void)
{
    if (ec_sample_val <= 0) return;
    int fear = street_fear(street_district());
    TapeDsp d; tape_dsp_params(fear, &d);
    d.hiss = press_hiss; if (d.hiss < 0) d.hiss = 0; if (d.hiss > 100) d.hiss = 100;
    int bars = press_loop; if (bars < 1) bars = 1; if (bars > SAMP_MAXBARS) bars = SAMP_MAXBARS;
    for (int b = 0; b < bars; b++) {                 /* LOOP bars: each bar gets its own tape pass, so hiss and wobble move */
        make_sample(ec_sample_kind);
        unsigned st = 0x1234567u + (unsigned)frame + (unsigned)b * 7919u;
        tape_dsp_run(sbuf, SAMP_N, &d, &st);
        for (int i = 0; i < SAMP_N; i++) { int v = sbuf[i] >> 8; if (v > 127) v = 127; if (v < -128) v = -128; samp_pcm[b * SAMP_N + i] = (int8_t)v; }
    }
    u32 bytes = (u32)(bars * SAMP_N) & ~3u;
    DC_FlushRange(samp_pcm, bytes);
    snd_sample_ch(13, samp_pcm, bytes, 0, 8000 * press_spd / 100, 112, 64, 0);
}
static void draw_press(void)
{
    char b[48];
    int dist = street_district(); if (dist < 0 || dist >= EC_DIST) dist = 0;
    draw_text(fb, font_ui_bin, 4, 19, "TAPE PRESS", C_GOLD);
    draw_text(fb, font_ui_bin, 176, 19, "FEAR", C_SILV);
    for (int i = 0; i < 5; i++) { int on = i < ec_fear[dist]; fill_rect(fb, 204 + i * 9, 21, 211 + i * 9, 28, on ? C_GOLDH : C_CHAR2); }
    fill_rect(fb, 4, 32, 124, 82, C_CHAR); bframe(4, 32, 120, 50, C_PURP);
    draw_text(fb, font_ui_bin, 8, 35, "SAMPLE", C_GOLD);
    if (ec_sample_val > 0) {
        draw_text_fit(fb, font_ui_bin, 66, 47, econ_sample_name(ec_sample_kind), C_WHITE, 114);
        sprintf(b, "VALUE x%d", ec_sample_val); draw_text(fb, font_ui_bin, 8, 61, b, C_GOLDH);
    } else draw_text_fit(fb, font_ui_bin, 64, 56, "NONE - HOLD R ON A BODY", C_SILV, 112);
    fill_rect(fb, 130, 32, 252, 82, C_CHAR); bframe(130, 32, 122, 50, C_PURP);
    draw_text(fb, font_ui_bin, 134, 35, "STOCK", C_GOLD);
    sprintf(b, "PLAIN %d", ec_plain); draw_text(fb, font_ui_bin, 134, 47, b, C_SILV);
    sprintf(b, "CURSED %d", ec_cursed); draw_text(fb, font_ui_bin, 134, 58, b, C_GOLDH);
    sprintf(b, "MASTERS %d/8", econ_masters_count()); draw_text(fb, font_ui_bin, 246 - text_width(font_ui_bin, b), 70, b, C_SILV);
    if (btn(4, 86, 32, 16, "SPD-", 0)) { press_spd -= 15; if (press_spd < 75) press_spd = 75; }
    sprintf(b, "%d.%02dx", press_spd / 100, press_spd % 100); draw_text_c(fb, font_ui_bin, 62, 87, b, C_GOLDH);
    { int top = econ_has(EC_GEAR_4TRACK) ? 200 : 150;   /* 4-TRACK opens the top speed up to 2.0x */
      if (btn(92, 86, 32, 16, "SPD+", 0)) { press_spd += 15; if (press_spd > top) press_spd = top; } }
    int maxloop = econ_has(EC_GEAR_DRUMBOX) ? 7 : 4;
    if (btn(134, 86, 36, 16, "LOOP-", 0)) { press_loop--; if (press_loop < 1) press_loop = maxloop; }
    sprintf(b, "%d BAR%s", press_loop, press_loop > 1 ? "S" : ""); draw_text_c(fb, font_ui_bin, 194, 87, b, C_GOLDH);
    if (btn(224, 86, 28, 16, "LOOP+", 0)) { press_loop++; if (press_loop > maxloop) press_loop = 1; }
    if (btn(4, 106, 30, 16, "HISS-", 0)) { press_hiss -= 10; if (press_hiss < 0) press_hiss = 0; }
    sprintf(b, "%d%%", press_hiss); draw_text_c(fb, font_ui_bin, 52, 107, b, C_GOLDH);
    if (btn(70, 106, 30, 16, "HISS+", 0)) { press_hiss += 10; if (press_hiss > 100) press_hiss = 100; }
    if (btn(108, 106, 20, 16, "<", 0)) { press_beat = (press_beat + 8) % 9; if (beat_unlocked(press_beat)) { transport(playing); beat_load(press_beat); } else say("MASTER LOCKED"); }
    if (btn(224, 106, 28, 16, ">", 0)) { press_beat = (press_beat + 1) % 9; if (beat_unlocked(press_beat)) { transport(playing); beat_load(press_beat); } else say("MASTER LOCKED"); }
    if (beat_unlocked(press_beat)) { sprintf(b, "%d %s", press_beat + 1, BEAT_SHORT[press_beat]); draw_text_fit(fb, font_ui_bin, 176, 114, b, C_GOLDH, 84); }
    else { sprintf(b, "LOCK %d", press_beat); draw_text_fit(fb, font_ui_bin, 176, 114, b, C_SILV, 84); }
    if (btn(4, 128, 62, 18, "TEST", playing)) { press_play_sample(); if (!playing) transport(1); say("TEST"); }
    if (btn(70, 128, 62, 18, "STOP", !playing)) { transport(0); snd_stop(13); }
    if (btn(4, 150, 60, 18, "PRESS DUB", 0)) {
        int v = econ_press_sample();
        if (v > 0) { sfx(SFX_TAPE); say("CURSED DUB PRESSED"); game_save(); } else { sfx(SFX_BELL); say("NO SAMPLE - HOLD R ON A BODY"); }
    }
    if (btn(68, 150, 62, 18, "PLAIN DUB", 0)) { econ_press_plain(); sfx(SFX_TAPE); say("PLAIN DUB PRESSED"); game_save(); }
    draw_text_fit(fb, font_ui_bin, 194, 152, econ_has(EC_GEAR_DUP) ? "DUP 2 A PRESS" : "SELL AT CORNERS", C_SILV, 118);
    draw_text_fit(fb, font_ui_bin, 194, 165, econ_has(EC_GEAR_DRUMBOX) ? "7 LOOPS" : "4 LOOPS", C_SILV, 118);
    if (msg_t <= 0) draw_text_fit(fb, font_ui_bin, 128, 172, "MAKE THE BEAT IN SEQ/PAD/MEL, THEN PRESS", C_CHAR2, 248);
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
static void after_load(void)
{
    if (P.tape > 4) P.tape = 0;
    if (P.bassv > 7 && P.bassv != 0xFF) P.bassv = 0xFF;
    if (P.kit >= MS_KITS) P.kit = 0;
    if (P.melv > 11) P.melv = 0;
    if (P.meloct < 2 || P.meloct > 5) P.meloct = 4;
    if (P.vocal_slot != 255 && P.vocal_slot > 1) P.vocal_slot = 255;
    if (P.vocal_rate_mode >= VOC_RATES) P.vocal_rate_mode = 0;
    if (P.vocal_trim_start > 600) P.vocal_trim_start = 600;
    if (P.vocal_trim_end > 600) P.vocal_trim_end = 600;
    if (P.vocal_trim_end < P.vocal_trim_start) P.vocal_trim_end = P.vocal_trim_start;
    if (P.vocal_pitch < -12) P.vocal_pitch = -12; if (P.vocal_pitch > 12) P.vocal_pitch = 12;
    P.vocal_flags &= 0x1F;
    if (P.grid_mode > 1) P.grid_mode = 0; if (P.grit_mode > 2) P.grit_mode = 0; if (P.screwed_speed > 2) P.screwed_speed = 0;
    if (P.chainlen < 1) P.chainlen = 1; if (P.chainlen > 16) P.chainlen = 16;
    for (int i = 0; i < 16; i++) if (P.chain[i] >= MS_PATS) P.chain[i] = 0;
    for (int r = 0; r < 8; r++) {                 /* row sound: 0..12 synth (12 = MS-29 riser), or INS_SMP|kind for a recorded sample */
        int sv = P.snd[r];
        if (sv & INS_SMP) { int k = sv & 0x7f; if (k <= 0 || k >= EC_SAMPLE_N) P.snd[r] = 0; }
        else if (sv >= SY_N) P.snd[r] = 0;
    }
    if (P.npat == 0 || P.npat > MS_PATS) P.npat = MS_PATS;
    int m = P.master; if (m > 127) m = 127;
    snd_master(m);
    gear_refresh();
}

// MS-29: load the Phonk Producer Toolkit template (SNG "PHONK 132" button). The live switches follow the pack:
// WARM tape, C phrygian cowbell lock, LONG 808 decay and the vinyl texture bed on.
static void phonk_house_load(void)
{
    int was = playing;
    transport(0);
    phk_build(&P);
    vinyl_on = 1; mel_cb = 2; bass_decay = 2; roll_on = 0; row_mute = 0; row_solo = 0; hook_sel = 0; editpat = 0; melpage = 0;
    snd_master(P.master);
    tape_apply(P.tape);
    if (was) transport(1);
    say("PHONK HOUSE 132 LOADED");
}

// ---------------------------------------------------------------- VOC: DS mic vocal take (polled ARM7 mic capture, 4-bit IMA-ADPCM, channel 10 playback)
// A take is six seconds at most (48,000 samples at 8 kHz); the encoded take is 516 bytes per 1024 samples.
#define VO_RING 2048
#define VOC_SECONDS 6
#define VC_MAXSAMP 48000
#define VC_MAXBYTES 25000
static int8_t voc_ring[VO_RING] __attribute__((aligned(32)));
static uint8_t voc_buf[VC_MAXBYTES + 256] __attribute__((aligned(32)));
static uint8_t voc_ram[VC_MAXBYTES + 256];                    // RAM copy of take 1 (the run's own save)
static int8_t voc_pcm[VC_MAXSAMP + 64] __attribute__((aligned(32)));
typedef struct { uint8_t used, rate_mode; int8_t pitch; uint8_t flags; uint32_t nblocks, samples, crc; } VocSlot;
static VocSlot vslot[2];
static int voc_slot, voc_ram_slot = -1, voc_rec, voc_len, voc_wait, voc_playf;
static uint32_t voc_samp, voc_rd, voc_limit;
static VocEnc venc;
static uint8_t voc_hist[64];
static char voc_msg[40] = "HOLD REC AND SPEAK";
static void voc_pump_frame(void);
static void vsay(const char *s) { strncpy(voc_msg, s, 39); voc_msg[39] = 0; }
static void voc_path(char *o, int s) { sprintf(o, "fat:/MEMPHIS_SIGIL/PROJECTS/TAKE_%d.voc", s + 1); }
static int voc_hz(int mode, int pitch)
{
    if (mode < 0 || mode >= VOC_RATES) mode = 0;
    int hz = VOC_RATE[mode], s = pitch, oct = 0;
    if (s < -12) s = -12; else if (s > 12) s = 12;
    while (s >= 12) { s -= 12; oct++; }
    while (s < 0) { s += 12; oct--; }
    int r = (hz * SY_SEMI_Q8[s]) >> 8;
    return oct >= 0 ? r << oct : r >> -oct;
}
static void voc_play_toggle(void)
{
    if (voc_play) { snd_stop(10); voc_play = 0; return; }
    if (voc_len <= 0) { vsay("NOTHING RECORDED"); return; }
    int n = voc_decode(voc_buf, voc_len, voc_pcm, VC_MAXSAMP);
    if (voc_samp && (u32)n > voc_samp) n = (int)voc_samp;
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0; int rate = VOC_RATE[mode];
    int a = ((int)P.vocal_trim_start * rate / 10) & ~3, e = (int)P.vocal_trim_end * rate / 10;
    if (e > n || P.vocal_trim_end >= 600) e = n;
    e &= ~3;
    if (a >= e) { vsay("TRIM RANGE EMPTY"); return; }
    int count = e - a; int8_t *p = voc_pcm + a;
    if (P.vocal_flags & 1) for (int i = 0; i < count / 2; i++) { int8_t t = p[i]; p[i] = p[count - 1 - i]; p[count - 1 - i] = t; }
    apply_grit(p, count);
    DC_FlushRange(p, (u32)count);
    int hz = voc_hz(P.vocal_rate_mode, P.vocal_pitch);
    if (P.screwed_speed == 1) hz = hz * 85 / 100; else if (P.screwed_speed == 2) hz = hz * 75 / 100;
    if (count < 4) { vsay("TAKE TOO SHORT"); return; }
    snd_sample_ch(10, p, (u32)count, 0, hz, 120, 64, 0);
    voc_play = 1; voc_playf = (int)((u32)count * 60u / (u32)(hz > 0 ? hz : 1)) + 2;
}
static void voc_take_finish(const char *m)
{
    voc_len = voc_enc_finish(&venc); if (voc_len < 0) voc_len = venc.len;
    voc_samp = venc.nsamples;
    if (voc_samp == 0 || voc_len <= 0) { voc_len = 0; voc_samp = 0; vsay("NO MIC INPUT"); return; }
    if (m) { vsay(m); return; }
    int rate = VOC_RATE[P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0];
    char b[32]; sprintf(b, "TAKE %d.%d S", (int)(voc_samp / (u32)rate), (int)(voc_samp % (u32)rate) * 10 / rate); vsay(b);
}
static void voc_rec_begin(void)
{
    if (voc_play) { snd_stop(10); voc_play = 0; }
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0; int rate = VOC_RATE[mode];
    voc_len = 0; voc_samp = 0; voc_rd = 0; voc_wait = 0; memset(voc_hist, 0, sizeof voc_hist);
    voc_limit = (u32)rate * VOC_SECONDS; if (voc_limit > VC_MAXSAMP) voc_limit = VC_MAXSAMP;
    voc_enc_init(&venc, voc_buf, VC_MAXBYTES);
    snd_mic_start(voc_ring, VO_RING, rate);
    voc_rec = 1; vsay("RECORDING - TAP REC TO STOP");
}
static void voc_rec_end(void)
{
    if (!voc_rec) return;
    voc_pump_frame();
    if (!voc_rec) return;
    snd_mic_stop(); voc_rec = 0; voc_take_finish(NULL);
}
static void voc_pump_frame(void)
{
    if (voc_play) { voc_playf -= seq_dt > 0 ? seq_dt : 1; if (voc_playf <= 0) voc_play = 0; }
    if (!voc_rec) return;
    if (!snd_mic_state()) { if (++voc_wait > 30) { voc_rec = 0; snd_mic_stop(); vsay("NO MIC INPUT"); } return; }
    voc_wait = 0;
    DC_InvalidateRange(voc_ring, sizeof voc_ring);
    u32 cnt = snd_mic_count();
    while (voc_rd != cnt)
    {   int8_t s = voc_ring[voc_rd & (VO_RING - 1)]; voc_rd++;
        int a = s < 0 ? -s : s;
        int bin = (int)(venc.nsamples * 64u / (voc_limit ? voc_limit : 1)); if (bin > 63) bin = 63;
        if ((u32)a > voc_hist[bin]) voc_hist[bin] = (uint8_t)a;
        if (!venc.overflow) voc_enc_feed(&venc, &s, 1);
        if (venc.overflow) break;
    }
    if (venc.nsamples >= voc_limit || venc.overflow) { snd_mic_stop(); voc_rec = 0; voc_take_finish(venc.overflow ? "TAKE FULL" : "TAKE COMPLETE"); }
}
static void voc_leave(void)
{
    if (voc_rec) voc_rec_end();
    if (voc_play) { snd_stop(10); voc_play = 0; }
}
// slot save: 0 saved to SD, 1 saved to RAM only (no SD), 2 nothing recorded, 4 take 2 needs an SD card, 5 SD write error
static int voc_store_save(int s)
{
    if (voc_len <= 0 || s < 0 || s > 1) return 2;
    vslot[s].used = 1; vslot[s].rate_mode = P.vocal_rate_mode; vslot[s].pitch = P.vocal_pitch; vslot[s].flags = P.vocal_flags;
    vslot[s].nblocks = (uint32_t)(voc_len / VOC_BBYTES); vslot[s].samples = voc_samp; vslot[s].crc = ms_crc(voc_buf, voc_len);
    P.vocal_slot = (uint8_t)s;
    int inram = 0;
    if (s == 0) { memcpy(voc_ram, voc_buf, (size_t)voc_len); voc_ram_slot = 0; inram = 1; }
    if (!sd_ok()) return inram ? 1 : 4;
    char p[64], tmp[64]; voc_path(p, s); sprintf(tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "wb"); if (!f) return 5;
    uint8_t h[16]; memcpy(h, "VOC1", 4); h[4] = P.vocal_rate_mode; h[5] = (uint8_t)P.vocal_pitch; h[6] = P.vocal_flags; h[7] = 0;
    for (int i = 0; i < 4; i++) { h[8 + i] = (uint8_t)(vslot[s].nblocks >> (8 * i)); h[12 + i] = (uint8_t)(vslot[s].samples >> (8 * i)); }
    uint8_t cb[4]; for (int i = 0; i < 4; i++) cb[i] = (uint8_t)(vslot[s].crc >> (8 * i));
    int ok = fwrite(h, 1, 16, f) == 16 && fwrite(voc_buf, 1, (size_t)voc_len, f) == (size_t)voc_len && fwrite(cb, 1, 4, f) == 4;
    fclose(f);
    if (!ok) { remove(tmp); return 5; }
    remove(p); if (rename(tmp, p)) return 5;
    return 0;
}
// slot load: 0 loaded, 1 empty, 2 bad crc
static int voc_store_load(int s)
{
    if (s < 0 || s > 1) return 1;
    char p[64]; voc_path(p, s);
    if (sd_ok()) {
        FILE *f = fopen(p, "rb");
        if (f) {
            uint8_t h[16], cb[4]; int ok = fread(h, 1, 16, f) == 16 && !memcmp(h, "VOC1", 4);
            uint32_t nb = 0, sm = 0, cr = 0; int len = 0;
            if (ok) {
                for (int i = 0; i < 4; i++) { nb |= (uint32_t)h[8 + i] << (8 * i); sm |= (uint32_t)h[12 + i] << (8 * i); }
                len = (int)nb * VOC_BBYTES;
                if (nb == 0 || len > VC_MAXBYTES || sm > VC_MAXSAMP || h[4] >= VOC_RATES) ok = 0;
                else ok = fread(voc_buf, 1, (size_t)len, f) == (size_t)len && fread(cb, 1, 4, f) == 4;
            }
            fclose(f);
            if (ok) {
                for (int i = 0; i < 4; i++) cr |= (uint32_t)cb[i] << (8 * i);
                if (ms_crc(voc_buf, len) != cr) { vslot[s].used = 0; return 2; }
                vslot[s].used = 1; vslot[s].rate_mode = h[4]; vslot[s].pitch = (int8_t)h[5]; vslot[s].flags = h[6]; vslot[s].nblocks = nb; vslot[s].samples = sm; vslot[s].crc = cr;
                voc_len = len; voc_samp = sm; voc_slot = s;
                P.vocal_slot = (uint8_t)s; P.vocal_rate_mode = vslot[s].rate_mode; P.vocal_pitch = vslot[s].pitch; P.vocal_flags = vslot[s].flags;
                memset(voc_hist, 0x40, sizeof voc_hist);
                return 0;
            }
        }
    }
    if (s == 0 && voc_ram_slot == 0 && vslot[0].used) {
        int len = (int)vslot[0].nblocks * VOC_BBYTES;
        if (len > 0 && len <= VC_MAXBYTES && vslot[0].samples <= VC_MAXSAMP && ms_crc(voc_ram, len) == vslot[0].crc) {
            memcpy(voc_buf, voc_ram, (size_t)len);
            voc_len = len; voc_samp = vslot[0].samples; voc_slot = 0;
            P.vocal_slot = 0; P.vocal_rate_mode = vslot[0].rate_mode; P.vocal_pitch = vslot[0].pitch; P.vocal_flags = vslot[0].flags;
            memset(voc_hist, 0x40, sizeof voc_hist);
            return 0;
        }
    }
    return 1;
}

static void switch_tab(int i)
{
    if (view == V_KEY && i != V_KEY) keys_stop();
    if (view == V_VOC && i != V_VOC) voc_leave();
    if (i != V_PRESS) snd_stop(13);
    if (i >= V_SEQ && i <= V_MEL) last_make = i;
    else if (i == V_MIX || i == V_TAPE) last_mix = i;
    else if (i == V_KEY || i == V_VOC) last_live = i;
    view = i;
}
static void draw_tabs(void)
{
    static const char *const tabn[V_N] = { "PRS", "SEQ", "PAD", "808", "MEL", "SNG", "MIX", "FIL", "TPE", "KEY", "VOC" };
    for (int i = 0; i < V_N; i++) if (btn(i * 23, 0, 23, 15, tabn[i], view == i)) switch_tab(i);
}
static int toast(void) { if (msg_t > 0) { draw_text_fit(fb, font_ui_bin, 128, 175, msg, C_GOLDH, 248); return 1; } return 0; }
static const char *bass_label(void) { return P.bassv < 8 ? BASSV_NAME[P.bassv] : "808 SAMPLE"; }
static int bv_idx(void) { return P.bassv < 8 ? (int)P.bassv : 8; }
static void bv_set(int i) { P.bassv = i >= 8 ? 0xFF : (uint8_t)i; }

// ---------------------------------------------------------------- bottom screen, drawn every frame (stylus controls react at once)
static void __attribute__((unused)) draw_bottom_legacy(void)
{
    char b[48];
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
    draw_tabs();

    if (view == V_FILES) {
        draw_text(fb, font_ui_bin, 4, 19, "TRACK LIST", C_GOLD);
        const char *st = sd_ok() ? "SD CARD" : "THIS RUN ONLY";
        draw_text_fit(fb, font_ui_bin, 250, 19, st, sd_ok() ? C_SILV : C_GOLDH, 104);
    } else if (view != V_PRESS) {
        if (btn(2, 17, 42, 16, playing ? "STOP" : "PLAY", playing)) transport(!playing);
        if (btn(46, 17, 28, 16, "REC", rec)) { rec ^= 1; say(rec ? "REC ON - LIVE KEYS SAVE" : "REC OFF"); }
        if (btn(76, 17, 16, 16, "-", 0)) set_bpm(P.bpm - 2);
        sprintf(b, "%d", P.bpm); draw_text_c(fb, font_ui_bin, 110, 19, b, C_GOLDH);
        if (btn(128, 17, 16, 16, "+", 0)) set_bpm(P.bpm + 2);
        for (int i = 0; i < MS_PATS; i++) { char l[2] = { (char)('A' + i), 0 }; if (btn(146 + i * 22, 17, 21, 16, l, editpat == i)) editpat = i; }
    }

    int pp = editpat, cur = (playing && vpat == pp) ? vstep : -1;

    if (view == V_PRESS) {
        draw_press();
    } else if (view == V_SEQ) {
        int ns = gear_steps(P.grid_mode), cw = P.grid_mode ? 18 : 14;
        for (int r = 0; r < 8; r++) {
            int y = 36 + r * 14;
            fill_rect(fb, 0, y, 30, y + 13, r == selrow ? C_PURPH : C_CHAR);
            draw_text_fit(fb, font_ui_bin, 15, y, ins_short(P.snd[r]), r == selrow ? C_GOLDH : C_SILV, 27);
            for (int s = 0; s < ns; s++) {
                int x = 31 + s * cw, v = P.pat[pp][r][s];
                fill_rect(fb, x, y, x + cw - 1, y + 13, v ? (v > 110 ? C_GOLDH : v > 75 ? C_GOLD : C_PURPH) : ((s >> 2) & 1 ? C_CHAR : C_CHAR2));
                if (v) fill_rect(fb, x + 1, y + 12 - v * 10 / 127, x + cw - 2, y + 13, C_BLK);
                if (s == cur) bframe(x, y, cw - 1, 13, C_WHITE);
            }
        }
        if (gdown && gy >= 36 && gy < 148) {
            int r = (gy - 36) / 14;
            if (gx < 30) { selrow = r; fire(r, 110, r == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
            else {
                int s = (gx - 31) / cw;
                if (s >= 0 && s < ns) {
                    int v = P.pat[pp][r][s];
                    if (v) P.pat[pp][r][s] = 0;
                    else { P.pat[pp][r][s] = r == 0 ? 127 : 105; fire(r, 105, r == 7 ? P.note[pp][s] + (P.bassnote - SY_ROOT_MIDI) : 0); }
                    selrow = r;
                }
            }
        }
        if (btn(2, 152, 32, 16, "GRV-", 0)) { grv = (grv + GRV_N - 1) % GRV_N; load_groove(); }
        if (btn(36, 152, 32, 16, "GRV+", 0)) { grv = (grv + 1) % GRV_N; load_groove(); }
        sprintf(b, "M01 %02d", grv + 1); draw_text(fb, font_ui_bin, 72, 153, b, C_GOLD);
        if (btn(114, 152, 44, 16, P.grid_mode ? "12TRP" : "16TH", P.grid_mode)) {
            P.grid_mode ^= 1;
            if (playing) { step = gear_steps(P.grid_mode) - 1; acc = 0; first_wrap = 1; }
            say(P.grid_mode ? "12-STEP TRIPLET" : "16-STEP GRID");
        }
        if (btn(160, 152, 38, 16, "ROLL", roll_on)) { roll_on ^= 1; if (!roll_on) roll_left = 0; say(roll_on ? "ROLL ARMED" : "ROLL OFF"); }
        if (btn(200, 152, 26, 16, "CLR", 0)) { memset(P.pat[pp], 0, sizeof P.pat[pp]); memset(P.note[pp], 0, 32); say("PATTERN CLEARED"); }
        if (btn(228, 152, 26, 16, "RND", 0)) { rand_pattern(pp); say("NEW PATTERN"); }
        if (btn(2, 171, 38, 16, "SWG-", 0)) { if (P.swing > 0) P.swing--; }
        if (btn(42, 171, 38, 16, "SWG+", 0)) { if (P.swing < 10) P.swing++; }
        sprintf(b, "SWG%d", P.swing); draw_text(fb, font_ui_bin, 84, 172, b, C_SILV);
        if (msg_t > 0) draw_text_fit(fb, font_ui_bin, 188, 172, msg, C_GOLDH, 130);
        else draw_text_fit(fb, font_ui_bin, 188, 172, "TAP CELLS TO SET STEPS", C_CHAR2, 130);
    } else if (view == V_PAD) {
        for (int i = 0; i < 8; i++) {
            int x = 3 + (i & 3) * 63, y = 36 + (i >> 2) * 42;       // 36..76, 78..118
            int on = flash[i] > 0 || i == selrow;
            fill_rect(fb, x, y, x + 60, y + 40, flash[i] ? C_GOLD : on ? C_PURPH : C_CHAR);
            bframe(x, y, 60, 40, C_GOLD);
            draw_text_fit(fb, font_ui_bin, x + 30, y + 13, ins_short(P.snd[i]), flash[i] ? C_BLK : C_GOLDH, 54);
            sprintf(b, "%d", i + 1); draw_text(fb, font_ui_bin, x + 4, y + 3, b, C_SILV);
            if (gdown && hit(x, y, 60, 40, gx, gy)) { selrow = i; fire(i, 118, i == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        }
        if (btn(3, 122, 42, 16, "KIT<", 0)) { kit_apply((P.kit + MS_KITS - 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        if (btn(211, 122, 42, 16, "KIT>", 0)) { kit_apply((P.kit + 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        draw_text_fit(fb, font_ui_bin, 128, 123, KIT_NAME[P.kit], C_GOLD, 158);
        if (btn(3, 140, 38, 16, "SND-", 0)) { P.snd[selrow] = (uint8_t)ins_cycle(P.snd[selrow], -1); fire(selrow, 110, selrow == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        if (btn(43, 140, 38, 16, "SND+", 0)) { P.snd[selrow] = (uint8_t)ins_cycle(P.snd[selrow], 1); fire(selrow, 110, selrow == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        if (btn(85, 140, 36, 16, "PIT-", 0)) { if (P.pitch[selrow] > -12) P.pitch[selrow]--; fire(selrow, 110, 0); }
        if (btn(123, 140, 36, 16, "PIT+", 0)) { if (P.pitch[selrow] < 12) P.pitch[selrow]++; fire(selrow, 110, 0); }
        if (btn(163, 140, 42, 16, "VOL-", 0)) { if (P.vol[selrow] > 8) P.vol[selrow] -= 4; }
        if (btn(207, 140, 44, 16, "VOL+", 0)) { if (P.vol[selrow] < 123) P.vol[selrow] += 4; }
        sprintf(b, "ROW %d %s P%+d V%d", selrow + 1, ins_name(P.snd[selrow]), P.pitch[selrow], P.vol[selrow]);
        draw_text_fit(fb, font_ui_bin, 128, 159, b, C_GOLD, 248);
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "TAP A PAD TO PLAY IT", C_CHAR2, 248);
    } else if (view == V_808) {
        for (int k = 12; k >= 0; k--) {
            int y = 36 + (12 - k) * 8, midi = P.bassnote + k;
            int blk = midi % 12 == 1 || midi % 12 == 3 || midi % 12 == 6 || midi % 12 == 8 || midi % 12 == 10;
            fill_rect(fb, 0, y, 30, y + 7, blk ? C_CHAR2 : C_SILV);
            if (!(k & 1)) { note_name(midi, b); draw_text(fb, font_ui_bin, 2, y, b, C_BLK); }
            for (int s = 0; s < 16; s++) {
                int x = 31 + s * 14, on = P.pat[pp][7][s] && P.note[pp][s] == k;
                fill_rect(fb, x, y, x + 13, y + 7, on ? C_GOLDH : blk ? C_CHAR : C_CHAR2);
                if (s == cur) fill_rect(fb, x, y, x + 13, y + 1, C_WHITE);
            }
        }
        if (gdown && gy >= 36 && gy < 140 && gx >= 31) {
            int k = 12 - (gy - 36) / 8, s = (gx - 31) / 14;
            if (P.pat[pp][7][s] && P.note[pp][s] == k) P.pat[pp][7][s] = 0;
            else { P.pat[pp][7][s] = 105; P.note[pp][s] = (uint8_t)k; fire(7, 105, k + (P.bassnote - SY_ROOT_MIDI)); }
        }
        if (btn(2, 143, 36, 16, "OCT-", 0)) { if (P.bassnote > 21) P.bassnote -= 12; }
        if (btn(40, 143, 36, 16, "OCT+", 0)) { if (P.bassnote < 57) P.bassnote += 12; }
        note_name(P.bassnote, b); draw_text(fb, font_ui_bin, 82, 144, b, C_GOLD);
        if (btn(104, 143, 46, 16, "BSV-", 0)) { bv_set((bv_idx() + 8) % 9); fire(7, 105, P.bassnote - SY_ROOT_MIDI); say(bass_label()); }
        if (btn(152, 143, 46, 16, "BSV+", 0)) { bv_set((bv_idx() + 1) % 9); fire(7, 105, P.bassnote - SY_ROOT_MIDI); say(bass_label()); }
        if (btn(202, 143, 52, 16, bass_decay == 0 ? "SHT" : bass_decay == 1 ? "MID" : "LONG", bass_decay != 2)) { bass_decay = (bass_decay + 1) % 3; say(bass_decay == 0 ? "808 DECAY SHORT" : bass_decay == 1 ? "808 DECAY MID" : "808 DECAY LONG"); }
        if (btn(2, 160, 124, 14, "808 F F F C", 0)) { phk_apply_bass(&P, editpat, 0); sprintf(b, "808 %s", PHK_GROOVE_NAME[0]); say(b); }
        if (btn(128, 160, 124, 14, "808 F G Ab F", 0)) { phk_apply_bass(&P, editpat, 1); sprintf(b, "808 %s", PHK_GROOVE_NAME[1]); say(b); }
        if (!toast()) { sprintf(b, "VOICE: %s", bass_label()); draw_text_fit(fb, font_ui_bin, 128, 177, b, C_GOLDH, 248); }
    } else if (view == V_MEL) {
        if (btn(2, 143, 18, 16, "<", 0)) P.melv = (uint8_t)((P.melv + 11) % 12);
        if (btn(22, 143, 18, 16, ">", 0)) P.melv = (uint8_t)((P.melv + 1) % 12);
        draw_text_fit(fb, font_ui_bin, 88, 144, KEY_NAME[P.melv % 12], C_GOLDH, 84);
        if (btn(134, 143, 60, 16, mel_cb == 0 ? "CBEL OFF" : mel_cb == 1 ? "CBEL MIN" : "CBEL PHR", mel_cb != 0)) { mel_cb = (mel_cb + 1) % 3; say(mel_cb == 0 ? "COWBELL OFF" : mel_cb == 1 ? "808 COWBELL MINOR" : "808 COWBELL PHRYGIAN"); }
        if (btn(198, 143, 56, 16, melpage ? "HIGH" : "LOW", melpage)) melpage ^= 1;
        for (int k = 12; k >= 0; k--) {
            int note = melpage * 12 + k, y = 36 + (12 - k) * 8;
            if (note >= MS_MEL) continue;
            int blk = note % 12 == 1 || note % 12 == 3 || note % 12 == 6 || note % 12 == 8 || note % 12 == 10;
            int ok = !mel_cb || gear_scale_ok(note, mel_cb);
            if (!(k & 1)) { note_name(12 * (P.meloct + 1) + note, b); draw_text(fb, font_ui_bin, 1, y, b, ok ? (blk ? C_CHAR2 : C_SILV) : C_CHAR2); }
            for (int s = 0; s < 16; s++) { int x = 31 + s * 14, on = P.mel[pp][s] == note; fill_rect(fb, x, y, x + 13, y + 7, on ? C_GOLDH : !ok ? C_BLK : ((s >> 2) & 1 ? C_CHAR : C_CHAR2)); if (s == cur) fill_rect(fb, x, y, x + 13, y + 1, C_WHITE); }
        }
        if (gdown && gy >= 36 && gy < 140 && gx >= 31) {
            int note = melpage * 12 + 12 - (gy - 36) / 8, s = (gx - 31) / 14;
            if (mel_cb) note = gear_scale_snap(note, mel_cb);
            if (note >= 0 && note < MS_MEL) { P.mel[pp][s] = P.mel[pp][s] == note ? MS_MEL_REST : (uint8_t)note; if (P.mel[pp][s] != MS_MEL_REST) mel_fire(12 * (P.meloct + 1) + note); }
        }
        if (!toast()) {
            if (btn(2, 171, 36, 16, "OCT-", 0)) { if (P.meloct > 2) P.meloct--; }
            if (btn(40, 171, 36, 16, "OCT+", 0)) { if (P.meloct < 5) P.meloct++; }
            if (btn(80, 171, 52, 16, "CLR MEL", 0)) { memset(P.mel[pp], MS_MEL_REST, MS_STEPS); say("MELODY CLEARED"); }
            sprintf(b, "O%d", P.meloct); draw_text(fb, font_ui_bin, 135, 172, b, C_GOLD);
            char hb[24]; sprintf(hb, "HOOK %s", PHK_HOOK_NAME[hook_sel]);
            if (btn(150, 171, 102, 16, hb, 0)) {
                phk_apply_hook(&P, editpat, hook_sel);
                sprintf(b, "HOOK %s", PHK_HOOK_NAME[hook_sel]); say(b);
                hook_sel = (hook_sel + 1) % PHK_HOOKS;
            }
        }
    } else if (view == V_SNG) {
        draw_text(fb, font_ui_bin, 4, 36, "SONG CHAIN - TAP A SLOT", C_GOLD);
        for (int i = 0; i < 16; i++) {
            int x = 3 + (i & 7) * 31, y = 54 + (i >> 3) * 34, used = i < P.chainlen;
            fill_rect(fb, x, y, x + 29, y + 30, used ? (playing && P.songmode && i == chainpos ? C_GOLD : C_PURPH) : C_CHAR);
            bframe(x, y, 29, 30, used ? C_GOLD : C_PURP);
            char l[2] = { used ? (char)('A' + (P.chain[i] < MS_PATS ? P.chain[i] : 0)) : '-', 0 };
            draw_text_c(fb, font_ui_bin, x + 14, y + 8, l, used ? C_GOLDH : C_CHAR2);
            if (gdown && hit(x, y, 29, 30, gx, gy)) { if (!used) { for (int j = P.chainlen; j <= i; j++) P.chain[j] = editpat; P.chainlen = i + 1; } else P.chain[i] = (uint8_t)((P.chain[i] + 1) % MS_PATS); }
        }
        if (btn(3, 126, 62, 16, P.songmode ? "SONG:ON" : "SONG:OFF", P.songmode)) { P.songmode ^= 1; say(P.songmode ? "SONG PLAYS THE CHAIN" : "LOOP ONE PATTERN"); }
        if (btn(68, 126, 40, 16, "LEN-", 0)) { if (P.chainlen > 1) P.chainlen--; }
        if (btn(110, 126, 40, 16, "LEN+", 0)) { if (P.chainlen < 16) { P.chain[P.chainlen] = (uint8_t)editpat; P.chainlen++; } }
        sprintf(b, "LEN %d", P.chainlen); draw_text(fb, font_ui_bin, 156, 127, b, C_SILV);
        if (btn(196, 126, 58, 16, "PHONK 132", 0)) phonk_house_load();
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "TAP PHONK 132: PHONK HOUSE TEMPLATE", C_CHAR2, 248);
    } else if (view == V_MIX) {
        for (int i = 0; i < 8; i++) {
            int y = 36 + i * 13, v = P.vol[i]; int d = gear_send_dirt(P.row_fx_send[i]), e = gear_send_echo(P.row_fx_send[i]);
            int muted = (row_mute >> i) & 1, solo = (row_solo >> i) & 1;
            draw_text_fit(fb, font_ui_bin, 16, y, ins_short(P.snd[i]), muted ? C_CHAR2 : C_SILV, 30);
            fill_rect(fb, 34, y, 82, y + 11, C_CHAR); bframe(34, y, 48, 11, C_PURP);
            fill_rect(fb, 35, y + 1, 35 + 46 * v / 127, y + 10, muted ? C_CHAR2 : i == 7 ? C_RED : C_GOLD);
            if (gheld && hit(34, y, 48, 11, gx, gy)) { int nv = (gx - 35) * 127 / 46; if (nv < 0) nv = 0; if (nv > 127) nv = 127; P.vol[i] = (uint8_t)nv; }
            fill_rect(fb, 86, y, 116, y + 11, C_CHAR); bframe(86, y, 30, 11, C_PURP);
            if (d) fill_rect(fb, 87, y + 1, 87 + 28 * d / 15, y + 10, C_RED);
            if (gheld && hit(86, y, 30, 11, gx, gy)) { int nd = (gx - 87) * 16 / 28; if (nd < 0) nd = 0; if (nd > 15) nd = 15; P.row_fx_send[i] = (uint8_t)((nd << 4) | e); }
            fill_rect(fb, 120, y, 150, y + 11, C_CHAR); bframe(120, y, 30, 11, C_PURP);
            if (e) fill_rect(fb, 121, y + 1, 121 + 28 * e / 15, y + 10, C_GOLD);
            if (gheld && hit(120, y, 30, 11, gx, gy)) { int ne = (gx - 121) * 16 / 28; if (ne < 0) ne = 0; if (ne > 15) ne = 15; P.row_fx_send[i] = (uint8_t)((d << 4) | ne); }
            if (btn(154, y, 22, 11, "M", muted)) { row_mute ^= 1 << i; say(muted ? "ROW UNMUTED" : "ROW MUTED"); }
            if (btn(180, y, 22, 11, "S", solo)) { row_solo ^= 1 << i; say(solo ? "SOLO OFF" : "ROW SOLO"); }
            sprintf(b, "D%d E%d", d, e); draw_text(fb, font_ui_bin, 206, y - 1, b, C_SILV);
        }
        if (btn(2, 143, 62, 16, P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12B" : "GRIT 8B", P.grit_mode != 0)) { P.grit_mode = (uint8_t)((P.grit_mode + 1) % 3); gear_refresh(); say(P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12-BIT" : "GRIT 8-BIT"); }
        if (btn(66, 143, 22, 16, "-", 0) && bass_decay > 0) { bass_decay--; say(bass_decay == 0 ? "808 DECAY SHORT" : "808 DECAY MID"); }
        sprintf(b, "DEC %s", bass_decay == 0 ? "SHT" : bass_decay == 1 ? "MID" : "LONG"); draw_text_fit(fb, font_ui_bin, 128, 144, b, C_GOLDH, 78);
        if (btn(170, 143, 22, 16, "+", 0) && bass_decay < 2) { bass_decay++; say(bass_decay == 1 ? "808 DECAY MID" : "808 DECAY LONG"); }
        if (btn(194, 143, 58, 16, vinyl_on ? "VINYL ON" : "VINYL OFF", vinyl_on)) {
            vinyl_on ^= 1;
            if (playing) vinyl_start();
            say(vinyl_on ? "VINYL TEXTURE ON" : "VINYL TEXTURE OFF");
        }
        draw_text(fb, font_ui_bin, 4, 164, "MST", C_GOLD);
        fill_rect(fb, 34, 162, 150, 173, C_CHAR); bframe(34, 162, 116, 12, C_PURP);
        fill_rect(fb, 35, 163, 35 + 114 * (P.master > 127 ? 127 : P.master) / 127, 173, C_GOLDH);
        if (gheld && hit(34, 162, 116, 12, gx, gy)) {
            int nv = (gx - 35) * 127 / 114; if (nv < 0) nv = 0; if (nv > 127) nv = 127;
            if (nv != P.master) { P.master = (uint8_t)nv; snd_master(P.master); }
        }
        sprintf(b, "%d", P.master); draw_text(fb, font_ui_bin, 154, 164, b, C_GOLDH);
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "DRAG LEVEL/DIRT/ECHO/MST. M=MUTE S=SOLO", C_CHAR2, 248);
    } else if (view == V_FILES) {
        for (int i = 0; i < MS_TRACKS; i++) {
            int y = 36 + i * 14, on = i == trkslot;
            fill_rect(fb, 2, y, 150, y + 13, on ? C_PURPH : C_CHAR); bframe(2, y, 148, 13, on ? C_GOLD : C_PURP);
            sprintf(b, "%02d", i + 1); draw_text(fb, font_ui_bin, 7, y, b, on ? C_GOLDH : C_GOLD);
            if (trkused[i]) draw_text_fit(fb, font_ui_bin, 98, y, trkname[i][0] ? trkname[i] : "SAVED", on ? C_GOLDH : C_SILV, 92);
            else draw_text(fb, font_ui_bin, 30, y, "EMPTY", C_CHAR2);
            if (btn(154, y, 48, 13, "SAVE", 0)) { trkslot = i; trk_save(i); }
            if (btn(206, y, 48, 13, "LOAD", 0)) { trkslot = i; trk_load(i); }
            if (gdown && hit(2, y, 148, 13, gx, gy)) trkslot = i;
        }
        if (btn(2, 152, 66, 16, "NEW TRACK", 0)) { transport(0); default_project(); grv = 0; say("NEW TRACK"); }
        if (btn(72, 152, 44, 16, "NAME", 0)) { transport(0); rename_track(); }
        int out = btn(120, 152, 38, 16, "OUT", 0);
        draw_text_fit(fb, font_ui_bin, 207, 153, P.name[0] ? P.name : "UNTITLED", C_GOLDH, 92);
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "FAT:/MEMPHIS_SIGIL/PROJECTS", C_CHAR2, 248);
        if (out) leave_now = 1;
    } else if (view == V_TAPE) {
        draw_text(fb, font_ui_bin, 4, 36, "TAPE DECK - FOUR TRACK COLOUR", C_GOLD);
        for (int i = 0; i < 5; i++) if (btn(3 + i * 50, 56, 48, 24, TAPE_NAMES[i], P.tape == i)) { tape_apply(i); say(TAPE_NAMES[i]); }
        draw_text_fit(fb, font_ui_bin, 128, 86, TAPE_DESC[P.tape < 5 ? P.tape : 0], C_GOLDH, 248);
        draw_text(fb, font_ui_bin, 4, 106, "SCREWED SPEED - TAPE SLOWED DOWN", C_GOLD);
        if (btn(3, 124, 76, 22, "SPEED 100", P.screwed_speed == 0)) { P.screwed_speed = 0; say("SPEED 100%"); }
        if (btn(89, 124, 76, 22, "SPEED 85", P.screwed_speed == 1)) { P.screwed_speed = 1; say("SCREWED 85%"); }
        if (btn(175, 124, 76, 22, "SPEED 75", P.screwed_speed == 2)) { P.screwed_speed = 2; say("SCREWED 75%"); }
        draw_text_fit(fb, font_ui_bin, 128, 151, "WARM = TAPE SAT + SOFT CLIP ON DRUMS", C_CHAR2, 248);
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "CLEAN HEAD, WARM, WORN, RADIO OR DEAD TAPE", C_CHAR2, 248);
    } else if (view == V_KEY) {
        static const char *const mn[3] = { "KEYS", "BASS", "BONE" };
        for (int i = 0; i < 3; i++) if (btn(3 + i * 84, 36, 82, 16, mn[i], kmode == i)) { keys_stop(); kmode = i; }
        if (kmode == 2) {
            draw_text(fb, font_ui_bin, 4, 56, "BONE SAMPLER - TAP A PAD", C_GOLD);
            for (int i = 0; i < 12; i++) {
                int x = 3 + (i & 3) * 63, y = 74 + (i >> 2) * 30; int on = gheld && hit(x, y, 60, 27, gx, gy);
                fill_rect(fb, x, y, x + 60, y + 27, on ? C_GOLD : C_PURPH); bframe(x, y, 60, 27, C_GOLD);
                draw_text_fit(fb, font_ui_bin, x + 30, y + 6, BONE_NAME[i], on ? C_BLK : C_GOLDH, 56);
                if (gdown && hit(x, y, 60, 27, gx, gy)) { snd_sample_ch(14, bone + i * BN, BN & ~3, 0, sy_rate(bpitch) * gear_speed_pct(P.screwed_speed) / 100, 110, 64, 0); say(BONE_NAME[i]); }
            }
        } else {
            int v = kmode; int *vs = &kvoice[v], n = v ? 8 : 12;
            if (btn(3, 56, 22, 16, "<", 0)) { keys_stop(); *vs = (*vs + n - 1) % n; }
            if (btn(231, 56, 22, 16, ">", 0)) { keys_stop(); *vs = (*vs + 1) % n; }
            draw_text_fit(fb, font_ui_bin, 128, 57, v ? BASSV_NAME[*vs] : KEY_NAME[*vs], C_GOLDH, 200);
            int ky = 78, kh = 56, kcur = -1;
            for (int i = 0; i < 8; i++) { int x = 4 + i * 31; fill_rect(fb, x, ky, x + 30, ky + kh, keyhold == WKEY[i] ? C_GOLD : C_SILV); bframe(x, ky, 30, kh, C_CHAR); }
            for (int j = 0; j < 5; j++) { int x = 4 + BKEY_AT[j] * 31 - 9; fill_rect(fb, x, ky, x + 18, ky + 32, keyhold == BKEY_SEMI[j] ? C_GOLDH : C_BLK); bframe(x, ky, 18, 32, C_CHAR2); }
            if (gheld && gy >= ky && gy < ky + kh && gx >= 4 && gx < 252) {
                for (int j = 0; j < 5 && kcur < 0; j++) { int x = 4 + BKEY_AT[j] * 31 - 9; if (gy < ky + 32 && gx >= x && gx < x + 18) kcur = BKEY_SEMI[j]; }
                if (kcur < 0) { int i = (gx - 4) / 31; if (i > 7) i = 7; kcur = WKEY[i]; }
            }
            if (kcur != keyhold) { if (kcur < 0) keys_stop(); else { if (keyhold >= 0) snd_stop(8); keyhold = kcur; key_on(kcur); } }
            int oy = 140; int lo = v ? 1 : 2, hi = v ? 4 : 6;
            if (btn(3, oy, 40, 16, "OCT-", 0) && koct[v] > lo) { keys_stop(); koct[v]--; }
            if (btn(45, oy, 40, 16, "OCT+", 0) && koct[v] < hi) { keys_stop(); koct[v]++; }
            { char nb[8]; note_name(12 * (koct[v] + 1), nb); sprintf(b, "C=%s", nb); } draw_text(fb, font_ui_bin, 90, oy + 1, b, C_GOLD);
            if (v) { int on = P.bassv == *vs; if (btn(126, oy, 126, 16, on ? "BASS: THIS VOICE" : "BASS: 808 SAMPLE", on)) { if (on) P.bassv = 0xFF; else P.bassv = (uint8_t)*vs; } }
            else draw_text_fit(fb, font_ui_bin, 190, oy + 1, rec && playing ? "RECORDING" : "HOLD A KEY", rec && playing ? C_RED : C_SILV, 128);
        }
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, rec ? "REC: PLAY AND HOLD KEYS TO WRITE THEM" : "HOLD A KEY. REC+PLAY WRITES MELODY/BASS", C_CHAR2, 248);
    } else if (view == V_VOC) {
        static const char *const RN[4] = { "6K", "4K", "8K", "3K" };
        int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0, rate = VOC_RATE[mode];
        if (btn(2, 36, 50, 16, "TAKE 1", voc_slot == 0)) { if (voc_rec) voc_rec_end(); if (voc_play) { snd_stop(10); voc_play = 0; } voc_slot = 0; }
        if (btn(54, 36, 50, 16, "TAKE 2", voc_slot == 1)) { if (voc_rec) voc_rec_end(); if (voc_play) { snd_stop(10); voc_play = 0; } voc_slot = 1; }
        sprintf(b, "RATE %s", RN[mode]); if (btn(106, 36, 66, 16, b, 0)) { if (!voc_rec) P.vocal_rate_mode = (uint8_t)((P.vocal_rate_mode + 1) % VOC_RATES); }
        draw_text(fb, font_ui_bin, 180, 37, sd_ok() ? "SD+RAM" : "RAM", C_SILV);
        fill_rect(fb, 3, 54, 253, 80, C_CHAR); bframe(3, 54, 250, 26, C_PURP);
        for (int i = 0; i < 64; i++) {
            if (voc_len <= 0 && !voc_rec) continue;
            int h = voc_hist[i] * 22 / 128; if (h < 1 && voc_hist[i]) h = 1;
            if (h > 0) fill_rect(fb, 6 + i * 3, 78 - h, 8 + i * 3, 78, (voc_rec && i == (int)(venc.nsamples * 64u / (voc_limit ? voc_limit : 1))) ? C_WHITE : C_GOLD);
        }
        if (voc_rec) { int p = (int)(venc.nsamples * 246 / (voc_limit ? voc_limit : 1)); fill_rect(fb, 5, 77, 5 + p, 79, C_RED); }
        else if (voc_len <= 0) draw_text_c(fb, font_ui_bin, 128, 60, "NO TAKE - TAP REC", C_CHAR2);
        else { fill_rect(fb, 92, 56, 164, 70, C_CHAR); sprintf(b, "%d.%d S  %dK", (int)(voc_samp / (u32)rate), (int)(voc_samp % (u32)rate) * 10 / rate, voc_len / 1024); draw_text_c(fb, font_ui_bin, 128, 59, b, C_SILV); }
        if (btn(3, 83, 46, 16, voc_rec ? "STOP" : "REC", voc_rec)) { if (voc_rec) voc_rec_end(); else voc_rec_begin(); }
        if (btn(51, 83, 46, 16, voc_play ? "STOP" : "PLAY", voc_play)) voc_play_toggle();
        if (btn(99, 83, 38, 16, "REV", P.vocal_flags & 1)) P.vocal_flags ^= 1;
        if (btn(139, 83, 30, 16, "PIT-", 0)) { if (P.vocal_pitch > -12) P.vocal_pitch--; }
        if (btn(171, 83, 30, 16, "PIT+", 0)) { if (P.vocal_pitch < 12) P.vocal_pitch++; }
        sprintf(b, "P%+d", P.vocal_pitch); draw_text(fb, font_ui_bin, 204, 84, b, C_GOLDH);
        if (btn(3, 102, 46, 16, "LOAD", 0)) { int r = voc_store_load(voc_slot); if (r == 0) { voc_len = (int)vslot[voc_slot].nblocks * VOC_BBYTES; voc_samp = vslot[voc_slot].samples; vsay("TAKE LOADED"); } else vsay(r == 2 ? "BAD TAKE - CRC" : "SLOT EMPTY"); }
        if (btn(51, 102, 46, 16, "SAVE", 0)) { int r = voc_store_save(voc_slot); vsay(r == 0 ? "SAVED TO SD" : r == 1 ? "SAVED TO RAM" : r == 4 ? "TAKE 2 NEEDS SD" : r == 5 ? "SD WRITE ERROR" : "RECORD FIRST"); }
        if (btn(99, 102, 38, 16, "IN+", 0)) { if (P.vocal_trim_start + 10 < P.vocal_trim_end) P.vocal_trim_start += 10; }
        if (btn(139, 102, 38, 16, "OUT-", 0)) { if (P.vocal_trim_end > P.vocal_trim_start + 10) P.vocal_trim_end -= 10; }
        sprintf(b, "%d.%d-%d.%d", P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10); draw_text(fb, font_ui_bin, 181, 103, b, C_SILV);
        sprintf(b, "MIC TAKE %s  %s  %d.%d-%d.%dS", RN[mode], (P.vocal_flags & 1) ? "REV" : "FWD", P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10);
        draw_text_fit(fb, font_ui_bin, 128, 121, b, C_GOLD, 248);
        draw_text_fit(fb, font_ui_bin, 128, 137, voc_msg, C_GOLDH, 248);
        if (!toast()) draw_text_fit(fb, font_ui_bin, 128, 176, "6 SEC MAX. HOLD THE DS TO THE SPEAKER", C_CHAR2, 248);
    }
}

// ---------------------------------------------------------------- clean studio UI: 6 large pages, 24 px buttons
static void ui_press(void)
{
    char b[48];
    int dist = street_district(); if (dist < 0 || dist >= EC_DIST) dist = 0;
    draw_text(fb, font_ui_bin, 4, 30, "TAPE PRESS", C_GOLD);
    draw_text(fb, font_ui_bin, 176, 30, "FEAR", C_SILV);
    for (int i = 0; i < 5; i++) { int on = i < ec_fear[dist]; fill_rect(fb, 204 + i * 9, 32, 211 + i * 9, 39, on ? C_GOLDH : C_CHAR2); }
    fill_rect(fb, 4, 44, 124, 84, C_CHAR); bframe(4, 44, 120, 40, C_PURP);
    draw_text(fb, font_ui_bin, 8, 47, "SAMPLE", C_GOLD);
    if (ec_sample_val > 0) {
        draw_text_fit(fb, font_ui_bin, 66, 58, econ_sample_name(ec_sample_kind), C_WHITE, 114);
        sprintf(b, "VALUE x%d", ec_sample_val); draw_text(fb, font_ui_bin, 8, 70, b, C_GOLDH);
    } else draw_text_fit(fb, font_ui_bin, 64, 64, "NONE - HOLD R ON A BODY", C_SILV, 112);
    fill_rect(fb, 130, 44, 252, 84, C_CHAR); bframe(130, 44, 122, 40, C_PURP);
    draw_text(fb, font_ui_bin, 134, 47, "STOCK", C_GOLD);
    sprintf(b, "PLAIN %d", ec_plain); draw_text(fb, font_ui_bin, 134, 58, b, C_SILV);
    sprintf(b, "CURSED %d", ec_cursed); draw_text(fb, font_ui_bin, 134, 70, b, C_GOLDH);
    sprintf(b, "MASTERS %d/8", econ_masters_count()); draw_text_fit(fb, font_ui_bin, 224, 70, b, C_SILV, 54);
    if (btn(4, 88, 32, 24, "SPD-", 0)) { press_spd -= 15; if (press_spd < 75) press_spd = 75; }
    sprintf(b, "%d.%02dx", press_spd / 100, press_spd % 100); draw_text_c(fb, font_ui_bin, 65, 96, b, C_GOLDH);
    { int top = econ_has(EC_GEAR_4TRACK) ? 200 : 150;
      if (btn(92, 88, 32, 24, "SPD+", 0)) { press_spd += 15; if (press_spd > top) press_spd = top; } }
    int maxloop = econ_has(EC_GEAR_DRUMBOX) ? 7 : 4;
    if (btn(134, 88, 36, 24, "LOOP-", 0)) { press_loop--; if (press_loop < 1) press_loop = maxloop; }
    sprintf(b, "%d BAR%s", press_loop, press_loop > 1 ? "S" : ""); draw_text_c(fb, font_ui_bin, 190, 96, b, C_GOLDH);
    if (btn(216, 88, 32, 24, "LOOP+", 0)) { press_loop++; if (press_loop > maxloop) press_loop = 1; }
    if (btn(4, 114, 30, 24, "HISS-", 0)) { press_hiss -= 10; if (press_hiss < 0) press_hiss = 0; }
    sprintf(b, "%d%%", press_hiss); draw_text_c(fb, font_ui_bin, 52, 122, b, C_GOLDH);
    if (btn(70, 114, 30, 24, "HISS+", 0)) { press_hiss += 10; if (press_hiss > 100) press_hiss = 100; }
    if (btn(108, 114, 24, 24, "<", 0)) { press_beat = (press_beat + 8) % 9; if (beat_unlocked(press_beat)) { transport(playing); beat_load(press_beat); } else say("MASTER LOCKED"); }
    if (btn(224, 114, 28, 24, ">", 0)) { press_beat = (press_beat + 1) % 9; if (beat_unlocked(press_beat)) { transport(playing); beat_load(press_beat); } else say("MASTER LOCKED"); }
    if (beat_unlocked(press_beat)) { sprintf(b, "%d %s", press_beat + 1, BEAT_SHORT[press_beat]); draw_text_fit(fb, font_ui_bin, 175, 122, b, C_GOLDH, 86); }
    else { sprintf(b, "LOCK %d", press_beat); draw_text_fit(fb, font_ui_bin, 175, 122, b, C_SILV, 86); }
    if (btn(4, 142, 60, 24, "TEST", playing)) { press_play_sample(); if (!playing) transport(1); say("TEST"); }
    if (btn(68, 142, 58, 24, "STOP", !playing)) { transport(0); snd_stop(13); }
    if (btn(130, 142, 62, 24, "PRESS DUB", 0)) {
        int v = econ_press_sample();
        if (v > 0) { sfx(SFX_TAPE); say("CURSED DUB PRESSED"); game_save(); } else { sfx(SFX_BELL); say("NO SAMPLE - HOLD R ON A BODY"); }
    }
    if (btn(196, 142, 58, 24, "PLAIN DUB", 0)) { econ_press_plain(); sfx(SFX_TAPE); say("PLAIN DUB PRESSED"); game_save(); }
}

static void ui_seq(int pp, int cur)
{
    char b[48];
    int ns = gear_steps(P.grid_mode), cw = P.grid_mode ? 18 : 14;
    for (int r = 0; r < 8; r++) {
        int y = 52 + r * 11;
        fill_rect(fb, 0, y, 30, y + 10, r == selrow ? C_PURPH : C_CHAR);
        draw_text_fit(fb, font_ui_bin, 15, y + 2, ins_short(P.snd[r]), r == selrow ? C_GOLDH : C_SILV, 27);
        for (int s = 0; s < ns; s++) {
            int x = 31 + s * cw, v = P.pat[pp][r][s];
            fill_rect(fb, x, y, x + cw - 2, y + 10, v ? (v > 110 ? C_GOLDH : v > 75 ? C_GOLD : C_PURPH) : ((s >> 2) & 1 ? C_CHAR : C_CHAR2));
            if (v) fill_rect(fb, x + 1, y + 9 - v * 7 / 127, x + cw - 3, y + 10, C_BLK);
            if (s == cur) bframe(x, y, cw - 2, 10, C_WHITE);
        }
    }
    if (gdown && gy >= 52 && gy < 140) {
        int r = (gy - 52) / 11;
        if (gx < 30) { selrow = r; fire(r, 110, r == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        else {
            int s = (gx - 31) / cw;
            if (s >= 0 && s < ns) {
                int v = P.pat[pp][r][s];
                if (v) P.pat[pp][r][s] = 0;
                else { P.pat[pp][r][s] = r == 0 ? 127 : 105; fire(r, 105, r == 7 ? P.note[pp][s] + (P.bassnote - SY_ROOT_MIDI) : 0); }
                selrow = r;
            }
        }
    }
    if (btn(2, 142, 28, 24, "GRV-", 0)) { grv = (grv + GRV_N - 1) % GRV_N; load_groove(); }
    if (btn(32, 142, 28, 24, "GRV+", 0)) { grv = (grv + 1) % GRV_N; load_groove(); }
    if (btn(62, 142, 42, 24, P.grid_mode ? "12TRP" : "16TH", P.grid_mode)) {
        P.grid_mode ^= 1;
        if (playing) { step = gear_steps(P.grid_mode) - 1; acc = 0; first_wrap = 1; }
        say(P.grid_mode ? "12-STEP TRIPLET" : "16-STEP GRID");
    }
    if (btn(106, 142, 36, 24, "ROLL", roll_on)) { roll_on ^= 1; if (!roll_on) roll_left = 0; say(roll_on ? "ROLL ARMED" : "ROLL OFF"); }
    if (btn(144, 142, 28, 24, "CLR", 0)) { memset(P.pat[pp], 0, sizeof P.pat[pp]); memset(P.note[pp], 0, 32); say("PATTERN CLEARED"); }
    if (btn(174, 142, 28, 24, "RND", 0)) { rand_pattern(pp); say("NEW PATTERN"); }
    if (btn(204, 142, 24, 24, "SW-", 0)) { if (P.swing > 0) P.swing--; }
    if (btn(230, 142, 24, 24, "SW+", 0)) { if (P.swing < 10) P.swing++; }
    (void)b;
}

static void ui_pad(void)
{
    char b[48];
    draw_text(fb, font_ui_bin, 4, 53, "KIT", C_GOLD);
    draw_text_fit(fb, font_ui_bin, 45, 53, KIT_NAME[P.kit], C_GOLDH, 44);
    sprintf(b, "ROW %d %s P%+d V%d", selrow + 1, ins_short(P.snd[selrow]), P.pitch[selrow], P.vol[selrow]);
    draw_text_fit(fb, font_ui_bin, 176, 53, b, C_SILV, 136);
    for (int i = 0; i < 8; i++) {
        int x = 3 + (i & 3) * 63, y = 62 + (i >> 2) * 40;
        int on = flash[i] > 0 || i == selrow;
        fill_rect(fb, x, y, x + 60, y + 38, flash[i] ? C_GOLD : on ? C_PURPH : C_CHAR);
        bframe(x, y, 60, 38, C_GOLD);
        draw_text_fit(fb, font_ui_bin, x + 30, y + 13, ins_short(P.snd[i]), flash[i] ? C_BLK : C_GOLDH, 54);
        sprintf(b, "%d", i + 1); draw_text(fb, font_ui_bin, x + 4, y + 3, b, C_SILV);
        if (gdown && hit(x, y, 60, 38, gx, gy)) { selrow = i; fire(i, 118, i == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
    }
    static const char *const pl[8] = { "KIT-", "KIT+", "SND-", "SND+", "PIT-", "PIT+", "VOL-", "VOL+" };
    for (int i = 0; i < 8; i++) {
        if (!btn(1 + i * 32, 142, 30, 24, pl[i], 0)) continue;
        if (i == 0) { kit_apply((P.kit + MS_KITS - 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        else if (i == 1) { kit_apply((P.kit + 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        else if (i == 2) { P.snd[selrow] = (uint8_t)ins_cycle(P.snd[selrow], -1); fire(selrow, 110, selrow == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        else if (i == 3) { P.snd[selrow] = (uint8_t)ins_cycle(P.snd[selrow], 1); fire(selrow, 110, selrow == 7 ? P.bassnote - SY_ROOT_MIDI : 0); }
        else if (i == 4) { if (P.pitch[selrow] > -12) P.pitch[selrow]--; fire(selrow, 110, 0); }
        else if (i == 5) { if (P.pitch[selrow] < 12) P.pitch[selrow]++; fire(selrow, 110, 0); }
        else if (i == 6) { if (P.vol[selrow] > 8) P.vol[selrow] -= 4; }
        else if (i == 7) { if (P.vol[selrow] < 123) P.vol[selrow] += 4; }
    }
}

static void ui_808(int pp, int cur)
{
    for (int k = 12; k >= 0; k--) {
        int y = 51 + (12 - k) * 7, midi = P.bassnote + k;
        int blk = midi % 12 == 1 || midi % 12 == 3 || midi % 12 == 6 || midi % 12 == 8 || midi % 12 == 10;
        fill_rect(fb, 0, y, 30, y + 6, blk ? C_CHAR2 : C_SILV);
        if (!(k & 1)) { char nb[8]; note_name(midi, nb); draw_text(fb, font_ui_bin, 2, y - 1, nb, C_BLK); }
        for (int s = 0; s < 16; s++) {
            int x = 31 + s * 14, on = P.pat[pp][7][s] && P.note[pp][s] == k;
            fill_rect(fb, x, y, x + 13, y + 6, on ? C_GOLDH : blk ? C_CHAR : C_CHAR2);
            if (s == cur) fill_rect(fb, x, y, x + 13, y + 1, C_WHITE);
        }
    }
    if (gdown && gy >= 51 && gy < 142 && gx >= 31) {
        int k = 12 - (gy - 51) / 7, s = (gx - 31) / 14;
        if (k >= 0 && k <= 12 && s >= 0 && s < 16) {
            if (P.pat[pp][7][s] && P.note[pp][s] == k) P.pat[pp][7][s] = 0;
            else { P.pat[pp][7][s] = 105; P.note[pp][s] = (uint8_t)k; fire(7, 105, k + (P.bassnote - SY_ROOT_MIDI)); }
        }
    }
    if (btn(2, 142, 22, 24, "O-", 0)) { if (P.bassnote > 21) P.bassnote -= 12; }
    if (btn(26, 142, 22, 24, "O+", 0)) { if (P.bassnote < 57) P.bassnote += 12; }
    if (btn(50, 142, 22, 24, "V-", 0)) { bv_set((bv_idx() + 8) % 9); fire(7, 105, P.bassnote - SY_ROOT_MIDI); say(bass_label()); }
    if (btn(74, 142, 22, 24, "V+", 0)) { bv_set((bv_idx() + 1) % 9); fire(7, 105, P.bassnote - SY_ROOT_MIDI); say(bass_label()); }
    if (btn(98, 142, 40, 24, bass_decay == 0 ? "SHT" : bass_decay == 1 ? "MID" : "LONG", bass_decay != 2)) { bass_decay = (bass_decay + 1) % 3; say(bass_decay == 0 ? "808 DECAY SHORT" : bass_decay == 1 ? "808 DECAY MID" : "808 DECAY LONG"); }
    if (btn(140, 142, 54, 24, "808 FFFC", 0)) { phk_apply_bass(&P, editpat, 0); say("808 F F F C"); }
    if (btn(196, 142, 54, 24, "808 FGAF", 0)) { phk_apply_bass(&P, editpat, 1); say("808 F G Ab F"); }
    (void)cur;
}

static void ui_mel(int pp, int cur)
{
    char b[24];
    for (int k = 12; k >= 0; k--) {
        int note = melpage * 12 + k, y = 51 + (12 - k) * 7;
        if (note >= MS_MEL) continue;
        int blk = note % 12 == 1 || note % 12 == 3 || note % 12 == 6 || note % 12 == 8 || note % 12 == 10;
        int ok = !mel_cb || gear_scale_ok(note, mel_cb);
        if (!(k & 1)) { note_name(12 * (P.meloct + 1) + note, b); draw_text(fb, font_ui_bin, 1, y - 1, b, ok ? (blk ? C_CHAR2 : C_SILV) : C_CHAR2); }
        for (int s = 0; s < 16; s++) {
            int x = 31 + s * 14, on = P.mel[pp][s] == note;
            fill_rect(fb, x, y, x + 13, y + 6, on ? C_GOLDH : !ok ? C_BLK : ((s >> 2) & 1 ? C_CHAR : C_CHAR2));
            if (s == cur) fill_rect(fb, x, y, x + 13, y + 1, C_WHITE);
        }
    }
    if (gdown && gy >= 51 && gy < 142 && gx >= 31) {
        int note = melpage * 12 + 12 - (gy - 51) / 7, s = (gx - 31) / 14;
        if (mel_cb) note = gear_scale_snap(note, mel_cb);
        if (note >= 0 && note < MS_MEL && s >= 0 && s < 16) {
            P.mel[pp][s] = P.mel[pp][s] == note ? MS_MEL_REST : (uint8_t)note;
            if (P.mel[pp][s] != MS_MEL_REST) mel_fire(12 * (P.meloct + 1) + note);
        }
    }
    if (btn(2, 142, 22, 24, "V-", 0)) P.melv = (uint8_t)((P.melv + 11) % 12);
    if (btn(26, 142, 22, 24, "V+", 0)) P.melv = (uint8_t)((P.melv + 1) % 12);
    if (btn(50, 142, 48, 24, "SCALE", mel_cb != 0)) { mel_cb = (mel_cb + 1) % 3; say(mel_cb == 0 ? "COWBELL OFF" : mel_cb == 1 ? "808 COWBELL MINOR" : "808 COWBELL PHRYGIAN"); }
    if (btn(100, 142, 40, 24, melpage ? "HIGH" : "LOW", melpage)) melpage ^= 1;
    if (btn(142, 142, 22, 24, "O-", 0)) { if (P.meloct > 2) P.meloct--; }
    if (btn(166, 142, 22, 24, "O+", 0)) { if (P.meloct < 5) P.meloct++; }
    if (btn(190, 142, 32, 24, "CLR", 0)) { memset(P.mel[pp], MS_MEL_REST, MS_STEPS); say("MELODY CLEARED"); }
    if (btn(224, 142, 30, 24, "HOOK", 0)) {
        phk_apply_hook(&P, editpat, hook_sel);
        sprintf(b, "HOOK %s", PHK_HOOK_NAME[hook_sel]); say(b);
        hook_sel = (hook_sel + 1) % PHK_HOOKS;
    }
}

static void ui_song(void)
{
    char b[48];
    draw_text(fb, font_ui_bin, 4, 30, "SONG CHAIN - TAP A SLOT", C_GOLD);
    for (int i = 0; i < 16; i++) {
        int x = 3 + (i & 7) * 31, y = 44 + (i >> 3) * 32, used = i < P.chainlen;
        fill_rect(fb, x, y, x + 29, y + 30, used ? (playing && P.songmode && i == chainpos ? C_GOLD : C_PURPH) : C_CHAR);
        bframe(x, y, 29, 30, used ? C_GOLD : C_PURP);
        char l[2] = { used ? (char)('A' + (P.chain[i] < MS_PATS ? P.chain[i] : 0)) : '-', 0 };
        draw_text_c(fb, font_ui_bin, x + 14, y + 11, l, used ? C_GOLDH : C_CHAR2);
        if (gdown && hit(x, y, 29, 30, gx, gy)) { if (!used) { for (int j = P.chainlen; j <= i; j++) P.chain[j] = (uint8_t)editpat; P.chainlen = i + 1; } else P.chain[i] = (uint8_t)((P.chain[i] + 1) % MS_PATS); }
    }
    if (btn(2, 114, 66, 24, P.songmode ? "SONG:ON" : "SONG:OFF", P.songmode)) { P.songmode ^= 1; say(P.songmode ? "SONG PLAYS THE CHAIN" : "LOOP ONE PATTERN"); }
    if (btn(70, 114, 34, 24, "LEN-", 0)) { if (P.chainlen > 1) P.chainlen--; }
    if (btn(106, 114, 34, 24, "LEN+", 0)) { if (P.chainlen < 16) { P.chain[P.chainlen] = (uint8_t)editpat; P.chainlen++; } }
    sprintf(b, "LEN %d", P.chainlen); draw_text_c(fb, font_ui_bin, 160, 122, b, C_SILV);
    if (btn(182, 114, 70, 24, "PHONK 132", 0)) phonk_house_load();
    draw_text_fit(fb, font_ui_bin, 128, 146, "TAP A SLOT TO CHANGE ITS PATTERN", C_CHAR2, 248);
}

static void ui_mix(void)
{
    char b[48];
    if (mixpage == 0) {
        static const char *const mn[8] = { "1 KICK", "2 SNARE", "3 CLAP", "4 HAT", "5 O-HAT", "6 RIM", "7 PERC", "8 808" };
        for (int i = 0; i < 8; i++) {
            int x = 2 + (i & 3) * 63, y = 52 + (i >> 2) * 26;
            if (btn(x, y, 60, 24, mn[i], selrow == i)) selrow = i;
        }
        int v = P.vol[selrow]; int d = gear_send_dirt(P.row_fx_send[selrow]), e = gear_send_echo(P.row_fx_send[selrow]);
        draw_text(fb, font_ui_bin, 4, 112, "LVL", C_GOLD);
        fill_rect(fb, 34, 106, 150, 130, C_CHAR); bframe(34, 106, 116, 24, C_PURP);
        fill_rect(fb, 35, 107, 35 + 114 * v / 127, 129, selrow == 7 ? C_RED : C_GOLD);
        if (gheld && hit(34, 106, 116, 24, gx, gy)) { int nv = (gx - 35) * 127 / 114; if (nv < 0) nv = 0; if (nv > 127) nv = 127; P.vol[selrow] = (uint8_t)nv; }
        sprintf(b, "%d", v); draw_text(fb, font_ui_bin, 156, 112, b, C_SILV);
        if (btn(178, 106, 32, 24, "M", (row_mute >> selrow) & 1)) { row_mute ^= 1 << selrow; }
        if (btn(214, 106, 38, 24, "S", (row_solo >> selrow) & 1)) { row_solo ^= 1 << selrow; }
        draw_text(fb, font_ui_bin, 4, 140, "DIRT", C_GOLD);
        fill_rect(fb, 38, 134, 118, 158, C_CHAR); bframe(38, 134, 80, 24, C_PURP);
        if (d) fill_rect(fb, 39, 135, 39 + 78 * d / 15, 157, C_RED);
        if (gheld && hit(38, 134, 80, 24, gx, gy)) { int nd = (gx - 39) * 16 / 78; if (nd < 0) nd = 0; if (nd > 15) nd = 15; P.row_fx_send[selrow] = (uint8_t)((nd << 4) | e); }
        draw_text(fb, font_ui_bin, 124, 140, "ECHO", C_GOLD);
        fill_rect(fb, 172, 134, 252, 158, C_CHAR); bframe(172, 134, 80, 24, C_PURP);
        if (e) fill_rect(fb, 173, 135, 173 + 78 * e / 15, 157, C_GOLD);
        if (gheld && hit(172, 134, 80, 24, gx, gy)) { int ne = (gx - 173) * 16 / 78; if (ne < 0) ne = 0; if (ne > 15) ne = 15; P.row_fx_send[selrow] = (uint8_t)((d << 4) | ne); }
        sprintf(b, "D%d E%d", d, e); draw_text_fit(fb, font_ui_bin, 128, 160, b, C_SILV, 248);
    } else {
        draw_text(fb, font_ui_bin, 4, 54, "BUS FX AND MASTER", C_GOLD);
        if (btn(2, 66, 122, 24, P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12B" : "GRIT 8B", P.grit_mode != 0)) { P.grit_mode = (uint8_t)((P.grit_mode + 1) % 3); gear_refresh(); say(P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12-BIT" : "GRIT 8-BIT"); }
        if (btn(130, 66, 122, 24, bass_decay == 0 ? "DECAY SHT" : bass_decay == 1 ? "DECAY MID" : "DECAY LONG", bass_decay != 2)) { bass_decay = (bass_decay + 1) % 3; say(bass_decay == 0 ? "808 DECAY SHORT" : bass_decay == 1 ? "808 DECAY MID" : "808 DECAY LONG"); }
        if (btn(2, 92, 122, 24, vinyl_on ? "VINYL ON" : "VINYL OFF", vinyl_on)) {
            vinyl_on ^= 1; if (playing) vinyl_start();
            say(vinyl_on ? "VINYL TEXTURE ON" : "VINYL TEXTURE OFF");
        }
        draw_text(fb, font_ui_bin, 4, 122, "MST", C_GOLD);
        fill_rect(fb, 34, 114, 150, 138, C_CHAR); bframe(34, 114, 116, 24, C_PURP);
        fill_rect(fb, 35, 115, 35 + 114 * (P.master > 127 ? 127 : P.master) / 127, 137, C_GOLDH);
        if (gheld && hit(34, 114, 116, 24, gx, gy)) {
            int nv = (gx - 35) * 127 / 114; if (nv < 0) nv = 0; if (nv > 127) nv = 127;
            if (nv != P.master) { P.master = (uint8_t)nv; snd_master(P.master); }
        }
        sprintf(b, "%d", P.master); draw_text(fb, font_ui_bin, 156, 122, b, C_GOLDH);
        draw_text_fit(fb, font_ui_bin, 128, 148, "DRAG MASTER. BUS FX APPLY TO THE SONG.", C_CHAR2, 248);
    }
}

static void ui_tape(void)
{
    char b[48];
    draw_text(fb, font_ui_bin, 4, 54, "TAPE DECK - FOUR TRACK COLOUR", C_GOLD);
    for (int i = 0; i < 5; i++) if (btn(3 + i * 50, 68, 48, 24, TAPE_NAMES[i], P.tape == i)) { tape_apply(i); say(TAPE_NAMES[i]); }
    draw_text_fit(fb, font_ui_bin, 128, 98, TAPE_DESC[P.tape < 5 ? P.tape : 0], C_GOLDH, 248);
    draw_text(fb, font_ui_bin, 4, 110, "SCREWED SPEED - TAPE SLOWED DOWN", C_GOLD);
    if (btn(3, 122, 76, 24, "SPEED 100", P.screwed_speed == 0)) { P.screwed_speed = 0; say("SPEED 100%"); }
    if (btn(89, 122, 76, 24, "SPEED 85", P.screwed_speed == 1)) { P.screwed_speed = 1; say("SCREWED 85%"); }
    if (btn(175, 122, 76, 24, "SPEED 75", P.screwed_speed == 2)) { P.screwed_speed = 2; say("SCREWED 75%"); }
    draw_text_fit(fb, font_ui_bin, 128, 154, "WARM = TAPE SAT + SOFT CLIP ON DRUMS", C_CHAR2, 248);
    (void)b;
}

static void ui_files(void)
{
    char b[32];
    draw_text(fb, font_ui_bin, 4, 30, "TRACK LIST", C_GOLD);
    const char *st = sd_ok() ? "SD CARD" : "THIS RUN ONLY";
    draw_text_fit(fb, font_ui_bin, 200, 30, st, sd_ok() ? C_SILV : C_GOLDH, 104);
    if (trkpage < 0 || trkpage > 1) trkpage = 0;
    for (int i = 0; i < 4; i++) {
        int slot = trkpage * 4 + i, y = 40 + i * 24, on = slot == trkslot;
        fill_rect(fb, 2, y, 166, y + 24, on ? C_PURPH : C_CHAR); bframe(2, y, 164, 24, on ? C_GOLD : C_PURP);
        sprintf(b, "%02d", slot + 1); draw_text(fb, font_ui_bin, 7, y + 8, b, on ? C_GOLDH : C_GOLD);
        if (trkused[slot]) draw_text_fit(fb, font_ui_bin, 96, y + 8, trkname[slot][0] ? trkname[slot] : "SAVED", on ? C_GOLDH : C_SILV, 116);
        else draw_text(fb, font_ui_bin, 32, y + 8, "EMPTY", C_CHAR2);
        if (btn(170, y, 38, 24, "SAVE", 0)) { trkslot = slot; trk_save(slot); }
        if (btn(212, y, 42, 24, "LOAD", 0)) { trkslot = slot; trk_load(slot); }
        if (gdown && hit(2, y, 164, 24, gx, gy)) trkslot = slot;
    }
    if (btn(2, 138, 36, 24, "PREV", 0)) { trkpage = 0; if (trkslot > 3) trkslot = 0; }
    if (btn(40, 138, 36, 24, "NEXT", 0)) { trkpage = 1; if (trkslot < 4) trkslot = 4; }
    if (btn(80, 138, 52, 24, "NEW TRK", 0)) { transport(0); default_project(); grv = 0; say("NEW TRACK"); }
    if (btn(134, 138, 46, 24, "NAME", 0)) { transport(0); rename_track(); }
    int out = btn(182, 138, 46, 24, "OUT", 0);
    sprintf(b, "%d/2", trkpage + 1); draw_text_c(fb, font_ui_bin, 240, 146, b, C_SILV);
    if (out) leave_now = 1;
}

static void ui_key(void)
{
    char b[48];
    static const char *const mn[3] = { "KEYS", "BASS", "BONE" };
    for (int i = 0; i < 3; i++) if (btn(3 + i * 84, 52, 82, 24, mn[i], kmode == i)) { keys_stop(); kmode = i; }
    if (kmode == 2) {
        draw_text(fb, font_ui_bin, 4, 79, "BONE SAMPLER - TAP A PAD", C_GOLD);
        for (int i = 0; i < 12; i++) {
            int x = 3 + (i & 3) * 63, y = 88 + (i >> 2) * 26;
            int on = gheld && hit(x, y, 60, 24, gx, gy);
            fill_rect(fb, x, y, x + 60, y + 24, on ? C_GOLD : C_PURPH); bframe(x, y, 60, 24, C_GOLD);
            draw_text_fit(fb, font_ui_bin, x + 30, y + 8, BONE_NAME[i], on ? C_BLK : C_GOLDH, 56);
            if (gdown && hit(x, y, 60, 24, gx, gy)) { snd_sample_ch(14, bone + i * BN, BN & ~3, 0, sy_rate(bpitch) * gear_speed_pct(P.screwed_speed) / 100, 110, 64, 0); say(BONE_NAME[i]); }
        }
    } else {
        int v = kmode; int *vs = &kvoice[v], n = v ? 8 : 12;
        if (btn(3, 78, 24, 24, "<", 0)) { keys_stop(); *vs = (*vs + n - 1) % n; }
        if (btn(229, 78, 24, 24, ">", 0)) { keys_stop(); *vs = (*vs + 1) % n; }
        draw_text_fit(fb, font_ui_bin, 128, 86, v ? BASSV_NAME[*vs] : KEY_NAME[*vs], C_GOLDH, 198);
        int ky = 106, kh = 36, kcur = -1;
        for (int i = 0; i < 8; i++) { int x = 4 + i * 31; fill_rect(fb, x, ky, x + 30, ky + kh, keyhold == WKEY[i] ? C_GOLD : C_SILV); bframe(x, ky, 30, kh, C_CHAR); }
        for (int j = 0; j < 5; j++) { int x = 4 + BKEY_AT[j] * 31 - 9; fill_rect(fb, x, ky, x + 18, ky + 22, keyhold == BKEY_SEMI[j] ? C_GOLDH : C_BLK); bframe(x, ky, 18, 22, C_CHAR2); }
        if (gheld && gy >= ky && gy < ky + kh && gx >= 4 && gx < 252) {
            for (int j = 0; j < 5 && kcur < 0; j++) { int x = 4 + BKEY_AT[j] * 31 - 9; if (gy < ky + 22 && gx >= x && gx < x + 18) kcur = BKEY_SEMI[j]; }
            if (kcur < 0) { int i = (gx - 4) / 31; if (i > 7) i = 7; kcur = WKEY[i]; }
        }
        if (kcur != keyhold) { if (kcur < 0) keys_stop(); else { if (keyhold >= 0) snd_stop(8); keyhold = kcur; key_on(kcur); } }
        if (btn(3, 142, 40, 24, "OCT-", 0) && koct[v] > (v ? 1 : 2)) { keys_stop(); koct[v]--; }
        if (btn(45, 142, 40, 24, "OCT+", 0) && koct[v] < (v ? 4 : 6)) { keys_stop(); koct[v]++; }
        { char nb[8]; note_name(12 * (koct[v] + 1), nb); sprintf(b, "C=%s", nb); } draw_text(fb, font_ui_bin, 90, 150, b, C_GOLD);
        if (v) { int on = P.bassv == *vs; if (btn(126, 142, 126, 24, on ? "BASS: THIS VOICE" : "BASS: 808 SAMPLE", on)) { if (on) P.bassv = 0xFF; else P.bassv = (uint8_t)*vs; } }
        else draw_text_fit(fb, font_ui_bin, 190, 150, rec && playing ? "RECORDING" : "HOLD A KEY", rec && playing ? C_RED : C_SILV, 124);
    }
}

static void ui_voc(void)
{
    char b[48];
    static const char *const RN[4] = { "6K", "4K", "8K", "3K" };
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0, rate = VOC_RATE[mode];
    if (btn(2, 52, 48, 24, "TAKE 1", voc_slot == 0)) { if (voc_rec) voc_rec_end(); if (voc_play) { snd_stop(10); voc_play = 0; } voc_slot = 0; }
    if (btn(52, 52, 48, 24, "TAKE 2", voc_slot == 1)) { if (voc_rec) voc_rec_end(); if (voc_play) { snd_stop(10); voc_play = 0; } voc_slot = 1; }
    sprintf(b, "RATE %s", RN[mode]); if (btn(102, 52, 72, 24, b, 0)) { if (!voc_rec) P.vocal_rate_mode = (uint8_t)((P.vocal_rate_mode + 1) % VOC_RATES); }
    draw_text_fit(fb, font_ui_bin, 216, 60, sd_ok() ? "SD+RAM" : "RAM", C_SILV, 62);
    sprintf(b, "MIC TAKE %s  %s  %d.%d-%d.%dS", RN[mode], (P.vocal_flags & 1) ? "REV" : "FWD", P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10);
    draw_text_fit(fb, font_ui_bin, 128, 80, b, C_GOLD, 248);
    fill_rect(fb, 3, 88, 253, 112, C_CHAR); bframe(3, 88, 250, 24, C_PURP);
    for (int i = 0; i < 64; i++) {
        if (voc_len <= 0 && !voc_rec) continue;
        int h = voc_hist[i] * 20 / 128; if (h < 1 && voc_hist[i]) h = 1;
        if (h > 0) fill_rect(fb, 6 + i * 3, 110 - h, 8 + i * 3, 110, (voc_rec && i == (int)(venc.nsamples * 64u / (voc_limit ? voc_limit : 1))) ? C_WHITE : C_GOLD);
    }
    if (voc_rec) { int p = (int)(venc.nsamples * 246 / (voc_limit ? voc_limit : 1)); fill_rect(fb, 5, 109, 5 + p, 111, C_RED); }
    else if (voc_len <= 0) draw_text_c(fb, font_ui_bin, 128, 94, "NO TAKE - TAP REC", C_CHAR2);
    else { fill_rect(fb, 88, 90, 168, 104, C_CHAR); sprintf(b, "%d.%d S  %dK", (int)(voc_samp / (u32)rate), (int)(voc_samp % (u32)rate) * 10 / rate, voc_len / 1024); draw_text_c(fb, font_ui_bin, 128, 93, b, C_SILV); }
    if (btn(3, 116, 48, 24, voc_rec ? "STOP" : "REC", voc_rec)) { if (voc_rec) voc_rec_end(); else voc_rec_begin(); }
    if (btn(53, 116, 48, 24, voc_play ? "STOP" : "PLAY", voc_play)) voc_play_toggle();
    if (btn(103, 116, 38, 24, "REV", P.vocal_flags & 1)) P.vocal_flags ^= 1;
    if (btn(143, 116, 34, 24, "PIT-", 0)) { if (P.vocal_pitch > -12) P.vocal_pitch--; }
    if (btn(179, 116, 34, 24, "PIT+", 0)) { if (P.vocal_pitch < 12) P.vocal_pitch++; }
    sprintf(b, "P%+d", P.vocal_pitch); draw_text(fb, font_ui_bin, 218, 124, b, C_GOLDH);
    if (btn(3, 142, 46, 24, "LOAD", 0)) { int r = voc_store_load(voc_slot); if (r == 0) { voc_len = (int)vslot[voc_slot].nblocks * VOC_BBYTES; voc_samp = vslot[voc_slot].samples; vsay("TAKE LOADED"); } else vsay(r == 2 ? "BAD TAKE - CRC" : "SLOT EMPTY"); }
    if (btn(51, 142, 46, 24, "SAVE", 0)) { int r = voc_store_save(voc_slot); vsay(r == 0 ? "SAVED TO SD" : r == 1 ? "SAVED TO RAM" : r == 4 ? "TAKE 2 NEEDS SD" : r == 5 ? "SD WRITE ERROR" : "RECORD FIRST"); }
    if (btn(99, 142, 38, 24, "IN+", 0)) { if (P.vocal_trim_start + 10 < P.vocal_trim_end) P.vocal_trim_start += 10; }
    if (btn(139, 142, 38, 24, "OUT-", 0)) { if (P.vocal_trim_end > P.vocal_trim_start + 10) P.vocal_trim_end -= 10; }
    sprintf(b, "%d.%d-%d.%d", P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10); draw_text_fit(fb, font_ui_bin, 216, 150, b, C_SILV, 72);
}

static int ui_page(int v)
{
    if (v == V_PRESS) return 0;
    if (v >= V_SEQ && v <= V_MEL) return 1;
    if (v == V_SNG) return 2;
    if (v == V_MIX || v == V_TAPE) return 3;
    if (v == V_KEY || v == V_VOC) return 4;
    return 5;
}
static void ui_open_page(int p)
{
    switch (p) {
    case 0: switch_tab(V_PRESS); break;
    case 1: switch_tab(last_make); break;
    case 2: switch_tab(V_SNG); break;
    case 3: switch_tab(V_MIX); break;
    case 4: switch_tab(last_live); break;
    default: switch_tab(V_FILES); break;
    }
}
static void ui_topbar(int page)
{
    static const char *const pn[6] = { "PRESS", "MAKE", "SONG", "MIX", "LIVE", "FILES" };
    for (int i = 0; i < 6; i++) {
        int x = 2 + i * 42;
        if (btn(x, 0, 40, 24, pn[i], page == i)) ui_open_page(i);
    }
}
static void ui_subtabs(void)
{
    if (view >= V_SEQ && view <= V_MEL) {
        static const char *const mn[4] = { "SEQ", "PAD", "808", "MEL" };
        for (int i = 0; i < 4; i++) if (btn(2 + i * 62, 26, 60, 24, mn[i], view == V_SEQ + i)) switch_tab(V_SEQ + i);
    } else if (view == V_MIX || view == V_TAPE) {
        if (btn(2, 26, 82, 24, "CHAN", view == V_MIX && mixpage == 0)) { switch_tab(V_MIX); mixpage = 0; }
        if (btn(86, 26, 84, 24, "MASTER", view == V_MIX && mixpage == 1)) { switch_tab(V_MIX); mixpage = 1; }
        if (btn(172, 26, 82, 24, "TAPE", view == V_TAPE)) { switch_tab(V_TAPE); mixpage = 0; }
    } else if (view == V_KEY || view == V_VOC) {
        if (btn(2, 26, 124, 24, "KEYS", view == V_KEY)) switch_tab(V_KEY);
        if (btn(128, 26, 124, 24, "VOCAL", view == V_VOC)) switch_tab(V_VOC);
    }
}
static const char *ui_context(void)
{
    static char c[28];
    c[0] = 0;
    if (view == V_PRESS) return "TAPE PRESS";
    if (view == V_SEQ) { sprintf(c, "M01 %02d SW%d", grv + 1, P.swing); return c; }
    if (view == V_PAD) { sprintf(c, "R%d %s", selrow + 1, ins_short(P.snd[selrow])); return c; }
    if (view == V_808) return bass_label();
    if (view == V_MEL) return KEY_NAME[P.melv % 12];
    if (view == V_SNG) { sprintf(c, "LEN %d", P.chainlen); return c; }
    if (view == V_MIX) { if (mixpage) return "MASTER"; sprintf(c, "CH %d", selrow + 1); return c; }
    if (view == V_FILES) return sd_ok() ? "SD CARD" : "RAM";
    if (view == V_TAPE) return TAPE_NAMES[P.tape < 5 ? P.tape : 0];
    if (view == V_KEY) return kmode == 0 ? "KEYS" : kmode == 1 ? "BASS" : "BONE";
    if (view == V_VOC) return voc_msg;
    return "";
}
static void ui_bottombar(void)
{
    char b[32];
    fill_rect(fb, 0, 166, 256, 167, C_GOLD);
    fill_rect(fb, 0, 167, 256, 192, C_CHAR);
    if (btn(2, 168, 38, 24, playing ? "STOP" : "PLAY", playing)) transport(!playing);
    if (btn(42, 168, 28, 24, "REC", rec)) { rec ^= 1; say(rec ? "REC ON - LIVE KEYS SAVE" : "REC OFF"); }
    if (btn(72, 168, 22, 24, "-", 0)) set_bpm(P.bpm - 2);
    sprintf(b, "%d", P.bpm); draw_text_c(fb, font_ui_bin, 106, 176, b, C_GOLDH);
    if (btn(120, 168, 22, 24, "+", 0)) set_bpm(P.bpm + 2);
    if (msg_t > 0) {
        fill_rect(fb, 144, 168, 256, 192, RGB15(4, 2, 8)); bframe(144, 168, 112, 24, C_GOLD);
        draw_text_fit(fb, font_ui_bin, 200, 175, msg, C_GOLDH, 102);
        return;
    }
    sprintf(b, "PAT %c", 'A' + (editpat % MS_PATS));
    if (btn(144, 168, 36, 24, b, 0)) editpat = (editpat + 1) % MS_PATS;
    draw_text_fit(fb, font_ui_bin, 219, 171, P.name[0] ? P.name : "UNTITLED", C_GOLDH, 68);
    draw_text_fit(fb, font_ui_bin, 219, 180, ui_context(), C_SILV, 68);
}
static void draw_bottom(void)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(1 + y / 64, 1 + y / 96, 3 + y / 32));
    ui_topbar(ui_page(view));
    ui_subtabs();
    int pp = editpat, cur = (playing && vpat == pp) ? vstep : -1;
    if (view == V_PRESS) ui_press();
    else if (view == V_SEQ) ui_seq(pp, cur);
    else if (view == V_PAD) ui_pad();
    else if (view == V_808) ui_808(pp, cur);
    else if (view == V_MEL) ui_mel(pp, cur);
    else if (view == V_SNG) ui_song();
    else if (view == V_MIX) ui_mix();
    else if (view == V_FILES) ui_files();
    else if (view == V_TAPE) ui_tape();
    else if (view == V_KEY) ui_key();
    else if (view == V_VOC) ui_voc();
    ui_bottombar();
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
    box(-0.9f, 0.02f, -2.5f, -0.84f, 0.045f, -0.2f, 16, 14, 18);
    box(-0.9f, 0.02f, -0.26f, 2.5f, 0.045f, -0.2f, 16, 14, 18);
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
static int leave_now;
void studio_run(u16 *sub, int player)
{
    (void)player;
    int dimWas = night_dim;
    night_dim = 0;                                               // the studio has its own light: no street dimming
    fb = ui_back;
    subfb = sub;
    if (!inited) {
        if (!booted) {
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
            draw_text_c(fb, font_big_bin, 128, 62, "CRYPT STUDIO", RGB15(31, 26, 8));
            draw_text_c(fb, font_ui_bin, 128, 84, "RENDERING THE CRYPT GEAR...", RGB15(20, 20, 23));
            ui_flip(sub);
        }
        studio_boot();
        memset(vslot, 0, sizeof vslot); voc_ram_slot = -1; voc_len = 0; voc_samp = 0; voc_slot = 0; voc_msg[0] = 0; strcpy(voc_msg, "HOLD REC AND SPEAK");
        trk_scan(); inited = 1;
    }
    { static int opened = 0; if (!opened) { opened = 1; view = V_PRESS; } }
    tSign = load_pal16(fa_crypt_bin, 128, 64);
    snd_master(P.master);
    glClearColor(2, 1, 4, 31);
    leave_now = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        if (kd & (KEY_B | KEY_START)) break;
        if (kd & KEY_X) transport(!playing);
        Mailbox *mb = MAILBOX;
        int pen = (mb->magic == MB_MAGIC_ARM7) && (mb->keyxy & KEY_TOUCH) ? 1 : 0;
        int tx = mb->px, ty = mb->py;
        if (tx < 0 || tx > 255 || ty < 0 || ty > 191) pen = 0;
        gdown = 0;
        if (pen) { gx = tx; gy = ty; }
        if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp); gx = tp.px; gy = tp.py; gdown = 1; }
        gheld = pen;
        seq_frame();
        keys_env();
        voc_pump_frame();
        if (!pen && keyhold >= 0) keys_stop();
        if (msg_t > 0) msg_t--;
        for (int i = 0; i < 8; i++) if (flash[i] > 0) flash[i]--;
        env_tick();
        draw_bottom();
        room_draw();
        if (leave_now) { leave_now = 0; break; }
        ui_flip(sub);
        swiWaitForVBlank();
    }
    voc_leave();
    keys_stop();
    playing = 0; for (int c = 0; c < 16; c++) snd_stop(c);
    if (tSign) { glDeleteTextures(1, &tSign); tSign = 0; }
    snd_master(127);
    night_dim = dimWas;
    glClearColor(4, 4, 8, 31);
}

// ---------------------------------------------------------------- the studio's sounds for the block (phonk.c)
const int8_t *studio_drum(int id, int *len_out)
{
    if (id < 0 || id >= SY_N) id = 0;
    if (len_out) *len_out = SY_LEN[id] & ~3;
    return wav + wavoff[id];
}
const int8_t *studio_key(int i) { return kw[i < 0 ? 0 : i % 20]; }
int studio_note_hz(int midi) { return key_hz(midi); }
const uint8_t *studio_kit_snd(int kit) { return KIT_SND[kit < 0 ? 0 : kit % MS_KITS]; }
const char *studio_track_name(void) { return P.name[0] ? P.name : "CRYPT SESSION"; }
// The radio: run the track that is in the Crypt Studio (P) out in the world. phonk.c owns the switch between
// this and the block's own phonk tracks; the studio owns the sequencer, so it ticks it when asked.
// The radio carries the project's master level (restored to 127 when it stops) and starts only once: world.c
// calls phonk_radio(1) and then bgm_start(), and both reach this function in the same frame.
void studio_radio_start(void) { if (booted) { snd_master(P.master > 127 ? 127 : P.master); if (!playing) transport(1); } }
void studio_radio_stop(void) { if (booted) { transport(0); snd_master(127); } }
void studio_radio_tick(void)
{
    if (!playing) return;
    seq_frame(); keys_env(); env_tick();
}
