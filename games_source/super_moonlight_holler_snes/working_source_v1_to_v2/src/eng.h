/* the assembly engine (src/engine.asm) */
#ifndef ENG_H
#define ENG_H
#include <snes.h>
#define NACT 32
extern u8 cells[4096];
extern u8 ocells[4096];
extern u16 mt_bg[1024];
extern u8 mt_prop[256];
extern u16 area_w, area_h, cam_x, cam_y;
extern u16 eng_ax, eng_ay, eng_av, eng_ret;
extern u16 act_on[NACT], act_x[NACT], act_y[NACT], act_attr[NACT], act_slot[NACT];
extern u16 act_fsrc[NACT], act_fbank[NACT], act_solid[NACT];
extern u16 oam_base, oam_end;
void eng_init(void);
void eng_redraw(void);
void eng_scroll(void);
void eng_cell_set(void);
void eng_cell_get(void);
void eng_ocell_get(void);
extern u16 bg3map[1024];
extern u16 bg3_dirty;
void eng_move(void);
void eng_frame(void);
void eng_nmi(void);
void eng_copy(void);
void eng_m7(void);
void eng_vram(void);
void eng_qvram(void);
void eng_cgram(void);
void eng_sram(void);
extern u16 eng_src, eng_srcb, eng_dst, eng_dstb, eng_len, eng_sbank;
extern u16 pal_dirty;
extern u16 pal_ram[128];
extern u16 ring_mx, ring_my;
#endif
