; ===================================================================== HOUNDS 3D: behind-the-back Mode 7 renderer
; Every scanline is programmed by HDMA (all 8 channels):
;   ch0 COLDATA haze (aerial perspective: sky gradient, hazy skyline, ground fog fading towards the camera)
;   ch1 BGMODE  mode 1 (sky: BG2 panorama + BG3 HUD) / mode 7 (ground)  - per band
;   ch2 TM      layer enables per region
;   ch3 M7A/B   indirect from WRAM (per-line perspective, per band heading)  <- DMA'd from ROM in NMI
;   ch4 M7C/D   indirect from WRAM
;   ch5 M7X/Y   rotation centre per band (camera eye)
;   ch6 M7HOFS/VOFS per band
;   ch7 BG2HOFS/VOFS per band (skyline pans with heading)
; Up to 4 independent views (split screen bands). Objects are projected billboards drawn from
; pre-rendered sprites at 7 depth scales, streamed through a VRAM cell cache.
.include "../build/art3d.s"
.include "../build/world3d.s"

; ------------------------------------------------------------------ helpers
; A = heading 0-255 -> m3_fa/m3_fs for sin (X=0) and cos (X=2)
m3_setrot:
    rep #$30
    and #$00FF
    sta m3_head
    asl a
    tax
    lda.l sine,x
    ldy #0
    jsr @store
    lda m3_head
    clc
    adc #64
    and #$00FF
    asl a
    tax
    lda.l sine,x
    ldy #2
@store:
    cmp #$8000
    bcc @p
    eor #$FFFF
    inc a
    sta m3_fa,y
    lda #1
    sta m3_fs,y
    rts
@p:
    sta m3_fa,y
    lda #0
    sta m3_fs,y
    rts

; A = v (signed 16, |v| < 4096), X = 0 sin / 2 cos -> A = v*f/128 (signed)
m3_mul:
    stz m3_neg
    cmp #$8000
    bcc @p
    eor #$FFFF
    inc a
    inc m3_neg
@p:
    sta m3_v
    lda m3_fs,x
    eor m3_neg
    sta m3_neg
    sep #$20
    lda m3_fa,x
    sta $4202
    lda m3_v
    sta $4203
    nop
    nop
    lda m3_v+1
    bne @hi
    rep #$20
    lda $4216
    asl a
    xba
    and #$00FF
    bra @sg
@hi:
    rep #$20
    lda $4216
    asl a
    xba
    and #$00FF
    sta m3_p
    sep #$20
    lda m3_v+1
    sta $4203
    nop
    nop
    rep #$20
    lda $4216
    asl a
    clc
    adc m3_p
@sg:
    ldx m3_neg
    beq @r
    eor #$FFFF
    inc a
@r:
    rts

; A = dividend (unsigned 16) / m3_q (1..255) -> A
m3_div:
    sta $4204
    sep #$20
    lda m3_q
    sta $4206
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda $4214
    rts

; A (signed 8-bit range in 16) * m3_v (0..255) / 128 -> signed
mul_sv:
    stz m3_neg
    cmp #$8000
    bcc @p
    eor #$FFFF
    inc a
    inc m3_neg
@p:
    sep #$20
    sta $4202
    lda m3_v
    sta $4203
    nop
    nop
    rep #$20
    lda $4216
    asl a
    xba
    and #$00FF
    ldx m3_neg
    beq @r
    eor #$FFFF
    inc a
@r:
    rts

; atan2: t0 = dx, t1 = dy (signed) -> A = heading 0-255 (0 = -y, clockwise)
m3_atan:
    rep #$30
    lda.b t0
    jsr @abs
    sta.b t2
    lda.b t1
    jsr @abs
    sta.b t3
@sc:
    lda.b t2
    ora.b t3
    cmp #256
    bcc @sd
    lsr.b t2
    lsr.b t3
    bra @sc
@sd:
    lda.b t2
    ora.b t3
    bne @nz
    lda #0
    rts
@nz:
    lda.b t2
    cmp.b t3
    bcc @steep
    ; t = atan(ay/ax)
    sta m3_q
    lda.b t3
    asl a
    asl a
    asl a
    asl a
    asl a
    jsr m3_div
    tax
    lda.l atan_tab,x
    and #$00FF
    bra @quad
@steep:
    lda.b t3
    sta m3_q
    lda.b t2
    asl a
    asl a
    asl a
    asl a
    asl a
    jsr m3_div
    tax
    lda.l atan_tab,x
    and #$00FF
    eor #$FFFF
    sec
    adc #64
@quad:
    ; screen angle from +x towards +y
    sta.b t4
    lda.b t0
    bmi @xn
    lda.b t1
    bmi @q4
    lda.b t4
    bra @hd
@q4:
    lda #256
    sec
    sbc.b t4
    bra @hd
@xn:
    lda.b t1
    bmi @q3
    lda #128
    sec
    sbc.b t4
    bra @hd
@q3:
    lda #128
    clc
    adc.b t4
@hd:
    clc
    adc #64
    and #$00FF
    rts
@abs:
    cmp #$8000
    bcc @a
    eor #$FFFF
    inc a
@a:
    rts
atan_tab:
    .db 0,1,3,4,5,6,8,9,10,11,12,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,30,31,32,33,32,32

; ------------------------------------------------------------------ init (called after td_load_room)
m3d_init_l:
    rep #$30
    lda m3_want
    bne @go
    stz m3d_on
    rtl
@go:
    ; theme: arenas 8-11 have fixed themes, campaign uses the mission theme
    lda m3_room
    cmp #8
    bcc @ct
    cmp #12
    bcs @ct                 ; covert levels use the mission theme (indoor)
    sec
    sbc #8
    asl a
    tax
    lda.l arena_theme,x
    bra @st
@ct:
    lda theme
@st:
    sta m3_theme
    ; layout from number of human views
    ldx #0
    stz.b t0
@hc:
    lda s_ctrl,x
    cmp #4
    bcs @nh
    inc.b t0
@nh:
    inx
    inx
    cpx #8
    bne @hc
    lda.b t0
    cmp #2
    bcc @l1
    beq @l2
    lda #2
    bra @ls
@l2:
    lda #1
    bra @ls
@l1:
    lda #0
@ls:
    sta m3_lay
    asl a
    asl a
    asl a
    asl a
    tax
    lda.l m3_layout,x
    sta m3_nb
    lda.l m3_layout+2,x
    sta m3_bh
    lda.l m3_layout+4,x
    sta m3_hz
    lda.l m3_layout+6,x
    sta m3_g
    lda.l m3_layout+8,x
    sta m3_gs
    lda.l m3_layout+12,x
    lsr a
    lsr a
    sta m3_k4
    lda.l m3_layout+14,x
    sta m3_shift
    ; band viewers: humans first, then other soldiers, else drone cam
    ldx #0
@bc:
    lda #$FFFF
    sta band_sol,x
    inx
    inx
    cpx #8
    bne @bc
    ldy #0
    ldx #0
@bh:
    lda s_ctrl,x
    cmp #4
    bcs @bn
    txa
    sta band_sol,y
    iny
    iny
@bn:
    inx
    inx
    cpx #8
    bne @bh
    ldx #0
@bo:
    cpy #8
    bcs @bd
    lda s_ctrl,x
    cmp #4
    bcc @bo2
    cmp #$00FF
    beq @bo2
    txa
    sta band_sol,y
    iny
    iny
@bo2:
    inx
    inx
    cpx #8
    bne @bo
@bd:
    ; headings: everybody faces north (towards the exit)
    ldx #0
@hz:
    stz s_hd,x
    stz s_aimh,x
    stz band_hd,x
    inx
    inx
    cpx #8
    bne @hz
    ; ---------------- VRAM
    sep #$20
    lda #$80
    sta $2100
    rep #$20
    ; mode 7 map (low bytes) from room map
    lda m3_room
    asl a
    asl a
    tax
    lda.l m3_room_maps,x
    sta.b ptr0
    lda.l m3_room_maps+2,x
    sta.b ptr0+2
    sep #$20
    stz $2115
    rep #$20
    stz $2116
    lda #$1800
    jsr m3_dma_vram16k
    ; mode 7 chars (high bytes) from theme ground set
    lda m3_theme
    asl a
    asl a
    asl a
    asl a
    clc
    adc m3_theme
    adc m3_theme
    adc m3_theme
    adc m3_theme            ; *20
    sta m3_tmp
    tax
    lda.l m3_theme_assets,x
    sta.b ptr0
    lda.l m3_theme_assets+2,x
    sta.b ptr0+2
    sep #$20
    lda #$80
    sta $2115
    rep #$20
    stz $2116
    lda #$1900
    jsr m3_dma_vram16k
    ; backdrop chars -> $5000, map -> $4C00
    ldx m3_tmp
    lda.l m3_theme_assets+8,x
    sta.b ptr0
    lda.l m3_theme_assets+10,x
    sta.b ptr0+2
    lda #$5000
    sta.b t0
    lda #8192
    sta.b t1
    jsl vram_upload_now
    ldx m3_tmp
    lda.l m3_theme_assets+12,x
    sta.b ptr0
    lda.l m3_theme_assets+14,x
    sta.b ptr0+2
    lda #$4800
    sta.b t0
    lda #4096
    sta.b t1
    jsl vram_upload_now
    lda #$4400
    sta bg3_vram
    ; static fx cells (rows 30-31 of OBJ)
    lda #$6000+480*16
    sta.b t0
    lda #(fx3d & $FFFF)
    sta.b ptr0
    lda #(fx3d >> 16)
    sta.b ptr0+2
    lda #1024
    sta.b t1
    jsl vram_upload_now
    lda #$6000+462*16       ; crosshair in cell S7 (two tile rows)
    sta.b t0
    lda #(xhair3d & $FFFF)
    sta.b ptr0
    lda #(xhair3d >> 16)
    sta.b ptr0+2
    lda #64
    sta.b t1
    jsl vram_upload_now
    lda #$6000+478*16
    sta.b t0
    lda #((xhair3d+64) & $FFFF)
    sta.b ptr0
    lda #64
    sta.b t1
    jsl vram_upload_now
    ; ---------------- palettes
    ldx m3_tmp
    lda.l m3_theme_assets+4,x      ; ground pal -> 96..127
    sta.b ptr0
    lda.l m3_theme_assets+6,x
    sta.b ptr0+2
    lda #96
    sta.b t0
    lda #32
    sta.b t1
    jsl pal_load
    ldx m3_tmp
    lda.l m3_theme_assets+16,x     ; backdrop pals -> 32..95
    sta.b ptr0
    lda.l m3_theme_assets+18,x
    sta.b ptr0+2
    lda #32
    sta.b t0
    lda #64
    sta.b t1
    jsl pal_load
    lda #(pal_grp3d & $FFFF)
    sta.b ptr0
    lda #(pal_grp3d >> 16)
    sta.b ptr0+2
    lda #128
    sta.b t0
    lda #64
    sta.b t1
    jsl pal_load
    ; soldier rows 4-7: class palette of each slot
    ldx #0
@sp:
    phx
    lda s_scheme,x
    cmp #6
    bcc @pcl
    sec
    sbc #6
    and #$0001
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #(pal_skin3d & $FFFF)
    sta.b ptr0
    lda #(pal_skin3d >> 16)
    sta.b ptr0+2
    bra @pld
@pcl:
    lda s_class,x
    and #$0003
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #(pal_cls3d & $FFFF)
    sta.b ptr0
    lda #(pal_cls3d >> 16)
    sta.b ptr0+2
@pld:
    txa
    asl a
    asl a
    asl a
    clc
    adc #192
    sta.b t0
    lda #16
    sta.b t1
    jsl pal_load
    plx
    lda sv_cheat            ; HDL cheat: human players in blue
    and #CHEAT_BLUE
    beq @nbl
    lda s_ctrl,x
    cmp #4
    bcs @nbl
    phx
    txa
    asl a
    asl a
    asl a
    clc
    adc #192
    jsl pal_blueify_l
    plx
@nbl:
    inx
    inx
    cpx #8
    bne @sp
    ; backdrop colour 0 = sky
    lda m3_theme
    asl a
    tax
    lda.l m3_sky0,x
    sta PAL_BUF
    sta PAL_BASE
    ; ---------------- PPU regs
    sep #$20
    lda #$83                ; OBJ 16x16 / 64x64, base $6000
    sta $2101
    lda #$49                ; BG2 map $4800 64x32 (512 px skyline loop)
    sta $2108
    lda #$44                ; BG3 (HUD) map $4400
    sta $2109
    lda #$50                ; BG2 chars $5000
    sta $210B
    rep #$20
    lda #$0009
    sta s_bgmode
    lda #$0016
    sta s_tm
    stz s_ts
    stz s_cgwsel
    lda #$0033              ; add fixed colour (haze) on BG1, BG2, OBJ(4-7), backdrop
    sta s_cgadsub
    stz s_m7sel
    stz s_coldata
    ; prop list (theme-independent categories, mapped to art through m3_cat_art)
    lda m3_room
    asl a
    asl a
    tax
    lda.l m3_prop_lists,x
    sta m3_props
    lda.l m3_prop_lists+2,x
    sta m3_props+2
    ; cache empty
    ldx #0
@cc:
    lda #$FFFF
    sta cell_key,x
    stz cell_st,x
    inx
    inx
    cpx #NCELL*2
    bne @cc
    lda #$FFFF
    sta band_ch
    sta band_ch+2
    sta band_ch+4
    sta band_ch+6
    ldx #0
@ps:
    lda #0
    sta.l M3_SKIP,x
    lda #$8080
    sta.l M3_PH,x
    inx
    inx
    cpx #512
    bne @ps
    ldx #0
    lda #$8000
@pa:
    sta.l M3_PA,x
    inx
    inx
    cpx #1024
    bne @pa
    jsr m3_level_setup
    ; ---------------- HDMA
    jsr m3_build_tables
    lda #1
    sta m3d_on
    lda m3_lay
    asl a
    tax
    lda.l radio_rows,x
    sta radio_row
    stz m3_flash
    rtl
radio_rows:
    .dw 4, 3, 7
arena_theme:
    .dw 0, 2, 1, 5

; DMA 16KB from ptr0 to VRAM (A = DMA ctrl|bbus)
m3_dma_vram16k:
    sta $4300
    lda.b ptr0
    sta $4302
    sep #$20
    lda.b ptr0+2
    sta $4304
    rep #$20
    lda #16384
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    rts

; build the RAM HDMA tables for the current layout and point the channels at them
m3_build_tables:
    rep #$30
    ; dummy matrix data
    lda #$0100
    sta.l $7E0000+M3_DUMMY
    lda #0
    sta.l $7E0000+M3_DUMMY+2
    ; indirect tables: per band [gs][dummy] then ground chunks [$80|n][ptr]
    ldx #0                  ; output offset
    stz m3_tmp              ; band
@band:
    lda m3_gs
    sep #$20
    sta.l $7E0000+M3_IND_AB,x
    sta.l $7E0000+M3_IND_CD,x
    rep #$20
    lda #M3_DUMMY
    sta.l $7E0000+M3_IND_AB+1,x
    sta.l $7E0000+M3_IND_CD+1,x
    inx
    inx
    inx
    ; data offset for this band = band * G * 4
    lda m3_g
    asl a
    asl a
    sta m3_tmp2
    lda #0
    ldy m3_tmp
@mo:
    cpy #0
    beq @md
    clc
    adc m3_tmp2
    dey
    bra @mo
@md:
    sta m3_p                ; offset
    lda m3_g
    sta m3_v                ; lines left
@ch:
    lda m3_v
    beq @bend
    cmp #128
    bcc @last
    lda #127
@last:
    sta m3_q
    ora #$0080
    sep #$20
    sta.l $7E0000+M3_IND_AB,x
    sta.l $7E0000+M3_IND_CD,x
    rep #$20
    lda m3_p
    clc
    adc #M3_AB
    sta.l $7E0000+M3_IND_AB+1,x
    lda m3_p
    clc
    adc #M3_CD
    sta.l $7E0000+M3_IND_CD+1,x
    inx
    inx
    inx
    lda m3_q
    asl a
    asl a
    clc
    adc m3_p
    sta m3_p
    lda m3_v
    sec
    sbc m3_q
    sta m3_v
    bra @ch
@bend:
    inc m3_tmp
    lda m3_tmp
    cmp m3_nb
    bne @band
    lda #0
    sep #$20
    sta.l $7E0000+M3_IND_AB,x
    sta.l $7E0000+M3_IND_CD,x
    rep #$20
    ; direct tables (both buffers): per band entries [cnt][4 bytes]
    ldy #0
@buf:
    tya
    clc
    adc #M3_DIR
    tax
    stz m3_tmp
@db:
    lda m3_bh
    cmp #128
    bcc @one
    lsr a
    jsr @ent
@one:
    lda m3_bh
    cmp #128
    bcc @o2
    lsr a
@o2:
    jsr @ent
    inc m3_tmp
    lda m3_tmp
    cmp m3_nb
    bne @db
    lda #0
    sep #$20
    sta.l $7E0000,x
    sta.l $7E0000+$40,x
    sta.l $7E0000+$80,x
    rep #$20
    tya
    clc
    adc #$C0
    tay
    cpy #$180
    bne @buf
    stz m3_buf
    ; channels
    stz.b t0
    lda #$3202              ; ch0: mode 2 -> $2132 (haze)
    sta.b t1
    lda m3_lay
    asl a
    asl a
    asl a
    sec
    sbc m3_lay              ; *7 themes per layout
    clc
    adc m3_theme
    asl a
    asl a
    tax
    lda.l m3_haze_ptrs,x
    sta.b ptr0
    lda.l m3_haze_ptrs+2,x
    sta.b ptr0+2
    jsl hdma_set
    lda m3_lay
    asl a
    asl a
    asl a
    sta m3_tmp
    tax
    lda.l m3_split_ptrs,x
    sta.b ptr0
    lda.l m3_split_ptrs+2,x
    sta.b ptr0+2
    lda #1
    sta.b t0
    lda #$0500
    sta.b t1
    jsl hdma_set
    ldx m3_tmp
    lda.l m3_split_ptrs+4,x
    sta.b ptr0
    lda.l m3_split_ptrs+6,x
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #$2C00
    sta.b t1
    jsl hdma_set
    lda #$007E
    sta.b ptr0+2
    lda #M3_IND_AB
    sta.b ptr0
    lda #3
    sta.b t0
    lda #$1B43              ; indirect, mode 3 -> $211B/$211C
    sta.b t1
    jsl hdma_set
    lda #M3_IND_CD
    sta.b ptr0
    lda #4
    sta.b t0
    lda #$1D43
    sta.b t1
    jsl hdma_set
    lda #M3_DIR
    sta.b ptr0
    lda #5
    sta.b t0
    lda #$1F03              ; M7X / M7Y
    sta.b t1
    jsl hdma_set
    lda #M3_DIR+$40
    sta.b ptr0
    lda #6
    sta.b t0
    lda #$0D03              ; M7HOFS / M7VOFS
    sta.b t1
    jsl hdma_set
    lda #M3_DIR+$80
    sta.b ptr0
    lda #7
    sta.b t0
    lda #$0F03              ; BG2HOFS / BG2VOFS
    sta.b t1
    jsl hdma_set
    rts
@ent:
    sep #$20
    sta.l $7E0000,x
    sta.l $7E0000+$40,x
    sta.l $7E0000+$80,x
    rep #$20
    inx
    inx
    inx
    inx
    inx
    rts

; ------------------------------------------------------------------ NMI hook: matrix data ROM -> WRAM
m3d_nmi:
    rep #$30
    lda m3_wq_n
    beq @x
    ldx #0
@l:
    lda m3_wq+4,x
    sta $2181
    sep #$20
    stz $2183
    lda m3_wq+2,x
    sta $4304
    rep #$20
    lda #$8000
    sta $4300
    lda m3_wq,x
    sta $4302
    lda m3_wq+6,x
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    rep #$20
    txa
    clc
    adc #8
    tax
    dec m3_wq_n
    bne @l
@x:
    rtl

; ------------------------------------------------------------------ per-frame
m3d_frame_l:
    rep #$30
    inc m3_stamp
    lda #4096
    sta m3_budget
    lda #2048
    sta m3_resv
    stz dl_n
    stz m3_wq_n
    ldx #110
@lc:
    stz M3_LB,x
    dex
    dex
    bpl @lc
    ldx #0
@cb:
    stz bkt,x
    inx
    inx
    cpx #128
    bne @cb
    jsr m3_prepass
    ; write into the back buffer of the direct tables
    lda m3_buf
    eor #$00C0
    sta m3_buf
    stz m3_b
@band:
    jsr m3_camera
    jsr m3_collect
    lda m3_b
    inc a
    inc a
    sta m3_b
    lsr a
    cmp m3_nb
    bne @band
    ; point ch5-7 at the freshly written buffer (NMI latches it for the next frame)
    lda m3_buf
    clc
    adc #M3_DIR
    sta hdma_ptrs+10
    clc
    adc #$40
    sta hdma_ptrs+12
    clc
    adc #$40
    sta hdma_ptrs+14
    jsr m3_emit
    jsr m3_fx
    rtl

; explosion flash: haze channel off, whole picture brightened via fixed colour
m3_fx:
    lda flash_timer
    beq @nf
    dec flash_timer
    lda s_hdmaen
    and #$FFFE
    sta s_hdmaen
    lda flash_timer
    asl a
    cmp #24
    bcc @c
    lda #24
@c:
    sta.b t0
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b t0
    sta.b t1
    lda.b t0
    lsr a
    xba
    asl a
    asl a
    ora.b t1
    sta s_coldata
    rts
@nf:
    lda s_hdmaen
    ora #$0001
    sta s_hdmaen
    stz s_coldata
    rts

; bots / AI soldiers: turn smoothly towards their 8-way facing; humans keep tank heading
m3_prepass:
    ldx #0
@w:
    lda e_anim,x
    cmp sol_lastanim,x
    sta sol_lastanim,x
    beq @w0
    lda #1
    bra @w1
@w0:
    lda #0
@w1:
    sta m3_walk,x
    inx
    inx
    cpx #8
    bne @w
    jsr cov_frame
    jsr m3_ai_regroup
    ; hint markers when only a few enemies remain and nothing is queued
    stz m3_hint
    lda m3_stealth
    beq @hok
    jmp @nh
@hok:
    lda mode
    cmp #2
    bne @nh
    lda spawn_qn
    bne @nh
    ldx #E_FIRST
    ldy #0
@hc:
    lda e_type,x
    cmp #ET_ENEMY
    bne @hn
    iny
@hn:
    inx
    inx
    cpx #MAXE*2
    bne @hc
    cpy #0
    beq @nh
    cpy #4
    bcs @nh
    inc m3_hint
@nh:
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_ctrl,x
    cmp #4
    bcc @n
    lda e_face,x
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #64
    and #$00FF
    sta s_aimh,x
    xba
    sec
    sbc s_hd,x              ; diff 8.8
    cmp #$8000
    bcs @neg
    cmp #$0800
    bcc @snap
    lda s_hd,x
    clc
    adc #$0800
    sta s_hd,x
    bra @n
@neg:
    cmp #$F800
    bcs @snap
    lda s_hd,x
    sec
    sbc #$0800
    sta s_hd,x
    bra @n
@snap:
    lda s_aimh,x
    xba
    sta s_hd,x
@n:
    inx
    inx
    cpx #8
    bne @l
    rts

; AI squadmates (Mercer / bots) stranded far from P1 for 3 s regroup next to P1 (campaign only)
m3_ai_regroup:
    lda mode
    cmp #2
    bne @x
    ldx #2
@l:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @n
    lda s_ctrl,x
    cmp #4
    bcc @n
    lda s_down,x
    bne @z
    lda e_x,x
    sec
    sbc e_x
    clc
    adc #(120<<4)
    cmp #(240<<4)
    bcs @far
    lda e_y,x
    sec
    sbc e_y
    clc
    adc #(120<<4)
    cmp #(240<<4)
    bcs @far
@z:
    stz ai_far,x
    bra @n
@far:
    inc ai_far,x
    lda ai_far,x
    cmp #180
    bcc @n
    stz ai_far,x
    ; regroup at P1's side (if that spot is free), else on P1
    lda e_x
    clc
    adc #(14<<4)
    sta.b t4
    lda e_y
    clc
    adc #(10<<4)
    sta.b t5
    phx
    jsl m3_collide_l
    rep #$30
    plx
    bcc @put
    lda e_x
    sta.b t4
    lda e_y
    sta.b t5
@put:
    lda.b t4
    sta e_x,x
    lda.b t5
    sta e_y,x
@n:
    inx
    inx
    cpx #8
    bne @l
@x:
    rts

; camera for band m3_b: eye behind its soldier, HDMA data, matrix DMA request
m3_camera:
    ldx m3_b
    lda band_sol,x
    bmi @drone
    tay
    ; smooth camera heading towards the soldier heading
    lda s_hd,y
    sec
    sbc band_hd,x
    cmp #$8000
    ror a
    cmp #$8000
    ror a                   ; diff/4 signed
    clc
    adc band_hd,x
    sta band_hd,x
    xba
    and #$00FF
    jsr m3_setrot
    ldy m3_b
    lda band_sol,y
    tay
    lda e_x,y
    lsr a
    lsr a
    lsr a
    sta m3_bx
    lda e_y,y
    lsr a
    lsr a
    lsr a
    sta m3_by
    ; eye = pos - forward*DB  (forward = (sin, -cos))
    lda #DB_CAM
    sta m3_v
    ldx #0
    jsr @scale
    eor #$FFFF
    sec
    adc m3_bx
    sta m3_bx
    ldx #2
    jsr @scale
    clc
    adc m3_by
    sta m3_by
    ; over-the-shoulder: eye shifted to the right
    lda #14
    sta m3_v
    ldx #2
    jsr @scale
    clc
    adc m3_bx
    sta m3_bx
    ldx #0
    jsr @scale
    clc
    adc m3_by
    sta m3_by
    bra @hd
@drone:
    lda.b frame
    lsr a
    lsr a
    and #$00FF
    sta m3_tmp
    jsr m3_setrot
    lda #256
    sta m3_bx
    lda #240
    sta m3_by
@hd:
    ; band top / horizon
    lda m3_b
    lsr a
    tax
    lda #0
@tp:
    cpx #0
    beq @tpd
    clc
    adc m3_bh
    dex
    bra @tp
@tpd:
    sta m3_top
    clc
    adc m3_hz
    sta m3_hzabs
    ; direct table data for this band
    jsr m3_band_entry       ; X = offset of first entry data (bank 7E) ; Y = entries
@en:
    lda m3_bx
    sta.l $7E0000,x
    lda m3_by
    sta.l $7E0002,x
    lda m3_bx
    sec
    sbc #128
    clc
    adc shake_x
    sta.l $7E0040,x
    lda m3_by
    sec
    sbc m3_hzabs
    sta.l $7E0042,x
    lda m3_head
    asl a
    clc
    adc shake_x
    sta.l $7E0080,x
    lda m3_top
    clc
    adc m3_gs
    eor #$FFFF
    sec
    adc #64
    sta.l $7E0082,x
    txa
    clc
    adc #5
    tax
    dey
    bne @en
    ; matrix DMA: AB and CD for this exact heading (0-255, the one the sprites use) of this layout
    lda m3_head
    sta m3_tmp              ; 0-255
    lsr a
    lsr a
    lsr a
    lsr a                   ; group 0-15 (16 headings per table file)
    sta m3_tmp2
    lda m3_lay
    asl a
    asl a
    asl a
    asl a
    clc
    adc m3_tmp2
    asl a
    asl a
    asl a
    tax                     ; *8 bytes per group entry
    lda m3_tmp
    and #$000F
    sta m3_q
    lda m3_g
    asl a
    asl a
    sta m3_v                ; bytes per heading
    ; offset = (heading & 15) * bytes
    lda #0
    ldy m3_q
@om:
    cpy #0
    beq @omd
    clc
    adc m3_v
    dey
    bra @om
@omd:
    sta m3_p
    ; destination offset = band * bytes
    lda m3_b
    lsr a
    tay
    lda #0
@dm:
    cpy #0
    beq @dmd
    clc
    adc m3_v
    dey
    bra @dm
@dmd:
    sta m3_q
    ldy m3_wq_n
    tya
    asl a
    asl a
    asl a
    tay
    lda.l m3_mat_ptrs,x
    clc
    adc m3_p
    sta m3_wq,y
    lda.l m3_mat_ptrs+2,x
    sta m3_wq+2,y
    lda m3_q
    clc
    adc #M3_AB
    sta m3_wq+4,y
    lda m3_v
    sta m3_wq+6,y
    lda.l m3_mat_ptrs+4,x
    clc
    adc m3_p
    sta m3_wq+8,y
    lda.l m3_mat_ptrs+6,x
    sta m3_wq+10,y
    lda m3_q
    clc
    adc #M3_CD
    sta m3_wq+12,y
    lda m3_v
    sta m3_wq+14,y
    inc m3_wq_n
    inc m3_wq_n
    rts
@scale:     ; A = factor X * m3_v / 128 (signed)
    lda m3_fa,x
    sep #$20
    sta $4202
    lda m3_v
    sta $4203
    nop
    nop
    rep #$20
    lda $4216
    asl a
    xba
    and #$00FF
    ldy m3_fs,x
    beq @sr
    eor #$FFFF
    inc a
@sr:
    rts

; X = bank-7E address of the first direct entry's data for band m3_b (+buffer), Y = entry count
m3_band_entry:
    lda m3_bh
    cmp #128
    bcc @one
    ; one band (224 lines) with 2 entries
    lda m3_buf
    clc
    adc #M3_DIR+1
    tax
    ldy #2
    rts
@one:
    lda m3_b
    lsr a
    sta m3_tmp
    asl a
    asl a
    clc
    adc m3_tmp              ; band*5
    clc
    adc m3_buf
    adc #M3_DIR+1
    tax
    ldy #1
    rts

; ------------------------------------------------------------------ object collection for the current band
; m3_add: t0 = wx, t1 = wy (texels), t2 = z (texels), t3 = art | $8000 static fx cell | $4000 may use 128 class,
;         t4 = OAM attr byte (palette<<1 | flip), t5 = world size W
m3_add:
    lda dl_n
    cmp #MAXD
    bcc @ok
    rts
@ok:
    stz m3_rej
    lda m3_pre
    beq @rot
    lda m3_d
    bra @dchk
@rot:
    lda.b t0
    sec
    sbc m3_bx
    sta m3_rx
    clc
    adc #1024
    cmp #2048
    bcs @rej
    lda.b t1
    sec
    sbc m3_by
    sta m3_ry
    clc
    adc #1024
    cmp #2048
    bcs @rej
    lda m3_rx
    ldx #0
    jsr m3_mul
    sta m3_d
    lda m3_ry
    ldx #2
    jsr m3_mul
    eor #$FFFF
    sec
    adc m3_d
@dchk:
    bmi @behind
    cmp #20
    bcc @rej
    cmp #1000
    bcs @rej
    sta m3_d
    lda m3_pre
    bne @lpre
    lda m3_rx
    ldx #2
    jsr m3_mul
    sta m3_l
    lda m3_ry
    ldx #0
    jsr m3_mul
    clc
    adc m3_l
    sta m3_l
@lpre:
    lda m3_l
    bpl @lp
    eor #$FFFF
    inc a
@lp:
    sta m3_al
    lda m3_d
    clc
    adc.b t5
    cmp m3_al
    bcc @side
    ; divisor: the forward distance at the best precision the 8-bit hardware divider allows
    ; (d, d/2 or d/4); every numerator is scaled up to match (m3_up = 2, 1 or 0 extra doublings)
    lda m3_d
    ldx #2
    cmp #256
    bcc @q0
    ldx #1
    lsr a
    cmp #256
    bcc @q0
    ldx #0
    lsr a
@q0:
    sta m3_q
    stx m3_up
    lda m3_al
    cmp #2048
    bcs @rej
    asl a
    asl a
    asl a
    asl a
    asl a
    jsr @up
    jsr m3_div
    ldx m3_l
    bpl @sxp
    eor #$FFFF
    inc a
@sxp:
    clc
    adc #128
    sta m3_sx
    ; screen size
    lda.b t5
    asl a
    asl a
    asl a
    asl a
    asl a
    jsr @shr
    jsr @up
    jsr m3_div
    sta m3_sz
    ; feet line (exactly the floor's own perspective: dy = F*H/d)
    lda m3_k4
    jsr @up
    jsr m3_div
    clc
    adc m3_hzabs
    sta m3_sy
    lda.b t2
    beq @nz
    asl a
    asl a
    asl a
    asl a
    asl a
    jsr @shr
    jsr @up
    jsr m3_div
    eor #$FFFF
    sec
    adc m3_sy
    sta m3_sy
@nz:
    ; class
    lda.b t3
    bpl @art
    bra @fxc
@behind:
    lda #6
    sta m3_rej
    rts
@side:
    ; well outside the view (|l| > 1.5 d) -> may be skipped for a couple of frames
    lda m3_d
    lsr a
    clc
    adc m3_d
    cmp m3_al
    bcs @sd
    lda #2
    sta m3_rej
@sd:
    rts
@fxc:
    lda m3_sz
    cmp #4
    bcc @rej
    lda #7
    bra @cl
@rej:
    rts
@art:
    lda m3_sz
    ldx #0
@cs:
    cmp.l cls_min,x
    bcs @cf
    inx
    inx
    cpx #14
    bne @cs
    rts
@cf:
    txa
    lsr a
    bne @cl
    lda.b t3
    and #$4000
    beq @c1
    lda #0                  ; 128 px class (bosses only)
    bra @cl
@c1:
    lda.b t3
    and #$1000
    bne @c1o
    lda #2                  ; nothing but your own soldier grows past the 48px size near the camera
    bra @cl
@c1o:
    lda #1
@cl:
    sta m3_cls
    ; props: no 8px specks in the haze
    cmp #6
    bcc @lod
    lda m3_pre
    cmp #1                  ; (2 = own soldier's exact spot: not a prop)
    bne @lod0
    rts
@lod0:
    lda m3_cls
@lod:
    ; vertical band culling (split screen)
    asl a
    tax
    lda m3_sy
    bmi @rej
    cmp #232
    bcs @rej
    lda m3_nb
    cmp #1
    beq @add
    lda m3_sy
    sec
    sbc.l cls_cell,x
    clc
    adc #4
    bmi @rej
    cmp m3_top
    bcc @rej
    lda m3_top
    clc
    adc m3_bh
    clc
    adc #4
    cmp m3_sy
    bcc @rej
@add:
    lda dl_n
    asl a
    tax
    lda m3_d
    sta dl_d,x
    lda m3_sx
    sec
    sbc shake_x             ; the ground and skyline shake by HOFS += shake: the sprites go with them
    sta dl_x,x
    lda m3_sy
    sta dl_y,x
    lda m3_cls
    sta dl_c,x
    lda.b t3
    sta dl_a,x
    lda.b t4
    sta dl_p,x
    ; bucket insert
    lda m3_d
    lsr a
    lsr a
    lsr a
    lsr a
    and #$003F
    asl a
    tay
    lda bkt,y
    sta dl_next,x
    txa
    inc a
    inc a
    sta bkt,y
    inc dl_n
    rts
@shr:
    ldx m3_shift
    beq @s0
@s1:
    lsr a
    dex
    bne @s1
@s0:
    rts
@up:
    ldx m3_up
    beq @u0
@u1:
    asl a
    dex
    bne @u1
@u0:
    rts
cls_min:
    .dw 112, 56, 40, 28, 20, 11, 5
cls_cell:
    .dw 128, 64, 64, 32, 32, 16, 16, 16

; the band's own soldier sits at a fixed spot relative to its eye (DB_CAM ahead, 14 left):
; project it from those exact numbers instead of the rounded texel positions
m3_ownpre:
    lda #DB_CAM
    sta m3_d
    lda #-14
    sta m3_l
    lda #2
    sta m3_pre
    rts

; gather everything visible from this band's camera
m3_collect:
    ; soldiers
    ldx #0
@sl:
    stx cur_ent
    lda e_type,x
    cmp #ET_SOLDIER
    bne @sn
    lda s_respawn,x
    bne @sn
    lda s_hidden,x          ; inside a closet: not drawn
    beq @vis
    cmp #2
    bne @sn
    ; under the cardboard box
    jsr @pos
    lda #ART_CBOX
    sta.b t3
    ldy m3_b
    txa
    cmp band_sol,y
    bne @bxo
    lda #$1000
    tsb.b t3
    jsr m3_ownpre
@bxo:
    stz.b t2
    lda #$04
    sta.b t4
    lda #40
    sta.b t5
    jsr m3_add
    stz m3_pre
    ldx cur_ent
    jmp @sn
@vis:
    jsr @pos
    ; front or back view relative to this camera
    lda s_hd,x
    xba
    and #$00FF
    sec
    sbc m3_head
    clc
    adc #64
    and #$00FF
    cmp #128
    php
    lda s_scheme,x
    cmp #6
    bcc @cls
    sec
    sbc #6
    plp
    bcc @kback
    clc
    adc #ART_SKIN_FRONT0
    bra @art
@kback:
    clc
    adc #ART_SKIN_BACK0
    bra @art
@cls:
    plp
    lda s_class,x
    and #$0003
    bcc @back
    clc
    adc #ART_SOL_FRONT0
    bra @art
@back:
    clc
    adc #ART_SOL_BACK0
@art:
    sta.b t3
    ; frame: 3 reloading (gun lowered), 1/2 walking (legs), 0 standing
    lda s_reload,x
    beq @nrl
    lda #$0300
    bra @fset
@nrl:
    lda m3_walk,x
    beq @fdone
    lda e_anim,x
    lsr a
    lsr a
    lsr a
    and #$0001
    inc a
    xba
@fset:
    tsb.b t3
@fdone:
    txa
    clc
    adc #$08                ; palette rows 4-7
    sta.b t4
    lda e_flash,x
    beq @nf
    lda #$06                ; flash: fx palette
    sta.b t4
@nf:
    lda s_down,x
    beq @up
    cmp #$7FFF              ; bled out: gone until the area is cleared
    bne @dn1
    jmp @sn
@dn1:
    jsr @revmark            ; red marker: come and revive me
    ldx cur_ent
    lda.b frame
    and #$0008
    beq @up
    jmp @sn                 ; blink while downed
@up:
    lda #50
    sta.b t5
    ldy m3_b
    txa
    cmp band_sol,y
    bne @nown
    lda #$1000
    tsb.b t3                ; this band's own soldier
    jsr m3_ownpre           ; exact eye-relative spot: no rounding wobble
@nown:
    ; walk bob
    lda e_anim,x
    lsr a
    lsr a
    and #$0002
    sta.b t2
    jsr m3_add
    stz m3_pre
    ldx cur_ent
    ; VS team marker over the head
    lda mode
    cmp #3
    bne @sn
    lda s_team,x
    and #$0001
    ora #$8005
    sta.b t3
    jsr @pos
    ldy m3_b
    txa
    cmp band_sol,y
    bne @tmo
    jsr m3_ownpre           ; own head marker rides exactly with the soldier
@tmo:
    lda #58
    sta.b t2
    lda #$06
    sta.b t4
    lda #8
    sta.b t5
    jsr m3_add
    stz m3_pre
    ldx cur_ent
@sn:
    inx
    inx
    cpx #8
    bne @sl
    ; enemies and boss
    ldx #E_FIRST
@el:
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    beq @en
    cmp #ET_BOSS
    bne @enx
    jsr @pos
    lda boss_idx
    asl a
    tay
    phx
    tyx
    lda.l boss_art3d,x
    plx
    ora #$4000
    sta.b t3
    jsr @efr
    lda #96
    sta.b t5
    bra @epal
@en:
    jsr @pos
    lda e_kind,x
    xba
    and #$000F
    asl a
    tay
    phx
    tyx
    lda.l enemy_art3d,x
    plx
    sta.b t3
    jsr @efr
    phx
    tyx
    lda.l enemy_w3d,x
    plx
    sta.b t5
@epal:
    lda.b t3
    and #$00FF
    asl a
    tay
    phx
    tyx
    lda.l art3d_info+1,x
    plx
    and #$00FF
    asl a
    sta.b t4
    lda e_flash,x
    beq @ef
    lda #$06
    sta.b t4
@ef:
    lda e_anim,x
    lsr a
    lsr a
    and #$0002
    sta.b t2
    jsr m3_add
    ldx cur_ent
@enx:
    inx
    inx
    cpx #MAXE*2
    bne @el
    ; bullets: tracers / bile / plasma
    ldx #0
@bl:
    stx cur_ent
    lda b_life,x
    beq @bn
    ; tracers flicker at 30 Hz (half of them per frame) to save projection time
    txa
    lsr a
    eor.b frame
    and #$0001
    bne @bn
    lda b_x,x
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda b_y,x
    clc
    adc #(6<<4)
    lsr a
    lsr a
    lsr a
    sta.b t1
    lda #22
    sta.b t2
    lda b_own,x
    and #$0010
    beq @pb
    lda #$8003
    bra @bs
@pb:
    lda b_flag,x
    and #$0002
    beq @tr
    lda #$8004
    bra @bs
@tr:
    lda #$8001
@bs:
    sta.b t3
    lda #$06
    sta.b t4
    lda #10
    sta.b t5
    jsr m3_add
    ldx cur_ent
@bn:
    inx
    inx
    cpx #MAXB*2
    bne @bl
    ; effects
    ldx #0
@fl:
    stx cur_ent
    lda f_type,x
    bne @f1
    jmp @fn
@f1:
    cmp #FX_TEXT
    bne @f2
    jmp @fn
@f2:
    pha
    lda f_x,x
    asl a
    sta.b t0
    lda f_y,x
    clc
    adc #6
    asl a
    sta.b t1
    lda #$06
    sta.b t4
    pla
    cmp #FX_EXPLO
    beq @fe
    cmp #FX_SMOKE
    beq @fs
    cmp #FX_HEALTH
    beq @fh
    cmp #FX_SALVAGE
    beq @fh
    ; flashes / sparks flicker at 30 Hz
    pha
    lda cur_ent
    lsr a
    eor.b frame
    lsr a
    pla
    bcc @fodd
    jmp @fn
@fodd:
    cmp #FX_MUZZLE
    beq @fm
    cmp #FX_HEALTH
    beq @fh
    cmp #FX_SALVAGE
    beq @fh
    ; sparks, blood, goo, freeze, heal, sonic
    lda #$8002
    sta.b t3
    lda #16
    sta.b t2
    lda #10
    sta.b t5
    bra @fadd
@fe:
    lda f_t,x
    lsr a
    lsr a
    lsr a
    cmp #3
    bcc @fe2
    lda #2
@fe2:
    eor #$FFFF
    sec
    adc #ART_EXPL0+2
    sta.b t3
    stz.b t2
    lda #90
    sta.b t5
    bra @fadd
@fs:
    lda #ART_EXPL2
    sta.b t3
    stz.b t2
    lda #80
    sta.b t5
    bra @fadd
@fm:
    lda #$8000
    sta.b t3
    lda #24
    sta.b t2
    lda #12
    sta.b t5
    bra @fadd
@fh:
    lda #ART_PICKUP
    sta.b t3
    stz.b t2
    lda #4
    sta.b t4
    lda #30
    sta.b t5
@fadd:
    jsr m3_add
    ldx cur_ent
@fn:
    inx
    inx
    cpx #MAXF*2
    beq @fd
    jmp @fl
@fd:
    ; deployables (sentry, smoke, crate, mine)
    ldx #0
@al:
    stx cur_ent
    lda a_type,x
    beq @an
    lda a_x,x
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda a_y,x
    lsr a
    lsr a
    lsr a
    sta.b t1
    stz.b t2
    lda #ART_PICKUP
    sta.b t3
    lda #4
    sta.b t4
    lda #30
    sta.b t5
    jsr m3_add
    ldx cur_ent
@an:
    inx
    inx
    cpx #MAXA*2
    bne @al
    ; room props (x,y words in TD px, art byte); rotations cached per view, far props culled first
    lda m3_props
    sta.b ptr3
    lda m3_props+2
    sta.b ptr3+2
    lda.b [ptr3]
    and #$00FF
    sta m3_np
    lda m3_b
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta m3_pi                ; band*128 (one skip byte / one cached pair per prop)
    lda m3_bx
    ldx #0
    jsr m3_mul
    sta m3_camd
    lda m3_by
    ldx #2
    jsr m3_mul
    eor #$FFFF
    sec
    adc m3_camd
    sta m3_camd
    lda m3_bx
    ldx #2
    jsr m3_mul
    sta m3_caml
    lda m3_by
    ldx #0
    jsr m3_mul
    clc
    adc m3_caml
    sta m3_caml
    stz m3_rot
    ldx m3_b
    ; props skipped as behind (>90 deg off) or well to the side (>56 deg) can't enter the view within their
    ; skip time at the fastest turn rate, so their skip timers only reset after a big heading change (> 17 deg)
    lda band_ch,x
    cmp m3_head
    beq @same
    lda m3_head
    sta band_ch,x
    inc m3_rot
    ldx m3_pi
    ldy #64
    lda #0
@clr:
    sta.l M3_SKIP,x
    inx
    inx
    dey
    bne @clr
@same:
    ldy #1
@pl:
    lda m3_np
    bne @pg
    jmp @pd
@pg:
    ; texel position
    lda.b [ptr3],y
    asl a
    sta.b t0
    iny
    iny
    lda.b [ptr3],y
    asl a
    sta.b t1
    iny
    iny
    ; draw distance: |dx|,|dy| < 470 texels (the haze hides the rest)
    lda.b t0
    sec
    sbc m3_bx
    clc
    adc #470
    cmp #940
    bcs @skipit
    lda.b t1
    sec
    sbc m3_by
    clc
    adc #470
    cmp #940
    bcs @skipit
    ldx m3_pi
    sep #$20
    lda.l M3_SKIP,x
    beq @pnow
    dec a
    sta.l M3_SKIP,x
    rep #$20
    bra @skipit
@pnow:
    rep #$20
    ldx m3_pi
    sep #$20
    lda.l M3_PH,x           ; heading this prop's rotation was cached for
    cmp m3_head
    beq @hit8
    lda m3_head
    sta.l M3_PH,x
    rep #$20
    txa
    asl a
    tax
    bra @rotate
@hit8:
    rep #$20
    txa
    asl a
    tax
    lda.l M3_PA,x
    cmp #$8000
    bne @cached
@rotate:
    phx
    lda.b t0
    ldx #0
    jsr m3_mul
    sta m3_tmp
    lda.b t1
    ldx #2
    jsr m3_mul
    eor #$FFFF
    sec
    adc m3_tmp
    sta m3_tmp
    lda.b t0
    ldx #2
    jsr m3_mul
    sta m3_tmp2
    lda.b t1
    ldx #0
    jsr m3_mul
    clc
    adc m3_tmp2
    plx
    sta.l M3_PB,x
    lda m3_tmp
    sta.l M3_PA,x
@cached:
    lda.l M3_PA,x
    sec
    sbc m3_camd
    sta m3_d
    lda.l M3_PB,x
    sec
    sbc m3_caml
    sta m3_l
    lda #1
    sta m3_pre
    lda.b [ptr3],y
    and #$000F
    sta.b t3
    lda m3_theme
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t3
    tax
    lda.l m3_cat_art,x
    and #$00FF
    sta.b t3
    phy
    asl a
    tax
    lda.l art3d_info,x
    and #$00FF
    sta.b t5
    lda #4
    sta.b t4
    stz.b t2
    jsr m3_add
    stz m3_pre
    ldx m3_pi
    sep #$20
    lda m3_rej
    sta.l M3_SKIP,x
    rep #$20
    ply
@skipit:
    rep #$20
    iny
    inc m3_pi
    dec m3_np
    jmp @pl
@pd:
    ; exit marker when the door is open
    lda door_open
    beq @hint
    lda m3_exx
    sta.b t0
    lda m3_exy
    sta.b t1
    lda.b frame
    lsr a
    lsr a
    and #$0007
    clc
    adc #64
    sta.b t2
    lda #$8007
    sta.b t3
    lda #$06
    sta.b t4
    lda #20
    sta.b t5
    jsr m3_add
@hint:
    jsr cov_collect
    ; last few hostiles: red markers over them so the hunt never stalls
    lda m3_hint
    beq @x
    ldx #E_FIRST
@hl:
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    bne @hn
    jsr @pos
    lda #80
    sta.b t2
    lda #$8005
    sta.b t3
    lda #$06
    sta.b t4
    lda #8
    sta.b t5
    jsr m3_add
    ldx cur_ent
@hn:
    inx
    inx
    cpx #MAXE*2
    bne @hl
@x:
    rts
@revmark:   ; X = soldier: red marker above a downed squadmate
    lda.b t3
    pha
    lda.b t4
    pha
    jsr @pos
    lda #60
    sta.b t2
    lda #$8005
    sta.b t3
    lda #$06
    sta.b t4
    lda #8
    sta.b t5
    jsr m3_add
    pla
    sta.b t4
    pla
    sta.b t3
    ldx cur_ent
    jsr @pos
    rts
@efr:       ; enemy walk frames while moving
    lda.b t3
    and #$00FF
    cmp #ART_CRAWLER
    beq @ef0
    cmp #ART_SPIDER
    beq @ef0
    cmp #ART_JELLY
    beq @ef0
    lda e_vx,x
    ora e_vy,x
    beq @ef0
    lda.b frame
    lsr a
    lsr a
    lsr a
    clc
    adc cur_ent
    and #$0001
    inc a
    xba
    tsb.b t3
@ef0:
    rts
@pos:
    lda e_x,x
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda e_y,x
    lsr a
    lsr a
    lsr a
    sta.b t1
    rts
enemy_art3d:
    .dw ART_CIVILIAN, ART_CIVILIAN, ART_CIVILIAN, ART_CRAWLER, ART_BLOATED, ART_CIVILIAN
    .dw ART_BLOATED, ART_CRAWLER, ART_BRUTE, ART_LIZARD, ART_GUARD, ART_SPIDER, ART_GUARD, ART_GUARD, ART_GUARD, ART_GUARD
enemy_w3d:
    .dw 50, 52, 48, 42, 60, 52, 60, 44, 76, 70, 60, 70, 60, 60, 60, 60
boss_art3d:
    .dw ART_BRUTE, ART_CRAWLER, ART_SPIDER, ART_BLOATED, ART_LIZARD, ART_BLOATED, ART_GUARD, ART_JELLY

; ------------------------------------------------------------------ emit sprites near-to-far, through the VRAM cell cache
m3_emit:
    ; crosshairs first (top priority): one per human view, slides onto the locked target
    stz m3_b
@xh:
    ldx m3_b
    lda band_sol,x
    bmi @xn
    tay
    lda s_ctrl,y
    cmp #4
    bcs @xn
    lda e_type,y
    beq @xn
    lda s_aimh,y
    sta.b t0
    lda band_hd,x
    xba
    and #$00FF
    eor #$FFFF
    sec
    adc.b t0
    and #$00FF
    cmp #$0080
    bcc @xp
    ora #$FF00
@xp:
    asl a
    asl a
    clc
    adc #120
    sta.b t0
    lda m3_b
    lsr a
    tax
    lda #0
@xt:
    cpx #0
    beq @xd
    clc
    adc m3_bh
    dex
    bra @xt
@xd:
    clc
    adc m3_gs
    clc
    adc #6
    sta.b t1
    lda #$37CE
    sta.b t2
    stz.b t3
    jsl oam_put
    rep #$30
@xn:
    lda m3_b
    inc a
    inc a
    sta m3_b
    lsr a
    cmp m3_nb
    bne @xh
    ; scanline budget, decided per entry before emitting: own soldiers first, then the rest
    ; near-first on even frames and far-first on odd frames (overloaded lines flicker, nothing vanishes)
    lda #1
    sta m3_bmode
    ldx #0
@rv:
    cpx dl_n
    beq @rv2
    phx
    txa
    asl a
    tax
    lda dl_a,x
    bmi @rvn
    and #$5000              ; own soldier or boss: always drawn
    beq @rvn
    jsr m3_bshape
    jsr m3_bud
@rvn:
    plx
    inx
    bra @rv
@rv2:
    ; then soldiers / enemies / effects near-first, then props near-first: on an overloaded line only the
    ; farthest props are left out (always the same ones, no flicker)
    stz m3_bmode
    stz m3_bpass
@pass:
    ldy #0
@nb:
    lda bkt,y
    beq @nbn
@ni:
    dec a
    dec a
    tax
    lda dl_p,x
    cmp #4                  ; prop palette row
    beq @isp
    lda m3_bpass
    bne @nx
    bra @pk
@isp:
    lda m3_bpass
    beq @nx
@pk:
    jsr m3_bpick
@nx:
    lda dl_next,x
    bne @ni
@nbn:
    iny
    iny
    cpy #128
    bne @nb
    lda m3_bpass
    bne @rvd
    inc m3_bpass
    bra @pass
@rvd:
    ldy #0
@bk:
    lda bkt,y
    beq @bn
@it:
    dec a
    dec a
    tax
    phy
    phx
    jsr m3_draw_one
    plx
    ply
    lda dl_next,x
    bne @it
@bn:
    iny
    iny
    cpy #128
    bne @bk
    rts

; entry X: accept into the scanline budget or mark it skipped (dl_d = $FFFF)
m3_bpick:
    phy
    phx
    lda dl_a,x
    bmi @fx
    and #$5000
    bne @k                  ; reserved already
@fx:
    jsr m3_bshape
    jsr m3_bud
    bcc @k
    plx
    lda #$FFFF
    sta dl_d,x
    ply
    rts
@k:
    plx
    ply
    rts
; shape of entry X for the budget: t1 top, m3_bw tiles/line, m3_bhh height, m3_bsc sprites/line
m3_bshape:
    lda dl_a,x
    bmi @s16f
    lda dl_c,x
    beq @hg
    cmp #3
    bcc @lg
    cmp #5
    bcc @md
    lda dl_y,x
    sec
    sbc #16
    bra @s16
@s16f:
    lda dl_y,x
    sec
    sbc #8
@s16:
    sta.b t1
    lda #2
    sta m3_bw
    lda #16
    sta m3_bhh
    lda #1
    sta m3_bsc
    rts
@md:
    lda dl_y,x
    sec
    sbc #32
    sta.b t1
    lda #4
    sta m3_bw
    lda #32
    sta m3_bhh
    lda #2
    sta m3_bsc
    rts
@lg:
    lda dl_y,x
    sec
    sbc #64
    sta.b t1
    lda #8
    sta m3_bw
    lda #64
    sta m3_bhh
    lda #1
    sta m3_bsc
    rts
@hg:
    lda dl_y,x
    sec
    sbc #128
    sta.b t1
    lda #16
    sta m3_bw
    lda #128
    sta m3_bhh
    lda #2
    sta m3_bsc
    rts

m3_draw_one:
    stx m3_tmp
    lda dl_d,x
    cmp #$FFFF
    bne @dok
    rts
@dok:
    lda dl_a,x
    bpl @art
    ; static 16x16 fx cell
    and #$0007
    asl a
    clc
    adc #480
    sta m3_p
    lda dl_x,x
    sec
    sbc #8
    sta.b t0
    lda dl_y,x
    sec
    sbc #8
    sta.b t1
    lda dl_p,x
    sta m3_v
    stz.b t3
    jmp @put1
@art:
    pha
    and #$4000
    sta m3_boss
    lda 1,s
    and #$1000
    sta m3_own
    pla
    and #$00FF
    asl a
    asl a
    sta m3_rx               ; art*4 + frame
    lda dl_a,x
    xba
    and #$0003
    tsb m3_rx
    lda dl_c,x
    sta m3_cls
    jsr m3_cache
    bcc @got
    rts
@got:
    sta m3_p                ; tile
    ldx m3_tmp
    lda m3_cls
    asl a
    tay
    lda dl_x,x
    sta.b t0
    lda dl_y,x
    sta.b t1
    tyx
    lda.b t0
    sec
    sbc.l cls_half,x
    sta.b t0
    lda.b t1
    sec
    sbc.l cls_cell,x
    sta.b t1
    ldx m3_tmp
    lda dl_p,x
    sta m3_v
    lda m3_cls
    beq @huge
    cmp #3
    bcc @large
    cmp #5
    bcc @med
    stz.b t3
    jmp @put1
@large:
    lda #1
    sta.b t3
    jmp @put1
@huge:
    lda #1
    sta.b t3
    jsr @put
    lda.b t0
    clc
    adc #64
    sta.b t0
    lda m3_p
    clc
    adc #8
    sta m3_p
    jsr @put
    lda.b t1
    clc
    adc #64
    sta.b t1
    lda m3_p
    clc
    adc #128
    sta m3_p
    jsr @put
    lda.b t0
    sec
    sbc #64
    sta.b t0
    lda m3_p
    sec
    sbc #8
    sta m3_p
    jmp @put
@med:
    ; 32x32 cell = up to four 16x16 sprites (empty quadrants skipped)
    lda m3_rx
    asl a
    asl a
    sta m3_q
    asl a
    asl a
    asl a
    sec
    sbc m3_q                ; art*28
    sta m3_q
    lda m3_cls
    asl a
    asl a
    clc
    adc m3_q
    tax
    lda.l art3d_tab+3,x
    and #$000F
    sta m3_q
    stz.b t3
    lsr m3_q
    bcc @q1
    jsr @put
@q1:
    lda.b t0
    clc
    adc #16
    sta.b t0
    inc m3_p
    inc m3_p
    lsr m3_q
    bcc @q2
    jsr @put
@q2:
    lda.b t0
    sec
    sbc #16
    sta.b t0
    lda.b t1
    clc
    adc #16
    sta.b t1
    lda m3_p
    clc
    adc #30
    sta m3_p
    lsr m3_q
    bcc @q3
    jsr @put
@q3:
    lda.b t0
    clc
    adc #16
    sta.b t0
    inc m3_p
    inc m3_p
    lsr m3_q
    bcc @q4
    jsr @put
@q4:
    rts
@put1:
@put:
    ; reject lines off the bottom (y wraps only upwards)
    lda.b t1
    cmp #224
    bcc @yok
    cmp #$FF80
    bcs @yok
    rts
@yok:
@bok:
    lda m3_p
    xba
    and #$0001              ; tile bit 8 -> attr bit 0
    ora #$0030              ; priority 3: above the skyline's high-priority tiles
    sta.b t2
    lda m3_v                ; palette<<1 | flips
    and #$00CE
    ora.b t2
    xba
    sta.b t2
    lda m3_p
    and #$00FF
    ora.b t2
    sta.b t2
    lda.b t1
    pha
    and #$00FF
    sta.b t1
    jsl oam_put
    rep #$30
    pla
    sta.b t1
    rts
; per-scanline sprite budget (4-line rows): stay under the PPU's 34 tiles / 32 sprites per line,
; otherwise real hardware drops strips of the nearest sprites (looks like static).
; t1 = top y (signed), m3_bw tiles/line, m3_bhh height, m3_bsc sprites/line; m3_bmode 0 = check+add, 1 = add only. carry set = no room
m3_bud:
    ; rows of 4 lines; M3_LB word per row: low byte = tiles, high byte = sprites
    lda m3_bhh
    clc
    adc.b t1
    bmi @ok
    beq @ok
    cmp #225
    bcc @be
    lda #224
@be:
    dec a
    lsr a
    lsr a
    asl a
    inc a
    inc a
    sta m3_br1
    lda.b t1
    bpl @bs
    lda #0
@bs:
    cmp #224
    bcs @ok
    lsr a
    lsr a
    asl a
    sta m3_br0
    tax
    lda m3_bsc
    xba
    ora m3_bw
    sta m3_bw               ; packed add
    lda m3_bmode
    bne @ba
@bc:
    lda M3_LB,x
    clc
    adc m3_bw
    cmp #$2000              ; 32 sprites
    bcs @no
    and #$00FF
    cmp #33                 ; 34-tile limit, minus the crosshair
    bcs @no
    inx
    inx
    cpx m3_br1
    bcc @bc
    ldx m3_br0
@ba:
    lda M3_LB,x
    clc
    adc m3_bw
    sta M3_LB,x
    inx
    inx
    cpx m3_br1
    bcc @ba
@ok:
    clc
    rts
@no:
    sec
    rts

cls_half:
    .dw 64, 32, 32, 16, 16, 8, 8

; m3_cache: m3_rx = art, m3_cls = class -> carry clear, A = tile (m3_cls may be lowered)
m3_cache:
    lda m3_cls
    beq @sf
    cmp #6
    bne @retry
@sf:
    lda m3_rx
    and #$FFFC
    sta m3_rx
@retry:
    lda m3_cls
    bne @nh
    jmp @huge
@nh:
    asl a
    tax
    lda.l cell_rng,x
    sta m3_q                ; first*2
    lda.l cell_rng+14,x
    sta m3_v                ; last*2 (exclusive)
    lda m3_cls
    cmp #3
    bcs @rg
    lda boss_active
    beq @rg
    lda m3_boss
    beq @bm
    stz m3_q                ; the boss itself: L0 (inside its reserved 128px region)
    lda #2
    sta m3_v
    bra @rg
@bm:
    lda m3_own
    bne @bo
    lda #3                  ; boss fight: only your own soldier keeps a large cell
    sta m3_cls
    jmp @retry
@bo:
    lda #8                  ; boss on screen: L0-L3 reserved for the boss, L4 for you
    sta m3_q
@rg:
    lda m3_rx
    asl a
    asl a
    asl a
    ora m3_cls
    sta m3_l                ; key
    ldx m3_q
    lda #$FFFF
    sta m3_al               ; best victim stamp
    sta m3_d                ; best victim index
@s:
    lda cell_key,x
    cmp m3_l
    beq @hit
    lda cell_st,x
    cmp m3_stamp
    beq @sn
    cmp m3_al
    bcs @sn
    sta m3_al
    stx m3_d
@sn:
    inx
    inx
    cpx m3_v
    bne @s
    ; miss: upload into the victim if the budget allows
    lda m3_d
    bmi @fall
    lda m3_cls
    asl a
    tax
    lda.l cls_bytes,x
    ldx m3_own
    bne @rsv
    clc
    adc m3_resv             ; keep room for your own soldier until he is drawn
@rsv:
    cmp m3_budget
    beq @up
    bcs @fall
    lda m3_cls
    asl a
    tax
    lda.l cls_bytes,x
@up:
    eor #$FFFF
    sec
    adc m3_budget
    sta m3_budget
    ldx m3_d
    lda m3_l
    sta cell_key,x
    lda m3_stamp
    sta cell_st,x
    jsr m3_upload
    lda m3_own
    beq @u1
    stz m3_resv
@u1:
    ldx m3_d
    lda.l cell_tile,x
    clc
    rts
@hit:
    lda m3_stamp
    sta cell_st,x
    lda m3_own
    beq @h1
    stz m3_resv
@h1:
    lda.l cell_tile,x
    clc
    rts
@fall:
    ; same art in any class already resident?
    ldx #0
@a:
    lda cell_key,x
    cmp #$FFFE
    bcs @an
    lsr a
    lsr a
    lsr a
    cmp m3_rx
    bne @an
    lda cell_key,x
    and #$0007
    beq @an
    cmp m3_cls              ; only an equal or smaller size (never balloon a far sprite)
    bcc @an
    sta m3_cls
    lda m3_stamp
    sta cell_st,x
    lda.l cell_tile,x
    clc
    rts
@an:
    inx
    inx
    cpx #NCELL*2
    bne @a
    lda m3_rx
    lsr a
    lsr a
    sta m3_al
    ldx #0
@a2:
    lda cell_key,x
    cmp #$FFFE
    bcs @an2
    and #$0007
    beq @an2
    cmp m3_cls
    bcc @an2
    sta m3_bw
    lda cell_key,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    cmp m3_al
    bne @an2
    lda m3_bw
    sta m3_cls
    lda m3_stamp
    sta cell_st,x
    lda.l cell_tile,x
    clc
    rts
@an2:
    inx
    inx
    cpx #NCELL*2
    bne @a2
    lda m3_cls
    asl a
    tax
    lda.l cls_down,x
    beq @fail
    sta m3_cls
    cmp #6
    bne @rt
    lda m3_rx
    and #$FFFC
    sta m3_rx
@rt:
    jmp @retry
@fail:
    sec
    rts
@huge:
    ; 128px boss: needs L0-L3 together
    lda m3_rx
    asl a
    asl a
    asl a
    sta m3_l
    lda cell_key
    cmp m3_l
    bne @hm
    lda m3_stamp
    sta cell_st
    sta cell_st+2
    sta cell_st+4
    sta cell_st+6
    lda #0
    clc
    rts
@hm:
    lda m3_budget
    cmp #4096
    bne @hf
    ldx #0
@hc:
    lda cell_st,x
    cmp m3_stamp
    beq @hf
    inx
    inx
    cpx #8
    bne @hc
    stz m3_budget
    lda m3_l
    sta cell_key
    lda #$FFFE
    sta cell_key+2
    sta cell_key+4
    sta cell_key+6
    lda m3_stamp
    sta cell_st
    sta cell_st+2
    sta cell_st+4
    sta cell_st+6
    stz m3_d
    jsr m3_upload
    lda #0
    clc
    rts
@hf:
    lda #1
    sta m3_cls
    jmp @retry
cell_rng:       ; first*2 per class, then last*2
    .dw 0, 0, 0, 10, 10, 26, 26
    .dw 0, 10, 10, 26, 26, 40, 40
cls_bytes:
    .dw 8192, 2048, 2048, 512, 512, 128, 128
cls_rows:
    .dw 16, 8, 8, 4, 4, 2, 2
cls_rowb:
    .dw 512, 256, 256, 128, 128, 64, 64
cls_down:
    .dw 1, 3, 3, 5, 5, 0, 0
cell_tile:
    .dw 0, 8, 128, 136, 256
    .dw 264, 268, 328, 332, 384, 388, 392, 396
    .dw 448, 450, 452, 454, 456, 458, 460, 462

; queue the rows of art m3_rx / class m3_cls into cell m3_d
m3_upload:
    lda m3_rx
    asl a
    asl a
    sta m3_q
    asl a
    asl a
    asl a
    sec
    sbc m3_q
    sta m3_q
    lda m3_cls
    asl a
    asl a
    clc
    adc m3_q
    tax
    lda.l art3d_tab,x
    sta.b ptr0
    lda.l art3d_tab+2,x
    and #$00FF
    sta.b ptr0+2
    ldx m3_d
    lda.l cell_tile,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$6000
    sta.b t0
    lda m3_cls
    asl a
    tax
    lda.l cls_rows,x
    sta m3_q
    lda.l cls_rowb,x
    sta.b t1
@r:
    jsl dmaq_add
    rep #$30
    lda.b t0
    clc
    adc #256
    sta.b t0
    lda.b ptr0
    clc
    adc.b t1
    sta.b ptr0
    dec m3_q
    bne @r
    rts

; ------------------------------------------------------------------ tank controls for human soldiers (from soldier_move_td)
; carry set = handled
m3d_move_l:
    rep #$30
    lda m3d_on
    bne @on
    clc
    rtl
@on:
    ldx cur_sol
    lda s_ctrl,x
    cmp #4
    bcc @hum
    clc
    rtl
@hum:
    ; remap: A -> skill (R), SELECT -> weapon swap (L); L/R strafe
    lda s_btnn,x
    and #BTN_A|BTN_SEL
    sta.b t0
    lda m3_stealth
    beq @nstl
    jsr cov_actions         ; closets (A) and silent takedowns (B)
    bcc @nst2
    sec
    rtl
@nst2:
    ldx cur_sol
    lda.b t0
    and #BTN_SEL            ; no class skills on covert ops
    sta.b t0
@nstl:
    ldx cur_sol
    lda s_btnn,x
    and #$DF4F
    sta s_btnn,x
    lda.b t0
    and #BTN_A
    beq @na
    lda s_btnn,x
    ora #BTN_R
    sta s_btnn,x
@na:
    lda.b t0
    and #BTN_SEL
    beq @ns
    lda s_btnn,x
    ora #BTN_L
    sta s_btnn,x
@ns:
    ; turning (accelerates while held)
    lda s_btn,x
    and #BTN_LEFT|BTN_RIGHT
    bne @turn
    stz s_turnt,x
    bra @mv
@turn:
    lda s_turnt,x
    cmp #12
    bcs @tf
    inc s_turnt,x
@tf:
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$0180              ; 1.5 .. 3 deg/frame
    sta.b t0
    lda s_btn,x
    and #BTN_LEFT
    beq @tr
    lda s_hd,x
    sec
    sbc.b t0
    sta s_hd,x
    bra @mv
@tr:
    lda s_hd,x
    clc
    adc.b t0
    sta s_hd,x
@mv:
    lda s_hd,x
    xba
    and #$00FF
    jsr m3_setrot
    ldx cur_sol
    ; e_face (8-way) for the rest of the game logic
    lda m3_head
    clc
    adc #16
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #6
    and #$0007
    sta e_face,x
    ; class speed (12.4 per frame)
    lda s_class,x
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+1,x
    and #$00FF
    sta m3_v
    lsr a                   ; 3D maps are big: +50% on-foot speed
    clc
    adc m3_v
    sta m3_v
    ldx cur_sol
    lda s_rush,x
    beq @nr
    dec s_rush,x
    lda #60
    sta m3_v
    lda #1
    sta.b t6                ; forced forward
    bra @ff
@nr:
    stz.b t6
    lda s_btn,x
    and #BTN_UP
    beq @nu
    inc.b t6
@nu:
    lda s_btn,x
    and #BTN_DOWN
    beq @ff
    dec.b t6
@ff:
    stz.b t7
    lda s_btn,x
    and #BTN_R
    beq @nrr
    inc.b t7
@nrr:
    lda s_btn,x
    and #BTN_L
    beq @nll
    dec.b t7
@nll:
    lda.b t6
    ora.b t7
    bne @walk
    jmp @aim
@walk:
    inc e_anim,x
    ; signed sin/cos
    lda m3_fa
    ldy m3_fs
    beq @s1
    eor #$FFFF
    inc a
@s1:
    sta.b t2                ; S
    lda m3_fa+2
    ldy m3_fs+2
    beq @c1
    eor #$FFFF
    inc a
@c1:
    sta.b t3                ; C
    ; vx = f*S + st*C ; vy = -f*C + st*S
    stz.b t8
    stz.b t9
    lda.b t6
    beq @nf2
    bmi @fb
    lda.b t2
    sta.b t8
    lda.b t3
    eor #$FFFF
    inc a
    sta.b t9
    bra @nf2
@fb:
    lda.b t2
    eor #$FFFF
    inc a
    sta.b t8
    lda.b t3
    sta.b t9
@nf2:
    lda.b t7
    beq @ns2
    bmi @sl2
    lda.b t8
    clc
    adc.b t3
    sta.b t8
    lda.b t9
    clc
    adc.b t2
    sta.b t9
    bra @ns2
@sl2:
    lda.b t8
    sec
    sbc.b t3
    sta.b t8
    lda.b t9
    sec
    sbc.b t2
    sta.b t9
@ns2:
    lda.b t6
    beq @full
    lda.b t7
    beq @full
    lda.b t8
    jsr @x34
    sta.b t8
    lda.b t9
    jsr @x34
    sta.b t9
@full:
    lda.b t8
    jsr mul_sv
    clc
    ldx cur_sol
    adc e_x,x
    sta.b t4
    lda e_y,x
    sta.b t5
    jsl td_collide_l
    rep #$30
    ldx cur_sol
    bcs @bx
    lda.b t4
    sta e_x,x
@bx:
    lda.b t9
    jsr mul_sv
    clc
    ldx cur_sol
    adc e_y,x
    sta.b t5
    lda e_x,x
    sta.b t4
    jsl td_collide_l
    rep #$30
    ldx cur_sol
    bcs @aim
    lda.b t5
    sta e_y,x
@aim:
    ldx cur_sol
    lda #1
    sta s_ground,x
    ; auto-aim every other frame (alternating soldiers); the lock holds in between
    txa
    lsr a
    eor.b frame
    and #$0001
    bne @noaim
    jsr m3_autoaim
@noaim:
    sec
    rtl
@x34:
    sta.b t2
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    eor #$FFFF
    sec
    adc.b t2
    rts

; auto-aim: lock the nearest target inside a +-20/256 cone ahead (enemies, boss, or rival soldiers in VS)
m3_autoaim:
    ldx cur_sol
    lda s_hd,x
    xba
    and #$00FF
    sta s_aimh,x
    sta m3_tmp2
    lda #$7FFF
    sta m3_sz               ; best distance
    ldy #0
@l:
    sty m3_tmp
    lda e_type,y
    cmp #ET_ENEMY
    beq @cand
    cmp #ET_BOSS
    beq @cand
    cmp #ET_SOLDIER
    bne @n
    lda mode
    cmp #3
    bne @n
    cpy cur_sol
    beq @n
    lda s_respawn,y
    bne @n
    lda s_team,y
    cmp s_team,x
    beq @n
@cand:
    lda e_x,y
    sec
    sbc e_x,x
    jsr @s4
    sta.b t0
    lda e_y,y
    sec
    sbc e_y,x
    jsr @s4
    sta.b t1
    ; chebyshev distance (px)
    lda.b t0
    jsr @abs
    sta m3_q
    lda.b t1
    jsr @abs
    cmp m3_q
    bcs @dm
    lda m3_q
@dm:
    cmp #150
    bcs @n
    cmp m3_sz
    bcs @n
    sta m3_al
    jsl m3_atan_l
    rep #$30
    sta m3_l
    sec
    sbc m3_tmp2
    and #$00FF
    clc
    adc #20
    and #$00FF
    cmp #41
    bcs @n
    lda m3_al
    sta m3_sz
    ldx cur_sol
    lda m3_l
    sta s_aimh,x
@n:
    ldx cur_sol
    ldy m3_tmp
    iny
    iny
    cpy #MAXE*2
    bne @l
    rts
@s4:
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    rts
@abs:
    cmp #$8000
    bcc @a
    eor #$FFFF
    inc a
@a:
    rts
m3_atan_l:
    jsr m3_atan
    rtl

; bullet velocity along the aim heading (called from spawn_shot): Y = bullet, X = soldier -> b_vx/b_vy (128 = 8 px/frame)
m3d_shot_vel_l:
    rep #$30
    lda m3_stealth
    beq @q
    lda s_ctrl,x
    cmp #4
    bcs @q
    txa
    inc a
    sta cov_noise
@q:
    lda s_aimh,x
    and #$00FF
    asl a
    tax
    lda.l sine,x
    sta b_vx,y
    txa
    clc
    adc #128
    and #$01FF
    tax
    lda.l sine,x
    eor #$FFFF
    inc a
    sta b_vy,y
    rtl

; ===================================================================== big 3D levels: layout info, grid collision, spawns, lurkers, steering
; m3_lvl_info: 42 words per level: start, exit, boss, team A, team B, 8 spawns, 8 hide spots (TD px)
LI_START = 0
LI_EXIT = 4
LI_BOSS = 8
LI_TA = 12
LI_TB = 16
LI_SPAWN = 20
LI_HIDE = 52

m3_level_setup:
    rep #$30
    lda m3_room
    asl a
    asl a
    sta m3_tmp              ; *4
    asl a
    asl a
    sta m3_tmp2             ; *16
    asl a
    asl a                   ; *64
    clc
    adc m3_tmp2
    adc m3_tmp              ; *84 = 42 words
    sta m3_info
    ; collision grid pointer
    lda m3_room
    asl a
    asl a
    tax
    lda.l m3_grids,x
    sta m3_gridp
    lda.l m3_grids+2,x
    sta m3_gridp+2
    ; exit marker (texels)
    ldx m3_info
    lda.l m3_lvl_info+LI_EXIT,x
    asl a
    sta m3_exx
    lda.l m3_lvl_info+LI_EXIT+2,x
    asl a
    clc
    adc #24
    sta m3_exy
    stz m3_hint
    ldx #0
@cl:
    stz e_det,x
    stz e_hide,x
    inx
    inx
    cpx #MAXE*2
    bne @cl
    ; soldiers: start positions (campaign) or team spawns (Reloaded)
    ldx #0
@sp:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @sn
    lda mode
    cmp #3
    bne @camp
    jsr m3_team_spawn
    bra @sn
@camp:
    phx
    txa
    asl a
    asl a
    asl a                   ; slot*16
    clc
    ldx m3_info
    adc.l m3_lvl_info+LI_START,x
    sec
    sbc #24
    plx
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    phx
    ldx m3_info
    lda.l m3_lvl_info+LI_START+2,x
    plx
    asl a
    asl a
    asl a
    asl a
    sta e_y,x
    lda #6
    sta e_face,x
    stz s_hd,x
@sn:
    inx
    inx
    cpx #8
    bne @sp
    lda m3_stealth
    beq @nsv
    jsr cov_setup
    rts
@nsv:
    ; lurkers: enemies already hiding behind cover across the map (campaign areas)
    lda mode
    cmp #2
    bne @nl
    lda room
    cmp #3
    bcs @nl
    stz m3_q
@lk:
    ; type: alternate the first two entries of this area's first wave
    lda mission
    asl a
    asl a
    asl a
    asl a
    sta.b t0
    asl a
    clc
    adc.b t0
    sta.b t0
    lda section
    and #$0003
    asl a
    asl a
    sta.b t1
    asl a
    clc
    adc.b t1
    clc
    adc.b t0
    sta.b t0
    lda m3_q
    and #$0001
    asl a
    asl a
    clc
    adc.b t0
    tax
    lda.l mis_waves,x
    and #$00FF
    jsl spawn_enemy
    rep #$30
    bcs @nl
    ldx new_ent
    lda #1
    sta e_hide,x
    lda m3_q
    asl a
    asl a
    clc
    adc m3_info
    tay
    phx
    tyx
    lda.l m3_lvl_info+LI_HIDE,x
    sta m3_tmp
    lda.l m3_lvl_info+LI_HIDE+2,x
    plx
    asl a
    asl a
    asl a
    asl a
    sta e_y,x
    lda m3_tmp
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    inc m3_q
    lda m3_q
    cmp #7
    bcc @lk
@nl:
    rts

; X = soldier: Reloaded spawn by team (A south, B north, FFA 3/4 west/east), facing the middle
m3_team_spawn:
    phx
    lda s_team,x
    and #$0003
    asl a
    tay
    lda.l ts_off,x          ; (dummy keeps M flag)
    tyx
    lda.l ts_off,x
    clc
    adc m3_info
    tay
    lda.l ts_head,x
    sta m3_tmp2
    tyx
    lda.l m3_lvl_info,x
    sta m3_tmp
    lda.l m3_lvl_info+2,x
    plx
    asl a
    asl a
    asl a
    asl a
    sta e_y,x
    txa
    and #$0002
    asl a
    asl a
    asl a
    asl a                   ; 0 / 32
    sec
    sbc #16
    clc
    adc m3_tmp
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    lda m3_tmp2
    sta s_hd,x
    rts
ts_off:
    .dw LI_TA, LI_TB, LI_SPAWN+4, LI_SPAWN+8
ts_head:
    .dw $0000, $8000, $4000, $C000
m3_team_spawn_l:
    rep #$30
    jsr m3_team_spawn
    rtl

; grid collision: t4/t5 (12.4) -> carry set if blocked (X preserved)
m3_collide_l:
    rep #$30
    lda.b t4
    lsr a
    lsr a
    lsr a
    lsr a
    cmp #512
    bcs @blk
    lsr a
    lsr a
    sta.b t6                ; cell x 0-127
    lda.b t5
    lsr a
    lsr a
    lsr a
    lsr a
    cmp #512
    bcs @blk
    lsr a
    lsr a                   ; cell y
    asl a
    asl a
    asl a
    asl a                   ; *16 bytes per row
    sta.b t7
    lda.b t6
    lsr a
    lsr a
    lsr a
    clc
    adc.b t7
    tay
    lda m3_gridp
    sta.b ptr2
    lda m3_gridp+2
    sta.b ptr2+2
    lda.b [ptr2],y
    sta.b t7
    lda.b t6
    and #$0007
    tay
    lda.b t7
@sh:
    cpy #0
    beq @t
    lsr a
    dey
    bra @sh
@t:
    lsr a
    bcs @blk
    clc
    rtl
@blk:
    sec
    rtl

; any human soldier at the exit gate -> carry set
m3_at_exit_l:
    rep #$30
    ldx #0
@l:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @n
    lda s_ctrl,x
    cmp #4
    bcs @n
    lda e_x,x
    lsr a
    lsr a
    lsr a                   ; texels
    sec
    sbc m3_exx
    clc
    adc #44
    cmp #88
    bcs @n
    lda e_y,x
    lsr a
    lsr a
    lsr a
    sec
    sbc m3_exy
    clc
    adc #56
    cmp #96
    bcs @n
    sec
    rtl
@n:
    inx
    inx
    cpx #8
    bne @l
    clc
    rtl

; X = new enemy: place it at a level spawn point away from the squad
m3_spawn_pos_l:
    rep #$30
    phx
    jsl rand
    rep #$30
    and #$0007
    sta m3_q
    lda #8
    sta m3_tmp2
@try:
    lda m3_q
    and #$0007
    asl a
    asl a
    clc
    adc m3_info
    tax
    lda.l m3_lvl_info+LI_SPAWN,x
    sta m3_tmp
    lda.l m3_lvl_info+LI_SPAWN+2,x
    sta m3_v
    ; distance to P1 (chebyshev, px)
    lda e_x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc m3_tmp
    bpl @a1
    eor #$FFFF
    inc a
@a1:
    cmp #150
    bcs @ok
    lda e_y
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc m3_v
    bpl @a2
    eor #$FFFF
    inc a
@a2:
    cmp #150
    bcs @ok
    inc m3_q
    dec m3_tmp2
    bne @try
@ok:
    plx
    lda m3_tmp
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    lda m3_v
    asl a
    asl a
    asl a
    asl a
    sta e_y,x
    rtl

; boss start / clamp in big levels
m3_boss_pos_l:
    rep #$30
    phx
    ldx m3_info
    lda.l m3_lvl_info+LI_BOSS,x
    sta m3_tmp
    lda.l m3_lvl_info+LI_BOSS+2,x
    plx
    asl a
    asl a
    asl a
    asl a
    sta e_y,x
    lda m3_tmp
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    rtl
m3_clamp_l:
    rep #$30
    lda e_x,x
    cmp #(32<<4)
    bcs @a
    lda #(32<<4)
@a:
    cmp #(480<<4)
    bcc @b
    lda #(480<<4)
@b:
    sta e_x,x
    lda e_y,x
    cmp #(32<<4)
    bcs @c
    lda #(32<<4)
@c:
    cmp #(480<<4)
    bcc @d
    lda #(480<<4)
@d:
    sta e_y,x
    rtl

; hidden enemy: stays put until a soldier comes within ~110 px or it gets shot -> carry set = still hidden
m3_wake_l:
    rep #$30
    lda e_hide,x
    cmp #2
    bne @nw
    jmp cov_patrol
@nw:
    lda e_flash,x
    bne @wake
    ldy #0
@l:
    lda e_type,y
    cmp #ET_SOLDIER
    bne @n
    lda e_x,y
    sec
    sbc e_x,x
    clc
    adc #(110<<4)
    cmp #(220<<4)
    bcs @n
    lda e_y,y
    sec
    sbc e_y,x
    clc
    adc #(110<<4)
    cmp #(220<<4)
    bcc @wake
@n:
    iny
    iny
    cpy #8
    bne @l
    sec
    rtl
@wake:
    stz e_hide,x
    phx
    lda #SFX_INFECTED
    ldx #0
    jsl sfx_play
    rep #$30
    plx
    clc
    rtl

; movement with wall detours for enemies (X = entity, e_vx/e_vy desired)
; e_det: low byte detour dir (1 +x, 2 -x, 3 +y, 4 -y), high byte frames left
m3_steer_l:
    rep #$30
    lda e_det,x
    and #$FF00
    beq @normal
    ; ---- detour active
    lda e_det,x
    sec
    sbc #$0100
    sta e_det,x
    and #$00FF
    cmp #3
    bcs @dy
    ; detouring along x (y was blocked): retry y first
    lda e_vy,x
    beq @alongx
    jsr @tryy
    bcs @alongx
    stz e_det,x
    rtl
@alongx:
    jsr @speed
    sta.b t8
    lda e_det,x
    and #$00FF
    cmp #1
    beq @px
    lda.b t8
    eor #$FFFF
    inc a
    sta.b t8
@px:
    lda.b t8
    jsr @tryx_v
    bcc @r
    lda e_det,x             ; blocked too: turn around
    eor #$0003
    sta e_det,x
@r:
    rtl
@dy:
    lda e_vx,x
    beq @alongy
    jsr @tryx
    bcs @alongy
    stz e_det,x
    rtl
@alongy:
    jsr @speed
    sta.b t8
    lda e_det,x
    and #$00FF
    cmp #3
    beq @py
    lda.b t8
    eor #$FFFF
    inc a
    sta.b t8
@py:
    lda.b t8
    jsr @tryy_v
    bcc @r2
    lda e_det,x
    eor #$0007              ; 3 <-> 4
    sta e_det,x
@r2:
    rtl
@normal:
    stz m3_tmp              ; bit0 x blocked, bit1 y blocked
    lda e_vx,x
    beq @nx
    jsr @tryx
    bcc @nx
    lda #1
    tsb m3_tmp
@nx:
    lda e_vy,x
    beq @ny
    jsr @tryy
    bcc @ny
    lda #2
    tsb m3_tmp
@ny:
    lda m3_tmp
    beq @done
    ; x blocked and no y progress -> detour along y ; y blocked and no x progress -> detour along x
    cmp #1
    bne @c2
    lda e_vy,x
    bne @done
    lda e_vy,x
    jsr @pick
    clc
    adc #$2C03              ; 44 frames, +y (3) or -y (4)
    sta e_det,x
    rtl
@c2:
    cmp #2
    bne @both
    lda e_vx,x
    bne @done
    jsr @pick
    clc
    adc #$2C01
    sta e_det,x
    rtl
@both:
    jsr @pick
    clc
    adc #$2C01
    sta e_det,x
@done:
    rtl
@pick:      ; 0 or 1 pseudo-randomly per entity
    txa
    lsr a
    clc
    adc.b frame
    lsr a
    lsr a
    lsr a
    and #$0001
    rts
@speed:
    lda e_vx,x
    bpl @s1
    eor #$FFFF
    inc a
@s1:
    sta.b t9
    lda e_vy,x
    bpl @s2
    eor #$FFFF
    inc a
@s2:
    cmp.b t9
    bcs @s3
    lda.b t9
@s3:
    cmp #4
    bcs @s4
    lda #8
@s4:
    rts
@tryx:
    lda e_vx,x
@tryx_v:
    clc
    adc e_x,x
    sta.b t4
    lda e_y,x
    sta.b t5
    phx
    jsl m3_collide_l
    plx
    bcs @tx
    lda.b t4
    sta e_x,x
    clc
@tx:
    rts
@tryy:
    lda e_vy,x
@tryy_v:
    clc
    adc e_y,x
    sta.b t5
    lda e_x,x
    sta.b t4
    phx
    jsl m3_collide_l
    plx
    bcs @ty
    lda.b t5
    sta e_y,x
    clc
@ty:
    rts
