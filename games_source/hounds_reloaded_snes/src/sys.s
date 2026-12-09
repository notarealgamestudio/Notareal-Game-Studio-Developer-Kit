; ===================================================================== core system
; Conventions: all public routines are JSL/RTL, entered and exited with A16/I16, DB=$80, D=$0000.

; ------------------------------------------------------------------ reset / init
reset_fast:
    sep #$20
    lda #$01
    sta $420D               ; FastROM
    lda #$80
    pha
    plb
    rep #$30
    lda #$0000
    tcd
    ldx #$1FFF
    txs
    jsl init_regs
    jsl clear_mem
    jsl apu_boot
    rep #$30
    lda #$ACE1
    sta.b rng
    jsl save_load
    rep #$30
    lda #ST_BOOT
    sta.b game_state
    sep #$20
    lda #$81                ; NMI on + auto joypad
    sta $4200
    rep #$20
    jml main_loop

init_regs:
    sep #$20
    lda #$8F
    sta $2100               ; forced blank
    ldx #$2101
@l1:
    stz $00,x
    inx
    cpx #$210D
    bne @l1
@l2:                        ; scroll regs written twice
    stz $00,x
    stz $00,x
    inx
    cpx #$2115
    bne @l2
    lda #$80
    sta $2115
    stz $2116
    stz $2117
    stz $211A
    ldx #$211B
@l3:
    stz $00,x
    stz $00,x
    inx
    cpx #$2121
    bne @l3
    ldx #$2123
@l4:
    stz $00,x
    inx
    cpx #$2134
    bne @l4
    lda #$30
    sta $2130               ; color math off
    stz $4200
    lda #$FF
    sta $4201
    stz $420B
    stz $420C
    rep #$20
    rtl

; clear WRAM (except stack page area in use), VRAM, CGRAM, OAM
clear_mem:
    rep #$30
    ; low RAM $0000-$1EFF
    ldx #$0000
@lr:
    stz $0000,x
    inx
    inx
    cpx #$1F00
    bne @lr
    ; WRAM $7E2000-$7FFFFF via DMA fixed source (128KB - 8KB)
    sep #$20
    stz $2181
    lda #$20
    sta $2182
    stz $2183
    lda #$08
    sta $4300               ; fixed source, B-bus single
    lda #$80
    sta $4301               ; $2180
    rep #$20
    lda #zero_word
    sta $4302
    sep #$20
    lda #^zero_word
    sta $4304
    rep #$20
    lda #$E000
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    ; second half $7F0000-$7FFFFF
    stz $2181
    stz $2182
    lda #$01
    sta $2183
    rep #$20
    lda #$0000              ; 0 = 65536
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    ; VRAM
    lda #$80
    sta $2115
    stz $2116
    stz $2117
    lda #$09                ; fixed, 2 regs
    sta $4300
    lda #$18
    sta $4301
    rep #$20
    lda #$0000
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    ; CGRAM
    stz $2121
    lda #$0A                ; fixed, write twice
    sta $4300
    lda #$22
    sta $4301
    rep #$20
    lda #512
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    jsl oam_clear
    jsl oam_upload_now
    rep #$20
    rtl

zero_word:
    .dw 0

; ------------------------------------------------------------------ main loop helpers
; wait_frame: signal frame ready, wait for NMI, then read input
wait_frame:
    rep #$30
    jsl oam_finish
    rep #$30
    jsl sound_flush
    rep #$30
    lda #1
    sta.b nmi_ready
@w:
    lda.b nmi_ready
    bne @w
    jsl read_input
    rtl

; ------------------------------------------------------------------ NMI
nmi_handler:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    sep #$20
    lda #$80
    pha
    plb
    lda $4210
    rep #$20
    lda #$0000
    tcd
    lda.b nmi_ready
    bne @go
    inc.b lagframe
    jmp @out
@go:
    sep #$20
    lda #$80
    sta $2100               ; force blank during uploads (restored below) - keeps VRAM safe
    stz $420C               ; HDMA off while updating
    rep #$20
    ; ---- OAM
    stz $2102
    lda #$0400              ; DMA mode 0 to $2104
    sta $4300
    lda #OAM_BUF
    sta $4302
    lda #544
    sta $4305
    sep #$20
    stz $4304               ; bank $00 mirror of low WRAM
    lda #$01
    sta $420B
    rep #$20
    ; ---- palette
    lda pal_dirty
    beq @nopal
    stz pal_dirty
    sep #$20
    stz $2121
    rep #$20
    lda #$2200
    sta $4300
    lda #PAL_BUF
    sta $4302
    lda #512
    sta $4305
    sep #$20
    stz $4304
    lda #$01
    sta $420B
    rep #$20
@nopal:
    ; ---- DMA queue (VRAM)
    jsr nmi_dmaq
    lda ko_on
    beq @nko
    jsr ko_nmi
@nko:
    jsl m3d_nmi
    ; ---- BG3 dirty rows
    jsr nmi_hud
    ; ---- registers
    sep #$20
    lda s_bgmode
    sta $2105
    lda s_tm
    sta $212C
    lda s_ts
    sta $212D
    lda s_tmw
    sta $212E
    lda s_tsw
    sta $212F
    lda s_cgwsel
    sta $2130
    lda s_cgadsub
    sta $2131
    lda s_w12sel
    sta $2123
    lda s_w34sel
    sta $2124
    lda s_wobjsel
    sta $2125
    lda s_wbglog
    sta $212A
    lda s_w1l
    sta $2126
    lda s_w1r
    sta $2127
    ; fixed color: split 15-bit into 3 writes
    lda s_coldata
    and #$1F
    ora #$20
    sta $2132
    rep #$20
    lda s_coldata
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    and #$1F
    ora #$40
    sta $2132
    rep #$20
    lda s_coldata
    xba
    lsr a
    lsr a
    sep #$20
    and #$1F
    ora #$80
    sta $2132
    ; scroll
    lda s_bg1h
    clc
    adc shake_x
    sta $210D
    lda s_bg1h+1
    sta $210D
    lda s_bg1v
    sta $210E
    lda s_bg1v+1
    sta $210E
    lda s_bg2h
    sta $210F
    lda s_bg2h+1
    sta $210F
    lda s_bg2v
    sta $2110
    lda s_bg2v+1
    sta $2110
    lda s_bg3h
    sta $2111
    lda s_bg3h+1
    sta $2111
    lda s_bg3v
    sta $2112
    lda s_bg3v+1
    sta $2112
    ; mode 7
    lda s_m7sel
    sta $211A
    lda s_m7a
    sta $211B
    lda s_m7a+1
    sta $211B
    lda s_m7b
    sta $211C
    lda s_m7b+1
    sta $211C
    lda s_m7c
    sta $211D
    lda s_m7c+1
    sta $211D
    lda s_m7d
    sta $211E
    lda s_m7d+1
    sta $211E
    lda s_m7x
    sta $211F
    lda s_m7x+1
    sta $211F
    lda s_m7y
    sta $2120
    lda s_m7y+1
    sta $2120
    ; HDMA channel table pointers (prepared by main loop)
    rep #$30
    ldx #0
@hd:
    lda hdma_ptrs,x
    beq @hn
    txa
    asl a
    asl a
    asl a                   ; channel*16 (x = ch*2)
    tay
    lda hdma_ptrs,x
    sta $4302,y
    lda hdma_ctrl,x
    sta $4300,y             ; control | bbus<<8
    sep #$20
    lda hdma_bank,x
    sta $4304,y
    sta $4307,y
    rep #$20
@hn:
    inx
    inx
    cpx #16
    bne @hd
@lineck:
    sep #$20
    lda s_hdmaen
    sta $420C
    lda s_inidisp
    sta $2100
    rep #$20
    stz.b nmi_ready
@out:
    rep #$30
    inc.b frame
    jsl apu_keepalive_nmi
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; process queued DMA transfers (VRAM). budget 6KB per frame
nmi_dmaq:
    rep #$30
    lda dmaq_n
    beq @done
    ldx #0
    stz nmi_tmp
@lp:
    lda DMAQ+0,x
    sta $2116
    sep #$20
    lda DMAQ+5,x
    sta $2115
    lda DMAQ+4,x
    sta $4304
    rep #$20
    lda #$1801
    sta $4300
    lda DMAQ+2,x
    sta $4302
    lda DMAQ+6,x
    sta $4305
    clc
    adc nmi_tmp
    sta nmi_tmp
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    txa
    clc
    adc #8
    tax
    dec dmaq_n
    beq @done
    lda nmi_tmp
    cmp #6144
    bcc @lp
    ; leftover entries: move them to front
    lda dmaq_n
    sta nmi_tmp
    ldy #0
@mv:
    lda DMAQ,x
    sta DMAQ,y
    lda DMAQ+2,x
    sta DMAQ+2,y
    lda DMAQ+4,x
    sta DMAQ+4,y
    lda DMAQ+6,x
    sta DMAQ+6,y
    txa
    clc
    adc #8
    tax
    tya
    clc
    adc #8
    tay
    dec nmi_tmp
    bne @mv
@done:
    rts

; upload dirty BG3 rows (BG3 map at VRAM word $4800)
nmi_hud:
    rep #$30
    lda hud_dirty
    ora hud_dirty+2
    beq @done
    sep #$20
    lda #$80
    sta $2115
    lda #$7E
    sta $4304
    rep #$20
    lda #$1801
    sta $4300
    ldy #0                  ; row
@row:
    ; test bit y of 32-bit mask
    lda hud_dirty
    lsr a
    bcc @skip
    tya
    asl a
    asl a
    asl a
    asl a
    asl a                   ; row*32 words
    pha
    clc
    adc bg3_vram
    sta $2116
    pla
    asl a                   ; bytes
    clc
    adc #BG3_MAP & $FFFF
    sta $4302
    lda #64
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
@skip:
    lsr hud_dirty+2
    ror hud_dirty
    iny
    cpy #32
    bne @row
    stz hud_dirty
    stz hud_dirty+2
@done:
    rts

; ------------------------------------------------------------------ DMA queue API
; dmaq_add: t0 = vram word addr, ptr0 = src long, t1 = bytes. (vmain $80)
dmaq_add:
    rep #$30
    lda dmaq_n
    cmp #62
    bcs @full
    asl a
    asl a
    asl a
    tax
    lda.b t0
    sta DMAQ+0,x
    lda.b ptr0
    sta DMAQ+2,x
    lda.b ptr0+2
    and #$00FF
    ora #$8000              ; vmain $80 in high byte
    sta DMAQ+4,x
    lda.b t1
    sta DMAQ+6,x
    inc dmaq_n
@full:
    rtl

; dmaq_add_col: column transfer (vmain $81 = +32 words)
dmaq_add_col:
    rep #$30
    lda dmaq_n
    cmp #62
    bcs @full
    asl a
    asl a
    asl a
    tax
    lda.b t0
    sta DMAQ+0,x
    lda.b ptr0
    sta DMAQ+2,x
    lda.b ptr0+2
    and #$00FF
    ora #$8100
    sta DMAQ+4,x
    lda.b t1
    sta DMAQ+6,x
    inc dmaq_n
@full:
    rtl

; immediate VRAM upload (only during forced blank): t0 = vram word addr, ptr0 = src, t1 = bytes
vram_upload_now:
    rep #$30
    sep #$20
    lda #$80
    sta $2115
    rep #$20
    lda.b t0
    sta $2116
    lda #$1801
    sta $4300
    lda.b ptr0
    sta $4302
    sep #$20
    lda.b ptr0+2
    sta $4304
    rep #$20
    lda.b t1
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    rtl

; vram_fill_now: t0 = vram word addr, t1 = bytes, t2 = word value
vram_fill_now:
    rep #$30
    lda.b t2
    sta.b t3
    sep #$20
    lda #$80
    sta $2115
    rep #$20
    lda.b t0
    sta $2116
    lda #$1809
    sta $4300
    lda #t3
    sta $4302
    sep #$20
    stz $4304
    rep #$20
    lda.b t1
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    rtl

; ------------------------------------------------------------------ OAM
oam_clear:
    rep #$30
    ldx #0
    lda #$F000              ; x=0, y=$F0
@l:
    sta OAM_BUF,x
    stz OAM_BUF+2,x
    inx
    inx
    inx
    inx
    cpx #512
    bne @l
    ldx #0
@h:
    stz OAM_BUF+512,x
    inx
    inx
    cpx #32
    bne @h
    stz oam_idx
    stz oam_hidx
    rtl

; oam_put: t0 = x (signed screen), t1 = y, t2 = tile|attr<<8, t3 = size (0 small,1 large)
oam_put:
    rep #$30
    lda oam_hidx
    cmp #128
    bcs @full
    ldx oam_idx
    lda.b t0
    cmp #256
    bcc @xok
    cmp #$FFC0              ; -64 .. -1 allowed
    bcs @xok
    rtl
@xok:
    sep #$20
    lda.b t0
    sta OAM_BUF,x
    lda.b t1
    sta OAM_BUF+1,x
    rep #$20
    lda.b t2
    sta OAM_BUF+2,x
    ; high bits
    ldy oam_hidx
    lda.b t0
    xba
    and #$0001              ; x bit 8
    sta.b t9
    lda.b t3
    and #$0001
    asl a
    ora.b t9
    sep #$20
    sta OAM_HI_TMP,y
    rep #$20
    inx
    inx
    inx
    inx
    stx oam_idx
    inc oam_hidx
@full:
    rtl

; finish OAM: hide unused, pack high table
oam_finish:
    rep #$30
    ldx oam_idx
    lda oam_idx
    cmp oam_last
    bcc @hl
    sta oam_last            ; nothing new to hide beyond this frame's last slot
    bra @pack
@hl:
    lda oam_last
    stx oam_last
    sta.b t9
@hide:
    cpx.b t9
    bcs @pack
    sep #$20
    lda #$F0
    sta OAM_BUF+1,x
    rep #$20
    inx
    inx
    inx
    inx
    bra @hide
@pack:
    ; pack OAM_HI_TMP[0..oam_hidx) into 2-bit fields, rest zero
    ldy #0
    ldx #0
@pk:
    cpy oam_hidx
    bcs @zero
    sep #$20
    lda OAM_HI_TMP+3,y
    asl a
    asl a
    ora OAM_HI_TMP+2,y
    asl a
    asl a
    ora OAM_HI_TMP+1,y
    asl a
    asl a
    ora OAM_HI_TMP,y
    sta OAM_BUF+512,x
    rep #$20
    iny
    iny
    iny
    iny
    inx
    cpx #32
    bne @pk
    bra @end
@zero:
    sep #$20
    stz OAM_BUF+512,x
    rep #$20
    inx
    cpx #32
    bne @zero
@end:
    ; clear tmp entries beyond used count (so partial groups pack correctly next frame)
    ldy oam_hidx
    tya
    clc
    adc #4
    and #$00FC
    sta.b t9
@cl:
    cpy.b t9
    bcs @done
    sep #$20
    lda #0
    sta OAM_HI_TMP,y
    rep #$20
    iny
    bra @cl
@done:
    stz oam_idx
    stz oam_hidx
    rtl

oam_upload_now:
    rep #$30
    sep #$20
    stz $2102
    stz $2103
    rep #$20
    lda #$0400
    sta $4300
    lda #OAM_BUF
    sta $4302
    lda #544
    sta $4305
    sep #$20
    stz $4304
    lda #$01
    sta $420B
    rep #$20
    rtl

; ------------------------------------------------------------------ input
read_input:
    rep #$30
    sep #$20
@w:
    lda $4212
    and #$01
    bne @w
    rep #$20
    ldx #0
@p:
    lda.b joy,x
    sta.b joyp,x
    inx
    inx
    cpx #8
    bne @p
    lda $4218
    sta.b joy
    lda $421A
    sta.b joy+2
    stz.b joy+4
    stz.b joy+6
    jsr read_multitap
    lda mtap_on
    beq @nomt
    lda $421E               ; port 2 data2 = pad 3 (IOBit high during auto-read)
    sta.b joy+4
    lda mtap_p4
    sta.b joy+6
@nomt:
    ldx #0
@n:
    lda.b joyp,x
    eor #$FFFF
    and.b joy,x
    sta.b joyn,x
    inx
    inx
    cpx #8
    bne @n
    rtl

; Super Multitap on port 2: detect (data2 reads 1s while latched) and read pad 4 manually (IOBit low)
read_multitap:
    sep #$20
    lda #$01
    sta $4016
    ldx #8
    stz mtap_tmp
@d:
    lda $4017
    lsr a
    lsr a
    rol mtap_tmp
    dex
    bne @d
    stz $4016
    lda mtap_tmp
    cmp #$FF
    beq @yes
    stz mtap_on
    stz mtap_on+1
    lda #$FF
    sta $4201
    rep #$20
    rts
@yes:
.a8
    lda #1
    sta mtap_on
    stz mtap_on+1
    lda #$7F
    sta $4201               ; IOBit low -> pads 4/5 on the data lines
    ldx #16
    rep #$20
    stz mtap_p4
    sep #$20
@b:
    lda $4017
    lsr a                   ; data1 = pad 4
    rep #$20
    rol mtap_p4
    sep #$20
    dex
    bne @b
    lda #$FF
    sta $4201
    rep #$20
    rts

; ------------------------------------------------------------------ RNG (xorshift16)
rand:
    rep #$30
    lda.b rng
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    eor.b rng
    sta.b rng
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    eor.b rng
    sta.b rng
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    eor.b rng
    sta.b rng
    rtl

; ------------------------------------------------------------------ math
; div16x8: A = dividend (16), X = divisor (8)  -> A = quotient, X = remainder
div16:
    rep #$30
    sta $4204
    sep #$20
    txa
    sta $4206
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda $4216
    tax
    lda $4214
    rtl
; mul8: A = a (8), X = b (8) -> A = product 16
mul8:
    rep #$30
    sep #$20
    sta $4202
    txa
    sta $4203
    nop
    nop
    nop
    nop
    rep #$20
    lda $4216
    rtl

; ------------------------------------------------------------------ palettes
; pal_load: ptr0 = src long, t0 = first color index, t1 = count  (into PAL_BASE and PAL_BUF)
pal_load:
    rep #$30
    lda.b t0
    asl a
    tax
    ldy #0
@l:
    lda.b [ptr0],y
    sta PAL_BASE,x
    sta PAL_BUF,x
    inx
    inx
    iny
    iny
    dec.b t1
    bne @l
    lda #1
    sta pal_dirty
    rtl

; pal_apply_fade: compute PAL_BUF from PAL_BASE with brightness handled by INIDISP (cheap)
; brightness fade handled through s_inidisp.
fade_step:
    rep #$30
    lda fade_cur
    cmp fade_level
    beq @done
    bcc @up
    dec fade_cur
    bra @set
@up:
    inc fade_cur
@set:
    lda fade_cur
    sta s_inidisp
@done:
    rtl
; fade_out_wait: fade to black over ~16 frames
fade_out:
    rep #$30
    stz fade_level
@l:
    jsl fade_step
    jsr wait_frame_local
    lda fade_cur
    bne @l
    rtl
fade_in:
    rep #$30
    lda #15
    sta fade_level
@l:
    jsl fade_step
    jsr wait_frame_local
    lda fade_cur
    cmp #15
    bne @l
    rtl
wait_frame_local:
    jsl wait_frame
    rts

; palette swap: copy one 16-color sub-palette (t0 = dest palette index 0..15 of CGRAM rows, ptr0 = src)
pal_set_row:
    rep #$30
    lda.b t0
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy #0
@l:
    lda.b [ptr0],y
    sta PAL_BUF,x
    sta PAL_BASE,x
    inx
    inx
    iny
    iny
    cpy #32
    bne @l
    lda #1
    sta pal_dirty
    rtl

; ------------------------------------------------------------------ text (BG3 shadow)
; text_clear: clear BG3 shadow map, mark all rows dirty
text_clear:
    rep #$30
    ldx #0
    lda #$0020              ; space tile, palette 0, priority 0
@l:
    sta.l BG3_MAP,x
    inx
    inx
    cpx #2048
    bne @l
    lda #$FFFF
    sta hud_dirty
    sta hud_dirty+2
    rtl
; text_clear_rows: t0 = first row, t1 = count
text_clear_rows:
    rep #$30
@r:
    lda.b t0
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy #32
    lda #$0020
@c:
    sta.l BG3_MAP,x
    inx
    inx
    dey
    bne @c
    lda.b t0
    jsr mark_row
    inc.b t0
    dec.b t1
    bne @r
    rtl
mark_row_l:
    jsr mark_row
    rtl
mark_row:   ; A = row
    and #$001F
    asl a
    asl a
    tax
    lda.l bit32_tab,x
    ora hud_dirty
    sta hud_dirty
    lda.l bit32_tab+2,x
    ora hud_dirty+2
    sta hud_dirty+2
    rts
bit32_tab:
    .dw $0001,$0000, $0002,$0000, $0004,$0000, $0008,$0000, $0010,$0000, $0020,$0000, $0040,$0000, $0080,$0000
    .dw $0100,$0000, $0200,$0000, $0400,$0000, $0800,$0000, $1000,$0000, $2000,$0000, $4000,$0000, $8000,$0000
    .dw $0000,$0001, $0000,$0002, $0000,$0004, $0000,$0008, $0000,$0010, $0000,$0020, $0000,$0040, $0000,$0080
    .dw $0000,$0100, $0000,$0200, $0000,$0400, $0000,$0800, $0000,$1000, $0000,$2000, $0000,$4000, $0000,$8000

; clear HUD rows to the dark panel tile (t0 row, t1 count)
text_clear_rows_hud:
    rep #$30
@r:
    lda.b t0
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy #32
    lda #$2012
@c:
    sta.l BG3_MAP,x
    inx
    inx
    dey
    bne @c
    lda.b t0
    jsr mark_row
    inc.b t0
    dec.b t1
    bne @r
    rtl

; print: ptr0 = string (long, 0-terminated, '\n' = 10 newline), t0 = col, t1 = row, t2 = attr (palette<<10 | prio<<13)
; codes: 1..7 set palette (code-1)
print:
    rep #$30
    lda ko_on               ; Korean: print the translation if there is one
    beq @en
    lda.b ptr0              ; callers reuse ptr0 (bank) for their next string: keep it
    pha
    lda.b ptr0+2
    pha
    jsr ko_find
    bcc @nf
    jsr ko_print
    pla
    sta.b ptr0+2
    pla
    sta.b ptr0
    rtl
@nf:
    pla
    sta.b ptr0+2
    pla
    sta.b ptr0
@en:
    lda.b t1
    jsr mark_row
    lda.b t1
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    asl a
    tax
    stx.b t4                ; line start
    ldy #0
@l:
    lda.b [ptr0],y
    and #$00FF
    beq @end
    iny
    cmp #10
    beq @nl
    cmp #8
    bcc @pal
    ora.b t2
    sta.l BG3_MAP,x
    inx
    inx
    bra @l
@pal:
    dec a
    xba
    asl a
    asl a
    and #$1C00
    sta.b t5
    lda.b t2
    and #$E3FF
    ora.b t5
    sta.b t2
    bra @l
@nl:
    inc.b t1
    lda.b t1
    phx
    jsr mark_row
    plx
    lda.b t4
    clc
    adc #64
    sta.b t4
    tax
    bra @l
@end:
    sty.b t6                ; length consumed
    rtl

print_en:   ; print, always the English string
    rep #$30
    lda ko_on
    pha
    stz ko_on
    jsl print
    rep #$30
    pla
    sta ko_on
    rtl

; print_num: A = value, t0 col, t1 row, t2 attr, t3 = digits (1-5), leading spaces if t7=1 else zeros
print_num:
    rep #$30
    sta.b t5
    lda.b t1
    jsr mark_row
    lda.b t1
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    clc
    adc.b t3
    dec a
    asl a
    tax                     ; position of last digit
    ldy.b t3
@d:
    phx
    lda.b t5
    ldx #10
    jsl div16
    sta.b t5
    txa
    plx
    clc
    adc #'0'
    ora.b t2
    sta.l BG3_MAP,x
    dex
    dex
    dey
    beq @done
    lda.b t5
    bne @d
    lda.b t7
    beq @d
@sp:
    lda #' '
    ora.b t2
    sta.l BG3_MAP,x
    dex
    dex
    dey
    bne @sp
@done:
    rtl

; put a raw tile word at (t0 col, t1 row): A = tile word
put_tile:
    rep #$30
    pha
    lda.b t1
    jsr mark_row
    lda.b t1
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    asl a
    tax
    pla
    sta.l BG3_MAP,x
    rtl

; ------------------------------------------------------------------ APU
; Boot the SPC: upload blocks listed in spc_blocks (addr16, src24, len16) terminated by len=0
apu_boot:
    rep #$30
    sep #$20
@w1:
    lda $2140
    cmp #$AA
    bne @w1
    lda $2141
    cmp #$BB
    bne @w1
    rep #$20
    lda #$00CC
    sta.b t3                ; kick value
    ldx #0                  ; block table index
@blk:
    lda.l spc_blocks+5,x    ; len
    beq @exec
    sta.b t2
    lda.l spc_blocks,x
    sta $2142
    lda.l spc_blocks+2,x
    sta.b ptr0
    lda.l spc_blocks+3,x
    sta.b ptr0+1
    phx
    sep #$20
    lda #$01
    sta $2141
    lda.b t3
    sta $2140
@ke:
    cmp $2140
    bne @ke
    rep #$20
    ldy #0
@byte:
    sep #$20
    lda.b [ptr0],y
    sta $2141
    tya
    sta $2140
@be:
    cmp $2140
    bne @be
    rep #$20
    iny
    cpy.b t2
    bne @byte
    ; next kick = (last index + 3) & $FF, nonzero
    tya
    inc a
    inc a
    and #$00FF
    bne @kz
    lda #$0001
@kz:
    sta.b t3
    plx
    txa
    clc
    adc #7
    tax
    bra @blk
@exec:
    lda #$0200
    sta $2142
    sep #$20
    stz $2141
    lda.b t3
    sta $2140
@ee:
    cmp $2140
    bne @ee
@rdy:
    lda $2143
    cmp #$5A
    bne @rdy
    rep #$20
    lda.b t3
    and #$00FF
    sta.b apu_seq
    stz sfxq_n
    lda #$FFFF
    sta music_cur
    rtl

; apu_cmd: A = cmd (low byte), X = argA, Y = argB  (waits for ack with timeout)
apu_cmd:
    rep #$30
    sep #$20
    sta $2141
    txa
    sta $2142
    tya
    sta $2143
    rep #$20
    lda.b apu_seq
    inc a
    and #$00FF
    sta.b apu_seq
    sep #$20
    sta $2140
    rep #$10
    ldx #4000
@w:
    cmp $2140
    beq @ok
    dex
    bne @w
@ok:
    rep #$30
    rtl

; queue an SFX: A = sfx id, X = pan (0 centre,1 left,2 right)
sfx_play:
    rep #$30
    phx
    ldx sfxq_n
    cpx #8
    bcs @full
    sta sfxq,x
    pla
    sta sfxq_arg,x
    inx
    inx
    stx sfxq_n
    rtl
@full:
    plx
    rtl

; play a voice line now-ish (next flush). A = sample id
voice_play:     ; A = sample | pitch-high<<8
    rep #$30
    inc a                   ; +1 so sample 0 is non-zero
    sta voice_pending       ; sent by sound_flush as soon as the previous line has finished
    rtl

music_play:
    rep #$30
    cmp music_cur
    beq @same
    sta music_cur
    tax
    lda #2
    ldy #0
    jsl apu_cmd
@same:
    rtl
music_stop:
    rep #$30
    lda #$FFFF
    sta music_cur
    lda #3
    ldx #0
    ldy #0
    jsl apu_cmd
    rtl

sound_flush:
    rep #$30
    lda voice_cool
    beq @nc
    dec voice_cool
@nc:
    lda voice_pending
    beq @nv
    lda voice_cool
    bne @nv
    lda voice_pending
    dec a
    pha
    and #$00FF
    tax
    pla
    xba
    and #$00FF
    tay                     ; pitch high byte (0 = default)
    stz voice_pending
    lda #90                 ; ~1.5s: let the line finish before the next one
    sta voice_cool
    lda #4
    jsl apu_cmd
@nv:
    ldx #0
@l:
    cpx sfxq_n
    bcs @done
    phx
    lda sfxq_arg,x
    tay
    lda sfxq,x
    tax
    lda #1
    jsl apu_cmd
    plx
    inx
    inx
    cpx #6                  ; max 3 per frame
    bcc @l
@done:
    stz sfxq_n
    rtl

apu_keepalive_nmi:
    rtl

; ------------------------------------------------------------------ SRAM save
; layout at $700000: "HNDS" + SAVE_SIZE bytes of save struct + checksum word
save_write:
    rep #$30
    lda #$4E48              ; "HN"
    sta.l $700000
    lda #$5344              ; "DS"
    sta.l $700002
    ldx #0
    stz.b t0
@l:
    lda SAVE,x
    sta.l $700004,x
    clc
    adc.b t0
    sta.b t0
    inx
    inx
    cpx #SAVE_SIZE
    bne @l
    lda.b t0
    eor #$5A5A
    sta.l $700004,x
    rtl

save_load:
    rep #$30
    lda.l $700000
    cmp #$4E48
    bne @new
    lda.l $700002
    cmp #$5344
    bne @new
    ldx #0
    stz.b t0
@l:
    lda.l $700004,x
    clc
    adc.b t0
    sta.b t0
    inx
    inx
    cpx #SAVE_SIZE
    bne @l
    lda.b t0
    eor #$5A5A
    cmp.l $700004,x
    bne @new
    ldx #0
@c:
    lda.l $700004,x
    sta SAVE,x
    inx
    inx
    cpx #SAVE_SIZE
    bne @c
    lda #1
    sta save_valid
    rtl
@new:
    jsl save_defaults
    stz save_valid
    rtl

; ===================================================================== Korean text: 16x16 Hangul glyphs cached on BG3
; Strings are looked up by address (binary search in ko_map). A syllable is 2x2 BG3 tiles (2 columns, 2 rows);
; ASCII in Korean strings stays 8x8. Glyphs load on demand into a cache: big mode (menus) BG3 chars at $3000,
; 128 glyphs in tiles 256-767; small mode (Mode 7 screens) chars at $4000, 32 glyphs in tiles 128-255.
KO_REV  = $7E6400       ; glyph id -> cache slot + 1 (byte)
KO_SLOT = $7E6C00       ; cache slot -> glyph id (word)
KO_Q    = $7E6E00       ; NMI upload queue: (tile, glyph id) x 128

; NMI: upload up to 40 queued glyphs (64 bytes each)
ko_nmi:
    rep #$30
    lda ko_qt
    cmp ko_qh
    beq @x
    lda #40
    sta ko_nq
@l:
    ldx ko_qt
    lda.l KO_Q,x
    asl a
    asl a
    asl a
    clc
    adc ko_vbase
    sta $2116
    lda.l KO_Q+2,x
    pha
    and #$01FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    ora #$8000
    sta $4302
    pla
    xba
    lsr a
    and #$007F
    clc
    adc #(ko_gl0 >> 16)
    sep #$20
    sta $4304
    lda #$80
    sta $2115
    rep #$20
    lda #$1801
    sta $4300
    lda #64
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    lda ko_qt
    clc
    adc #4
    and #$01FF
    sta ko_qt
    cmp ko_qh
    beq @x
    dec ko_nq
    bne @l
@x:
    rts
; clear the cache's VRAM tiles (forced blank) and the queue
ko_vclear:
    stz ko_qh
    stz ko_qt
    lda ko_base
    asl a
    asl a
    asl a
    clc
    adc ko_vbase
    sta.b t0
    lda ko_cap
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                   ; cap*64 bytes
    sta.b t1
    stz.b t2
    jsl vram_fill_now
    rep #$30
    rts

; scene setup (from scene_begin, forced blank): language on/off + big cache
ko_scene_l:
    rep #$30
    stz ko_on
    stz ko_direct
    lda.b game_state
    cmp #ST_MISSION
    bne ko_enable_l_go
    rtl
ko_enable_l_go:
    lda sv_cheat
    and #$0100
    beq @x
    lda #1
    sta ko_on
    sta ko_direct
    lda #$3000
    sta ko_vbase
    lda #256
    sta ko_base
    lda #128
    sta ko_cap
    stz ko_pin
    jsr ko_flush_all
    jsr ko_vclear
    ; font and logo copies below the cache
    lda #$3000
    sta.b t0
    lda #(font & $FFFF)
    sta.b ptr0
    lda #(font >> 16)
    sta.b ptr0+2
    lda #2048
    sta.b t1
    jsl vram_upload_now
    rep #$30
    lda #$3400
    sta.b t0
    lda #(logo_chr & $FFFF)
    sta.b ptr0
    lda #(logo_chr >> 16)
    sta.b ptr0+2
    lda #logo_chr_SIZE
    sta.b t1
    jsl vram_upload_now
    rep #$30
    sep #$20
    lda #$03
    sta $210C               ; BG3 chars at $3000
    rep #$20
@x:
    rtl
; scene_menu (results / briefings run inside missions too): language back on
ko_enable_l:
    rep #$30
    lda ko_on
    bne @x
    jmp ko_enable_l_go
@x:
    rtl
; Mode 7 screens use VRAM $0000-$3FFF: small cache at $4000 (tiles 128-255)
ko_small_l:
    rep #$30
    lda ko_on
    beq @x
    lda #$4000
    sta ko_vbase
    lda #128
    sta ko_base
    lda #32
    sta ko_cap
    stz ko_pin
    jsr ko_flush_all
    jsr ko_vclear
    lda #$4000              ; the 8x8 font back at $4000 (the big-mode clear wiped it)
    sta.b t0
    lda #(font & $FFFF)
    sta.b ptr0
    lda #(font >> 16)
    sta.b ptr0+2
    lda #2048
    sta.b t1
    jsl vram_upload_now
    rep #$30
    sep #$20
    lda #$04
    sta $210C
    rep #$20
@x:
    rtl
; scene_end: glyphs placed so far are the screen's static text (kept when the cache refills)
ko_scene_end_l:
    rep #$30
    lda ko_n
    sta ko_pin
    stz ko_direct
    rtl
ko_flush_all:
    stz ko_pin
ko_flush:   ; drop cache slots from ko_pin up
    ldy ko_pin
@l:
    cpy ko_n
    bcs @d
    tya
    asl a
    tax
    lda.l KO_SLOT,x
    tax
    sep #$20
    lda #0
    sta.l KO_REV,x
    rep #$20
    iny
    bra @l
@d:
    lda ko_pin
    sta ko_n
    rts
ko_flush_l:
    rep #$30
    jsr ko_flush
    rtl

; ptr0 = English string -> carry set + ptr0 = Korean version if there is one
ko_find:
    rep #$30
    lda.b ptr0+2
    and #$00FF
    sta ko_khi
    stz ko_lo
    lda #KO_N
    sta ko_hi
@bs:
    lda ko_lo
    cmp ko_hi
    bcs @chk
    clc
    adc ko_hi
    lsr a
    sta ko_mid
    jsr @ent
    lda.l ko_map+2,x
    and #$00FF
    cmp ko_khi
    bcc @less
    bne @ge
    lda.l ko_map,x
    cmp.b ptr0
    bcc @less
@ge:
    lda ko_mid
    sta ko_hi
    bra @bs
@less:
    lda ko_mid
    inc a
    sta ko_lo
    bra @bs
@chk:
    lda ko_lo
    cmp #KO_N
    bcs @no
    sta ko_mid
    jsr @ent
    lda.l ko_map+2,x
    and #$00FF
    cmp ko_khi
    bne @no
    lda.l ko_map,x
    cmp.b ptr0
    bne @no
    lda.l ko_map+3,x
    sta.b ptr0
    lda.l ko_map+5,x
    and #$00FF
    sta.b ptr0+2
    sec
    rts
@no:
    clc
    rts
@ent:       ; X = mid*6
    lda ko_mid
    asl a
    sta ko_t
    asl a
    clc
    adc ko_t
    tax
    rts
ko_find_l:
    jsr ko_find
    rtl

; A = glyph id -> A = first BG3 tile of its 2x2 block (loaded into the cache if needed)
ko_glyph:
    rep #$30
    sta ko_g
    tax
    lda.l KO_REV,x
    and #$00FF
    beq @miss
    dec a
    asl a
    asl a
    clc
    adc ko_base
    rts
@miss:
    lda ko_n
    cmp ko_cap
    bcc @room
    lda ko_pin              ; full: drop the dynamic part (or everything if static text filled it)
    cmp ko_cap
    bcc @fl
    stz ko_pin
@fl:
    jsr ko_flush
@room:
    lda ko_n
    asl a
    tax
    lda ko_g
    sta.l KO_SLOT,x
    tax
    lda ko_n
    inc a
    sep #$20
    sta.l KO_REV,x
    rep #$20
    lda ko_n
    asl a
    asl a
    clc
    adc ko_base
    sta ko_tile
    inc ko_n
    ; upload the 4 tiles (64 bytes): src = glyph bank (gid/512) : $8000 + (gid%512)*64
    lda.b t0
    pha
    lda.b t1
    pha
    lda.b ptr0
    pha
    lda.b ptr0+2
    pha
    lda ko_g
    and #$01FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    ora #$8000
    sta.b ptr0
    lda ko_g
    xba
    lsr a
    and #$007F
    clc
    adc #(ko_gl0 >> 16)
    sta.b ptr0+2
    lda ko_tile
    asl a
    asl a
    asl a
    clc
    adc ko_vbase
    sta.b t0
    lda #64
    sta.b t1
    lda ko_direct
    beq @q
    jsl vram_upload_now
    bra @up
@q:
    ; queue for the NMI (never dropped): tile + glyph id
    lda ko_qh
    tax
    lda ko_tile
    sta.l KO_Q,x
    lda ko_g
    sta.l KO_Q+2,x
    txa
    clc
    adc #4
    and #$01FF
    sta ko_qh
@up:
    rep #$30
    pla
    sta.b ptr0+2
    pla
    sta.b ptr0
    pla
    sta.b t1
    pla
    sta.b t0
    lda ko_tile
    rts

; print a Korean string: ptr0, t0 col, t1 row, t2 attr (as print); a syllable is 2x2 cells
ko_print:
    rep #$30
    lda.b t1
    sta ko_row
    jsr ko_mark2
    lda.b t1
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    asl a
    sta ko_ls               ; line start
    sta ko_x
    lda.b t0
    sta ko_col
    ldy #0
@l:
    lda.b [ptr0],y
    and #$00FF
    bne @c
    jmp @end
@c:
    iny
    cmp #10
    bne @n1
    lda ko_row
    inc a
    inc a
    sta ko_row
    jsr ko_mark2
    lda ko_ls
    clc
    adc #128
    sta ko_ls
    sta ko_x
    lda.b t0
    sta ko_col
    bra @l
@n1:
    cmp #8
    bcs @n2
    dec a                   ; palette code
    xba
    asl a
    asl a
    and #$1C00
    sta ko_t
    lda.b t2
    and #$E3FF
    ora ko_t
    sta.b t2
    bra @l
@n2:
    cmp #$80
    bcs @gl
    ; ASCII: 8x8 on the top row, blank below
    ldx ko_col
    cpx #32
    bcs @sk1
    ora.b t2
    ldx ko_x
    sta.l BG3_MAP+64,x
    lda #' '
    ora.b t2
    sta.l BG3_MAP,x
@sk1:
    inc ko_col
    lda ko_x
    inc a
    inc a
    sta ko_x
    jmp @l
@gl:
    and #$007F
    xba
    sta ko_t
    lda.b [ptr0],y
    and #$00FF
    iny
    ora ko_t
    phy
    jsr ko_glyph
    ply
    ora.b t2
    sta ko_t
    lda ko_col
    cmp #31
    bcs @sk2
    ldx ko_x
    lda ko_t
    sta.l BG3_MAP,x
    inc a
    sta.l BG3_MAP+2,x
    inc a
    sta.l BG3_MAP+64,x
    inc a
    sta.l BG3_MAP+66,x
@sk2:
    lda ko_col
    inc a
    inc a
    sta ko_col
    lda ko_x
    clc
    adc #4
    sta ko_x
    jmp @l
@end:
    sty.b t6
    rts
ko_mark2:
    lda ko_row
    jsr mark_row
    lda ko_row
    inc a
    jsr mark_row
    rts
ko_print_l:
    jsr ko_print
    rtl

; one character of a Korean dialogue line at (dlg_pos, tmp_b) from [dlg_ptr]; advances both
ko_type_char_l:
    rep #$30
    lda.b [dlg_ptr]
    and #$00FF
    cmp #$80
    bcs @g
    inc.b dlg_ptr
    ora #$2000
    pha
    lda dlg_pos
    sta.b t0
    lda tmp_b
    inc a                   ; ASCII sits on the glyph baseline
    sta.b t1
    pla
    jsl put_tile
    rep #$30
    inc dlg_pos
    rtl
@g:
    and #$007F
    xba
    sta ko_t
    inc.b dlg_ptr
    lda.b [dlg_ptr]
    and #$00FF
    ora ko_t
    inc.b dlg_ptr
    jsr ko_glyph
    ora #$2000
    sta ko_t
    lda tmp_b
    sta ko_row
    jsr ko_mark2
    lda tmp_b
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc dlg_pos
    asl a
    tax
    lda ko_t
    sta.l BG3_MAP,x
    inc a
    sta.l BG3_MAP+2,x
    inc a
    sta.l BG3_MAP+64,x
    inc a
    sta.l BG3_MAP+66,x
    inc dlg_pos
    inc dlg_pos
    rtl
