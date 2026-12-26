/* CONVENIENCE STORE DS - Nintendo DS platform layer (BlocksDS + kit ARM7 mailbox).
 * Top screen (256x192, mode 5 bitmap): the CS64 software-rendered town, interiors, HUD, title, endings and the Holo Hits arcade.
 * Bottom screen (256x192): big map, clock / cash / health / objective, and touch buttons mapped onto the game keys.
 * Sound: the kit polled mailbox drives the 5 N64 songs through the DS PSG (music_ds.h) and small PSG blips (h_blip).
 * Save: cartridge EEPROM/FLASH first (same probe as ICW), SD file fallback (lazy), RAM mirror as last resort.
 * Boot: the shared NOTAREAL GAME STUDIO mark shows for about one second (A, START or touch skips it) before the title. */
#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <nds/card.h>
#include <nds/arm9/dldi.h>

#include "font_bin.h"
#include "../snd.c"
#include "store.c"
#include "music_ds.h"
#include "arcade_ds.h"
#include "studio_logop_bin.h"

/* ---- display ---- */
static volatile int vbl_count;
static void vbl_isr(void) { vbl_count++; }
static u16 top_frame[256 * 192] __attribute__((aligned(8)));
static u16 bot_frame[256 * 192] __attribute__((aligned(8)));
static u16 *top_vram, *bot_vram;
static int last_step_vbl, last_audio_vbl, rendered_frames, last_keys_dbg, touch_dbg;
static int blip_until[16];

/* ---- debug values for the headless DeSmuME probe (read with nm + a RAM dump) ---- */
__attribute__((used)) volatile int dbg_mode, dbg_x, dbg_z, dbg_room, dbg_beat, dbg_cash, dbg_day, dbg_min, dbg_health, dbg_wanted;
__attribute__((used)) volatile int dbg_incar, dbg_dialog, dbg_script, dbg_pause, dbg_card, dbg_cardn, dbg_end, dbg_flend, dbg_arcade, dbg_arcsel;
__attribute__((used)) volatile int dbg_psel, dbg_pmsg;
__attribute__((used)) volatile int dbg_frames, dbg_vbl, dbg_keys, dbg_touch, dbg_song, dbg_mnotes, dbg_save, dbg_svram, dbg_mh, dbg_arcscore;
__attribute__((used)) volatile int dbg_hi0, dbg_hi1, dbg_hi2, dbg_px, dbg_py, dbg_ix, dbg_iz, dbg_nearcar, dbg_near_door, dbg_roomdoor;
/* frame profiler (timer 0, 64x prescaler: 8756 ticks = 1 DS vblank at 59.8 Hz) */
__attribute__((used)) volatile unsigned dbg_pt_upd, dbg_pt_ren, dbg_pt_pres, dbg_pt_gr, dbg_pt_pr, dbg_pt_bl, dbg_pt_ac;
__attribute__((used)) volatile unsigned dbg_pt_mus, dbg_pt_dlg, dbg_pt_out, dbg_pt_wld, dbg_pt_sto, dbg_pt_ped, dbg_pt_car, dbg_pt_hfr, dbg_pt_pnl, dbg_pt_rd, dbg_pt_cp;

/* ---- sound: 60 Hz music/blip tick, blips on PSG 12-13 (music owns 8-11 and noise 14) ---- */
static void blip_tick(void)
{
    for (int c = 12; c < 14; c++) if (blip_until[c] && vbl_count >= blip_until[c]) { snd_stop(c); blip_until[c] = 0; }
}
static void panel_draw(void);
static unsigned panel_hash(void);
#ifdef STORE_DS_GL
static u16 panel_base[256 * 192] __attribute__((aligned(8)));
static unsigned panel_last_h;
#endif
pix_t *h_frame(void)
{

    int d = vbl_count - last_audio_vbl; last_audio_vbl = vbl_count; if (d < 1) d = 1; if (d > 8) d = 8;
#ifdef STORE_DS_GL
    unsigned hf0 = G_TNOW();
#endif
    mus_tick(d); blip_tick();
#ifdef STORE_DS_GL
    dbg_pt_mus = (unsigned short)(G_TNOW() - hf0); hf0 = G_TNOW();
#endif
#ifdef STORE_DS_GL
    /* DS hardware-3D build: the top screen is the 3D layer; fb is the lower-screen bitmap. Draw the touch panel
     * first here, then render()/ds_hook() put the game overlays (dialog, title, pause, arcade) on top of it. */
    fb = bot_frame;
    if (!arc_state)
    {   /* redraw the touch panel + map only when its content changes; otherwise copy the cached panel so overlays
         * (dialog, title, pause, messages) draw on top of it without the cost of repainting every frame */
        unsigned h = panel_hash();
#ifdef STORE_DS_GL
        unsigned hf1 = G_TNOW();
#endif
        if (panel_last_h != h) { panel_draw(); panel_last_h = h; dbg_pt_pnl = (unsigned short)(G_TNOW() - hf1); hf1 = G_TNOW(); dmaCopy(bot_frame, panel_base, sizeof bot_frame); dbg_pt_rd = (unsigned short)(G_TNOW() - hf1); }
        else { dmaCopy(panel_base, bot_frame, sizeof bot_frame); dbg_pt_rd = (unsigned short)(G_TNOW() - hf1); dbg_pt_pnl = 0; }
        dbg_pt_cp = (unsigned short)(G_TNOW() - hf1);
    }
    else panel_last_h = 0;
    dbg_pt_hfr = (unsigned short)(G_TNOW() - hf0);
#else
    fb = top_frame;
#endif
    return fb;
}
int h_steps(void)
{
    int d = vbl_count - last_step_vbl; last_step_vbl = vbl_count; if (d < 1) d = 1;
#ifdef STORE_DS_GL
    if (d > 2) d = 2;   /* hardware-3D build: at most 2 logic steps per rendered frame */
#else
    if (d > 4) d = 4;
#endif
    return d;
}
void h_stick(int *sx, int *sy) { *sx = 0; *sy = 0; }
void h_blip(int hz, int ch)
{
    int c = 12 + (ch ? 1 : 0); if (hz < 40) hz = 40; if (hz > 4000) hz = 4000;
    snd_psg_ch(c, 2, hz, 60, 64); blip_until[c] = vbl_count + 7;
}
void h_mus_song(int id) { mus_set(id); }
void h_start(void) { }

/* ---- save: cartridge backup chip first, then an SD file, then a RAM mirror ---- */
#define SV_MAGIC 0x53445343u      /* "CSDS" */
#define SV_DATA  64
#define SV_BLOCK 256
typedef struct { u32 magic, len, crc; u8 data[SV_DATA]; } DsSv;
static u8 sv_ram[SV_DATA]; static int sv_ram_len, sv_ram_valid, sv_writes, sv_reads, sv_last_media;
static int sv_chip = -2, sv_fat_state;
static u32 sv_crc(const u8 *p, u32 n) { u32 h = 2166136261u; for (u32 i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }
static int sv_unit(int t) { return t == 2 ? 128 : t == 3 ? 256 : 8; }
static u32 sv_addr(int t) { return t == 1 ? 0u : 1024u; }
static int sv_probe(int t)
{
    static const u8 pat[8] = { 'C', 'S', 'D', 'S', 0xA5, 0x5A, 0x11, 0x22 };
    u8 w[256], back[256]; u32 unit = (u32)sv_unit(t), at = (t == 1 ? 512u : (t == 3 ? 262144u : 8192u)) - unit;
    memset(w, 0, sizeof w); memcpy(w, pat, 8); memset(back, 0, sizeof back);
    cardWriteEeprom(at, w, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(at, back, unit, t);
    return memcmp(back, pat, 8) ? 0 : t;
}
static int sv_type(void)
{
    if (sv_chip > 0) return sv_chip;
    if (sv_chip == -2) { int t = cardEepromGetType(); if (t >= 1 && t <= 3) { sv_chip = t; return sv_chip; } }
    static int probing;
    if (!probing) { probing = 1; int t = sv_probe(2); if (!t) t = sv_probe(1); probing = 0; if (t > 0) sv_chip = t; }
    return sv_chip > 0 ? sv_chip : -1;
}
static int sv_chip_read(int t, u8 *out, int len)
{
    int unit = sv_unit(t); if (len % unit) return 0;
    for (int a = 0; a < len; a += unit) cardReadEeprom(sv_addr(t) + (u32)a, out + a, (u32)unit, t);
    return 1;
}
static int sv_chip_write(int t, const u8 *in, int len)
{
    int unit = sv_unit(t); if (len % unit) return 0;
    if (t == 3) { cardEepromSectorErase(0); swiWaitForVBlank(); }
    u8 tmp[SV_BLOCK], back[SV_BLOCK]; memset(tmp, 0, sizeof tmp); memcpy(tmp, in, (size_t)len);
    for (int a = 0; a < len; a += unit) cardWriteEeprom(sv_addr(t) + (u32)a, tmp + a, (u32)unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(back, 0, sizeof back);
    for (int a = 0; a < len; a += unit) cardReadEeprom(sv_addr(t) + (u32)a, back + a, (u32)unit, t);
    return memcmp(back, tmp, (size_t)len) ? 0 : 1;
}
static int fat_ok(void)
{
    if (!sv_fat_state) { dldiSetMode(DLDI_MODE_ARM9); sv_fat_state = fatInitDefault() ? 1 : -1; }   /* lazy: never at boot */
    return sv_fat_state > 0;
}
static int sv_pack(const void *buf, int n, u8 *blk)
{
    if (n < 0) n = 0; if (n > SV_DATA) n = SV_DATA;
    DsSv r; memset(&r, 0, sizeof r); r.magic = SV_MAGIC; r.len = (u32)n; memcpy(r.data, buf, (size_t)n); r.crc = sv_crc(r.data, (u32)n);
    memset(blk, 0, SV_BLOCK); memcpy(blk, &r, sizeof r);
    return 1;
}
static int sv_check(const u8 *blk, void *buf, int n)
{
    DsSv r; memcpy(&r, blk, sizeof r);
    if (r.magic != SV_MAGIC || r.len > SV_DATA || (int)r.len != n) return 0;
    if (r.crc != sv_crc(r.data, r.len)) return 0;
    memcpy(buf, r.data, (size_t)n); return 1;
}
void h_save_write(const void *b, int n)
{
    u8 blk[SV_BLOCK]; sv_pack(b, n, blk); sv_writes++; sv_last_media = 0;
    if (n >= 0 && n <= SV_DATA) { memcpy(sv_ram, b, (size_t)n); sv_ram_len = n; sv_ram_valid = 1; }
    int t = sv_type(); if (t > 0) { if (sv_chip_write(t, blk, SV_BLOCK)) { sv_last_media = 1; return; } }
    if (fat_ok()) { FILE *f = fopen("/convenience_store_ds.sav", "wb"); if (f) { fwrite(blk, 1, 12 + SV_DATA, f); fclose(f); sv_last_media = 2; } }
}
int h_save_media(void) { return sv_last_media; }
int h_save_read(void *b, int n)
{
    u8 blk[SV_BLOCK];
    int t = sv_type();
    if (t > 0 && sv_chip_read(t, blk, SV_BLOCK) && sv_check(blk, b, n)) { sv_reads++; return 1; }
    if (fat_ok()) { FILE *f = fopen("/convenience_store_ds.sav", "rb"); if (f) { size_t got = fread(blk, 1, 12 + SV_DATA, f); fclose(f); if (got >= 12 && sv_check(blk, b, n)) { sv_reads++; return 1; } } }
    if (sv_ram_valid && sv_ram_len == n) { memcpy(b, sv_ram, (size_t)n); sv_reads++; return 1; }
    return 0;
}

/* ---- input: buttons + touch buttons on the lower screen ---- */
static int tbtn(int x, int y, int w, int h) { int px = snd_touch.px, py = snd_touch.py; return px >= x && px < x + w && py >= y && py < y + h; }
/* touch button geometry (bottom screen): used by both the key scan and the panel drawing */
#define TL_X 108
#define TR_X 150
#define TS_X 192
#define TROW_Y 80
#define TROW_H 24
#define TD_X 108
#define TD_Y 110
#define TD_B 22
#define TA_X 182
#define TA_Y 110
#define TB_W 34
#define TB_H 32
unsigned h_keys(void)
{
    snd_input(); scanKeys();
    /* Only the 10 face/shoulder buttons come from keysHeld(); its X/Y/touch bits are not reliable under
       emulators (phantom held bits), so X, Y and the pen come from the ARM7 mailbox (snd_keys). */
    u16 k = (keysHeld() & 0x03FFu) | snd_keys;
    unsigned kf = 0;
    if (k & KEY_UP) kf |= K_UP; if (k & KEY_DOWN) kf |= K_DOWN; if (k & KEY_LEFT) kf |= K_LEFT; if (k & KEY_RIGHT) kf |= K_RIGHT;
    if (k & KEY_A) kf |= K_KICK; if (k & KEY_B) kf |= K_RELOAD; if (k & KEY_X) kf |= K_USE; if (k & KEY_Y) kf |= K_FIRE;
    if (k & KEY_L) kf |= K_ABIL; if (k & KEY_R) kf |= K_GREN; if (k & KEY_START) kf |= K_START;
    touch_dbg = 0;
    if (k & KEY_TOUCH)
    {   touch_dbg = 1;
        if (gs_state == GS_TITLE)
        {   if (tbtn(218, 110, 34, 32)) kf |= K_RELOAD;                 /* B: NEW GAME */
            else if (tbtn(40, 110, 176, 50)) kf |= K_START;           /* big TAP TO START / CONTINUE */
        }
        else if (gs_state == GS_CARD || gs_state == GS_END) kf |= K_KICK;
        else if (pause_t)
        {   for (int i = 0; i < PAUSE_N; i++) if (tbtn(PM_X, PM_Y + i * PM_STEP, PM_W, PM_H)) pause_tap = i;   /* tap a pause menu row: pick and confirm it */
        }
        else if (arc_state == 0 || arc_state >= 1)
        {   if (tbtn(TL_X, TROW_Y, 38, TROW_H)) kf |= K_ABIL;
            if (tbtn(TR_X, TROW_Y, 38, TROW_H)) kf |= K_GREN;
            if (tbtn(TS_X, TROW_Y, 44, TROW_H)) kf |= K_START;
            if (tbtn(TD_X + TD_B, TD_Y, TD_B, TD_B)) kf |= K_UP;
            if (tbtn(TD_X, TD_Y + TD_B, TD_B, TD_B)) kf |= K_LEFT;
            if (tbtn(TD_X + 2 * TD_B, TD_Y + TD_B, TD_B, TD_B)) kf |= K_RIGHT;
            if (tbtn(TD_X + TD_B, TD_Y + 2 * TD_B, TD_B, TD_B)) kf |= K_DOWN;
            if (tbtn(TA_X, TA_Y, TB_W, TB_H)) kf |= K_KICK;
            if (tbtn(TA_X + TB_W + 2, TA_Y, TB_W, TB_H)) kf |= K_RELOAD;
            if (tbtn(TA_X, TA_Y + TB_H + 2, TB_W, TB_H)) kf |= K_USE;
            if (tbtn(TA_X + TB_W + 2, TA_Y + TB_H + 2, TB_W, TB_H)) kf |= K_FIRE;
        }
    }
    last_keys_dbg = (int)kf;
    return kf;
}

/* ---- DS hook called from store_run(): Holo Hits arcade cabinets take over the frame while open ---- */
int ds_hook(unsigned kd, unsigned kh, int *steps)
{
    (void)steps;
    if (arc_state) { arcade_step(kd, kh); return 1; }
    if (room == 11 && gs_state == GS_PLAY && !dialog_active() && !sc_cur && !pause_t && (kd & K_RELOAD)) { arcade_open(); return 1; }
    return 0;
}

/* ---- lower screen panel ---- */
static int pwrap(int x, int y, const char *s, int maxc, u16 col, int step, int maxlines)
{
    char line[48]; int n0 = 0;
    while (*s && n0 < maxlines)
    {   int n = (int)strlen(s), cut = n > maxc ? maxc : n;
        if (n > maxc) { while (cut > 0 && s[cut] != ' ') cut--; if (!cut) cut = maxc; }
        memcpy(line, s, cut); line[cut] = 0; txt(x, y, line, col, 1); y += step; s += cut; while (*s == ' ') s++;
        n0++;
    }
    return y;
}
static void panel_btn(int x, int y, int w, int h, int pressed, const char *label, const char *sub, int big)
{
    rect(x, y, w, h, pressed ? RGB15(30, 22, 8) : RGB15(16, 16, 26));
    rect(x + 1, y + 1, w - 2, h - 2, pressed ? RGB15(22, 14, 6) : RGB15(6, 7, 14));
    if (big)
    {   txt(x + 3, y + 2, label, pressed ? RGB15(2, 2, 3) : RGB15(31, 30, 22), 2);
        if (sub && *sub) txt(x + 3, y + h - 11, sub, pressed ? RGB15(2, 2, 3) : RGB15(22, 24, 30), 1);
    }
    else
    {   txt(x + 3, y + 2, label, pressed ? RGB15(2, 2, 3) : RGB15(31, 30, 22), 1);
        if (sub && *sub) txt(x + 2, y + h - 10, sub, pressed ? RGB15(2, 2, 3) : RGB15(22, 24, 30), 1);
    }
}
static void panel_dpad(const char *sub)
{
    int pen = (snd_keys & KEY_TOUCH) != 0;
    panel_btn(TD_X + TD_B, TD_Y, TD_B, TD_B, pen && tbtn(TD_X + TD_B, TD_Y, TD_B, TD_B), "^", "", 0);
    panel_btn(TD_X, TD_Y + TD_B, TD_B, TD_B, pen && tbtn(TD_X, TD_Y + TD_B, TD_B, TD_B), "<", "", 0);
    panel_btn(TD_X + 2 * TD_B, TD_Y + TD_B, TD_B, TD_B, pen && tbtn(TD_X + 2 * TD_B, TD_Y + TD_B, TD_B, TD_B), ">", "", 0);
    panel_btn(TD_X + TD_B, TD_Y + 2 * TD_B, TD_B, TD_B, pen && tbtn(TD_X + TD_B, TD_Y + 2 * TD_B, TD_B, TD_B), "v", "", 0);
    (void)sub;
}
static void panel_left_title(void)
{
#ifdef STORE_DS_GL
    static const char *LN[] = { "DS HARDWARE 3D - LAKEWOOD OPEN WORLD", "13 CHAPTERS - 31 BEATS - 3 ENDS", "D-PAD  WALK / TURN / STEER", "A  TALK/DOOR/GAS  B  HIT/BRAKE", "X  VIEW  Y  HAND  L  RUN  R  CAR", "START  PAUSE - HOLO HITS (B)", "QUICK MART: MH PRODUCE (X)" };
#else
    static const char *LN[] = { "GAME BOY STORY - 64 LOOK", "13 CHAPTERS - 31 BEATS - 3 ENDS", "D-PAD  WALK / TURN / STEER", "A  TALK/DOOR/GAS  B  HIT/BRAKE", "X  VIEW  Y  HAND  L  RUN  R  CAR", "START  PAUSE - HOLO HITS (B)", "QUICK MART: MH PRODUCE (X)" };
#endif
    for (unsigned i = 0; i < sizeof LN / sizeof LN[0]; i++) txt(8, 34 + (int)i * 10, LN[i], i == 0 ? RGB15(31, 28, 10) : i == 1 ? RGB15(26, 26, 30) : RGB15(20, 22, 28), 1);
}
static void panel_title(void)
{
    panel_left_title();
    int pen = (snd_keys & KEY_TOUCH) != 0;
    int tstart = pen && tbtn(40, 110, 176, 50);
    panel_btn(40, 110, 176, 50, tstart, have_save ? "CONTINUE" : "NEW GAME", "TAP HERE OR PRESS START", 1);
    panel_btn(218, 110, 34, 32, pen && tbtn(218, 110, 34, 32), "B", "NEW", 1);
    txt(4, 176, "NOTAREAL GAME STUDIO 2026 - DS", RGB15(16, 16, 22), 1);
}
static void panel_msg(void)
{
    txt(8, 40, gs_state == GS_END ? "THE SHOW NEVER ENDS." : "CHAPTER CARD", RGB15(31, 28, 10), 2);
    txt(8, 70, gs_state == GS_END ? "THANKS FOR PLAYING." : "A OR TAP TO CONTINUE", RGB15(24, 26, 30), 1);
    rect(8, 90, 240, 1, RGB15(30, 24, 8));
    txt(8, 102, "CONVENIENCE STORE DS", RGB15(28, 26, 22), 1);
    txt(8, 114, "GB STORY - 64 LOOK - ARCADE", RGB15(18, 20, 26), 1);
    panel_dpad("");
    panel_btn(TA_X, TA_Y, TB_W, TB_H, 0, "A", "OK", 0);
    panel_btn(TS_X, TROW_Y, 44, TROW_H, 0, "ST", "", 0);
}
static void panel_pause(void)
{
    int pen = (snd_keys & KEY_TOUCH) != 0;
    static const char *NM[PAUSE_N] = { "RESUME", "SAVE GAME", "EXIT TO TITLE" };
    static const char *SB[PAUSE_N] = { "BACK TO PLAY", "KEEP YOUR STATE", "SAVES, THEN TITLE" };
    for (int i = 0; i < PAUSE_N; i++)
    {   int y = PM_Y + i * PM_STEP; int on = pause_sel == i;
        panel_btn(PM_X, y, PM_W, PM_H, on || (pen && tbtn(PM_X, y, PM_W, PM_H)), NM[i], on ? SB[i] : "", 0);
    }
    if (pause_msg_t > 0) txt_c(SW / 2, 158, pause_msg, RGB15(12, 31, 12), 1);
    else txt_c(SW / 2, 158, "D-PAD: PICK   A: OK   START: RESUME", RGB15(22, 24, 30), 1);
    txt_c(SW / 2, 170, "CONVENIENCE STORE DS", RGB15(14, 15, 22), 1);
}
static const char *loc_name(void)
{
    if (room < 0) return "LAKEWOOD, WA";
    if (room < 200) return facade_name[room];
    if (room == R_LOFT) return "RHETT'S LOFT";
    if (room == R_HOTEL) return "HOTEL ROOM";
    if (room == R_SET) return "THE SET";
    return "LAKEWOOD, WA";
}
static void panel_arcade(void)
{
    int pen = (snd_keys & KEY_TOUCH) != 0;
    if (arc_state == 1)
    {   txt(8, 34, "HOLO HITS CABINETS", RGB15(31, 28, 10), 1);
        static const char *NM[4] = { "1 VIPER BROS", "2 PILLMAN", "3 DAYDREAM", "4 BACK" };
        for (int i = 0; i < 4; i++) txt(8, 48 + i * 11, NM[i], i == arc_sel ? RGB15(31, 28, 10) : RGB15(22, 22, 30), 1);
        { char b[24]; strcpy(b, "HI "); itoa_(arc_hi[0], b + 3); strcat(b, "/"); itoa_(arc_hi[1], b + strlen(b)); strcat(b, "/"); itoa_(arc_hi[2], b + strlen(b)); txt(8, 100, b, RGB15(24, 26, 32), 1); }
        txt(8, 112, "A: PLAY", RGB15(20, 22, 28), 1);
        txt(8, 124, "B: BACK", RGB15(20, 22, 28), 1);
        txt(8, 136, "D-PAD: PICK", RGB15(20, 22, 28), 1);
    }
    else
    {   const char *nm = arc_state == 2 ? "VIPER BROS" : arc_state == 3 ? "PILLMAN" : "DAYDREAM";
        txt(8, 34, nm, RGB15(31, 28, 10), 1);
        { char b[32]; int sc = arc_state == 2 ? vb_score : arc_state == 3 ? pm_score : ld_score; int hi = arc_hi[arc_state - 2];
          strcpy(b, "SCORE "); itoa_(sc, b + 6); txt(8, 48, b, RGB15(30, 30, 30), 1); strcpy(b, "HI "); itoa_(hi, b + 3); txt(8, 60, b, RGB15(22, 26, 32), 1); }
        if (arc_state == 2) { txt(8, 74, "D-PAD RUN", RGB15(20, 22, 28), 1); txt(8, 86, "A JUMP", RGB15(20, 22, 28), 1); txt(8, 98, "B TAIL SHOT", RGB15(20, 22, 28), 1); }
        else if (arc_state == 3) { txt(8, 74, "D-PAD MOVE", RGB15(20, 22, 28), 1); txt(8, 86, "EAT DOTS", RGB15(20, 22, 28), 1); }
        else { txt(8, 74, "D-PAD WALK", RGB15(20, 22, 28), 1); txt(8, 86, "A CONFIRM", RGB15(20, 22, 28), 1); }
    }
    panel_dpad("");
    panel_btn(TL_X, TROW_Y, 38, TROW_H, pen && tbtn(TL_X, TROW_Y, 38, TROW_H), "L", "", 0);
    panel_btn(TR_X, TROW_Y, 38, TROW_H, pen && tbtn(TR_X, TROW_Y, 38, TROW_H), "R", "", 0);
    panel_btn(TS_X, TROW_Y, 44, TROW_H, pen && tbtn(TS_X, TROW_Y, 44, TROW_H), "ST", "MENU", 0);
    panel_btn(TA_X, TA_Y, TB_W, TB_H, pen && tbtn(TA_X, TA_Y, TB_W, TB_H), "A", "ACT", 0);
    panel_btn(TA_X + TB_W + 2, TA_Y, TB_W, TB_H, pen && tbtn(TA_X + TB_W + 2, TA_Y, TB_W, TB_H), "B", "SHOT", 0);
    panel_btn(TA_X, TA_Y + TB_H + 2, TB_W, TB_H, pen && tbtn(TA_X, TA_Y + TB_H + 2, TB_W, TB_H), "X", "", 0);
    panel_btn(TA_X + TB_W + 2, TA_Y + TB_H + 2, TB_W, TB_H, pen && tbtn(TA_X + TB_W + 2, TA_Y + TB_H + 2, TB_W, TB_H), "Y", "", 0);
}
static void panel_play(void)
{
    int pen = (snd_keys & KEY_TOUCH) != 0;
    char t[24], b[40];
    clock_str(t); int h = (int)(game_min / 60), m = (int)game_min % 60; (void)h; (void)m;
    txt(4, 30, t, RGB15(31, 31, 31), 1); strcpy(b, "DAY "); itoa_(game_day, b + 4); txt(62, 30, b, RGB15(20, 24, 31), 1);
    txt(4, 41, loc_name(), RGB15(31, 28, 10), 1);
    if (cur_beat < NBEATS && gs_state == GS_PLAY) pwrap(4, 52, BEATS[cur_beat].obj, 15, RGB15(25, 25, 30), 9, 3);
    b[0] = '$'; itoa_(cash, b + 1); txt(132, 30, b, RGB15(8, 31, 8), 1);
    rect(182, 32, 70, 5, RGB15(3, 3, 3)); rect(183, 33, (health < 0 ? 0 : health) * 68 / 100, 3, RGB15(31, 6, 6));
    if (wanted > 0) for (int i = 0; i < 5; i++) rect(132 + i * 12, 42, 10, 8, (float)i < wanted ? (((frames >> 3) & 1) ? RGB15(31, 6, 6) : RGB15(8, 8, 31)) : RGB15(6, 6, 7));
    if (in_car >= 0) { b[0] = 0; itoa_((int)(f_abs(cars[in_car].speed) * 3.6f), b); strcat(b, " KMH"); txt(132, 54, b, RGB15(26, 28, 32), 1); }
    else if (phone_t > 0) { strcpy(b, "PHONE: "); strncat(b, phone_from, 8); b[15] = 0; txt(132, 54, b, RGB15(26, 28, 32), 1); }
    else if (gs_state == GS_PLAY && !dialog_active())
    {   if (room == 11) txt(132, 54, "B: ARCADE", RGB15(31, 28, 10), 1);
        else if (room == 1) txt(132, 54, "X: MH PRODUCE", RGB15(16, 30, 18), 1);
        else if (room < 0 && near_door >= 0) { strcpy(b, "A: "); strncat(b, doors[near_door].name, 14); txt(132, 54, b, RGB15(26, 28, 32), 1); }
        else if (room < 0 && in_car < 0 && near_car >= 0) txt(132, 54, "A/R: CAR", RGB15(26, 28, 32), 1);
    }
    if (pause_t) txt(132, 66, "PAUSED", RGB15(31, 28, 10), 1);
    else if (dialog_active()) txt(132, 66, "A: NEXT", RGB15(26, 28, 32), 1);
    radar_at(4, 78, 96, 32);
    /* touch buttons */
    panel_btn(TL_X, TROW_Y, 38, TROW_H, pen && tbtn(TL_X, TROW_Y, 38, TROW_H), "L", "RUN", 0);
    panel_btn(TR_X, TROW_Y, 38, TROW_H, pen && tbtn(TR_X, TROW_Y, 38, TROW_H), "R", "CAR", 0);
    panel_btn(TS_X, TROW_Y, 44, TROW_H, pen && tbtn(TS_X, TROW_Y, 44, TROW_H), "ST", "PAUSE", 0);
    panel_dpad("");
    panel_btn(TA_X, TA_Y, TB_W, TB_H, pen && tbtn(TA_X, TA_Y, TB_W, TB_H), "A", in_car >= 0 ? "GAS" : "USE", 0);
    panel_btn(TA_X + TB_W + 2, TA_Y, TB_W, TB_H, pen && tbtn(TA_X + TB_W + 2, TA_Y, TB_W, TB_H), "B", in_car >= 0 ? "BRAKE" : "HIT", 0);
    panel_btn(TA_X, TA_Y + TB_H + 2, TB_W, TB_H, pen && tbtn(TA_X, TA_Y + TB_H + 2, TB_W, TB_H), "X", "VIEW", 0);
    panel_btn(TA_X + TB_W + 2, TA_Y + TB_H + 2, TB_W, TB_H, pen && tbtn(TA_X + TB_W + 2, TA_Y + TB_H + 2, TB_W, TB_H), "Y", in_car >= 0 ? "HAND" : "RUN?", 0);
    txt(108, 180, "TOUCH OR BUTTONS", RGB15(14, 15, 22), 1);
}
static void panel_draw(void)
{
    pix_t *save = fb; fb = bot_frame;
    rect(0, 0, SW, SH, RGB15(3, 4, 10));
    rect(0, 0, SW, 26, RGB15(9, 3, 4)); rect(0, 26, SW, 1, RGB15(30, 24, 8));
    txt(4, 5, "CONVENIENCE STORE DS", RGB15(31, 29, 22), 1);
    txt(4, 15, "THE SHOW NEVER ENDS - LAKEWOOD", RGB15(24, 18, 14), 1);
    if (arc_state) panel_arcade();
    else if (gs_state == GS_TITLE) panel_title();
    else if (gs_state == GS_CARD || gs_state == GS_END) panel_msg();
    else if (pause_t) panel_pause();
    else panel_play();
    fb = save;
}
static void update_dbg(void)
{
    dbg_mode = gs_state; dbg_px = (int)(p_x * 10); dbg_py = (int)(p_z * 10); dbg_room = room; dbg_roomdoor = room_door;
    dbg_beat = cur_beat; dbg_cash = cash; dbg_day = game_day; dbg_min = (int)game_min; dbg_health = health; dbg_wanted = (int)(wanted * 10);
    dbg_incar = in_car; dbg_dialog = dialog_active(); dbg_script = sc_cur != 0; dbg_pause = pause_t; dbg_psel = pause_sel; dbg_pmsg = pause_msg_t;
    dbg_card = gs_state == GS_CARD ? 1 : 0; dbg_cardn = gs_state == GS_CARD ? card_n : 0; dbg_end = gs_state == GS_END ? 1 : 0; dbg_flend = fl_end;
    dbg_arcade = arc_state; dbg_arcsel = arc_sel; dbg_frames = rendered_frames; dbg_vbl = vbl_count; dbg_keys = last_keys_dbg; dbg_touch = touch_dbg;
    dbg_song = mus_cur + 1; dbg_mnotes = mus_note_count; dbg_save = sv_writes; dbg_svram = sv_ram_valid; dbg_mh = mh_day;
    dbg_hi0 = arc_hi[0]; dbg_hi1 = arc_hi[1]; dbg_hi2 = arc_hi[2];
    dbg_arcscore = arc_state == 2 ? vb_score : arc_state == 3 ? pm_score : arc_state == 4 ? ld_score : 0;
    dbg_ix = (int)(ix * 10); dbg_iz = (int)(iz * 10); dbg_nearcar = near_car; dbg_near_door = near_door;
}
static unsigned panel_hash(void)
{
    /* hash of everything the lower-screen panel + map shows (blinks every 8 frames still tick) */
    unsigned h = 2166136261u;
#define PMIX(v) do { h ^= (unsigned)(v); h *= 16777619u; } while (0)
    PMIX(gs_state); PMIX(arc_state); PMIX(arc_sel); PMIX(have_save); PMIX(pause_t); PMIX(pause_sel); PMIX(pause_msg_t > 0 ? 1 : 0); if (pause_msg_t > 0) PMIX((unsigned char)pause_msg[0]); PMIX(cur_beat); PMIX(cash); PMIX(health); PMIX((int)(wanted * 16)); PMIX(game_day); PMIX((int)game_min);
    PMIX(room); PMIX(near_door); PMIX(near_car); PMIX(in_car); if (in_car >= 0) PMIX((int)(cars[in_car].speed * 200)); PMIX(pause_t); PMIX(dialog_active()); PMIX(phone_t > 0 ? 1 : 0);
    if (phone_t > 0) PMIX(phone_from[0]); PMIX(msg_t > 0 ? 1 : 0); if (msg_t > 0) PMIX((unsigned char)msg[0]); PMIX(banner_t > 0 ? 1 : 0); if (banner_t > 0) { PMIX(banner_a[0]); PMIX(banner_b[0]); }
    if (gs_state == GS_PLAY) { if (wanted > 0) PMIX(frames >> 3); PMIX(frames >> 4); } PMIX(caught3); int pen = (snd_keys & KEY_TOUCH) != 0; PMIX(pen); if (pen) { PMIX(snd_touch.px); PMIX(snd_touch.py); }
    PMIX(arc_hi[0]); PMIX(arc_hi[1]); PMIX(arc_hi[2]);
    if (arc_state == 2) PMIX(vb_score); else if (arc_state == 3) PMIX(pm_score); else if (arc_state == 4) PMIX(ld_score);
    if (arc_state >= 2) return h;
    int pcx = (int)(p_x / CS), pcy = (int)(p_z / CS); PMIX(pcx); PMIX(pcy); PMIX((int)((p_x - pcx * CS) * 64)); PMIX((int)((p_z - pcy * CS) * 64));
    for (int i = 0; i < MAX_PEDS; i++) if (peds[i].active && peds[i].kind == 1) { PMIX(i); PMIX((int)(peds[i].x * 8)); PMIX((int)(peds[i].z * 8)); }   /* only police show on the map */
    { float tx, tz; if (beat_target(&tx, &tz)) { PMIX((int)(tx * 8)); PMIX((int)(tz * 8)); } }
    return h;
#undef PMIX
}
#ifndef STORE_DS_GL
static int panel_skip(void)
{
    /* redraw the lower screen only when something it shows has changed */
    unsigned h = panel_hash(); static unsigned last_h; int same = (h == last_h); last_h = h; return same;
}
#endif
void h_present(const pix_t *buf)
{
    (void)buf; rendered_frames++;
#ifndef STORE_DS_GL
    int pdraw = !panel_skip();
    if (pdraw) panel_draw();
    update_dbg();
    swiWaitForVBlank();
    DC_FlushRange(top_frame, sizeof top_frame);
    dmaCopy(top_frame, top_vram, sizeof top_frame);
    if (pdraw) { DC_FlushRange(bot_frame, sizeof bot_frame); dmaCopy(bot_frame, bot_vram, sizeof bot_frame); }
#else
    glFlush(0);                       /* render the queued 3D frame and swap the 3D buffers */
    update_dbg();
    swiWaitForVBlank();
    DC_FlushRange(bot_frame, sizeof bot_frame);
    dmaCopy(bot_frame, bot_vram, sizeof bot_frame);   /* lower screen: panel + story text, redrawn every frame */
#endif
}

/* ---- boot logo: the shared NOTAREAL GAME STUDIO mark, about one second, then the title. A, START or touch skips it. ---- */
#define LOGO_FRAMES 30
static void logo_draw(u16 *dst, int v)
{
    const u16 *pal = (const u16 *)studio_logop_bin; const u8 *ix = (const u8 *)studio_logop_bin + 512;
    for (int i = 0; i < SW * SH; i++)
    {   u16 c = pal[ix[i]]; int r = ((c & 31) * (v + 1)) >> 5, g = (((c >> 5) & 31) * (v + 1)) >> 5, b = (((c >> 10) & 31) * (v + 1)) >> 5;
        dst[i] = (u16)(0x8000u | r | (g << 5) | (b << 10));
    }
}
static void boot_logo(void)
{
#ifdef STORE_DS_GL
    u16 *dst = bot_frame;               /* hardware-3D build: the logo is the lower-screen bitmap; the 3D top screen stays dark */
#else
    u16 *dst = top_frame;
#endif
    for (int f = 0; f < LOGO_FRAMES; f++)
    {   snd_input(); scanKeys();
        unsigned k = (keysHeld() & 0x03FFu) | snd_keys;
        logo_draw(dst, f < 6 ? f * 5 : 31);
#ifdef STORE_DS_GL
        glClearColor(0, 0, 1, 31); glFlush(0);
#endif
        DC_FlushRange(dst, 256 * 192 * 2);
#ifdef STORE_DS_GL
        dmaCopy(dst, bot_vram, 256 * 192 * 2);
#else
        dmaCopy(dst, top_vram, 256 * 192 * 2);
#endif
        swiWaitForVBlank();
        if (f >= 3 && (k & (KEY_A | KEY_START | KEY_TOUCH))) break;
    }
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    defaultExceptionHandler();
#ifdef STORE_DS_GL
    powerOn(POWER_ALL_2D | POWER_3D_CORE); lcdMainOnTop();
    /* top screen: mode 0 = the DS 3D hardware; bottom screen: mode 5 bitmap panel (same as ICW).
     * VRAM A/B/D hold textures, F/G the texture palettes, C the bottom-screen bitmap. */
    videoSetMode(MODE_0_3D); videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE); vramSetBankB(VRAM_B_TEXTURE); vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE); vramSetBankG(VRAM_G_TEX_PALETTE_SLOT1);
    vramSetBankC(VRAM_C_SUB_BG);
    int b2 = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    bot_vram = bgGetGfxPtr(b2);
    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND);
    glClearColor(3, 4, 10, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    gl_tex_init();
    TIMER0_DATA = 0; TIMER0_CR = TIMER_ENABLE | TIMER_DIV_64;   /* frame profiler clock */
#else
    powerOn(POWER_ALL_2D); lcdMainOnTop();
    videoSetMode(MODE_5_2D); videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG); vramSetBankC(VRAM_C_SUB_BG);
    int b1 = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int b2 = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    top_vram = bgGetGfxPtr(b1); bot_vram = bgGetGfxPtr(b2);
#endif
    irqSet(IRQ_VBLANK, vbl_isr); irqEnable(IRQ_VBLANK);
    for (int i = 0; i < 20; i++) { swiWaitForVBlank(); snd_input(); }   /* let the ARM7 mailbox come up */
    snd_master(112);
    boot_logo();                                                         /* NOTAREAL GAME STUDIO mark; A, START or touch skips it */
    last_step_vbl = last_audio_vbl = vbl_count;
    store_run();
    return 0;
}
