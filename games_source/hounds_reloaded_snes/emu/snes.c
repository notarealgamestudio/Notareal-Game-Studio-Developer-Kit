// Minimal SNES test emulator for Hounds: Reloaded development.
// LoROM, 65816 CPU, Mode 1 PPU renderer, DMA, joypads, SPC700 + DSP with audio output.
// Purpose: automated testing (screenshots, audio capture, sanity checks), not accuracy.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "optab.h"

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int16_t s16; typedef int32_t s32;

static u8 *rom; static u32 romsize;
static u8 wram[0x20000];
static u8 sram[0x8000];
static u8 vram[0x10000];
static u8 cgram[512];
static u8 oam[544];
static int warn_count = 0;
#define WARN(...) do{ if(warn_count<200){fprintf(stderr,"WARN f%d l%d: ",frame,vline); fprintf(stderr,__VA_ARGS__); fputc('\n',stderr);} warn_count++; }while(0)

static int frame = 0, vline = 0;
static long long master = 0;          // master clock
static long long line_start = 0;

// ------------------------------------------------------------------ symbols
typedef struct { u32 a; char n[64]; } Sym;
static Sym *syms; static int nsyms;
static u32 hitaddr[8]; static int nhit = 0; static unsigned long long hitcnt[8];
static int prof_on = 0, prof_f0 = 0, prof_f1 = 0; static unsigned prof_cnt[0x80000];
static const char* symname(u32 a, u32 *off) {
    const char *best = "?"; u32 ba = 0;
    for (int i = 0; i < nsyms; i++) if (syms[i].a <= a && syms[i].a >= ba && (syms[i].a>>16)==(a>>16) && strncmp(syms[i].n,"_L_",3)) { ba = syms[i].a; best = syms[i].n; }
    if (off) *off = a - ba; return best;
}
// mxexp: index by (addr & 0x7FFFFF) for banks 80-87 (code)
static u8 mxk[0x80000]; // bit0: m known, bit1: m val, bit2: x known, bit3: x val

// ------------------------------------------------------------------ CPU regs
static u16 A, X, Y, S, D, PC; static u8 DB, PB, P, E;
static int halted = 0, waiting = 0, stopped = 0;
#define FC 0x01
#define FZ 0x02
#define FI 0x04
#define FD 0x08
#define FX 0x10
#define FM 0x20
#define FV 0x40
#define FN 0x80
static int nmi_pending = 0, irq_line = 0;
static u32 pchist[64]; static int pchi = 0;

// ------------------------------------------------------------------ IO state
static u8 nmitimen, rdnmi, timeup, memsel;
static u8 wrmpya, wrmpyb; static u16 wrdiv; static u8 wrdivb; static u16 rddiv, rdmpy;
static u16 htime, vtime;
static u8 dmaregs[8][16];
static u16 joy[4]; static u16 joylatch[2]; static int joyshift[2]; static u8 joystrobe; static int mtap = 0; static u8 wrio = 0xFF; static u16 mt_shift[4];
static u32 wmaddr;
// PPU
static u8 inidisp = 0x80, obsel, bgmode, mosaic, bgsc[4], bgnba[2], m7sel, w12, w34, wobjsel, tm, ts, tmw, tsw, cgwsel, cgadsub, setini;
static u16 bghofs[4], bgvofs[4]; static u8 bgofs_latch, bg_hlatch;
static u16 vaddr; static u8 vmain; static u16 vreadbuf;
static u8 cgaddr_b; static int cg_hi = 0; static u8 cglatch;
static u16 oamaddr, oamaddr_reload; static u8 oamlatch; static u8 oampri;
static u8 coldata_r, coldata_g, coldata_b;
static u8 w1l, w1r, w2l, w2r, wbglog, wobjlog, w12sel, w34sel, wobjsel_r;
static s16 m7a, m7b, m7c, m7d, m7x, m7y; static u16 m7hofs, m7vofs; static u8 m7latch;
static u8 hdma_en = 0, hdma_active = 0; static u8 hdma_dot[8]; static u16 hdma_tbl[8]; static u8 hdma_cnt[8];
static u8 fb[224][256][3];
static int dma_bytes_frame = 0, vram_write_outside = 0;
static int spr_overflow_lines = 0, spr_time_overflow_lines = 0;

// APU
static u8 apu_in[4];   // CPU -> SPC
static u8 apu_out[4];  // SPC -> CPU
static void spc_catchup(void);

// ------------------------------------------------------------------ bus
static u8 open_bus = 0;
static u8 ppu_read(u16 r);
static void ppu_write(u16 r, u8 v);
static u8 io_read(u16 r);
static void io_write(u16 r, u8 v);

static inline u32 rom_off(u8 bank, u16 a) { return ((((u32)bank & 0x7F) << 15) | (a & 0x7FFF)) % romsize; }

static u8 bus_read(u32 addr) {
    u8 bank = addr >> 16; u16 a = addr & 0xFFFF;
    u8 b7 = bank & 0x7F;
    if (bank == 0x7E || bank == 0x7F) return wram[addr - 0x7E0000];
    if (b7 >= 0x70 && b7 <= 0x7D && a < 0x8000) return sram[a & 0x7FFF];
    if (b7 < 0x40) {
        if (a < 0x2000) return wram[a];
        if (a >= 0x2100 && a < 0x2200) return ppu_read(a);
        if (a >= 0x4000 && a < 0x4400) return io_read(a);
        if (a >= 0x8000) return rom[rom_off(bank, a)];
        return open_bus;
    }
    if (a >= 0x8000) return rom[rom_off(bank, a)];
    return open_bus;
}
static void bus_write(u32 addr, u8 v) {
    u8 bank = addr >> 16; u16 a = addr & 0xFFFF; u8 b7 = bank & 0x7F;
    if (bank == 0x7E || bank == 0x7F) { wram[addr - 0x7E0000] = v; return; }
    if (b7 >= 0x70 && b7 <= 0x7D && a < 0x8000) { sram[a & 0x7FFF] = v; return; }
    if (b7 < 0x40) {
        if (a < 0x2000) { if (getenv("WWATCH") && a == strtol(getenv("WWATCH"),0,16) && frame >= 1140 && frame < 1160) fprintf(stderr, "write %04X=%02X pc %02X:%04X f%d\n", a, v, PB, PC, frame); wram[a] = v; return; }
        if (a >= 0x2100 && a < 0x2200) { ppu_write(a, v); return; }
        if (a >= 0x4000 && a < 0x4400) { io_write(a, v); return; }
    }
    if (a >= 0x8000) { WARN("write to ROM %06X = %02X (pc %02X:%04X %s)", addr, v, PB, PC, symname((PB<<16)|PC,0)); }
}

static long long cyc_acc = 0; // master clocks consumed by current instruction
static inline int access_speed(u32 addr) {
    u8 bank = addr >> 16; u16 a = addr & 0xFFFF;
    if ((bank & 0x80) && bank != 0xFF && a >= 0x8000 && (memsel & 1)) return 6;
    if (bank >= 0xC0 && (memsel & 1)) return 6;
    if (bank < 0x40 || (bank >= 0x80 && bank < 0xC0)) {
        if (a < 0x2000) return 8;
        if (a < 0x4000) return 6;
        if (a < 0x4200) return 12;
        if (a < 0x6000) return 6;
        return 8;
    }
    return 8;
}
static inline u8 rd(u32 a) { a &= 0xFFFFFF; cyc_acc += access_speed(a); return bus_read(a); }
static inline void wr(u32 a, u8 v) { a &= 0xFFFFFF; cyc_acc += access_speed(a); bus_write(a, v); }
static inline void io_cyc(int n) { cyc_acc += 6 * n; }

// ------------------------------------------------------------------ PPU regs
static u16 vram_addr_xlate(u16 a) { return a; }
static void vram_inc(int hi) {
    int step = (vmain & 3) == 0 ? 1 : (vmain & 3) == 1 ? 32 : 128;
    if (((vmain & 0x80) != 0) == hi) vaddr += step;
}
static int in_hdma = 0;
static int in_vblank(void) { return vline >= 225 || in_hdma; }
static void ppu_write(u16 r, u8 v) {
    switch (r) {
    case 0x2100: inidisp = v; break;
    case 0x2101: obsel = v; break;
    case 0x2102: oamaddr_reload = (oamaddr_reload & 0x100) | v; oamaddr = oamaddr_reload << 1; break;
    case 0x2103: oamaddr_reload = (oamaddr_reload & 0xFF) | ((v & 1) << 8); oampri = v & 0x80; oamaddr = oamaddr_reload << 1; break;
    case 0x2104:
        if (!(inidisp & 0x80) && !in_vblank()) WARN("OAM write during active display");
        if (oamaddr >= 0x200) { oam[0x200 + (oamaddr & 0x1F)] = v; }
        else if (!(oamaddr & 1)) { oamlatch = v; }
        else { oam[oamaddr - 1] = oamlatch; oam[oamaddr] = v; }
        oamaddr = (oamaddr + 1) & 0x3FF; break;
    case 0x2105: bgmode = v; if ((v & 7) != 1 && (v&7)!=0 && (v&7)!=7) WARN("bgmode %d not supported", v & 7); break;
    case 0x2106: mosaic = v; break;
    case 0x2107: case 0x2108: case 0x2109: case 0x210A: bgsc[r - 0x2107] = v; break;
    case 0x210B: bgnba[0] = v; break;
    case 0x210C: bgnba[1] = v; break;
    case 0x210D: case 0x210F: case 0x2111: case 0x2113: {
        int i = (r - 0x210D) / 2;
        if (i == 0) { m7hofs = (v << 8) | m7latch; m7latch = v; }
        bghofs[i] = (v << 8) | (bgofs_latch & ~7) | (bg_hlatch & 7);
        bgofs_latch = v; bg_hlatch = v; break; }
    case 0x210E: case 0x2110: case 0x2112: case 0x2114: {
        int i = (r - 0x210E) / 2;
        if (i == 0) { m7vofs = (v << 8) | m7latch; m7latch = v; }
        bgvofs[i] = (v << 8) | bgofs_latch; bgofs_latch = v; break; }
    case 0x2115: vmain = v; break;
    case 0x2116: vaddr = (vaddr & 0xFF00) | v; vreadbuf = vram[(vaddr<<1)&0xFFFF] | (vram[((vaddr<<1)+1)&0xFFFF]<<8); break;
    case 0x2117: vaddr = (vaddr & 0x00FF) | (v << 8); vreadbuf = vram[(vaddr<<1)&0xFFFF] | (vram[((vaddr<<1)+1)&0xFFFF]<<8); break;
    case 0x2118: case 0x2119:
        if (!(inidisp & 0x80) && !in_vblank()) { vram_write_outside++; if (vram_write_outside < 5) WARN("VRAM write during active display (pc %02X:%04X %s)", PB, PC, symname((PB<<16)|PC,0)); }
        vram[((vaddr << 1) + (r & 1)) & 0xFFFF] = v; vram_inc(r & 1); break;
    case 0x211A: m7sel = v; break;
    case 0x211B: m7a = (v << 8) | m7latch; m7latch = v; break;
    case 0x211C: m7b = (v << 8) | m7latch; m7latch = v; break;
    case 0x211D: m7c = (v << 8) | m7latch; m7latch = v; break;
    case 0x211E: m7d = (v << 8) | m7latch; m7latch = v; break;
    case 0x211F: m7x = (v << 8) | m7latch; m7latch = v; break;
    case 0x2120: m7y = (v << 8) | m7latch; m7latch = v; break;
    case 0x2121: cgaddr_b = v; cg_hi = 0; break;
    case 0x2122:
        if (!(inidisp & 0x80) && !in_vblank()) WARN("CGRAM write during active display");
        if (!cg_hi) { cglatch = v; cg_hi = 1; }
        else { cgram[cgaddr_b * 2] = cglatch; cgram[cgaddr_b * 2 + 1] = v & 0x7F; cgaddr_b++; cg_hi = 0; }
        break;
    case 0x2123: w12sel = v; break; case 0x2124: w34sel = v; break; case 0x2125: wobjsel_r = v; break;
    case 0x2126: w1l = v; break; case 0x2127: w1r = v; break; case 0x2128: w2l = v; break; case 0x2129: w2r = v; break;
    case 0x212A: wbglog = v; break; case 0x212B: wobjlog = v; break;
    case 0x212C: tm = v; break;
    case 0x212D: ts = v; break;
    case 0x212E: tmw = v; break;
    case 0x212F: tsw = v; break;
    case 0x2130: cgwsel = v; break;
    case 0x2131: cgadsub = v; break;
    case 0x2132: if (v & 0x20) coldata_r = v & 31; if (v & 0x40) coldata_g = v & 31; if (v & 0x80) coldata_b = v & 31; break;
    case 0x2133: setini = v; break;
    case 0x2140: case 0x2141: case 0x2142: case 0x2143:
    case 0x2144: case 0x2145: case 0x2146: case 0x2147:
    case 0x2148: case 0x2149: case 0x214A: case 0x214B:
    case 0x214C: case 0x214D: case 0x214E: case 0x214F:
    case 0x2150: case 0x2151: case 0x2152: case 0x2153:
    case 0x2154: case 0x2155: case 0x2156: case 0x2157:
    case 0x2158: case 0x2159: case 0x215A: case 0x215B:
    case 0x215C: case 0x215D: case 0x215E: case 0x215F:
    case 0x2160: case 0x2161: case 0x2162: case 0x2163:
    case 0x2164: case 0x2165: case 0x2166: case 0x2167:
    case 0x2168: case 0x2169: case 0x216A: case 0x216B:
    case 0x216C: case 0x216D: case 0x216E: case 0x216F:
    case 0x2170: case 0x2171: case 0x2172: case 0x2173:
    case 0x2174: case 0x2175: case 0x2176: case 0x2177:
    case 0x2178: case 0x2179: case 0x217A: case 0x217B:
    case 0x217C: case 0x217D: case 0x217E: case 0x217F:
        spc_catchup(); apu_in[r & 3] = v; break;
    case 0x2180: wram[wmaddr & 0x1FFFF] = v; wmaddr = (wmaddr + 1) & 0x1FFFF; break;
    case 0x2181: wmaddr = (wmaddr & 0x1FF00) | v; break;
    case 0x2182: wmaddr = (wmaddr & 0x100FF) | (v << 8); break;
    case 0x2183: wmaddr = (wmaddr & 0x0FFFF) | ((v & 1) << 16); break;
    default: break;
    }
}
static u8 ppu_read(u16 r) {
    if (r >= 0x2140 && r < 0x2180) { spc_catchup(); return apu_out[r & 3]; }
    switch (r) {
    case 0x2137: return open_bus;
    case 0x2139: { u8 v = vreadbuf & 0xFF; if (!(vmain & 0x80)) { vreadbuf = vram[(vaddr<<1)&0xFFFF] | (vram[((vaddr<<1)+1)&0xFFFF]<<8); vram_inc(0);} return v; }
    case 0x213A: { u8 v = vreadbuf >> 8; if (vmain & 0x80) { vreadbuf = vram[(vaddr<<1)&0xFFFF] | (vram[((vaddr<<1)+1)&0xFFFF]<<8); vram_inc(1);} return v; }
    case 0x2138: { u8 v = oam[oamaddr < 0x200 ? oamaddr : 0x200 + (oamaddr & 0x1F)]; oamaddr = (oamaddr + 1) & 0x3FF; return v; }
    case 0x213E: return 0x01;
    case 0x213F: return 0x01;
    case 0x2180: { u8 v = wram[wmaddr & 0x1FFFF]; wmaddr = (wmaddr + 1) & 0x1FFFF; return v; }
    }
    return open_bus;
}

// ------------------------------------------------------------------ DMA
static void do_dma(u8 mask) {
    for (int c = 0; c < 8; c++) {
        if (!(mask & (1 << c))) continue;
        u8 *d = dmaregs[c];
        u8 ctrl = d[0]; u8 baddr = d[1];
        u32 aaddr = d[2] | (d[3] << 8); u8 abank = d[4];
        u32 count = d[5] | (d[6] << 8); if (!count) count = 0x10000;
        static const int pat[8][4] = {{0,0,0,0},{0,1,0,1},{0,0,0,0},{0,0,1,1},{0,1,2,3},{0,1,0,1},{0,0,0,0},{0,0,1,1}};
        int i = 0;
        while (count) {
            u16 b = 0x2100 | (u8)(baddr + pat[ctrl & 7][i & 3]);
            u32 a = (abank << 16) | aaddr;
            if (ctrl & 0x80) { u8 v = bus_read(0x800000|b); bus_write(a, v); }
            else { u8 v = bus_read(a); bus_write(0x800000 | b, v); }
            if (!(ctrl & 0x08)) aaddr = (ctrl & 0x10) ? (aaddr - 1) & 0xFFFF : (aaddr + 1) & 0xFFFF;
            count--; i++;
            cyc_acc += 8; dma_bytes_frame++;
        }
        d[2] = aaddr & 0xFF; d[3] = aaddr >> 8; d[5] = 0; d[6] = 0;
    }
}

// ------------------------------------------------------------------ IO regs
static int auto_joy_busy(void) { return vline >= 225 && vline <= 227 && (nmitimen & 1); }
static u8 io_read(u16 r) {
    switch (r) {
    case 0x4016: { int v = (joylatch[0] >> 15) & 1; joylatch[0] = (joylatch[0] << 1) | 1; return v; }
    case 0x4017: {
        if (!mtap) { int v = (joylatch[1] >> 15) & 1; joylatch[1] = (joylatch[1] << 1) | 1; return v | 0x1C; }
        if (joystrobe & 1) return 0x02 | 0x1C;          // multitap signature while latched
        int a = (wrio & 0x80) ? 0 : 2;                   // IOBit high: pads 2/3, low: pads 4/5
        int v = ((mt_shift[a] >> 15) & 1) | (((mt_shift[a + 1] >> 15) & 1) << 1);
        mt_shift[a] = (mt_shift[a] << 1) | 1; mt_shift[a + 1] = (mt_shift[a + 1] << 1) | 1;
        return v | 0x1C; }
    case 0x4210: { u8 v = rdnmi | 0x02; rdnmi = 0; return v; }
    case 0x4211: { u8 v = timeup; timeup = 0; irq_line = 0; return v; }
    case 0x4212: { long long h = master - line_start; u8 v = 0; if (vline >= 225) v |= 0x80; if (h > 1096 || h < 4) v |= 0x40; if (auto_joy_busy()) v |= 1; return v; }
    case 0x4214: return rddiv & 0xFF; case 0x4215: return rddiv >> 8;
    case 0x4216: return rdmpy & 0xFF; case 0x4217: return rdmpy >> 8;
    case 0x4218: return joy[0] & 0xFF; case 0x4219: return joy[0] >> 8;
    case 0x421A: return joy[1] & 0xFF; case 0x421B: return joy[1] >> 8;
    case 0x421C: case 0x421D: return 0;
    case 0x421E: return mtap ? (joy[2] & 0xFF) : 0; case 0x421F: return mtap ? (joy[2] >> 8) : 0;
    }
    if (r >= 0x4300 && r < 0x4380) return dmaregs[(r >> 4) & 7][r & 15];
    return open_bus;
}
static void io_write(u16 r, u8 v) {
    switch (r) {
    case 0x4016: if ((joystrobe & 1) && !(v & 1)) { joylatch[0] = joy[0]; joylatch[1] = joy[1]; mt_shift[0] = joy[1]; mt_shift[1] = joy[2]; mt_shift[2] = joy[3]; mt_shift[3] = 0; } joystrobe = v; return;
    case 0x4200: nmitimen = v; if (v & 0x30) WARN("H/V IRQ enabled (not emulated well)"); return;
    case 0x4201: wrio = v; return;
    case 0x4202: wrmpya = v; return;
    case 0x4203: wrmpyb = v; rdmpy = wrmpya * wrmpyb; return;
    case 0x4204: wrdiv = (wrdiv & 0xFF00) | v; return;
    case 0x4205: wrdiv = (wrdiv & 0xFF) | (v << 8); return;
    case 0x4206: wrdivb = v; if (v) { rddiv = wrdiv / v; rdmpy = wrdiv % v; } else { rddiv = 0xFFFF; rdmpy = wrdiv; } return;
    case 0x4207: htime = (htime & 0x100) | v; return; case 0x4208: htime = (htime & 0xFF) | ((v & 1) << 8); return;
    case 0x4209: vtime = (vtime & 0x100) | v; return; case 0x420A: vtime = (vtime & 0xFF) | ((v & 1) << 8); return;
    case 0x420B: do_dma(v); return;
    case 0x420C: hdma_en = v; return;
    case 0x420D: memsel = v; return;
    }
    if (r >= 0x4300 && r < 0x4380) { dmaregs[(r >> 4) & 7][r & 15] = v; return; }
}

// ------------------------------------------------------------------ CPU core
static inline int m8(void) { return (P & FM) || E; }
static inline int x8(void) { return (P & FX) || E; }
static inline void setnz8(u8 v) { P = (P & ~(FN | FZ)) | (v & 0x80) | (v ? 0 : FZ); }
static inline void setnz16(u16 v) { P = (P & ~(FN | FZ)) | ((v >> 8) & 0x80) | (v ? 0 : FZ); }
static inline u8 fetch(void) { u8 v = rd((PB << 16) | PC); PC++; return v; }
static inline u16 fetch16(void) { u16 lo = fetch(); return lo | (fetch() << 8); }
static inline u32 fetch24(void) { u32 lo = fetch16(); return lo | (fetch() << 16); }
static inline void push8(u8 v) { wr(S, v); if (E) S = 0x100 | ((S - 1) & 0xFF); else S--; }
static inline u8 pull8(void) { if (E) S = 0x100 | ((S + 1) & 0xFF); else S++; return rd(S); }
static inline void push16(u16 v) { push8(v >> 8); push8(v & 0xFF); }
static inline u16 pull16(void) { u16 lo = pull8(); return lo | (pull8() << 8); }
static void fixflags(void) {
    if (E) { P |= FM | FX; S = 0x100 | (S & 0xFF); }
    if (P & FX) { X &= 0xFF; Y &= 0xFF; }
}
static inline u16 rd16(u32 a) { u16 lo = rd(a); return lo | (rd((a + 1) & 0xFFFFFF) << 8); }
static inline u16 rd16bank0(u16 a) { u16 lo = rd(a); return lo | (rd((u16)(a + 1)) << 8); }

static u32 ea; static int ea_imm; static u16 imm_val;
static void calc_ea(int mode, int wide) {
    u8 o8; u16 o16; u32 p;
    ea_imm = 0;
    switch (mode) {
    case M_IMM: case M_IMMX: case M_IMM8:
        ea_imm = 1;
        if (mode == M_IMM8) imm_val = fetch();
        else if (wide) imm_val = fetch16(); else imm_val = fetch();
        return;
    case M_DP: o8 = fetch(); if (D & 0xFF) io_cyc(1); ea = (u16)(D + o8); return;
    case M_DPX: o8 = fetch(); io_cyc(1); ea = (u16)(D + o8 + X); return;
    case M_DPY: o8 = fetch(); io_cyc(1); ea = (u16)(D + o8 + Y); return;
    case M_ABS: o16 = fetch16(); ea = (DB << 16) | o16; return;
    case M_ABSX: o16 = fetch16(); ea = (((DB << 16) | o16) + X) & 0xFFFFFF; io_cyc(1); return;
    case M_ABSY: o16 = fetch16(); ea = (((DB << 16) | o16) + Y) & 0xFFFFFF; io_cyc(1); return;
    case M_LONG: ea = fetch24(); return;
    case M_LONGX: ea = (fetch24() + X) & 0xFFFFFF; return;
    case M_IND: o8 = fetch(); p = rd16bank0((u16)(D + o8)); ea = (DB << 16) | p; return;
    case M_INDX: o8 = fetch(); io_cyc(1); p = rd16bank0((u16)(D + o8 + X)); ea = (DB << 16) | p; return;
    case M_INDY: o8 = fetch(); p = rd16bank0((u16)(D + o8)); ea = (((DB << 16) | p) + Y) & 0xFFFFFF; return;
    case M_INDL: o8 = fetch(); { u16 b = (u16)(D + o8); p = rd16bank0(b) | (rd((u16)(b + 2)) << 16); } ea = p; return;
    case M_INDLY: o8 = fetch(); { u16 b = (u16)(D + o8); p = rd16bank0(b) | (rd((u16)(b + 2)) << 16); } ea = (p + Y) & 0xFFFFFF; return;
    case M_SR: o8 = fetch(); io_cyc(1); ea = (u16)(S + o8); return;
    case M_SRY: o8 = fetch(); io_cyc(2); p = rd16bank0((u16)(S + o8)); ea = (((DB << 16) | p) + Y) & 0xFFFFFF; return;
    }
    fprintf(stderr, "bad mode %d\n", mode); exit(1);
}
static u16 load(int wide) {
    if (ea_imm) return imm_val;
    if (wide) return rd16(ea);
    return rd(ea);
}
static void store(u16 v, int wide) {
    wr(ea, v & 0xFF);
    if (wide) wr((ea + 1) & 0xFFFFFF, v >> 8);
}
static void interrupt(u16 vec_native, u16 vec_emu) {
    if (!E) push8(PB);
    push16(PC); push8(E ? (P & ~0x10) : P);
    P = (P | FI) & ~FD; PB = 0;
    PC = rd16(E ? vec_emu : vec_native);
}

static void do_adc(u16 v, int wide) {
    if (P & FD) WARN("decimal mode ADC");
    if (wide) { u32 r = A + v + (P & FC);
        P = (P & ~(FC | FV)) | (r > 0xFFFF ? FC : 0) | ((~(A ^ v) & (A ^ r) & 0x8000) ? FV : 0);
        A = r & 0xFFFF; setnz16(A);
    } else { u8 a = A & 0xFF; u16 r = a + (v & 0xFF) + (P & FC);
        P = (P & ~(FC | FV)) | (r > 0xFF ? FC : 0) | ((~(a ^ v) & (a ^ r) & 0x80) ? FV : 0);
        A = (A & 0xFF00) | (r & 0xFF); setnz8(r & 0xFF); }
}
static void do_cmp(u16 reg, u16 v, int wide) {
    if (wide) { u32 r = (u32)reg - v; P = (P & ~FC) | (reg >= v ? FC : 0); setnz16(r & 0xFFFF); }
    else { u8 a = reg & 0xFF, b = v & 0xFF; u8 r = a - b; P = (P & ~FC) | (a >= b ? FC : 0); setnz8(r); }
}

static long long instr_count = 0;
static void dump_state(const char *why) {
    u32 off;
    fprintf(stderr, "=== %s at %02X:%04X (%s+%X) A=%04X X=%04X Y=%04X S=%04X D=%04X DB=%02X P=%02X E=%d frame %d line %d\n",
        why, PB, PC, symname((PB << 16) | PC, &off), off, A, X, Y, S, D, DB, P, E, frame, vline);
    fprintf(stderr, "recent PCs:\n");
    for (int i = 0; i < 64; i++) { u32 a = pchist[(pchi + i) & 63]; u32 o; if (i >= 40) fprintf(stderr, "  %06X %s+%X\n", a, symname(a, &o), o); }
}
static int mx_errors = 0; static int line_hist[300], line_max = 0, line_maxf = 0;
static void step(void) {
    u32 pc24 = (PB << 16) | PC;
    pchist[pchi++ & 63] = pc24;
    { static u32 tp = 0xFFFFFFFF; static int done = 0; if (tp == 0xFFFFFFFF) { tp = getenv("TRAPPC") ? strtoul(getenv("TRAPPC"), 0, 16) : 0; }
      if (tp && !done && pc24 == tp && frame > (getenv("TRAPF") ? atoi(getenv("TRAPF")) : 0) && A >= (getenv("TRAPA") ? strtoul(getenv("TRAPA"),0,16) : 0)) { fprintf(stderr, "LT:"); for (int k = 0; k < 56; k++) fprintf(stderr, " %d/%d", wram[0x6200+2*k], wram[0x6280+2*k]); fprintf(stderr, "\n"); done = 1; fprintf(stderr, "TRAP %06X A=%04X X=%04X Y=%04X frame=%d v=%04X q=%04X cls=%04X\n", pc24, A, X, Y, frame, wram[0x1832]|wram[0x1833]<<8, wram[0x1840]|wram[0x1841]<<8, wram[0x1848]|wram[0x1849]<<8); for (int i = 0; i < 64; i++) { u32 a = pchist[(pchi + i) & 63]; u32 o; fprintf(stderr, "  %06X %s+%X\n", a, symname(a, &o), o); } } }
    if (prof_on && frame >= prof_f0 && frame < prof_f1) for (int h = 0; h < nhit; h++) if (pc24 == hitaddr[h]) hitcnt[h]++;
    { static u32 lp = 0xFFFFFFFF; if (lp == 0xFFFFFFFF) lp = getenv("LINEPC") ? strtoul(getenv("LINEPC"), 0, 16) : 0;
      if (lp && pc24 == lp && frame > 100) { int v = vline < 200 ? vline + 262 : vline; line_hist[v > 299 ? 299 : v]++; if (v > line_max) { line_max = v; line_maxf = frame; } } }
    if (prof_on && frame >= prof_f0 && frame < prof_f1 && (pc24 >> 16) >= 0x80 && (pc24 >> 16) < 0x88) { static long long lm = 0; static u32 lpc = 0; if (lpc) prof_cnt[lpc & 0x7FFFF] += (unsigned)(master - lm); lm = master; lpc = pc24; }
    u8 op = fetch();
    int mn = opmn[op], mode = opmode[op];
    instr_count++;
    // M/X expectation check
    if ((PB & 0x80) && PC - 1 >= 0x8000) {
        u32 idx = ((PB & 0x0F) << 15) | ((PC - 1) & 0x7FFF);
        if (idx < sizeof(mxk)) {
            u8 k = mxk[idx];
            if ((k & 1) && (((k >> 1) & 1) != (m8() ? 1 : 0))) { if (mx_errors++ < 10) { dump_state("M FLAG MISMATCH"); } }
            if ((k & 4) && (((k >> 3) & 1) != (x8() ? 1 : 0))) { if (mx_errors++ < 10) { dump_state("X FLAG MISMATCH"); } }
        }
    }
    int wa = !m8(), wx = !x8();
    u16 v; u32 t;
    switch (mn) {
    case I_LDA: calc_ea(mode, wa); v = load(wa); if (wa) { A = v; setnz16(A); } else { A = (A & 0xFF00) | (v & 0xFF); setnz8(v); } break;
    case I_LDX: calc_ea(mode, wx); v = load(wx); X = wx ? v : (v & 0xFF); if (wx) setnz16(X); else setnz8(X); break;
    case I_LDY: calc_ea(mode, wx); v = load(wx); Y = wx ? v : (v & 0xFF); if (wx) setnz16(Y); else setnz8(Y); break;
    case I_STA: calc_ea(mode, wa); store(A, wa); break;
    case I_STX: calc_ea(mode, wx); store(X, wx); break;
    case I_STY: calc_ea(mode, wx); store(Y, wx); break;
    case I_STZ: calc_ea(mode, wa); store(0, wa); break;
    case I_ADC: calc_ea(mode, wa); do_adc(load(wa), wa); break;
    case I_SBC: calc_ea(mode, wa); v = load(wa); do_adc(wa ? (u16)~v : (u16)(~v & 0xFF), wa); break;
    case I_AND: calc_ea(mode, wa); v = load(wa); if (wa) { A &= v; setnz16(A); } else { A = (A & 0xFF00) | ((A & v) & 0xFF); setnz8(A & 0xFF); } break;
    case I_ORA: calc_ea(mode, wa); v = load(wa); if (wa) { A |= v; setnz16(A); } else { A = (A & 0xFF00) | ((A | v) & 0xFF); setnz8(A & 0xFF); } break;
    case I_EOR: calc_ea(mode, wa); v = load(wa); if (wa) { A ^= v; setnz16(A); } else { A = (A & 0xFF00) | ((A ^ v) & 0xFF); setnz8(A & 0xFF); } break;
    case I_CMP: calc_ea(mode, wa); do_cmp(A, load(wa), wa); break;
    case I_CPX: calc_ea(mode, wx); do_cmp(X, load(wx), wx); break;
    case I_CPY: calc_ea(mode, wx); do_cmp(Y, load(wx), wx); break;
    case I_BIT: calc_ea(mode, wa); v = load(wa);
        if (wa) { P = (P & ~FZ) | ((A & v) ? 0 : FZ); if (!ea_imm) P = (P & ~(FN | FV)) | ((v >> 8) & 0xC0); }
        else { P = (P & ~FZ) | ((A & v & 0xFF) ? 0 : FZ); if (!ea_imm) P = (P & ~(FN | FV)) | (v & 0xC0); }
        break;
    case I_ASL: case I_LSR: case I_ROL: case I_ROR: case I_INC: case I_DEC: case I_TSB: case I_TRB: {
        if (mode == M_ACC) { v = wa ? A : (A & 0xFF); io_cyc(1); }
        else { calc_ea(mode, wa); v = load(wa); io_cyc(1); }
        u32 r; u16 msk = wa ? 0xFFFF : 0xFF; u16 hb = wa ? 0x8000 : 0x80;
        switch (mn) {
        case I_ASL: P = (P & ~FC) | ((v & hb) ? FC : 0); r = (v << 1) & msk; break;
        case I_LSR: P = (P & ~FC) | (v & 1); r = v >> 1; break;
        case I_ROL: r = ((v << 1) | (P & FC)) & msk; P = (P & ~FC) | ((v & hb) ? FC : 0); break;
        case I_ROR: r = (v >> 1) | ((P & FC) ? hb : 0); P = (P & ~FC) | (v & 1); break;
        case I_INC: r = (v + 1) & msk; break;
        case I_DEC: r = (v - 1) & msk; break;
        case I_TSB: P = (P & ~FZ) | ((A & v & msk) ? 0 : FZ); r = (v | A) & msk; break;
        default: P = (P & ~FZ) | ((A & v & msk) ? 0 : FZ); r = (v & ~A) & msk; break;
        }
        if (mn != I_TSB && mn != I_TRB) { if (wa) setnz16(r); else setnz8(r); }
        if (mode == M_ACC) { if (wa) A = r; else A = (A & 0xFF00) | r; }
        else store(r, wa);
        break; }
    case I_INX: X = wx ? (u16)(X + 1) : (u8)(X + 1); if (wx) setnz16(X); else setnz8(X); io_cyc(1); break;
    case I_INY: Y = wx ? (u16)(Y + 1) : (u8)(Y + 1); if (wx) setnz16(Y); else setnz8(Y); io_cyc(1); break;
    case I_DEX: X = wx ? (u16)(X - 1) : (u8)(X - 1); if (wx) setnz16(X); else setnz8(X); io_cyc(1); break;
    case I_DEY: Y = wx ? (u16)(Y - 1) : (u8)(Y - 1); if (wx) setnz16(Y); else setnz8(Y); io_cyc(1); break;
    case I_BPL: case I_BMI: case I_BVC: case I_BVS: case I_BCC: case I_BCS: case I_BNE: case I_BEQ: case I_BRA: {
        signed char r = (signed char)fetch(); int take;
        switch (mn) {
        case I_BPL: take = !(P & FN); break; case I_BMI: take = (P & FN) != 0; break;
        case I_BVC: take = !(P & FV); break; case I_BVS: take = (P & FV) != 0; break;
        case I_BCC: take = !(P & FC); break; case I_BCS: take = (P & FC) != 0; break;
        case I_BNE: take = !(P & FZ); break; case I_BEQ: take = (P & FZ) != 0; break;
        default: take = 1;
        }
        if (take) { PC += r; io_cyc(1); }
        break; }
    case I_BRL: { s16 r = (s16)fetch16(); PC += r; io_cyc(1); break; }
    case I_JMP:
        if (mode == M_ABS) PC = fetch16();
        else if (mode == M_LONG) { t = fetch24(); PC = t & 0xFFFF; PB = t >> 16; }
        else if (mode == M_IND) { u16 a = fetch16(); PC = rd16bank0(a); }
        else if (mode == M_ABSINDX) { u16 a = fetch16(); PC = rd16((PB << 16) | (u16)(a + X)); io_cyc(1); }
        else if (mode == M_INDL) { u16 a = fetch16(); PC = rd16bank0(a); PB = rd((u16)(a + 2)); }
        break;
    case I_JSR:
        if (mode == M_ABS) { u16 a = fetch16(); push16(PC - 1); PC = a; io_cyc(1); }
        else { u16 a = fetch16(); push16(PC - 1); PC = rd16((PB << 16) | (u16)(a + X)); io_cyc(1); }
        break;
    case I_JSL: { t = fetch24(); push8(PB); push16(PC - 1); PB = t >> 16; PC = t & 0xFFFF; io_cyc(1); break; }
    case I_RTS: PC = pull16() + 1; io_cyc(2); break;
    case I_RTL: PC = pull16() + 1; PB = pull8(); io_cyc(2); break;
    case I_RTI: P = pull8(); fixflags(); PC = pull16(); if (!E) PB = pull8(); io_cyc(2); break;
    case I_PHA: if (wa) push16(A); else push8(A); io_cyc(1); break;
    case I_PLA: if (wa) { A = pull16(); setnz16(A); } else { A = (A & 0xFF00) | pull8(); setnz8(A); } io_cyc(2); break;
    case I_PHX: if (wx) push16(X); else push8(X); io_cyc(1); break;
    case I_PLX: if (wx) { X = pull16(); setnz16(X); } else { X = pull8(); setnz8(X); } io_cyc(2); break;
    case I_PHY: if (wx) push16(Y); else push8(Y); io_cyc(1); break;
    case I_PLY: if (wx) { Y = pull16(); setnz16(Y); } else { Y = pull8(); setnz8(Y); } io_cyc(2); break;
    case I_PHP: push8(P); io_cyc(1); break;
    case I_PLP: P = pull8(); fixflags(); io_cyc(2); break;
    case I_PHB: push8(DB); io_cyc(1); break;
    case I_PLB: DB = pull8(); setnz8(DB); io_cyc(2); break;
    case I_PHD: push16(D); io_cyc(1); break;
    case I_PLD: D = pull16(); setnz16(D); io_cyc(2); break;
    case I_PHK: push8(PB); io_cyc(1); break;
    case I_PEA: push16(fetch16()); break;
    case I_PEI: { u8 o = fetch(); push16(rd16bank0((u16)(D + o))); break; }
    case I_PER: { s16 r = (s16)fetch16(); push16(PC + r); io_cyc(1); break; }
    case I_TAX: X = wx ? A : (A & 0xFF); if (wx) setnz16(X); else setnz8(X); io_cyc(1); break;
    case I_TAY: Y = wx ? A : (A & 0xFF); if (wx) setnz16(Y); else setnz8(Y); io_cyc(1); break;
    case I_TXA: if (wa) { A = X; setnz16(A); } else { A = (A & 0xFF00) | (X & 0xFF); setnz8(A); } io_cyc(1); break;
    case I_TYA: if (wa) { A = Y; setnz16(A); } else { A = (A & 0xFF00) | (Y & 0xFF); setnz8(A); } io_cyc(1); break;
    case I_TXY: Y = X; if (wx) setnz16(Y); else setnz8(Y); io_cyc(1); break;
    case I_TYX: X = Y; if (wx) setnz16(X); else setnz8(X); io_cyc(1); break;
    case I_TSX: X = wx ? S : (S & 0xFF); if (wx) setnz16(X); else setnz8(X); io_cyc(1); break;
    case I_TXS: S = E ? (0x100 | (X & 0xFF)) : X; io_cyc(1); break;
    case I_TCD: D = A; setnz16(D); io_cyc(1); break;
    case I_TDC: A = D; setnz16(A); io_cyc(1); break;
    case I_TCS: S = E ? (0x100 | (A & 0xFF)) : A; io_cyc(1); break;
    case I_TSC: A = S; setnz16(A); io_cyc(1); break;
    case I_XBA: A = (A >> 8) | (A << 8); setnz8(A & 0xFF); io_cyc(2); break;
    case I_CLC: P &= ~FC; io_cyc(1); break; case I_SEC: P |= FC; io_cyc(1); break;
    case I_CLI: P &= ~FI; io_cyc(1); break; case I_SEI: P |= FI; io_cyc(1); break;
    case I_CLV: P &= ~FV; io_cyc(1); break; case I_CLD: P &= ~FD; io_cyc(1); break;
    case I_SED: P |= FD; io_cyc(1); break;
    case I_REP: { u8 m = fetch(); P &= ~m; fixflags(); io_cyc(1); break; }
    case I_SEP: { u8 m = fetch(); P |= m; fixflags(); io_cyc(1); break; }
    case I_XCE: { int c = P & FC; P = (P & ~FC) | (E ? FC : 0); E = c ? 1 : 0; if (E) { P |= FM | FX; } fixflags(); io_cyc(1); break; }
    case I_NOP: io_cyc(1); break;
    case I_WDM: fetch(); break;
    case I_MVN: case I_MVP: {
        u8 dst = fetch(), src = fetch(); DB = dst;
        u8 b = rd((src << 16) | X); wr((dst << 16) | Y, b);
        if (mn == I_MVN) { X++; Y++; } else { X--; Y--; }
        if (x8()) { X &= 0xFF; Y &= 0xFF; }
        A--; if (A != 0xFFFF) PC -= 3;
        io_cyc(2); break; }
    case I_WAI: waiting = 1; break;
    case I_STP: stopped = 1; dump_state("STP"); break;
    case I_BRK: fetch(); dump_state("BRK"); interrupt(0xFFE6, 0xFFFE); halted = 1; break;
    case I_COP: fetch(); dump_state("COP"); interrupt(0xFFE4, 0xFFF4); halted = 1; break;
    default: dump_state("unimplemented"); exit(1);
    }
}

// ================================================================== SPC700 + DSP
static u8 aram[0x10000];
static u8 spc_a, spc_x, spc_y, spc_sp, spc_psw; static u16 spc_pc;
static u8 spc_f1 = 0x80, dsp_addr; static u8 dsp[128];
static u8 tmr_target[3], tmr_count[3], tmr_div[3], tmr_out[3]; static int tmr_en[3];
static long long spc_cycles = 0; static double spc_master_ratio = 21477272.0 / 1024000.0;
static double spc_master_done = 0;
static const u8 iplrom[64] = {
 0xCD,0xEF,0xBD,0xE8,0x00,0xC6,0x1D,0xD0,0xFC,0x8F,0xAA,0xF4,0x8F,0xBB,0xF5,0x78,
 0xCC,0xF4,0xD0,0xFB,0x2F,0x19,0xEB,0xF4,0xD0,0xFC,0x7E,0xF4,0xD0,0x0B,0xE4,0xF5,
 0xCB,0xF4,0xD7,0x00,0xFC,0xD0,0xF3,0xAB,0x01,0x10,0xEF,0x7E,0xF4,0x10,0xEB,0xBA,
 0xF6,0xDA,0x00,0xBA,0xF4,0xC4,0xF4,0xDD,0x5D,0xD0,0xDB,0x1F,0x00,0x00,0xC0,0xFF };
static int spc_bad = 0;
static void dsp_write(u8 a, u8 v);
static u8 spc_rd(u16 a) {
    if (a >= 0xF0 && a <= 0xFF) {
        switch (a) {
        case 0xF2: return dsp_addr;
        case 0xF3: return dsp[dsp_addr & 0x7F];
        case 0xF4: case 0xF5: case 0xF6: case 0xF7: return apu_in[a - 0xF4];
        case 0xFD: case 0xFE: case 0xFF: { u8 v = tmr_out[a - 0xFD] & 15; tmr_out[a - 0xFD] = 0; return v; }
        default: return 0;
        }
    }
    if (a >= 0xFFC0 && (spc_f1 & 0x80)) return iplrom[a - 0xFFC0];
    return aram[a];
}
static void spc_wr(u16 a, u8 v) {
    if (a >= 0xF0 && a <= 0xFF) {
        switch (a) {
        case 0xF1:
            for (int i = 0; i < 3; i++) { int en = (v >> i) & 1; if (en && !tmr_en[i]) { tmr_count[i] = 0; tmr_out[i] = 0; } tmr_en[i] = en; }
            if (v & 0x10) { apu_in[0] = apu_in[1] = 0; }
            if (v & 0x20) { apu_in[2] = apu_in[3] = 0; }
            spc_f1 = v; break;
        case 0xF2: dsp_addr = v; break;
        case 0xF3: if (!(dsp_addr & 0x80)) dsp_write(dsp_addr, v); break;
        case 0xF4: case 0xF5: case 0xF6: case 0xF7: apu_out[a - 0xF4] = v; break;
        case 0xFA: case 0xFB: case 0xFC: tmr_target[a - 0xFA] = v; break;
        }
        aram[a] = v; return;
    }
    aram[a] = v;
}
#define SF_N 0x80
#define SF_V 0x40
#define SF_P 0x20
#define SF_B 0x10
#define SF_H 0x08
#define SF_I 0x04
#define SF_Z 0x02
#define SF_C 0x01
static inline void snz(u8 v) { spc_psw = (spc_psw & ~(SF_N | SF_Z)) | (v & 0x80) | (v ? 0 : SF_Z); }
static inline u8 sfetch(void) { return spc_rd(spc_pc++); }
static inline u16 sfetch16(void) { u16 l = sfetch(); return l | (sfetch() << 8); }
static inline u16 sdp(u8 o) { return ((spc_psw & SF_P) ? 0x100 : 0) | o; }
static inline void spush(u8 v) { spc_wr(0x100 | spc_sp--, v); }
static inline u8 spull(void) { return spc_rd(0x100 | ++spc_sp); }
static u8 s_adc(u8 a, u8 b) { int r = a + b + (spc_psw & SF_C);
    spc_psw = (spc_psw & ~(SF_C | SF_V | SF_H)) | (r > 0xFF ? SF_C : 0) | ((~(a ^ b) & (a ^ r) & 0x80) ? SF_V : 0) | (((a & 15) + (b & 15) + (spc_psw & SF_C)) > 15 ? SF_H : 0);
    snz(r); return r; }
static u8 s_sbc(u8 a, u8 b) { return s_adc(a, ~b); }
static void s_cmp(u8 a, u8 b) { int r = a - b; spc_psw = (spc_psw & ~SF_C) | (a >= b ? SF_C : 0); snz(r & 0xFF); }
static u16 spchist[32]; static int spchi;
static int spc_step(void) {
    u16 pc0 = spc_pc; spchist[spchi++ & 31] = pc0;
    u8 op = sfetch(); u8 d, b; u16 a16; u8 v; int cyc = 2;
    // ALU group: or and eor cmp adc sbc  (rows 0x00,0x20,0x40,0x60,0x80,0xA0) low nibbles 4-9
    int hi = op & 0xE0, lo = op & 0x1F;
    if (hi <= 0xA0 && (lo == 0x04 || lo == 0x05 || lo == 0x06 || lo == 0x07 || lo == 0x08 || lo == 0x09 || lo == 0x14 || lo == 0x15 || lo == 0x16 || lo == 0x17 || lo == 0x18 || lo == 0x19)) {
        int kind = hi >> 5; // 0 or,1 and,2 eor,3 cmp,4 adc,5 sbc
        u8 lhs, rhs; u16 dst = 0; int toA = 1;
        switch (lo) {
        case 0x04: rhs = spc_rd(sdp(sfetch())); cyc = 3; break;
        case 0x05: rhs = spc_rd(sfetch16()); cyc = 4; break;
        case 0x06: rhs = spc_rd(sdp(spc_x)); cyc = 3; break;
        case 0x07: d = sfetch(); a16 = spc_rd(sdp(d + spc_x)) | (spc_rd(sdp(d + spc_x + 1)) << 8); rhs = spc_rd(a16); cyc = 6; break;
        case 0x08: rhs = sfetch(); break;
        case 0x09: { u8 s = sfetch(); u8 dd = sfetch(); rhs = spc_rd(sdp(s)); dst = sdp(dd); toA = 0; cyc = 6; break; }
        case 0x14: rhs = spc_rd(sdp(sfetch() + spc_x)); cyc = 4; break;
        case 0x15: rhs = spc_rd(sfetch16() + spc_x); cyc = 5; break;
        case 0x16: rhs = spc_rd(sfetch16() + spc_y); cyc = 5; break;
        case 0x17: d = sfetch(); a16 = spc_rd(sdp(d)) | (spc_rd(sdp(d + 1)) << 8); rhs = spc_rd(a16 + spc_y); cyc = 6; break;
        case 0x18: { u8 im = sfetch(); u8 dd = sfetch(); rhs = im; dst = sdp(dd); toA = 0; cyc = 5; break; }
        default: { rhs = spc_rd(sdp(spc_y)); dst = sdp(spc_x); toA = 0; cyc = 5; break; }
        }
        lhs = toA ? spc_a : spc_rd(dst);
        u8 r = 0;
        switch (kind) { case 0: r = lhs | rhs; snz(r); break; case 1: r = lhs & rhs; snz(r); break; case 2: r = lhs ^ rhs; snz(r); break;
        case 3: s_cmp(lhs, rhs); return cyc; case 4: r = s_adc(lhs, rhs); break; default: r = s_sbc(lhs, rhs); break; }
        if (toA) spc_a = r; else spc_wr(dst, r);
        return cyc;
    }
    if ((op & 0x0F) == 0x02) { d = sfetch(); u16 ad = sdp(d); v = spc_rd(ad); int bit = op >> 5; if (op & 0x10) v &= ~(1 << bit); else v |= (1 << bit); spc_wr(ad, v); return 4; }
    if ((op & 0x0F) == 0x03) { d = sfetch(); signed char r = sfetch(); v = spc_rd(sdp(d)); int bit = op >> 5; int set = (v >> bit) & 1; if ((op & 0x10) ? !set : set) { spc_pc += r; return 7; } return 5; }
    if ((op & 0x0F) == 0x01) { int n = op >> 4; spush(spc_pc >> 8); spush(spc_pc & 0xFF); spc_pc = spc_rd(0xFFDE - 2 * n) | (spc_rd(0xFFDF - 2 * n) << 8); return 8; }
    switch (op) {
    // MOV loads
    case 0xE8: spc_a = sfetch(); snz(spc_a); break;
    case 0xE6: spc_a = spc_rd(sdp(spc_x)); snz(spc_a); cyc = 3; break;
    case 0xBF: spc_a = spc_rd(sdp(spc_x)); spc_x++; snz(spc_a); cyc = 4; break;
    case 0xE4: spc_a = spc_rd(sdp(sfetch())); snz(spc_a); cyc = 3; break;
    case 0xF4: spc_a = spc_rd(sdp(sfetch() + spc_x)); snz(spc_a); cyc = 4; break;
    case 0xE5: spc_a = spc_rd(sfetch16()); snz(spc_a); cyc = 4; break;
    case 0xF5: spc_a = spc_rd(sfetch16() + spc_x); snz(spc_a); cyc = 5; break;
    case 0xF6: spc_a = spc_rd(sfetch16() + spc_y); snz(spc_a); cyc = 5; break;
    case 0xE7: d = sfetch(); a16 = spc_rd(sdp(d + spc_x)) | (spc_rd(sdp(d + spc_x + 1)) << 8); spc_a = spc_rd(a16); snz(spc_a); cyc = 6; break;
    case 0xF7: d = sfetch(); a16 = spc_rd(sdp(d)) | (spc_rd(sdp(d + 1)) << 8); spc_a = spc_rd(a16 + spc_y); snz(spc_a); cyc = 6; break;
    case 0xCD: spc_x = sfetch(); snz(spc_x); break;
    case 0xF8: spc_x = spc_rd(sdp(sfetch())); snz(spc_x); cyc = 3; break;
    case 0xF9: spc_x = spc_rd(sdp(sfetch() + spc_y)); snz(spc_x); cyc = 4; break;
    case 0xE9: spc_x = spc_rd(sfetch16()); snz(spc_x); cyc = 4; break;
    case 0x8D: spc_y = sfetch(); snz(spc_y); break;
    case 0xEB: spc_y = spc_rd(sdp(sfetch())); snz(spc_y); cyc = 3; break;
    case 0xFB: spc_y = spc_rd(sdp(sfetch() + spc_x)); snz(spc_y); cyc = 4; break;
    case 0xEC: spc_y = spc_rd(sfetch16()); snz(spc_y); cyc = 4; break;
    // MOV stores
    case 0xC6: spc_wr(sdp(spc_x), spc_a); cyc = 4; break;
    case 0xAF: spc_wr(sdp(spc_x), spc_a); spc_x++; cyc = 4; break;
    case 0xC4: spc_wr(sdp(sfetch()), spc_a); cyc = 4; break;
    case 0xD4: spc_wr(sdp(sfetch() + spc_x), spc_a); cyc = 5; break;
    case 0xC5: spc_wr(sfetch16(), spc_a); cyc = 5; break;
    case 0xD5: spc_wr(sfetch16() + spc_x, spc_a); cyc = 6; break;
    case 0xD6: spc_wr(sfetch16() + spc_y, spc_a); cyc = 6; break;
    case 0xC7: d = sfetch(); a16 = spc_rd(sdp(d + spc_x)) | (spc_rd(sdp(d + spc_x + 1)) << 8); spc_wr(a16, spc_a); cyc = 7; break;
    case 0xD7: d = sfetch(); a16 = spc_rd(sdp(d)) | (spc_rd(sdp(d + 1)) << 8); spc_wr(a16 + spc_y, spc_a); cyc = 7; break;
    case 0xD8: spc_wr(sdp(sfetch()), spc_x); cyc = 4; break;
    case 0xD9: spc_wr(sdp(sfetch() + spc_y), spc_x); cyc = 5; break;
    case 0xC9: spc_wr(sfetch16(), spc_x); cyc = 5; break;
    case 0xCB: spc_wr(sdp(sfetch()), spc_y); cyc = 4; break;
    case 0xDB: spc_wr(sdp(sfetch() + spc_x), spc_y); cyc = 5; break;
    case 0xCC: spc_wr(sfetch16(), spc_y); cyc = 5; break;
    case 0x7D: spc_a = spc_x; snz(spc_a); break;
    case 0xDD: spc_a = spc_y; snz(spc_a); break;
    case 0x5D: spc_x = spc_a; snz(spc_x); break;
    case 0xFD: spc_y = spc_a; snz(spc_y); break;
    case 0x9D: spc_x = spc_sp; snz(spc_x); break;
    case 0xBD: spc_sp = spc_x; break;
    case 0xFA: { u8 s = sfetch(); u8 dd = sfetch(); spc_wr(sdp(dd), spc_rd(sdp(s))); cyc = 5; break; }
    case 0x8F: { u8 im = sfetch(); u8 dd = sfetch(); spc_wr(sdp(dd), im); cyc = 5; break; }
    // CMP X/Y
    case 0xC8: s_cmp(spc_x, sfetch()); break;
    case 0x3E: s_cmp(spc_x, spc_rd(sdp(sfetch()))); cyc = 3; break;
    case 0x1E: s_cmp(spc_x, spc_rd(sfetch16())); cyc = 4; break;
    case 0xAD: s_cmp(spc_y, sfetch()); break;
    case 0x7E: s_cmp(spc_y, spc_rd(sdp(sfetch()))); cyc = 3; break;
    case 0x5E: s_cmp(spc_y, spc_rd(sfetch16())); cyc = 4; break;
    // INC/DEC
    case 0xBC: spc_a++; snz(spc_a); break;
    case 0x9C: spc_a--; snz(spc_a); break;
    case 0x3D: spc_x++; snz(spc_x); break;
    case 0x1D: spc_x--; snz(spc_x); break;
    case 0xFC: spc_y++; snz(spc_y); break;
    case 0xDC: spc_y--; snz(spc_y); break;
    case 0xAB: a16 = sdp(sfetch()); v = spc_rd(a16) + 1; spc_wr(a16, v); snz(v); cyc = 4; break;
    case 0x8B: a16 = sdp(sfetch()); v = spc_rd(a16) - 1; spc_wr(a16, v); snz(v); cyc = 4; break;
    case 0xBB: a16 = sdp(sfetch() + spc_x); v = spc_rd(a16) + 1; spc_wr(a16, v); snz(v); cyc = 5; break;
    case 0x9B: a16 = sdp(sfetch() + spc_x); v = spc_rd(a16) - 1; spc_wr(a16, v); snz(v); cyc = 5; break;
    case 0xAC: a16 = sfetch16(); v = spc_rd(a16) + 1; spc_wr(a16, v); snz(v); cyc = 5; break;
    case 0x8C: a16 = sfetch16(); v = spc_rd(a16) - 1; spc_wr(a16, v); snz(v); cyc = 5; break;
    // shifts
    case 0x1C: spc_psw = (spc_psw & ~SF_C) | (spc_a >> 7); spc_a <<= 1; snz(spc_a); break;
    case 0x5C: spc_psw = (spc_psw & ~SF_C) | (spc_a & 1); spc_a >>= 1; snz(spc_a); break;
    case 0x3C: { int c = spc_psw & SF_C; spc_psw = (spc_psw & ~SF_C) | (spc_a >> 7); spc_a = (spc_a << 1) | c; snz(spc_a); break; }
    case 0x7C: { int c = spc_psw & SF_C; spc_psw = (spc_psw & ~SF_C) | (spc_a & 1); spc_a = (spc_a >> 1) | (c << 7); snz(spc_a); break; }
    case 0x0B: case 0x4B: case 0x2B: case 0x6B: case 0x1B: case 0x5B: case 0x3B: case 0x7B: case 0x0C: case 0x4C: case 0x2C: case 0x6C: {
        if ((op & 0x0F) == 0x0B) a16 = sdp(sfetch() + ((op & 0x10) ? spc_x : 0)); else a16 = sfetch16();
        v = spc_rd(a16); int c = spc_psw & SF_C; int k = (op >> 5) & 3; // 0 asl 1 rol 2 lsr 3 ror
        if (k == 0) { spc_psw = (spc_psw & ~SF_C) | (v >> 7); v <<= 1; }
        else if (k == 1) { spc_psw = (spc_psw & ~SF_C) | (v >> 7); v = (v << 1) | c; }
        else if (k == 2) { spc_psw = (spc_psw & ~SF_C) | (v & 1); v >>= 1; }
        else { spc_psw = (spc_psw & ~SF_C) | (v & 1); v = (v >> 1) | (c << 7); }
        spc_wr(a16, v); snz(v); cyc = 5; break; }
    case 0x9F: spc_a = (spc_a >> 4) | (spc_a << 4); snz(spc_a); cyc = 5; break;
    // 16-bit
    case 0xBA: d = sfetch(); spc_a = spc_rd(sdp(d)); spc_y = spc_rd(sdp(d + 1)); spc_psw = (spc_psw & ~(SF_N | SF_Z)) | (spc_y & 0x80) | ((spc_a | spc_y) ? 0 : SF_Z); cyc = 5; break;
    case 0xDA: d = sfetch(); spc_wr(sdp(d), spc_a); spc_wr(sdp(d + 1), spc_y); cyc = 5; break;
    case 0x3A: case 0x1A: { d = sfetch(); u16 w = spc_rd(sdp(d)) | (spc_rd(sdp(d + 1)) << 8); w += (op == 0x3A) ? 1 : -1; spc_wr(sdp(d), w & 0xFF); spc_wr(sdp(d + 1), w >> 8); spc_psw = (spc_psw & ~(SF_N | SF_Z)) | ((w >> 8) & 0x80) | (w ? 0 : SF_Z); cyc = 6; break; }
    case 0x7A: case 0x9A: case 0x5A: { d = sfetch(); u16 w = spc_rd(sdp(d)) | (spc_rd(sdp(d + 1)) << 8); u16 ya = spc_a | (spc_y << 8); u32 r;
        if (op == 0x7A) { r = ya + w; spc_psw = (spc_psw & ~(SF_C | SF_V)) | (r > 0xFFFF ? SF_C : 0) | ((~(ya ^ w) & (ya ^ r) & 0x8000) ? SF_V : 0); }
        else { r = (u32)ya - w; spc_psw = (spc_psw & ~SF_C) | (ya >= w ? SF_C : 0); if (op == 0x9A) spc_psw = (spc_psw & ~SF_V) | (((ya ^ w) & (ya ^ r) & 0x8000) ? SF_V : 0); }
        r &= 0xFFFF; spc_psw = (spc_psw & ~(SF_N | SF_Z)) | ((r >> 8) & 0x80) | (r ? 0 : SF_Z);
        if (op != 0x5A) { spc_a = r & 0xFF; spc_y = r >> 8; } cyc = 5; break; }
    case 0xCF: { u16 r = spc_y * spc_a; spc_a = r & 0xFF; spc_y = r >> 8; snz(spc_y); cyc = 9; break; }
    case 0x9E: { u16 ya = spc_a | (spc_y << 8); if (spc_x) { spc_a = ya / spc_x; spc_y = ya % spc_x; } else { spc_a = 0xFF; spc_y = 0xFF; } snz(spc_a); cyc = 12; break; }
    // branches
    case 0x2F: case 0xF0: case 0xD0: case 0xB0: case 0x90: case 0x70: case 0x50: case 0x30: case 0x10: {
        signed char r = sfetch(); int t;
        switch (op) { case 0x2F: t = 1; break; case 0xF0: t = spc_psw & SF_Z; break; case 0xD0: t = !(spc_psw & SF_Z); break;
        case 0xB0: t = spc_psw & SF_C; break; case 0x90: t = !(spc_psw & SF_C); break; case 0x70: t = spc_psw & SF_V; break;
        case 0x50: t = !(spc_psw & SF_V); break; case 0x30: t = spc_psw & SF_N; break; default: t = !(spc_psw & SF_N); }
        if (t) { spc_pc += r; cyc = 4; } break; }
    case 0x2E: { d = sfetch(); signed char r = sfetch(); if (spc_a != spc_rd(sdp(d))) { spc_pc += r; cyc = 7; } else cyc = 5; break; }
    case 0xDE: { d = sfetch(); signed char r = sfetch(); if (spc_a != spc_rd(sdp(d + spc_x))) { spc_pc += r; cyc = 8; } else cyc = 6; break; }
    case 0x6E: { d = sfetch(); signed char r = sfetch(); v = spc_rd(sdp(d)) - 1; spc_wr(sdp(d), v); if (v) { spc_pc += r; cyc = 7; } else cyc = 5; break; }
    case 0xFE: { signed char r = sfetch(); spc_y--; if (spc_y) { spc_pc += r; cyc = 6; } else cyc = 4; break; }
    case 0x5F: spc_pc = sfetch16(); cyc = 3; break;
    case 0x1F: a16 = sfetch16() + spc_x; spc_pc = spc_rd(a16) | (spc_rd(a16 + 1) << 8); cyc = 6; break;
    case 0x3F: a16 = sfetch16(); spush(spc_pc >> 8); spush(spc_pc & 0xFF); spc_pc = a16; cyc = 8; break;
    case 0x6F: spc_pc = spull(); spc_pc |= spull() << 8; cyc = 5; break;
    case 0x7F: spc_psw = spull(); spc_pc = spull(); spc_pc |= spull() << 8; cyc = 6; break;
    case 0x2D: spush(spc_a); cyc = 4; break; case 0x4D: spush(spc_x); cyc = 4; break; case 0x6D: spush(spc_y); cyc = 4; break; case 0x0D: spush(spc_psw); cyc = 4; break;
    case 0xAE: spc_a = spull(); cyc = 4; break; case 0xCE: spc_x = spull(); cyc = 4; break; case 0xEE: spc_y = spull(); cyc = 4; break; case 0x8E: spc_psw = spull(); cyc = 4; break;
    case 0x60: spc_psw &= ~SF_C; break; case 0x80: spc_psw |= SF_C; break; case 0xED: spc_psw ^= SF_C; cyc = 3; break;
    case 0xE0: spc_psw &= ~(SF_V | SF_H); break; case 0x20: spc_psw &= ~SF_P; break; case 0x40: spc_psw |= SF_P; break;
    case 0xA0: spc_psw |= SF_I; cyc = 3; break; case 0xC0: spc_psw &= ~SF_I; cyc = 3; break;
    case 0x00: break;
    default:
        if (spc_bad++ < 3) { fprintf(stderr, "SPC: unimplemented opcode %02X at %04X (frame %d)\n", op, pc0, frame);
            for (int i = 0; i < 32; i++) fprintf(stderr, " %04X", spchist[(spchi + i) & 31]); fprintf(stderr, "\n"); }
        spc_pc = pc0; return 2;
    }
    return cyc;
}

// ---- DSP
typedef struct { int on; u16 addr; int brrpos; s16 buf[16]; int bufpos; int prev1, prev2; u32 pitchcnt; int env; int envstate; int envcnt; u8 hdr; int end; int samples[4]; s16 last; int bufvalid; int kon_delay; } Voice;
static Voice vo[8];
static u8 endx = 0; static u16 noise = 0x4000;
static FILE *wavf = NULL; static long wav_samples = 0;
static long long dsp_clock = 0; // in SPC cycles; 32 cycles per sample
static double peak_level = 0; static double voice_energy[8];
static int kon_count[8]; static int srcn_played[256];
static void brr_decode_block(Voice *v) {
    u8 h = aram[v->addr]; v->hdr = h;
    int shift = h >> 4, filt = (h >> 2) & 3;
    for (int i = 0; i < 16; i++) {
        u8 byte = aram[(u16)(v->addr + 1 + i / 2)];
        int n = (i & 1) ? (byte & 15) : (byte >> 4);
        if (n >= 8) n -= 16;
        int s = shift <= 12 ? ((n << shift) >> 1) : (n < 0 ? -2048 : 0);
        int p1 = v->prev1, p2 = v->prev2;
        switch (filt) {
        case 1: s += p1 + ((-p1) >> 4); break;
        case 2: s += (p1 << 1) + ((-((p1 << 1) + p1)) >> 5) - p2 + ((p2) >> 4); break;
        case 3: s += (p1 << 1) + ((-(p1 + (p1 << 2) + (p1 << 3))) >> 6) - p2 + (((p2 << 1) + p2) >> 4); break;
        }
        if (s > 32767) s = 32767; if (s < -32768) s = -32768;
        v->prev2 = p1; v->prev1 = (s16)(s << 1) >> 1;
        v->buf[i] = (s16)(s << 1);
    }
}
static const int rate_tab[32] = {0,2048,1536,1280,1024,768,640,512,384,320,256,192,160,128,96,80,64,48,40,32,24,20,16,12,10,8,6,5,4,3,2,1};
static void env_tick(Voice *v, int i) {
    u8 adsr1 = dsp[i * 16 + 5], adsr2 = dsp[i * 16 + 6], gain = dsp[i * 16 + 7];
    int rate;
    if (v->envstate == 3) { v->env -= 8; if (v->env < 0) v->env = 0; return; } // release
    if (adsr1 & 0x80) {
        if (v->envstate == 0) { rate = (adsr1 & 15) * 2 + 1; if (++v->envcnt >= (rate_tab[rate]?rate_tab[rate]:1<<30)) { v->envcnt = 0; v->env += (rate == 31) ? 1024 : 32; } if (v->env >= 0x7E0) { v->env = 0x7FF; v->envstate = 1; } }
        else if (v->envstate == 1) { rate = ((adsr1 >> 4) & 7) * 2 + 16; if (++v->envcnt >= rate_tab[rate]) { v->envcnt = 0; v->env -= ((v->env - 1) >> 8) + 1; }
            if ((v->env >> 8) <= (adsr2 >> 5)) v->envstate = 2; }
        else { rate = adsr2 & 31; if (rate && ++v->envcnt >= rate_tab[rate]) { v->envcnt = 0; v->env -= ((v->env - 1) >> 8) + 1; } }
    } else {
        if (!(gain & 0x80)) v->env = (gain & 0x7F) << 4;
        else { int mode = (gain >> 5) & 3; rate = gain & 31;
            if (rate && ++v->envcnt >= rate_tab[rate]) { v->envcnt = 0;
                if (mode == 0) v->env -= 32; else if (mode == 1) v->env -= ((v->env - 1) >> 8) + 1; else if (mode == 2) v->env += 32; else v->env += (v->env < 0x600) ? 32 : 8; } }
    }
    if (v->env < 0) v->env = 0; if (v->env > 0x7FF) v->env = 0x7FF;
}
static void dsp_write(u8 a, u8 v) {
    dsp[a] = v;
    if (a == 0x4C) { // KON
        for (int i = 0; i < 8; i++) if (v & (1 << i)) {
            Voice *vv = &vo[i]; u8 srcn = dsp[i * 16 + 4]; u16 dir = dsp[0x5D] << 8;
            vv->addr = aram[(u16)(dir + srcn * 4)] | (aram[(u16)(dir + srcn * 4 + 1)] << 8);
            vv->on = 1; vv->prev1 = vv->prev2 = 0; vv->pitchcnt = 0; vv->env = 0; vv->envstate = 0; vv->envcnt = 0; vv->bufpos = 0;
            brr_decode_block(vv); endx &= ~(1 << i); kon_count[i]++; srcn_played[srcn]++;
            memset(vv->samples, 0, sizeof vv->samples);
        }
    }
    if (a == 0x5C) { for (int i = 0; i < 8; i++) if (v & (1 << i)) vo[i].envstate = 3; }
    if (a == 0x7C) endx = 0;
    if (a == 0x6C && !(v & 0x20)) WARN("DSP echo writes enabled (FLG=%02X) ESA=%02X EDL=%02X", v, dsp[0x6D], dsp[0x7D]);
}
static void wav_write_header(FILE *f, long n) {
    fseek(f, 0, SEEK_SET);
    u32 datasz = n * 4; u32 riff = 36 + datasz;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    u32 sz = 16; u16 fmt = 1, ch = 2; u32 sr = 32000, br = 32000 * 4; u16 ba = 4, bps = 16;
    fwrite(&sz, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bps, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&datasz, 4, 1, f);
}
static void dsp_sample(void) {
    int outl = 0, outr = 0;
    int flg = dsp[0x6C];
    int nrate = flg & 31; static int ncnt = 0;
    if (nrate && ++ncnt >= rate_tab[nrate]) { ncnt = 0; int fb = ((noise << 13) ^ (noise << 14)) & 0x4000; noise = fb | (noise >> 1); }
    for (int i = 0; i < 8; i++) {
        Voice *v = &vo[i]; if (!v->on) continue;
        env_tick(v, i);
        int pitch = (dsp[i * 16 + 2] | (dsp[i * 16 + 3] << 8)) & 0x3FFF;
        int idx = v->pitchcnt >> 12; int frac = v->pitchcnt & 0xFFF;
        int s0 = v->buf[idx & 15];
        int s1 = (idx + 1 < 16) ? v->buf[idx + 1] : s0;
        int s = s0 + (((s1 - s0) * frac) >> 12);
        if (dsp[0x3D] & (1 << i)) s = (s16)(noise << 1);
        s = (s * v->env) >> 11;
        voice_energy[i] += fabs((double)s);
        int vl = (signed char)dsp[i * 16], vr = (signed char)dsp[i * 16 + 1];
        outl += (s * vl) >> 7; outr += (s * vr) >> 7;
        v->pitchcnt += pitch;
        while ((v->pitchcnt >> 12) >= 16) {
            v->pitchcnt -= 16 << 12;
            u8 h = v->hdr;
            if (h & 1) { endx |= 1 << i;
                if (h & 2) { u8 srcn = dsp[i * 16 + 4]; u16 dir = dsp[0x5D] << 8; v->addr = aram[(u16)(dir + srcn * 4 + 2)] | (aram[(u16)(dir + srcn * 4 + 3)] << 8); }
                else { v->on = 0; v->env = 0; break; } }
            else v->addr += 9;
            brr_decode_block(v);
        }
        if (v->envstate == 3 && v->env == 0) v->on = 0;
        dsp[i * 16 + 8] = v->env >> 4; dsp[i * 16 + 9] = (s >> 8) & 0xFF;
    }
    dsp[0x7C] = endx;
    int ml = (signed char)dsp[0x0C], mr = (signed char)dsp[0x1C];
    outl = (outl * ml) >> 7; outr = (outr * mr) >> 7;
    if (flg & 0x40) outl = outr = 0;
    if (outl > 32767) outl = 32767; if (outl < -32768) outl = -32768;
    if (outr > 32767) outr = 32767; if (outr < -32768) outr = -32768;
    if (abs(outl) > peak_level) peak_level = abs(outl);
    if (wavf) { s16 o[2] = {(s16)outl, (s16)outr}; fwrite(o, 2, 2, wavf); wav_samples++; }
}
static void spc_run_until(long long target_master) {
    while (spc_master_done < target_master) {
        int c = spc_step();
        spc_cycles += c;
        // timers
        for (int t = 0; t < 3; t++) {
            int div = t == 2 ? 16 : 128;
            tmr_div[t] += c;
            while (tmr_div[t] >= div) { tmr_div[t] -= div;
                if (tmr_en[t]) { tmr_count[t]++; if (tmr_count[t] == tmr_target[t] || (tmr_target[t] == 0 && tmr_count[t] == 0)) { tmr_count[t] = 0; tmr_out[t] = (tmr_out[t] + 1) & 15; } } }
        }
        dsp_clock += c;
        while (dsp_clock >= 32) { dsp_clock -= 32; dsp_sample(); }
        spc_master_done += c * spc_master_ratio;
    }
}
static void spc_catchup(void) { spc_run_until(master + cyc_acc); }

// ================================================================== renderer
static inline void cg_rgb(int idx, u8 *out) {
    u16 c = cgram[idx * 2] | (cgram[idx * 2 + 1] << 8);
    int br = inidisp & 15;
    out[0] = ((c & 31) * 255 / 31) * br / 15; out[1] = (((c >> 5) & 31) * 255 / 31) * br / 15; out[2] = (((c >> 10) & 31) * 255 / 31) * br / 15;
}
// returns palette index (0 = transparent) and priority
static int bg_pixel(int bg, int x, int y, int bpp, int *prio) {
    int sc = bgsc[bg]; u16 mapbase = (sc & 0xFC) << 8; // word addr
    int nbase = (bg < 2 ? (bgnba[0] >> (bg * 4)) : (bgnba[1] >> ((bg - 2) * 4))) & 15; u16 chrbase = nbase << 12;
    int px = (x + bghofs[bg]) & 0x3FF, py = (y + bgvofs[bg]) & 0x3FF;
    int tx = px >> 3, ty = py >> 3;
    u16 maddr = mapbase;
    int sx = sc & 1, sy = (sc >> 1) & 1;
    if ((tx & 32) && sx) maddr += 0x400;
    if ((ty & 32) && sy) maddr += sx ? 0x800 : 0x400;
    maddr += ((ty & 31) << 5) | (tx & 31);
    u16 ent = vram[(maddr << 1) & 0xFFFF] | (vram[((maddr << 1) + 1) & 0xFFFF] << 8);
    int tile = ent & 0x3FF, pal = (ent >> 10) & 7; *prio = (ent >> 13) & 1;
    int fx = px & 7, fy = py & 7;
    if (ent & 0x4000) fx = 7 - fx;
    if (ent & 0x8000) fy = 7 - fy;
    u16 taddr = chrbase + tile * (bpp * 4) + fy; // words
    int bit = 7 - fx, c = 0;
    u8 p0 = vram[(taddr << 1) & 0xFFFF], p1 = vram[((taddr << 1) + 1) & 0xFFFF];
    c = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1);
    if (bpp == 4) { u16 t2 = taddr + 8; u8 p2 = vram[(t2 << 1) & 0xFFFF], p3 = vram[((t2 << 1) + 1) & 0xFFFF];
        c |= (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3); }
    if (!c) return 0;
    return bpp == 4 ? pal * 16 + c : pal * 4 + c;
}
static u8 objline_col[256], objline_pri[256];
static void render_objs(int y) {
    memset(objline_col, 0, 256);
    static const int sizes[8][2][2] = {{{8,8},{16,16}},{{8,8},{32,32}},{{8,8},{64,64}},{{16,16},{32,32}},{{16,16},{64,64}},{{32,32},{64,64}},{{16,32},{32,64}},{{16,32},{32,32}}};
    int sz = obsel >> 5; u16 base = (obsel & 7) << 13; u16 gap = (((obsel >> 3) & 3) + 1) << 12;
    int count = 0, tiles = 0;
    int list[32]; int n = 0;
    for (int i = 0; i < 128; i++) {
        int hi = (oam[0x200 + i / 4] >> ((i & 3) * 2)) & 3;
        int big = hi >> 1; int w = sizes[sz][big][0], h = sizes[sz][big][1];
        int sy = oam[i * 4 + 1];
        int dy = (y - sy) & 0xFF;
        if (dy >= h) continue;
        int sx = oam[i * 4] | ((hi & 1) << 8); if (sx >= 256) sx -= 512;
        if (sx <= -w) { continue; }
        if (n < 32) list[n++] = i; else { count++; }
    }
    if (count) spr_overflow_lines++;
    if (getenv("OBJDBG") && frame == atoi(getenv("OBJDBG")) && y == 126) { fprintf(stderr, "objdbg line %d n=%d obsel=%02x tm=%02x mode=%d bg2h=%d bg2v=%d hdma_en=%02x\n", y, n, obsel, tm, bgmode&7, bghofs[1], bgvofs[1], hdma_en); for (int k = 0; k < 6; k++) fprintf(stderr, " oam%d: %02x %02x %02x %02x hi=%02x\n", k, oam[k*4], oam[k*4+1], oam[k*4+2], oam[k*4+3], oam[0x200]); }
    // draw in reverse order so lower index wins
    for (int k = n - 1; k >= 0; k--) {
        int i = list[k];
        int hi = (oam[0x200 + i / 4] >> ((i & 3) * 2)) & 3;
        int big = hi >> 1; int w = sizes[sz][big][0], h = sizes[sz][big][1];
        int sx = oam[i * 4] | ((hi & 1) << 8); if (sx >= 256) sx -= 512;
        int sy = oam[i * 4 + 1];
        int tile = oam[i * 4 + 2] | ((oam[i * 4 + 3] & 1) << 8);
        u8 at = oam[i * 4 + 3]; int pal = (at >> 1) & 7, pri = (at >> 4) & 3;
        int dy = (y - sy) & 0xFF; if (at & 0x80) dy = h - 1 - dy;
        for (int px = 0; px < w; px++) {
            int X = sx + px; if (X < 0 || X > 255) continue;
            tiles += (px % 8 == 0);
            int dx = (at & 0x40) ? w - 1 - px : px;
            int t = tile; int trow = (t >> 4) & 15 ; int tcol = t & 15;
            int tt = (t & 0x100) | ((((trow + dy / 8) & 15) << 4)) | ((tcol + dx / 8) & 15);
            u16 taddr = base + ((tt & 0x100) ? gap : 0) + (tt & 0xFF) * 16 + (dy & 7);
            int bit = 7 - (dx & 7);
            u8 p0 = vram[(taddr << 1) & 0xFFFF], p1 = vram[((taddr << 1) + 1) & 0xFFFF];
            u8 p2 = vram[((taddr + 8) << 1) & 0xFFFF], p3 = vram[(((taddr + 8) << 1) + 1) & 0xFFFF];
            int c = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1) | (((p2 >> bit) & 1) << 2) | (((p3 >> bit) & 1) << 3);
            if (c) { objline_col[X] = 128 + pal * 16 + c; objline_pri[X] = pri; }
        }
    }
    if (tiles > 34) spr_time_overflow_lines++;
}

static inline int sext13(int v) { v &= 0x1FFF; return v & 0x1000 ? v - 0x2000 : v; }
static int win_mask(int sel, int logic, int x) {
    // sel: 4 bits (w1inv,w1en,w2inv,w2en)
    int w1en = sel & 2, w2en = sel & 8;
    if (!w1en && !w2en) return 0;
    int a = (x >= w1l && x <= w1r); if (sel & 1) a = !a;
    int b = (x >= w2l && x <= w2r); if (sel & 4) b = !b;
    if (w1en && !w2en) return a;
    if (w2en && !w1en) return b;
    switch (logic & 3) { case 0: return a | b; case 1: return a & b; case 2: return a ^ b; default: return !(a ^ b); }
}
static int layer_win(int layer, int x) {
    int sel, logic;
    switch (layer) {
    case 0: sel = w12sel & 15; logic = wbglog; break;
    case 1: sel = w12sel >> 4; logic = wbglog >> 2; break;
    case 2: sel = w34sel & 15; logic = wbglog >> 4; break;
    case 3: sel = w34sel >> 4; logic = wbglog >> 6; break;
    case 4: sel = wobjsel_r & 15; logic = wobjlog; break;
    default: sel = wobjsel_r >> 4; logic = wobjlog >> 2; break;
    }
    return win_mask(sel, logic, x);
}
static int m7_pixel(int x, int y) {
    int hofs = sext13(m7hofs), vofs = sext13(m7vofs), cx = sext13(m7x), cy = sext13(m7y);
    int sx = (m7sel & 1) ? 255 - x : x; int sy = (m7sel & 2) ? 255 - y : y;
    int h = hofs - cx, v = vofs - cy;
    if (h < -1024 || h > 1023) h = (h & 0x3FF) | ((h < 0) ? -1024 : 0);
    int xx = ((m7a * h) & ~63) + ((m7b * v) & ~63) + ((m7b * sy) & ~63) + (cx << 8) + m7a * sx;
    int yy = ((m7c * h) & ~63) + ((m7d * v) & ~63) + ((m7d * sy) & ~63) + (cy << 8) + m7c * sx;
    int px = xx >> 8, py = yy >> 8;
    int outside = (px < 0 || px > 1023 || py < 0 || py > 1023);
    int tile;
    if (outside) {
        int mode = m7sel >> 6;
        if (mode == 2) return 0;
        if (mode == 3) tile = 0; else { px &= 1023; py &= 1023; tile = vram[(((py >> 3) * 128 + (px >> 3)) << 1)]; }
    } else tile = vram[(((py >> 3) * 128 + (px >> 3)) << 1)];
    return vram[((tile * 64 + (py & 7) * 8 + (px & 7)) << 1) + 1];
}
// layer ids: 0-3 BG, 4 OBJ, 5 backdrop
static int resolve(int x, int y, int mask, int winmask, int *layer, int *objpal) {
    int mode = bgmode & 7; int bg3hi = (bgmode & 8) != 0;
    *layer = 5; *objpal = 0;
    int oc = (mask & 16) && !((winmask & 16) && layer_win(4, x)) ? objline_col[x] : 0; int op = objline_pri[x];
    if (mode == 7) {
        int c1 = (mask & 1) && !((winmask & 1) && layer_win(0, x)) ? m7_pixel(x, y) : 0;
        if (oc && op >= 1) { *layer = 4; *objpal = (oc - 128) >> 4; return oc; }
        if (c1) { *layer = 0; return c1; }
        if (oc) { *layer = 4; *objpal = (oc - 128) >> 4; return oc; }
        return 0;
    }
    int p1 = 0, p2 = 0, p3 = 0;
    int c1 = (mask & 1) && !((winmask & 1) && layer_win(0, x)) ? bg_pixel(0, x, y, mode == 0 ? 2 : 4, &p1) : 0;
    int c2 = (mask & 2) && !((winmask & 2) && layer_win(1, x)) ? bg_pixel(1, x, y, mode == 0 ? 2 : 4, &p2) : 0;
    int c3 = (mask & 4) && !((winmask & 4) && layer_win(2, x)) ? bg_pixel(2, x, y, 2, &p3) : 0;
    if (mode == 0) { if (c2) c2 += 32; if (c3) c3 += 64; }
#define RET(c, l) do { *layer = l; if (l == 4) *objpal = ((c) - 128) >> 4; return c; } while (0)
    if (c3 && p3 && bg3hi) RET(c3, 2);
    if (oc && op == 3) RET(oc, 4);
    if (c1 && p1) RET(c1, 0);
    if (c2 && p2) RET(c2, 1);
    if (oc && op == 2) RET(oc, 4);
    if (c1) RET(c1, 0);
    if (c2) RET(c2, 1);
    if (oc && op == 1) RET(oc, 4);
    if (c3 && p3) RET(c3, 2);
    if (oc && op == 0) RET(oc, 4);
    if (c3) RET(c3, 2);
    return 0;
#undef RET
}
static inline u16 cgcol(int idx) { return cgram[idx * 2] | (cgram[idx * 2 + 1] << 8); }
static void render_line(int y) {
    if (y >= 224) return;
    if (inidisp & 0x80) { memset(fb[y], 0, 256 * 3); return; }
    render_objs(y);
    int br = inidisp & 15;
    for (int x = 0; x < 256; x++) {
        int ml, mp, sl, sp;
        int mc = resolve(x, y, tm, tmw, &ml, &mp);
        if (getenv("OBJDBG") && frame == atoi(getenv("OBJDBG")) && y == 126 && x == 120) fprintf(stderr, "px120: oc=%d pri=%d mc=%d ml=%d inidisp=%02x\n", objline_col[x], objline_pri[x], mc, ml, inidisp);
        u16 col = cgcol(mc);
        // color window
        int cw = layer_win(5, x);
        int clipreg = (cgwsel >> 6) & 3, prevreg = (cgwsel >> 4) & 3;
        int clip = clipreg == 3 || (clipreg == 1 && !cw) || (clipreg == 2 && cw);
        int prevent = prevreg == 3 || (prevreg == 1 && !cw) || (prevreg == 2 && cw);
        if (clip) col = 0;
        int en = (ml == 5) ? (cgadsub & 0x20) : (ml == 4) ? ((cgadsub & 0x10) && mp >= 4) : (cgadsub & (1 << ml));
        if (en && !prevent) {
            u16 sc; int half = (cgadsub & 0x40) != 0;
            if (cgwsel & 2) {
                int scc = resolve(x, y, ts, tsw, &sl, &sp);
                if (sl == 5) { sc = coldata_r | (coldata_g << 5) | (coldata_b << 10); half = half && 0; if (cgadsub & 0x40) half = 1; }
                else sc = cgcol(scc);
            } else sc = coldata_r | (coldata_g << 5) | (coldata_b << 10);
            if (clip) half = 0;
            int r = col & 31, g = (col >> 5) & 31, b = (col >> 10) & 31;
            int r2 = sc & 31, g2 = (sc >> 5) & 31, b2 = (sc >> 10) & 31;
            if (cgadsub & 0x80) { r -= r2; g -= g2; b -= b2; if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0; if (half) { r >>= 1; g >>= 1; b >>= 1; } }
            else { r += r2; g += g2; b += b2; if (half) { r >>= 1; g >>= 1; b >>= 1; } if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; }
            col = r | (g << 5) | (b << 10);
        }
        fb[y][x][0] = ((col & 31) * 255 / 31) * br / 15; fb[y][x][1] = (((col >> 5) & 31) * 255 / 31) * br / 15; fb[y][x][2] = (((col >> 10) & 31) * 255 / 31) * br / 15;
    }
}
// ---------------------------------------------------------------- HDMA
static void hdma_transfer(int c) {
    u8 *d = dmaregs[c]; u8 ctrl = d[0];
    static const int len[8] = {1,2,2,4,4,4,2,4};
    static const int pat[8][4] = {{0,0,0,0},{0,1,0,1},{0,0,0,0},{0,0,1,1},{0,1,2,3},{0,1,0,1},{0,0,0,0},{0,0,1,1}};
    for (int i = 0; i < len[ctrl & 7]; i++) {
        u32 src;
        if (ctrl & 0x40) { u16 ia = d[5] | (d[6] << 8); src = (d[7] << 16) | ia; ia++; d[5] = ia & 0xFF; d[6] = ia >> 8; }
        else { src = (d[4] << 16) | hdma_tbl[c]; hdma_tbl[c]++; }
        u8 v = bus_read(src);
        bus_write(0x800000 | (0x2100 | (u8)(d[1] + pat[ctrl & 7][i])), v);
        cyc_acc += 8;
    }
}
static void hdma_load_counter(int c) {
    u8 *d = dmaregs[c];
    u8 n = bus_read((d[4] << 16) | hdma_tbl[c]); hdma_tbl[c]++;
    hdma_cnt[c] = n;
    if (!n) { hdma_active &= ~(1 << c); return; }
    if (d[0] & 0x40) { d[5] = bus_read((d[4] << 16) | hdma_tbl[c]); hdma_tbl[c]++; d[6] = bus_read((d[4] << 16) | hdma_tbl[c]); hdma_tbl[c]++; }
    hdma_dot[c] = 1;
}
static void hdma_init(void) {
    hdma_active = hdma_en;
    for (int c = 0; c < 8; c++) if (hdma_en & (1 << c)) { hdma_tbl[c] = dmaregs[c][2] | (dmaregs[c][3] << 8); hdma_load_counter(c); }
}
static void hdma_line(void) {
    for (int c = 0; c < 8; c++) {
        if (!(hdma_active & (1 << c))) continue;
        if (hdma_dot[c]) hdma_transfer(c);
        hdma_cnt[c]--;
        hdma_dot[c] = hdma_cnt[c] & 0x80;
        if (!(hdma_cnt[c] & 0x7F)) hdma_load_counter(c);
    }
}
// ================================================================== frontend
typedef struct { int frame; u16 b1, b2, b3, b4; } InEv;
static int pokes[1024][3]; static int npoke = 0; static int watch_addr = -1, watch_last = -1;
static InEv *inputs; static int ninputs;
static void save_ppm(const char *fn) {
    FILE *f = fopen(fn, "wb"); if (!f) return;
    fprintf(f, "P6\n256 224\n255\n"); fwrite(fb, 1, sizeof fb, f); fclose(f);
}
static u16 parse_buttons(const char *s) {
    u16 b = 0;
    for (; *s; s++) switch (*s) {
        case 'B': b |= 0x8000; break; case 'Y': b |= 0x4000; break; case 's': b |= 0x2000; break; case 'S': b |= 0x1000; break;
        case 'U': b |= 0x0800; break; case 'D': b |= 0x0400; break; case 'L': b |= 0x0200; break; case 'R': b |= 0x0100; break;
        case 'A': b |= 0x0080; break; case 'X': b |= 0x0040; break; case 'l': b |= 0x0020; break; case 'r': b |= 0x0010; break;
    }
    return b;
}
int main(int argc, char **argv) {
    const char *romfn = NULL, *inputfn = NULL, *wavfn = NULL, *symfn = NULL, *sramfn = NULL, *ramdump = NULL;
    int frames = 600; char shots[4096] = ""; int shot_every = 0; const char *shotprefix = "shot";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frames")) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--input")) inputfn = argv[++i];
        else if (!strcmp(argv[i], "--wav")) wavfn = argv[++i];
        else if (!strcmp(argv[i], "--sym")) symfn = argv[++i];
        else if (!strcmp(argv[i], "--sram")) sramfn = argv[++i];
        else if (!strcmp(argv[i], "--shots")) strncpy(shots, argv[++i], sizeof shots - 1);
        else if (!strcmp(argv[i], "--prefix")) shotprefix = argv[++i];
        else if (!strcmp(argv[i], "--ramdump")) ramdump = argv[++i];
        else if (!strcmp(argv[i], "--mtap")) mtap = 1;
        else if (!strcmp(argv[i], "--hit")) { if (nhit < 8) sscanf(argv[++i], "%x", &hitaddr[nhit++]); }
        else if (!strcmp(argv[i], "--prof")) { prof_on = 1; sscanf(argv[++i], "%d:%d", &prof_f0, &prof_f1); }
        else if (!strcmp(argv[i], "--watch")) sscanf(argv[++i], "%x", &watch_addr);
        else if (!strcmp(argv[i], "--poke")) { if (npoke < 1024) { sscanf(argv[++i], "%d:%x:%x", &pokes[npoke][0], &pokes[npoke][1], &pokes[npoke][2]); npoke++; } }
        else romfn = argv[i];
    }
    FILE *f = fopen(romfn, "rb"); if (!f) { perror("rom"); return 1; }
    fseek(f, 0, SEEK_END); romsize = ftell(f); fseek(f, 0, SEEK_SET); rom = malloc(romsize); fread(rom, 1, romsize, f); fclose(f);
    if (sramfn) { FILE *s = fopen(sramfn, "rb"); if (s) { fread(sram, 1, sizeof sram, s); fclose(s); } }
    if (symfn) {
        FILE *s = fopen(symfn, "r"); char line[256]; syms = calloc(65536, sizeof(Sym));
        while (s && fgets(line, sizeof line, s) && nsyms < 65536) { unsigned a; char n[64]; if (sscanf(line, "%x %63s", &a, n) == 2) { syms[nsyms].a = a; strcpy(syms[nsyms].n, n); nsyms++; } }
        if (s) fclose(s);
        char mxfn[512]; snprintf(mxfn, sizeof mxfn, "%s.mx", symfn);
        s = fopen(mxfn, "r");
        while (s && fgets(line, sizeof line, s)) { unsigned a; char k; int v; if (sscanf(line, "%x %c %d", &a, &k, &v) == 3) {
            if ((a >> 16) >= 0x80 && (a & 0xFFFF) >= 0x8000) { u32 idx = (((a >> 16) & 0x0F) << 15) | (a & 0x7FFF);
                if (idx < sizeof mxk) { if (k == 'm') mxk[idx] |= 1 | (v << 1); else mxk[idx] |= 4 | (v << 3); } } } }
        if (s) fclose(s);
    }
    if (inputfn) {
        FILE *s = fopen(inputfn, "r"); char line[256]; inputs = calloc(100000, sizeof(InEv));
        while (s && fgets(line, sizeof line, s)) { int fr; char b1[64] = "", b2[64] = "";
            if (line[0] == '#') continue;
            char b3[64] = "", b4[64] = "";
            int n = sscanf(line, "%d %63s %63s %63s %63s", &fr, b1, b2, b3, b4); if (n >= 2) { inputs[ninputs].frame = fr; inputs[ninputs].b1 = strcmp(b1, "-") ? parse_buttons(b1) : 0; inputs[ninputs].b2 = (n >= 3 && strcmp(b2, "-")) ? parse_buttons(b2) : 0;
                inputs[ninputs].b3 = (n >= 4 && strcmp(b3, "-")) ? parse_buttons(b3) : 0; inputs[ninputs].b4 = (n >= 5 && strcmp(b4, "-")) ? parse_buttons(b4) : 0; ninputs++; } }
        if (s) fclose(s);
    }
    if (wavfn) { wavf = fopen(wavfn, "wb"); wav_write_header(wavf, 0); }
    // reset
    for (int i = 0; i < 0x10000; i++) aram[i] = 0;
    spc_pc = iplrom[62] | (iplrom[63] << 8); spc_psw = 0x02; spc_f1 = 0x80;
    E = 1; P = 0x34; S = 0x1FF; D = 0; DB = 0; PB = 0; PC = bus_read(0xFFFC) | (bus_read(0xFFFD) << 8);
    int inidx = 0; int nextshot_idx = 0;
    // parse shot list
    int shotframes[512]; int nshot = 0; { char *p = shots; while (*p) { shotframes[nshot++] = atoi(p); while (*p && *p != ',') p++; if (*p) p++; } }
    long long frame_master = 1364LL * 262;
    int max_cpu_line = 0; long long worst_frame_cycles = 0; int lag_frames = 0;
    for (frame = 0; frame < frames && !stopped; frame++) {
        for (int k = 0; k < npoke; k++) if (pokes[k][0] == frame) { wram[pokes[k][1]] = pokes[k][2] & 0xFF; wram[pokes[k][1] + 1] = pokes[k][2] >> 8; }
        while (inidx < ninputs && inputs[inidx].frame <= frame) { joy[0] = inputs[inidx].b1; joy[1] = inputs[inidx].b2; joy[2] = inputs[inidx].b3; joy[3] = inputs[inidx].b4; inidx++; }
        dma_bytes_frame = 0;
        for (vline = 0; vline < 262; vline++) {
            line_start = master;
            if (vline == 0) { rdnmi &= 0x7F; in_hdma = 1; hdma_init(); in_hdma = 0; }
            if (vline < 225) { cyc_acc = 0; in_hdma = 1; hdma_line(); in_hdma = 0; master += cyc_acc; }
            if (vline == 225) {
                rdnmi |= 0x80;
                if (nmitimen & 0x80) nmi_pending = 1;
                if (nmitimen & 1) { /* auto joypad */ }
            }
            long long line_end = line_start + 1364;
            while (master < line_end && !stopped) {
                if (nmi_pending) { nmi_pending = 0; waiting = 0; cyc_acc = 0; interrupt(0xFFEA, 0xFFFA); master += cyc_acc + 40; continue; }
                if (waiting || halted) { master = line_end; break; }
                cyc_acc = 0; step(); master += cyc_acc;
            }
            spc_run_until(master);
            if (vline < 224) render_line(vline);
        }
        if (watch_addr >= 0) { int v = wram[watch_addr] | (wram[watch_addr + 1] << 8); if (v != watch_last) { fprintf(stderr, "watch f%d: %04X\n", frame, v); watch_last = v; } }
        for (int s = 0; s < nshot; s++) if (shotframes[s] == frame) {
            char fn[512]; snprintf(fn, sizeof fn, "%s_%05d.ppm", shotprefix, frame); save_ppm(fn);
            if (ramdump) {      /* with --ramdump, every shot also gets its WRAM + OAM */
                snprintf(fn, sizeof fn, "%s_%05d.ram", shotprefix, frame);
                FILE *f = fopen(fn, "wb"); fwrite(wram, 1, sizeof wram, f); fwrite(oam, 1, 544, f); fclose(f);
            }
        }
        if (halted) break;
    }
    if (wavf) { wav_write_header(wavf, wav_samples); fseek(wavf, 0, SEEK_END); fclose(wavf); }
    if (sramfn) { FILE *s = fopen(sramfn, "wb"); fwrite(sram, 1, sizeof sram, s); fclose(s); }
    if (ramdump) { FILE *s = fopen(ramdump, "wb"); fwrite(wram, 1, sizeof wram, s); fwrite(vram, 1, sizeof vram, s); fwrite(cgram, 1, 512, s); fwrite(oam, 1, 544, s); fwrite(aram, 1, 65536, s); fclose(s); }
    if (line_max) { fprintf(stderr, "nmi end line max %d (frame %d); over 261:", line_max, line_maxf); int ov=0; for (int v = 262; v < 300; v++) ov += line_hist[v]; fprintf(stderr, " %d frames\n", ov); for (int v = 225; v < 300; v++) if (line_hist[v]) fprintf(stderr, "  %d:%d", v, line_hist[v]); fprintf(stderr, "\n"); }
    for (int h = 0; h < nhit; h++) fprintf(stderr, "hit %06X %s: %.1f per frame\n", hitaddr[h], symname(hitaddr[h],0), hitcnt[h] / (double)(prof_f1 - prof_f0));
    if (prof_on && getenv("PROFDUMP")) { FILE *pf = fopen(getenv("PROFDUMP"), "wb"); fwrite(prof_cnt, sizeof(prof_cnt[0]), 0x80000, pf); fclose(pf); }
    if (prof_on && getenv("PROFADDR")) { for (int r = 0; r < 12; r++) { u32 b = 0; for (u32 a = 0; a < 0x80000; a++) if (prof_cnt[a] > prof_cnt[b]) b = a; fprintf(stderr, "addr %06X %u\n", 0x800000 | b, prof_cnt[b]); prof_cnt[b] = 0; } }
    if (prof_on) { static unsigned agg[4096]; static const char *nm[4096]; int na = 0; unsigned long long tot = 0;
        for (u32 a = 0; a < 0x80000; a++) if (prof_cnt[a]) { const char *n = symname(0x800000 | a, 0); int k; for (k = 0; k < na; k++) if (nm[k] == n) break; if (k == na && na < 4096) { nm[na] = n; agg[na++] = 0; } agg[k] += prof_cnt[a]; tot += prof_cnt[a]; }
        for (int r = 0; r < 25; r++) { int b = -1; for (int k = 0; k < na; k++) if (b < 0 || agg[k] > agg[b]) b = k; if (b < 0 || !agg[b]) break; fprintf(stderr, "prof %5.1f%% %s\n", 100.0 * agg[b] / tot, nm[b]); agg[b] = 0; } }
    fprintf(stderr, "done: frames=%d instrs=%lld warns=%d mx_errors=%d spr_overflow_lines=%d spr_tile_overflow=%d spc_pc=%04X peak=%.0f\n",
        frame, instr_count, warn_count, mx_errors, spr_overflow_lines, spr_time_overflow_lines, spc_pc, peak_level);
    fprintf(stderr, "kon per voice:"); for (int i = 0; i < 8; i++) fprintf(stderr, " %d", kon_count[i]); fprintf(stderr, "\nsrcn played:");
    for (int i = 0; i < 256; i++) if (srcn_played[i]) fprintf(stderr, " %d:%d", i, srcn_played[i]); fprintf(stderr, "\n");
    printf("PC=%02X:%04X %s\n", PB, PC, symname((PB << 16) | PC, 0));
    return 0;
}
