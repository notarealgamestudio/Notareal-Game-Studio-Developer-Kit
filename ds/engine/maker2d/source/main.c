// SOMARI MAKER v2 - a 2D level-maker for the DS with Sonic-style spin/loop physics. NOTAREAL Game Studio Dev Kit engine "maker2d".
// Bottom screen = editor (3DS-maker style: toolbar, drag-to-pan grid, minimap, item bag), top screen = level preview / live play.
// Modes: title, main menu, 8 build slots (+ export/import), 40-level campaign, random 100-lives challenge, credits.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fat.h>
#include "nrg.h"
#include "../../common/nrlogic.h"
#include "font_bin.h"
#include "art_bin.h"
#include "pal_bin.h"
#include "sky_bin.h"

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_master(int vol);
void snd_input(void);
void snd_stop(int ch);
extern touchPosition snd_touch;
extern u16 snd_keys;   // the ARM7 key word: X, Y and the pen bit are only true here
extern const unsigned char nr_gamedata[];

#include "mk_draw.h"
#include "mk_art.h"
#include "mk_game.h"
#include "mk_levels.h"
#include "mk_music.h"

enum { M_TITLE, M_MENU, M_SLOTS, M_CAMP, M_CHAL, M_CRED, M_EDIT, M_SET, M_KEYB, M_PLAY, M_LESSON, M_CODE };
static int lesson_sel, lesson_open;
enum { C_TEST, C_SLOT, C_CAMP, C_CHAL };
static Slot S[NSLOT], W, CW;      // the eight saved levels; W = level being edited; CW = generated campaign/challenge level
static Slot SUB, PSUB; static int ed_area;   // SUB: the area not being edited (sub area); PSUB: the sub area of the level in play
static int mode, sel, unlocked, hero_sel, ban_t, jt, confirm_t, discard_t, play_ctx, camp_sel, music_on = 1, music_sel, p_music, play_paused, pause_sel;   // music_sel: 0 AUTO, 1..NSONG fixed song, NSONG+1 OFF; p_music: the course's own choice
static char hname[2][17] = { "SOMARI", "SONICHU" };
static char savepath[128]; static int saveok;
static u16 *tbuf[2]; static int tback = 1; static volatile int vbl_count;
static void vbl_isr(void) { vbl_count++; }
#define TOPFB (tbuf[tback])
static int kh_, kd_, pheld, pdown, prel, tx_ = -50, ty_ = -50, lastx, lasty;

// ---- progress (saved): campaign clears + best times, challenge stats
// ccleared[k] carries three things in one byte: bit0 = the course is cleared, bit1 = medal one, bit2 = medal two (the
// hidden one). Old saves already used the byte as a plain flag, so every bit test of the whole byte still reads true.
typedef struct { char magic[10]; u8 unlocked, hero; u8 ccleared[NCAMP]; u16 cbest[NCAMP]; u16 ch_runs, ch_levels, ch_clears, ch_best; u8 lessons; } SaveX;
typedef struct { char magic[10]; u8 unlocked, hero; u8 ccleared[NCAMP]; u16 cbest[NCAMP]; u16 ch_runs, ch_levels, ch_clears, ch_best; } SaveX_OLD;   // a save from before the lessons
static SaveX X;
#define MEDALS_TOTAL (NCAMP * 2)
static int medal_bits(int k) { return k < 0 || k >= NCAMP ? 0 : ((X.ccleared[k] >> 1) & 3); }
static int medal_count(void) { int n = 0; for (int k = 0; k < NCAMP; k++) n += (medal_bits(k) & 1) + ((medal_bits(k) >> 1) & 1); return n; }
static int lesson_done(int i) { return (X.lessons >> i) & 1; }
static int lessons_done(void) { int n = 0; for (int i = 0; i < 8; i++) n += lesson_done(i); return n; }
static int ch_lives, ch_level, ch_over, ch_last_deaths, ch_this_clears;

// ---- debug probes for the headless test (read with nm + a RAM dump)
__attribute__((used)) volatile int dbg_song, dbg_mnote_v, dbg_keys, dbg_onlift, dbg_mode, dbg_px, dbg_py, dbg_coins, dbg_pw, dbg_slots, dbg_unlocked, dbg_win, dbg_bosses, dbg_dead, dbg_item, dbg_cleared, dbg_nlev, dbg_star, dbg_gfrm, dbg_pf, dbg_t_all, dbg_t_max, dbg_roll, dbg_loop, dbg_vx, dbg_ctx, dbg_lives, dbg_camx, dbg_tab, dbg_zoom, dbg_sx, dbg_undo, dbg_theme, dbg_vy, dbg_ground, dbg_unlock_all, dbg_len, dbg_tube, dbg_btype, dbg_bx, dbg_by, dbg_thrown, dbg_score, dbg_shield, dbg_drop, dbg_combo, dbg_bmusic, dbg_cond, dbg_etool, dbg_fx, dbg_fxid, dbg_boxes, dbg_reset;

// ---- sound
static int kill_at[16], rr;
static void beep(int duty, int hz, int vol, int fr) { int ch = 12 + (rr ^= 1); snd_psg_ch(ch, duty, hz, vol, 64); kill_at[ch] = gfrm + fr; }
static void noise(int hz, int fr) { snd_noise_ch(15, hz, 90, 64); kill_at[15] = gfrm + fr; }
static void sfx_jump(void) { beep(2, 620 + (phero ? 120 : 0), 70, 7); }
static void sfx_coin(void) { beep(1, 1568, 60, 8); }
static void sfx_stomp(void) { noise(2600, 5); }
static void sfx_hurt(void) { beep(4, 180, 90, 20); }
static void sfx_goal(void) { beep(2, 1046, 80, 30); }
static void sfx_power(void) { beep(2, 880, 80, 16); }
static void sfx_boss(void) { noise(700, 10); beep(4, 150, 80, 10); }
static void sfx_spring(void) { beep(3, 440, 80, 10); }
static void sfx_shoot(void) { beep(3, 1200, 50, 5); }
static void sfx_bump(void) { beep(3, 200, 70, 4); }
static void sfx_rev(int c) { beep(3, 300 + c * 22, 60, 5); }
static void sfx_dash(void) { noise(1500, 8); beep(2, 900, 70, 8); }
static void sfx_roll(void) { beep(3, 520, 50, 5); }
static void ui_tap(void) { beep(2, 900, 40, 3); }
// Soundfrog-style placed sound effects: each FX id is a tiny run of PSG notes (the last one is a noise thud).
static const u16 FXJ[FX_N][6] = {
    { 880, 660, 440, 330, 0, 0 }, { 1200, 1600, 0, 0, 0, 0 }, { 1568, 0, 0, 0, 0, 0 }, { 1800, 900, 1800, 900, 0, 0 },
    { 196, 196, 220, 196, 0, 0 }, { 523, 659, 784, 1046, 1318, 0 }, { 0, 0, 0, 0, 0, 0 } };
static int fx_jt, fx_ji; static const u16 *fx_jp;
static void fx_play(int id) { if (id < 0 || id >= FX_N) id = 0; fx_ji = 0; fx_jt = 0; fx_jp = FXJ[id]; if (id == 6) { noise(700, 5); fx_jp = 0; } }
static void fx_tick(void)
{
    if (!fx_jp) return; if (fx_jt > 0) { fx_jt--; return; }
    if (!fx_jp[fx_ji]) { fx_jp = 0; return; }
    beep(fx_jp[fx_ji] < 300 ? 4 : 2, fx_jp[fx_ji], 75, 4); fx_jt = 4; fx_ji++;
}
static const u16 JING[] = { 523, 659, 784, 1046, 784, 1046, 1318, 0 };
static const char *music_lbl(void) { static char b[24]; if (music_sel == 0) return "MUSIC: AUTO"; if (music_sel > NSONG) return "MUSIC: OFF"; sprintf(b, "%d %s", music_sel, SONG_NAME[music_sel - 1]); return b; }
static void music_apply(void) { music_on = music_sel <= NSONG; mus_on = music_on; mus_fixed = music_sel >= 1 && music_sel <= NSONG ? music_sel - 1 : -1; if (!mus_on) mus_off(); else { mus_ctx = mus_ctx < 0 ? 6 : mus_ctx; mus_song = -1; mus_set(6); } }
static void music_level_apply(int lv)
{
    if (lv == 0) { mus_on = music_sel <= NSONG; mus_fixed = music_sel >= 1 && music_sel <= NSONG ? music_sel - 1 : -1; }
    else if (lv <= NSONG) { mus_on = 1; mus_fixed = lv - 1; }
    else { mus_on = 0; mus_fixed = -1; }
}
static void jingle_tick(void) { if (jt > 0) { int i = (60 - jt) / 7; if ((60 - jt) % 7 == 0 && JING[i]) beep(2, JING[i], 80, 6); jt--; } }

// ---- save file: <rom>.sav next to the ROM (progress + eight slots); level files <rom>_lvN.nrl for export/import
static void save_path(int argc, char **argv)
{
    char *dot; savepath[0] = 0;
    if (argc < 1 || !argv[0] || strlen(argv[0]) < 4 || strlen(argv[0]) > 110) return;
    strcpy(savepath, argv[0]); dot = strrchr(savepath, '.'); if (dot) strcpy(dot, ".sav"); else strcat(savepath, ".sav");
}
// ---- the optional sub area (a second room behind a warp pipe). It is written into the .sav after the eight slots, so a
// save file made before sub areas existed still loads: the extra read fails and every sub area stays empty.
typedef struct { u8 len; u8 t[LH][LW], o[LH][LW]; } SubSave;
static SubSave XS[NSLOT];
static void sub_store(int slot, const Slot *s) { memset(&XS[slot], 0, sizeof XS[slot]); if (!s || s->len < 30) return; XS[slot].len = s->len; memcpy(XS[slot].t, s->t, sizeof XS[slot].t); memcpy(XS[slot].o, s->o, sizeof XS[slot].o); }
static void sub_load(Slot *out, int slot) { memset(out, 0, sizeof *out); if (XS[slot].len < 30) return; out->len = XS[slot].len; memcpy(out->t, XS[slot].t, sizeof out->t); memcpy(out->o, XS[slot].o, sizeof out->o); }
// ---- the cart save chip. The SD file needs a DLDI driver, and the owner's handheld (DraStic) does not patch one in, so
// the maker keeps its save on the game card's save chip first and in the SD file second. A save chip is EEPROM (512 B or
// 8 KB) or FLASH; the eight levels and their sub areas are 92 KB raw, far too big for a chip, so the image is packed
// first: a level is mostly air, and air is one long run of the same byte.
//   record on the chip: ["SMR2" 4][length 4][crc 4][packed image]
// A type is only accepted after a pattern written at the far end of the chip reads back equal; a DS EEPROM needs a few
// milliseconds to commit a page, so the probe and the write both wait three frames. Never probe at byte 0.
static void say_e(const char *s, int t);   // defined below, used by save_all when nothing could be written
#define MKSV_MAX 8192                        // the record must fit a 64 Kbit chip (8 KB)
static int mksv_type_cache = -2;
static u8 mksv_pk[MKSV_MAX];
static u8 mksv_out[MKSV_MAX + 12];
static const char *mksv_note = "";           // where the last save went: CART, SD, CART+SD or NONE
static u32 mksv_crc(const u8 *p, int n) { u32 h = 2166136261u; for (int i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }
static int mksv_unit(int t) { return t == 2 ? 128 : (t == 3 ? 256 : 8); }
static int mksv_chip_size(int t) { return t == 1 ? 512 : (t == 2 ? 8192 : 65536); }
static int mksv_probe(int t)
{
    static const u8 pat[8] = { 0x53, 0x4d, 0x52, 0x32, 0xA5, 0x5A, 0x11, 0x22 };
    static u8 w[256], back[256];
    int unit = mksv_unit(t), at = (t == 1 ? 512 : (t == 3 ? 262144 : 8192)) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8);
    memset(back, 0, sizeof back);
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return !memcmp(back, pat, 8) ? t : 0;
}
static int mksv_type(void)
{
    if (mksv_type_cache != -2) return mksv_type_cache;
    mksv_type_cache = cardEepromGetType();
    if (mksv_type_cache > 0) return mksv_type_cache;
    mksv_type_cache = -1;
    if (mksv_probe(2)) mksv_type_cache = 2; else if (mksv_probe(1)) mksv_type_cache = 1;
    return mksv_type_cache;
}
// Packing: [0x00..0x7f][byte] is a run of that many equal bytes, [0x80|len][bytes] is a literal block of len bytes.
static int mksv_pack(const u8 *in, int n, u8 *out, int cap)
{
    int o = 0, i = 0;
    while (i < n)
    {
        int run = 1;
        while (i + run < n && in[i + run] == in[i] && run < 127) run++;
        if (run >= 3) { if (o + 2 > cap) return 0; out[o++] = (u8)run; out[o++] = in[i]; i += run; }
        else
        {
            int start = i;
            while (i < n && i - start < 127)
            {
                int r2 = 1; while (i + r2 < n && in[i + r2] == in[i] && r2 < 127) r2++;
                if (r2 >= 3) break;
                i++;
            }
            int len = i - start;
            if (o + 1 + len > cap) return 0;
            out[o++] = (u8)(0x80 | len);
            memcpy(out + o, in + start, len); o += len;
        }
    }
    return o;
}
static int mksv_unpack(const u8 *in, int n, u8 *out, int cap)
{
    int o = 0, i = 0;
    while (i < n)
    {
        u8 h = in[i++];
        if (h & 0x80) { int len = h & 0x7f; if (i + len > n || o + len > cap) return 0; memcpy(out + o, in + i, len); i += len; o += len; }
        else { if (i >= n || o + h > cap) return 0; memset(out + o, in[i++], h); o += h; }
    }
    return o;
}
static int mksv_chip_write(const u8 *pk, int n)
{
    int t = mksv_type(); if (t <= 0) return 0;
    if (n + 12 > mksv_chip_size(t)) return 0;
    memset(mksv_out, 0, sizeof mksv_out);
    memcpy(mksv_out, "SMR2", 4); memcpy(mksv_out + 4, &n, 4);
    { u32 c = mksv_crc(pk, n); memcpy(mksv_out + 8, &c, 4); }
    memcpy(mksv_out + 12, pk, n);
    int total = ((n + 12 + 1) & ~1), unit = mksv_unit(t);
    total = ((total + unit - 1) / unit) * unit;
    if (total > mksv_chip_size(t) || total > (int)sizeof mksv_out) return 0;
    if (t == 3) cardEepromSectorErase(0);
    for (int a = 0; a < total; a += unit) cardWriteEeprom((u32)a, mksv_out + a, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(mksv_out, 0, sizeof mksv_out);
    for (int a = 0; a < total; a += unit) cardReadEeprom((u32)a, mksv_out + a, unit, t);
    if (memcmp(mksv_out, "SMR2", 4)) return 0;
    { int rn; memcpy(&rn, mksv_out + 4, 4); if (rn != n) return 0; }
    { u32 rc; memcpy(&rc, mksv_out + 8, 4); if (rc != mksv_crc(mksv_out + 12, n)) return 0; }
    return 1;
}
static int mksv_chip_read(u8 *pk, int cap, int *outn)
{
    int t = mksv_type(); if (t <= 0) return 0;
    int unit = mksv_unit(t), total = mksv_chip_size(t);
    if (total > (int)sizeof mksv_out) total = ((int)sizeof mksv_out / unit) * unit;
    memset(mksv_out, 0, sizeof mksv_out);
    for (int a = 0; a < total; a += unit) cardReadEeprom((u32)a, mksv_out + a, unit, t);
    if (memcmp(mksv_out, "SMR2", 4)) return 0;
    int n; memcpy(&n, mksv_out + 4, 4);
    if (n <= 0 || n > cap || 12 + n > total) return 0;
    u32 c; memcpy(&c, mksv_out + 8, 4);
    if (c != mksv_crc(mksv_out + 12, n)) return 0;
    memcpy(pk, mksv_out + 12, n); *outn = n;
    return 1;
}
// The whole save as one image: progress, then the eight slots, then the eight sub areas.
static u8 mksv_raw[sizeof(SaveX) + sizeof(S) + sizeof(XS)];
static void mksv_image(void)
{
    memcpy(X.magic, "SOMARIMK3", 10); X.unlocked = unlocked; X.hero = hero_sel;
    u8 *p = mksv_raw; memcpy(p, &X, sizeof X); p += sizeof X;
    memcpy(p, S, sizeof S); p += sizeof S; memcpy(p, XS, sizeof XS);
}
static void save_all(void)
{
    mksv_image();
    int on_chip = 0, on_sd = 0;
    if (mksv_type() > 0)
    {
        int n = mksv_pack(mksv_raw, sizeof mksv_raw, mksv_pk, sizeof mksv_pk);
        if (n > 0) on_chip = mksv_chip_write(mksv_pk, n);
    }
    if (saveok && savepath[0])
    {
        FILE *f = fopen(savepath, "wb");
        if (f) { fwrite(&X, sizeof X, 1, f); fwrite(S, sizeof S, 1, f); fwrite(XS, sizeof XS, 1, f); fclose(f); on_sd = 1; }
    }
    mksv_note = on_chip && on_sd ? "CART+SD" : on_chip ? "CART" : on_sd ? "SD" : "NONE";
    if (!on_chip && !on_sd) say_e("NOT SAVED: NO CHIP OR SD", 120);
}
static void load_all(void)
{
    int got = 0;
    if (mksv_type() > 0)
    {
        int n = 0;
        if (mksv_chip_read(mksv_pk, sizeof mksv_pk, &n) &&
            mksv_unpack(mksv_pk, n, mksv_raw, sizeof mksv_raw) == (int)sizeof mksv_raw)
        {
            memcpy(&X, mksv_raw, sizeof X);
            memcpy(S, mksv_raw + sizeof X, sizeof S);
            memcpy(XS, mksv_raw + sizeof X + sizeof S, sizeof XS);
            got = 1;
        }
    }
    if (!got)
    {
        FILE *f;
        if (!saveok || !savepath[0]) return;
        f = fopen(savepath, "rb"); if (!f) return;
        int n = (int)fread(mksv_raw, 1, sizeof mksv_raw, f); fclose(f);
        // A save written before the medals and lessons is one byte shorter: its progress struct has no lessons field, so
        // the levels start one byte earlier. Read it field by field and keep every level.
        if (n >= (int)sizeof(SaveX) && !memcmp(mksv_raw, "SOMARIMK3", 9))
        {
            memcpy(&X, mksv_raw, sizeof X);
            memcpy(S, mksv_raw + sizeof X, sizeof S);
            if (n >= (int)(sizeof X + sizeof S + sizeof XS)) memcpy(XS, mksv_raw + sizeof X + sizeof S, sizeof XS); else memset(XS, 0, sizeof XS);
        }
        else if (n >= (int)sizeof(SaveX_OLD) && !memcmp(mksv_raw, "SOMARIMK2", 9))
        {
            SaveX_OLD o; memcpy(&o, mksv_raw, sizeof o);
            memset(&X, 0, sizeof X); memcpy(X.magic, "SOMARIMK3", 10);
            X.unlocked = o.unlocked; X.hero = o.hero; memcpy(X.ccleared, o.ccleared, sizeof X.ccleared); memcpy(X.cbest, o.cbest, sizeof X.cbest);
            X.ch_runs = o.ch_runs; X.ch_levels = o.ch_levels; X.ch_clears = o.ch_clears; X.ch_best = o.ch_best;
            memcpy(S, mksv_raw + sizeof o, sizeof S);
            if (n >= (int)(sizeof o + sizeof S + sizeof XS)) memcpy(XS, mksv_raw + sizeof o + sizeof S, sizeof XS); else memset(XS, 0, sizeof XS);
        }
        else memset(S, 0, sizeof S);
    }
    unlocked = X.unlocked ? 1 : 0; hero_sel = unlocked ? (X.hero & 1) : 0;
}
static void lvl_path(char *out, int slot) { strcpy(out, savepath); char *d = strrchr(out, '.'); if (d) *d = 0; sprintf(out + strlen(out), "_lv%d.nrl", slot + 1); }
static int slot_ok(const Slot *s) { return s->len >= 30 && s->len <= LW && s->theme < TH_N && s->style < NSTYLE; }
static int nused(void) { int n = 0; for (int i = 0; i < NSLOT; i++) n += S[i].used ? 1 : 0; return n; }
static int ncamp(void) { int n = 0; for (int i = 0; i < NCAMP; i++) n += X.ccleared[i] ? 1 : 0; return n; }

// ---- optional user hero art: section 'MKH9' = names[2][16] + 2 heroes x 9 poses x 256 RGB555, or the older 'MKHR' = 4 frames (bit15 = opaque)
static void load_mkhr(void)
{
    const NrgHeader *h = (const NrgHeader *)nr_gamedata;
    if (memcmp(h->magic, "NRGDATA1", 8) || h->used == 0 || h->count > 32) return;
    for (u32 i = 0; i < h->count; i++)
    {
        int nine = !memcmp(h->sec[i].id, "MKH9", 4), nf = nine ? 9 : 4;
        if (!nine && memcmp(h->sec[i].id, "MKHR", 4)) continue;
        if (h->sec[i].size < (u32)(32 + 2 * nf * 512)) continue;
        const u8 *d = nr_gamedata + h->sec[i].off; const u16 *fr = (const u16 *)(d + 32);
        for (int k = 0; k < 2; k++) { if (d[k * 16]) { memcpy(hname[k], d + k * 16, 16); hname[k][16] = 0; } }
        for (int k = 0; k < 2 * nf; k++) for (int j = 0; j < 256; j++) { u16 c = fr[k * 256 + j]; hs[k / nf][k % nf][j] = (c & 0x8000) ? c : 0; if (c & 0x8000) hu[k / nf] = nine ? 2 : 1; }
    }
}

// ---- studio levels (WP-2.4 / WP-3.1): section 'MKLV' = u8 ver=1, u8 n, then per level: 24-byte Slot header, u16 tsize, u16 osize, RLE(t) RLE(o) (kit/nrmaker.js).
// They fill the build slots at boot. A slot is replaced only when it is empty or already holds the studio level of the same name, so a player's own saved levels are never overwritten.
static int unrle(const u8 *p, int size, Slot *s, int layer)
{
    int q = 0, want = s->len * LH; for (int i = 0; i + 1 < size; i += 2) for (int k = 0; k < p[i]; k++) { if (q >= want) return 0; int r = q / s->len, c = q % s->len; if (layer) s->o[r][c] = p[i + 1]; else s->t[r][c] = p[i + 1]; q++; }
    return q == want;
}
static int nstudio;
static void load_levels(void)
{
    const NrgHeader *h = (const NrgHeader *)nr_gamedata; nstudio = 0;
    if (memcmp(h->magic, "NRGDATA1", 8) || h->used == 0 || h->count > 32) return;
    for (u32 i = 0; i < h->count; i++)
    {
        if (memcmp(h->sec[i].id, "MKLV", 4) || h->sec[i].size < 2) continue;
        const u8 *d = nr_gamedata + h->sec[i].off, *end = d + h->sec[i].size; int n = d[1], p = 2; if (d[0] != 1 || n < 1 || n > NSLOT) return;
        for (int k = 0; k < n; k++)
        {
            Slot tmp; if (p + 28 > (int)h->sec[i].size) return; memset(&tmp, 0, sizeof tmp); memcpy(&tmp, d + p, 24); int ts = d[p + 24] | (d[p + 25] << 8), os = d[p + 26] | (d[p + 27] << 8); p += 28;
            if (!slot_ok(&tmp) || d + p + ts + os > end || !unrle(d + p, ts, &tmp, 0) || !unrle(d + p + ts, os, &tmp, 1)) return; p += ts + os; tmp.used = 1; tmp.cleared = 0;
            if (!S[k].used || !strncmp(S[k].name, tmp.name, 13)) { S[k] = tmp; nstudio++; }
        }
        return;
    }
}

// ---- visual logic (WP-2.6): the studio's rules arrive as section 'LOGC' (kit/nrlogic.js); engine/common/nrlogic.h runs them.
// Supported actions here: play_sound, add_score (adds coins), spawn (a walker at a tile), set_var / set_switch / give_item (kept inside the interpreter for conditions), delay.
static u8 lgbuf[2048]; static int lg_on = 0, lg_ptx = -9, lg_pty = -9;
static void lg_effect(int kind, int a, int b, int c)
{
    switch (kind)
    {   case 4: switch (a & 7) { case 0: sfx_coin(); break; case 1: sfx_jump(); break; case 2: sfx_power(); break; case 3: sfx_goal(); break; case 4: sfx_spring(); break; case 5: sfx_shoot(); break; case 6: sfx_bump(); break; default: sfx_stomp(); } break;
        case 10: P.coins += a; add_score(a * 100); sfx_coin(); break;
        case 9: if (b >= 0 && b < LW && c >= 0 && c < LH) spawn(E_WALK, b * 16 + 1, c * 16 + 2, 14, 14); break;
        default: break; }
}
static void load_logic(void)
{
    const NrgHeader *h = (const NrgHeader *)nr_gamedata; lg_on = 0;
    if (memcmp(h->magic, "NRGDATA1", 8) || h->used == 0 || h->count > 32) return;
    for (u32 i = 0; i < h->count; i++) if (!memcmp(h->sec[i].id, "LOGC", 4) && h->sec[i].size >= 2 && h->sec[i].size <= sizeof lgbuf) { memcpy(lgbuf, nr_gamedata + h->sec[i].off, h->sec[i].size); lg_on = 1; return; }
}
static void logic_begin(void) { if (!lg_on) return; lg_on = lg_init(lgbuf, lg_effect) ? 1 : 0; lg_ptx = lg_pty = -9; if (lg_on) lg_fire(LG_LEVEL_START, 0, 0, 0, 0); }
static void logic_step(u32 kd)
{
    if (!lg_on) return; lg_tick();
    { int tx = (P.b.x >> FXS) / 16, ty = (P.b.y >> FXS) / 16; if (tx != lg_ptx || ty != lg_pty) { lg_ptx = tx; lg_pty = ty; lg_fire(LG_ENTER_AREA, tx, ty, 0, 0); } }
    if (kd & KEY_A) lg_fire(LG_BUTTON, 0, 0, 0, 0); if (kd & KEY_B) lg_fire(LG_BUTTON, 1, 0, 0, 0); if (kd & KEY_X) lg_fire(LG_BUTTON, 2, 0, 0, 0); if (kd & KEY_Y) lg_fire(LG_BUTTON, 3, 0, 0, 0);
}

// ---- level helpers
static void new_level(Slot *s, int theme)
{
    memset(s, 0, sizeof *s); s->theme = theme; s->style = 1; s->len = 120; s->timer = 300; strcpy(s->name, "MY LEVEL");
    for (int x = 0; x < s->len; x++) { s->t[10][x] = T_GROUND; s->t[11][x] = T_GROUND; }
    s->t[9][3] = T_START; for (int r = 7; r <= 9; r++) s->t[r][s->len - 5] = T_GOAL;
}
static int has_t(const Slot *s, int id) { for (int r = 0; r < LH; r++) for (int c = 0; c < s->len; c++) if (s->t[r][c] == id) return 1; return 0; }
static int valid_level(const Slot *s) { return has_t(s, T_START) && has_t(s, T_GOAL); }
static int here_c = -1;
static void begin_play(const Slot *s, int ctx, int from_col)
{
    coin_total = 0; for (int r = 0; r < LH; r++) for (int c = 0; c < s->len; c++) if (s->t[r][c] == T_COIN) coin_total++;
    memcpy(pt, s->t, sizeof pt); memcpy(po, s->o, sizeof po); ptheme = s->theme; phero = hero_sel; plen = s->len; pscroll = s->scroll; ptimer = s->timer; p_music = s->pad & 7; cp_set = 0; trail_n = 0; tcount = 0; deaths = 0; ch_last_deaths = 0;
    spawn_level(); play_ctx = ctx; mode = M_PLAY; reveal = 0; pmsg_t = 0; frm = 0; last_hit_t = 0; play_paused = 0; pause_sel = 0; logic_begin();
    // course rules + the intro card
    pcond = CONDS[s->win % NCONDS].type; pcondv = CONDS[s->win % NCONDS].val; p_kills = 0; p_hits = 0; p_doors = 0; intro_t = 160; in_sub = 0;
    strncpy(ptitle, s->name, 15); ptitle[15] = 0;
    p2ok = 0; p2_btx = p2_bty = -1;
    if (PSUB.len >= 30) { memcpy(p2t, PSUB.t, sizeof p2t); memcpy(p2o, PSUB.o, sizeof p2o); p2len = PSUB.len; p2ok = 1; }
    if (from_col >= 0)   // instant play from the editor camera: stand on the first floor below the top in that column
    {
        int c = from_col < plen ? from_col : plen - 1, r = 0; for (; r < LH - 1; r++) if (!solid_t(pt[r][c]) && solid_t(pt[r + 1][c])) break;
        P.b.x = (s32)(c * 16 + 2) << FXS; P.b.y = (s32)(r * 16 + 16 - P.b.h) << FXS; camx = c * 16 - 100; if (camx < 0) camx = 0; if (camx > plen * 16 - 256) camx = plen * 16 - 256; camfx = camx << 8;
    }
    music_level_apply(p_music); if (mus_on) mus_set(P.pw == 0 && bosses > 0 ? 7 : s->theme); else if (mus_song != -1) mus_off();
}
// Moving between the main area and the sub area while playing: the two play layers swap and the hero comes out of the pipe
// at the other side. Enemies in the area you arrive in are rebuilt, so they come back the way they started.
static void pg_area(int to_sub)
{
    u8 sw[LH][LW]; int l = plen;
    memcpy(sw, pt, sizeof sw); memcpy(pt, p2t, sizeof pt); memcpy(p2t, sw, sizeof p2t);
    memcpy(sw, po, sizeof sw); memcpy(po, p2o, sizeof po); memcpy(p2o, sw, sizeof p2o);
    plen = p2len; p2len = l; in_sub = to_sub; area_scan();
    int c = -1, r = 0;
    if (to_sub) { for (int i = 0; i < plen && c < 0; i++) for (int j = 0; j < LH; j++) if (pt[j][i] == T_WARP) { c = i; r = j; break; } }
    else { c = p2_btx < 0 ? 0 : p2_btx; r = p2_bty < 0 ? 0 : p2_bty; }
    if (c < 0) { c = 0; r = 0; }
    if (c >= plen) c = 0; if (r >= LH) r = 0;
    if (pt[r][c] == T_WARP) { int top = r; while (top > 0 && pt[top - 1][c] == T_WARP) top--; P.b.y = (s32)(top * 16 - P.b.h) << FXS; }
    else P.b.y = (s32)(r * 16 + 16 - P.b.h) << FXS;
    P.b.x = (s32)(c * 16 + 2) << FXS; P.b.vx = P.b.vy = 0; P.inv = 30; P.ground = 0;
    camx = c * 16 - 120; if (camx < 0) camx = 0; if (camx > plen * 16 - 256) camx = plen * 16 - 256; camfx = camx << 8;
    burst(c * 16 + 8, r * 16, 10, CRGB(24, 28, 31)); sfx_power();
    say_p(to_sub ? "SUB AREA" : "BACK OUTSIDE", 50);
}

// ---- UI helpers
static int hit(int x, int y, int w, int h, int mx, int my) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static void panel(int x, int y, int w, int h, u16 c)
{
    rect(x, y, w, h, 0x8000); rect(x + 1, y + 1, w - 2, h - 2, c); rect(x + 1, y + 1, w - 2, 1, mixc(c, C_WHITE, 1, 3)); rect(x + 1, y + h - 2, w - 2, 1, mixc(c, 0x8000, 1, 3));
}
static void ctext(int cx, int y, const char *s, u16 c) { texto(cx - (int)strlen(s) * 4, y, s, c); }   // centred, outlined letters
static int flash_x = -1, flash_y = -1, flash_t;                                                       // the last tap, so the button under the stylus sinks in
// A button reads as a button: black outline, a drop shadow, a lighter shine along the top, a darker shade along the
// bottom, a colour accent line and hard-outlined letters. Pressed, the whole face sinks and loses its shine.
static void bevelled(int x, int y, int w, int h, u16 base, u16 accent, int down)
{
    rect(x + 2, y + 2, w - 1, h - 1, 0x8000);
    frame(x, y, w, h, 0x8000);
    u16 top = down ? mix(base, 0x8000, 2, 7) : mix(base, C_WHITE, 2, 7), bot = mix(base, 0x8000, down ? 5 : 3, 8);
    for (int j = 1; j < h - 1; j++) rect(x + 1, y + j, w - 2, 1, mix(top, bot, j - 1, h > 2 ? h - 2 : 1));
    rect(x + 1, y + 1, w - 2, 1, down ? mix(base, 0x8000, 3, 8) : mix(base, C_WHITE, 1, 2));
    rect(x + 1, y + h - 2, w - 2, 1, mix(base, 0x8000, 4, 8));
    if (accent) rect(x + 2, y + h - 3, w - 4, 1, accent);
}
static void btn(int x, int y, int w, int h, const char *lab, u16 c)
{
    int dn = flash_t > 0 && flash_t < 5 && hit(x, y, w, h, flash_x, flash_y);
    bevelled(x, y, w, h, c, C_GOLD, dn);
    ctext(x + w / 2, y + (h - 8) / 2 + (dn ? 1 : 0), lab, C_WHITE);
}
static void btn2(int x, int y, int w, int h, const char *lab, const char *sub, u16 c)
{
    int dn = flash_t > 0 && flash_t < 5 && hit(x, y, w, h, flash_x, flash_y);
    bevelled(x, y, w, h, c, C_GOLD, dn);
    ctext(x + w / 2, y + 3, lab, C_WHITE);
    ctext(x + w / 2, y + h - 12, sub, C_GREY);
}
static void bigtext(int x, int y, const char *s, int sc, u16 c)   // large heading face: scaled bold glyphs with a hard outline
{
    for (int pass = 0; pass < 2; pass++) { int xx = x; for (const char *p = s; *p; p++, xx += 7 * sc + sc) { int ch = *p; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64;
        for (int r = 0; r < 8; r++) for (int cc = 0; cc < 8; cc++) if (g[r * 8 + cc]) { if (pass == 0) rect(xx + cc * sc - 1, y + r * sc - 1, sc + 2, sc + 2, 0x8000); else rect(xx + cc * sc, y + r * sc, sc, sc, c); } } }
}
static void bot_bg(void) { fb = botb; for (int y = 0; y < 192; y++) { u16 c = mixc(CRGB(3, 3, 9), CRGB(8, 5, 14), y, 192); u32 w = (u32)c | ((u32)c << 16); u32 *row = (u32 *)&fb[y * 256]; for (int x = 0; x < 128; x++) row[x] = w; } }
static void ui_pal(void) { set_pal(0, 1); }
static void icon(int off, int x, int y) { ui_pal(); blit(AR(off), 16, 16, x, y, 0, 0); }
static void btni(int off, int x, int y, int w, int h, const char *lab, u16 c)   // icon on the left, full word beside it
{
    int dn = flash_t > 0 && flash_t < 5 && hit(x, y, w, h, flash_x, flash_y);
    bevelled(x, y, w, h, c, C_GOLD, dn);
    icon(off, x + 3, y + (h - 16) / 2 + (dn ? 1 : 0));
    ctext(x + 19 + (w - 19) / 2, y + (h - 8) / 2 + (dn ? 1 : 0), lab, C_WHITE);
}

// ---- world drawing (top screen)
/* drifting parallax clouds and a pale sun behind the hills (meadow / sky worlds): the backdrop is one baked strip, so this layer is what makes it move */
static void draw_clouds(int th, int cx)
{
    if (th != TH_MEADOW && th != TH_SKY) return;
    static const u8 CY[6] = { 12, 30, 18, 40, 8, 26 }, CW_[6] = { 46, 34, 56, 30, 40, 50 };
    u16 wh = CRGB(31, 31, 31), sh = CRGB(24, 27, 31);
    if (th == TH_MEADOW) { rect(206, 14, 14, 14, CRGB(31, 30, 18)); rect(204, 16, 18, 10, CRGB(31, 30, 18)); rect(208, 12, 10, 18, CRGB(31, 30, 18)); }   // sun
    for (int i = 0; i < 6; i++) {
        int x = ((i * 118 - cx / 5 - (int)(gfrm >> 2) * (1 + (i & 1))) % 560 + 560) % 560 - 60, y = CY[i], w = CW_[i];
        rect(x + 4, y + 8, w - 8, 6, sh); rect(x, y + 4, w, 8, wh); rect(x + 6, y, w / 2 - 4, 8, wh); rect(x + w / 2, y + 2, w / 3, 8, wh); rect(x + 2, y + 11, w - 4, 2, sh);
    }
}
static void draw_world(int cx, const u8 (*T)[LW], const u8 (*O)[LW], int th, int st, int len, int decor)
{
    bg_bake(th, st); set_pal(th, st); draw_o = O; bg_draw(cx, fb >= (u16 *)0x06000000 && fb < (u16 *)0x07000000); draw_clouds(th, cx);
    int t0 = cx >> 4;
    for (int tx = t0 - 3; tx <= t0 + 16 && tx < len; tx++) { if (tx < 0) continue; for (int ty = 0; ty < LH; ty++)
    {
        int t = T[ty][tx]; int x = tx * 16 - cx, y = ty * 16;
        if (tx < t0) { if (t == T_LOOP && O[ty][tx] == O_LOOPMARK) draw_tile(t, x, y, 16, T, len, tx, ty); continue; }
        if (decor && t == T_GROUND && ty > 0 && !T[ty - 1][tx] && ((tx * 5 + ty * 3) % 6) == 0 && !solid_t(T[ty - 1][tx])) draw_decor(th, x, y, tx);
    } }
    for (int tx = t0 - 3; tx <= t0 + 16 && tx < len; tx++) { if (tx < 0) continue; for (int ty = 0; ty < LH; ty++)
    {
        int t = T[ty][tx]; if (tx < t0) continue;
        if (t) draw_tile(t, tx * 16 - cx, ty * 16, 16, T, len, tx, ty);
        else if (th == TH_FORT && ty == LH - 1) { int x = tx * 16 - cx, w = (gfrm >> 3) & 3; rect(x, ty * 16 + 5 + w % 2, 16, 11, CRGB(28, 8, 2)); rect(x, ty * 16 + 9, 16, 7, CRGB(30, 16, 3)); rect(x + 3 + w * 3, ty * 16 + 7, 4, 2, CRGB(31, 26, 8)); }
        else if (th == TH_WATER && ty == LH - 1) { int x = tx * 16 - cx; rect(x, ty * 16 + 10, 16, 6, CRGB(2, 10, 24)); }
    } }
}
static void draw_static_objs(int cx, const u8 (*O)[LW], int len)
{
    for (int tx = (cx >> 4) - 2; tx <= (cx >> 4) + 18; tx++) { if (tx < 0 || tx >= len) continue; for (int ty = 0; ty < LH; ty++) { int o = O[ty][tx]; if (!o || o >= O_LOOPMARK) continue; if ((o & 63) >= O_BHOP) draw_obj(o, tx * 16 - cx, ty * 16, 16, 1, 0); else draw_obj(o, tx * 16 - cx, ty * 16, 16, 1, gfrm); } }
}
static void draw_gizmos(void)   // burner flames + fire bar orbs (play only)
{
    for (int tx = (camx >> 4) - 1; tx <= (camx >> 4) + 17; tx++) for (int ty = 0; ty < LH; ty++) if (tile_at(tx, ty) == T_BURNER && ((frm + tx * 17) % 150) < 80)
        for (int k = 1; k <= 2; k++) blit(AR(A_FLAME0 + ((gfrm >> 2) & 1) * 256), 16, 16, tx * 16 - camx, (ty - k) * 16, 0, 0);
    for (int i = 0; i < nlf; i++) if (!lf[i].gone) for (int k = 0; k < 3; k++) blit(AR((lf[i].type ? A_FALL0 : A_LIFT0) + k * 512), 16, 16, lf[i].x + k * 16 - camx, lf[i].fy >> 8, 0, 0);
    for (int i = 0; i < nfb; i++) for (int k = 1; k <= 5; k++) { int ox = fbx[i] * 16 + 8 + ((cosLerp(frm * 280) * k * 6) >> 12) - 8 - camx, oy = fby[i] * 16 + 8 + ((sinLerp(frm * 280) * k * 6) >> 12) - 8; blit(AR(A_FIRE0 + ((gfrm >> 2) & 1) * 256), 16, 16, ox, oy, 0, 0); }
}
static void draw_entities(void)
{
    for (int i = 0; i < MAXE; i++)
    {
        En *e = &en[i]; int x = (e->b.x >> FXS) - camx, y = e->b.y >> FXS, dir = e->dir == 2 ? -1 : 1, bw = e->b.w, bh = e->b.h;
        if (!e->type || x < -34 || x > 270) continue;
        int sx = x + bw / 2 - 8, sy = y + bh - 16, w = e->sub & 1 ? O_WING : 0;
        switch (e->type)
        {
        case E_WALK: if (e->dying) blit(AR(A_WALKSQ), 16, 16, sx, sy, 0, 0); else draw_obj(O_WALK | w, sx, sy, 16, dir, e->timer); break;
        case E_SHELL: if (e->state) blit(AR(A_SHELL0 + ((e->state == 2 ? gfrm >> 1 : 0) & 1) * 256), 16, 16, sx, sy, 0, 0); else draw_obj(O_SHELL | w, sx, sy, 16, dir, e->timer); break;
        case E_FLY: draw_obj(O_FLY, sx, sy, 16, dir, e->timer); break;
        case E_SPIKER: draw_obj(O_SPIKER | w, sx, sy, 16, dir, e->timer); break;
        case E_BHOP: case E_BTHR: case E_BCHG: case E_BFLM: case E_BGAT:
        {
            if (e->inv > 0 && (e->inv & 2)) break;
            int act = e->type == E_BHOP ? e->state == 1 : e->type == E_BTHR ? (e->timer % 90) > 50 : e->type == E_BCHG ? e->state == 1
                    : e->type == E_BFLM ? ((e->timer % 110) > 60 && (e->timer % 110) < 85) : ((e->timer % 130) > 34 && (e->timer % 130) < 62);
            draw_obj(O_BHOP + (e->type - E_BHOP), x + 13 - 16, y + bh - 16, 16, dir, act);
            if (e->type == E_BCHG && e->state == 2) text(x + 4, y - 8, "!?", C_GOLD);
            break;
        }
        case E_BOLT: blit(AR(A_FIRE0), 16, 16, x - 5, y - 5, 0, 0); break;
        case E_EPROJ: if (e->sub) blit(AR(A_FIRE0 + ((gfrm >> 2) & 1) * 256), 16, 16, x - 4, y - 4, 0, 0); else blit(AR(A_SHELL0), 16, 16, x - 4, y - 4, 0, 0); break;
        case E_PODO: blit(AR(A_FIRE1), 16, 16, x - 4, y - 4, 0, 0); break;
        case E_ITEM: blit(AR(A_ITEM0 + e->sub * 256), 16, 16, x, y + bh - 16, 0, e->sub == 2 && ((gfrm >> 2) & 1)); break;
        }
    }
}
static void draw_player(void)
{
    int x = (P.b.x >> FXS) - camx - 2, bot = (P.b.y >> FXS) + P.b.h, big = P.b.h == 28, star = P.star > 0 && ((gfrm >> 1) & 1), pose;
    if (P.inv > 0 && (P.inv & 4) && !P.dead) return;
    int spin = P.inloop || P.intube || P.roll || P.jspin || P.sdc > 0;
    if (spin)
    {
        int f = P.sdc > 0 ? (gfrm >> (P.sdc > 30 ? 0 : 1)) & 3 : (P.anim >> 2) & 3, cy = (P.b.y >> FXS) + P.b.h / 2 - 8;   // the ball spins faster as the charge builds
        if (hu[phero]) hero_pose_draw(x, bot - 16, 0, phero, ((gfrm >> 2) & 1) ? 4 : 1, (gfrm >> 1) & 1, star);
        else blit(AR((phero ? A_BALL1F0 : A_BALL0F0) + f * 256), 16, 16, x, cy, 0, star);
        if (P.sdc > 0) { rect(x + 1, bot - 20, 14, 2, CRGB(2, 2, 8)); rect(x + 1, bot - 20, 1 + P.sdc * 12 / 60, 2, P.sdc >= 60 ? C_GOLD : C_WHITE); if (gfrm & 1) rect(x - 2 - P.dir * 4, bot - 3, 3, 2, C_WHITE); }
        return;
    }
    if (P.dead) pose = 6; else if (P.win) pose = big ? 0 : 7; else if (!P.ground) pose = 4; else if (P.skid) pose = 5; else if (P.crouch) pose = 0;
    else if (P.b.vx == 0) pose = 0; else { static const u8 RUN[4] = { 1, 2, 3, 2 }; pose = RUN[(P.anim >> 5) & 3]; }
    if (big && pose > 6) pose = 0;
    hero_pose_draw(x, bot - (big ? 28 : 16), big, phero, pose, P.dir < 0, star);
    if (P.pw == 2) rect(x + (P.dir > 0 ? 13 : 0), bot - (big ? 16 : 8), 3, 3, CRGB(10, 28, 31));
    if (P.pw == 3) blit_sc(AR(A_FEATHER), 16, 16, x + (P.dir > 0 ? -7 : 10), bot - (big ? 25 : 13) - (P.glide ? 2 : 0), 9, 9, P.dir < 0);   // the held feather, tipped as he glides
}
static void hud_chip(int x, int y, int w) { rect(x, y, w, 13, 0x8000); rect(x + 1, y + 1, w - 2, 11, CRGB(2, 2, 8)); }
static void draw_play_top(void)
{
    char b[24]; fb = TOPFB; reveal = 0; draw_world(camx, pt, po, ptheme, CW.used && play_ctx >= C_CAMP ? CW.style : (play_ctx == C_SLOT ? S[sel].style : W.style), plen, 1);
    draw_gizmos(); draw_entities(); draw_player();
    if (P.shield && !P.dead) { int sx = (P.b.x >> FXS) - camx + P.b.w / 2, sy = (P.b.y >> FXS) + P.b.h / 2; ring(sx, sy, 11, (gfrm & 4) ? CRGB(10, 26, 31) : CRGB(20, 31, 31)); }
    if (P.keys > 0) blit(AR(A_KEY), 16, 16, 238, 16, 0, 0);
    for (int i = 0; i < MAXP; i++) if (pa[i].life > 0) { rect(pa[i].x - camx, pa[i].y, 2, 2, pa[i].c); }
    hud_chip(2, 2, 60); blit(AR(A_COIN0 + ((gfrm >> 3) & 3) * 256), 16, 16, 3, 0, 0, 0); sprintf(b, "x%02d", P.coins); text(22, 4, b, C_GOLD);
    if (ptimer) { int sec = (ptime_left + 59) / 60; if (sec < 0) sec = 0; sprintf(b, "%03d", sec); hud_chip(110, 2, 36); text(116, 4, b, sec < 30 && (gfrm & 8) ? C_RED : C_WHITE); }
    hud_chip(178, 2, 76); text(181, 4, P.pw == 3 ? "FEATHER" : P.pw == 2 ? "BOLT" : P.pw == 1 ? "BIG" : "SMALL", C_WHITE); if (P.star > 0) text(237, 4, "*", C_GOLD);
    if (play_ctx == C_CHAL) { sprintf(b, "LIVES %d", ch_lives); hud_chip(2, 17, 76); text(5, 19, b, C_WHITE); }
    if (pcond != CT_GOAL)
    {
        hud_chip(2, 30, 108);
        if (pcond == CT_COINS) sprintf(b, "%d/%d COINS", P.coins, pcondv); else if (pcond == CT_ALLC) sprintf(b, "%d/%d COINS", P.coins, coin_total);
        else if (pcond == CT_KILLS) sprintf(b, "%d/%d ENEMIES", p_kills, pcondv); else if (pcond == CT_FAST) sprintf(b, "%d/%d SEC", tcount / 60, pcondv);
        else strcpy(b, pcond == CT_NOHIT ? "NO HITS" : pcond == CT_NODEATH ? "NO DEATHS" : "OPEN THE DOOR");
        text(5, 32, b, cond_met() ? C_GRN : C_WHITE);
    }
    if (phero == 1) { hud_chip(178, 17, 76); text(182, 19, P.spark ? "SPARK 1" : "SPARK 0", P.spark ? C_GOLD : C_GREY); }
    if (spark_flash > 0) for (int y = 0; y < 192; y += 2) for (int x = (y & 2); x < 256; x += 4) px(x, y, C_WHITE);   // the spark's white flash
    for (int i = 0; i < MAXE; i++) if (en[i].type >= E_BHOP && en[i].type <= E_BGAT && abs(((en[i].b.x >> FXS) + 13) - (camx + 128)) < 200)
    { for (int k = 0; k < 5; k++) { rect(87 + k * 16, 18, 16, 7, 0x8000); rect(88 + k * 16, 19, 14, 5, k < en[i].hp ? C_RED : CRGB(8, 2, 2)); } texto(108, 27, "BOSS", C_WHITE); break; }
    if (pmsg_t > 0) { rect(0, 78, 256, 20, 0x8000); textc(128, 84, pmsg, C_WHITE); }
    if (intro_t > 0)   // the course card: name, look, what the goal wants and who you play, before the level starts
    {
        panel(14, 50, 228, 104, CRGB(2, 2, 8)); textc(128, 60, ptitle, C_ACC); textc(128, 74, THEME_NAMES[ptheme], C_GREY);
        textc(128, 90, cond_text(), C_GOLD); textc(128, 106, hname[phero], C_WHITE); textc(128, 122, "TOUCH OR A TO START", C_GREY);
        textc(128, 132, "HOLD DOWN, TAP A: SPIN DASH", C_ACC); textc(128, 146, "AIR: TAP DOWN FOR DROP DASH", C_ACC);
    }
    if (play_paused)
    {
        panel(58, 74, 140, 42, CRGB(2, 2, 8));
        ctext(128, 82, "PAUSED", C_GOLD);
        ctext(128, 100, "SEE BOTTOM SCREEN", C_GREY);
    }
}

// ---- editor state
static int edit_ver, ed_ver_seen = -1, ed_tool, ed_tab, ed_idx, ed_zoom = 1, ed_sx, ed_sy, ed_vx, ed_vy, pan_lx, pan_ly, pan_on, last_c = -1, last_r = -1, moving, mv_o, mv_t, mv_fc, mv_fr, have_trail;
static int tabpage, help_t;   // tab page (three full-word tabs at a time) and the help card
#define TABP 3
#define PARTS_MAX 2200                 // shown on the editor's bar: what the level may hold before it is too much
static char emsg[28]; static int emsg_t;
enum { TL_DRAW, TL_ERASE, TL_PAN, TL_MOVE, TL_STAMP, TL_FILL, TL_BOX };
#define TOOLN 13   // toolbar buttons: the 11 old tools + BOX (multigrab/copy, like Mario Maker 3DS L/R) + RESET (the Reset Rocket)
#define TPITCH 19
static int bx_copy, bx_sel, bx_drag, bx_c0, bx_r0, bx_c1, bx_r1, bx_dc, bx_dr, bx_pc, bx_pr, bx_ox, bx_oy, bx_ready, bx_locked, reset_confirm;
static u8 bx_t[LH][LW], bx_o[LH][LW], bx_lk[LH][LW];
static const int CSZ[3] = { 16, 12, 8 };
#define VY0 18
#define VH 96
#define MINI_Y 116
#define TAB_Y 128
#define BAG_Y 141
static void say_e(const char *s, int t) { strncpy(emsg, s, 27); emsg[27] = 0; emsg_t = t; }
static int cs(void) { return CSZ[ed_zoom]; }
static void clamp_scroll(void) { int c = cs(), mx = W.len * c - 256, my = LH * c - VH; if (mx < 0) mx = 0; if (my < 0) my = 0; if (ed_sx < 0) ed_sx = 0; if (ed_sx > mx) ed_sx = mx; if (ed_sy < 0) ed_sy = 0; if (ed_sy > my) ed_sy = my; }
static int cell_at(int x, int y, int *c, int *r) { if (y < VY0 || y >= VY0 + VH || x < 0 || x >= 256) return 0; *c = (x + ed_sx) / cs(); *r = (y - VY0 + ed_sy) / cs(); return *c < W.len && *r < LH; }

// undo/redo: two rings of 32 snapshots of the whole level layers
typedef struct { u8 t[LH][LW], o[LH][LW]; } Snap;
static Snap us[32], rs[32]; static int u_head, u_n, r_head, r_n;
static void snap_to(Snap *d) { memcpy(d->t, W.t, sizeof d->t); memcpy(d->o, W.o, sizeof d->o); }
static void snap_from(const Snap *d) { memcpy(W.t, d->t, sizeof d->t); memcpy(W.o, d->o, sizeof d->o); }
static void undo_push(void) { snap_to(&us[(u_head + u_n) & 31]); if (u_n < 32) u_n++; else u_head = (u_head + 1) & 31; r_n = 0; }
static void do_undo(void) { if (!u_n) { say_e("NOTHING TO UNDO", 40); return; } snap_to(&rs[(r_head + r_n) & 31]); if (r_n < 32) r_n++; else r_head = (r_head + 1) & 31; u_n--; snap_from(&us[(u_head + u_n) & 31]); edit_ver++; W.cleared = 0; say_e("UNDO", 30); }
static void do_redo(void) { if (!r_n) { say_e("NOTHING TO REDO", 40); return; } snap_to(&us[(u_head + u_n) & 31]); if (u_n < 32) u_n++; else u_head = (u_head + 1) & 31; r_n--; snap_from(&rs[(r_head + r_n) & 31]); edit_ver++; W.cleared = 0; say_e("REDO", 30); }

static int is_boss(int o) { return o < O_LOOPMARK && (o & 63) >= O_BHOP; }
// Parts open in two waves, as Mario Maker 3DS opens its toolset: everything a course needs on the first boot, and the
// exotic parts (bosses, loops, tunnels, the ON/OFF switch, the warp pipe) earned with medals.
#define PARTS_MEDALS 16
static int part_locked(const Item *it)
{
    if (it->kind == K_FX) return 0;   // the SOUND tab is open from the first boot, like the 3DS sound palette
    if (medal_count() >= PARTS_MEDALS) return 0;
    if (it->kind == K_OBJ) return it->id >= O_BHOP;
    return it->id == T_LOOP || it->id == T_TUNNEL || it->id == T_SWITCH || it->id == T_WARP;
}
static void remove_loop_at(int c, int r)   // erase a whole loop given any of its cells
{
    int k = W.o[r][c] - O_LOOPMARK; if (k < 0 || k > 24) return; int ac = c - (k % 5), ar = r - (k / 5);
    for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) if (ar + j >= 0 && ar + j < LH && ac + i < W.len && W.o[ar + j][ac + i] >= O_LOOPMARK) { W.o[ar + j][ac + i] = 0; if (W.t[ar + j][ac + i] == T_LOOP) W.t[ar + j][ac + i] = 0; }
}
static int put_loop(int c, int r)   // (c,r) = bottom-left cell of the 5x5 footprint, standing on a floor
{
    int ar = r - 4; if (ar < 0 || c + 4 >= W.len) { say_e("NO ROOM FOR LOOP", 60); return 0; }
    for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) if (solid_t(W.t[ar + j][c + i]) || W.o[ar + j][c + i] >= O_LOOPMARK) { say_e("LOOP NEEDS EMPTY SPACE", 70); return 0; }
    for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) { W.t[ar + j][c + i] = T_LOOP; W.o[ar + j][c + i] = O_LOOPMARK + j * 5 + i; }
    if (r + 1 >= LH || !solid_t(W.t[r + 1][c + 2]) || !solid_t(W.t[r + 1][c + 3])) say_e("LOOP NEEDS FLOOR UNDER IT", 90);
    edit_ver++; W.cleared = 0; return 1;
}
// Tunnels: 2 x 5 cells of T_TUNNEL standing on a floor. No o-layer marks are needed: the bottom-left cell (floor under
// it, no tunnel to its left) is the anchor, and both the editor and the play code find a tube from any of its cells.
static int tube_bottom(int c, int r, int *bc, int *br)
{
    if (r < 0 || r >= LH || c < 0 || c >= W.len || W.t[r][c] != T_TUNNEL) return 0;
    int l = c; if (l > 0 && W.t[r][l - 1] == T_TUNNEL) l--;
    int b = r; while (b + 1 < LH && W.t[b + 1][l] == T_TUNNEL) b++;
    *bc = l; *br = b; return 1;
}
static void remove_tube_at(int c, int r)
{
    int bc, br; if (!tube_bottom(c, r, &bc, &br)) return;
    for (int j = 0; j < TUBE_H; j++) for (int i = 0; i < TUBE_W; i++) { int rr_ = br - j, cc = bc + i; if (rr_ >= 0 && rr_ < LH && cc < W.len && W.t[rr_][cc] == T_TUNNEL) W.t[rr_][cc] = T_AIR; }
}
static int put_tube(int c, int r)   // (c,r) = the cell the maker tapped: the tube grows up from the floor below it
{
    while (r + 1 < LH && !solid_t(W.t[r + 1][c]) && W.t[r + 1][c] != T_TUNNEL) r++;
    int ar = r - TUBE_H + 1; if (ar < 0 || c + TUBE_W - 1 >= W.len) { say_e("NO ROOM FOR TUNNEL", 60); return 0; }
    for (int j = 0; j < TUBE_H; j++) for (int i = 0; i < TUBE_W; i++) if ((W.t[ar + j][c + i] && W.t[ar + j][c + i] != T_TUNNEL) || (W.o[ar + j][c + i] && W.o[ar + j][c + i] < O_LOOPMARK)) { say_e("TUNNEL NEEDS EMPTY SPACE", 70); return 0; }
    for (int j = 0; j < TUBE_H; j++) for (int i = 0; i < TUBE_W; i++) { W.t[ar + j][c + i] = T_TUNNEL; W.o[ar + j][c + i] = 0; }
    if (r + 1 >= LH || !solid_t(W.t[r + 1][c])) say_e("TUNNEL NEEDS FLOOR UNDER IT", 90);
    edit_ver++; W.cleared = 0; return 1;
}
static int put_tile(int c, int r, int id)
{
    edit_ver++;
    if (W.o[r][c] >= O_LOOPMARK) remove_loop_at(c, r);
    if (W.t[r][c] == T_TUNNEL && id != T_TUNNEL) remove_tube_at(c, r);
    if (id == T_LOOP) return put_loop(c, r);
    if (id == T_START) for (int rr_ = 0; rr_ < LH; rr_++) for (int cc = 0; cc < W.len; cc++) if (W.t[rr_][cc] == T_START) W.t[rr_][cc] = T_AIR;
    if (solid_t(id) || id == T_START || id == T_GOAL) W.o[r][c] = 0;
    W.t[r][c] = id; W.cleared = 0; return 1;
}
static int put_obj(int c, int r, int id)
{
    edit_ver++;
    if (solid_t(W.t[r][c]) || W.t[r][c] == T_START || W.t[r][c] == T_GOAL || W.t[r][c] == T_LOOP) return 0;
    if (is_boss(id)) for (int rr_ = 0; rr_ < LH; rr_++) for (int cc = 0; cc < W.len; cc++) if (is_boss(W.o[rr_][cc])) W.o[rr_][cc] = 0;
    W.o[r][c] = id; W.cleared = 0; return 1;
}
static void paint(int c, int r, int first)
{
    const Item *it = &BAG[ed_tab][ed_idx];
    if (part_locked(it)) { if (first) say_e("MEDALS UNLOCK THIS PART", 70); return; }
    if (ed_tool == TL_ERASE) { if (W.t[r][c] || W.o[r][c]) { edit_ver++; if (is_loop_cell(W.o[r][c])) remove_loop_at(c, r); else if (W.t[r][c] == T_TUNNEL) remove_tube_at(c, r); W.t[r][c] = 0; W.o[r][c] = 0; W.cleared = 0; sfx_stomp(); } return; }
    if (it->kind == K_FX)
    {   // Soundfrog: the sound sits on an empty cell; touching it in play plays it and shows its name
        if (W.t[r][c] || (W.o[r][c] && !is_fx(W.o[r][c]))) { if (first) say_e("FX NEEDS AN EMPTY CELL", 70); return; }
        int code = O_FX + it->id;
        if (first) {
            if (W.o[r][c] == code) { W.o[r][c] = 0; say_e("FX REMOVED", 50); }
            else { W.o[r][c] = (u8)code; fx_play(it->id); char tb[24]; sprintf(tb, "PLACED FX: %s", FX_NAME[it->id]); say_e(tb, 70); }
        }
        edit_ver++; W.cleared = 0; return;
    }
    if (it->kind == K_TILE) { if (it->id == T_LOOP) { if (first && W.o[r][c] < O_LOOPMARK) { put_tile(c, r, T_LOOP); sfx_bump(); } }
        else if (it->id == T_TUNNEL) { if (first) { put_tube(c, r); sfx_bump(); } }
        else if (W.t[r][c] == it->id && has_alt(it->id)) { if (first) { W.o[r][c] ^= O_ALT; edit_ver++; W.cleared = 0; sfx_power(); } }   // tap again: the item's second setting
        else if (W.t[r][c] != it->id || W.o[r][c]) { put_tile(c, r, it->id); sfx_bump(); } }
    else { int cur = W.o[r][c]; if ((cur & 63) == it->id && cur < O_LOOPMARK) { if (first && it->id != O_FLY && !is_boss(it->id)) { W.o[r][c] ^= O_WING; edit_ver++; W.cleared = 0; sfx_power(); } } else if (put_obj(c, r, it->id)) sfx_bump(); }
}
// copy a 4x4 block and paint it again (stamp), or fill the rest of the row with the selected item (fill)
static u8 st_t[4][4], st_o[4][4]; static int st_ok;
static void stamp_at(int c, int r)
{
    if (!st_ok)
    {
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { int cc = c + i, rr_ = r + j; st_t[j][i] = (cc < W.len && rr_ < LH) ? W.t[rr_][cc] : 0; st_o[j][i] = (cc < W.len && rr_ < LH) ? W.o[rr_][cc] : 0; }
        st_ok = 1; say_e("STAMP COPIED - TAP TO PASTE", 90); return;
    }
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { int cc = c + i, rr_ = r + j; if (cc < W.len && rr_ < LH) { W.t[rr_][cc] = st_t[j][i]; W.o[rr_][cc] = st_o[j][i]; } }
    edit_ver++; W.cleared = 0; say_e("STAMP PASTED", 60);
}
static void fill_row(int c, int r)
{
    const Item *it = &BAG[ed_tab][ed_idx];
    if (it->kind == K_FX)
    {
        for (int cc = c; cc < W.len; cc++) if (!W.t[r][cc] && (!W.o[r][cc] || is_fx(W.o[r][cc]))) W.o[r][cc] = (u8)(O_FX + it->id);
        edit_ver++; W.cleared = 0; say_e("FX FILLED ON EMPTY CELLS", 70); return;
    }
    for (int cc = c; cc < W.len; cc++)
    {
        if (W.o[r][cc] >= O_LOOPMARK) remove_loop_at(cc, r);
        if (it->kind == K_TILE) { if (it->id == T_LOOP || it->id == T_TUNNEL) return; W.t[r][cc] = it->id; W.o[r][cc] = 0; } else W.o[r][cc] = it->id;
    }
    edit_ver++; W.cleared = 0; say_e("FILLED TO THE END", 60);
}
static void stroke(int c, int r, int first)
{
    int n = abs(c - last_c) > abs(r - last_r) ? abs(c - last_c) : abs(r - last_r);
    if (last_c < 0 || n == 0) paint(c, r, first);
    else for (int i = 1; i <= n; i++) paint(last_c + (c - last_c) * i / n, last_r + (r - last_r) * i / n, 0);
    last_c = c; last_r = r;
}
// switch the editor between the main area and the sub area: W always holds the area being edited and SUB the other one,
// so every editor tool keeps working without knowing about areas.
static void area_toggle(void)
{
    static Slot swp;
    if (!ed_area && SUB.len < 30)
    {
        new_level(&SUB, W.theme); SUB.len = 60; SUB.timer = W.timer; strcpy(SUB.name, "SUB AREA");
        for (int x = 0; x < SUB.len; x++) { SUB.t[10][x] = T_GROUND; SUB.t[11][x] = T_GROUND; }
        SUB.t[9][3] = T_START; for (int r = 7; r <= 9; r++) SUB.t[r][SUB.len - 5] = T_GOAL;
        SUB.t[9][SUB.len - 12] = T_WARP;   // the way back out
    }
    memcpy(&swp, &W, sizeof swp); memcpy(&W, &SUB, sizeof W); memcpy(&SUB, &swp, sizeof SUB);
    ed_area ^= 1; if (!ed_area && SUB.len < 30) memset(&SUB, 0, sizeof SUB);
    edit_ver++; ed_sx = 0; ed_zoom = 1; clamp_scroll(); u_n = r_n = 0; last_c = last_r = -1; bx_sel = bx_drag = bx_ready = 0;
    say_e(ed_area ? "EDITING SUB AREA" : "EDITING MAIN AREA", 90);
}
static int do_save(void)
{
    Slot *mn = ed_area ? &SUB : &W, *sb = ed_area ? &W : &SUB;
    if (!valid_level(mn)) { say_e(ed_area ? "MAIN AREA NEEDS START + GOAL" : "NEED START + GOAL", 100); return 0; }
    mn->used = 1; S[sel] = *mn; sub_store(sel, sb); int was = unlocked;
    if (!unlocked && nused() >= 4) { unlocked = 1; ban_t = 260; jt = 60; }
    save_all(); say_e(unlocked && !was ? "SAVED! NEW HERO!" : "SAVED", 90); return 1;
}
static void start_test(int here)
{
    if (ed_area) area_toggle();   // a test always runs the course from its main area
    if (!valid_level(&W)) { say_e("NEED START + GOAL", 100); return; }
    if (SUB.len >= 30) PSUB = SUB; else memset(&PSUB, 0, sizeof PSUB);
    have_trail = 1; begin_play(&W, C_TEST, here ? (ed_sx + 128) / cs() : -1);
}
static void zoom_cycle(void) { int c = cs(), mid = (ed_sx + 128) / c; ed_zoom = (ed_zoom + 1) % 3; ed_sx = mid * cs() - 128; ed_sy = ed_sy * cs() / c; clamp_scroll(); edit_ver++; }
static void fling_step(void) { if (pan_on) return; ed_sx += ed_vx >> 8; ed_sy += ed_vy >> 8; ed_vx = ed_vx * 7 / 8; ed_vy = ed_vy * 7 / 8; if (abs(ed_vx) < 0x80) ed_vx = 0; if (abs(ed_vy) < 0x80) ed_vy = 0; clamp_scroll(); }

// ---- BOX: Mario Maker 3DS multigrab + copy. Drag a rectangle, then drag it somewhere else to move the whole block;
// tap the BOX button again for copy mode (the source stays). Loops and tunnels stay where they are (like the MOVE tool).
static void box_clear(void) { bx_sel = 0; bx_drag = 0; bx_ready = 0; bx_locked = 0; }
static int in_box(int c, int r) { return c >= bx_c0 && c <= bx_c1 && r >= bx_r0 && r <= bx_r1; }
static void box_norm(void) { if (bx_c0 > bx_c1) { int t = bx_c0; bx_c0 = bx_c1; bx_c1 = t; } if (bx_r0 > bx_r1) { int t = bx_r0; bx_r0 = bx_r1; bx_r1 = t; } }
static void box_lift(void)   // copy the selected rectangle into the buffer
{
    bx_locked = 0;
    for (int r = 0; r < LH; r++) memset(bx_lk[r], 0, LW);
    for (int r = bx_r0; r <= bx_r1; r++) for (int c = bx_c0; c <= bx_c1; c++)
    {
        int t = W.t[r][c], o = W.o[r][c];
        if (is_loop_cell(o) || t == T_TUNNEL) { bx_t[r][c] = 0; bx_o[r][c] = 0; bx_lk[r][c] = 1; bx_locked = 1; }
        else { bx_t[r][c] = (u8)t; bx_o[r][c] = (u8)o; }
    }
    bx_ready = 1;
}
static void box_apply(int ox, int oy)   // drop the buffer at (bx_c0+ox, bx_r0+oy); a move clears the source first
{
    if (ox == 0 && oy == 0) { box_clear(); say_e("BOX: SAME PLACE", 60); return; }
    undo_push();
    if (!bx_copy) for (int r = bx_r0; r <= bx_r1; r++) for (int c = bx_c0; c <= bx_c1; c++) if (!bx_lk[r][c]) { W.t[r][c] = 0; W.o[r][c] = 0; }
    int has_start = 0, clipped = 0;
    for (int r = bx_r0; r <= bx_r1; r++) for (int c = bx_c0; c <= bx_c1; c++) if (bx_t[r][c] == T_START) has_start = 1;
    if (has_start) for (int r = 0; r < LH; r++) for (int c = 0; c < W.len; c++) if (W.t[r][c] == T_START) W.t[r][c] = 0;   // only one start, as the pen and MOVE keep
    for (int r = bx_r0; r <= bx_r1; r++) for (int c = bx_c0; c <= bx_c1; c++)
    {
        if (bx_lk[r][c]) continue;
        int dc = c + ox, dr = r + oy; if (dc < 0 || dc >= W.len || dr < 0 || dr >= LH) { clipped = 1; continue; }
        if (is_loop_cell(W.o[dr][dc])) remove_loop_at(dc, dr);
        if (W.t[dr][dc] == T_TUNNEL && bx_t[r][c] != T_TUNNEL) remove_tube_at(dc, dr);
        W.t[dr][dc] = bx_t[r][c]; W.o[dr][dc] = bx_o[r][c];
    }
    edit_ver++; W.cleared = 0; bx_sel = 0; bx_drag = 0; bx_ready = 0; sfx_power();
    if (bx_copy) say_e(clipped ? "BOX COPIED (PART OFF LEVEL)" : "BOX COPIED", 70);
    else say_e(bx_locked ? "BOX MOVED - LOOPS STAY PUT" : "BOX MOVED", 80);
}
static void reset_tap(void)   // Reset Rocket: a second tap within two seconds erases the whole course (undoable)
{
    int any = 0; for (int r = 0; r < LH && !any; r++) for (int c = 0; c < W.len; c++) if (W.t[r][c] || W.o[r][c]) { any = 1; break; }
    if (!any) { say_e("NOTHING TO ERASE", 80); reset_confirm = 0; return; }
    if (reset_confirm <= 0) { reset_confirm = 150; say_e("RESET AGAIN: ERASE ALL", 140); ui_tap(); return; }
    undo_push(); memset(W.t, 0, sizeof W.t); memset(W.o, 0, sizeof W.o);
    edit_ver++; W.cleared = 0; reset_confirm = 0; box_clear(); sfx_stomp(); say_e("RESET: COURSE CLEARED", 100);
}

static void edit_update(void)
{
    int c, r, ox = ed_sx, oy = ed_sy;
    if (help_t) { if (pdown) { help_t = 0; ui_tap(); } return; }   // the help card swallows one tap to close
    if (emsg_t > 0) emsg_t--; if (discard_t > 0) discard_t--; if (reset_confirm > 0) reset_confirm--;
    if (kh_ & KEY_LEFT) ed_sx -= 3; if (kh_ & KEY_RIGHT) ed_sx += 3; if (kh_ & KEY_UP) ed_sy -= 2; if (kh_ & KEY_DOWN) ed_sy += 2; if (kh_ & KEY_L) ed_sx -= 12; if (kh_ & KEY_R) ed_sx += 12;
    fling_step();
    if (kd_ & KEY_START) { start_test(0); return; }
    if (kd_ & KEY_X) { start_test(1); return; }
    if (kd_ & KEY_B) { do_undo(); } if (kd_ & KEY_Y) { do_redo(); }
    if (pdown)
    {
        ed_vx = ed_vy = 0;
        if (ty_ < 18)
        {
            int i = tx_ / TPITCH; ui_tap();
            switch (i) {
            case 0: mode = M_SET; return;
            case 1: start_test(0); return;
            case 2: start_test(1); return;
            case 3: do_undo(); break;
            case 4: do_redo(); break;
            case 5: ed_tool = TL_ERASE; box_clear(); break;
            case 6: ed_tool = TL_PAN; box_clear(); break;
            case 7: ed_tool = TL_MOVE; box_clear(); break;
            case 8: zoom_cycle(); break;
            case 9: ed_tool = TL_STAMP; box_clear(); say_e("STAMP: TAP TO COPY, TAP TO PASTE", 90); break;
            case 10: ed_tool = TL_FILL; box_clear(); say_e("FILL: TAP TO FILL THE ROW", 90); break;
            case 11:
                if (ed_tool == TL_BOX) { bx_copy ^= 1; box_clear(); say_e(bx_copy ? "BOX COPY: DRAG TO COPY" : "BOX: DRAG IT TO MOVE", 90); }
                else { ed_tool = TL_BOX; box_clear(); say_e(bx_copy ? "BOX COPY: DRAG A BOX" : "BOX: DRAG A BOX", 90); }
                break;
            case 12: reset_tap(); break; }
            return;
        }
        if (hit(210, 178, 44, 12, tx_, ty_)) { help_t = 1; ui_tap(); return; }
        if (ty_ >= MINI_Y && ty_ < MINI_Y + 10) { ed_sx = tx_ * W.len * cs() / 256 - 128; clamp_scroll(); pan_on = 0; return; }
        if (ty_ >= TAB_Y && ty_ < TAB_Y + 12) {
            int ntp = (NTAB + TABP - 1) / TABP;
            if (tx_ < 8 || tx_ >= 248) { tabpage = (tabpage + (tx_ < 8 ? ntp - 1 : 1)) % ntp; ed_tab = tabpage * TABP; ed_idx = 0; box_clear(); ui_tap(); return; }
            int k = (tx_ - 8) / 80; if (k >= 0 && k < TABP) { int t = tabpage * TABP + k; if (t < NTAB) { ed_tab = t; ed_idx = 0; ed_tool = TL_DRAW; box_clear(); ui_tap(); } }
            return;
        }
        if (ty_ >= BAG_Y && ty_ < BAG_Y + 32)
        {
            int k = tx_ / 36;
            if (k < tab_n(ed_tab))
            {
                if (part_locked(&BAG[ed_tab][k])) { say_e("MEDALS UNLOCK THIS PART", 90); ui_tap(); return; }
                ed_idx = k; ed_tool = TL_DRAW; box_clear(); ui_tap();
            }
            return;
        }
        if (cell_at(tx_, ty_, &c, &r))
        {
            last_c = last_r = -1; moving = 0; pan_on = 0;
            if (ed_tool == TL_PAN) { pan_on = 1; pan_lx = tx_; pan_ly = ty_; }
            else if (ed_tool == TL_STAMP || ed_tool == TL_FILL) { undo_push(); if (ed_tool == TL_STAMP) stamp_at(c, r); else fill_row(c, r); }
            else if (ed_tool == TL_BOX)
            {
                if (bx_sel && bx_ready && in_box(c, r)) { bx_drag = 2; bx_pc = c; bx_pr = r; bx_ox = bx_oy = 0; }
                else { bx_sel = 0; bx_ready = 0; bx_drag = 1; bx_dc = bx_c0 = bx_c1 = c; bx_dr = bx_r0 = bx_r1 = r; }
            }
            else if (ed_tool == TL_MOVE)
            {
                undo_push();
                if (is_loop_cell(W.o[r][c])) { moving = 0; say_e("LOOPS: ERASE THEN PLACE", 60); }
                else if (W.t[r][c] == T_TUNNEL) { moving = 0; say_e("TUNNELS: ERASE THEN PLACE", 60); }
                else if (W.o[r][c]) { mv_o = W.o[r][c]; mv_t = 0; W.o[r][c] = 0; moving = 1; }
                else if (W.t[r][c]) { mv_t = W.t[r][c]; mv_o = 0; W.t[r][c] = 0; moving = 1; }
                mv_fc = c; mv_fr = r; edit_ver++;
            }
            else { undo_push(); stroke(c, r, 1); }
        }
    }
    else if (pheld)
    {
        if (pan_on) { int dx = tx_ - pan_lx, dy = ty_ - pan_ly; ed_sx -= dx; ed_sy -= dy; ed_vx = -dx * 256; ed_vy = -dy * 256; pan_lx = tx_; pan_ly = ty_; clamp_scroll(); }
        else if (ty_ >= MINI_Y && ty_ < MINI_Y + 10 && !moving && last_c < 0) { ed_sx = tx_ * W.len * cs() / 256 - 128; clamp_scroll(); }
        else if (ed_tool == TL_BOX && bx_drag && cell_at(tx_, ty_, &c, &r)) { if (bx_drag == 1) { bx_c1 = c; bx_r1 = r; } else { bx_ox = c - bx_pc; bx_oy = r - bx_pr; } }
        else if (ed_tool != TL_MOVE && ed_tool != TL_BOX && last_c >= 0 && cell_at(tx_, ty_, &c, &r)) stroke(c, r, 0);
    }
    else if (prel)
    {
        if (pan_on) pan_on = 0;
        if (ed_tool == TL_BOX && bx_drag)
        {
            if (bx_drag == 1) { box_norm(); bx_sel = 1; box_lift(); bx_drag = 0; say_e(bx_copy ? "BOX COPY: DRAG TO COPY" : "BOX: DRAG IT TO MOVE", 80); }
            else if (bx_drag == 2) { int ox = bx_ox, oy = bx_oy; bx_drag = 0; box_apply(ox, oy); }
            last_c = last_r = -1;
        }
        else if (moving)
        {
            int ok = 0; moving = 0;
            if (cell_at(lastx, lasty, &c, &r)) { if (mv_o) ok = put_obj(c, r, mv_o); else ok = put_tile(c, r, mv_t); }
            if (!ok) { if (mv_o) W.o[mv_fr][mv_fc] = mv_o; else W.t[mv_fr][mv_fc] = mv_t; }
            edit_ver++;
        }
        last_c = last_r = -1;
    }
    if (ox != ed_sx || oy != ed_sy) edit_ver++;
}

static void mini_col_row(int c, u16 *out)
{
    for (int r = 0; r < LH; r++) { int t = W.t[r][c], o = W.o[r][c]; u16 col = 0; if (o && o < O_LOOPMARK) col = C_RED; else if (t == T_LOOP) col = C_ACC; else if (t == T_GOAL) col = C_WHITE; else if (t == T_START) col = C_GRN; else if (t == T_COIN) col = C_GOLD; else if (solid_t(t) || t == T_SLOPER || t == T_SLOPEL) col = cur_pal[t == T_GROUND ? 3 : 10]; out[r] = col; }
}
static void bg_rows_edit(int camx_) { bg_bake(W.theme, W.style); set_pal(W.theme, W.style); fb = botb; int off = ((camx_ / 3) & 255) & ~1; for (int y = 0; y < VH; y++) { u32 *d = (u32 *)&fb[(VY0 + y) * 256]; const u32 *s = (const u32 *)&bgbuf[78 + y][off]; for (int i = 0; i < 128; i += 4) { d[i] = s[i]; d[i + 1] = s[i + 1]; d[i + 2] = s[i + 2]; d[i + 3] = s[i + 3]; } } }
static void draw_help(void)   // the building card: every tool in plain words
{
    rect(4, 16, 248, 154, 0x8000);
    bevelled(6, 18, 244, 150, CRGB(6, 6, 14), C_GOLD, 0);
    ctext(128, 21, "BUILDING - QUICK HELP", C_GOLD);
    static const char *L[] = { "PEN: TAP OR DRAG TO PAINT", "ERASE: TAP A TILE", "FILL: PAINT THE WHOLE ROW",
        "STAMP: TAP COPY, TAP PASTE", "BOX: DRAG A BOX, DRAG IT", "BOX BUTTON AGAIN: COPY MODE", "MOVE: DRAG THINGS AROUND", "HAND: DRAG TO SCROLL",
        "ZOOM: TAP FOR TILE SIZE", "UNDO/REDO: RING ARROWS", "PLAY: TRY FROM THE START",
        "X=FROM HERE: TRY AT THE VIEW", "SOUND FX: PEN AN EMPTY CELL", "TOUCH ONE IN PLAY: IT PLAYS", "RESET: TAP TWICE TO ERASE ALL", "MEDALS UNLOCK A LOCKED PART", "TAP TO CLOSE" };
    for (int i = 0; i < 17; i++) text(12, 31 + i * 8, L[i], i == 16 ? C_GREY : C_WHITE);
}
static void draw_edit_bottom(void)
{
    static const int TOOLI[11] = { A_UI_MENU, A_UI_PLAY, A_UI_SUB, A_UI_UNDO, A_UI_REDO, A_UI_ERASE, A_UI_HAND, A_UI_PEN, A_UI_ZOOM, A_UI_LOCK, A_UI_PEN };
    int c = cs(); bot_bg(); reveal = 1; draw_o = W.o;
    bg_rows_edit(ed_sx * 16 / c);
    int c0 = ed_sx / c, r0 = ed_sy / c, offx = ed_sx % c, offy = ed_sy % c;
    for (int j = r0; j < LH; j++) { int y = VY0 + (j - r0) * c - offy; if (y >= VY0 + VH) break; for (int i = c0 - (c0 > 3 ? 3 : c0); i < W.len; i++) { int x = (i - c0) * c - offx; if (x >= 256) break; if (x < -c * 4) continue; int t = W.t[j][i]; if (!t) continue; if (x < -c && !(t == T_LOOP && W.o[j][i] == O_LOOPMARK)) continue; draw_tile(t, x, y, c, W.t, W.len, i, j); } }
    for (int j = r0; j < LH; j++) { int y = VY0 + (j - r0) * c - offy; if (y >= VY0 + VH) break; for (int i = c0; i < W.len; i++) { int x = (i - c0) * c - offx; if (x >= 256) break; int o = W.o[j][i]; if (!o || o >= O_LOOPMARK) continue; draw_obj(o, x, y, c, 1, 0); } }
    for (int j = r0; j < LH; j++) { int y = VY0 + (j - r0) * c - offy; if (y >= VY0 + VH) break; for (int i = c0; i < W.len; i++) { int x = (i - c0) * c - offx; if (x >= 256) break; int o = W.o[j][i]; if (o >= O_FX) fx_draw(x, y, c, o - O_FX, 0); } }
    if (moving && pheld) { if (mv_o) draw_obj(mv_o, tx_ - c / 2, ty_ - c / 2, c, 1, 0); else draw_tile(mv_t, tx_ - c / 2, ty_ - c / 2, c, W.t, W.len, 0, 0); }
    if (ed_tool == TL_BOX && (bx_sel || bx_drag))
    {   // the selection frame; while dragging it, a ghost shows where the block will land
        int a0 = bx_c0 < bx_c1 ? bx_c0 : bx_c1, a1 = bx_c0 < bx_c1 ? bx_c1 : bx_c0, b0 = bx_r0 < bx_r1 ? bx_r0 : bx_r1, b1 = bx_r0 < bx_r1 ? bx_r1 : bx_r0;
        int gx0 = bx_drag == 2 ? bx_ox : 0, gy0 = bx_drag == 2 ? bx_oy : 0;
        if (bx_drag == 2) for (int r = b0; r <= b1; r++) for (int cc = a0; cc <= a1; cc++) if (!bx_lk[r][cc])
        {
            int x = (cc + gx0 - c0) * c - offx, y = VY0 + (r + gy0 - r0) * c - offy; if (y < VY0 || y >= VY0 + VH) continue;
            if (bx_t[r][cc]) { reveal = 1; draw_tile(bx_t[r][cc], x, y, c, bx_t, LW, cc, r); }
            if (bx_o[r][cc] >= O_FX) fx_draw(x, y, c, bx_o[r][cc] - O_FX, 0); else if (bx_o[r][cc]) draw_obj(bx_o[r][cc], x, y, c, 1, 0);
        }
        int sx = (a0 + gx0 - c0) * c - offx, sy = VY0 + (b0 + gy0 - r0) * c - offy, sw_ = (a1 - a0 + 1) * c, sh_ = (b1 - b0 + 1) * c;
        u16 bc = bx_copy ? C_GOLD : C_ACC;
        frame(sx, sy, sw_, sh_, bc); frame(sx - 1, sy - 1, sw_ + 2, sh_ + 2, bc); frame(sx + 2, sy + 2, sw_ - 4, sh_ - 4, 0x8000);
    }
    if (have_trail) for (int i = 0; i < trail_n; i++) { int x = trail_x[i] * c / 16 - ed_sx, y = VY0 + trail_y[i] * c / 16 - ed_sy; if (x >= 0 && x < 256 && y >= VY0 && y < VY0 + VH) rect(x, y, 2, 2, (i & 1) ? C_WHITE : C_GOLD); }
    // toolbar (drawn over any grid overflow)
    rect(0, 0, 256, VY0, 0x8000); rect(0, 0, 256, VY0 - 1, CRGB(4, 4, 10));
    for (int i = 0; i < TOOLN; i++) {
        int bx_ = i * TPITCH + 1, bw_ = TPITCH - 1;
        int on = (i == 5 && ed_tool == TL_ERASE) || (i == 6 && ed_tool == TL_PAN) || (i == 7 && ed_tool == TL_MOVE) || (i == 9 && ed_tool == TL_STAMP) || (i == 10 && ed_tool == TL_FILL) || (i == 11 && ed_tool == TL_BOX) || (i == 12 && reset_confirm > 0);
        int dn = flash_t > 0 && flash_t < 5 && hit(bx_, 1, bw_, 16, flash_x, flash_y);
        bevelled(bx_, 1, bw_, 16, on ? CRGB(14, 12, 4) : C_BTN, on ? C_GOLD : 0, dn);
        int ix = bx_ + 1, iy = 1 + (dn ? 1 : 0);
        if (i == 11) {   // BOX: a hollow rectangle with a cross in it (gold corners when copy mode is on)
            u16 cc = bx_copy ? C_GOLD : C_WHITE;
            rect(ix + 1, iy + 2, 14, 1, cc); rect(ix + 1, iy + 13, 14, 1, cc); rect(ix + 1, iy + 2, 1, 12, cc); rect(ix + 14, iy + 2, 1, 12, cc);
            rect(ix + 5, iy + 7, 6, 2, cc); rect(ix + 7, iy + 5, 2, 6, cc);
        } else if (i == 12) {   // RESET ROCKET: a red bomb with a fuse that lights while the second tap waits
            rect(ix + 4, iy + 5, 8, 8, 0x8000); rect(ix + 5, iy + 6, 6, 6, CRGB(30, 8, 8)); rect(ix + 6, iy + 7, 2, 2, C_WHITE);
            rect(ix + 8, iy + 2, 1, 3, CRGB(26, 22, 14)); rect(ix + 9, iy + 1, 2, 2, reset_confirm > 0 ? C_GOLD : C_RED);
        } else icon(TOOLI[i], ix, iy);
        if (on) rect(bx_ + 1, 16, bw_ - 2, 1, C_GOLD);          // the active tool keeps a gold foot line
    }
    // minimap / scroll bar
    rect(0, MINI_Y - 1, 256, 12, 0x8000); rect(0, MINI_Y, 256, 10, CRGB(1, 1, 4));
    for (int x = 0; x < 256; x++) { int cc = x * W.len / 256; u16 col[LH]; mini_col_row(cc, col); for (int r = 0; r < 6; r++) { u16 v = col[r * 2] ? col[r * 2] : col[r * 2 + 1]; if (v) px(x, MINI_Y + 2 + r, v); } }
    frame(ed_sx * 256 / (W.len * c), MINI_Y, 256 * 256 / (W.len * c) + 1 > 256 ? 256 : 256 * 256 / (W.len * c) + 1, 10, C_WHITE);
    // item bag: tabs + items
    // tabs: four full words per page with arrows, so every category is read as a word instead of a stub
    bevelled(0, TAB_Y, 8, 12, C_BTN, 0, 0); ctext(4, TAB_Y + 2, "<", C_WHITE);
    bevelled(248, TAB_Y, 8, 12, C_BTN, 0, 0); ctext(252, TAB_Y + 2, ">", C_WHITE);
    for (int k = 0; k < TABP; k++) {
        int t = tabpage * TABP + k; if (t >= NTAB) break; int x = 8 + k * 80;
        bevelled(x, TAB_Y, 80, 12, t == ed_tab ? CRGB(12, 10, 4) : C_BTN, t == ed_tab ? C_GOLD : 0, 0);
        ctext(x + 40, TAB_Y + 2, TAB_NAMES[t], t == ed_tab ? C_GOLD : C_WHITE);
    }
    rect(0, BAG_Y - 1, 256, 36, 0x8000); rect(0, BAG_Y, 256, 34, CRGB(3, 3, 8));
    for (int k = 0; k < tab_n(ed_tab); k++)
    {
        const Item *it = &BAG[ed_tab][k]; int x = k * 36 + 1, y = BAG_Y + 1; int lk = part_locked(it);
        panel(x, y, 34, 32, (k == ed_idx && ed_tool == TL_DRAW) ? CRGB(11, 11, 3) : C_BTN);
        if (lk) { rect(x + 1, y + 1, 32, 30, CRGB(4, 4, 8)); icon(A_UI_LOCK, x + 9, y + 8); continue; }
        if (it->kind == K_FX) { fx_draw(x + 9, y + 8, 16, it->id, 0); continue; }
        reveal = 1; set_pal(W.theme, W.style); draw_o = 0;
        if (it->kind == K_OBJ) { draw_obj(it->id, x + 9, y + 8, 16, 1, 0); }
        else if (it->id == T_LIFT || it->id == T_FALL) draw_tile(it->id, x + 3, y + 12, 10, W.t, W.len, 0, 0);
        else if (it->id == T_LOOP) blit_sc(AR(A_RING), 64, 64, x + 5, y + 3, 24, 26, 0);
        else if (it->id == T_TUNNEL) { blit_sc(AR(A_TUBE0), 16, 16, x + 12, y + 5, 9, 8, 0); blit_sc(AR(A_TUBE4), 16, 16, x + 12, y + 13, 9, 8, 0); blit_sc(AR(A_TUBE8), 16, 16, x + 12, y + 21, 9, 8, 0); }
        else if (it->id == T_PIPE || it->id == T_ONEWAY || it->id == T_GOAL) { static u8 dummy[LH][LW]; dummy[1][1] = it->id == T_ONEWAY ? T_ONEWAY : T_AIR; draw_tile(it->id, x + 9, y + 8, 16, dummy, 5, 1, 1); }
        else draw_tile(it->id, x + 9, y + 8, 16, W.t, W.len, 0, 0);
        draw_o = W.o;
    }
    rect(0, 177, 256, 15, 0x8000); rect(0, 178, 256, 14, CRGB(1, 1, 4));
    { const char *nm = ed_tool == TL_ERASE ? "ERASER: TAP A TILE" : ed_tool == TL_PAN ? "HAND: DRAG TO SCROLL" : ed_tool == TL_MOVE ? "MOVE: DRAG THINGS" : ed_tool == TL_STAMP ? (st_ok ? "STAMP: TAP TO PASTE" : "STAMP: TAP TO COPY") : ed_tool == TL_FILL ? "FILL: PAINT THE ROW" : ed_tool == TL_BOX ? (bx_sel ? (bx_copy ? "BOX COPY: DRAG TO COPY" : "BOX: DRAG IT TO MOVE") : (bx_copy ? "BOX COPY: DRAG A BOX" : "BOX: DRAG A BOX")) : BAG[ed_tab][ed_idx].name;
      char line[48]; if (ed_tool == TL_DRAW) sprintf(line, "PEN: %s", nm); else strncpy(line, nm, 31), line[31] = 0;
      if (emsg_t > 0) text(4, 181, emsg, C_GOLD); else text(4, 181, line, C_WHITE); }
    bevelled(210, 178, 44, 12, CRGB(6, 8, 16), C_GOLD, 0); ctext(232, 180, "HELP", C_WHITE);
    if (help_t) draw_help();
    reveal = 0;
}
static void draw_edit_top(void)
{
    int c = cs(), cx = ed_sx * 16 / c + (256 * 16 / c) / 2 - 128; if (cx < 0) cx = 0; if (cx > W.len * 16 - 256) cx = W.len * 16 - 256;
    fb = TOPFB; reveal = 1; draw_world(cx, W.t, W.o, W.theme, W.style, W.len, 0); draw_static_objs(cx, W.o, W.len);
    for (int r = 0; r < LH; r++) for (int cc = 0; cc < W.len; cc++) { int o = W.o[r][cc]; if (o >= O_FX) { int x = cc * 16 - cx, y = r * 16; if (x >= -16 && x < 256 && y < 192) fx_draw(x, y, 16, o - O_FX, 0); } }
    reveal = 0;
    { int fx = ed_sx * 16 / c - cx, fy = ed_sy * 16 / c, fw = 256 * 16 / c, fh = VH * 16 / c; if (fx < 0) { fw += fx; fx = 0; } if (fx + fw > 255) fw = 255 - fx; if (fy + fh > 191) fh = 191 - fy; frame(fx, fy, fw, fh, CRGB(31, 31, 8)); }
    char b[48]; sprintf(b, "%s  %s", W.name, THEME_NAMES[W.theme]); rect(0, 0, 256, 11, 0x8000); rect(0, 0, 256, 10, CRGB(1, 1, 4)); text(4, 1, b, C_WHITE);
    {   // course limits shown while building, so a big course never surprises the player at save time
        int parts = 0, foes = 0;
        for (int r = 0; r < LH; r++) for (int c = 0; c < W.len; c++) { if (W.t[r][c]) parts++; if (W.o[r][c] && W.o[r][c] < O_LOOPMARK) foes++; }
        sprintf(b, "%d/%dP %dF", parts, PARTS_MAX, foes);
        text(254 - (int)strlen(b) * 8, 1, b, parts > PARTS_MAX ? C_RED : C_GREY);
    }
    if (W.cleared) text(6, 1, "CLEARED", C_GRN);
    for (int r = 0; r < LH; r++) for (int cc = 0; cc < W.len; cc++)   // pins: the start and the goal, so a maker never loses them
    { int t = W.t[r][cc]; if (t != T_START && t != T_GOAL) continue; int x = cc * 16 - cx, y = r * 16; if (x < -16 || x > 250 || y > 170) continue;
      rect(x, y, 16, 16, 0x8000); rect(x + 1, y + 1, 14, 14, t == T_START ? C_GRN : 0x7FFF); rect(x + 3, y + 3, 10, 10, 0x8000); rect(x + 5, y + 5, 6, 6, t == T_START ? C_GRN : C_WHITE); }
    if (ban_t > 0) { panel(20, 70, 216, 50, CRGB(2, 2, 8)); textc(128, 78, "NEW CHARACTER UNLOCKED", C_GOLD); textc(128, 94, hname[1], C_WHITE); hero_scaled(112, 100, 16, 16, 0, 1, 0); }
}

// ---- settings screen (course settings) + name keyboard
static const char *SCRN[4] = { "OFF", "SLOW", "MEDIUM", "FAST" };
static int set_row_btn(int row, int mx, int my) { int y = 17 + row * 16; if (my < y || my >= y + 15) return 0; if (mx >= 96 && mx < 114) return -1; if (mx >= 230 && mx < 248) return 1; return 0; }
// one panel for the whole course: look, time, length, name, the win condition (WIN) and which area you are editing.
static void draw_settings(void)
{
    char b[26]; bot_bg(); textc(128, 5, emsg_t > 0 ? emsg : "COURSE", emsg_t > 0 ? C_GOLD : C_ACC);
    static const char *LAB[9] = { "THEME", "STYLE", "TIMER", "SCROLL", "LENGTH", "NAME", "WIN", "AREA", "MUSIC" };
    for (int i = 0; i < 9; i++)
    {
        int y = 17 + i * 16; text(4, y + 4, LAB[i], C_WHITE);
        if (i != 7) { btn(96, y, 18, 15, "<", C_BTN); btn(230, y, 18, 15, ">", C_BTN); }
        panel(116, y, 112, 15, CRGB(2, 2, 7));
        if (i == 0) strcpy(b, THEME_NAMES[W.theme]); else if (i == 1) strcpy(b, STYLE_NAMES[W.style]); else if (i == 2) { if (W.timer) sprintf(b, "%d", W.timer); else strcpy(b, "OFF"); }
        else if (i == 3) strcpy(b, SCRN[W.scroll]); else if (i == 4) sprintf(b, "%d", W.len); else if (i == 5) strcpy(b, W.name);
        else if (i == 6) strcpy(b, CONDS[W.win % NCONDS].name); else if (i == 7) strcpy(b, ed_area ? "SUB AREA" : "MAIN");
        else if (W.pad == 0) strcpy(b, "AUTO"); else if (W.pad > NSONG) strcpy(b, "OFF"); else strcpy(b, SONG_NAME[W.pad - 1]);
        b[13] = 0; textc(172, y + 4, b, C_GOLD);
    }
    btn(4, 168, 78, 18, "SAVE", CRGB(4, 12, 5)); btn(90, 168, 78, 18, "MENU", CRGB(8, 3, 3)); btn(174, 168, 78, 18, "BACK", C_BTN);
}
static void set_adjust(int row, int d)
{
    edit_ver++; W.cleared = 0;
    if (row == 0) W.theme = (W.theme + d + TH_N) % TH_N;
    else if (row == 1) W.style = (W.style + d + NSTYLE) % NSTYLE;
    else if (row == 2) { int v = (int)W.timer + d * 50; if (v < 0) v = 0; if (v > 990) v = 990; W.timer = (u16)v; }
    else if (row == 3) W.scroll = (W.scroll + d + 4) % 4;
    else if (row == 6) W.win = (u8)((W.win + d + NCONDS) % NCONDS);
    else if (row == 8) W.pad = (u8)((W.pad + d + 8) % 8);
    else if (row == 4)
    {
        int nl = W.len + d * 10; if (nl < 30) nl = 30; if (nl > LW) nl = LW;
        if (nl < W.len) for (int r = 0; r < LH; r++) for (int cc = nl; cc < W.len; cc++) { W.t[r][cc] = 0; W.o[r][cc] = 0; }
        else for (int cc = W.len; cc < nl; cc++) { W.t[10][cc] = T_GROUND; W.t[11][cc] = T_GROUND; }
        W.len = nl; clamp_scroll(); if (nl < W.len || !valid_level(&W)) say_e("CHECK START + GOAL", 80);
    }
}
static int kb_active; static char kb_buf[14];
static const char *KBR[4] = { "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789 .-!" };
static void draw_keyb(void)
{
    bot_bg(); textc(128, 6, "LEVEL NAME", C_ACC); panel(20, 20, 216, 20, CRGB(2, 2, 7)); { char t[16]; sprintf(t, "%s%s", kb_buf, (gfrm & 16) ? "_" : " "); text(28, 26, t, C_GOLD); }
    for (int r = 0; r < 4; r++) for (int k = 0; k < 10; k++) { char s[2] = { KBR[r][k], 0 }; btn(8 + k * 24, 48 + r * 24, 23, 22, s, C_BTN); }
    btn(8, 150, 70, 22, "DELETE", CRGB(8, 3, 3)); btn(90, 150, 70, 22, "CLEAR", C_BTN); btn(172, 150, 76, 22, "DONE", CRGB(4, 12, 5));
}
static void keyb_update(void)
{
    if (!pdown) return; int n = strlen(kb_buf);
    for (int r = 0; r < 4; r++) for (int k = 0; k < 10; k++) if (hit(8 + k * 24, 48 + r * 24, 23, 22, tx_, ty_)) { if (n < 12) { kb_buf[n] = KBR[r][k]; kb_buf[n + 1] = 0; } ui_tap(); }
    if (hit(8, 150, 70, 22, tx_, ty_)) { if (n) kb_buf[n - 1] = 0; ui_tap(); }
    if (hit(90, 150, 70, 22, tx_, ty_)) { kb_buf[0] = 0; ui_tap(); }
    if (hit(172, 150, 76, 22, tx_, ty_)) { if (!kb_buf[0]) strcpy(kb_buf, "LEVEL"); strcpy(W.name, kb_buf); edit_ver++; mode = M_SET; ui_tap(); }
}
static void settings_update(void)
{
    if (emsg_t > 0) emsg_t--;
    if (kd_ & KEY_B) { mode = M_EDIT; return; }
    if (!pdown) return;
    for (int i = 0; i < 9; i++) { int d = set_row_btn(i, tx_, ty_); if (d) { set_adjust(i, d); ui_tap(); } }
    if (hit(116, 17 + 7 * 16, 112, 15, tx_, ty_)) { area_toggle(); ui_tap(); return; }
    if (hit(116, 17 + 5 * 16, 112, 15, tx_, ty_)) { strcpy(kb_buf, W.name); mode = M_KEYB; ui_tap(); return; }
    if (hit(4, 168, 78, 18, tx_, ty_)) do_save();
    else if (hit(90, 168, 78, 18, tx_, ty_)) { if (valid_level(ed_area ? &SUB : &W)) { do_save(); mode = M_SLOTS; } else if (discard_t > 0) mode = M_SLOTS; else { say_e("TAP MENU AGAIN TO DISCARD", 120); discard_t = 120; } }
    else if (hit(174, 168, 78, 18, tx_, ty_)) mode = M_EDIT;
}

// ---- lessons: one short page per tab, the Mario Maker 3DS way of teaching the maker instead of the player. A lesson
// opens the editor on its own tab with a fresh level, and a finished page keeps a tick in the save.
typedef struct { const char *title, *a, *b, *c; int tab; } Lesson;
static const Lesson LESSON[8] =
{
    { "1 THE GROUND", "THE PEN PAINTS THE FLOOR",   "SPIN ROLLS ON FLAT GROUND",  "DRAG TO DRAW A LONG FLOOR" },
    { "2 BLOCKS",    "? BLOCKS GIVE POWER WHEN HIT", "AGAIN FOR A SECOND SETTING", "LIKE A HIGH SPRING" },
    { "3 ITEMS",     "COIN, SPRING, START AND GOAL", "A COURSE NEEDS START AND GOAL", "TAP START, THEN THE FLOOR" },
    { "4 ENEMIES",   "TAP AN ENEMY, THEN THE LEVEL", "A WALKER CHASES YOU ON SIGHT", "TAP IT AGAIN FOR WINGS" },
    { "5 BOSSES",    "ONE BOSS PER COURSE",           "FIVE HITS BREAK A BOSS",      "IT STAYS DOWN IN THAT RUN" },
    { "6 GADGETS",   "THE SWITCH FLIPS ON AND OFF",  "BLOCKS ARE SOLID ONE WAY",    "TAP AGAIN FOR A TALL FLAME" },
    { "7 SPIN",      "A LOOP NEEDS SPEED AND FLOOR", "THE TUNNEL: RUN IN LOW AND",  "COME OUT HIGH, OR DROP IN" },
    { "8 PIECES",    "LIFT, KEY, DOOR AND WARP PIPE", "A WARP PIPE LEADS TO THE SUB", "AREA, AND IT SAVES TOO" },
};
static void draw_lesson(void)
{
    char b[40]; bot_bg();
    if (!lesson_open)
    {
        textc(128, 4, "LESSONS - TAP ONE", C_ACC);
        for (int i = 0; i < 8; i++)
        {
            int x = 8 + (i & 1) * 122, y = 18 + (i >> 1) * 34, dn = lesson_done(i);
            panel(x, y, 116, 30, dn ? CRGB(4, 13, 6) : CRGB(6, 6, 14));
            text(x + 6, y + 4, LESSON[i].title, dn ? C_GRN : C_WHITE);
            text(x + 6, y + 16, dn ? "DONE - TAP AGAIN" : "TAP TO READ", C_GREY);
        }
        btn(10, 168, 60, 20, "BACK", C_BTN); sprintf(b, "%d/8 DONE", lessons_done()); textc(180, 174, b, C_GOLD);
    }
    else
    {
        const Lesson *L = &LESSON[lesson_sel];
        panel(10, 18, 236, 104, CRGB(2, 2, 8));
        textc(128, 26, L->title, C_GOLD);
        text(20, 44, L->a, C_WHITE); text(20, 60, L->b, C_WHITE); text(20, 76, L->c, C_GREY);
        textc(128, 100, lesson_done(lesson_sel) ? "YOU HAVE READ THIS ONE" : "TRY IT OPENS THE EDITOR", lesson_done(lesson_sel) ? C_GRN : C_ACC);
        btn(10, 130, 76, 24, "TRY IT", CRGB(5, 12, 5)); btn(90, 130, 76, 24, "NEXT", C_BTN); btn(170, 130, 76, 24, "BACK", C_BTN);
    }
}
static void lesson_update(void)
{
    if (kd_ & KEY_B) { if (lesson_open) lesson_open = 0; else mode = M_MENU; return; }
    if (!pdown) return;
    if (!lesson_open)
    {
        for (int i = 0; i < 8; i++) if (hit(8 + (i & 1) * 122, 18 + (i >> 1) * 34, 116, 30, tx_, ty_)) { lesson_sel = i; lesson_open = 1; ui_tap(); return; }
        if (hit(10, 168, 60, 20, tx_, ty_)) mode = M_MENU;
        return;
    }
    if (hit(10, 130, 76, 24, tx_, ty_))   // TRY IT: a fresh level, the editor open on the lesson's tab
    {
        new_level(&W, 0); memset(&SUB, 0, sizeof SUB); ed_area = 0; ed_tab = LESSON[lesson_sel].tab; ed_idx = 0; ed_tool = TL_DRAW;
        edit_ver++; ed_sx = 0; ed_sy = LH * 12 - VH; ed_zoom = 1; clamp_scroll(); u_n = r_n = 0; emsg_t = 0; have_trail = 0; st_ok = 0; box_clear(); bx_copy = 0; reset_confirm = 0;
        X.lessons |= (u8)(1 << lesson_sel); save_all(); mode = M_EDIT; ui_tap(); return;
    }
    if (hit(90, 130, 76, 24, tx_, ty_)) { lesson_sel = (lesson_sel + 1) % 8; ui_tap(); return; }
    if (hit(170, 130, 76, 24, tx_, ty_)) { lesson_open = 0; ui_tap(); }
}

// ---- title / menus
static void draw_scene_top(int logo_y)
{
    fb = TOPFB; bg_bake(TH_MEADOW, 1); set_pal(TH_MEADOW, 1); draw_o = 0; static u8 sc[LH][LW]; static int init; if (!init) { init = 1; for (int x = 0; x < LW; x++) { sc[10][x] = T_GROUND; sc[11][x] = T_GROUND; } }
    int cam = gfrm;
    bg_draw(cam, 1);
    for (int tx = cam / 16; tx <= cam / 16 + 16; tx++) { int x = tx * 16 - cam; draw_tile(T_GROUND, x, 160, 16, sc, 9999, tx % 200 + 20, 10); draw_tile(T_GROUND, x, 176, 16, sc, 9999, tx % 200 + 20, 11); if (tx % 5 == 0) draw_decor(TH_MEADOW, x, 160, tx); }
    int hx = (gfrm * 2) % 330 - 40, fr = (gfrm >> 2) & 3;
    if (((gfrm / 330) & 1) == 0) { hero_pose_draw(hx, 144, 0, 0, fr == 3 ? 2 : fr + 1, 0, 0); if (unlocked) hero_pose_draw(hx - 24, 144, 0, 1, fr == 3 ? 2 : fr + 1, 0, 0); }
    else blit(AR(A_BALL0F0 + ((gfrm >> 1) & 3) * 256), 16, 16, hx, 144, 0, 0);
    texto(128 - 108, 6, "A NOTAREAL GAME STUDIO GAME", C_WHITE);
    blit_rgb((const u16 *)(art_bin + A_LOGO_OFF), A_LOGO_W, A_LOGO_H, 12, logo_y);
}
static void draw_title_bottom(void) { bot_bg(); bigtext(22, 70, "TOUCH TO START", 2, (gfrm >> 4) & 1 ? C_GOLD : C_WHITE); textc(128, 120, "NOTAREAL GAME STUDIO DEV KIT", C_GREY); }
static void draw_menu_bottom(void)
{
    char b[48]; bot_bg();
    if (mksv_type() > 0) text(190, 3, (char *)(mksv_note[0] ? mksv_note : "CART"), C_GRN);
    else if (!saveok) text(190, 3, "NO SAVE", C_RED);
    sprintf(b, "%d/8 BUILT", nused()); btn2(10, 14, 236, 30, "BUILD LEVELS", b, CRGB(5, 12, 22));
    sprintf(b, "%d/40 CLEARED   %d/80 MEDALS", ncamp(), medal_count()); btn2(10, 48, 236, 30, "CAMPAIGN", b, CRGB(5, 14, 6));
    sprintf(b, "BEST %d  CLEAR RATE %d%%", X.ch_best, X.ch_levels ? X.ch_clears * 100 / X.ch_levels : 0); btn2(10, 82, 236, 30, "100 LIVES CHALLENGE", b, CRGB(18, 5, 5));
    btn(10, 116, 76, 22, "CREDITS", C_BTN); btn(90, 116, 76, 22, music_lbl(), C_BTN);
    btn(170, 116, 76, 22, "LESSONS", lessons_done() ? CRGB(4, 12, 5) : CRGB(10, 9, 3));
    sprintf(b, "HERO: %s", unlocked ? hname[hero_sel] : hname[0]); btn(10, 144, 236, 22, b, unlocked ? CRGB(12, 10, 3) : C_BTN);
    if (!unlocked) { sprintf(b, "SAVE %d MORE TO UNLOCK HERO 2", 4 - nused() > 0 ? 4 - nused() : 0); textc(128, 172, b, C_GREY); }
    else textc(128, 172, hero_sel ? "DOUBLE JUMP + ONE SPARK A LEVEL (R)" : "THE ALL-ROUNDER", C_GREY);
}
static void menu_update(void)
{
    if (!pdown) return;
    if (hit(10, 14, 236, 30, tx_, ty_)) { mode = M_SLOTS; ui_tap(); }
    else if (hit(10, 48, 236, 30, tx_, ty_)) { mode = M_CAMP; ui_tap(); }
    else if (hit(10, 82, 236, 30, tx_, ty_)) { mode = M_CHAL; ch_over = 0; ui_tap(); }
    else if (hit(10, 116, 76, 22, tx_, ty_)) { mode = M_CRED; ui_tap(); }
    else if (hit(90, 116, 76, 22, tx_, ty_)) { music_sel = (music_sel + 1) % (NSONG + 2); music_apply(); ui_tap(); }
    else if (hit(170, 116, 76, 22, tx_, ty_)) { lesson_open = 0; lesson_sel = 0; mode = M_LESSON; ui_tap(); }
    else if (hit(10, 144, 236, 22, tx_, ty_) && unlocked) { hero_sel ^= 1; save_all(); ui_tap(); }
}
// ---- course codes. Two players with no server can still pass a course on: the level is trimmed to its last used column,
// packed, and written in base 32 as text. A small course types in about a minute; a big one says so and points at the SD
// file export instead, which is the honest limit of a code without a network.
static char code_buf[240], code_typ[14]; static int code_typing;
static u8 code_img[LH * LW * 2 + 24], code_pk[160];
static const char B32[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
static void b32_enc(const u8 *d, int n, char *out)
{
    int bits = 0, o = 0; u32 v = 0;
    for (int i = 0; i < n; i++) { v = (v << 8) | d[i]; bits += 8; while (bits >= 5) { out[o++] = B32[(v >> (bits - 5)) & 31]; bits -= 5; } }
    if (bits) out[o++] = B32[(v << (5 - bits)) & 31];
    out[o] = 0;
}
static int b32_dec(const char *s, u8 *out, int cap)
{
    int bits = 0, o = 0; u32 v = 0;
    for (; *s; s++) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch == ' ' || ch == '-') continue; const char *p = strchr(B32, ch); if (!p) return 0;
        v = (v << 5) | (u32)(p - B32); bits += 5; if (bits >= 8) { if (o >= cap) return 0; out[o++] = (u8)((v >> (bits - 8)) & 255); bits -= 8; } }
    return o;
}
static int code_make(void)
{
    const Slot *s = &S[sel];
    if (!slot_ok(s)) { code_buf[0] = 0; return 0; }
    int last = 30;
    for (int c = s->len - 1; c >= 0; c--) { int any = 0; for (int r = 0; r < LH; r++) if (s->t[r][c] || s->o[r][c]) { any = 1; break; } if (any) { last = c + 1; break; } }
    if (last > s->len) last = s->len; if (last < 30) last = 30;
    u8 *p = code_img;
    *p++ = (u8)last; *p++ = s->theme; *p++ = (u8)((s->style & 3) | ((s->pad & 7) << 2)); *p++ = s->win; *p++ = s->scroll; *p++ = (u8)(s->timer & 255); *p++ = (u8)(s->timer >> 8);   // style bits 2-4 carry the course music
    memcpy(p, s->name, 14); p += 14;
    for (int r = 0; r < LH; r++) { memcpy(p, s->t[r], last); p += last; }
    for (int r = 0; r < LH; r++) { memcpy(p, s->o[r], last); p += last; }
    int n = mksv_pack(code_img, (int)(p - code_img), code_pk, sizeof code_pk);
    if (n <= 0) { code_buf[0] = 0; return 0; }
    b32_enc(code_pk, n, code_buf);
    return (int)strlen(code_buf);
}
static int code_take(void)
{
    static Slot tmp;
    int n = b32_dec(code_buf, code_pk, sizeof code_pk); if (n <= 0) return 0;
    int raw = mksv_unpack(code_pk, n, code_img, sizeof code_img); if (raw < 21) return 0;
    u8 *p = code_img; int last = *p++; int theme = *p++, st_raw = *p++, pad = (st_raw >> 2) & 7, style = st_raw & 3, win = *p++, scroll = *p++; int tm = *p; p++; tm |= *p << 8; p++;
    if (last < 30 || last > LW || theme >= TH_N || style >= NSTYLE || raw != 21 + LH * last * 2) return 0;
    memset(&tmp, 0, sizeof tmp); tmp.len = (u8)last; tmp.theme = (u8)theme; tmp.style = (u8)style; tmp.win = (u8)win; tmp.pad = (u8)pad; tmp.scroll = (u8)scroll; tmp.timer = (u16)tm;
    memcpy(tmp.name, p, 14); tmp.name[13] = 0; p += 14;
    for (int r = 0; r < LH; r++) { memcpy(tmp.t[r], p, last); p += last; }
    for (int r = 0; r < LH; r++) { memcpy(tmp.o[r], p, last); p += last; }
    if (!valid_level(&tmp)) return 0;
    tmp.used = 1; S[sel] = tmp; memset(&XS[sel], 0, sizeof XS[sel]);
    save_all();
    return 1;
}
static void draw_code(void)
{
    char b[40]; bot_bg(); textc(128, 4, "COURSE CODE", C_ACC);
    if (!code_typing)
    {
        textc(128, 17, S[sel].used ? "THIS SLOT AS A CODE - READ IT OUT" : "EMPTY SLOT - TYPE A CODE", C_GREY);
        for (int i = 0; i < 8; i++) { char r[26]; strncpy(r, code_buf + i * 24, 24); r[24] = 0; if (r[0]) text(4, 28 + i * 10, r, C_GOLD); }
        if (emsg_t > 0) textc(128, 110, emsg, C_GOLD); else { sprintf(b, "%d CHARS", (int)strlen(code_buf)); textc(128, 110, b, C_GREY); }
        btn(6, 122, 78, 20, "MAKE", CRGB(5, 12, 5)); btn(90, 122, 78, 20, "TYPE", CRGB(5, 8, 18)); btn(174, 122, 76, 20, "BACK", C_BTN);
        btn(6, 148, 116, 20, "SAVE TO SD", C_BTN); btn(130, 148, 120, 20, "LOAD FROM SD", C_BTN);
        textc(128, 176, "A CODE IS TEXT: A FRIEND TYPES IT", C_GREY);
    }
    else
    {
        textc(128, 8, "TYPE THE CODE", C_ACC);
        panel(8, 20, 240, 16, CRGB(2, 2, 7)); text(12, 24, code_typ, C_GOLD);
        for (int r = 0; r < 4; r++) for (int k = 0; k < 10; k++) { int i = r * 10 + k; if (i >= 32) break; char s[2] = { B32[i], 0 }; btn(8 + k * 24, 44 + r * 24, 23, 22, s, C_BTN); }
        btn(8, 146, 76, 22, "ADD", CRGB(5, 12, 5)); btn(90, 146, 76, 22, "DEL", CRGB(8, 3, 3)); btn(172, 146, 76, 22, "DONE", C_BTN);
    }
}
static void code_update(void)
{
    if (emsg_t > 0) emsg_t--;
    if (kd_ & KEY_B) { if (code_typing) code_typing = 0; else mode = M_SLOTS; return; }
    if (!pdown) return;
    if (!code_typing)
    {
        if (hit(6, 122, 78, 20, tx_, ty_)) { int n = code_make(); if (n) { sprintf(emsg, "CODE READY"); emsg_t = 90; } else { strcpy(emsg, "COURSE TOO BIG FOR A CODE"); emsg_t = 120; } ui_tap(); return; }
        if (hit(90, 122, 78, 20, tx_, ty_)) { code_buf[0] = 0; code_typ[0] = 0; code_typing = 1; ui_tap(); return; }
        if (hit(174, 122, 76, 20, tx_, ty_)) { mode = M_SLOTS; return; }
        if (hit(6, 148, 116, 20, tx_, ty_))
        {   // save the code as text next to the ROM, so it can also travel by card
            char p[140]; if (!saveok || !savepath[0]) say_e("NO SD CARD", 70);
            else { strcpy(p, savepath); char *d = strrchr(p, '.'); if (d) *d = 0; sprintf(p + strlen(p), "_lv%d.code", sel + 1); FILE *f = fopen(p, "wb");
                if (f) { fwrite(code_buf, 1, strlen(code_buf), f); fclose(f); say_e("CODE SAVED TO SD", 90); } else say_e("SAVE FAILED", 70); } return; }
        if (hit(130, 148, 120, 20, tx_, ty_))
        {
            char p[140]; if (!saveok || !savepath[0]) say_e("NO SD CARD", 70);
            else { strcpy(p, savepath); char *d = strrchr(p, '.'); if (d) *d = 0; sprintf(p + strlen(p), "_lv%d.code", sel + 1); FILE *f = fopen(p, "rb");
                if (f) { int n = (int)fread(code_buf, 1, sizeof code_buf - 1, f); code_buf[n] = 0; fclose(f); say_e(code_take() ? "COURSE LOADED" : "BAD CODE", 120); } else say_e("NO CODE FILE", 70); } return; }
        return;
    }
    for (int r = 0; r < 4; r++) for (int k = 0; k < 10; k++) { int i = r * 10 + k; if (i >= 32) break;
        if (hit(8 + k * 24, 44 + r * 24, 23, 22, tx_, ty_)) { int n = (int)strlen(code_typ); if (n < 12) { code_typ[n] = B32[i]; code_typ[n + 1] = 0; } ui_tap(); return; } }
    if (hit(8, 146, 76, 22, tx_, ty_)) { strncat(code_buf, code_typ, sizeof code_buf - strlen(code_buf) - 1); code_typ[0] = 0; ui_tap(); return; }
    if (hit(90, 146, 76, 22, tx_, ty_)) { int n = (int)strlen(code_typ); if (n) code_typ[n - 1] = 0; ui_tap(); return; }
    if (hit(172, 146, 76, 22, tx_, ty_)) { strncat(code_buf, code_typ, sizeof code_buf - strlen(code_buf) - 1); code_typ[0] = 0; code_typing = 0; say_e(code_take() ? "COURSE LOADED" : "BAD CODE", 120); return; }
}
static u16 mini_c(int th, int st, int t) { const u16 *p = (const u16 *)pal_bin + (th * NSTYLE + st) * 128; return t == T_GROUND ? p[3] : t == T_GOAL ? C_WHITE : (t == T_COIN || t == T_QCOIN) ? C_GOLD : t == T_LOOP ? C_ACC : p[10]; }
static void draw_slots(void)
{
    char b[40]; bot_bg(); textc(128, 5, "YOUR LEVELS", C_ACC);
    for (int i = 0; i < NSLOT; i++)
    {
        int x = 6 + (i & 3) * 62, y = 18 + (i >> 2) * 54; panel(x, y, 58, 50, i == sel ? CRGB(10, 10, 3) : C_BTN);
        if (S[i].used)
        {
            set_pal(S[i].theme, S[i].style); rect(x + 3, y + 3, 52, 24, sky_c(S[i].theme, 0)); rect(x + 3, y + 15, 52, 12, sky_c(S[i].theme, 1));
            for (int c = 0; c < 52; c++) for (int r = 0; r < 12; r++) { int t = S[i].t[r][c * S[i].len / 52]; if (t && (solid_t(t) || t == T_GOAL || t == T_COIN || t == T_LOOP || t == T_SLOPER || t == T_SLOPEL)) { u16 col = mini_c(S[i].theme, S[i].style, t); px(x + 3 + c, y + 3 + r * 2, col); px(x + 3 + c, y + 4 + r * 2, col); } }
            { char nm[8]; strncpy(nm, S[i].name, 7); nm[7] = 0; textc(x + 29, y + 30, nm, C_WHITE); } textc(x + 29, y + 40, S[i].cleared ? "CLEARED" : THEME_NAMES[S[i].theme], S[i].cleared ? C_GRN : C_GREY);
        }
        else { textc(x + 29, y + 16, "EMPTY", C_GREY); sprintf(b, "SLOT %d", i + 1); textc(x + 29, y + 32, b, CRGB(10, 10, 14)); }
    }
    btn(6, 128, 78, 20, "BUILD", CRGB(5, 12, 5)); btn(90, 128, 78, 20, "PLAY", S[sel].used ? CRGB(5, 12, 5) : CRGB(3, 3, 6)); btn(174, 128, 76, 20, confirm_t > 0 ? "ERASE?" : "ERASE", confirm_t > 0 ? CRGB(16, 3, 3) : CRGB(8, 3, 3));
    btn(6, 152, 58, 18, "EXPORT", C_BTN); btn(68, 152, 58, 18, "IMPORT", C_BTN); btn(130, 152, 58, 18, "CODE", C_BTN); btn(192, 152, 58, 18, "BACK", C_BTN);
    if (emsg_t > 0) textc(128, 176, emsg, C_GOLD); else { sprintf(b, "%d/8 BUILT", nused()); textc(128, 176, b, C_GREY); }
}
static void slots_update(void)
{
    if (confirm_t > 0) confirm_t--; if (emsg_t > 0) emsg_t--;
    int build = (kd_ & KEY_X) != 0, play = 0, erase = 0;
    if (kd_ & KEY_B) { mode = M_MENU; return; }
    if (kd_ & KEY_RIGHT) sel = (sel + 1) % NSLOT; if (kd_ & KEY_LEFT) sel = (sel + NSLOT - 1) % NSLOT; if (kd_ & (KEY_DOWN | KEY_UP)) sel = (sel + 4) % NSLOT;
    if (kd_ & KEY_A) { if (S[sel].used) play = 1; else build = 1; }
    if (pdown)
    {
        for (int i = 0; i < NSLOT; i++) if (hit(6 + (i & 3) * 62, 18 + (i >> 2) * 54, 58, 50, tx_, ty_)) { sel = i; ui_tap(); }
        if (hit(6, 128, 78, 20, tx_, ty_)) build = 1; if (hit(90, 128, 78, 20, tx_, ty_)) play = 1; if (hit(174, 128, 76, 20, tx_, ty_)) erase = 1;
        if (hit(192, 152, 58, 18, tx_, ty_)) { mode = M_MENU; ui_tap(); return; }
        if (hit(130, 152, 58, 18, tx_, ty_)) { code_buf[0] = 0; code_typing = 0; emsg_t = 0; if (S[sel].used) code_make(); mode = M_CODE; ui_tap(); return; }
        if (hit(6, 152, 58, 18, tx_, ty_))
        {
            char p[140]; if (!S[sel].used) say_e("NOTHING IN THIS SLOT", 70); else if (!S[sel].cleared) say_e("CLEAR IT BEFORE SHARING", 100); else if (!saveok || !savepath[0]) say_e("NO SD CARD", 70);
            else { lvl_path(p, sel); FILE *f = fopen(p, "wb"); if (f) { fwrite(&S[sel], sizeof(Slot), 1, f); fwrite(&XS[sel], sizeof(XS[sel]), 1, f); fclose(f); say_e("EXPORTED TO SD", 90); } else say_e("EXPORT FAILED", 70); }   // the sub area rides along after the level
        }
        if (hit(68, 152, 58, 18, tx_, ty_))
        {
            char p[140]; static Slot tmp; if (!saveok || !savepath[0]) say_e("NO SD CARD", 70);
            else { lvl_path(p, sel); FILE *f = fopen(p, "rb"); if (f && fread(&tmp, sizeof(Slot), 1, f) == 1 && slot_ok(&tmp) && valid_level(&tmp)) { tmp.used = 1; S[sel] = tmp; if (fread(&XS[sel], sizeof(XS[sel]), 1, f) != 1) memset(&XS[sel], 0, sizeof XS[sel]); save_all(); say_e("IMPORTED", 90); } else say_e("NO LEVEL FILE FOR SLOT", 90); if (f) fclose(f); }
        }
    }
    if (build) { if (S[sel].used) W = S[sel]; else new_level(&W, 0); sub_load(&SUB, sel); ed_area = 0; edit_ver++; ed_sx = 0; ed_sy = 0; ed_zoom = 1; ed_sy = LH * 12 - VH; clamp_scroll(); u_n = r_n = 0; emsg_t = 0; have_trail = 0; ed_tool = TL_DRAW; ed_tab = 0; ed_idx = 0; box_clear(); bx_copy = 0; reset_confirm = 0; mode = M_EDIT; ui_tap(); }
    else if (play && S[sel].used) { memset(&PSUB, 0, sizeof PSUB); if (XS[sel].len >= 30) { PSUB.len = XS[sel].len; PSUB.theme = S[sel].theme; memcpy(PSUB.t, XS[sel].t, sizeof PSUB.t); memcpy(PSUB.o, XS[sel].o, sizeof PSUB.o); } begin_play(&S[sel], C_SLOT, -1); }
    if (erase) { if (confirm_t > 0 && S[sel].used) { memset(&S[sel], 0, sizeof(Slot)); save_all(); confirm_t = 0; } else if (S[sel].used) confirm_t = 90; }
}
static int camp_open(int k) { return k == 0 || X.ccleared[k - 1] || X.ccleared[k]; }
static void draw_camp(void)
{
    char b[64]; bot_bg(); textc(128, 5, "CAMPAIGN", C_ACC); btn(6, 2, 54, 14, "LUCKY", CRGB(8, 6, 2));
    for (int k = 0; k < NCAMP; k++)
    {
        int x = 8 + (k % 8) * 30, y = 18 + (k / 8) * 23; int open = camp_open(k); panel(x, y, 28, 21, k == camp_sel ? CRGB(12, 11, 3) : X.ccleared[k] ? CRGB(4, 14, 6) : C_BTN);
        if (open)
        {
            int mb = medal_bits(k);
            sprintf(b, "%d-%d", k / 5 + 1, k % 5 + 1); textc(x + 14, y + 1, b, (k % 5 == 4) ? C_RED : C_WHITE);
            if (X.ccleared[k]) { sprintf(b, "%d", X.cbest[k]); textc(x + 14, y + 8, b, C_GOLD); }
            rect(x + 9, y + 15, 4, 4, (mb & 1) ? C_GOLD : CRGB(6, 6, 10)); rect(x + 16, y + 15, 4, 4, (mb & 2) ? C_GOLD : CRGB(6, 6, 10));
        }
        else icon(A_UI_LOCK, x + 6, y + 3);
    }
    camp_level(&CW, camp_sel); sprintf(b, "%s  %s", CW.name, THEME_NAMES[CW.theme]); textc(128, 137, b, C_WHITE);
    // the second medal's condition stays hidden until the first medal is earned, as Mario Maker 3DS does it
    { int mb = medal_bits(camp_sel); int coins = 0; for (int r = 0; r < LH; r++) for (int c = 0; c < CW.len; c++) if (CW.t[r][c] == T_COIN) coins++;
      if (!(mb & 1)) strcpy(b, "SECOND MEDAL: HIDDEN");
      else if (mb & 2) strcpy(b, "BOTH MEDALS EARNED");
      else if (coins > 0) sprintf(b, "MEDAL 2: ALL %d COINS", coins);
      else strcpy(b, "MEDAL 2: NO HITS"); }
    textc(128, 147, b, (medal_bits(camp_sel) & 2) ? C_GOLD : C_GREY);
    sprintf(b, "%ds%s%s   %d/80 MEDALS", CW.timer, CW.scroll ? " AUTO" : "", camp_sel % 5 == 4 ? " BOSS" : "", medal_count()); textc(128, 157, b, C_GREY);
    btn(20, 170, 100, 18, "PLAY", camp_open(camp_sel) ? CRGB(5, 12, 5) : CRGB(3, 3, 6)); btn(136, 170, 100, 18, "BACK", C_BTN);
}
static void camp_update(void)
{
    if (kd_ & KEY_B) { mode = M_MENU; return; }
    if (kd_ & KEY_RIGHT) camp_sel = (camp_sel + 1) % NCAMP; if (kd_ & KEY_LEFT) camp_sel = (camp_sel + NCAMP - 1) % NCAMP; if (kd_ & KEY_DOWN) camp_sel = (camp_sel + 8) % NCAMP; if (kd_ & KEY_UP) camp_sel = (camp_sel + NCAMP - 8) % NCAMP;
    int play = (kd_ & KEY_A) != 0;
    if (pdown)
    {
        for (int k = 0; k < NCAMP; k++) if (hit(8 + (k % 8) * 30, 18 + (k / 8) * 23, 28, 21, tx_, ty_)) { camp_sel = k; ui_tap(); }
        if (hit(20, 170, 100, 18, tx_, ty_)) play = 1; if (hit(136, 170, 100, 18, tx_, ty_)) { mode = M_MENU; return; }
    }
    if (play && camp_open(camp_sel)) { camp_level(&CW, camp_sel); memset(&PSUB, 0, sizeof PSUB); begin_play(&CW, C_CAMP, -1); }
    if ((kd_ & KEY_X) || (pdown && hit(6, 2, 54, 14, tx_, ty_)))   // LUCKY: one uncleared open course, drawn at random
    {
        int pick = -1, n = 0; for (int k = 0; k < NCAMP; k++) if (camp_open(k) && !X.ccleared[k]) n++;
        if (n > 0) { int r = (int)(vbl_count * 2654435761u) % n; for (int k = 0; k < NCAMP; k++) if (camp_open(k) && !X.ccleared[k] && r-- == 0) { pick = k; break; } }
        if (pick < 0) { pick = (int)(vbl_count * 2654435761u) % NCAMP; say_e("ALL CLEARED - A RANDOM ONE", 60); }
        camp_sel = pick; ui_tap();
    }
}
static void ch_next_level(void)
{
    int diff = 1 + ch_level / 2 + (int)(gseed & 1); if (diff > 9) diff = 9; int boss = (ch_level % 5) == 4;
    gen_level(&CW, (u32)vbl_count * 2654435761u + ch_level * 977u + 13u, (int)((vbl_count + ch_level * 3) % TH_N), diff, boss, (ch_level + 1) & 3);
    sprintf(CW.name, "LEVEL %d", ch_level + 1); X.ch_levels++; memset(&PSUB, 0, sizeof PSUB); begin_play(&CW, C_CHAL, -1);
}
static void draw_chal(void)
{
    char b[40]; bot_bg(); textc(128, 6, "100 LIVES CHALLENGE", C_ACC);
    sprintf(b, "BEST RUN: %d LEVELS", X.ch_best); textc(128, 30, b, C_GOLD);
    sprintf(b, "RUNS %d   LEVELS %d   CLEARS %d", X.ch_runs, X.ch_levels, X.ch_clears); textc(128, 46, b, C_WHITE);
    sprintf(b, "CLEAR RATE %d%%", X.ch_levels ? X.ch_clears * 100 / X.ch_levels : 0); textc(128, 60, b, C_GRN);
    if (ch_over) { sprintf(b, "GAME OVER - %d CLEARED", ch_this_clears); panel(10, 80, 236, 24, CRGB(14, 3, 3)); textc(128, 88, b, C_WHITE); }
    else textc(128, 88, "RANDOM LEVELS, 100 LIVES, GET FAR", C_GREY);
    btn(20, 130, 100, 28, "START", CRGB(5, 12, 5)); btn(136, 130, 100, 28, "BACK", C_BTN);
}
static void chal_update(void)
{
    if (kd_ & KEY_B) { mode = M_MENU; return; }
    int go = (kd_ & KEY_A) != 0;
    if (pdown) { if (hit(20, 130, 100, 28, tx_, ty_)) go = 1; if (hit(136, 130, 100, 28, tx_, ty_)) { mode = M_MENU; return; } }
    if (go) { ch_lives = 100; ch_level = 0; ch_over = 0; ch_this_clears = 0; X.ch_runs++; save_all(); ch_next_level(); }
}
static const char *CREDITS[] = { "SOMARI MAKER", "", "A NOTAREAL GAME STUDIO GAME", "BUILT WITH THE", "NOTAREAL GAME STUDIO DEV KIT", "ENGINE: MAKER2D", "", "SPIN, LOOP AND BUILD", "YOUR OWN COURSES", "", "HERO ART CAN BE REPLACED", "WITH YOUR OWN IN THE KIT", "", "MAKE YOUR OWN GAME", "GITHUB.COM/NOTAREALGAMESTUDIO", 0 };
static void draw_cred_top(void) { draw_scene_top(14); int y = 110; rect(0, 104, 256, 56, 0x8000); for (int i = 0; CREDITS[i]; i++) { if (y + i * 0 > 0) {} } int base = 190 - (gfrm / 2) % 260; for (int i = 0; CREDITS[i]; i++) { int yy = base + i * 12; if (yy > 106 && yy < 150) textc(128, yy, CREDITS[i], i == 0 ? C_GOLD : C_WHITE); } (void)y; }
static void draw_cred_bottom(void) { bot_bg(); textc(128, 70, "THANKS FOR PLAYING", C_WHITE); btn(78, 130, 100, 28, "BACK", C_BTN); }
// ---- play wrapper (bottom screen panel + stop)
static void draw_play_bottom(void)
{
    char b[40];
    if (play_paused)
    {
        bot_bg(); set_pal(ptheme, 1);
        ctext(128, 16, "PAUSED", C_GOLD);
        textc(128, 34, play_ctx == C_TEST ? "TEST PLAY" : play_ctx == C_CAMP ? CW.name : play_ctx == C_CHAL ? CW.name : S[sel].used ? S[sel].name : "PLAYING", C_ACC);
        btn(40, 62, 176, 34, "RESUME", pause_sel == 0 ? CRGB(5, 14, 7) : CRGB(5, 5, 11));
        btn(40, 104, 176, 34, "RETURN TO MENU", pause_sel == 1 ? CRGB(8, 12, 22) : CRGB(5, 5, 11));
        textc(128, 154, "UP/DOWN + A OR TAP", C_GREY);
        textc(128, 168, "START: RESUME   SELECT: STOP", C_GREY);
        return;
    }
    bot_bg(); set_pal(ptheme, 1); textc(128, 8, play_ctx == C_TEST ? "TEST PLAY" : play_ctx == C_CAMP ? CW.name : play_ctx == C_CHAL ? CW.name : "PLAYING", C_ACC);
    sprintf(b, "%s %05d SCORE x%d", hname[phero], P.score, score_mult()); textc(128, 22, b, C_WHITE);
    if (phero == 1) textc(128, 33, P.spark ? "R: SPARK - ALL ENEMIES ON SCREEN, ONCE" : "SPARK USED", P.spark ? C_GOLD : C_GREY);
    else if (P.pw == 3) textc(128, 33, P.glide ? "GLIDING - LET GO OF A TO DROP" : "HOLD A: GLIDE   DOWN: DIVE", P.glide ? C_GOLD : C_WHITE);
    panel(4, 38, 248, 46, CRGB(2, 2, 7));
    for (int x = 0; x < 240; x++) { int c = x * plen / 240; for (int r = 0; r < LH; r++) { int t = pt[r][c]; if (t) px(8 + x, 42 + r * 3, t == T_GOAL ? C_WHITE : (solid_t(t) || t == T_SLOPER || t == T_SLOPEL) ? cur_pal[t == T_GROUND ? 3 : 10] : t == T_LOOP ? C_ACC : C_GOLD); } }
    rect(8 + ((P.b.x >> FXS) * 240 / (plen * 16)) - 1, 40, 3, 42, C_RED);
    frame(8 + camx * 240 / (plen * 16), 40, 256 * 240 / (plen * 16), 42, C_ACC);
    if (play_ctx == C_CAMP)   // the medal row: medal one is the clear, medal two hides its condition until medal one is earned
    {
        int mb = medal_bits(camp_sel);
        panel(4, 86, 248, 28, CRGB(3, 3, 9));
        text(10, 90, "MEDAL 1", C_WHITE); rect(70, 91, 6, 6, (mb & 1) ? C_GOLD : CRGB(6, 6, 10));
        text(82, 90, "MEDAL 2", C_WHITE); rect(142, 91, 6, 6, (mb & 2) ? C_GOLD : CRGB(6, 6, 10));
        if (mb & 1) { if (coin_total > 0) sprintf(b, "%d/%d", P.coins, coin_total); else strcpy(b, p_hits ? "LOST" : "KEPT"); text(154, 90, b, (coin_total > 0 ? P.coins >= coin_total : p_hits == 0) ? C_GRN : C_WHITE); }
        else text(154, 90, "HIDDEN", C_GREY);
        if (coin_total > 0) { sprintf(b, "%d COINS FOR THE HIDDEN MEDAL", coin_total); textc(128, 100, b, C_GREY); }
        else textc(128, 100, "NO HITS FOR THE HIDDEN MEDAL", C_GREY);
    }
    btn(20, 120, 100, 28, "PAUSE", CRGB(5, 9, 14));
    btn(136, 120, 100, 28, "STOP", CRGB(10, 3, 3));
}
static void play_end(int cleared)
{
    music_apply();
    if (play_ctx == C_TEST) { mode = M_EDIT; edit_ver++; if (cleared) { W.cleared = 1; say_e("CLEARED! SAVE TO KEEP", 150); } mus_off(); return; }
    if (play_ctx == C_SLOT) { if (cleared) { S[sel].cleared = 1; save_all(); } mode = M_SLOTS; mus_set(6); return; }
    if (play_ctx == C_CAMP)
    {
        if (cleared)
        {
            int sec = tcount / 60;
            // medal one for the clear, medal two for the hidden condition: every coin, or no hits when the course has none.
            // The byte keeps bit0 = cleared, bit1 = medal one, bit2 = medal two, and an earned medal two is never lost.
            int hidden = (coin_total > 0) ? (P.coins >= coin_total) : (p_hits == 0);
            X.ccleared[camp_sel] = (u8)(1 | 2 | (hidden ? 4 : 0) | (X.ccleared[camp_sel] & 4));
            if (!X.cbest[camp_sel] || sec < X.cbest[camp_sel]) X.cbest[camp_sel] = (u16)sec;
            save_all(); if (camp_sel < NCAMP - 1) camp_sel++;
        }
        mode = M_CAMP; mus_set(6); return;
    }
    if (cleared) { X.ch_clears++; ch_this_clears++; ch_level++; if (ch_this_clears > X.ch_best) X.ch_best = (u16)ch_this_clears; save_all(); ch_next_level(); } else { ch_over = 1; mode = M_CHAL; mus_set(6); save_all(); }
}
static void play_update(int steps)
{
    if (play_paused)
    {
        if (kd_ & (KEY_UP | KEY_DOWN)) { pause_sel ^= 1; ui_tap(); }
        if (kd_ & KEY_B) pause_sel = 0;
        int go = -1;
        if (kd_ & KEY_A) go = pause_sel;
        if (pdown) { if (hit(40, 62, 176, 34, tx_, ty_)) go = 0; else if (hit(40, 104, 176, 34, tx_, ty_)) go = 1; }
        if (go == 0 || (kd_ & (KEY_START | KEY_SELECT))) { play_paused = 0; pause_sel = 0; ui_tap(); return; }
        if (go == 1)
        {
            play_paused = 0; pause_sel = 0;
            play_end(0);
            mode = M_MENU; ch_over = 0;
            music_apply();
            ui_tap();
        }
        return;
    }
    if ((kd_ & KEY_SELECT) || (pdown && hit(136, 120, 100, 28, tx_, ty_))) { play_end(0); if (play_ctx == C_CHAL) { ch_over = 0; } return; }
    if (intro_t > 0) { if ((kd_ & (KEY_A | KEY_B | KEY_START)) || pdown) intro_t = 0; else intro_t--; if (intro_t > 0) return; }
    if ((kd_ & KEY_START) || (pdown && hit(20, 120, 100, 28, tx_, ty_))) { play_paused = 1; pause_sel = 0; ui_tap(); return; }
    for (int i = 0; i < steps && mode == M_PLAY && !play_clear; i++) { world_update(kh_, i == 0 ? kd_ : 0); tcount++; logic_step(i == 0 ? kd_ : 0); }
    music_level_apply(p_music);
    if (mus_on) mus_set(bosses > 0 && boss_total > 0 && P.b.x > 0 ? (abs(((en[0].b.x >> FXS)) - (P.b.x >> FXS)) < 400 ? 7 : ptheme) : ptheme); else if (mus_song != -1) mus_off();
    if (play_ctx == C_CHAL && deaths != ch_last_deaths) { ch_lives -= deaths - ch_last_deaths; ch_last_deaths = deaths; if (ch_lives <= 0) { ch_lives = 0; ch_over = 1; play_end(0); mode = M_CHAL; ch_over = 1; return; } }
    if (play_clear) play_end(1);
}

int main(int argc, char **argv)
{
    int last_vbl = 0;
    defaultExceptionHandler(); powerOn(POWER_ALL_2D); lcdMainOnTop();
    videoSetMode(MODE_5_2D); videoSetModeSub(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG_0x06000000); vramSetBankB(VRAM_B_MAIN_BG_0x06020000); vramSetBankC(VRAM_C_SUB_BG);
    int b1 = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0), b2 = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); topv = bgGetGfxPtr(b1); botv = bgGetGfxPtr(b2); tbuf[0] = topv; tbuf[1] = (u16 *)0x06020000; irqSet(IRQ_VBLANK, vbl_isr); irqEnable(IRQ_VBLANK);
    for (int i = 0; i < 60; i++) { swiWaitForVBlank(); snd_input(); } snd_master(110);
    save_path(argc, argv); saveok = savepath[0] && fatInitDefault(); load_mkhr(); load_logic(); load_all(); load_levels();
    mode = M_TITLE; new_level(&W, 0); mus_on = music_on; mus_set(6);
#ifdef MK_START
    {   // test hooks for the harness: -DMK_START=2 lessons, 3 campaign, 4 editor, 5 course code, 6 play a campaign level
        if (MK_START == 2) mode = M_LESSON;
        else if (MK_START == 3) mode = M_CAMP;
        else if (MK_START == 4) { mode = M_EDIT; ed_tab = 4; ed_idx = 0; edit_ver++; ed_sy = LH * 12 - VH; clamp_scroll();
            for (int c = 0; c < 120; c++) W.t[LH - 1][c] = T_GROUND; W.t[LH - 2][2] = T_START; W.t[LH - 2][60] = T_GOAL; W.t[LH - 2][20] = T_COIN; }
        else if (MK_START == 7) { mode = M_LESSON; lesson_open = 1; lesson_sel = 0; }
        else if (MK_START == 5 || MK_START == 8 || MK_START == 9)
        {
            sel = 0; S[0].used = 1; memcpy(S[0].name, "MY LEVEL", 8); S[0].len = 120; S[0].theme = 2;
            for (int c = 0; c < 90; c++) S[0].t[LH - 1][c] = T_GROUND; S[0].t[LH - 2][2] = T_START; S[0].t[LH - 2][70] = T_GOAL; S[0].t[LH - 2][20] = T_COIN; S[0].o[LH - 3][40] = 1;
            if (MK_START == 8) mode = M_SLOTS;
            else { code_buf[0] = 0; int before = code_make(); if (MK_START == 5) mode = M_CODE;
                else { char a[240]; strncpy(a, code_buf, sizeof a - 1); a[sizeof a - 1] = 0;
                    int ok = code_take() && S[0].t[LH - 1][89] == T_GROUND && S[0].t[LH - 2][70] == T_GOAL && S[0].t[LH - 2][2] == T_START && S[0].o[LH - 3][40] == 1 && !memcmp(S[0].name, "MY LEVEL", 9) && S[0].theme == 2;
                    int again = code_make(); ok = ok && again == before && !strcmp(a, code_buf);
                    strcpy(emsg, ok ? "ROUND TRIP OK" : "ROUND TRIP BAD"); emsg_t = 600; mode = M_CODE; } }
        }
        else if (MK_START == 5) { mode = M_CODE; code_buf[0] = 0; }
        else if (MK_START == 6) { camp_level(&CW, 0); memset(&PSUB, 0, sizeof PSUB); begin_play(&CW, C_CAMP, -1); }
    }
#endif
#ifdef SWITCH_TEST
    {   // test build: a short course that shows the ON/OFF switch and both block types (switch above the start)
        new_level(&W, TH_MEADOW); W.len = 40;
        W.t[9][3] = T_START; W.t[8][3] = T_SWITCH;
        for (int r = 7; r <= 9; r++) { W.t[r][10] = T_BLOCK_ON; W.t[r][14] = T_BLOCK_OFF; W.t[r][35] = T_GOAL; }
        begin_play(&W, C_TEST, -1);
    }
#endif
#ifdef MK_FEATURE_TEST
#ifndef MK_TEST_WIN
#define MK_TEST_WIN 8
#endif
#ifndef MK_TEST_MUSIC
#define MK_TEST_MUSIC 3
#endif
    {   // test build: a short course with two coins, two shields, a walker, a goal, per-level music and a chosen win rule
        new_level(&W, TH_MEADOW); W.len = 90; W.win = MK_TEST_WIN; W.pad = MK_TEST_MUSIC;
        for (int r = 7; r <= 9; r++) W.t[r][80] = T_GOAL;
        W.t[9][8] = T_COIN; W.t[9][12] = T_COIN; W.t[9][18] = T_SHIELD; W.t[9][40] = T_SHIELD; W.o[9][26] = O_WALK;
        begin_play(&W, C_TEST, -1);
    }
#endif
    for (;;)
    {
        cpuStartTiming(3); touchPosition t; int was = pheld; snd_input(); scanKeys();
        /* The ARM9 key word reports X, Y and TOUCH as held on every frame (measured 0x5C00 with no key down),
         * so the pen bit was always true: the tap detector saw one endless press and answered the first tap only.
         * The ten plain buttons come from libnds; X, Y and the pen come from the ARM7 word, as ICW does. */
        { u16 xy = snd_keys & (KEY_X | KEY_Y); static u16 xy_prev;
          kh_ = (keysHeld() & 0x03FFu) | xy; kd_ = (keysDown() & 0x03FFu) | (xy & ~xy_prev); xy_prev = xy; }
        int pen = (snd_keys & KEY_TOUCH) != 0;
        touchRead(&t);
        if (pen && (snd_touch.px || snd_touch.py)) t = snd_touch;   // the ARM7 owns the touch panel: use the pen position it reads
        gfrm++;
        // the first touch sample can still be the previous touch's position: a press counts once two samples agree, on the 3rd sample of a moving
        // stylus (a drag), or at release with the last sample
        { static int raw_was, pend, sx, sy; int raw = pen; pdown = prel = 0;
          if (raw) { if (!raw_was) { pend = 1; sx = t.px; sy = t.py; } else if (pend) { if ((abs(t.px - sx) <= 6 && abs(t.py - sy) <= 6) || ++pend >= 3) { pend = 0; pdown = 1; } sx = t.px; sy = t.py; } }
          if (!raw && raw_was) { if (pend) { pend = 0; pdown = 1; lastx = sx; lasty = sy; } prel = 1; }
          pheld = raw && !pend; raw_was = raw; (void)was; }
        if (pheld) { tx_ = t.px; ty_ = t.py; lastx = tx_; lasty = ty_; } else if (!prel && !pdown) { tx_ = -50; ty_ = -50; } else { tx_ = lastx; ty_ = lasty; }
        for (int c = 8; c < 16; c++) if (kill_at[c] && gfrm >= kill_at[c]) { snd_stop(c); kill_at[c] = 0; }
        jingle_tick(); fx_tick(); mus_tick(); if (ban_t > 0) ban_t--;
        int vsteps = vbl_count - last_vbl; last_vbl = vbl_count; if (vsteps < 1) vsteps = 1; if (vsteps > 3) vsteps = 3;
        int drawt = 0, drawb = 0, any = pheld || prel || kh_ || kd_;
        static int lastmode = -1, lastver = -1; int fresh = mode != lastmode; lastmode = mode;
        switch (mode)
        {
        case M_TITLE: if (pdown || (kd_ & (KEY_A | KEY_START))) { mode = M_MENU; break; } if (fresh || (gfrm & 1) == 0) { draw_scene_top(14); drawt = 1; } if (fresh || (gfrm & 7) == 0) { draw_title_bottom(); drawb = 1; } break;
        case M_MENU: menu_update(); if (mode == M_MENU) { if ((gfrm & 1) == 0 || fresh) { draw_scene_top(14); drawt = 1; } if (fresh || any || (gfrm & 15) == 0) { draw_menu_bottom(); drawb = 1; } } break;
        case M_SLOTS: slots_update(); if (mode == M_SLOTS) { if ((gfrm & 1) == 0 || fresh) { draw_scene_top(14); drawt = 1; } if (fresh || any || emsg_t > 0 || confirm_t > 0) { draw_slots(); drawb = 1; } } break;
        case M_CAMP: camp_update(); if (mode == M_CAMP) { if ((gfrm & 1) == 0 || fresh) { draw_scene_top(14); drawt = 1; } if (fresh || any) { draw_camp(); drawb = 1; } } break;
        case M_CHAL: chal_update(); if (mode == M_CHAL) { if ((gfrm & 1) == 0 || fresh) { draw_scene_top(14); drawt = 1; } if (fresh || any) { draw_chal(); drawb = 1; } } break;
        case M_LESSON: lesson_update(); if (mode == M_LESSON) { if (fresh || any || (gfrm & 15) == 0) { draw_lesson(); drawb = 1; } if (fresh || (gfrm & 7) == 0) { draw_scene_top(14); drawt = 1; } } break;
        case M_CODE: code_update(); if (mode == M_CODE) { if (fresh || any || emsg_t > 0) { draw_code(); drawb = 1; } if (fresh || (gfrm & 7) == 0) { draw_scene_top(14); drawt = 1; } } break;
        case M_CRED: if (pdown && hit(78, 130, 100, 28, tx_, ty_)) mode = M_MENU; if (kd_ & KEY_B) mode = M_MENU; if (mode == M_CRED) { if ((gfrm & 1) == 0 || fresh) { draw_cred_top(); drawt = 1; } if (fresh) { draw_cred_bottom(); drawb = 1; } } break;
        case M_EDIT: edit_update();         if (pdown) { flash_x = tx_; flash_y = ty_; flash_t = 5; } else if (flash_t > 0) flash_t--;
        if (mode == M_EDIT) {
                if (fresh || edit_ver != ed_ver_seen || ban_t > 0 || (gfrm & 7) == 0) { draw_edit_top(); drawt = 1; ed_ver_seen = edit_ver; }
                if (fresh || any || emsg_t > 0 || edit_ver != lastver || (gfrm & 7) == 0 || ed_vx || ed_vy) { draw_edit_bottom(); drawb = 1; lastver = edit_ver; } } break;
        case M_SET: settings_update(); if (mode == M_SET) { if (fresh || any || emsg_t > 0) { draw_settings(); drawb = 1; } if (fresh || edit_ver != ed_ver_seen) { draw_edit_top(); drawt = 1; ed_ver_seen = edit_ver; } } break;
        case M_KEYB: keyb_update(); if (mode == M_KEYB) { if (fresh || any || (gfrm & 15) == 0) { draw_keyb(); drawb = 1; } } break;
        case M_PLAY: { int t0_ = cpuGetTiming(); play_update(vsteps); (void)t0_; if (mode == M_PLAY) { draw_play_top(); drawt = 1; if (fresh || pdown || prel || (gfrm % 12) == 0) { draw_play_bottom(); drawb = 1; } } } break;
        }
        if (dbg_unlock_all) { for (int k = 0; k < NCAMP; k++) X.ccleared[k] = 1; dbg_unlock_all = 0; }   /* test hook: the bot opens every campaign level */
        dbg_len = CW.len; dbg_mode = mode; dbg_px = P.b.x >> FXS; dbg_py = P.b.y >> FXS; dbg_coins = P.coins; dbg_pw = P.pw; dbg_slots = nused(); dbg_unlocked = unlocked; dbg_win = P.win; dbg_bosses = bosses; dbg_dead = P.dead; dbg_item = ed_idx; dbg_cleared = (mode == M_EDIT) ? W.cleared : S[sel].cleared; dbg_nlev = sel; dbg_star = P.star; dbg_gfrm = gfrm;
        dbg_song = mus_song; dbg_mnote_v = dbg_mnote; dbg_keys = P.keys; dbg_onlift = P.onlift; dbg_roll = P.roll; dbg_loop = P.inloop; dbg_tube = P.intube;
        dbg_score = P.score; dbg_shield = P.shield; dbg_drop = P.drop; dbg_combo = P.combo; dbg_bmusic = p_music; dbg_cond = pcond;
        dbg_etool = ed_tool; dbg_fx = fx_trig; dbg_fxid = (fx_lc >= 0 && fx_lr >= 0 && fx_lc < LW && fx_lr < LH) ? po[fx_lr][fx_lc] : 0; dbg_boxes = bx_sel ? (bx_c0 | (bx_r0 << 8) | (bx_c1 << 16) | (bx_r1 << 24)) : 0; dbg_reset = reset_confirm;
        dbg_btype = -1; dbg_bx = dbg_by = -1; dbg_thrown = 0; for (int bi = 0; bi < MAXE; bi++) if (en[bi].type >= E_BHOP && dbg_btype < 0) { dbg_btype = en[bi].type; dbg_bx = (en[bi].b.x >> FXS) + 13; dbg_by = en[bi].b.y >> FXS; }
        for (int bi = 0; bi < MAXE; bi++) if (en[bi].type && (en[bi].sub & 2)) { dbg_thrown = 1; break; } dbg_vx = P.b.vx; dbg_vy = P.b.vy; dbg_ground = P.ground; dbg_ctx = play_ctx; dbg_lives = ch_lives; dbg_camx = camx; dbg_tab = ed_tab; dbg_zoom = ed_zoom; dbg_sx = ed_sx; dbg_undo = u_n; dbg_theme = W.theme;
        dbg_t_all = cpuGetTiming(); if (mode == M_PLAY && dbg_t_all > dbg_t_max) dbg_t_max = dbg_t_all;
        swiWaitForVBlank(); if (drawt) { REG_BG3CNT = (REG_BG3CNT & ~(0x1F << 8)) | ((tback ? 8 : 0) << 8); tback ^= 1; } if (drawb) { DC_FlushRange(botb, sizeof botb); dmaCopy(botb, botv, sizeof botb); }
    }
}
