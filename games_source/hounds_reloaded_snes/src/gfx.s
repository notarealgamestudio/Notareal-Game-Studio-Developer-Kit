; ===================================================================== scenes, VRAM streaming, HDMA effects
; VRAM map (word addresses):
;  $0000-$3FFF BG1/BG2 chars (4bpp)  | Mode 7: map+chars
;  $4000-$47FF BG3 chars (font 0-127, logo 128-255)
;  $4800-$4BFF BG3 map
;  $5000-$57FF BG1 map 64x32  | $5800-$5FFF BG2 map 64x32
;  $6000-$7FFF OBJ chars: tiles 0-127 streamed slots, 128-255 boss, 256-383 FX
VRAM_BG3CHR = $4000
VRAM_BG3MAP = $4800
VRAM_BG1MAP = $5000
VRAM_BG2MAP = $5800
VRAM_OBJ    = $6000

.macro LDPTR p, lbl
    lda #(\lbl & $FFFF)
    sta.b \p
    lda #(\lbl >> 16)
    sta.b \p+2
.endm
.macro UPLOAD vaddr, lbl, size
    lda #\vaddr
    sta.b t0
    LDPTR ptr0, \lbl
    lda #\size
    sta.b t1
    jsl vram_upload_now
.endm
.macro PALLOAD first, lbl, count
    LDPTR ptr0, \lbl
    lda #\first
    sta.b t0
    lda #\count
    sta.b t1
    jsl pal_load
.endm
.macro PRINT col, row, attr, lbl
    lda #\col
    sta.b t0
    lda #\row
    sta.b t1
    lda #\attr
    sta.b t2
    LDPTR ptr0, \lbl
    jsl print
.endm

; ------------------------------------------------------------------ scene setup
scene_begin:
    rep #$30
    sep #$20
    lda #$80
    sta $2100
    stz $420C
    rep #$20
    stz s_hdmaen
    stz dmaq_n
    ldx #0
@h:
    stz hdma_ptrs,x
    inx
    inx
    cpx #16
    bne @h
    stz s_bg1h
    stz s_bg1v
    stz s_bg2h
    stz s_bg2v
    stz s_bg3h
    stz s_bg3v
    stz s_cgwsel
    stz s_cgadsub
    stz s_coldata
    stz s_tmw
    stz s_tsw
    stz s_ts
    stz s_w12sel
    stz s_w34sel
    stz s_wobjsel
    stz s_wbglog
    stz flash_timer
    stz m3d_on
    lda #VRAM_BG3MAP
    sta bg3_vram
    stz m3_wq_n
    stz shake_timer
    stz shake_x
    stz fade_cur
    stz s_inidisp
    lda #$0100
    sta s_m7a
    sta s_m7d
    stz s_m7b
    stz s_m7c
    stz s_m7sel
    jsl oam_clear
    jsl oam_finish
    jsl oam_upload_now
    jsl text_clear
    ; common registers
    sep #$20
    lda #$03
    sta $2101               ; OBJ 8x8/16x16, base $6000
    stz $210B               ; BG1/BG2 chars at $0000
    lda #$04
    sta $210C               ; BG3 chars at $4000
    lda #$51
    sta $2107               ; BG1 map $5000 64x32
    lda #$59
    sta $2108               ; BG2 map $5800 64x32
    lda #$48
    sta $2109               ; BG3 map $4800 32x32
    rep #$20
    lda #$0009
    sta s_bgmode
    lda #$0014
    sta s_tm
    ; font + BG3 palette + common sprite gfx
    UPLOAD VRAM_BG3CHR, font, 2048
    UPLOAD VRAM_BG3CHR+$400, logo_chr, logo_chr_SIZE
    UPLOAD VRAM_OBJ+$1000, spr_fx, 4096
    PALLOAD 0, pal_bg3, 32
    PALLOAD 128+6*16, pal_fx, 16
    PALLOAD 128+7*16, pal_frozen, 16
    PALLOAD 128+2*16, pal_infected, 16
    PALLOAD 128+3*16, pal_alien, 16
    ; clear BG3 map in VRAM now (shadow uploaded via dirty rows later)
    lda #VRAM_BG3MAP
    sta.b t0
    lda #2048
    sta.b t1
    lda #$0020
    sta.b t2
    jsl vram_fill_now
    jsl ko_scene_l
    rtl

; finish setup: upload palette + BG3 now, enable display (brightness 0, fade in by caller)
scene_end:
    rep #$30
    jsl ko_scene_end_l
    ; upload palette directly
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
    stz pal_dirty
    ; BG3 shadow
    lda bg3_vram
    sta.b t0
    lda #(BG3_MAP & $FFFF)
    sta.b ptr0
    lda #$007E
    sta.b ptr0+2
    lda #2048
    sta.b t1
    jsl vram_upload_now
    stz hud_dirty
    stz hud_dirty+2
    stz fade_cur
    stz s_inidisp
    jsl wait_frame
    rtl

; scene_menu: dark skyline backdrop (theme 0 BG2 + sky gradient HDMA) with BG3 text panels
scene_menu:
    rep #$30
    jsl scene_begin
    jsl ko_enable_l
    UPLOAD $0000, bg_checkpoint_chr, bg_checkpoint_chr_SIZE
    UPLOAD VRAM_BG2MAP, bg_checkpoint_bg2, 4096
    LDPTR ptr0, bg_checkpoint_pal
    lda #32
    sta.b t0
    lda #48
    sta.b t1
    jsl pal_load
    ; dim the backdrop palette for legibility (palette swap trick: darken row 2)
    ldx #64
@dim:
    lda PAL_BUF,x
    lsr a
    and #%0011110111101111
    sta PAL_BUF,x
    inx
    inx
    cpx #96
    bne @dim
    lda #$0016              ; BG2 + BG3 + OBJ
    sta s_tm
    lda #$FFE0              ; scroll BG2 so skyline sits low
    sta s_bg2v
    ; sky gradient on colour 0
    lda #0
    sta.b t0
    LDPTR ptr0, sky_checkpoint
    jsl hdma_rom_cgram
    rtl

; hdma_rom_cgram: channel t0 = CGRAM gradient from ROM table ptr0
hdma_rom_cgram:
    rep #$30
    lda.b t0
    asl a
    tax
    lda.b ptr0
    sta hdma_ptrs,x
    lda #$2103              ; mode 3, B=$21
    sta hdma_ctrl,x
    lda.b ptr0+2
    sta hdma_bank,x
    lda.l bit_ch,x
    ora s_hdmaen
    sta s_hdmaen
    rtl
bit_ch:
    .dw $01,$02,$04,$08,$10,$20,$40,$80

; generic: set HDMA channel (t0 = ch, t1 = ctrl|bbus<<8, ptr0 = table long)
hdma_set:
    rep #$30
    lda.b t0
    asl a
    tax
    lda.b ptr0
    sta hdma_ptrs,x
    lda.b t1
    sta hdma_ctrl,x
    lda.b ptr0+2
    sta hdma_bank,x
    lda.l bit_ch,x
    ora s_hdmaen
    sta s_hdmaen
    rtl

; draw a bordered panel with BG3 tiles: t0 col, t1 row, t2 w, t3 h (attr palette 4 = grey frame + prio)
draw_panel:
    rep #$30
    lda.b t1
    sta.b t5
    stz.b t6                ; row counter
@row:
    lda.b t5
    jsr mark_row_long
    lda.b t5
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    asl a
    tax
    ldy #0
@col:
    ; choose tile by position
    lda.b t6
    bne @notop
    lda #2
    cpy #0
    bne @t1
    lda #1
@t1:
    pha
    tya
    inc a
    cmp.b t2
    bne @t2
    pla
    lda #3
    bra @put
@t2:
    pla
    bra @put
@notop:
    lda.b t6
    inc a
    cmp.b t3
    bne @mid
    lda #7
    cpy #0
    bne @b1
    lda #6
    bra @put
@b1:
    pha
    tya
    inc a
    cmp.b t2
    bne @b2
    pla
    lda #8
    bra @put
@b2:
    pla
    bra @put
@mid:
    lda #18
    cpy #0
    bne @m1
    lda #4
    bra @put
@m1:
    pha
    tya
    inc a
    cmp.b t2
    bne @m2
    pla
    lda #5
    bra @put
@m2:
    pla
@put:
    ora #$3000              ; palette 4, priority
    sta.l BG3_MAP,x
    inx
    inx
    iny
    cpy.b t2
    bne @col
    inc.b t5
    inc.b t6
    lda.b t6
    cmp.b t3
    bne @row
    rtl
mark_row_long:
    jsl mark_row_l
    rts

; ------------------------------------------------------------------ soldier palettes (palette swapping)
build_sol_pal:
    rep #$30
    sta.b t7
    stx.b t8
    sty.b t9
    lda.b t7
    clc
    adc #8
    sta.b t0
    LDPTR ptr0, pal_soldier
    jsl pal_set_row
    ; destination byte offset of colour 2 in OBJ row
    lda.b t7
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #256+4
    tax
    lda.b t8
    cmp #$10
    bcs @team
    asl a
    sta.b t5
    asl a
    asl a
    clc
    adc.b t5                ; *10
    clc
    adc #(pal_armor & $FFFF)
    sta.b ptr0
    lda #(pal_armor >> 16)
    sta.b ptr0+2
    bra @copy
@team:
    and #$0001
    beq @red
    lda #10
@red:
    clc
    adc #(pal_team & $FFFF)
    sta.b ptr0
    lda #(pal_team >> 16)
    sta.b ptr0+2
@copy:
    ldy #0
@cl:
    lda.b [ptr0],y
    sta PAL_BUF,x
    sta PAL_BASE,x
    inx
    inx
    iny
    iny
    cpy #10
    bne @cl
    ; class accent colours -> indices 12,13
    lda.b t9
    asl a
    asl a
    tay
    lda.b t7
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #256+24
    tax
    phx
    tyx
    lda.l pal_accent,x
    sta.b t5
    lda.l pal_accent+2,x
    sta.b t6
    plx
    lda.b t5
    sta PAL_BUF,x
    sta PAL_BASE,x
    lda.b t6
    sta PAL_BUF+2,x
    sta PAL_BASE+2,x
    lda #1
    sta pal_dirty
    rtl

; ------------------------------------------------------------------ sprite streaming (smart VRAM)
; slot tile base: k<8: k*2 ; k>=8: 64+(k-8)*2
slot_tile:
    .dw 0,2,4,6,8,10,12,14,64,66,68,70,72,74,76,78
; queue a 16x16 "half" (128 bytes ROM) into slot k, part p (0 top,1 bottom)
; in: t0 = slot, t1 = part, ptr1 = source long
stream_half:
    rep #$30
    lda.b t0
    asl a
    tax
    lda.l slot_tile,x
    ldx.b t1
    beq @top
    clc
    adc #32
@top:
    asl a
    asl a
    asl a
    asl a                   ; *16 words
    clc
    adc #VRAM_OBJ
    sta.b t2
    ; row 0: 64 bytes
    lda.b t2
    sta.b t0
    lda.b ptr1
    sta.b ptr0
    lda.b ptr1+2
    sta.b ptr0+2
    lda #64
    sta.b t1
    jsl dmaq_add
    ; row 1: +16 tiles (+256 words)
    lda.b t2
    clc
    adc #256
    sta.b t0
    lda.b ptr1
    clc
    adc #64
    sta.b ptr0
    lda #64
    sta.b t1
    jsl dmaq_add
    rtl

; stream_entities: upload changed frames (budget 5 entities per frame)
stream_entities:
    rep #$30
    lda #5
    sta tmp_d
    ldx #0
@lp:
    lda e_type,x
    beq @next
    lda e_slot,x
    cmp #$00FF
    beq @next
    lda e_frame,x
    cmp e_up,x
    beq @next
    sta e_up,x
    stx cur_ent
    jsr stream_one
    ldx cur_ent
    dec tmp_d
    beq @done
@next:
    inx
    inx
    cpx #MAXE*2
    bne @lp
@done:
    rtl

; stream_one: entity at cur_ent (x). frame key in e_frame
stream_one:
    ldx cur_ent
    lda e_type,x
    cmp #ET_SOLDIER
    bne @notsol
    lda mode
    cmp #1
    beq @sol_side
    ; top-down soldier: key = cls<<8 | ang<<1 | fr  -> index = cls*16 + ang*2 + fr
    lda e_frame,x
    and #$00FF
    sta.b t3
    lda e_frame,x
    xba
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t3
    jmp @td_half
@sol_side:
    ; key: cls<<8 | top<<4 | bot
    lda e_frame,x
    xba
    and #$00FF
    sta.b t3                ; cls
    ; base = cls * SOL_CLASS_STRIDE
    lda.b t3
    asl a
    tax
    lda.l sol_class_ofs,x
    sta.b t4
    ldx cur_ent
    lda e_frame,x
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    xba
    lsr a                   ; *128
    clc
    adc.b t4
    clc
    adc #(spr_soldier & $FFFF)
    sta.b ptr1
    lda #(spr_soldier >> 16)
    sta.b ptr1+2
    lda e_slot,x
    sta.b t0
    stz.b t1
    jsl stream_half
    ldx cur_ent
    lda e_frame,x
    and #$000F
    clc
    adc #SOL_TOPS
    xba
    lsr a
    clc
    adc.b t4
    clc
    adc #(spr_soldier & $FFFF)
    sta.b ptr1
    lda e_slot,x
    sta.b t0
    lda #1
    sta.b t1
    jsl stream_half
    rts
@notsol:
    lda mode
    cmp #1
    beq @en_side
    ; top-down enemy: key = kind(0 infected,1 alien,2 brute)<<8 | ang<<1 | fr ; index = TD_ENEMY_BASE + kind*16 + ...
    lda e_frame,x
    and #$00FF
    sta.b t3
    lda e_frame,x
    xba
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t3
    clc
    adc #TD_ENEMY_BASE
@td_half:
    xba
    lsr a                   ; *128
    clc
    adc #(spr_td & $FFFF)
    sta.b ptr1
    lda #(spr_td >> 16)
    sta.b ptr1+2
    ldx cur_ent
    lda e_slot,x
    sta.b t0
    stz.b t1
    jsl stream_half
    rts
@en_side:
    ; key = type<<8 | frame ; offset = enemy_ofs[type] + frame*256 (brute: *512)
    lda e_frame,x
    xba
    and #$00FF
    asl a
    tay
    tyx
    lda.l enemy_ofs,x
    sta.b t4
    ldx cur_ent
    lda e_frame,x
    and #$00FF
    xba                     ; *256
    sta.b t5
    lda e_kind,x
    cmp #BEH_BRUTE
    bne @n2
    asl.b t5                ; *512
@n2:
    lda.b t4
    clc
    adc.b t5
    clc
    adc #(spr_enemy & $FFFF)
    sta.b ptr1
    lda #(spr_enemy >> 16)
    sta.b ptr1+2
    lda e_slot,x
    sta.b t0
    stz.b t1
    jsl stream_half
    ldx cur_ent
    lda.b ptr1
    clc
    adc #128
    sta.b ptr1
    lda e_slot,x
    sta.b t0
    lda #1
    sta.b t1
    jsl stream_half
    ldx cur_ent
    lda e_kind,x
    cmp #BEH_BRUTE
    bne @done
    lda.b ptr1
    clc
    adc #128
    sta.b ptr1
    lda e_slot,x
    inc a
    sta.b t0
    stz.b t1
    jsl stream_half
    ldx cur_ent
    lda.b ptr1
    clc
    adc #128
    sta.b ptr1
    lda e_slot,x
    inc a
    sta.b t0
    lda #1
    sta.b t1
    jsl stream_half
@done:
    rts

sol_class_ofs:
    .dw 0, SOL_CLASS_STRIDE, SOL_CLASS_STRIDE*2, SOL_CLASS_STRIDE*3
enemy_ofs:
    .dw ENEMY_OFS_CIVILIAN, ENEMY_OFS_SOLDIER, ENEMY_OFS_RUNNER, ENEMY_OFS_CRAWLER, ENEMY_OFS_EXPLODER, ENEMY_OFS_SCREAMER
    .dw ENEMY_OFS_SPITTER, ENEMY_OFS_STALKER, ENEMY_OFS_BRUTE, ENEMY_OFS_HUNTER, ENEMY_OFS_GUARD, ENEMY_OFS_COMMANDER

; ------------------------------------------------------------------ HDMA builders (side-scroll)
; parallax bands for BG2 (mode 2 write-twice to $210F): rows 0-63 x/16, 64-127 x/4, 128-183 x/2, rest x/2
build_parallax:
    rep #$30
    ; band values
    lda cam_x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0                ; far sky
    lda cam_x
    lsr a
    lsr a
    sta.b t1                ; skyline
    lda cam_x
    lsr a
    sta.b t2                ; near
    ldx #0
    lda #64
    sta.l HD_BG2,x
    lda.b t0
    sta.l HD_BG2+1,x
    lda #64
    sta.l HD_BG2+3,x
    lda.b t1
    sta.l HD_BG2+4,x
    lda #96
    sta.l HD_BG2+6,x
    lda.b t2
    sta.l HD_BG2+7,x
    lda #0
    sta.l HD_BG2+9,x
    rtl

; perspective floor: BG1 HOFS per line. rows 0..183 = cam, rows 184..223 = cam*(1 + (y-184)/64)
build_floor:
    rep #$30
    lda cam_x
    clc
    adc shake_x
    sta.b t0
    ; header: 127 lines (non repeat), value; 57 lines (to 184); then repeat block 40 lines
    lda #127
    sta.l HD_BG1
    lda.b t0
    sta.l HD_BG1+1
    lda #57
    sta.l HD_BG1+3
    lda.b t0
    sta.l HD_BG1+4
    sep #$20
    lda #$80|40
    sta.l HD_BG1+6
    rep #$20
    ldx #7
    ldy #0
@lp:
    ; value = cam + (cam * y) / 64 , y = 0..39 ; computed as cam + ((cam>>2) * y)>>4
    lda.b t0
    lsr a
    lsr a
    sta.b t1
    tya
    sta.b t2
    ; t1 * t2 via repeated add (y < 40, cheap enough with shift-add)
    stz.b t3
    lda.b t2
@m:
    beq @md
    lsr a
    bcc @ms
    pha
    lda.b t3
    clc
    adc.b t1
    sta.b t3
    pla
@ms:
    asl.b t1
    bra @m
@md:
    lda.b t3
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b t0
    sta.l HD_BG1,x
    inx
    inx
    iny
    cpy #40
    bne @lp
    sep #$20
    lda #0
    sta.l HD_BG1,x
    rep #$20
    rtl

; flashlight cone (dark missions): window 1 per line; centre (flashlight_x, flashlight_y), facing via t0 (0 right/1 left)
build_flashlight:
    ; per line: lit span = small halo around the soldier + forward cone that widens with distance
    ; flashlight_x = soldier screen x, flashlight_y = gun height, flash_dir: 0 right / 1 left
    rep #$30
    ldx #0
    ldy #0
@lp:
    tya
    sec
    sbc flashlight_y
    bpl @p
    eor #$FFFF
    inc a
@p:
    sta.b t1                ; |dy|
    ; cone start distance = |dy|*3 ; cone length 150
    asl a
    clc
    adc.b t1
    sta.b t2
    cmp #150
    bcc @cone
    ; outside the cone vertically: only the halo (|dy| < 34 below / 20 above)
    lda.b t1
    cmp #26
    bcs @none
    lda #14
    sta.b t2
    lda flashlight_x
    sec
    sbc #12
    sta.b t3
    lda flashlight_x
    clc
    adc #12
    sta.b t4
    bra @clip
@cone:
    lda flash_dir
    bne @left
    ; facing right: [x-12 or x+start, x+150]
    lda.b t1
    cmp #26
    bcs @r1
    lda flashlight_x
    sec
    sbc #12
    bra @r2
@r1:
    lda flashlight_x
    clc
    adc.b t2
@r2:
    sta.b t3
    lda flashlight_x
    clc
    adc #150
    sta.b t4
    bra @clip
@left:
    lda flashlight_x
    sec
    sbc #150
    sta.b t3
    lda.b t1
    cmp #26
    bcs @l1
    lda flashlight_x
    clc
    adc #12
    bra @l2
@l1:
    lda flashlight_x
    sec
    sbc.b t2
@l2:
    sta.b t4
@clip:
    lda.b t3
    bpl @c1
    lda #0
    sta.b t3
@c1:
    cmp #256
    bcc @c2
    lda #255
    sta.b t3
@c2:
    lda.b t4
    bpl @c3
    lda #0
    sta.b t4
@c3:
    cmp #256
    bcc @ok
    lda #255
    sta.b t4
    bra @ok
@none:
    lda #255
    sta.b t3
    stz.b t4
@ok:
    lda #1
    sta.l HD_WIN,x
    sep #$20
    lda.b t3
    sta.l HD_WIN+1,x
    lda.b t4
    sta.l HD_WIN+2,x
    rep #$20
    inx
    inx
    inx
    iny
    cpy #224
    beq @end
    jmp @lp
@end:
    lda #0
    sta.l HD_WIN,x
    rtl

; ------------------------------------------------------------------ colour math effects
; fx_flash: A = frames, X = colour (15-bit) : additive full-screen flash
fx_flash:
    rep #$30
    sta flash_timer
    stx flash_color
    rtl
; called each frame during combat to set colour-math registers
update_colormath:
    rep #$30
    lda flash_timer
    beq @noflash
    dec flash_timer
    lda #$0000              ; fixed colour, always
    sta s_cgwsel
    lda #$003F              ; add on all layers
    sta s_cgadsub
    lda flash_timer
    asl a
    asl a
    cmp #31
    bcc @fl
    lda #31
@fl:
    sta.b t0
    ldx flash_color
    bne @red
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b t0
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b t0
@red:
    sta s_coldata
    rtl
@noflash:
    lda dark
    beq @normal
    ; darkness: subtract fixed grey outside flashlight window (colour window W1)
    lda #$0020              ; prevent colour maths inside the colour window (flashlight beam)
    sta s_cgwsel
    lda #$00A3              ; subtract on BG1, BG2, backdrop
    sta s_cgadsub
    lda #%0011100111001110  ; grey 14
    sta s_coldata
    lda #$0020              ; colour window: W1 enable (bit5)
    sta s_wobjsel
    rtl
@normal:
    lda #$0002              ; add sub screen
    sta s_cgwsel
    lda #$0010              ; OBJ (palettes 4-7) blend: explosions, smoke, freeze glow
    ldx players
    cpx #3
    bcc @ob
    lda #0                  ; players 3/4 use OBJ rows 4/5: no OBJ blending
@ob:
    sta s_cgadsub
    lda #$0003
    sta s_ts                ; sub screen: BG1+BG2
    stz s_wobjsel
    rtl

; palette cycling for emissive light tiles (BG palette 4 colours 13-15)
cycle_lights:
    rep #$30
    inc pal_tick
    lda pal_tick
    and #$0007
    bne @done
    inc light_frame
    lda light_frame
    and #$0003
    sta.b t0
    asl a
    adc.b t0                ; *3
    asl a                   ; *6 bytes
    tay
    lda theme
    asl a
    tax
    lda.l theme_lights_ptr,x
    sta.b ptr0
    lda.l theme_lights_bank,x
    sta.b ptr0+2
    ldx #(4*16+13)*2
    lda.b [ptr0],y
    sta PAL_BUF,x
    iny
    iny
    lda.b [ptr0],y
    sta PAL_BUF+2,x
    iny
    iny
    lda.b [ptr0],y
    sta PAL_BUF+4,x
    lda alarm
    beq @nored
    lda pal_tick
    and #$0008
    beq @nored
    lda #$001F
    sta PAL_BUF+4,x
    sta PAL_BUF+2,x
@nored:
    lda #1
    sta pal_dirty
@done:
    rtl
theme_lights_ptr:
    .dw bg_checkpoint_lights & $FFFF, bg_subway_lights & $FFFF, bg_city_lights & $FFFF, bg_airbase_lights & $FFFF, bg_hive_lights & $FFFF, bg_alien_lights & $FFFF
theme_lights_bank:
    .dw bg_checkpoint_lights >> 16, bg_subway_lights >> 16, bg_city_lights >> 16, bg_airbase_lights >> 16, bg_hive_lights >> 16, bg_alien_lights >> 16

; ------------------------------------------------------------------ Mode 7 scenes
; m7_scene: A = 0 wasteland, 1 base. Loads map, palette and HDMA (sky, mode split, TM split, matrix, fog)
m7_scene:
    rep #$30
    sta tmp_a
    jsl scene_begin
    lda tmp_a
    bne @base
    lda #$0000
    sta.b t0
    LDPTR ptr0, m7_waste
    lda #32768
    sta.b t1
    jsr m7_upload
    LDPTR ptr0, m7_waste_pal
    bra @pal
@base:
    LDPTR ptr0, m7_base
    lda #32768
    sta.b t1
    jsr m7_upload
    LDPTR ptr0, m7_base_pal
@pal:
    lda #32
    sta.b t0
    lda #96
    sta.b t1
    jsl pal_load
    ; HDMA: ch0 sky, ch1 BGMODE, ch2 TM, ch3 M7 A/B, ch4 M7 C/D, ch5 fog (COLDATA)
    lda #0
    sta.b t0
    lda tmp_a
    bne @hs
    LDPTR ptr0, sky_title
    bra @hs2
@hs:
    LDPTR ptr0, sky_hub
@hs2:
    jsl hdma_rom_cgram
    lda #1
    sta.b t0
    lda #$0500
    sta.b t1
    LDPTR ptr0, m7mode
    jsl hdma_set
    lda #2
    sta.b t0
    lda #$2C00
    sta.b t1
    LDPTR ptr0, m7tm
    jsl hdma_set
    lda #5
    sta.b t0
    lda #$3200
    sta.b t1
    LDPTR ptr0, m7fog
    jsl hdma_set
    lda #0
    jsl m7_set_angle
    ; colour math: subtract fixed colour (fog) on BG1 (mode 7)
    lda #$0000
    sta s_cgwsel
    lda #$0081
    sta s_cgadsub
    stz s_m7sel             ; wrap: endless ground
    jsl ko_small_l          ; Korean: Mode 7 owns VRAM $0000-$3FFF
    rtl

m7_upload:
    ; t1 bytes from ptr0 to VRAM $0000 (both bytes per word: map low, chr high)
    sep #$20
    lda #$80
    sta $2115
    rep #$20
    stz $2116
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
    rts

; m7_set_angle: A = heading 0-31 -> point HDMA ch3/ch4 at precomputed perspective tables
m7_set_angle:
    rep #$30
    and #$001F
    sta.b t5
    ; table base: angles 0-15 in m7tab_a, 16-31 in m7tab_b ; each angle: AB table then CD table
    cmp #16
    bcs @b
    lda #(m7tab_a & $FFFF)
    sta.b t6
    lda #(m7tab_a >> 16)
    sta.b t7
    lda.b t5
    bra @c
@b:
    lda #(m7tab_b & $FFFF)
    sta.b t6
    lda #(m7tab_b >> 16)
    sta.b t7
    lda.b t5
    sec
    sbc #16
@c:
    ; offset = idx * M7_TABLE_SIZE * 2
    sta.b t8
    lda #0
    ldx.b t8
@mul:
    cpx #0
    beq @md
    clc
    adc #M7_TABLE_SIZE*2
    dex
    bra @mul
@md:
    clc
    adc.b t6
    sta.b ptr0
    sta.b t9
    lda.b t7
    sta.b ptr0+2
    lda #3
    sta.b t0
    lda #$1B03              ; mode 3 -> $211B,$211B,$211C,$211C
    sta.b t1
    jsl hdma_set
    lda.b t9
    clc
    adc #M7_TABLE_SIZE
    sta.b ptr0
    lda #4
    sta.b t0
    lda #$1D03
    sta.b t1
    jsl hdma_set
    rtl

; m7_camera: t0 = map x, t1 = map y (camera position) -> centre/scroll registers
m7_camera:
    rep #$30
    lda.b t0
    sta s_m7x
    sec
    sbc #128
    sta s_bg1h
    lda.b t1
    sta s_m7y
    sec
    sbc #M7_HORIZON
    sta s_bg1v
    rtl
