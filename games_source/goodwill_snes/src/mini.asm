; Goodwill - support for the Mode 7 screens and the arcade minigames (65816; called from C with jsl, arguments in
; the m_* / spr_* / m7_* variables).
;
;  Mode 7 split screen (the F-Zero layout): HDMA channel 2 switches BGMODE from 1 (sky band: BG2 skyline, BG3 text)
;  to 7 at scanline 72; channels 3-6 feed M7A/M7B/M7C/M7D one value per line from ROM tables chosen by the camera
;  heading (tools/gw_m7.py).  The NMI points the channels at this frame's tables and writes the camera registers.
;  (DMA channels 0/1 belong to the engine and 7 to the OAM copy, so HDMA keeps to 2-6.)
;
;  Sprites: spr_begin / spr_put / spr_end write oamMemory directly (16x16 small, 32x32 big).
;  Maths: m_mul (16x16 -> 32 signed), m_mul88 ((a*b)>>8), m_muldiv (a*b/c, 32-bit middle), m_div (a/c).

.include "hdr.asm"

.define M7_HZ 62
.define M7_H 96
.define M7_F 112

.BASE $00
.RAMSECTION ".mini_ram" BANK $7E SLOT 2
m7_on       dw              ; 1: the NMI drives the Mode 7 registers
m7_cx       dw              ; camera (texels)
m7_cy       dw
m7_ang      dw              ; heading 0..255 (0 = up the map, clockwise)
m7_split    dw              ; first Mode 7 scanline (72 normally; lower to stand a storefront on the ground)
m7_modetab  ds 8            ; the BGMODE HDMA table, rebuilt every vblank from m7_split
sky_x       dw              ; BG2 skyline scroll
sky_y       dw
spr_n       dw              ; next OAM byte offset
spr_x       dw
spr_y       dw
spr_t       dw              ; tile 0..511
spr_a       dw              ; attribute byte: v h pp ppp n
spr_big     dw              ; 0 16x16, 1 32x32
spr_lim     dw              ; OAM bytes the minigame may use (160, or 512 when the engine's actors are off)
m_a         dw
m_b         dw
m_c         dw
m_r         dw
m_rh        dw
m_neg       dw
m_t0        dw
m_t1        dw
m_q         dw
m_q2        dw
pj_dx       dw              ; m7_proj: in (texels from the camera)
pj_dy       dw
pj_fwd      dw              ; out: distance ahead, screen x, screen y (ground), size of a 24-texel car in pixels
pj_sx       dw
pj_sy       dw
pj_sz       dw
pj_sn       dw
pj_cs       dw
pj_t        dw
pj_lat      dw
.ENDS

.ifdef FASTROM
.BASE $80
.else
.BASE $00
.endif
.SECTION ".mini_code" SUPERFREE

.accu 16
.index 16
.16bit

.MACRO ENTER
    php
    phb
    rep #$30
    pea $7e7e
    plb
    plb
.ENDM

.MACRO LEAVE
    plb
    plp
    rtl
.ENDM

; ---------------------------------------------------------------------------------------------------- Mode 7 HDMA
; point HDMA channels 3..6 at the tables for heading m7_ang (A16 I16, DB=$7E)
m7_point:
    lda.w m7_ang
    and.w #$FF
    asl a
    asl a
    asl a
    tax                     ; A = S[th]
    lda.l m7_ptr,x
    sta.l $4332
    lda.l m7_ptr+2,x
    sep #$20
    sta.l $4334
    rep #$20
    lda.w m7_ang
    sec
    sbc.w #64
    and.w #$FF
    asl a
    asl a
    asl a
    tax                     ; C = S[th-64], B = T[th-64]
    lda.l m7_ptr,x
    sta.l $4352
    lda.l m7_ptr+2,x
    sep #$20
    sta.l $4354
    rep #$20
    lda.l m7_ptr+4,x
    sta.l $4342
    lda.l m7_ptr+6,x
    sep #$20
    sta.l $4344
    rep #$20
    lda.w m7_ang
    clc
    adc.w #128
    and.w #$FF
    asl a
    asl a
    asl a
    tax                     ; D = T[th+128]
    lda.l m7_ptr+4,x
    sta.l $4362
    lda.l m7_ptr+6,x
    sep #$20
    sta.l $4364
    rep #$20
    rts

; the camera registers (A16 I16, DB=$7E); called from the NMI and by m7_start
m7_regs:
    sep #$20
    lda.w m7_cx
    sta.l $211F
    lda.w m7_cx+1
    sta.l $211F
    lda.w m7_cy
    sta.l $2120
    lda.w m7_cy+1
    sta.l $2120
    rep #$20
    lda.w m7_cx
    sec
    sbc.w #128
    sep #$20
    sta.l $210D
    xba
    sta.l $210D
    rep #$20
    lda.w m7_cy
    sec
    sbc.w #M7_HZ
    sep #$20
    sta.l $210E
    xba
    sta.l $210E
    rep #$20
    lda.w sky_x
    sep #$20
    sta.l $210F
    xba
    sta.l $210F
    rep #$20
    lda.w sky_y
    sep #$20
    sta.l $2110
    xba
    sta.l $2110
    lda.b #0
    sta.l $2111
    sta.l $2111
    sta.l $2112
    sta.l $2112
    rep #$20
    rts

; from eng_nmi (long call, A16 I16, DB=$7E)
m7_nmi:
    jsr m7_regs
    jsr m7_point
    jsr m7_mode_build
    rtl

; BGMODE table: Mode 1 (BG3 on top) down to m7_split, then Mode 7. Counts over 127 take two entries.
m7_mode_build:
    sep #$20
    lda.w m7_split
    cmp.b #128
    bcc @one
    lda.b #127
    sta.w m7_modetab
    lda.b #$09
    sta.w m7_modetab+1
    lda.w m7_split
    sec
    sbc.b #127
    sta.w m7_modetab+2
    lda.b #$09
    sta.w m7_modetab+3
    lda.b #1
    sta.w m7_modetab+4
    lda.b #$07
    sta.w m7_modetab+5
    stz.w m7_modetab+6
    rep #$20
    rts
@one:
    sta.w m7_modetab
    lda.b #$09
    sta.w m7_modetab+1
    lda.b #1
    sta.w m7_modetab+2
    lda.b #$07
    sta.w m7_modetab+3
    stz.w m7_modetab+4
    rep #$20
    rts

; m7_start: (screen off) HDMA channels on, registers set from the current camera
m7_start:
    ENTER
    sep #$20
    lda.b #$00              ; ch2: one byte to BGMODE
    sta.l $4320
    lda.b #$05
    sta.l $4321
    lda.b #$02              ; ch3-6: two writes to the same register
    sta.l $4330
    sta.l $4340
    sta.l $4350
    sta.l $4360
    lda.b #$1B
    sta.l $4331
    lda.b #$1C
    sta.l $4341
    lda.b #$1D
    sta.l $4351
    lda.b #$1E
    sta.l $4361
    lda.b #$7E
    sta.l $4324
    rep #$20
    lda.w m7_split
    bne +
    lda.w #72
    sta.w m7_split
+   jsr m7_mode_build
    lda.w #m7_modetab
    sta.l $4322
    jsr m7_point
    jsr m7_regs
    sep #$20
    lda.b #$C0              ; outside the map: repeat tile 0
    sta.l $211A
    lda.b #$7C
    sta.l $420C
    rep #$20
    lda.w #1
    sta.w m7_on
    LEAVE

m7_stop:
    ENTER
    stz.w m7_on
    sep #$20
    lda.b #0
    sta.l $420C
    lda.b #$09
    sta.l $2105
    rep #$20
    LEAVE

; ---------------------------------------------------------------------------------------------------- VRAM fill
; mini_vclear: eng_dst = VRAM word address, eng_len = bytes, filled with zero (screen off)
mini_vclear:
    ENTER
    sep #$20
    lda.b #$80
    sta.l $2115
    rep #$20
    lda.w eng_dst
    sta.l $2116
    lda.w #$1809            ; fixed source, two registers ($2118/9)
    sta.l $4310
    lda.w #zero_word
    sta.l $4312
    sep #$20
    lda.b #:zero_word
    sta.l $4314
    rep #$20
    lda.w eng_len
    sta.l $4315
    sep #$20
    lda.b #2
    sta.l $420B
    rep #$20
    LEAVE

zero_word: .dw 0

; ---------------------------------------------------------------------------------------------------- sprites
spr_begin:
    ENTER
    stz.w spr_n
    LEAVE

; spr_put: spr_x (signed), spr_y, spr_t, spr_a, spr_big
spr_put:
    ENTER
    ldy.w spr_n
    cpy.w spr_lim
    bcc +
    jmp @out
+
    ; reject sprites fully off screen
    lda.w spr_x
    cmp.w #256
    bcc @xok
    cmp.w #$FFE1            ; x >= -31
    bcs @xok
    jmp @out
@xok:
    lda.w spr_y
    cmp.w #224
    bcc @yok
    cmp.w #$FFE1
    bcs @yok
    jmp @out
@yok:
    tyx
    sep #$20
    lda.w spr_x
    sta.l oamMemory,x
    lda.w spr_y
    sta.l oamMemory+1,x
    lda.w spr_t
    sta.l oamMemory+2,x
    lda.w spr_t+1
    and.b #1
    ora.w spr_a
    sta.l oamMemory+3,x
    rep #$20
    ; high table: 2 bits per sprite (x bit 8, size)
    tya
    lsr a
    lsr a
    and.w #3
    asl a
    tax
    lda.l mhi_mask,x
    sta.w m_t0
    lda.w #0
    sta.w m_t1
    lda.w spr_x
    and.w #$100
    beq +
    lda.l mhi_xbit,x
    sta.w m_t1
+   lda.w spr_big
    beq +
    lda.l mhi_xbit,x
    asl a
    ora.w m_t1
    sta.w m_t1
+   tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.l oamMemory+512,x
    and.w m_t0
    ora.w m_t1
    sta.l oamMemory+512,x
    rep #$20
    tya
    clc
    adc.w #4
    sta.w spr_n
@out:
    LEAVE

mhi_mask: .dw $FC, $F3, $CF, $3F
mhi_xbit: .dw $01, $04, $10, $40

; spr_end: hide every OAM entry from spr_n on
spr_end:
    ENTER
    ldx.w spr_n
-   cpx.w spr_lim
    bcs +
    lda.w #$F000
    sta.l oamMemory,x
    inx
    inx
    inx
    inx
    bra -
+   LEAVE

; ---------------------------------------------------------------------------------------------------- maths
; unsigned 16x16 -> 32 of m_a, m_b into m_r (bytes 0-1) m_rh (bytes 2-3); the 8x8 hardware multiplier
umul:
    stz.w m_rh
    sep #$20
    lda.w m_a
    sta.l $4202
    lda.w m_b
    sta.l $4203             ; al*bl
    nop
    nop
    nop
    nop
    rep #$20
    lda.l $4216
    sta.w m_r
    sep #$20
    lda.w m_b+1
    sta.l $4203             ; al*bh
    nop
    nop
    nop
    nop
    rep #$20
    lda.l $4216
    clc
    adc.w m_r+1
    sta.w m_r+1
    bcc +
    sep #$20
    inc.w m_rh+1
    rep #$20
+   sep #$20
    lda.w m_a+1
    sta.l $4202
    lda.w m_b
    sta.l $4203             ; ah*bl
    nop
    nop
    nop
    nop
    rep #$20
    lda.l $4216
    clc
    adc.w m_r+1
    sta.w m_r+1
    bcc +
    sep #$20
    inc.w m_rh+1
    rep #$20
+   sep #$20
    lda.w m_b+1
    sta.l $4203             ; ah*bh
    nop
    nop
    nop
    nop
    rep #$20
    lda.l $4216
    clc
    adc.w m_rh
    sta.w m_rh
    rts

; make m_a, m_b positive, m_neg = sign of the product
sign_ab:
    stz.w m_neg
    lda.w m_a
    bpl +
    eor.w #$FFFF
    inc a
    sta.w m_a
    inc.w m_neg
+   lda.w m_b
    bpl +
    eor.w #$FFFF
    inc a
    sta.w m_b
    lda.w m_neg
    eor.w #1
    sta.w m_neg
+   rts

neg32:
    lda.w m_r
    eor.w #$FFFF
    clc
    adc.w #1
    sta.w m_r
    lda.w m_rh
    eor.w #$FFFF
    adc.w #0
    sta.w m_rh
    rts

; m_mul: signed m_a * m_b -> m_r:m_rh
m_mul:
    ENTER
    jsr sign_ab
    jsr umul
    lda.w m_neg
    beq +
    jsr neg32
+   LEAVE

; m_mul88: (m_a * m_b) >> 8, signed, -> m_r
m_mul88:
    ENTER
    jsr sign_ab
    jsr umul
    lda.w m_r+1
    sta.w m_r
    lda.w m_neg
    beq +
    lda.w m_r
    eor.w #$FFFF
    inc a
    sta.w m_r
+   LEAVE

; m_muldiv: (m_a * m_b) / m_c, signed (m_c > 0), result clamped to 16 bits -> m_r
m_muldiv:
    ENTER
    jsr sign_ab
    jsr umul
    jsr udiv32
    lda.w m_neg
    beq +
    lda.w m_r
    eor.w #$FFFF
    inc a
    sta.w m_r
+   LEAVE

; signed (m_a * m_b) >> 8 -> A (internal)
mul88s:
    jsr sign_ab
    jsr umul
    lda.w m_r+1
    ldx.w m_neg
    beq +
    eor.w #$FFFF
    inc a
+   rts

; m7_proj: project the ground point (pj_dx, pj_dy) (relative to the Mode 7 camera, heading m7_ang) to the screen
m7_proj:
    ENTER
    lda.w m7_ang
    and.w #$FF
    asl a
    tax
    lda.l m7_sin,x
    sta.w pj_sn
    lda.w m7_ang
    clc
    adc.w #64
    and.w #$FF
    asl a
    tax
    lda.l m7_sin,x
    sta.w pj_cs
    ; forward = dx*sin - dy*cos
    lda.w pj_dx
    sta.w m_a
    lda.w pj_sn
    sta.w m_b
    jsr mul88s
    sta.w pj_t
    lda.w pj_dy
    sta.w m_a
    lda.w pj_cs
    sta.w m_b
    jsr mul88s
    eor.w #$FFFF
    sec
    adc.w pj_t
    sta.w pj_fwd
    ; lateral = dx*cos + dy*sin
    lda.w pj_dx
    sta.w m_a
    lda.w pj_cs
    sta.w m_b
    jsr mul88s
    sta.w pj_t
    lda.w pj_dy
    sta.w m_a
    lda.w pj_sn
    sta.w m_b
    jsr mul88s
    clc
    adc.w pj_t
    sta.w pj_lat
    lda.w pj_fwd
    bmi @behind
    cmp.w #24
    bcc @behind
    ; ground line: HZ + H*F/fwd
    lda.w #(M7_H * M7_F)
    sta.w m_r
    stz.w m_rh
    lda.w pj_fwd
    sta.w m_c
    jsr udiv32
    lda.w m_r
    clc
    adc.w #M7_HZ
    sta.w pj_sy
    ; size: 24*F/fwd
    lda.w #(24 * M7_F)
    sta.w m_r
    stz.w m_rh
    jsr udiv32
    lda.w m_r
    sta.w pj_sz
    ; screen x: 128 + lat*F/fwd
    lda.w pj_lat
    sta.w m_a
    lda.w #M7_F
    sta.w m_b
    jsr sign_ab
    jsr umul
    jsr udiv32
    lda.w m_r
    ldx.w m_neg
    beq +
    eor.w #$FFFF
    inc a
+   clc
    adc.w #128
    sta.w pj_sx
@behind:
    LEAVE

; m_div: m_a / m_c signed (m_c > 0) -> m_r
m_div:
    ENTER
    stz.w m_neg
    lda.w m_a
    bpl +
    eor.w #$FFFF
    inc a
    inc.w m_neg
+   sta.w m_r
    stz.w m_rh
    jsr udiv32
    lda.w m_neg
    beq +
    lda.w m_r
    eor.w #$FFFF
    inc a
    sta.w m_r
+   LEAVE

; unsigned m_rh:m_r / m_c -> m_r (clamped to $7FFF), shift-subtract
udiv32:
    lda.w m_c
    bne +
    lda.w #$7FFF
    sta.w m_r
    rts
+   lda.w m_rh
    cmp.w m_c
    bcc +
    lda.w #$7FFF            ; quotient would not fit
    sta.w m_r
    rts
+   ldx.w #16
-   asl.w m_r
    rol.w m_rh
    bcs @sub                ; 17-bit remainder: always >= divisor
    lda.w m_rh
    cmp.w m_c
    bcc @next
@sub:
    lda.w m_rh
    sec
    sbc.w m_c
    sta.w m_rh
    inc.w m_r
@next:
    dex
    bne -
    lda.w m_r
    cmp.w #$8000
    bcc +
    lda.w #$7FFF
    sta.w m_r
+   rts

.ENDS

.SECTION ".mini_tabs" SUPERFREE
m7_mode_tab:
    .db 72, $09             ; sky band: Mode 1, BG3 on top
    .db 1, $07              ; ground: Mode 7
    .db 0
.ENDS
