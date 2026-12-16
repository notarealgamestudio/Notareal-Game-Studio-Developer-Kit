// NOTAREAL Game Studio - MOONLIGHT HOLLER DS.  A Stardew-style farm in a real 3D world.
// Top screen: the 3D farm (libnds GL, flat-shaded boxes in 1/256 m integers).  Bottom screen: the stylus screen - aerial map with pins,
// bag + chest + shipping bin with drag-and-drop and a trash can, and the touch keyboard used to name yourself, the farm and the guinea pigs.
// All game rules live in mh_core.h (plain C, host-tested by tests/test_moonlight_core.c).
#include <nds.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fat.h>
#include "font_bin.h"
#include "splash_bin.h"
#include "mh_core.h"
#include "snes_areas.h"
#include "snes_npcs.h"
#include "../../common/nrcapture.h"
#include "../../common/nrdialog.h"
#include "dlg_store.h"
#include "../../common/nrhud.h"
#include "hud_gen.h"
extern const unsigned char nr_gamedata[];
static const unsigned char *mh_section(unsigned *n) {
    const unsigned char *g = nr_gamedata; if (memcmp(g, "NRGDATA1", 8)) return 0; unsigned used = g[12] | g[13] << 8 | g[14] << 16 | g[15] << 24, cnt = g[16] | g[17] << 8 | g[18] << 16 | g[19] << 24; if (!used) return 0;
    for (unsigned i = 0; i < cnt && i < 64; i++) { const unsigned char *s = g + 20 + i * 12; if (memcmp(s, "MHDT", 4)) continue; unsigned off = s[4] | s[5] << 8 | s[6] << 16 | s[7] << 24, sz = s[8] | s[9] << 8 | s[10] << 16 | s[11] << 24; if (off < 20 || off + sz > 65536) return 0; *n = sz; return g + off; }
    return 0; }

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan);
void snd_noise_ch(int ch, int hz, int vol, int pan);
void snd_stop(int ch);
void snd_master(int vol);
void snd_input(void);
// Capability stamp, same idea as the other DS engines: the kit reads it out of the ROM.  0x01 touch keyboard, 0x02 bag/chest/bin drag-drop, 0x04 map pins, 0x08 save file
__attribute__((used)) static const unsigned char NR_CAPS[9] = { 'N', 'R', 'C', 'A', 'P', 'S', '1', 0x0F, 3 };

// ---------------------------------------------------------------- the 2D stylus screen
static u16 botb[256 * 192], *botv;
#define COL(r, g, b) RGB15(r, g, b) | BIT(15)
static void px2(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) botb[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px2(i, j, c); }
static void frame(int x, int y, int w, int h, u16 c) { rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c); rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c); }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px2(x + i + 1, y + j + 1, 0x8000); px2(x + i, y + j, c); } } }
static void textc(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 4, y, s, c); }
static void disc(int cx, int cy, int r, u16 c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r) px2(cx + i, cy + j, c); }
static int hit(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && y >= ry && x < rx + rw && y < ry + rh; }

// ---------------------------------------------------------------- world: static solids and scenery (metres; stored as ints in 1/256 m for the GPU)
typedef struct { float x0, y0, z0, x1, y1, z1; u16 col; u8 solid; } Bx;
#define MAXBX 400
static Bx bx[MAXBX]; static int nbx;
static void add_box(float x0, float y0, float z0, float x1, float y1, float z1, u16 col, int solid) { if (nbx < MAXBX) { Bx b = { x0, y0, z0, x1, y1, z1, col, (u8)solid }; bx[nbx++] = b; } }
static const float CHEST_X = -8.0f, CHEST_Z = 1.5f, BIN_X = -11.5f, BIN_Z = 1.0f, DOOR_X = -15.0f, DOOR_Z = -3.6f, POND_X = 20.0f, POND_Z = 10.0f, POND_R = 5.0f, SHOP_X = -4.5f, SHOP_Z = -6.4f, BANK_X = 3.0f, BANK_Z = -4.6f;
static const float PEN_X0 = 9.0f, PEN_X1 = 17.0f, PEN_Z0 = 0.0f, PEN_Z1 = 6.0f;
static const int TREES[][2] = { { -26, -16 }, { -23, -3 }, { -26, 6 }, { -24, 15 }, { -19, 18 }, { -4, 19 }, { 8, 19 }, { 23, 18 }, { 26, 3 }, { 25, -6 }, { 26, -17 }, { 6, -18 }, { -8, -19 }, { -22, -19 }, { 19, -17 }, { -10, 11 }, { 11, 12 }, { 24, -2 }, { -14, 14 } };
static void build_world(void)
{
    nbx = 0;
    add_box(-20, 0, -12, -10, 4.2f, -4, COL(24, 20, 13), 1);          // farmhouse walls
    add_box(-20.6f, 4.2f, -12.6f, -9.4f, 5.4f, -3.4f, COL(18, 7, 6), 0);   // roof slab
    add_box(-16.5f, 5.4f, -9.5f, -13.5f, 6.4f, -6.5f, COL(18, 7, 6), 0);
    add_box(-15.6f, 0, -4.05f, -14.4f, 2.6f, -3.95f, COL(10, 6, 3), 0);    // door
    add_box(-19, 1.6f, -4.05f, -17.5f, 3, -3.95f, COL(20, 26, 30), 0); add_box(-12.5f, 1.6f, -4.05f, -11, 3, -3.95f, COL(20, 26, 30), 0);   // windows
    add_box(12, 0, -14, 22, 5, -5, COL(22, 6, 5), 1); add_box(11.6f, 5, -14.4f, 22.4f, 6.2f, -4.6f, COL(14, 5, 5), 0); add_box(15, 0, -5.05f, 19, 3.6f, -4.95f, COL(26, 24, 20), 0);   // barn
    add_box(-1.5f, 0, -19, 1.5f, 7, -16, COL(26, 23, 18), 1); add_box(-2, 7, -19.5f, 2, 8, -15.5f, COL(14, 8, 6), 0);       // windmill tower
    add_box(CHEST_X - 0.7f, 0, CHEST_Z - 0.5f, CHEST_X + 0.7f, 0.9f, CHEST_Z + 0.5f, COL(18, 11, 4), 1); add_box(CHEST_X - 0.75f, 0.9f, CHEST_Z - 0.55f, CHEST_X + 0.75f, 1.1f, CHEST_Z + 0.55f, COL(26, 20, 6), 0);
    add_box(BIN_X - 0.9f, 0, BIN_Z - 0.7f, BIN_X + 0.9f, 1.0f, BIN_Z + 0.7f, COL(12, 14, 18), 1);                         // shipping bin
    add_box(-7, 0, -11, -2, 3.4f, -10.2f, COL(22, 18, 14), 1); add_box(-7, 0, -11, -6.8f, 3.4f, -6.5f, COL(22, 18, 14), 1); add_box(-2.2f, 0, -11, -2, 3.4f, -6.5f, COL(22, 18, 14), 1);   // holler general store: back + side walls
    add_box(-6.8f, 0, -7.0f, -2.2f, 1.0f, -6.4f, COL(24, 16, 8), 1); add_box(-7.2f, 3.4f, -11.2f, -1.8f, 3.7f, -10.0f, COL(26, 6, 6), 0); add_box(-5.7f, 3.7f, -10.45f, -3.3f, 4.7f, -10.25f, COL(28, 26, 8), 0);   // counter, red capm along the back wall (no roof: the camera looks down into the shop), sign board
    add_box(-6.2f, 1.0f, -6.9f, -5.6f, 1.5f, -6.5f, COL(20, 6, 6), 0); add_box(-3.8f, 1.0f, -6.9f, -3.2f, 1.6f, -6.5f, COL(26, 22, 6), 0); add_box(-5.0f, 1.0f, -6.9f, -4.4f, 1.4f, -6.5f, COL(26, 14, 4), 0);   // goods on the counter
    add_box(2.4f, 0, -5.4f, 3.6f, 1.3f, -4.6f, COL(8, 12, 24), 1); add_box(2.3f, 1.3f, -5.5f, 3.7f, 1.5f, -4.5f, COL(28, 24, 6), 0); add_box(2.9f, 1.5f, -5.1f, 3.1f, 2.6f, -4.9f, COL(20, 16, 8), 0); add_box(2.2f, 2.6f, -5.15f, 3.8f, 3.2f, -4.85f, COL(10, 22, 10), 0);   // the bank post: payments for the loan
    add_box(-30, -0.02f, -3.6f, 30, 0.02f, -1.4f, COL(15, 14, 12), 0);                                                       // road
    for (int i = 0; i < (int)(sizeof TREES / sizeof TREES[0]); i++) { float x = (float)TREES[i][0], z = (float)TREES[i][1]; add_box(x - 0.4f, 0, z - 0.4f, x + 0.4f, 2.2f, z + 0.4f, COL(12, 7, 3), 1); add_box(x - 1.6f, 2.2f, z - 1.6f, x + 1.6f, 5, z + 1.6f, COL(4 + (i % 3), 15 + (i % 4), 5), 0); }
    // pen: four rails of fence, gate gap on the road side
    add_box(PEN_X0, 0, PEN_Z1 - 0.1f, PEN_X1, 0.9f, PEN_Z1, COL(20, 15, 8), 1); add_box(PEN_X0, 0, PEN_Z0, PEN_X0 + 0.1f, 0.9f, PEN_Z1, COL(20, 15, 8), 1); add_box(PEN_X1 - 0.1f, 0, PEN_Z0, PEN_X1, 0.9f, PEN_Z1, COL(20, 15, 8), 1);
    add_box(PEN_X0, 0, PEN_Z0, 12, 0.9f, PEN_Z0 + 0.1f, COL(20, 15, 8), 1); add_box(14, 0, PEN_Z0, PEN_X1, 0.9f, PEN_Z0 + 0.1f, COL(20, 15, 8), 1);
    add_box(PEN_X0 + 0.5f, 0, 4.2f, PEN_X0 + 2.2f, 0.7f, 5.4f, COL(26, 24, 8), 0);                                            // hay
}
enum { LOC_OUT, LOC_HOUSE, LOC_BARN, LOC_STORE, LOC_BANK, LOC_AREA = 10 };   /* loc >= LOC_AREA: walking area (loc - LOC_AREA) of the SNES world */
static int loc = LOC_OUT;
static float rb_x0 = -28, rb_x1 = 28, rb_z0 = -20, rb_z1 = 20;       /* walkable bounds: the farm outdoors, the room inside a building */
static int solid_at(float x, float z, float r)
{
    if (x < rb_x0 + r || x > rb_x1 - r || z < rb_z0 + r || z > rb_z1 - r) return 1;
    for (int i = 0; i < nbx; i++) if (bx[i].solid && x + r > bx[i].x0 && x - r < bx[i].x1 && z + r > bx[i].z0 && z - r < bx[i].z1) return 1;
    if (loc >= LOC_AREA) return 0;
    for (int i = 0; i < MH_NNPC; i++) if (mh_npc[i].name[0]) { float ex = x - mh_npc[i].x, ez = z - mh_npc[i].z; if (ex * ex + ez * ez < (0.45f + r) * (0.45f + r)) return 1; }
    float dx = x - POND_X, dz = z - POND_Z; if (dx * dx + dz * dz < (POND_R + r) * (POND_R + r)) return 1;
    return 0;
}

// ---------------------------------------------------------------- state
typedef enum { SC_TITLE, SC_NAME, SC_PLAY, SC_FADE, SC_END } Scene;
enum { TAB_MAP, TAB_BAG };
static MhSave sv; static Scene scene = SC_TITLE; static int tab = TAB_BAG, act = 0, frames = 0, nameStage = 0;
static float px = 0.0f, pz = 4.2f, hd = 0, cam = 0.0f, vlx, vlz, camOrbit, camDist = 7.0f; static int walkAnim, camHold;
static MhText nameBuf; static const char *namePrompt = ""; static int renamePig = -1;
static enum { VIEW_NONE, VIEW_CHEST, VIEW_BIN, VIEW_SHOP, VIEW_BANK } view = VIEW_NONE;
static struct { float x, z, tx, tz, hd; int wait; } pig[3];
static Dlg dlg; static int dlgOn; static unsigned dlgFlags;   // branching talk (nrdialog.h); the story flags live in RAM for now, not in the save
static CapMode capm; static int capStart; static unsigned capPrev;
static char msg[40]; static int msgT; static char talkName[13], talkLine[100], talkReq[40]; static int talkT;
static int npcLine[MH_NNPC];
static int dragFrom = -1, dragBox = 0, dragX, dragY, dragOn;         // dragBox 0 = bag, 1 = chest/bin
static char savePath[256]; static int saveOk;
static int fadeT, fadeDir, fadeNext, passedOut;
static Bx out_bx[MAXBX]; static int out_n; static float ret_x, ret_z; static u16 room_floor;
static void say(const char *s) { strncpy(msg, s, sizeof msg - 1); msg[sizeof msg - 1] = 0; msgT = 140; }
static void blip(int hz, int len) { snd_psg_ch(12, 4, hz, 34, 64); (void)len; }   /* PSG voices are hardware channels 8-13 */
static void blip_off(void) { snd_stop(12); }
static int blipT; static void sfx(int hz, int fr) { blip(hz, fr); blipT = fr; }

// ---------------------------------------------------------------- music: a slow pastoral loop (original), three quiet voices on channels 8-10
static const u8 MEL[] = { 76,4,79,2,76,2, 74,4,72,4, 76,2,79,2,81,2,79,2, 76,8, 77,4,81,2,77,2, 76,4,74,4, 72,2,74,2,76,2,74,2, 72,8,
                          79,4,81,2,79,2, 76,4,72,4, 74,2,76,2,77,2,76,2, 74,8, 77,4,76,2,74,2, 72,4,67,4, 69,2,71,2,72,2,71,2, 72,8 };
static const u8 BAS[] = { 48,4,43,4, 43,4,50,4, 48,4,43,4, 48,8, 41,4,48,4, 48,4,43,4, 41,4,43,4, 48,8,
                          43,4,48,4, 48,4,45,4, 50,4,43,4, 43,4,50,4, 41,4,48,4, 48,4,43,4, 41,4,43,4, 48,8 };
static const u8 PAD[] = { 67,8, 65,8, 67,8, 64,8, 69,8, 67,8, 69,8, 64,8, 71,8, 64,8, 65,8, 62,8, 69,8, 67,8, 65,8, 64,8 };
static int note_hz(int n) { static const u16 NT[12] = { 262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494 }; int o = n / 12 - 5, h = NT[n % 12]; while (o > 0) { h <<= 1; o--; } while (o < 0) { h >>= 1; o++; } return h; }
static void music_tick(void)
{
    static int t, i[3] = { -1, -1, -1 }, cd[3]; static const u8 *SEQ[3] = { MEL, BAS, PAD }; static const int N[3] = { sizeof MEL / 2, sizeof BAS / 2, sizeof PAD / 2 };
    if (scene != SC_PLAY && scene != SC_FADE) { if (t) { snd_stop(8); snd_stop(9); snd_stop(10); t = 0; i[0] = i[1] = i[2] = -1; cd[0] = cd[1] = cd[2] = 0; } return; }
    if (++t % 10) return;
    for (int v = 0; v < 3; v++) {
        if (--cd[v] > 0) continue;
        i[v] = (i[v] + 1) % N[v]; int n = SEQ[v][i[v] * 2]; cd[v] = SEQ[v][i[v] * 2 + 1];
        if (!n) { snd_stop(8 + v); continue; }
        if (v == 0) snd_psg_ch(8, 4, note_hz(n), 18, 76); else if (v == 1) snd_psg_ch(9, 4, note_hz(n), 17, 40); else snd_psg_ch(10, 2, note_hz(n), 7, 64);
    }
}
// ---------------------------------------------------------------- save: three slots
// Slot 1 keeps the old /moonlight.sav path so an existing single save loads as slot 1; slots 2 and 3 use
// /moonlight_2.sav and /moonlight_3.sav. Each file holds the same MhSave + AFP1 big-field block + hearts block
// the single file always held. With no SD card the same records stay in RAM for the run, so the picker and the
// pause-menu save still work.
typedef struct { uint8_t x, z, state, crop, age, watered; } AFPlot; static AFPlot afp[160]; static int nafp; static MhLove love;
#define AFP_MAGIC 0x31504641u   /* 'AFP1': the big-field plots follow the save record */
#define MH_SAVE_SLOTS 3
#define MH_BLOB_MAX (sizeof(MhSave) + 8 + 160 * sizeof(AFPlot) + 4 + sizeof(MhLove))
typedef struct { int valid; char player[MH_NAME + 1], farm[MH_NAME + 1]; int day; unsigned gold; int pct; } MhSlotInfo;
static MhSlotInfo slotInfo[MH_SAVE_SLOTS];
static u8 slotBlob[MH_SAVE_SLOTS][MH_BLOB_MAX];
static int slotLen[MH_SAVE_SLOTS], slotOk[MH_SAVE_SLOTS];
static int activeSlot = 0, menuSlot = 0, paused = 0, pauseSel = 0, eraseArm = -1, slotMsgT = 0;
static char pauseMsg[40], slotMsg[40];
static int slot_path(int i, char *out, size_t n)
{
    if (!savePath[0]) { out[0] = 0; return 0; }
    if (i <= 0) { snprintf(out, n, "%s", savePath); return 1; }
    size_t l = strlen(savePath);
    if (l > 4 && !strcmp(savePath + l - 4, ".sav")) snprintf(out, n, "%.*s_%d.sav", (int)(l - 4), savePath, i + 1);
    else snprintf(out, n, "%s_%d.sav", savePath, i + 1);
    return 1;
}
static void slot_summary(int i, const u8 *buf, int len)
{
    MhSlotInfo *si = &slotInfo[i]; memset(si, 0, sizeof *si);
    if (len < (int)sizeof(MhSave)) { slotOk[i] = 0; slotLen[i] = 0; return; }
    static MhSave t; memcpy(&t, buf, sizeof t);
    if (!save_valid(&t)) { slotOk[i] = 0; slotLen[i] = 0; return; }
    si->valid = 1; strncpy(si->player, t.player, MH_NAME); si->player[MH_NAME] = 0; strncpy(si->farm, t.farm, MH_NAME); si->farm[MH_NAME] = 0;
    si->day = t.clk.day; si->gold = t.gold; si->pct = bank_pct(&t);
    slotOk[i] = 1; slotLen[i] = len;
}
static int slot_file_read(int i, u8 *out, int *outlen)
{
    if (!saveOk) return 0;
    char p[300]; if (!slot_path(i, p, sizeof p)) return 0;
    FILE *f = fopen(p, "rb"); if (!f) return 0;
    int n = (int)fread(out, 1, MH_BLOB_MAX, f); fclose(f);
    if (n <= 0) return 0; *outlen = n; return 1;
}
static int slot_file_write(int i, const u8 *buf, int len)
{
    if (!saveOk) return 0;
    char p[300]; if (!slot_path(i, p, sizeof p)) return 0;
    FILE *f = fopen(p, "wb"); if (!f) return 0;
    int ok = fwrite(buf, 1, (size_t)len, f) == (size_t)len; fclose(f); return ok;
}
static int slot_pack(int i)
{
    sv.px = (int16_t)((loc ? ret_x : px) * 8); sv.pz = (int16_t)((loc ? ret_z : pz) * 8);
    u8 *out = slotBlob[i]; int n = 0;
    memcpy(out + n, &sv, sizeof sv); n += (int)sizeof sv;
    uint32_t hd2[2] = { AFP_MAGIC, (uint32_t)nafp }; memcpy(out + n, hd2, 8); n += 8;
    if (nafp > 0) { size_t b = (size_t)nafp * sizeof afp[0]; memcpy(out + n, afp, b); n += (int)b; }
    uint32_t lm = MH_LOVE_MAGIC; memcpy(out + n, &lm, 4); n += 4;
    memcpy(out + n, &love, sizeof love); n += (int)sizeof love;
    return n;
}
static int slot_parse(const u8 *buf, int len)
{
    if (len < (int)sizeof(MhSave)) return 0;
    static MhSave t; memcpy(&t, buf, sizeof t); if (!save_valid(&t)) return 0;
    static AFPlot tafp[160]; int tn = 0; MhLove tl; memset(&tl, 0, sizeof tl);
    int off = (int)sizeof(MhSave);
    if (off + 8 <= len) {
        uint32_t hd2[2]; memcpy(hd2, buf + off, 8); off += 8;
        if (hd2[0] == AFP_MAGIC && hd2[1] <= 160 && off + (int)(hd2[1] * sizeof(AFPlot)) <= len) {
            tn = (int)hd2[1]; memcpy(tafp, buf + off, (size_t)tn * sizeof(AFPlot)); off += (int)(tn * sizeof(AFPlot));
            if (off + 4 <= len) { uint32_t lm; memcpy(&lm, buf + off, 4); off += 4; if (lm == MH_LOVE_MAGIC && off + (int)sizeof(MhLove) <= len) memcpy(&tl, buf + off, sizeof tl); }
        }
    }
    sv = t; nafp = tn; if (tn > 0) memcpy(afp, tafp, (size_t)tn * sizeof(AFPlot));
    love = tl; px = sv.px / 8.0f; pz = sv.pz / 8.0f; return 1;
}
static int save_write(void)
{
    if (activeSlot < 0 || activeSlot >= MH_SAVE_SLOTS) activeSlot = 0;
    int n = slot_pack(activeSlot);
    slot_summary(activeSlot, slotBlob[activeSlot], n);
    return slot_file_write(activeSlot, slotBlob[activeSlot], n);
}
static void slot_scan(void)
{
    memset(slotOk, 0, sizeof slotOk); memset(slotLen, 0, sizeof slotLen); memset(slotInfo, 0, sizeof slotInfo);
    for (int i = 0; i < MH_SAVE_SLOTS; i++) { int len = 0; if (slot_file_read(i, slotBlob[i], &len)) slot_summary(i, slotBlob[i], len); }
}
static int slot_load(int i)
{
    if (i < 0 || i >= MH_SAVE_SLOTS || !slotOk[i]) return 0;
    if (!slot_parse(slotBlob[i], slotLen[i])) return 0;
    activeSlot = i; return 1;
}
static void slot_new(int i)
{
    if (i < 0 || i >= MH_SAVE_SLOTS) i = 0;
    activeSlot = i; save_defaults(&sv); memset(&love, 0, sizeof love); memset(afp, 0, sizeof afp); nafp = 0; px = 0; pz = 4.2f; paused = 0;
}
static void slot_erase(int i)
{
    if (i < 0 || i >= MH_SAVE_SLOTS) return;
    slotOk[i] = 0; slotLen[i] = 0; memset(slotBlob[i], 0, sizeof slotBlob[i]); memset(&slotInfo[i], 0, sizeof slotInfo[i]);
    if (saveOk) { char p[300]; if (slot_path(i, p, sizeof p)) remove(p); }
}
static void save_path(int argc, char **argv) { savePath[0] = 0; if (argc < 1 || !argv[0] || strlen(argv[0]) < 4 || strlen(argv[0]) > 250) return; strcpy(savePath, argv[0]); char *dot = strrchr(savePath, '.'); if (dot) strcpy(dot, ".sav"); else strcat(savePath, ".sav"); }

// ---------------------------------------------------------------- guinea pigs
static void pigs_init(void) { for (int i = 0; i < 3; i++) { pig[i].x = PEN_X0 + 2.0f + i * 2.2f; pig[i].z = PEN_Z0 + 2.5f + (i % 2) * 1.5f; pig[i].tx = pig[i].x; pig[i].tz = pig[i].z; pig[i].wait = 30 + i * 40; pig[i].hd = i; } }
static void pigs_step(void)
{
    for (int i = 0; i < 3; i++) {
        if (pig[i].wait > 0) { pig[i].wait--; if (!pig[i].wait) { pig[i].tx = PEN_X0 + 0.6f + (rand() % 100) * 0.068f; pig[i].tz = PEN_Z0 + 0.6f + (rand() % 100) * 0.048f; } continue; }
        float dx = pig[i].tx - pig[i].x, dz = pig[i].tz - pig[i].z, d = sqrtf(dx * dx + dz * dz);
        if (d < 0.1f) { pig[i].wait = 50 + rand() % 140; continue; }
        pig[i].hd = atan2f(dx, dz); pig[i].x += dx / d * 0.04f; pig[i].z += dz / d * 0.04f;
    }
}

// ---------------------------------------------------------------- actions
static int plot_at(float x, float z, int *ix, int *iz) { int i = (int)floorf((x + 8.0f) / 2.0f), j = (int)floorf((z - 5.0f) / 2.0f); if (!farm_ok(i, j)) return 0; *ix = i; *iz = j; return 1; }
static float dist2(float ax, float az, float bx_, float bz) { return (ax - bx_) * (ax - bx_) + (az - bz) * (az - bz); }
static void open_view(int v) { view = v; tab = TAB_BAG; dragOn = 0; sfx(700, 4); }
// ---------------------------------------------------------------- building interiors: walk in at a door, walk out at the room's doorway
static void wall4(float x0, float z0, float x1, float z1, float gap, u16 col)      /* four solid walls round a room, with a doorway in the front (south) wall */
{
    add_box(x0 - 0.3f, 0, z0 - 0.3f, x1 + 0.3f, 3.2f, z0, col, 1);
    add_box(x0 - 0.3f, 0, z0, x0, 3.2f, z1, col, 1); add_box(x1, 0, z0, x1 + 0.3f, 3.2f, z1, col, 1);
    add_box(x0 - 0.3f, 0, z1, -gap, 3.2f, z1 + 0.3f, col, 1); add_box(gap, 0, z1, x1 + 0.3f, 3.2f, z1 + 0.3f, col, 1); add_box(-gap, 2.4f, z1, gap, 3.2f, z1 + 0.3f, col, 0);
}
static void enter_room(int r, float outx, float outz)
{
    memcpy(out_bx, bx, sizeof bx); out_n = nbx; nbx = 0; loc = r; ret_x = outx; ret_z = outz;
    if (r == LOC_HOUSE) {
        rb_x0 = -6; rb_x1 = 6; rb_z0 = -5; rb_z1 = 4.2f; room_floor = COL(20, 14, 8); wall4(-6, -5, 6, 4.2f, 0.9f, COL(24, 21, 15));
        add_box(-5.6f, 0, -4.6f, -2.2f, 0.7f, -2.4f, COL(22, 8, 8), 1); add_box(-5.6f, 0.7f, -4.6f, -4.9f, 1.3f, -3.0f, COL(28, 28, 26), 0);   // bed + pillow
        add_box(4.2f, 0, -4.6f, 5.7f, 1.0f, 0.2f, COL(16, 11, 6), 1); add_box(4.2f, 1.0f, -4.6f, 5.7f, 1.1f, 0.2f, COL(24, 24, 24), 0);     // kitchen counter
        add_box(-0.9f, 0, -0.8f, 1.1f, 0.9f, 1.0f, COL(18, 12, 6), 1);                                                                      // table
        add_box(0.8f, 0, -4.7f, 2.8f, 1.2f, -4.2f, COL(8, 8, 10), 1); add_box(0.9f, 1.2f, -4.6f, 2.7f, 2.0f, -4.4f, COL(3, 4, 6), 0);       // TV on its stand
        add_box(-2.0f, 0.01f, 1.4f, 2.0f, 0.03f, 3.6f, COL(18, 6, 6), 0);                                                                  // rug
        px = 0; pz = 3.3f; hd = 3.14159f;
    } else if (r == LOC_STORE) {
        rb_x0 = -6; rb_x1 = 6; rb_z0 = -5; rb_z1 = 4.4f; room_floor = COL(18, 14, 9); wall4(-6, -5, 6, 4.4f, 0.9f, COL(24, 19, 14));
        add_box(-3.5f, 0, -2.6f, 3.5f, 1.0f, -1.8f, COL(24, 16, 8), 1);                                                                    // counter
        add_box(-2.6f, 1.0f, -2.5f, -1.8f, 1.5f, -2.0f, COL(20, 6, 6), 0); add_box(1.6f, 1.0f, -2.5f, 2.4f, 1.6f, -2.0f, COL(26, 22, 6), 0);   // goods
        add_box(-5.6f, 0, -4.6f, -2.0f, 2.2f, -4.1f, COL(16, 11, 6), 1); add_box(2.0f, 0, -4.6f, 5.6f, 2.2f, -4.1f, COL(16, 11, 6), 1);          // shelves on the back wall
        add_box(-5.4f, 1.0f, -4.5f, -2.2f, 1.2f, -4.2f, COL(26, 12, 4), 0); add_box(2.2f, 1.6f, -4.5f, 5.4f, 1.8f, -4.2f, COL(8, 20, 8), 0);   // jars and seed packets
        add_box(-5.6f, 0, 0.0f, -4.4f, 1.1f, 2.4f, COL(18, 12, 6), 1); add_box(4.4f, 0, 0.0f, 5.6f, 0.8f, 2.4f, COL(22, 18, 6), 1);           // crates
        add_box(-1.6f, 0.01f, 1.2f, 1.6f, 0.03f, 3.8f, COL(8, 10, 18), 0);                                                                 // doormat
        px = 0; pz = 3.5f; hd = 3.14159f;
    } else if (r == LOC_BANK) {
        rb_x0 = -5; rb_x1 = 5; rb_z0 = -4.5f; rb_z1 = 4; room_floor = COL(12, 14, 16); wall4(-5, -4.5f, 5, 4, 0.9f, COL(14, 17, 22));
        add_box(-3.0f, 0, -2.4f, 3.0f, 1.1f, -1.7f, COL(8, 12, 24), 1); add_box(-3.1f, 1.1f, -2.5f, 3.1f, 1.25f, -1.6f, COL(28, 24, 6), 0);    // teller counter
        add_box(-0.4f, 1.25f, -2.4f, 0.4f, 2.4f, -2.2f, COL(20, 26, 30), 0);                                                              // glass
        add_box(-4.6f, 0, -4.0f, -3.4f, 2.0f, -3.2f, COL(10, 10, 12), 1);                                                                  // the safe
        add_box(3.4f, 0, 0.0f, 4.6f, 0.7f, 2.2f, COL(16, 11, 6), 1);                                                                      // waiting bench
        px = 0; pz = 3.1f; hd = 3.14159f;
    } else {
        rb_x0 = -7; rb_x1 = 7; rb_z0 = -6; rb_z1 = 5; room_floor = COL(15, 11, 6); wall4(-7, -6, 7, 5, 1.1f, COL(21, 8, 6));
        add_box(-6.4f, 0, -5.6f, -3.6f, 1.2f, -4.0f, COL(26, 22, 6), 1); add_box(-6.4f, 1.2f, -5.6f, -4.4f, 2.0f, -4.4f, COL(26, 22, 6), 1);   // hay stack
        add_box(3.4f, 0, -5.6f, 6.4f, 0.9f, -3.8f, COL(14, 9, 5), 1);                                                                      // workbench
        add_box(-6.5f, 0, -1.0f, -3.5f, 0.1f, 2.0f, COL(20, 16, 8), 0); add_box(3.5f, 0, 0.5f, 6.5f, 0.1f, 3.5f, COL(20, 16, 8), 0);         // straw beds
        px = 0; pz = 4.3f; hd = 3.14159f;
    }
    cam = 3.14159f; camDist = 5.2f; view = VIEW_NONE; fadeDir = 1; fadeT = 0; fadeNext = 0; scene = SC_FADE;
}
static void leave_room(void)
{
    memcpy(bx, out_bx, sizeof bx); nbx = out_n; loc = LOC_OUT; rb_x0 = -28; rb_x1 = 28; rb_z0 = -20; rb_z1 = 20; px = ret_x; pz = ret_z; hd = 0; cam = 0;
    fadeDir = 1; fadeT = 0; fadeNext = 0; scene = SC_FADE;
}
// ---------------------------------------------------------------- the SNES world: every area of Super Moonlight Holler, built from its own map data (snes_areas.c)
#define CS 1.5f                      /* metres per SNES map cell */
static int area_i, warp_cool;
static float area_x(int cx) { return (cx - MH_AREAS[area_i].w * 0.5f) * CS; }
static float area_z(int cz) { return (cz - MH_AREAS[area_i].h * 0.5f) * CS; }
static void area_enter(int a, int cx, int cz)
{
    if (loc < LOC_AREA) { memcpy(out_bx, bx, sizeof bx); out_n = nbx; ret_x = 0; ret_z = 4.2f; }
    area_i = a; loc = LOC_AREA + a; nbx = 0; const MhArea *A = &MH_AREAS[a];
    for (int i = 0; i < A->nb; i++) { const MhBlk *b = &A->b[i]; add_box(area_x(b->x), 0, area_z(b->z), area_x(b->x + b->w), b->h * 0.2f, area_z(b->z + b->d), b->col & 0x7fff, 1); }
    rb_x0 = area_x(0); rb_x1 = area_x(A->w); rb_z0 = area_z(0); rb_z1 = area_z(A->h);
    px = area_x(cx) + CS * 0.5f; pz = area_z(cz) + CS * 0.5f; warp_cool = 50; cam = 0.0f; camDist = 5.2f;
    view = VIEW_NONE; fadeDir = 1; fadeT = 0; fadeNext = 0; scene = SC_FADE;
}
static int find_area(const char *n) { for (int i = 0; i < MH_NAREAS; i++) if (!strcmp(MH_AREAS[i].name, n)) return i; return 0; }
// villagers of the SNES game: each follows its own weekly routine (home, then three daytime places, then home) from the owner's villagers.py
static float vilx[MH_NVIL], vilz[MH_NVIL]; static int vArea[MH_NVIL], vLine[MH_NVIL];
static const MhVSlot *vil_slot(int i) { int m = sv.clk.min, b = m < 9 * 60 ? 0 : m < 12 * 60 ? 1 : m < 17 * 60 ? 2 : m < 20 * 60 ? 3 : 4; return &MH_VILS[i].slot[((sv.clk.day - 1) % 7) * 5 + b]; }
static void vil_update(void)
{
    for (int i = 0; i < MH_NVIL; i++) { const MhVSlot *t = vil_slot(i); const MhArea *A = &MH_AREAS[t->a]; float tx = (t->x + 0.5f - A->w * 0.5f) * CS, tz = (t->y + 0.5f - A->h * 0.5f) * CS;
        if (vArea[i] != t->a + 1 || (loc < LOC_AREA)) { vArea[i] = t->a + 1; vilx[i] = tx; vilz[i] = tz; } else { vilx[i] += (tx - vilx[i]) * 0.03f; vilz[i] += (tz - vilz[i]) * 0.03f; } }
}
volatile int dbg_acalls, dbg_vcalls;
static void vil_say(int i, const char *l)
{
    int o = 0; talkLine[0] = 0;
    for (; *l && o < 96; l++) { if (*l == '@') { const char *n = sv.player[0] ? sv.player : "FRIEND"; while (*n && o < 96) talkLine[o++] = *n++; } else talkLine[o++] = *l; }
    talkLine[o] = 0; strcpy(talkName, MH_VILS[i].name);
}
static int vil_talk(void)
{
    dbg_vcalls++;
    for (int i = 0; i < MH_NVIL; i++) if (vArea[i] == area_i + 1 && dist2(px, pz, vilx[i], vilz[i]) < 2.6f * 2.6f) {
        MhSlot *h = &sv.bag.s[act]; int held = h->id, day = sv.clk.day; talkReq[0] = 0;
        if (held == IT_FLOWER && love_can_propose(&love, i, &sv.bag)) {   /* a wildflower and an iron ore at 8 hearts: a proposal */
            love_propose(&love, i, &sv.bag, day); vil_say(i, "YES, @! I WILL MARRY YOU!"); snprintf(talkReq, sizeof talkReq, "MARRIED TO %s", MH_VILS[i].name); sfx(1500, 8); talkT = 420; save_write(); return 1; }
        int g = love_gift(&love, i, held, day);
        if (g > 0) { box_remove(&sv.bag, held, 1); vil_say(i, "FOR ME? THANK YOU, @!"); snprintf(talkReq, sizeof talkReq, "+%d  HEARTS %d", g, love_hearts(&love, i)); sfx(1400, 6); talkT = 360; save_write(); return 1; }
        if (g < 0) { vil_say(i, "YOU ALREADY GAVE ME A GIFT TODAY."); snprintf(talkReq, sizeof talkReq, "HEARTS %d", love_hearts(&love, i)); sfx(900, 3); talkT = 300; return 1; }
        int gain = love_talk(&love, i, day);
        if (love.spouse == i + 1) { static const char *SP[3] = { "GOOD TO SEE YOU, DEAR @.", "I LOVE THE LIFE WE HAVE HERE.", "DON'T WORK TOO HARD TODAY, @." }; vil_say(i, SP[vLine[i]++ % 3]); snprintf(talkReq, sizeof talkReq, "MARRIED  HEARTS %d", love_hearts(&love, i)); }
        else { vil_say(i, MH_VILS[i].line[vLine[i]++ & 3]); if (gain) snprintf(talkReq, sizeof talkReq, "+%d  HEARTS %d", gain, love_hearts(&love, i)); else snprintf(talkReq, sizeof talkReq, "HEARTS %d", love_hearts(&love, i)); }
        talkT = 360; sfx(1100, 4); return 1; }
    return 0;
}
static void area_step(void)
{
    vil_update(); const MhArea *A = &MH_AREAS[area_i]; if (warp_cool > 0) { warp_cool--; return; }
    int cx = (int)floorf(px / CS + A->w * 0.5f), cz = (int)floorf(pz / CS + A->h * 0.5f);
    if (!strcmp(A->name, "ARCADESTAGE") && cz >= A->h - 1) { area_enter(find_area("LOUNGE"), 11, 3); return; }
    for (int i = 0; i < A->nw; i++) { const MhWarp *w = &A->warp[i]; if (cx >= w->x && cx < w->x + w->w && cz >= w->y && cz < w->y + w->h) { area_enter(w->dest, w->dx, w->dy); return; } }
}
static const char *const SPOT_NAME[] = { "A SIGN", "A BED", "THE SHIPPING BIN", "THE STORE COUNTER", "THE MAILBOX", "A TV", "THE HUTCH", "THE MILL", "AN ARCADE MACHINE", "THE BULLETIN BOARD", "THE COMMUNITY BUNDLE", "A WELL",
    "THE MINE", "A STOVE", "A COUNTER", "THE RANCH", "THE COOP", "A MINECART", "THE BUS", "A STAND", "A LETTER", "A CHEST", "A GATE", "A FRIDGE" };
static const struct { const char *area; int x, y; } CART_STOP[4] = { { "BUSSTOP", 8, 15 }, { "TOWN", 22, 20 }, { "MOUNTAIN", 16, 16 }, { "BEACH", 8, 5 } }, BUS_STOP[2] = { { "BUSSTOP", 18, 8 }, { "DESERT", 8, 8 } };
// foraging: six wildflower spots per outdoor area each day (like the SNES game's forage spots); the day and area seed where they are
static uint32_t forageMask[40]; static int forageDay[40];
static int forage_ok(int a) { static const char *const N[] = { "FARM", "MEADOW", "TOWN", "LAKE", "MOUNTAIN", "BEACH", "HOLLERROAD", "DESERT", "BUSSTOP", "MINE" }; for (unsigned i = 0; i < sizeof N / sizeof *N; i++) if (!strcmp(MH_AREAS[a].name, N[i])) return 1; return 0; }
static int forage_cell(int a, int k, int *cx, int *cz)
{
    const MhArea *A = &MH_AREAS[a]; uint32_t r = (uint32_t)(sv.clk.day * 2654435u + a * 40503u + k * 9973u + 12345u);
    for (int t = 0; t < 24; t++) { r = r * 1664525u + 1013904223u; int x = 2 + (int)((r >> 8) % (unsigned)(A->w - 4)); r = r * 1664525u + 1013904223u; int z = 2 + (int)((r >> 8) % (unsigned)(A->h - 4));
        float fx = (x + 0.5f - A->w * 0.5f) * CS, fz = (z + 0.5f - A->h * 0.5f) * CS; if (!solid_at(fx, fz, 0.35f)) { *cx = x; *cz = z; return 1; } }
    return 0;
}
static int forage_item(int a, int k) { const char *n = MH_AREAS[a].name; if (!strcmp(n, "MINE")) return (k & 1) ? IT_ORE : IT_STONE; if (!strcmp(n, "MOUNTAIN")) return k < 3 ? IT_STONE : IT_WOOD; if ((!strcmp(n, "MEADOW") || !strcmp(n, "FARM") || !strcmp(n, "HOLLERROAD")) && k < 2) return IT_WOOD; return IT_FLOWER; }
static int forage_pick(void)
{
    if (!forage_ok(area_i)) return 0; if (forageDay[area_i] != sv.clk.day) { forageDay[area_i] = sv.clk.day; forageMask[area_i] = 0; }
    const MhArea *A = &MH_AREAS[area_i];
    for (int k = 0; k < 6; k++) { int cx, cz; if ((forageMask[area_i] >> k) & 1 || !forage_cell(area_i, k, &cx, &cz)) continue;
        if (dist2(px, pz, (cx + 0.5f - A->w * 0.5f) * CS, (cz + 0.5f - A->h * 0.5f) * CS) < 2.4f * 2.4f) { int fi = forage_item(area_i, k); if (box_add(&sv.bag, fi, 1) == 0) { forageMask[area_i] |= 1u << k; char fb[40]; snprintf(fb, sizeof fb, "FOUND %s", MH_ITEMS[fi].name); say(fb); sfx(1500, 5); } else say("BAG FULL"); return 1; } }
    return 0;
}
// farming on the SNES FARM area: tilled squares, seeds, watering, growth and harvest on the big 64x48 field (kept in RAM; the 8x6 home field is what the save holds)
static AFPlot *afp_at(int cx, int cz) { for (int i = 0; i < nafp; i++) if (afp[i].x == cx && afp[i].z == cz) return &afp[i]; return 0; }
static void afp_newday(void) { for (int i = 0; i < nafp; i++) { AFPlot *p = &afp[i]; if (p->state == P_PLANTED && p->watered && p->age < MH_CROPS[p->crop].days) p->age++; p->watered = 0; } }
static int afp_ripe(const AFPlot *p) { return p->state == P_PLANTED && p->age >= MH_CROPS[p->crop].days; }
static int area_farm_use(void)
{
    if (area_i != 0) return 0; const MhArea *A = &MH_AREAS[0]; float tx = px + sinf(hd) * 1.3f, tz = pz + cosf(hd) * 1.3f;
    int cx = (int)floorf(tx / CS + A->w * 0.5f), cz = (int)floorf(tz / CS + A->h * 0.5f); if (solid_at(area_x(cx) + CS * 0.5f, area_z(cz) + CS * 0.5f, 0.3f)) return 0;
    MhSlot *s = &sv.bag.s[act]; AFPlot *p = afp_at(cx, cz); char b[40];
    if (p && afp_ripe(p)) { int it = MH_CROPS[p->crop].yield_item, n = MH_CROPS[p->crop].yield_n; if (box_add(&sv.bag, it, n) == 0) { snprintf(b, sizeof b, "GOT %d %s", n, MH_ITEMS[it].name); say(b); sfx(1500, 5); p->state = P_TILLED; p->age = 0; p->watered = 0; } else say("BAG FULL"); return 1; }
    if (s->id == IT_HOE) { if (p) { say("ALREADY TILLED"); return 1; } if (nafp >= 160) { say("FIELD IS FULL"); return 1; } afp[nafp++] = (AFPlot){ (uint8_t)cx, (uint8_t)cz, P_TILLED, 0, 0, 0 }; sfx(300, 5); return 1; }
    if (s->id == IT_CAN) { if (p && !p->watered) { p->watered = 1; sfx(900, 5); } else say("NOTHING TO WATER"); return 1; }
    if (s->id && MH_ITEMS[s->id].kind == K_SEED) { if (p && p->state == P_TILLED) { p->state = P_PLANTED; p->crop = MH_ITEMS[s->id].crop; p->age = 0; p->watered = 0; box_take1(&sv.bag, act); sfx(1100, 5); } else say("TILL THE SOIL FIRST"); return 1; }
    return 0;
}
static const char *const TV_ADS[4] = { "ICW WRESTLING! Live from the Hounds Arena this Saturday. Big names, bigger slams.", "Quik Stop! Open all night, every night. Austin says: the candy bars are counted, folks.", "ICW Indie Promotion presents Shine Bright Night! Tickets at the Quik Stop counter.", "Quick Mart: the fastest checkout in the Holler. Austin is always watching." };
static const char *const MAIL_SEASON[4] = { "Dear neighbor, spring is here! Turnips grow fast. The Egg Hunt is on the 13th. - Hobbs", "Summer's hot, so water every day! The Cookout is on the 11th. - Hobbs", "Fall: pumpkins and the Holler Fair on the 16th. Grow something big! - Hobbs", "Winter's quiet. Fish, mine, visit folks. Moon Festival on the 25th! - Hobbs" };
static int spot_text(int kind)
{
    const char *t = 0, *who = 0; int day = sv.clk.day;
    switch (kind) { case 5: who = "TV"; t = TV_ADS[day & 3]; break; case 4: who = "MAILBOX"; t = MAIL_SEASON[((day - 1) / 28) & 3]; break;
        case 11: who = "WELL"; t = "A deep old well. The water is cold and sweet."; break; case 6: who = "HUTCH"; t = "Clyde's guinea pigs wheek happily at you."; break;
        case 7: who = "MILL"; t = "The old mill creaks. Wheat makes flour, corn makes pig pellets."; break; case 9: who = "BOARD"; t = "HELP WANTED. Neighbors post what they need here. Ask around town."; break;
        case 13: who = "KITCHEN"; t = "Your kitchen. Cooking will come soon!"; break; case 19: who = "FARM STAND"; t = "HOLLER FARM STAND. Saturdays 9am to 5pm. Fruit sells for half again more!"; break; }
    if (!t) return 0; strcpy(talkName, who); strncpy(talkLine, t, 95); talkLine[95] = 0; talkReq[0] = 0; talkT = 420; sfx(700, 3); return 1;
}
static int area_action(void)
{
    dbg_acalls++;
    if (vil_talk()) return 1;
    const MhArea *A = &MH_AREAS[area_i]; int cx = (int)floorf(px / CS + A->w * 0.5f), cz = (int)floorf(pz / CS + A->h * 0.5f);
    for (int i = 0; i < A->ns; i++) {
        const MhSpot *p = &A->spot[i]; int ddx = (int)p->x - cx, ddz = (int)p->y - cz; if (ddx * ddx + ddz * ddz > 5) continue;
        if (p->kind == 0 && p->arg > 0 && p->arg < MH_NSIGN) { strcpy(talkName, "SIGN"); strcpy(talkLine, MH_SIGNS[p->arg]); talkReq[0] = 0; talkT = 420; sfx(700, 3); return 1; }
        if (p->kind == 1) { fadeDir = 1; fadeT = 0; fadeNext = 1; scene = SC_FADE; return 1; }
        if (p->kind == 2) { open_view(VIEW_BIN); return 1; }
        if (p->kind == 3) { open_view(VIEW_SHOP); tab = TAB_BAG; say("WELCOME TO THE STORE"); return 1; }
        if (p->kind == 21) { open_view(VIEW_CHEST); return 1; }
        if (p->kind == 17) { int k = (p->arg + 1) & 3; say("THE MINECART RATTLES ON"); area_enter(find_area(CART_STOP[k].area), CART_STOP[k].x, CART_STOP[k].y); return 1; }
        if (p->kind == 18) { int k = (p->arg + 1) & 1; say("THE BUS PULLS AWAY"); area_enter(find_area(BUS_STOP[k].area), BUS_STOP[k].x, BUS_STOP[k].y); return 1; }
        if (p->kind == 12) { say("INTO THE MINE"); area_enter(find_area("MINE"), 9, 11); return 1; }
        if (p->kind == 8) { say("DIRT ROAD BRAWLER"); area_enter(find_area("ARCADESTAGE"), 8, 10); return 1; }
        if (spot_text(p->kind)) return 1;
        if (p->kind < 24) { say(SPOT_NAME[p->kind]); sfx(700, 3); return 1; }
    }
    if (forage_pick()) return 1;
    return area_farm_use();
}
static void dlg_after(void)
{
    if (dlg_done(&dlg)) { dlgOn = 0; dlgFlags = dlg.flags; return; }
    if (dlg_action(&dlg) == DLGA_SHOP) { dlgOn = 0; dlgFlags = dlg.flags; open_view(VIEW_SHOP); tab = TAB_BAG; }
}
static void dlg_begin(int entry) { if (dlg_start(&dlg, NR_DIALOG, entry, dlgFlags)) { dlgOn = 1; sfx(1100, 4); dlg_after(); } }
static int room_action(void)       /* A pressed inside a building: the bed, the hay, the TV, the doorway */
{
    if (loc == LOC_HOUSE) {
        if (dist2(px, pz, -3.9f, -2.2f) < 2.6f * 2.6f) { fadeDir = 1; fadeT = 0; fadeNext = 1; scene = SC_FADE; return 1; }       /* sleep: the day ends */
        if (dist2(px, pz, 1.8f, -3.4f) < 2.2f * 2.2f) { say("THE TV IS ALL STATIC"); sfx(300, 4); return 1; }
        if (dist2(px, pz, 4.2f, -2.0f) < 2.4f * 2.4f) { int dish = mh_cook(&sv.bag); if (dish) { char cb[40]; snprintf(cb, sizeof cb, "COOKED %s", MH_ITEMS[dish].name); say(cb); sfx(1100, 6); } else say("NEED FISH+WOOD, TURNIP+CARROT OR PUMPKIN+EGG"); return 1; }
        if (dist2(px, pz, 0.1f, 0.1f) < 1.9f * 1.9f) { say("THE FARM TABLE"); sfx(700, 3); return 1; }
    } else if (loc == LOC_STORE) {
        if (dist2(px, pz, 0, -1.2f) < 2.6f * 2.6f) { dlg_begin(DLG_HELLO); return 1; }
        if (dist2(px, pz, -5.0f, 1.2f) < 2.2f * 2.2f || dist2(px, pz, 5.0f, 1.2f) < 2.2f * 2.2f) { say("CRATES OF FEED AND SEED"); sfx(700, 3); return 1; }
    } else if (loc == LOC_BANK) {
        if (dist2(px, pz, 0, -1.0f) < 2.6f * 2.6f) { open_view(VIEW_BANK); tab = TAB_BAG; return 1; }
        if (dist2(px, pz, -4.0f, -3.0f) < 2.2f * 2.2f) { say("THE SAFE IS LOCKED TIGHT"); sfx(300, 4); return 1; }
    } else if (loc == LOC_BARN) {
        if (dist2(px, pz, -5.0f, -3.6f) < 2.6f * 2.6f) { if (box_add(&sv.bag, IT_HAY, 1) == 0) { say("GOT 1 HAY"); sfx(1500, 5); } else say("BAG FULL"); return 1; }
        if (dist2(px, pz, 4.9f, -3.0f) < 2.4f * 2.4f) { say("A WORKBENCH. TOOLS GO HERE LATER"); sfx(700, 3); return 1; }
    }
    return 0;
}
static void new_day(int fromPassOut)
{
    int gold = bin_sell_all(&sv.bin); sv.gold += gold; int gifts = pets_newday(&sv); int spouseEgg = love_newday(&love, &sv.chest); farm_newday(&sv.farm_plots); afp_newday(); sv.clk.day++; int bk = bank_dayend(&sv); sv.clk.min = MH_DAY_START; sv.clk.sub = 0; passedOut = fromPassOut;
    char b[40]; if (gold) snprintf(b, sizeof b, "SHIPPED %dG", gold); else snprintf(b, sizeof b, fromPassOut ? "YOU PASSED OUT" : "A NEW DAY"); if (gifts) snprintf(b, sizeof b, "%s +%d FLOWER IN CHEST", gold ? "SHIPPED" : "PIGS DUG UP", gifts); if (bk == 1) snprintf(b, sizeof b, "BANK EXTENDS 14 DAYS, +10%%"); if (spouseEgg && !gifts && bk != 1) snprintf(b, sizeof b, "EGG FROM %s IN CHEST", MH_VILS[love.spouse - 1].name); say(b); save_write();
}
static void do_action(void)
{
    if (loc >= LOC_AREA) { area_action(); return; }
    if (loc) { room_action(); return; }
    float fx = sinf(hd), fz = cosf(hd), tx = px + fx * 1.3f, tz = pz + fz * 1.3f; int ix, iz; MhSlot *s = &sv.bag.s[act];
    for (int i = 0; i < 3; i++) if (dist2(px, pz, pig[i].x, pig[i].z) < 2.2f * 2.2f) { if (s->id == IT_HAY) { int r = pet_feed(&sv, i, act); char b[40]; if (r == 1) { snprintf(b, sizeof b, "%s MUNCHES THE HAY", sv.pig[i]); sfx(1500, 6); } else snprintf(b, sizeof b, "%s IS FULL TODAY", sv.pig[i]); say(b); return; } renamePig = i; scene = SC_NAME; nameStage = 10 + i; memset(&nameBuf, 0, sizeof nameBuf); strcpy(nameBuf.s, sv.pig[i]); nameBuf.len = (int)strlen(sv.pig[i]); namePrompt = "RENAME YOUR GUINEA PIG"; sfx(1200, 5); return; }
    for (int i = 0; i < MH_NNPC; i++) if (mh_npc[i].name[0] && dist2(px, pz, mh_npc[i].x, mh_npc[i].z) < 2.4f * 2.4f) { int k = npcLine[i]++ % 3; if (!mh_npc[i].line[k][0]) k = npcLine[i] = 0; strcpy(talkName, mh_npc[i].name); strcpy(talkLine, mh_npc[i].line[k]); talkReq[0] = 0;
        for (int q = 0; q < MH_NQUEST; q++) if (mh_quest[q].giver == i && mh_quest[q].item && mh_quest[q].count && sv.quest[q] < 2) {
            int gold = 0, done = quest_talk(&sv, q, &gold);
            if (done) { strcpy(talkLine, mh_quest[q].thanks); snprintf(talkReq, sizeof talkReq, "+%d GOLD", gold); sfx(1500, 6); save_write(); }
            else { strcpy(talkLine, mh_quest[q].ask); snprintf(talkReq, sizeof talkReq, "BRING %d %s (%dG)", mh_quest[q].count, MH_ITEMS[mh_quest[q].item].name, mh_quest[q].reward); }
            break; }
        talkT = 260; sfx(800, 3); return; }
    if (dist2(px, pz, CHEST_X, CHEST_Z) < 2.6f * 2.6f) { open_view(VIEW_CHEST); return; }
    if (dist2(px, pz, BIN_X, BIN_Z) < 2.6f * 2.6f) { open_view(VIEW_BIN); return; }
    if (dist2(px, pz, BANK_X, BANK_Z) < 2.6f * 2.6f) { enter_room(LOC_BANK, BANK_X, BANK_Z + 1.4f); return; }
    if (dist2(px, pz, SHOP_X, SHOP_Z) < 3.0f * 3.0f) { enter_room(LOC_STORE, SHOP_X, SHOP_Z + 1.6f); return; }
    if (dist2(px, pz, DOOR_X, DOOR_Z - 1.5f) < 2.6f * 2.6f) { enter_room(LOC_HOUSE, DOOR_X, DOOR_Z + 1.2f); return; }
    if (dist2(px, pz, 17.0f, -3.4f) < 2.4f * 2.4f) { enter_room(LOC_BARN, 17.0f, -3.6f); return; }
    if (sv.bag.s[act].id == IT_ROD) {
        float fx = px + sinf(hd) * 2.0f, fz = pz + cosf(hd) * 2.0f, ddx = fx - POND_X, ddz = fz - POND_Z;
        if (ddx * ddx + ddz * ddz < (POND_R + 1.5f) * (POND_R + 1.5f)) { int it = mh_fish_roll(rand() % 100); if (!it) { say("NO BITE"); sfx(500, 4); } else if (box_add(&sv.bag, it, 1) == 0) { char b[40]; snprintf(b, sizeof b, "CAUGHT %s", MH_ITEMS[it].name); say(b); sfx(1500, 5); } else say("BAG FULL"); }
        else say("FACE THE POND"); return;
    }
    if (plot_at(tx, tz, &ix, &iz)) {
        MhPlot *p = &sv.farm_plots.p[iz * MH_PW + ix]; int it, n;
        if (farm_harvest(&sv.farm_plots, ix, iz, &it, &n)) { if (box_add(&sv.bag, it, n) == 0) { char b[40]; snprintf(b, sizeof b, "GOT %d %s", n, MH_ITEMS[it].name); say(b); sfx(1500, 5); } else { say("BAG FULL"); p->state = P_PLANTED; p->crop = (u8)(it == IT_TURNIP ? 1 : it == IT_PUMPKIN ? 2 : 3); p->age = MH_CROPS[p->crop].days; sfx(200, 6); } return; }
        if (s->id == IT_HOE) { if (farm_till(&sv.farm_plots, ix, iz)) sfx(300, 5); else say("ALREADY TILLED"); return; }
        if (s->id == IT_CAN) { if (farm_water(&sv.farm_plots, ix, iz)) sfx(900, 5); else say("NOTHING TO WATER"); return; }
        if (s->id && MH_ITEMS[s->id].kind == K_SEED) { if (farm_plant(&sv.farm_plots, ix, iz, s->id)) { box_take1(&sv.bag, act); sfx(1100, 5); } else say("TILL THE SOIL FIRST"); return; }
        say("PICK A TOOL IN THE BAG"); return;
    }
}

// ---------------------------------------------------------------- 3D drawing: every vertex is an integer in 1/256 m (the DS vertex range is +-8 after the 1/16 scale)
static int lightf = 32;
static u16 shade(u16 c, int f) { int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5; return RGB15(r, g, b) | BIT(15); }
static int M(float m) { return (int)(m * 256.0f); }
static const u8 LVL[6] = { 32, 27, 22, 29, 24, 14 };
static const u8 FCE[6][4][3] = { { { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 } }, { { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } }, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } },
    { { 1, 0, 1 }, { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 } }, { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 0 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } } };
static void ibox(int x0, int y0, int z0, int x1, int y1, int z1, u16 col)
{
    int X[2] = { x0, x1 }, Y[2] = { y0, y1 }, Z[2] = { z0, z1 };
    for (int f = 0; f < 6; f++) { glColor(shade(col, LVL[f] * lightf / 32)); for (int v = 0; v < 4; v++) glVertex3v16(X[FCE[f][v][0]], Y[FCE[f][v][1]], Z[FCE[f][v][2]]); }
}
static void fbox(float x0, float y0, float z0, float x1, float y1, float z1, u16 col) { ibox(M(x0), M(y0), M(z0), M(x1), M(y1), M(z1), col); }
static void ground_quad(float x0, float z0, float x1, float z1, float y, u16 col) { glColor(shade(col, lightf)); glVertex3v16(M(x0), M(y), M(z0)); glVertex3v16(M(x0), M(y), M(z1)); glVertex3v16(M(x1), M(y), M(z1)); glVertex3v16(M(x1), M(y), M(z0)); }
static void sky_color(int *r, int *g, int *b)
{
    int d = lightf; *r = 2 + (12 * d >> 5); *g = 3 + (20 * d >> 5); *b = 8 + (23 * d >> 5);
    int m = sv.clk.min; if ((m > 17 * 60 && m < 20 * 60) || (m > 5 * 60 && m < 8 * 60)) { *r += 9; *g += 2; }   // golden hour
}
static void draw_person(float x, float z, float ang, int anim, u16 shirt, u16 pants, int tool)
{
    glPushMatrix(); glTranslate3f32(M(x), 0, M(z)); glRotateYi((int)(ang * 32768.0f / 6.2831853f));
    float sw = sinf(anim * 0.35f) * 0.25f;
    fbox(-0.30f, 0.0f, -0.12f + sw, -0.06f, 0.75f, 0.12f + sw, pants); fbox(0.06f, 0.0f, -0.12f - sw, 0.30f, 0.75f, 0.12f - sw, pants);
    fbox(-0.34f, 0.75f, -0.18f, 0.34f, 1.40f, 0.18f, shirt); fbox(-0.50f, 0.80f, -0.12f - sw * 0.5f, -0.34f, 1.35f, 0.12f - sw * 0.5f, shirt); fbox(0.34f, 0.80f, -0.12f + sw * 0.5f, 0.50f, 1.35f, 0.12f + sw * 0.5f, shirt);
    fbox(-0.26f, 1.40f, -0.24f, 0.26f, 1.90f, 0.24f, COL(27, 21, 16)); fbox(-0.28f, 1.78f, -0.26f, 0.28f, 2.0f, 0.26f, COL(6, 6, 10)); fbox(-0.20f, 1.56f, 0.24f, -0.08f, 1.68f, 0.26f, COL(1, 1, 2)); fbox(0.08f, 1.56f, 0.24f, 0.20f, 1.68f, 0.26f, COL(1, 1, 2));
    if (tool) fbox(0.42f, 0.9f, 0.18f, 0.5f, 1.5f, 0.9f, MH_ITEMS[tool].col);
    glPopMatrix(1);
}
static void draw_pig(int i)
{
    static const u16 FUR[3] = { RGB5(28, 20, 10), RGB5(14, 9, 5), RGB5(30, 28, 26) };
    glPushMatrix(); glTranslate3f32(M(pig[i].x), 0, M(pig[i].z)); glRotateYi((int)(pig[i].hd * 32768.0f / 6.2831853f));
    float hop = pig[i].wait ? 0.0f : fabsf(sinf(frames * 0.5f + i)) * 0.08f;
    fbox(-0.22f, hop, -0.32f, 0.22f, 0.36f + hop, 0.28f, FUR[i]); fbox(-0.18f, hop + 0.04f, 0.28f, 0.18f, 0.32f + hop, 0.48f, FUR[i]); fbox(-0.07f, hop + 0.14f, 0.48f, 0.07f, 0.22f + hop, 0.52f, COL(2, 1, 1));
    fbox(-0.19f, 0.30f + hop, 0.30f, -0.12f, 0.38f + hop, 0.36f, COL(2, 2, 2)); fbox(0.12f, 0.30f + hop, 0.30f, 0.19f, 0.38f + hop, 0.36f, COL(2, 2, 2));
    if (sv.pet[i].fed) fbox(-0.07f, 0.55f + hop, -0.07f, 0.07f, 0.69f + hop, 0.07f, COL(31, 6, 12));   // a red heart over a fed pig
    glPopMatrix(1);
}
static float w_camx, w_camz, w_fx, w_fz;
// Skip a ground-level box that is farther than 30 m from the player or outside the view cone.
static int w_cull(float x0, float z0, float x1, float z1, float margin)
{
    float nx = px < x0 ? x0 : px > x1 ? x1 : px, nz = pz < z0 ? z0 : pz > z1 ? z1 : pz;
    float dpx = nx - px, dpz = nz - pz;
    if (dpx * dpx + dpz * dpz > 30.0f * 30.0f) return 1;
    float dx = (x0 + x1) * 0.5f - w_camx, dz = (z0 + z1) * 0.5f - w_camz;
    float hw = (x1 - x0) * 0.5f, hd = (z1 - z0) * 0.5f, rad = (hw > hd ? hw : hd) + margin;
    float fwd = dx * w_fx + dz * w_fz;
    if (fwd < -rad) return 1;
    float lat = dz * w_fx - dx * w_fz; if (lat < 0) lat = -lat;
    return lat > (fwd > 0 ? fwd * 0.70f : 0.0f) + rad + 2.0f;
}
static void draw_world(float ex, float ey, float ez, float tx, float ty, float tz)
{
    int sr, sg, sb; sky_color(&sr, &sg, &sb); glClearColor(sr > 31 ? 31 : sr, sg > 31 ? 31 : sg, sb > 31 ? 31 : sb, 31); glClearPolyID(63); glClearDepth(0x7FFF);
    w_camx = ex; w_camz = ez;
    { float fdx = tx - ex, fdz = tz - ez, fl = sqrtf(fdx * fdx + fdz * fdz);
      w_fx = fl > 0.001f ? fdx / fl : 0.0f; w_fz = fl > 0.001f ? fdz / fl : 1.0f; }
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(62, 256.0f / 192.0f, 0.02f, 8.0f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); gluLookAt(ex / 16, ey / 16, ez / 16, tx / 16, ty / 16, tz / 16, 0, 1, 0);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    if (loc == LOC_AREA) for (int i = 0; i < nafp; i++) { const AFPlot *p = &afp[i]; float x0 = area_x(p->x) + 0.1f, z0 = area_z(p->z) + 0.1f; if (dist2(px, pz, x0, z0) < 30 * 30) ground_quad(x0, z0, x0 + CS - 0.2f, z0 + CS - 0.2f, 0.08f, p->watered ? COL(2, 1, 0) : COL(6, 3, 1)); }
    if (loc >= LOC_AREA) { const MhArea *A = &MH_AREAS[area_i]; for (int i = 0; i < A->ng; i++) { const MhGq *g = &A->g[i]; float x0 = area_x(g->x), z0 = area_z(g->z), x1 = area_x(g->x + g->w), z1 = area_z(g->z + g->d);
            float nx = px < x0 ? x0 : px > x1 ? x1 : px, nz = pz < z0 ? z0 : pz > z1 ? z1 : pz; if ((nx - px) * (nx - px) + (nz - pz) * (nz - pz) > 30.0f * 30.0f) continue; ground_quad(x0, z0, x1, z1, 0.0f, g->col & 0x7fff); } }
    else if (loc) ground_quad(rb_x0 - 0.3f, rb_z0 - 0.3f, rb_x1 + 0.3f, rb_z1 + 0.3f, 0.0f, room_floor);
    if (!loc) {
    ground_quad(-34, -26, 34, 26, -0.30f, COL(8, 18, 6));
    ground_quad(-8.3f, 4.7f, 8.3f, 17.3f, -0.15f, COL(10, 7, 4));                       // the field's border of dirt
    for (int j = 0; j < MH_PH; j++) for (int i = 0; i < MH_PW; i++) {
        const MhPlot *p = &sv.farm_plots.p[j * MH_PW + i]; float cx = -7.0f + i * 2.0f, cz = 6.0f + j * 2.0f; u16 c = p->state == P_GRASS ? COL(9, 20, 6) : (p->watered ? COL(2, 1, 0) : COL(6, 3, 1));
        ground_quad(cx - 0.9f, cz - 0.9f, cx + 0.9f, cz + 0.9f, 0.0f, c);
    }
    {   float pdx[16], pdz[16]; for (int k = 0; k < 16; k++) { pdx[k] = POND_X + cosf(k * 0.3927f) * POND_R; pdz[k] = POND_Z + sinf(k * 0.3927f) * POND_R; }       // pond: 8 quads fanned from the centre
        glColor(shade(COL(5, 14, 27), lightf)); for (int k = 0; k < 16; k += 2) { glVertex3v16(M(POND_X), M(-0.05f), M(POND_Z)); glVertex3v16(M(pdx[k]), M(-0.05f), M(pdz[k])); glVertex3v16(M(pdx[k + 1]), M(-0.05f), M(pdz[k + 1])); glVertex3v16(M(pdx[(k + 2) & 15]), M(-0.05f), M(pdz[(k + 2) & 15])); } }
    }
    for (int i = 0; i < nbx; i++) {
        if (loc >= LOC_AREA && bx[i].y1 <= 0.05f) continue;
        if (loc && loc < LOC_AREA && bx[i].z0 >= rb_z1 - 0.01f) continue;
        if (w_cull(bx[i].x0, bx[i].z0, bx[i].x1, bx[i].z1, 0.5f)) continue;
        fbox(bx[i].x0, bx[i].y0, bx[i].z0, bx[i].x1, bx[i].y1, bx[i].z1, bx[i].col);
    }
    if (!loc) {
    for (int j = 0; j < MH_PH; j++) for (int i = 0; i < MH_PW; i++) {        // crops grow as boxes
        const MhPlot *p = &sv.farm_plots.p[j * MH_PW + i]; if (p->state != P_PLANTED) continue; float cx = -7.0f + i * 2.0f, cz = 6.0f + j * 2.0f; int dd = MH_CROPS[p->crop].days; float g = 0.15f + 0.85f * p->age / (dd ? dd : 1);
        if (w_cull(cx - 0.45f, cz - 0.45f, cx + 0.45f, cz + 0.45f, 0.5f)) continue;
        u16 c = p->age >= dd ? MH_CROPS[p->crop].col : COL(6, 20, 5); fbox(cx - 0.45f * g, 0.0f, cz - 0.45f * g, cx + 0.45f * g, 0.2f + 0.7f * g, cz + 0.45f * g, c);
    }
    {   float a = frames * 0.03f, cs = cosf(a), sn = sinf(a), bz = -15.4f;        // windmill blades: four crossed slats turning on the front of the tower
        for (int k = 0; k < 4; k++) { float aa = a + k * 1.5708f, dx = cosf(aa), dy = sinf(aa); float x1 = dx * 5.5f, y1 = 7.5f + dy * 5.5f, wx = -dy * 0.5f, wy = dx * 0.5f;
            glColor(shade(COL(27, 25, 20), lightf)); glVertex3v16(M(wx), M(7.5f + wy), M(bz)); glVertex3v16(M(x1 + wx), M(y1 + wy), M(bz)); glVertex3v16(M(x1 - wx), M(y1 - wy), M(bz)); glVertex3v16(M(-wx), M(7.5f - wy), M(bz)); } (void)cs; (void)sn; }
    }
    glEnd();
    glBegin(GL_QUADS);
    if (!loc) for (int i = 0; i < 3; i++) if (!w_cull(pig[i].x - 0.5f, pig[i].z - 0.5f, pig[i].x + 0.5f, pig[i].z + 0.6f, 0.5f)) draw_pig(i);
    if (!loc && !w_cull(SHOP_X - 0.5f, SHOP_Z - 1.9f, SHOP_X + 0.5f, SHOP_Z - 0.9f, 0.5f)) draw_person(SHOP_X, SHOP_Z - 1.4f, 0, 0, COL(26, 8, 8), COL(8, 8, 12), 0);
    if (loc == LOC_STORE) draw_person(0, -3.1f, 0, 0, COL(26, 8, 8), COL(8, 8, 12), 0);
    if (loc == LOC_BANK) draw_person(0, -3.1f, 0, 0, COL(8, 10, 22), COL(8, 8, 12), 0);
    if (loc >= LOC_AREA && forage_ok(area_i)) { if (forageDay[area_i] != sv.clk.day) { forageDay[area_i] = sv.clk.day; forageMask[area_i] = 0; } const MhArea *A = &MH_AREAS[area_i];
        for (int k = 0; k < 6; k++) { int cx, cz; if ((forageMask[area_i] >> k) & 1 || !forage_cell(area_i, k, &cx, &cz)) continue; float fx = (cx + 0.5f - A->w * 0.5f) * CS, fz = (cz + 0.5f - A->h * 0.5f) * CS;
            if (!w_cull(fx - 0.25f, fz - 0.25f, fx + 0.25f, fz + 0.25f, 0.4f)) fbox(fx - 0.25f, 0.0f, fz - 0.25f, fx + 0.25f, 0.5f, fz + 0.25f, COL(28, 10, 24)); } }
    if (loc == LOC_AREA) for (int i = 0; i < nafp; i++) { const AFPlot *p = &afp[i]; if (p->state != P_PLANTED) continue; float cx = area_x(p->x) + CS * 0.5f, cz = area_z(p->z) + CS * 0.5f; if (w_cull(cx - 0.4f, cz - 0.4f, cx + 0.4f, cz + 0.4f, 0.4f)) continue;
        int dd = MH_CROPS[p->crop].days; float g = 0.15f + 0.85f * p->age / (dd ? dd : 1); u16 c = p->age >= dd ? MH_CROPS[p->crop].col : COL(6, 20, 5); fbox(cx - 0.4f * g, 0.0f, cz - 0.4f * g, cx + 0.4f * g, 0.2f + 0.6f * g, cz + 0.4f * g, c); }
    if (loc >= LOC_AREA) for (int i = 0; i < MH_NVIL; i++) if (vArea[i] == area_i + 1 && !w_cull(vilx[i] - 0.5f, vilz[i] - 0.5f, vilx[i] + 0.5f, vilz[i] + 0.5f, 0.5f)) { draw_person(vilx[i], vilz[i], atan2f(px - vilx[i], pz - vilz[i]), 0, MH_VILS[i].shirt & 0x7fff, MH_VILS[i].pants & 0x7fff, 0);
        { int hh = love_hearts(&love, i); if (hh >= 1) { float hop = 0.05f * sinf(frames * 0.15f + i); u16 hc = love.spouse == i + 1 ? COL(31, 25, 4) : hh >= 8 ? COL(31, 6, 12) : COL(26, 12, 18); fbox(vilx[i] - 0.09f, 2.25f + hop, vilz[i] - 0.05f, vilx[i] + 0.09f, 2.37f + hop, vilz[i] + 0.05f, hc); if (hh >= 5) fbox(vilx[i] - 0.05f, 2.37f + hop, vilz[i] - 0.05f, vilx[i] + 0.05f, 2.43f + hop, vilz[i] + 0.05f, hc); } } }
    if (!loc) for (int i = 0; i < MH_NNPC; i++) if (mh_npc[i].name[0] && !w_cull(mh_npc[i].x - 0.5f, mh_npc[i].z - 0.5f, mh_npc[i].x + 0.5f, mh_npc[i].z + 0.5f, 0.5f)) draw_person(mh_npc[i].x, mh_npc[i].z, atan2f(px - mh_npc[i].x, pz - mh_npc[i].z), 0, mh_npc[i].shirt & 0x7fff, mh_npc[i].pants & 0x7fff, 0);
    draw_person(px, pz, hd, walkAnim, COL(8, 14, 26), COL(5, 6, 12), sv.bag.s[act].id && MH_ITEMS[sv.bag.s[act].id].kind == K_TOOL ? sv.bag.s[act].id : 0);
    glEnd(); glFlush(0);
}

// ---------------------------------------------------------------- stylus screen
static const int GX = 4, GY = 30, SW_ = 28, SH_ = 24;
static void slot_xy(int box, int i, int *x, int *y) { *x = GX + (i % 8) * SW_; *y = (box == 0 ? GY : 116) + (i / 8) * SH_; }
static void draw_item(int x, int y, const MhSlot *s)
{
    if (!s->id) return; const MhItem *it = &MH_ITEMS[s->id]; rect(x + 4, y + 3, 18, 14, it->col | BIT(15)); frame(x + 4, y + 3, 18, 14, COL(2, 2, 3)); text(x + 5, y + 6, it->code, COL(31, 31, 31));
    if (s->n > 1) { char b[4]; snprintf(b, sizeof b, "%d", s->n); text(x + (s->n > 9 ? 12 : 18), y + 15, b, COL(31, 31, 8)); }
}
static void draw_box(int box, MhBox *b, int selected)
{
    for (int i = 0; i < MH_SLOTS; i++) { int x, y; slot_xy(box, i, &x, &y); rect(x, y, SW_ - 1, SH_ - 1, COL(5, 6, 9)); frame(x, y, SW_ - 1, SH_ - 1, i == selected ? COL(31, 28, 6) : COL(10, 11, 15)); if (!(dragOn && dragFrom == i && dragBox == box)) draw_item(x, y, &b->s[i]); }
}
static MhBox *view_box(void) { return view == VIEW_CHEST ? &sv.chest : view == VIEW_BIN ? &sv.bin : 0; }
static const char *WORLD_NAMES[] = { "", "", "" };
static void map_xy(float x, float z, int *sx, int *sy) { *sx = 128 + (int)(x * 4.0f); *sy = 110 + (int)(z * 4.0f); }
static void draw_map(void)
{
    rect(0, 30, 256, 162, COL(8, 18, 6)); int x0, y0, x1, y1;
    map_xy(-30, -3.6f, &x0, &y0); map_xy(30, -1.4f, &x1, &y1); rect(0, y0, 256, y1 - y0, COL(16, 15, 12));
    map_xy(POND_X, POND_Z, &x0, &y0); disc(x0, y0, (int)(POND_R * 4), COL(5, 14, 27));
    for (int i = 0; i < nbx; i++) { if (bx[i].y1 < 0.1f || (bx[i].y1 > 2.1f && bx[i].y1 < 5.2f && bx[i].y0 > 0.1f)) continue; int sx0, sy0, sx1, sy1; map_xy(bx[i].x0, bx[i].z0, &sx0, &sy0); map_xy(bx[i].x1, bx[i].z1, &sx1, &sy1);
        if (bx[i].y0 > 1.0f && bx[i].y1 > 2.0f && bx[i].y0 > 2.0f) continue; u16 c = bx[i].col; if (sx1 - sx0 < 1) sx1 = sx0 + 1; if (sy1 - sy0 < 1) sy1 = sy0 + 1; rect(sx0, sy0, sx1 - sx0, sy1 - sy0, c); }
    for (int j = 0; j < MH_PH; j++) for (int i = 0; i < MH_PW; i++) { const MhPlot *p = &sv.farm_plots.p[j * MH_PW + i]; int sx, sy; map_xy(-8.0f + i * 2.0f, 5.0f + j * 2.0f, &sx, &sy);
        u16 c = p->state == P_GRASS ? COL(9, 20, 6) : p->watered ? COL(6, 4, 2) : COL(13, 9, 5); rect(sx + 1, sy + 1, 6, 6, c); if (p->state == P_PLANTED) rect(sx + 2, sy + 2, 4, 4, farm_ripe(p) ? MH_CROPS[p->crop].col : COL(6, 20, 5)); }
    for (int i = 0; i < 3; i++) { int sx, sy; map_xy(pig[i].x, pig[i].z, &sx, &sy); disc(sx, sy, 2, COL(28, 22, 12)); }
    { int sx, sy; map_xy(CHEST_X, CHEST_Z, &sx, &sy); rect(sx - 2, sy - 2, 5, 5, COL(31, 24, 6)); text(sx - 4, sy + 4, "CH", COL(31, 31, 31)); map_xy(BIN_X, BIN_Z, &sx, &sy); text(sx - 4, sy + 4, "BIN", COL(24, 28, 31)); map_xy(SHOP_X, SHOP_Z, &sx, &sy); text(sx - 8, sy - 12, "SHOP", COL(31, 26, 8)); map_xy(BANK_X, BANK_Z, &sx, &sy); text(sx - 8, sy - 12, "BANK", COL(24, 28, 31)); }
    for (int i = 0; i < MH_PINS; i++) if (sv.pins[i].on) { static const u16 PC[4] = { RGB5(31, 4, 4), RGB5(31, 28, 4), RGB5(4, 28, 31), RGB5(30, 6, 28) }; int sx = sv.pins[i].x, sy = sv.pins[i].y; rect(sx, sy - 7, 1, 8, COL(31, 31, 31)); rect(sx + 1, sy - 7, 5, 4, PC[sv.pins[i].col] | BIT(15)); }
    { int sx, sy; map_xy(px, pz, &sx, &sy); if ((frames >> 3) & 1) disc(sx, sy, 3, COL(31, 31, 31)); disc(sx, sy, 2, COL(31, 4, 4)); int hx = sx + (int)(sinf(hd) * 7), hy = sy + (int)(cosf(hd) * 7); rect(hx, hy, 2, 2, COL(31, 31, 31)); }
    text(4, 34, "AERIAL MAP", COL(31, 31, 31)); if (mh_debt0) { char lb[40]; if (sv.debt) snprintf(lb, sizeof lb, "LOAN %dG  DUE DAY %d", sv.debt, bank_deadline(&sv)); else snprintf(lb, sizeof lb, "LOAN PAID"); text(4, 46, lb, sv.debt ? COL(31, 22, 8) : COL(10, 31, 12)); } text(4, 182, "TAP: PIN / REMOVE PIN", COL(28, 28, 31)); (void)WORLD_NAMES;
}
static void draw_bag(void)
{
    rect(0, 30, 256, 162, COL(3, 4, 7)); draw_box(0, &sv.bag, act);
    rect(232, GY, 22, 36, COL(14, 4, 4)); frame(232, GY, 22, 36, COL(26, 8, 8)); text(235, GY + 6, "BIN", COL(31, 28, 28)); text(237, GY + 20, "X", COL(31, 8, 8));       // trash
    MhBox *vb = view_box(); int showS = 0;
    if (vb) { draw_box(1, vb, -1); text(4, 104, view == VIEW_CHEST ? "CHEST" : "SHIPPING BIN: PAID AT BED", COL(31, 28, 8)); rect(232, 116, 22, 22, COL(4, 12, 6)); frame(232, 116, 22, 22, COL(8, 26, 12)); text(237, 123, "OK", COL(20, 31, 20)); showS = 1; }
    else if (view == VIEW_BANK) {
        char b[48]; text(4, 104, "HOLLER SAVINGS BANK", COL(31, 28, 8)); rect(232, 116, 22, 22, COL(4, 12, 6)); frame(232, 116, 22, 22, COL(8, 26, 12)); text(237, 123, "OK", COL(20, 31, 20));
        if (!mh_debt0) text(4, 120, "NO LOAN. FARM IN PEACE.", COL(24, 28, 24));
        else if (!sv.debt) { text(4, 120, "LOAN PAID IN FULL.", COL(10, 31, 12)); text(4, 134, "THE LAND IS YOURS.", COL(10, 31, 12)); }
        else { snprintf(b, sizeof b, "YOU OWE %dG", sv.debt); text(4, 118, b, COL(31, 24, 8)); snprintf(b, sizeof b, "DUE DAY %d  TODAY DAY %d", bank_deadline(&sv), sv.clk.day); text(4, 130, b, COL(31, 31, 31));
            if (sv.ext) text(4, 176, "LAST EXTENSION: NO MORE AFTER THIS", COL(31, 12, 8)); else text(4, 176, "MISS IT: +10% AND 14 MORE DAYS", COL(24, 24, 28));
            static const char *const LBL[4] = { "PAY 50", "PAY 100", "PAY 500", "PAY ALL" };
            for (int i = 0; i < 4; i++) { int x = 4 + i * 62; rect(x, 148, 58, 24, sv.gold ? COL(6, 14, 9) : COL(8, 6, 6)); frame(x, 148, 58, 24, COL(12, 22, 14)); textc(x + 29, 156, LBL[i], COL(31, 31, 31)); } }
    }
    else if (view == VIEW_SHOP) {
        text(4, 104, "GENERAL STORE: TAP TO BUY", COL(31, 28, 8)); rect(232, 116, 22, 22, COL(4, 12, 6)); frame(232, 116, 22, 22, COL(8, 26, 12)); text(237, 123, "OK", COL(20, 31, 20));
        for (int r = 0; r < 4; r++) { int it = MH_SHOP[r]; int y = 118 + r * 17; rect(4, y, 224, 15, sv.gold >= MH_ITEMS[it].buy ? COL(6, 12, 8) : COL(8, 6, 6)); frame(4, y, 224, 15, COL(12, 18, 14));
            char b[48]; snprintf(b, sizeof b, "%s", MH_ITEMS[it].name); text(8, y + 4, b, COL(31, 31, 31)); snprintf(b, sizeof b, "%dG  OWN %d", MH_ITEMS[it].buy, box_count(&sv.bag, it)); text(224 - 8 * (int)strlen(b), y + 4, b, COL(31, 28, 6)); }
    }
    else { text(4, 108, "TAP A SLOT TO PICK IT.", COL(24, 24, 28)); text(4, 120, "DRAG TO MOVE OR TRASH IT.", COL(24, 24, 28)); text(4, 132, "A: USE TOOL / OPEN CHEST", COL(24, 24, 28)); text(4, 144, "B: NEXT ITEM  X: MAP", COL(24, 24, 28)); text(4, 156, "L R: TURN CAMERA  Y: RUN", COL(24, 24, 28)); text(4, 168, "START: SAVE  HAY: FEED PIG", COL(24, 24, 28));
        for (int i = 0; i < 3; i++) { int bx0 = 4 + i * 84; rect(bx0, 180, 80, 10, COL(5, 6, 9)); rect(bx0, 180, sv.pet[i].love * 80 / 255, 10, sv.pet[i].fed ? COL(10, 26, 10) : COL(26, 10, 14)); frame(bx0, 180, 80, 10, COL(12, 12, 16)); char n4[5]; strncpy(n4, sv.pig[i], 4); n4[4] = 0; text(bx0 + 3, 182, n4, COL(31, 31, 31)); } }
    const MhSlot *s = &sv.bag.s[act]; char b[64]; if (s->id) snprintf(b, sizeof b, "%s X%d  %dG", MH_ITEMS[s->id].name, s->n, MH_ITEMS[s->id].sell); else snprintf(b, sizeof b, "EMPTY HANDS"); text(4, 90, b, COL(31, 31, 31)); (void)showS;
    if (dragOn) { const MhSlot *d = dragBox == 0 ? &sv.bag.s[dragFrom] : (view_box() ? &view_box()->s[dragFrom] : 0); if (d) draw_item(dragX - 14, dragY - 12, d); }
}
static Hud hudm; static int hud_ready;      // the top bar is drawn by nrhud.h from hud/hud.json (compiled to hud_gen.h)
static u16 hud_c(unsigned short c) { return COL(c >> 11, (c >> 5 & 63) >> 1, c & 31); }
static void hud_rf(void *u, int x, int y, int w, int h, unsigned short c) { (void)u; rect(x, y, w, h, hud_c(c)); }
static void hud_tf(void *u, int x, int y, const char *s, unsigned short c) { (void)u; text(x, y, s, hud_c(c)); }
static int hud_get(void *u, int src) { (void)u; return src == 0 ? sv.clk.day : src == 1 ? sv.gold : sv.clk.min; }
static void draw_header(void)
{
    rect(0, 0, 256, 30, COL(5, 6, 12)); if (!hud_ready) { hud_init(&hudm, HUD_DS, hud_rf, hud_tf, 0); hud_ready = 1; } hud_draw_layout(&hudm, NR_HUD, NR_HUD_N, hud_get, 0);   // the top bar is the studio's HUD layout (hud/hud.json)
    rect(4, 14, 60, 13, tab == TAB_MAP ? COL(8, 20, 10) : COL(6, 8, 14)); frame(4, 14, 60, 13, COL(14, 18, 24)); text(18, 17, "MAP", COL(31, 31, 31));
    rect(68, 14, 60, 13, tab == TAB_BAG ? COL(8, 20, 10) : COL(6, 8, 14)); frame(68, 14, 60, 13, COL(14, 18, 24)); text(84, 17, "BAG", COL(31, 31, 31));
    if (msgT > 0) { int w = (int)strlen(msg) * 8 + 8; if (w < 120) w = 120; if (w > 248) w = 248; rect(252 - w, 14, w, 13, COL(10, 4, 4)); textc(252 - w / 2, 17, msg, COL(31, 28, 20)); }
    if (dlgOn) {   // a branching talk: speaker, the line in up to three rows, then the choices as stylus buttons
        rect(4, 96, 248, 92, COL(4, 6, 12)); frame(4, 96, 248, 92, COL(28, 24, 8)); text(10, 100, dlg_who(&dlg), COL(31, 26, 6));
        const char *tp = dlg_text(&dlg); for (int ln = 0; ln < 3 && *tp; ln++) { int len = (int)strlen(tp), cut = len; if (len > 28) { cut = 28; while (cut > 12 && tp[cut] != ' ') cut--; } char a[37]; memcpy(a, tp, cut); a[cut] = 0; text(10, 110 + ln * 10, a, COL(31, 31, 31)); tp += cut; if (*tp == ' ') tp++; }
        int n = dlg_nchoices(&dlg); for (int i = 0; i < n; i++) { rect(8, 146 + i * 14, 240, 13, COL(8, 14, 24)); frame(8, 146 + i * 14, 240, 13, COL(18, 22, 30)); text(14, 149 + i * 14, dlg_choice(&dlg, i), COL(28, 31, 20)); }
        if (!n) text(150, 176, "A OR TAP", COL(18, 22, 31)); }
    else
    if (talkT > 0) {   // a speech box over the bottom of the stylus screen: speaker, then the line wrapped at 28 characters
        int by = (view == VIEW_BANK) ? 32 : 142; rect(4, by, 248, 46, COL(4, 6, 12)); frame(4, by, 248, 46, COL(28, 24, 8)); text(10, by + 4, talkName, COL(31, 26, 6));
        const char *tp = talkLine; int ty0 = by + 14 - (talkReq[0] ? 0 : 0);
        for (int ln = 0; ln < 3 && *tp; ln++) { int len = (int)strlen(tp), cut = len; if (len > 28) { cut = 28; while (cut > 12 && tp[cut] != ' ') cut--; } char a[37]; memcpy(a, tp, cut); a[cut] = 0; if (!(talkReq[0] && ln == 2)) text(10, ty0 + ln * 10, a, COL(31, 31, 31)); tp += cut; if (*tp == ' ') tp++; }
        if (talkReq[0]) text(10, by + 36, talkReq, COL(8, 31, 12)); }
}
static void draw_keyboard(void)
{
    rect(0, 0, 256, 192, COL(4, 5, 10)); textc(128, 8, namePrompt, COL(31, 31, 31));
    rect(24, 24, 208, 22, COL(1, 1, 3)); frame(24, 24, 208, 22, COL(24, 24, 28)); text(30, 31, nameBuf.s, COL(31, 31, 20)); if ((frames >> 4) & 1) rect(30 + nameBuf.len * 8, 42, 8, 2, COL(31, 31, 20));
    for (int r = 0; r < 4; r++) for (int c = 0; MH_KB_ROWS[r][c]; c++) { int x = 8 + c * 24, y = 54 + r * 24; char ch = MH_KB_ROWS[r][c]; char s[2] = { (char)((ch >= 'A' && ch <= 'Z' && !(nameBuf.shift || nameBuf.len == 0 || nameBuf.s[nameBuf.len - 1] == ' ')) ? ch + 32 : ch), 0 };
        rect(x, y, 22, 22, COL(8, 10, 16)); frame(x, y, 22, 22, COL(16, 18, 26)); text(x + 7, y + 7, s, COL(31, 31, 31)); }
    rect(8, 150, 54, 22, nameBuf.shift ? COL(18, 18, 6) : COL(8, 10, 16)); frame(8, 150, 54, 22, COL(16, 18, 26)); text(15, 157, "SHIFT", COL(31, 31, 31));
    rect(66, 150, 100, 22, COL(8, 10, 16)); frame(66, 150, 100, 22, COL(16, 18, 26)); textc(116, 157, "SPACE", COL(31, 31, 31));
    rect(170, 150, 38, 22, COL(14, 6, 6)); frame(170, 150, 38, 22, COL(26, 12, 12)); text(176, 157, "DEL", COL(31, 28, 28));
    rect(212, 150, 36, 22, COL(4, 14, 6)); frame(212, 150, 36, 22, COL(10, 28, 14)); text(222, 157, "OK", COL(20, 31, 20));
}
static int keyboard_touch(int x, int y)       // -> KB_* / ASCII / 0
{
    for (int r = 0; r < 4; r++) for (int c = 0; MH_KB_ROWS[r][c]; c++) if (hit(x, y, 8 + c * 24, 54 + r * 24, 22, 22)) return MH_KB_ROWS[r][c];
    if (hit(x, y, 8, 150, 54, 22)) return KB_SHIFT; if (hit(x, y, 66, 150, 100, 22)) return KB_SPACE; if (hit(x, y, 170, 150, 38, 22)) return KB_BACK; if (hit(x, y, 212, 150, 36, 22)) return KB_OK; return 0;
}

// ---------------------------------------------------------------- scenes
static const char *const STAGE_PROMPT[] = { "WHAT IS YOUR NAME?", "NAME YOUR FARM", "NAME YOUR FIRST GUINEA PIG", "NAME YOUR SECOND GUINEA PIG", "NAME YOUR THIRD GUINEA PIG" };
static void start_naming(void) { scene = SC_NAME; nameStage = 0; paused = 0; memset(&nameBuf, 0, sizeof nameBuf); namePrompt = STAGE_PROMPT[0]; }
static void start_play(void) { scene = sv.ending == 2 ? SC_END : SC_PLAY; tab = TAB_BAG; view = VIEW_NONE; cam = 0.0f; hd = 0; paused = 0; save_write(); }
static void title_pick(int i)
{
    if (i < 0 || i >= MH_SAVE_SLOTS) i = 0;
    if (slotOk[i] && slot_load(i)) { start_play(); sfx(1100, 5); }
    else { slot_new(i); start_naming(); sfx(1100, 5); }
}
static void name_done(void)
{
    if (nameStage >= 10) { strcpy(sv.pig[renamePig], nameBuf.s); scene = SC_PLAY; sfx(1400, 5); save_write(); return; }
    if (nameStage == 0) strcpy(sv.player, nameBuf.s); else if (nameStage == 1) strcpy(sv.farm, nameBuf.s); else strcpy(sv.pig[nameStage - 2], nameBuf.s);
    nameStage++; memset(&nameBuf, 0, sizeof nameBuf); sfx(1300, 5);
    if (nameStage >= 5) { start_play(); return; } namePrompt = STAGE_PROMPT[nameStage];
}
static float orbit;
static void dlg_input(u32 kd, int tx, int ty, int touchDown)
{
    int n = dlg_nchoices(&dlg);
    if (kd & KEY_B) { dlgOn = 0; dlgFlags = dlg.flags; return; }
    if (n) { if (touchDown) for (int i = 0; i < n; i++) if (hit(tx, ty, 8, 146 + i * 14, 240, 13)) { sfx(1300, 3); dlg_choose(&dlg, i); dlg_after(); return; } }
    else if ((kd & KEY_A) || (touchDown && hit(tx, ty, 4, 96, 248, 92))) { sfx(900, 3); dlg_advance(&dlg); dlg_after(); }
}
static void step_scene(u32 kd, u32 kh, int tx, int ty, int touched, int touchDown, int touchUp)
{
    if (msgT > 0) msgT--; if (talkT > 0) talkT--; if (slotMsgT > 0) slotMsgT--; if (blipT > 0 && --blipT == 0) blip_off();
    if (dlgOn && scene == SC_PLAY) { dlg_input(kd, tx, ty, touchDown); kd = kh = 0; touched = touchDown = touchUp = 0; }
    if (scene == SC_TITLE) {
        orbit += 0.004f; draw_world(sinf(orbit) * 22, 9, cosf(orbit) * 22 + 6, 0, 1, 4);
        rect(0, 0, 256, 192, COL(5, 8, 16)); textc(128, 10, "MOONLIGHT HOLLER", COL(31, 28, 10)); textc(128, 22, "DS", COL(31, 31, 31)); textc(128, 34, "A NOTAREAL GAME", COL(18, 22, 31));
        textc(128, 46, "SELECT A SAVE SLOT", COL(31, 31, 31));
        char b[48];
        for (int i = 0; i < MH_SAVE_SLOTS; i++) {
            int y = 56 + i * 31, sel = (i == menuSlot);
            rect(16, y, 224, 28, sel ? COL(8, 20, 10) : COL(6, 8, 12)); frame(16, y, 224, 28, sel ? COL(26, 24, 10) : COL(18, 22, 26));
            if (!slotInfo[i].valid) {
                snprintf(b, sizeof b, "SLOT %d  NEW GAME", i + 1); text(20, y + 4, b, COL(31, 31, 31));
                text(20, y + 16, "EMPTY SLOT", COL(14, 16, 20));
            } else {
                snprintf(b, sizeof b, "SLOT %d  %s", i + 1, slotInfo[i].player[0] ? slotInfo[i].player : "FARMER"); text(20, y + 4, b, sel ? COL(31, 28, 10) : COL(31, 31, 31));
                snprintf(b, sizeof b, "DAY %d  %dG  LOAN %d%%", slotInfo[i].day, slotInfo[i].gold, slotInfo[i].pct); text(20, y + 16, b, COL(18, 28, 20));
            }
        }
        rect(48, 150, 160, 20, COL(14, 8, 22)); frame(48, 150, 160, 20, COL(26, 18, 30)); textc(128, 156, "EXPLORE FULL MAP", COL(31, 31, 31));
        if (slotMsgT > 0) textc(128, 178, slotMsg, COL(31, 28, 10));
        else textc(128, 178, "UP/DOWN + A   X: ERASE", COL(18, 20, 26));
        if (kd & KEY_UP) { menuSlot = (menuSlot + MH_SAVE_SLOTS - 1) % MH_SAVE_SLOTS; eraseArm = -1; slotMsgT = 0; }
        if (kd & KEY_DOWN) { menuSlot = (menuSlot + 1) % MH_SAVE_SLOTS; eraseArm = -1; slotMsgT = 0; }
        if (kd & KEY_X) {
            if (slotInfo[menuSlot].valid) {
                if (eraseArm == menuSlot) { slot_erase(menuSlot); strcpy(slotMsg, "SLOT ERASED"); slotMsgT = 130; eraseArm = -1; }
                else { eraseArm = menuSlot; strcpy(slotMsg, "PRESS X AGAIN TO ERASE"); slotMsgT = 140; }
            } else { strcpy(slotMsg, "SLOT IS ALREADY EMPTY"); slotMsgT = 100; }
        }
        if (kd & (KEY_A | KEY_START)) { title_pick(menuSlot); return; }
        if (touchDown) {
            if (hit(tx, ty, 16, 56, 224, MH_SAVE_SLOTS * 31 - 3)) {
                int i = (ty - 56) / 31; if (i >= 0 && i < MH_SAVE_SLOTS) { menuSlot = i; title_pick(menuSlot); return; }
            }
            if (hit(tx, ty, 48, 150, 160, 20)) {
                slot_new(menuSlot); strcpy(sv.player, "STEVE"); strcpy(sv.farm, "HOLLER"); save_write();
                scene = SC_PLAY; tab = TAB_BAG; view = VIEW_NONE; area_enter(0, 11, 10); sfx(1100, 5); return;
            }
        }
        if (capStart) { capStart = 0; slot_new(0); strcpy(sv.player, "STEVE"); strcpy(sv.farm, "HOLLER"); scene = SC_PLAY; tab = TAB_BAG; view = VIEW_NONE; area_enter(0, 11, 10); }
        return; }
    if (scene == SC_NAME) {
        orbit += 0.003f; draw_world(sinf(orbit) * 21, 15, cosf(orbit) * 21 + 4, 0, 1, 4);   /* high enough to clear every roof (it used to slide through the barn) */ draw_keyboard();
        if (touchDown) { int k = keyboard_touch(tx, ty); if (k) { sfx(900 + (k & 7) * 40, 2); if (text_key(&nameBuf, k)) name_done(); } }
        return; }
    if (scene == SC_FADE) {
        fadeT += fadeDir; setBrightness(1, -(fadeT > 16 ? 16 : fadeT)); if (fadeT == 24) { if (fadeNext) new_day(0); fadeDir = -1; }
        if (fadeDir < 0 && fadeT <= 0) { setBrightness(1, 0); scene = sv.ending == 2 ? SC_END : SC_PLAY; }
        draw_world(px - sinf(cam) * 7, 5.0f, pz - cosf(cam) * 7, px, 1.2f, pz); rect(0, 0, 256, 192, COL(2, 2, 4)); return; }
    if (scene == SC_END) {
        orbit += 0.004f; draw_world(sinf(orbit) * 22, 9, cosf(orbit) * 22 + 6, 0, 1, 4); rect(0, 0, 256, 192, COL(5, 8, 16)); char b[48];
        if (sv.ending == 1) { textc(128, 18, sv.farm[0] ? sv.farm : "MOONLIGHT HOLLER", COL(31, 28, 10)); textc(128, 34, "IS YOURS", COL(31, 31, 31)); snprintf(b, sizeof b, "THE LOAN WAS PAID OFF ON DAY %d", sv.clk.day); textc(128, 62, b, COL(20, 28, 20));
            textc(128, 78, "THE LAND CAN'T BE TAKEN NOW.", COL(24, 26, 31)); textc(128, 94, "THANKS FOR PLAYING.", COL(24, 26, 31)); textc(128, 130, "TAP TO KEEP FARMING", (frames >> 4) & 1 ? COL(31, 31, 31) : COL(16, 16, 20)); frames++;
            if (touchDown || (kd & (KEY_A | KEY_START))) { scene = SC_PLAY; tab = TAB_BAG; view = VIEW_NONE; save_write(); sfx(1100, 5); } }
        else { textc(128, 18, "THE BANK TOOK THE LAND", COL(31, 14, 10)); snprintf(b, sizeof b, "NOT PAID BY DAY %d", bank_deadline(&sv)); textc(128, 46, b, COL(24, 24, 28)); textc(128, 62, "YOU HAVE TO START OVER.", COL(24, 24, 28)); textc(128, 130, "TAP TO TRY AGAIN", (frames >> 4) & 1 ? COL(31, 31, 31) : COL(16, 16, 20)); frames++;
            if (touchDown || (kd & (KEY_A | KEY_START))) { char pl[MH_NAME + 1], fm[MH_NAME + 1], pg[3][MH_NAME + 1]; strcpy(pl, sv.player); strcpy(fm, sv.farm); for (int i = 0; i < 3; i++) strcpy(pg[i], sv.pig[i]);
                save_defaults(&sv); memset(&love, 0, sizeof love); strcpy(sv.player, pl); strcpy(sv.farm, fm); for (int i = 0; i < 3; i++) strcpy(sv.pig[i], pg[i]); px = 0; pz = 4.2f; scene = SC_PLAY; tab = TAB_BAG; view = VIEW_NONE; save_write(); sfx(1100, 5); } }
        return; }
    // ---- play
    if (!paused && (kd & KEY_START)) { paused = 1; pauseSel = 0; pauseMsg[0] = 0; return; }
    if (paused) {
        if (kd & KEY_UP) { pauseSel = (pauseSel + 2) % 3; }
        if (kd & KEY_DOWN) { pauseSel = (pauseSel + 1) % 3; }
        if (kd & (KEY_START | KEY_B)) { paused = 0; return; }
        int pick = -1;
        if (kd & KEY_A) pick = pauseSel;
        if (touchDown) for (int i = 0; i < 3; i++) { int y0 = 62 + i * 30; if (hit(tx, ty, 40, y0, 176, 26)) pick = i; }
        if (pick == 0) { paused = 0; return; }
        if (pick == 1) {
            int ok = save_write();
            if (ok) snprintf(pauseMsg, sizeof pauseMsg, "SAVED TO SLOT %d", activeSlot + 1);
            else snprintf(pauseMsg, sizeof pauseMsg, "SAVED THIS RUN ONLY");
            sfx(ok ? 1400 : 800, 4);
        }
        if (pick == 2) {
            save_write(); paused = 0; pauseSel = 0; pauseMsg[0] = 0;
            dlgOn = 0; view = VIEW_NONE; dragOn = 0; talkT = 0; msgT = 0;
            scene = SC_TITLE; menuSlot = activeSlot; sfx(700, 4); return;
        }
        float ex = px - sinf(cam) * camDist, ez = pz - cosf(cam) * camDist, ey = 1.6f + 3.6f * camDist / 7.0f;
        draw_world(ex, ey, ez, px, 1.2f, pz);
        rect(0, 0, 256, 192, COL(4, 6, 12));
        textc(128, 14, "PAUSED", COL(31, 28, 10));
        char pb[40]; snprintf(pb, sizeof pb, "SLOT %d", activeSlot + 1); textc(128, 32, pb, COL(20, 24, 31));
        static const char *const PO[3] = { "RESUME", "SAVE GAME", "RETURN TO MENU" };
        for (int i = 0; i < 3; i++) {
            int y0 = 62 + i * 30;
            rect(40, y0, 176, 26, i == pauseSel ? COL(24, 18, 4) : COL(8, 10, 16)); frame(40, y0, 176, 26, i == pauseSel ? COL(31, 27, 10) : COL(16, 18, 26));
            textc(128, y0 + 9, PO[i], i == pauseSel ? COL(31, 31, 31) : COL(24, 26, 31));
        }
        if (pauseMsg[0]) textc(128, 164, pauseMsg, COL(20, 31, 20)); else textc(128, 164, "START: RESUME", COL(18, 20, 26));
        textc(128, 178, "UP/DOWN + A", COL(18, 20, 26));
        return;
    }
    float dx = 0, dz = 0; float fx = sinf(cam), fz = cosf(cam), rx = -fz, rz = fx;
    if (kh & KEY_UP) { dx += fx; dz += fz; } if (kh & KEY_DOWN) { dx -= fx; dz -= fz; } if (kh & KEY_RIGHT) { dx += rx; dz += rz; } if (kh & KEY_LEFT) { dx -= rx; dz -= rz; }
    if (kh & KEY_R) cam += 0.045f; if (kh & KEY_L) cam -= 0.045f;
    if (dx || dz) { float l = sqrtf(dx * dx + dz * dz), sp = (kh & KEY_Y) ? 0.2f : 0.11f; dx = dx / l * sp; dz = dz / l * sp; float ta = atan2f(dx, dz), da = ta - hd; while (da > 3.14159f) da -= 6.28318f; while (da < -3.14159f) da += 6.28318f; hd += da * 0.35f;
        if (!solid_at(px + dx, pz, 0.35f)) px += dx; if (!solid_at(px, pz + dz, 0.35f)) pz += dz; walkAnim++; } else walkAnim = 0;
    if (kd & KEY_A) do_action();
    if (loc >= LOC_AREA) area_step();
    else if (loc && pz > rb_z1 - 0.65f && fabsf(px) < 1.0f) { leave_room(); return; }
    if (kd & KEY_B) { for (int k = 1; k <= MH_SLOTS; k++) { int i = (act + k) % MH_SLOTS; if (sv.bag.s[i].id) { act = i; break; } } sfx(800, 3); }
    if (kd & KEY_X) { tab = tab == TAB_MAP ? TAB_BAG : TAB_MAP; sfx(700, 3); }
    if (!loc) pigs_step(); frames++; if (clock_tick(&sv.clk)) { fadeDir = 1; fadeT = 0; fadeNext = 0; scene = SC_FADE; passedOut = 1; new_day(1); }
    lightf = 6 + daylight(sv.clk.min) * 26 / 32; if (lightf > 32) lightf = 32;
    /* follow camera: it swings round behind the way you walk (L / R still turn it by hand, and it waits a moment after you
     * do), and it pulls in when a building or tree stands between you and it, so you never lose sight of yourself */
    if (kh & (KEY_L | KEY_R)) camHold = 90; else if (camHold) camHold--;
    if ((dx || dz) && !camHold && !(kh & KEY_DOWN)) { float da = hd - cam; while (da > 3.14159f) da -= 6.28318f; while (da < -3.14159f) da += 6.28318f; cam += da * 0.035f; }
    { float want = loc >= LOC_AREA ? 8.0f : loc ? 5.2f : 7.0f; for (float t = 0.8f; t <= 7.0f && !loc; t += 0.4f) if (solid_at(px - sinf(cam) * t, pz - cosf(cam) * t, 0.25f)) { want = t - 0.6f; break; }
      if (want < 2.2f) want = 2.2f; camDist += (want - camDist) * (want < camDist ? 0.5f : 0.08f); }
    float ex = px - sinf(cam) * camDist, ez = pz - cosf(cam) * camDist, ey = 1.6f + 3.6f * camDist / 7.0f; draw_world(ex, ey, ez, px, 1.2f, pz);
    // ---- stylus screen
    if (touchDown) {
        if (hit(tx, ty, 4, 14, 60, 13)) { tab = TAB_MAP; view = VIEW_NONE; dragOn = 0; sfx(700, 3); } else if (hit(tx, ty, 68, 14, 60, 13)) { tab = TAB_BAG; sfx(700, 3); }
        else if (tab == TAB_MAP && ty >= 30) { int r = pin_toggle(sv.pins, tx, ty, 7); (void)r; sfx(r >= 0 ? 1200 : 600, 3); }
        else if (tab == TAB_BAG) {
            if (view && hit(tx, ty, 232, 116, 22, 22)) { view = VIEW_NONE; sfx(600, 3); }
            else if (view == VIEW_BANK && sv.debt && mh_debt0 && ty >= 148 && ty < 172 && tx >= 4 && ((tx - 4) % 62) < 58 && (tx - 4) / 62 < 4) {
                static const int AMT[4] = { 50, 100, 500, 65535 }; int bi = -1, p = bank_pay(&sv, AMT[(tx - 4) / 62], &bi); char b[40];
                if (p) { snprintf(b, sizeof b, "PAID %dG, OWE %dG", p, sv.debt); sfx(1500, 6); save_write(); } else snprintf(b, sizeof b, "NOT ENOUGH GOLD"); say(b);
                if (bi >= 0) { int w = mh_beat[bi].who; strcpy(talkName, w < MH_NNPC && mh_npc[w].name[0] ? mh_npc[w].name : "THE BANKER"); strcpy(talkLine, mh_beat[bi].line); talkReq[0] = 0; if (bi == MH_NBEAT - 1) strcpy(talkReq, "LOAN PAID OFF!"); talkT = 320; }
                if (sv.ending == 1) { view = VIEW_NONE; scene = SC_END; save_write(); } }
            else if (view == VIEW_SHOP && ty >= 118 && ty < 118 + 17 * 4 - 2 && tx < 228 && ((ty - 118) % 17) < 15) { int it = MH_SHOP[(ty - 118) / 17], r = shop_buy(&sv, it); char b[40];
                if (r == BUY_OK) { snprintf(b, sizeof b, "BOUGHT %s", MH_ITEMS[it].name); sfx(1400, 4); } else if (r == BUY_POOR) { snprintf(b, sizeof b, "NOT ENOUGH GOLD"); sfx(200, 6); } else if (r == BUY_FULL) { snprintf(b, sizeof b, "BAG FULL"); sfx(200, 6); } else snprintf(b, sizeof b, "NOT FOR SALE"); say(b); }
            else for (int bo = 0; bo < 2; bo++) { MhBox *bb = bo == 0 ? &sv.bag : view_box(); if (!bb) continue; for (int i = 0; i < MH_SLOTS; i++) { int sx, sy; slot_xy(bo, i, &sx, &sy); if (hit(tx, ty, sx, sy, SW_ - 1, SH_ - 1) && bb->s[i].id) { dragOn = 1; dragFrom = i; dragBox = bo; dragX = tx; dragY = ty; if (bo == 0) act = i; sfx(1000, 2); } } }
        }
    }
    if (touched && dragOn) { dragX = tx; dragY = ty; }
    if (touchUp && dragOn) {
        MhBox *src = dragBox == 0 ? &sv.bag : view_box(); dragOn = 0; if (src) {
            if (hit(dragX, dragY, 232, GY, 22, 36)) { box_trash(src, dragFrom); sfx(250, 6); say("TRASHED"); }
            else for (int bo = 0; bo < 2; bo++) { MhBox *bb = bo == 0 ? &sv.bag : view_box(); if (!bb) continue; for (int i = 0; i < MH_SLOTS; i++) { int sx, sy; slot_xy(bo, i, &sx, &sy); if (hit(dragX, dragY, sx, sy, SW_, SH_)) { if (box_drop(src, dragFrom, bb, i)) sfx(1300, 3); if (bo == 0 && src == &sv.bag) act = i; i = MH_SLOTS; bo = 2; } } } } }
    draw_header(); if (tab == TAB_MAP) draw_map(); else draw_bag(); draw_header();
}

// video capture / attract loop (nrcapture.h): build with -DNR_CAPTURE; after 10 s idle the game starts a fresh run on the SNES map and walks it by script
static const CapStep CAPS[] = { { 40, KEY_UP }, { 220, KEY_UP | KEY_RIGHT }, { 400, KEY_RIGHT }, { 600, KEY_DOWN | KEY_RIGHT }, { 800, KEY_DOWN }, { 1000, KEY_LEFT }, { 1200, KEY_UP | KEY_LEFT }, { 1500, KEY_UP }, { 1800, 0 }, { 1860, KEY_A }, { 1870, 0 }, { 2000, KEY_RIGHT }, { 2400, KEY_DOWN }, { 2800, KEY_LEFT }, { 3300, 0 } };
volatile int dbg_scene, dbg_area, dbg_cnt[IT_NITEMS], dbg_px, dbg_pz, dbg_gold, dbg_warp = -1, dbg_sel = -1, dbg_face = -9999, dbg_pos = 0, dbg_x, dbg_z, dbg_caught, dbg_msgs, dbg_give = -1, dbg_loc, dbg_love = -1, dbg_vil = -1, dbg_selitem = -1, dbg_vx, dbg_vz, dbg_varea, dbg_hearts[MH_NLOVE], dbg_spouse;   /* test hooks: read by tools/moonlightbot.py through the ELF symbols */
static void dbg_sync(void)
{
    if (dbg_selitem >= 0) { for (int k = 0; k < MH_SLOTS; k++) if (sv.bag.s[k].id == dbg_selitem) { act = k; break; } dbg_selitem = -1; }
    if (dbg_vil >= 0 && dbg_vil < MH_NVIL && scene == SC_PLAY) { int i = dbg_vil; dbg_vil = -1; vil_update(); if (vArea[i]) { if (loc < LOC_AREA || area_i != vArea[i] - 1) area_enter(vArea[i] - 1, MH_AREAS[vArea[i] - 1].w / 2, MH_AREAS[vArea[i] - 1].h / 2); vil_update(); px = vilx[i]; pz = vilz[i] - 1.0f; dbg_vx = (int)(vilx[i] * 100); dbg_vz = (int)(vilz[i] * 100); dbg_varea = vArea[i]; } }
    if (dbg_warp >= 0 && scene == SC_PLAY) { area_enter(dbg_warp, MH_AREAS[dbg_warp].w / 2, MH_AREAS[dbg_warp].h / 2); dbg_warp = -1; }
    if (dbg_sel >= 0) { act = dbg_sel; dbg_sel = -1; } if (dbg_face != -9999) { hd = dbg_face / 100.0f; dbg_face = -9999; } if (dbg_pos) { px = dbg_x / 100.0f; pz = dbg_z / 100.0f; dbg_pos = 0; }
    if (dbg_give > 0 && dbg_give < IT_NITEMS) { box_add(&sv.bag, dbg_give, 1); dbg_give = -1; } if (dbg_love >= 0) { for (int v = 0; v < MH_NLOVE; v++) love.aff[v] = (uint8_t)dbg_love; dbg_love = -1; } for (int v = 0; v < MH_NLOVE; v++) dbg_hearts[v] = love_hearts(&love, v); dbg_spouse = love.spouse; dbg_loc = loc;
    dbg_scene = scene; dbg_area = area_i; dbg_px = (int)(px * 100); dbg_pz = (int)(pz * 100); dbg_gold = sv.gold; for (int i = 0; i < IT_NITEMS; i++) dbg_cnt[i] = box_count(&sv.bag, i);
}
int main(int argc, char **argv)
{
    defaultExceptionHandler(); powerOn(POWER_ALL_2D | POWER_3D_CORE); lcdMainOnTop(); videoSetMode(MODE_0_3D); videoSetModeSub(MODE_5_2D); vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); botv = bgGetGfxPtr(bg); glInit(); glEnable(GL_ANTIALIAS); glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glViewport(0, 0, 255, 191);
    dmaCopy(splash_bin, botv, 256 * 192 * 2); for (int i = 0; i < 150; i++) { swiWaitForVBlank(); snd_input(); }          // the NOTAREAL logo comes first
    save_path(argc, argv); saveOk = savePath[0] && fatInitDefault(); { unsigned dn = 0; const unsigned char *dd = mh_section(&dn); if (dd) mh_apply(dd, dn); } build_world(); pigs_init(); save_defaults(&sv); memset(&love, 0, sizeof love); nafp = 0; slot_scan(); menuSlot = 0; paused = 0; snd_master(110);
    cap_init(&capm, CAPS, (int)(sizeof CAPS / sizeof *CAPS));
    for (;;)
    {
        snd_input(); scanKeys(); u32 kd = keysDown(), kh = cap_tick(&capm, keysHeld()); if (capm.playing) kd |= kh & ~capPrev; capPrev = kh; if (cap_wants_reset(&capm)) { scene = SC_TITLE; capStart = 1; } touchPosition t; touchRead(&t); static int was; int now = (kh & KEY_TOUCH) != 0;
        dbg_sync(); step_scene(kd, kh, t.px, t.py, now, now && !was, !now && was); was = now; music_tick();
        swiWaitForVBlank(); dmaCopy(botb, botv, sizeof botb);
    }
}
