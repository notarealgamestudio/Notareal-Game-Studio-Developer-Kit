/* Dirt Road Brawler 2: the health bars sit in the window layer across the top 16 lines.  The window normally covers
 * everything below its top edge, so a line interrupt switches it off at line 15 and the vertical blank switches it
 * back on.  Interrupt handlers must live in bank 0 (any bank can be switched in when they fire), hence this file
 * has no "#pragma bank". */
#include <gb/gb.h>
#include <stdint.h>

volatile uint8_t br_hud_on;
/* sprite palettes for each fighter's current pose (three palettes = 24 bytes), written at the vertical blank */
volatile uint8_t br_palq_flag;
uint8_t br_palq[2][24];
static uint8_t installed;

static void br_lcd(void) {
    if (br_hud_on) {
        LCDC_REG &= (uint8_t)~LCDCF_WINON;
    }
}

static void br_vbl(void) {
    uint8_t i, k;
    if (br_hud_on) {
        LCDC_REG |= LCDCF_WINON;
    }
    for (i = 0; i < 2; i++) {
        if (br_palq_flag & (uint8_t)(1 << i)) {
            const uint8_t *p = br_palq[i];
            OCPS_REG = (uint8_t)(0x80 | (i * 24));
            for (k = 0; k < 24; k++) {
                OCPD_REG = p[k];
            }
        }
    }
    br_palq_flag = 0;
}

void br_isr_install(void) {
    if (installed) {
        return;
    }
    disable_interrupts();
    add_LCD(br_lcd);
    add_VBL(br_vbl);
    LYC_REG = 15;
    STAT_REG = STATF_LYC;
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
    installed = 1;
    enable_interrupts();
}

void br_isr_remove(void) {
    if (!installed) {
        return;
    }
    disable_interrupts();
    br_hud_on = 0;
    remove_LCD(br_lcd);
    remove_VBL(br_vbl);
    STAT_REG = 0;
    set_interrupts(VBL_IFLAG);
    installed = 0;
    enable_interrupts();
}

/* Fast copy from a ROM data bank straight into video memory, 12 bytes per horizontal blank (or freely during
 * the vertical blank).  GBDK's set_data checks the LCD before every byte, which made a 480-byte fighter
 * frame cost most of a frame.  Parameters go through these globals; n must be a multiple of 12. */
uint8_t *br_vc_dst;
const uint8_t *br_vc_src;
uint8_t br_vc_bank;
uint8_t br_vc_blocks;

void br_vcopy(void) __naked {
    __asm
    push bc
    push de
    push hl
    ld a, (_br_vc_bank)
    ld (0x2000), a
    ld hl, #_br_vc_src
    ld a, (hl+)
    ld h, (hl)
    ld l, a
    push hl
    ld hl, #_br_vc_dst
    ld a, (hl+)
    ld d, (hl)
    ld e, a
    pop hl
    ld a, (_br_vc_blocks)
    ld c, a
00001$:
    di
    ldh a, (0x40)
    bit 7, a
    jr z, 00004$
    ldh a, (0x44)
    cp #144
    jr c, 00002$
    cp #152
    jr c, 00004$
00002$:
    ldh a, (0x41)
    and #3
    cp #3
    jr nz, 00002$
00003$:
    ldh a, (0x41)
    and #3
    jr nz, 00003$
00004$:
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ld a, (hl+)
    ld (de), a
    inc de
    ei
    dec c
    jr nz, 00001$
    ld a, (__current_bank)
    ld (0x2000), a
    pop hl
    pop de
    pop bc
    ret
    __endasm;
}
