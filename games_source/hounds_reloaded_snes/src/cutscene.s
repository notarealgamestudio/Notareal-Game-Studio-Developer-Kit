; ===================================================================== 25-frame battle burst (boot, after the ANBERNIC splash)
; Double-buffered Mode 1 pictures (256x144, 8 palettes). HDMA on INIDISP forces blank on the letterbox bars,
; which extends the VRAM-writable window: the next picture streams in 6KB chunks right after each vblank.
.include "../build/cutscene.s"
CS_A_CHR = $0000
CS_A_MAP = $2800
CS_B_CHR = $3000
CS_B_MAP = $5800

.enum $1C00
cs_i 2
cs_hold 2
cs_chunk 2
cs_src 4
cs_left 2
cs_dst 2
cs_ptr 2
.ende

cutscene_play:
    rep #$30
    jsl scene_begin
    stz hud_dirty
    stz hud_dirty+2
    lda #$0001
    sta s_bgmode
    lda #$0001              ; BG1 only
    sta s_tm
    lda #$FFD8              ; picture rows 0-17 on lines 40-183
    sta s_bg1v
    ; clear both maps (rows 18-31 stay empty)
    lda #CS_A_MAP
    sta.b t0
    lda #2048
    sta.b t1
    stz.b t2
    jsl vram_fill_now
    lda #CS_B_MAP
    sta.b t0
    jsl vram_fill_now
    ; first picture into buffer A
    stz cs_i
    lda #0
    jsr cs_entry
    jsr cs_load_now
    rep #$30
    lda #0
    jsr cs_show
    ; letterbox HDMA (channel 0 -> $2100)
    stz.b t0
    lda #$0000
    sta.b t1
    lda #(cs_letterbox & $FFFF)
    sta.b ptr0
    lda #(cs_letterbox >> 16)
    sta.b ptr0+2
    jsl hdma_set
    lda #$000F
    sta s_inidisp
    jsl wait_frame
@pic:
    ; ---- show picture cs_i (its data is already in buffer cs_i&1)
    lda cs_i
    and #$0001
    jsr cs_show
    lda cs_i
    jsr cs_entry
    lda.l cut_tab+14,x
    and #$00FF
    sta cs_hold
    lda.l cut_tab+15,x
    and #$00FF
    cmp #$00FF
    beq @ns
    ldx #0
    jsl sfx_play
    rep #$30
@ns:
    ; ---- prepare streaming of the next picture into the other buffer
    lda cs_i
    inc a
    cmp #CUT_FRAMES
    bcs @nonext
    pha
    jsr cs_entry
    pla
    and #$0001
    jsr cs_begin_stream
    bra @hold
@nonext:
    stz cs_left
    stz cs_chunk
@hold:
    stz hud_dirty
    stz hud_dirty+2
    jsl wait_frame
    rep #$30
    jsr cs_stream_step
    lda #(BTN_A|BTN_START|BTN_B)
    jsl pressed_any
    bne @done
    dec cs_hold
    bne @hold
    inc cs_i
    lda cs_i
    cmp #CUT_FRAMES
    bcc @pic
@done:
    rep #$30
    stz s_hdmaen
    lda #$0080
    sta s_inidisp
    jsl wait_frame
    rtl

; A = picture index -> X = cut_tab offset (16 bytes each)
cs_entry:
    asl a
    asl a
    asl a
    asl a
    tax
    rts

; switch BG1 to buffer A (0) / B (1) and load that picture's palette now (in vblank)
cs_show:
    rep #$30
    sta.b t0
    lda cs_i
    jsr cs_entry
    lda.l cut_tab+10,x
    sta $4372
    sep #$20
    lda.l cut_tab+12,x
    sta $4374
    stz $2121
    rep #$20
    lda #$2200
    sta $4370
    lda #256
    sta $4375
    sep #$20
    lda #$80
    sta $420B
    lda.b t0
    bne @b
    lda #$28                ; map $2800
    sta $2107
    lda #$00                ; chars $0000
    sta $210B
    rep #$20
    rts
@b:
.a8
    lda #$58
    sta $2107
    lda #$03
    sta $210B
    rep #$20
    rts

; immediate load of picture X into buffer A (forced blank)
cs_load_now:
    lda.l cut_tab,x
    sta.b ptr0
    lda.l cut_tab+2,x
    sta.b ptr0+2
    lda.l cut_tab+4,x
    sta.b t1
    lda #CS_A_CHR
    sta.b t0
    phx
    jsl vram_upload_now
    plx
    lda.l cut_tab+6,x
    sta.b ptr0
    lda.l cut_tab+8,x
    sta.b ptr0+2
    lda #CS_A_MAP
    sta.b t0
    lda #1152
    sta.b t1
    jsl vram_upload_now
    rts

; set up streaming of picture X into buffer A (0=A,1=B)
cs_begin_stream:
    stx cs_ptr
    beq @a
    lda #CS_B_CHR
    bra @s
@a:
    lda #CS_A_CHR
@s:
    sta cs_dst
    lda.l cut_tab,x
    sta cs_src
    lda.l cut_tab+2,x
    sta cs_src+2
    lda.l cut_tab+4,x
    sta cs_left
    lda #1
    sta cs_chunk            ; 1 = chars, 2 = map, 0 = done
    rts

; one chunk per frame (channel 7, right after vblank starts; the top letterbox keeps the window open)
cs_stream_step:
    lda cs_chunk
    bne @go
    rts
@go:
    cmp #2
    beq @map
    lda cs_left
    cmp #9472
    bcc @last
    lda #9472
@last:
    sta.b t1
    jsr @dma
    lda cs_src
    clc
    adc.b t1
    sta cs_src
    lda.b t1
    lsr a
    clc
    adc cs_dst
    sta cs_dst
    lda cs_left
    sec
    sbc.b t1
    sta cs_left
    bne @r
    lda #2
    sta cs_chunk
@r:
    rts
@map:
    ldx cs_ptr
    lda.l cut_tab+6,x
    sta cs_src
    lda.l cut_tab+8,x
    sta cs_src+2
    lda cs_i
    inc a
    and #$0001
    beq @ma
    lda #CS_B_MAP
    bra @ms
@ma:
    lda #CS_A_MAP
@ms:
    sta cs_dst
    lda #1152
    sta.b t1
    jsr @dma
    stz cs_chunk
    rts
@dma:
    sep #$20
    lda #$80
    sta $2115
    rep #$20
    lda cs_dst
    sta $2116
    lda #$1801
    sta $4370
    lda cs_src
    sta $4372
    sep #$20
    lda cs_src+2
    sta $4374
    rep #$20
    lda.b t1
    sta $4375
    sep #$20
    lda #$80
    sta $420B
    rep #$20
    rts

cs_letterbox:
    .db 40, $80
    .db 127, $0F
    .db 17, $0F
    .db 40, $80
    .db 0
