; Super Moonlight Holler - the per-frame engine, in 65816 assembly (the C compiler is too slow for this part).
;
;  * the area map: a grid of 16x16 "metatiles" (cells, up to 64x64), plus an overlay grid drawn on BG2 above the
;    sprites (tree tops, roofs).  The SNES tile maps are 64x32 tiles = a 32x16 metatile ring; as the camera moves,
;    whole ring columns / rows are rebuilt and copied in during the vertical blank.
;  * a queue of DMA jobs run by the vertical blank handler (map columns/rows, edited cells, sprite frames)
;  * actors (players, villagers, animals): collision against the map, y-sorted sprites, and their animation frames
;    streamed into sprite memory.
;
; C sees the variables below as externs (all in bank $7E/$7F) and calls the routines with jsl (no arguments:
; inputs go through eng_a* variables).

.include "hdr.asm"

.define MAP1 $5800          ; ground layer -> BG2 tile map (64x32), VRAM word address
.define MAP2 $5000          ; overlay layer -> BG1 tile map (BG1 is drawn above BG2: crops over soil,
                            ; tree tops with the priority bit above the sprites)
.define MAP3 $4800          ; BG3 text / HUD map (32x32)
.define OBJ_VRAM $6000      ; sprite tiles
.define NACT 32
.define NQ 64

.BASE $00
.RAMSECTION ".eng_big" BANK $7F SLOT 3
cells       dsb 4096        ; ground layer, index = y*64 + x
ocells      dsb 4096        ; overlay layer (0 = nothing)
.ENDS

.RAMSECTION ".eng_ram" BANK $7E SLOT 2
mt_bg       dsw 1024        ; metatile -> 4 tile words (TL TR BL BR)
mt_prop     dsb 256         ; bit0 solid, bit1 water, bit2 tillable, bit3 indoor floor
area_w      dw
area_h      dw
cam_x       dw
cam_y       dw
ring_mx     dw
ring_my     dw
eng_ready   dw
eng_lock    dw              ; main code is using DMA / the queue: the NMI keeps out
flush_ch    dw              ; DMA channel register offset for flush_now ($00 in the NMI, $10 in main code)
eng_scx     dw              ; scroll actually shown (latched for the vblank)
eng_scy     dw
bg3_dirty   dw
bg3map      dsw 1024        ; text/HUD layer, copied in when bg3_dirty
eng_scroll2 dw              ; BG3 vertical scroll
pal_dirty   dw              ; bit n: sprite palette n changed (copy from pal_ram)
pal_ram     dsw 128         ; 8 sprite palettes x 16 colours
fade        dw              ; screen brightness 0-15
vq_n        dw
vq_vram     dsw NQ
vq_src      dsw NQ
vq_bank     dsw NQ
vq_len      dsw NQ
vq_mode     dsw NQ
colbuf      dsw 128         ; BG1 col a, BG1 col b, BG2 col a, BG2 col b (32 words each)
rowbuf      dsw 256         ; BG1 top, BG1 bottom, BG2 top, BG2 bottom (64 words each)
cellbuf     dsw 64          ; 16 edits x 4 words
cellbuf_n   dw
eng_ax      dw              ; arguments for the C-callable helpers
eng_ay      dw
eng_av      dw
eng_ret     dw
eng_src     dw              ; eng_copy / eng_vram / eng_qvram arguments
eng_srcb    dw
eng_dst     dw
eng_dstb    dw
eng_sbank   dw
eng_len     dw
tmp0        dw
tmp1        dw
tmp2        dw
tmp3        dw
tmp4        dw
tmp5        dw
mtg         dw
mto         dw
boff        dw
loopn       dw
rowbase     dw
rowsrc      dw
cur_act     dw
cur_spr     dw
redraw_n    dw
sort_n      dw
sort_i      dw
oam_end     dw
; actors
act_on      dsw NACT        ; 0 off, 1 tall (16x32), 2 small (16x16)
act_x       dsw NACT        ; feet, world pixels
act_y       dsw NACT
act_attr    dsw NACT        ; OAM attribute byte: palette<<1 | priority<<4 | hflip $40
act_slot    dsw NACT        ; first sprite tile of the actor's VRAM slot
act_fsrc    dsw NACT        ; wanted frame: ROM address (low 16) ...
act_fbank   dsw NACT        ; ... and bank
act_fcur    dsw NACT        ; uploaded frame address (low) ...
act_fcurb   dsw NACT        ; ... and bank
act_solid   dsw NACT        ; blocks other actors
act_order   dsw NACT
act_n       dw              ; actors considered (0..NACT)
oam_base    dw              ; first OAM entry the actors may use (HUD sprites take the ones before)
oam_used    dw
.ENDS

.ifdef FASTROM
.BASE $80
.else
.BASE $00
.endif
.SECTION ".engine_code" SUPERFREE

.accu 16
.index 16
.16bit

; ---------------------------------------------------------------------------------------------------------
; helpers (A, X, Y 16-bit; DB = $7E inside the engine)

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

; tile word of metatile in A (0..255), corner in Y (0,2,4,6) -> A
; uses X
mt_word:
    asl a
    asl a
    asl a
    sta.w tmp5
    tya
    clc
    adc.w tmp5
    tax
    lda.w mt_bg,x
    rts

; metatile at (tmp0 = mx, tmp1 = my) in ground (A=0) or overlay (A=1) -> A (0 if outside)
cell_at:
    sta.w tmp4
    lda.w tmp0
    cmp.w area_w
    bcs @out
    lda.w tmp1
    cmp.w area_h
    bcs @out
    xba             ; my * 256
    lsr a
    lsr a           ; my * 64
    clc
    adc.w tmp0
    tax
    lda.w tmp4
    bne @ov
    lda.l cells,x
    and.w #$00FF
    rts
@ov:
    lda.l ocells,x
    and.w #$00FF
    rts
@out:
    lda.w #0
    rts

; queue a DMA job: tmp2 = vram, A = source low, X = bank, Y = length, mode in tmp3
queue:
    phx
    pha
    lda.w vq_n
    cmp.w #NQ
    bcs @full
    asl a
    tax
    lda.w tmp2
    sta.w vq_vram,x
    pla
    sta.w vq_src,x
    pla
    sta.w vq_bank,x
    tya
    sta.w vq_len,x
    lda.w tmp3
    sta.w vq_mode,x
    inc.w vq_n
    rts
@full:
    pla
    plx
    rts

; ---------------------------------------------------------------------------------------------------------
; the 4 words of ground metatile mtg and overlay metatile mto into the given buffer slots
.MACRO PUT4  ; \1 = buffer offset for TL, \2 = TR, \3 = BL, \4 = BR (relative to boff), \5 = which (mtg/mto)
    lda.w \5
    ldy.w #0
    jsr mt_word
    ldx.w boff
    sta.w \1,x
    lda.w \5
    ldy.w #2
    jsr mt_word
    ldx.w boff
    sta.w \2,x
    lda.w \5
    ldy.w #4
    jsr mt_word
    ldx.w boff
    sta.w \3,x
    lda.w \5
    ldy.w #6
    jsr mt_word
    ldx.w boff
    sta.w \4,x
.ENDM

fetch2:     ; tmp0/tmp1 -> mtg, mto
    lda.w #0
    jsr cell_at
    sta.w mtg
    lda.w #1
    jsr cell_at
    sta.w mto
    rts

; build one ring column for metatile column tmp0 (rows ring_my .. +15) and queue it
build_col:
    stz.w loopn
@row:
    lda.w ring_my
    clc
    adc.w loopn
    sta.w tmp1
    and.w #15
    asl a
    asl a               ; tile row 2r, 2 bytes per word
    sta.w boff
    jsr fetch2
    PUT4 colbuf, colbuf+64, colbuf+2, colbuf+66, mtg
    PUT4 colbuf+128, colbuf+192, colbuf+130, colbuf+194, mto
    inc.w loopn
    lda.w loopn
    cmp.w #16
    bcs +
    jmp @row
+
    lda.w tmp0
    and.w #31
    asl a
    cmp.w #32
    bcc +
    clc
    adc.w #($400 - 32)
+
    sta.w tmp5
    lda.w #$81
    sta.w tmp3
    ldy.w #64
    lda.w tmp5
    clc
    adc.w #MAP1
    sta.w tmp2
    lda.w #colbuf
    ldx.w #$7E
    jsr queue
    inc.w tmp2
    lda.w #colbuf+64
    ldx.w #$7E
    jsr queue
    lda.w tmp5
    clc
    adc.w #MAP2
    sta.w tmp2
    lda.w #colbuf+128
    ldx.w #$7E
    jsr queue
    inc.w tmp2
    lda.w #colbuf+192
    ldx.w #$7E
    jsr queue
    rts

; build one ring row for metatile row tmp1 (columns ring_mx .. +31) and queue it
build_row:
    stz.w loopn
@col:
    lda.w ring_mx
    clc
    adc.w loopn
    sta.w tmp0
    and.w #31
    asl a
    asl a
    sta.w boff
    jsr fetch2
    PUT4 rowbuf, rowbuf+2, rowbuf+128, rowbuf+130, mtg
    PUT4 rowbuf+256, rowbuf+258, rowbuf+384, rowbuf+386, mto
    inc.w loopn
    lda.w loopn
    cmp.w #32
    bcs +
    jmp @col
+
    lda.w tmp1
    and.w #15
    xba
    lsr a
    lsr a               ; (my & 15) * 64 = tile row * 32
    sta.w tmp5
    lda.w #$80
    sta.w tmp3
    ldy.w #64
    lda.w #MAP1
    sta.w rowbase
    lda.w #rowbuf
    sta.w rowsrc
    jsr row4
    lda.w #MAP2
    sta.w rowbase
    lda.w #rowbuf+256
    sta.w rowsrc
    jsr row4
    rts

row4:       ; queue the 4 pieces of a 2-tile-high row: top left/right screen, bottom left/right
    lda.w tmp5
    clc
    adc.w rowbase
    sta.w tmp2
    lda.w rowsrc
    ldx.w #$7E
    ldy.w #64
    jsr queue
    lda.w tmp2
    clc
    adc.w #$400
    sta.w tmp2
    lda.w rowsrc
    clc
    adc.w #64
    ldx.w #$7E
    ldy.w #64
    jsr queue
    lda.w tmp5
    clc
    adc.w rowbase
    clc
    adc.w #32
    sta.w tmp2
    lda.w rowsrc
    clc
    adc.w #128
    ldx.w #$7E
    ldy.w #64
    jsr queue
    lda.w tmp2
    clc
    adc.w #$400
    sta.w tmp2
    lda.w rowsrc
    clc
    adc.w #192
    ldx.w #$7E
    ldy.w #64
    jsr queue
    rts

; ---------------------------------------------------------------------------------------------------------
; eng_redraw: (screen off) write the whole ring for the current camera straight into VRAM
eng_redraw:
    ENTER
    inc.w eng_lock
    lda.w #$10
    sta.w flush_ch
    jsr ring_target
    stx.w ring_mx
    sty.w ring_my
    stz.w vq_n
    lda.w ring_my
    sta.w tmp1
    lda.w #16
    sta.w redraw_n
@rows:
    jsr build_row
    jsr flush_now
    inc.w tmp1
    dec.w redraw_n
    bne @rows
    stz.w flush_ch
    dec.w eng_lock
    LEAVE

; eng_copy: copy eng_len bytes from eng_srcb:eng_src (ROM) to WRAM eng_dstb:eng_dst (bank $7E/$7F), by DMA
eng_copy:
    ENTER
    inc.w eng_lock
    lda.w #$10
    sta.w flush_ch
    lda.w eng_len
    beq @done
    lda.w eng_dst
    sta.l $2181
    sep #$20
    lda.w eng_dstb
    and.b #1
    sta.l $2183
    rep #$20
    lda.w #$8000        ; DMA mode 0 (one byte), destination $2180
    sta.l $4310
    lda.w eng_src
    sta.l $4312
    sep #$20
    lda.w eng_srcb
    sta.l $4314
    rep #$20
    lda.w eng_len
    sta.l $4315
    sep #$20
    lda.b #2
    sta.l $420B
    rep #$20
@done:
    stz.w flush_ch
    dec.w eng_lock
    LEAVE

; eng_vram: (screen off or vblank) copy eng_len bytes from eng_srcb:eng_src to VRAM word address eng_dst
eng_vram:
    ENTER
    inc.w eng_lock
    lda.w #$10
    sta.w flush_ch
    lda.w eng_dst
    sta.w tmp2
    lda.w #$80
    sta.w tmp3
    lda.w eng_src
    ldx.w eng_srcb
    ldy.w eng_len
    jsr queue
    jsr flush_now
    stz.w flush_ch
    dec.w eng_lock
    LEAVE

; eng_qvram: same, but queued for the next vertical blank (for use while the game runs)
eng_qvram:
    ENTER
    lda.w eng_dst
    sta.w tmp2
    lda.w #$80
    sta.w tmp3
    lda.w eng_src
    ldx.w eng_srcb
    ldy.w eng_len
    jsr queue
    LEAVE

; eng_m7: (screen off) Mode 7 VRAM, which interleaves the map (low bytes) and the tiles (high bytes):
; eng_ax = 0 writes eng_len map bytes, 1 writes eng_len tile bytes, both from VRAM word 0
eng_m7:
    ENTER
    inc.w eng_lock
    sep #$20
    lda.w eng_ax
    beq +
    lda.b #$80
+   sta.l $2115             ; increment after the low ($2118) or the high ($2119) byte
    rep #$20
    lda.w #0
    sta.l $2116
    lda.w eng_ax
    beq +
    lda.w #$1900            ; DMA mode 0 to $2119
    bra ++
+   lda.w #$1800            ; DMA mode 0 to $2118
++  sta.l $4310
    lda.w eng_src
    sta.l $4312
    sep #$20
    lda.w eng_srcb
    sta.l $4314
    rep #$20
    lda.w eng_len
    sta.l $4315
    sep #$20
    lda.b #2
    sta.l $420B
    lda.b #$80
    sta.l $2115             ; back to the normal word increment
    rep #$20
    dec.w eng_lock
    LEAVE

; eng_cgram: copy eng_len bytes from eng_srcb:eng_src into palette RAM at colour eng_dst (screen off / vblank)
eng_cgram:
    ENTER
    inc.w eng_lock
    lda.w #$10
    sta.w flush_ch
    sep #$20
    lda.w eng_dst
    sta.l $2121
    rep #$20
    lda.w #$2200        ; DMA mode 0, destination $2122
    sta.l $4310
    lda.w eng_src
    sta.l $4312
    sep #$20
    lda.w eng_srcb
    sta.l $4314
    rep #$20
    lda.w eng_len
    sta.l $4315
    sep #$20
    lda.b #2
    sta.l $420B
    rep #$20
    stz.w flush_ch
    dec.w eng_lock
    LEAVE

; eng_sram: eng_ret = 0 save (WRAM eng_srcb:eng_src -> SRAM $70:eng_dst), 1 load (SRAM -> WRAM), eng_len bytes
eng_sram:
    ENTER
    lda.w eng_src
    sta.b tcc__r9
    lda.w eng_srcb
    sta.b tcc__r9h
    lda.w eng_dst
    sta.b tcc__r10
    lda.w eng_sbank
    sta.b tcc__r10h
    ldy.w #0
    sep #$20
-
    cpy.w eng_len
    bcs @done
    lda.w eng_ret
    bne @load
    lda.b [tcc__r9],y
    sta.b [tcc__r10],y
    iny
    bra -
@load:
    lda.b [tcc__r10],y
    sta.b [tcc__r9],y
    iny
    bra -
@done:
    rep #$20
    LEAVE

; eng_init: defaults
eng_init:
    ENTER
    lda.w #$70
    sta.w eng_sbank
    stz.w eng_lock
    stz.w flush_ch
    stz.w pal_dirty
    stz.w bg3_dirty
    stz.w eng_scx
    stz.w eng_scy
    lda.w #512
    sta.w oam_end
    stz.w oam_base
    stz.w vq_n
    stz.w cellbuf_n
    stz.w eng_ready
    ldx.w #0
-
    stz.w act_on,x
    lda.w #$FFFF
    sta.w act_fcur,x
    inx
    inx
    cpx.w #(NACT * 2)
    bcc -
    LEAVE

; camera -> ring top-left (X = mx0, Y = my0): keep one metatile of margin on the left/top
ring_target:
    lda.w cam_x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #4
    bpl +
    lda.w #0
+
    tax
    lda.w cam_y
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #1
    bpl +
    lda.w #0
+
    tay
    rts

; run the queue right now (screen off or in vblank). DB = $7E on entry
flush_now:
    php
    rep #$30
    ldx.w #0
-
    cpx.w vq_n
    bcs @done
    phx
    txa
    asl a
    tax
    sep #$20
    lda.w vq_mode,x
    sta.l $2115
    rep #$20
    lda.w vq_vram,x
    sta.l $2116
    phx
    ldy.w vq_len,x
    lda.w vq_bank,x
    sta.w tmp5
    lda.w vq_src,x
    ldx.w flush_ch
    sta.l $4302,x
    lda.w #$1801
    sta.l $4300,x
    tya
    sta.l $4305,x
    sep #$20
    lda.w tmp5
    sta.l $4304,x
    lda.w flush_ch
    beq +
    lda.b #2            ; channel 1
    bra ++
+
    lda.b #1            ; channel 0
++
    sta.l $420B
    rep #$20
    plx
    plx
    inx
    bra -
@done:
    stz.w vq_n
    plp
    rts

; ---------------------------------------------------------------------------------------------------------
; eng_scroll: after the camera moved, bring the ring along (at most one column and one row per frame)
eng_scroll:
    ENTER
    jsr ring_target
    stx.w tmp4+0
    sty.w eng_ret
    ; columns
    lda.w tmp4
    cmp.w ring_mx
    beq @cy
    bcc @left
    ; moving right: new column = ring_mx + 32
    inc.w ring_mx
    lda.w ring_mx
    clc
    adc.w #31
    sta.w tmp0
    jsr build_col
    bra @cy
@left:
    dec.w ring_mx
    lda.w ring_mx
    sta.w tmp0
    jsr build_col
@cy:
    lda.w eng_ret
    cmp.w ring_my
    beq @done
    bcc @up
    inc.w ring_my
    lda.w ring_my
    clc
    adc.w #15
    sta.w tmp1
    jsr build_row
    bra @done
@up:
    dec.w ring_my
    lda.w ring_my
    sta.w tmp1
    jsr build_row
@done:
    LEAVE

; ---------------------------------------------------------------------------------------------------------
; eng_cell_set: cells[eng_ay*64 + eng_ax] = eng_av (eng_ret = 1: overlay layer); redraws it if it is loaded
eng_cell_set:
    ENTER
    lda.w eng_ay
    xba
    lsr a
    lsr a
    clc
    adc.w eng_ax
    tax
    sep #$20
    lda.w eng_ret
    bne +
    lda.w eng_av
    sta.l cells,x
    bra ++
+
    lda.w eng_av
    sta.l ocells,x
++
    rep #$20
    ; loaded?  ring_mx <= ax < ring_mx + 32 and ring_my <= ay < ring_my + 16
    lda.w eng_ax
    sec
    sbc.w ring_mx
    cmp.w #32
    bcc +
    jmp @out
+
    lda.w eng_ay
    sec
    sbc.w ring_my
    cmp.w #16
    bcc +
    jmp @out
+
    lda.w cellbuf_n
    cmp.w #16
    bcc +
    jmp @out
+
    asl a
    asl a
    asl a
    sta.w tmp4          ; cellbuf byte offset
    inc.w cellbuf_n
    lda.w eng_av
    and.w #$FF
    ldy.w #0
    jsr mt_word
    ldx.w tmp4
    sta.w cellbuf,x
    lda.w eng_av
    and.w #$FF
    ldy.w #2
    jsr mt_word
    ldx.w tmp4
    sta.w cellbuf+2,x
    lda.w eng_av
    and.w #$FF
    ldy.w #4
    jsr mt_word
    ldx.w tmp4
    sta.w cellbuf+4,x
    lda.w eng_av
    and.w #$FF
    ldy.w #6
    jsr mt_word
    ldx.w tmp4
    sta.w cellbuf+6,x
    ; vram = base + screen + ty*32 + (tx & 31)
    lda.w eng_ax
    and.w #31
    asl a
    sta.w tmp5
    cmp.w #32
    bcc +
    clc
    adc.w #($400 - 32)
    sta.w tmp5
+
    lda.w eng_ay
    and.w #15
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w tmp5
    ldy.w eng_ret
    beq +
    clc
    adc.w #(MAP2 - MAP1)
+
    clc
    adc.w #MAP1
    sta.w tmp2
    lda.w #$80
    sta.w tmp3
    ldy.w #4
    lda.w tmp4
    clc
    adc.w #cellbuf
    ldx.w #$7E
    jsr queue
    lda.w tmp2
    clc
    adc.w #32
    sta.w tmp2
    lda.w tmp4
    clc
    adc.w #(cellbuf + 4)
    ldx.w #$7E
    ldy.w #4
    jsr queue
@out:
    LEAVE

; eng_ocell_get: eng_ret = ocells[eng_ay*64 + eng_ax] (0 outside), eng_av = its property byte
eng_ocell_get:
    ENTER
    stz.w eng_ret
    stz.w eng_av
    lda.w eng_ax
    cmp.w area_w
    bcs @out
    lda.w eng_ay
    cmp.w area_h
    bcs @out
    xba
    lsr a
    lsr a
    clc
    adc.w eng_ax
    tax
    lda.l ocells,x
    and.w #$FF
    sta.w eng_ret
    tax
    lda.w mt_prop,x
    and.w #$FF
    sta.w eng_av
@out:
    LEAVE

; eng_cell_get: eng_ret = cells[eng_ay*64 + eng_ax], eng_av = its property byte; outside = 0 / solid
eng_cell_get:
    ENTER
    lda.w eng_ax
    cmp.w area_w
    bcs @out
    lda.w eng_ay
    cmp.w area_h
    bcs @out
    xba
    lsr a
    lsr a
    clc
    adc.w eng_ax
    tax
    lda.l cells,x
    and.w #$FF
    sta.w eng_ret
    tax
    lda.w mt_prop,x
    and.w #$FF
    sta.w eng_av
    LEAVE
@out:
    stz.w eng_ret
    lda.w #1
    sta.w eng_av
    LEAVE

; ---------------------------------------------------------------------------------------------------------
; solid at pixel (tmp0, tmp1)? -> carry set if solid
solid_px:
    lda.w tmp0
    bmi @yes
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.w area_w
    bcs @yes
    sta.w tmp4
    lda.w tmp1
    bmi @yes
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.w area_h
    bcs @yes
    xba
    lsr a
    lsr a
    clc
    adc.w tmp4
    tax
    phx
    lda.l ocells,x
    and.w #$FF
    tax
    lda.w mt_prop,x
    plx
    lsr a
    bcs @yes2           ; overlay things (rocks, weeds, stumps) block too
    lda.l cells,x
    and.w #$FF
    tax
    lda.w mt_prop,x
    lsr a
    rts                 ; carry = bit0
@yes2:
    rts
@yes:
    sec
    rts

; feet box of the actor at (A = x) and tmp3 = y blocked?  carry set if blocked
box_blocked:
    sta.w tmp2
    sec
    sbc.w #6
    sta.w tmp0
    lda.w tmp3
    sec
    sbc.w #4
    sta.w tmp1
    jsr solid_px
    bcs @yes
    lda.w tmp2
    clc
    adc.w #5
    sta.w tmp0
    jsr solid_px
    bcs @yes
    lda.w tmp3
    dec a
    sta.w tmp1
    jsr solid_px
    bcs @yes
    lda.w tmp2
    sec
    sbc.w #6
    sta.w tmp0
    jsr solid_px
    bcs @yes
    ; other solid actors (not ourselves: eng_ret holds our index * 2)
    ldy.w #0
-
    cpy.w #(NACT * 2)
    bcs @no
    cpy.w eng_ret
    beq @next
    lda.w act_on,y
    beq @next
    lda.w act_solid,y
    beq @next
    lda.w act_x,y
    sec
    sbc.w tmp2
    clc
    adc.w #11
    cmp.w #23           ; |dx| < 12
    bcs @next
    lda.w act_y,y
    sec
    sbc.w tmp3
    clc
    adc.w #5
    cmp.w #11           ; |dy| < 6
    bcs @next
    sec
    rts
@next:
    iny
    iny
    bra -
@no:
    clc
    rts
@yes:
    sec
    rts

; eng_move: actor eng_av moves by (eng_ax, eng_ay) signed, sliding along walls; eng_ret = 1 if it was blocked
eng_move:
    ENTER
    lda.w eng_av
    asl a
    sta.w eng_ret
    tax
    stz.w tmp5          ; blocked flag
    lda.w eng_ax
    beq @y
    lda.w act_y,x
    sta.w tmp3
    lda.w act_x,x
    clc
    adc.w eng_ax
    pha
    jsr box_blocked
    pla
    bcs @bx
    ldx.w eng_ret
    sta.w act_x,x
    bra @y
@bx:
    inc.w tmp5
@y:
    ldx.w eng_ret
    lda.w eng_ay
    beq @done
    lda.w act_y,x
    clc
    adc.w eng_ay
    sta.w tmp3
    lda.w act_x,x
    jsr box_blocked
    bcs @by
    ldx.w eng_ret
    lda.w tmp3
    sta.w act_y,x
    bra @done
@by:
    inc.w tmp5
@done:
    lda.w tmp5
    sta.w eng_ret
    LEAVE

; ---------------------------------------------------------------------------------------------------------
; eng_frame: queue sprite frame uploads, build OAM for the actors (y-sorted), mark the frame ready
eng_frame:
    ENTER
    ; 1. frames to upload
    ldx.w #0
@up:
    cpx.w #(NACT * 2)
    bcc +
    jmp @sort
+
    lda.w act_on,x
    beq @nextup
    lda.w act_fsrc,x
    cmp.w act_fcur,x
    bne @load
    lda.w act_fbank,x
    cmp.w act_fcurb,x
    beq @nextup
@load:
    lda.w vq_n
    cmp.w #(NQ - 4)
    bcs @nextup         ; queue full: try next frame
    lda.w act_fsrc,x
    sta.w act_fcur,x
    sta.w tmp0
    lda.w act_fbank,x
    sta.w act_fcurb,x
    sta.w tmp1
    lda.w act_slot,x
    asl a
    asl a
    asl a
    asl a               ; tile * 16 words
    clc
    adc.w #OBJ_VRAM
    sta.w tmp2
    lda.w #$80
    sta.w tmp3
    phx
    lda.w #4
    sta.w tmp4
    lda.w act_on,x
    cmp.w #2
    bcc +
    lda.w #2            ; small actors (2) and raised small actors (3): a 16x16 frame = 2 rows of 2 tiles
    sta.w tmp4
+
-
    ldy.w #64
    lda.w tmp0
    ldx.w tmp1
    jsr queue
    lda.w tmp0
    clc
    adc.w #64
    sta.w tmp0
    lda.w tmp2
    clc
    adc.w #(16 * 16)    ; next tile row of the sprite sheet
    sta.w tmp2
    dec.w tmp4
    bne -
    plx
@nextup:
    inx
    inx
    jmp @up
@sort:
    ; 2. order the actors by y (insertion sort, largest y first so it is drawn on top)
    stz.w sort_n          ; count
    ldx.w #0
@collect:
    cpx.w #(NACT * 2)
    bcs @sorted
    lda.w act_on,x
    beq @nc
    ; insert x into act_order[0..sort_n) keeping act_y descending
    ldy.w sort_n
    sty.w sort_i
@shift:
    ldy.w sort_i
    beq @put
    dey
    dey
    phx
    lda.w act_order,y
    tax
    lda.w act_y,x
    plx
    cmp.w act_y,x
    bcs @put            ; order[y] >= ours: stop
    lda.w act_order,y
    sta.w act_order+2,y
    sty.w sort_i
    bra @shift
@put:
    ldy.w sort_i
    txa
    sta.w act_order,y
    inc.w sort_n
    inc.w sort_n
@nc:
    inx
    inx
    bra @collect
@sorted:
    ; 3. OAM: two 16x16 sprites per tall actor
    lda.w oam_base
    asl a
    asl a
    tay                 ; OAM byte offset
    ldx.w #0
    stx.w sort_i
@oam:
    ldx.w sort_i
    cpx.w sort_n
    bcc +
    jmp @hide
+
    lda.w act_order,x
    tax
    ; screen x = act_x - cam_x - 8
    lda.w act_x,x
    sec
    sbc.w cam_x
    sec
    sbc.w #8
    sta.w tmp0
    clc
    adc.w #16
    bmi @skip
    cmp.w #(256 + 16 + 1)
    bcs @skip
    ; screen y of feet
    lda.w act_y,x
    sec
    sbc.w cam_y
    sta.w tmp1
    bmi @skip
    cmp.w #(224 + 32)
    bcs @skip
    lda.w act_on,x
    cmp.w #2
    beq @small
    cmp.w #3
    beq @raised
    ; top half
    lda.w tmp1
    sec
    sbc.w #32
    sta.w tmp2
    lda.w act_slot,x
    sta.w tmp3
    jsr put_spr
    lda.w tmp1
    sec
    sbc.w #16
    sta.w tmp2
    lda.w act_slot,x
    clc
    adc.w #32
    sta.w tmp3
    jsr put_spr
    bra @skip
@raised:
    ; a 16x16 piece worn on the upper half of a tall actor (sorted just in front of it)
    lda.w tmp1
    sec
    sbc.w #33
    sta.w tmp2
    lda.w act_slot,x
    sta.w tmp3
    jsr put_spr
    bra @skip
@small:
    lda.w tmp1
    sec
    sbc.w #16
    sta.w tmp2
    lda.w act_slot,x
    sta.w tmp3
    jsr put_spr
@skip:
    inc.w sort_i
    inc.w sort_i
    jmp @oam
@hide:
    tya
    lsr a
    lsr a
    sta.w oam_used
-
    cpy.w oam_end
    bcs @done
    tyx
    lda.w #$F000        ; x = 0, y = 240: below the screen
    sta.l oamMemory,x
    iny
    iny
    iny
    iny
    bra -
@done:
    lda.w #1
    sta.w eng_ready
    LEAVE

; one 16x16 sprite at (tmp0, tmp2) tile tmp3, attribute of actor X -> OAM byte offset Y; Y += 4
put_spr:
    stx.w cur_act
    sty.w cur_spr
    cpy.w oam_end
    bcc +
    jmp @out
+
    lda.w tmp2
    cmp.w #224
    bcc +
    cmp.w #$FFF1        ; slightly above the top edge still shows (y wraps)
    bcs +
    jmp @out
+
+
    tyx
    sep #$20
    lda.w tmp0
    sta.l oamMemory,x
    lda.w tmp2
    sta.l oamMemory+1,x
    lda.w tmp3
    sta.l oamMemory+2,x
    rep #$20
    ldx.w cur_act
    lda.w act_attr,x
    sta.w tmp4
    lda.w tmp3
    and.w #$100         ; tile bit 8 -> attribute bit 0
    beq +
    lda.w tmp4
    ora.w #1
    sta.w tmp4
+
    ldx.w cur_spr
    sep #$20
    lda.w tmp4
    sta.l oamMemory+3,x
    rep #$20
    lda.w cur_spr
    lsr a
    lsr a
    and.w #3
    asl a
    tax
    lda.l hi_mask,x
    sta.w eng_ax
    lda.w tmp0
    and.w #$100
    beq +
    lda.l hi_xbit,x
+
    sta.w eng_ay
    lda.w cur_spr
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.l oamMemory+512,x
    and.w eng_ax
    ora.w eng_ay
    sta.l oamMemory+512,x
    rep #$20
    lda.w cur_spr
    clc
    adc.w #4
    tay
@out:
    ldx.w cur_act
    rts

hi_mask: .dw $FC, $F3, $CF, $3F
hi_xbit: .dw $01, $04, $10, $40

; ---------------------------------------------------------------------------------------------------------
; eng_nmi: called from the vertical blank interrupt (D = NMI registers, DB = $7E)
eng_nmi:
    php
    phb
    rep #$30
    pea $7e7e
    plb
    plb
    ; the NMI can land in the middle of an engine routine: keep its scratch variables
    lda.w tmp0
    pha
    lda.w tmp1
    pha
    lda.w tmp2
    pha
    lda.w tmp3
    pha
    lda.w tmp4
    pha
    lda.w tmp5
    pha
    lda.w flush_ch
    pha
    lda.w eng_lock
    beq +
    jmp @scroll
+
    lda.w eng_ready
    bne +
    jmp @scroll
+
    stz.w flush_ch
    jsr flush_now
    stz.w cellbuf_n
    lda.w pal_dirty
    beq ++
    ldx.w #0
-
    lsr.w pal_dirty
    bcc +
    phx
    txa
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #128
    sep #$20
    sta.l $2121
    rep #$20
    txa
    xba
    lsr a
    lsr a
    lsr a               ; x * 32 bytes
    clc
    adc.w #pal_ram
    sta.l $4302
    lda.w #$2200
    sta.l $4300
    sep #$20
    lda.b #$7E
    sta.l $4304
    rep #$20
    lda.w #32
    sta.l $4305
    sep #$20
    lda.b #1
    sta.l $420B
    rep #$20
    plx
+
    inx
    lda.w pal_dirty
    bne -
++
    lda.w bg3_dirty
    beq +
    stz.w bg3_dirty
    lda.w #MAP3
    sta.w tmp2
    lda.w #$80
    sta.w tmp3
    lda.w #bg3map
    ldx.w #$7E
    ldy.w #2048
    jsr queue
    jsr flush_now
+
    lda.w cam_x
    sta.w eng_scx
    lda.w cam_y
    sta.w eng_scy
    stz.w eng_ready
@scroll:
    sep #$20
    lda.w eng_scx
    sta.l $210D
    lda.w eng_scx+1
    sta.l $210D
    lda.w eng_scx
    sta.l $210F
    lda.w eng_scx+1
    sta.l $210F
    rep #$20
    lda.w eng_scy
    dec a
    sep #$20
    sta.l $210E
    xba
    sta.l $210E
    xba
    sta.l $2110
    xba
    sta.l $2110
    rep #$20
    rep #$30
    pla
    sta.w flush_ch
    pla
    sta.w tmp5
    pla
    sta.w tmp4
    pla
    sta.w tmp3
    pla
    sta.w tmp2
    pla
    sta.w tmp1
    pla
    sta.w tmp0
    plb
    plp
    rtl

.ENDS
