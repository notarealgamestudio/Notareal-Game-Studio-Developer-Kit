; ===================================================================== helicopter extraction (after every successful mission)
; Double-buffered Mode 1 pictures (256x144, 8 palettes). HDMA on INIDISP forces blank on the letterbox bars,
; which extends the VRAM-writable window: the next picture streams in 6KB chunks right after each vblank.
.include "../build/heli.s"
heli_play:
    rep #$30
    jsl scene_begin
    stz hud_dirty
    stz hud_dirty+2
    lda #$0001
    sta s_bgmode
    lda #$0011              ; BG1 + OBJ (MISSION SUCCESS banner)
    sta s_tm
    sep #$20
    lda #$63                ; OBJ 16x16 / 32x32, base $6000
    sta $2101
    rep #$20
    lda #$6000
    sta.b t0
    lda #(banner_chr & $FFFF)
    sta.b ptr0
    lda #(banner_chr >> 16)
    sta.b ptr0+2
    lda #4096
    sta.b t1
    jsl vram_upload_now
    lda #(banner_pal & $FFFF)
    sta.b ptr0
    lda #(banner_pal >> 16)
    sta.b ptr0+2
    lda #128
    sta.b t0
    lda #16
    sta.b t1
    jsl pal_load
    rep #$30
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
    jsr hc_entry
    jsr hc_load_now
    rep #$30
    lda #0
    jsr hc_show
    ; letterbox HDMA (channel 0 -> $2100)
    stz.b t0
    lda #$0000
    sta.b t1
    lda #(hc_letterbox & $FFFF)
    sta.b ptr0
    lda #(hc_letterbox >> 16)
    sta.b ptr0+2
    jsl hdma_set
    lda #$000F
    sta s_inidisp
    jsl wait_frame
@pic:
    ; ---- show picture cs_i (its data is already in buffer cs_i&1)
    lda cs_i
    and #$0001
    jsr hc_show
    lda cs_i
    jsr hc_entry
    lda.l heli_tab+14,x
    and #$00FF
    sta cs_hold
    lda.l heli_tab+15,x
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
    cmp #HELI_FRAMES
    bcs @nonext
    pha
    jsr hc_entry
    pla
    and #$0001
    jsr hc_begin_stream
    bra @hold
@nonext:
    stz cs_left
    stz cs_chunk
@hold:
    stz hud_dirty
    stz hud_dirty+2
    lda cs_i
    cmp #2
    bcc @nob
    jsr hc_banner
@nob:
    jsl wait_frame
    rep #$30
    jsr hc_stream_step
    dec cs_hold
    bne @hold
    inc cs_i
    lda cs_i
    cmp #HELI_FRAMES
    bcc @pic
@done:
    rep #$30
    stz s_hdmaen
    lda #$0080
    sta s_inidisp
    jsl wait_frame
    rtl

; "MISSION SUCCESS": 14 x 2 sprites of 16x16, centred over the lower part of the picture
hc_banner:
    stz m3_q
@l:
    lda m3_q
    cmp #14
    bcc @r0
    sec
    sbc #14
    asl a
    asl a
    asl a
    asl a
    clc
    adc #16
    sta.b t0
    lda #152
    bra @y
@r0:
    asl a
    asl a
    asl a
    asl a
    clc
    adc #16
    sta.b t0
    lda #136
@y:
    sta.b t1
    lda m3_q
    and #$0007
    asl a
    sta.b t2
    lda m3_q
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t2
    ora #$3000              ; priority 3, palette 0
    sta.b t2
    stz.b t3
    jsl oam_put
    rep #$30
    inc m3_q
    lda m3_q
    cmp #28
    bne @l
    rts

; A = picture index -> X = heli_tab offset (16 bytes each)
hc_entry:
    asl a
    asl a
    asl a
    asl a
    tax
    rts

; switch BG1 to buffer A (0) / B (1) and load that picture's palette now (in vblank)
hc_show:
    rep #$30
    sta.b t0
    lda cs_i
    jsr hc_entry
    lda.l heli_tab+10,x
    sta $4372
    sep #$20
    lda.l heli_tab+12,x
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
hc_load_now:
    lda.l heli_tab,x
    sta.b ptr0
    lda.l heli_tab+2,x
    sta.b ptr0+2
    lda.l heli_tab+4,x
    sta.b t1
    lda #CS_A_CHR
    sta.b t0
    phx
    jsl vram_upload_now
    plx
    lda.l heli_tab+6,x
    sta.b ptr0
    lda.l heli_tab+8,x
    sta.b ptr0+2
    lda #CS_A_MAP
    sta.b t0
    lda #1152
    sta.b t1
    jsl vram_upload_now
    rts

; set up streaming of picture X into buffer A (0=A,1=B)
hc_begin_stream:
    stx cs_ptr
    beq @a
    lda #CS_B_CHR
    bra @s
@a:
    lda #CS_A_CHR
@s:
    sta cs_dst
    lda.l heli_tab,x
    sta cs_src
    lda.l heli_tab+2,x
    sta cs_src+2
    lda.l heli_tab+4,x
    sta cs_left
    lda #1
    sta cs_chunk            ; 1 = chars, 2 = map, 0 = done
    rts

; one chunk per frame (channel 7, right after vblank starts; the top letterbox keeps the window open)
hc_stream_step:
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
    lda.l heli_tab+6,x
    sta cs_src
    lda.l heli_tab+8,x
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

hc_letterbox:
    .db 40, $80
    .db 127, $0F
    .db 17, $0F
    .db 40, $80
    .db 0
