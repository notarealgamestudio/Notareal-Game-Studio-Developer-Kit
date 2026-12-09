; ===================================================================== PRODUCTION / STORAGE / FRAGMENTATION screens
; styled on the original game's base screens: pre-drawn backdrops (tools/make_rooms.py), gold plates,
; OBJ icons for items. Picture sets for room_pic: 2 = production (per figure), 3 = storage, 4 = fragmentation.

; one 16x16 icon with flips: A = cell, t0/t1 = x/y, rm_flip = $4000 (H) / $8000 (V)
icon_putf:
    rep #$30
    pha
    and #$0007
    asl a
    sta.b t2
    pla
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
    ora #$3100
    ora rm_flip
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    rep #$30
    rts

; salvage on one line: t1 = row
salv_row:
    rep #$30
    lda.b t1
    pha
    lda #1
    sta.b t0
    LDPTR ptr0, str_salv_line
    lda #$2000
    sta.b t2
    jsl print_en
    rep #$30
    ldy #0
@l:
    phy
    tya
    asl a
    tax
    lda.l salv_cols,x
    sta.b t0
    lda.b 3,s
    sta.b t1
    lda sv_salv,x
    jsr st_num
    ply
    iny
    cpy #4
    bne @l
    pla
    rts
salv_cols:
    .dw 5, 13, 21, 29

; small node menu: ptr1 = option table, tmp_b = count, node_rows (row per option), node_col; draws the strings
node_draw:
    rep #$30
    ldy #0
@l:
    phy
    tya
    asl a
    tay
    lda.b [ptr1],y
    sta.b ptr0
    lda.b ptr1+2
    sta.b ptr0+2
    tyx
    lda.l node_rows,x
    sta.b t1
    lda #NODE_COL
    sta.b t0
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    ply
    iny
    cpy tmp_b
    bne @l
    rts
node_cursor:
    rep #$30
    ldy #0
@l:
    phy
    tya
    asl a
    tax
    lda.l node_rows,x
    sta.b t1
    lda #NODE_COL-1
    sta.b t0
    lda #' '|$2000
    cpy.b sel
    bne @p
    lda #'>'|$2C00
@p:
    jsl put_tile
    rep #$30
    ply
    iny
    cpy tmp_b
    bne @l
    rts
NODE_COL = 21
node_rows:
    .dw 4, 9, 14

; ------------------------------------------------------------------ PRODUCTION: the item in the ring, options branching out
fac_production2:
    rep #$30
    jsl scene_begin
    lda #2
    jsr room_pic
    jsr icons_load
    lda #$0015
    sta s_tm
    lda #26
    sta st_sayrow
    PRINT 1, 1, $2C00, st_n2
    LDPTR ptr1, pdn_opts
    lda #3
    sta tmp_b
    jsr node_draw
    jsr pdn_info
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    jsr st_weapon_input
    beq @nw
    jsr pdn_info
@nw:
    ; up / down through the branches
    lda #BTN_UP
    jsl pressed_any
    beq @nu
    lda.b sel
    bne @u1
    lda #3
@u1:
    dec a
    sta.b sel
    jsr kb_snd
@nu:
    lda #BTN_DOWN
    jsl pressed_any
    beq @nd
    lda.b sel
    inc a
    cmp #3
    bcc @d1
    lda #0
@d1:
    sta.b sel
    jsr kb_snd
@nd:
    lda #3
    sta tmp_b
    jsr node_cursor
    lda #BTN_B
    jsl pressed_any
    bne @back
    lda #BTN_A
    jsl pressed_any
    beq @n
    lda.b sel
    cmp #2
    beq @back
    jsr prod_do
    jsr pdn_info
@n:
    ; the gun inside the ring
    lda #94
    sta.b t0
    lda #64
    sta.b t1
    lda st_wep
    asl a
    clc
    adc #7
    jsr icon_wide
    jsl wait_frame
    jmp @loop
@back:
    stz st_sayrow
    jsl fade_out
    rts
pdn_info:
    rep #$30
    PRINT 10, 17, $2000, str_pdn_lr
    lda st_wep
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(wep_n_ptrs >> 16)
    sta.b ptr0+2
    lda #12
    sta.b t0
    lda #17
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    PRINT 11, 19, $2000, str_pdn_blank
    lda st_wep
    jsr wep_unlocked
    bne @have
    PRINT 11, 19, $2400, str_pdn_need
    bra @arm
@have:
    PRINT 11, 19, $2800, str_pdn_owned
@arm:
    PRINT 22, 19, $2000, str_armor_lvl
    lda #29
    sta.b t0
    lda #19
    sta.b t1
    lda sv_alvl
    jsr st_num
    lda #24
    sta.b t1
    jsr salv_row
    rts

; ------------------------------------------------------------------ STORAGE: inventory grid, the highlighted box names its item
STO_X0 = 8
STO_Y0 = 24
fac_storage2:
    rep #$30
    jsl scene_begin
    lda #3
    jsr room_pic
    jsr icons_load
    lda #$0015
    sta s_tm
    lda #26
    sta st_sayrow
    PRINT 1, 1, $2C00, st_n5
    PRINT 21, 10, $3000, str_sto_armor
    PRINT 21, 12, $3000, str_sto_gren
    PRINT 21, 14, $3000, str_sto_kills
    PRINT 21, 17, $2000, str_sto_save
    PRINT 21, 18, $2000, str_sto_leave
    lda #29
    sta.b t0
    lda #10
    sta.b t1
    lda sv_alvl
    jsr st_num
    lda #29
    sta.b t0
    lda #12
    sta.b t1
    lda sv_grencap
    clc
    adc #3
    jsr st_num
    lda #21
    sta.b t0
    lda #15
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #5
    sta.b t3
    stz.b t7
    lda sv_kills
    jsl print_num
    rep #$30
    stz sto_sel
    jsr sto_info
    jsl scene_end
    jsl fade_in
@loop:
    rep #$30
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda sto_sel
    dec a
    and #$000F
    sta sto_sel
    jsr sto_moved
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nr
    lda sto_sel
    inc a
    and #$000F
    sta sto_sel
    jsr sto_moved
@nr:
    lda #BTN_UP
    jsl pressed_any
    beq @nu
    lda sto_sel
    sec
    sbc #4
    and #$000F
    sta sto_sel
    jsr sto_moved
@nu:
    lda #BTN_DOWN
    jsl pressed_any
    beq @nd
    lda sto_sel
    clc
    adc #4
    and #$000F
    sta sto_sel
    jsr sto_moved
@nd:
    lda #BTN_A
    jsl pressed_any
    beq @na
    jsl save_write
    lda #(str_saved & $FFFF)
    jsr st_say
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
@na:
    lda #BTN_B
    jsl pressed_any
    bne @back
    jsr sto_sprites
    jsl wait_frame
    jmp @loop
@back:
    stz st_sayrow
    jsl fade_out
    rts
sto_moved:
    jsr kb_snd
    jsr sto_info
    rts

; slot -> carry set if the player has it, A = icon cell (wide guns: first cell, sto_wide = 1)
sto_item:
    rep #$30
    stz sto_wide
    lda sto_tmp
    cmp #7
    bcs @nw
    ; guns
    asl a
    tax
    lda.l bit_ch,x
    and sv_wunlock
    beq @no
    inc sto_wide
    txa
    clc
    adc #7
    sec
    rts
@nw:
    sec
    sbc #7
    asl a
    tax
    jmp (sto_tests,x)
@no:
    lda #28                 ; '?'
    clc
    rts
sto_tests:
    .dw @vest, @mil, @tis, @core, @plan, @team, @vet, @fox, @solid
@vest:
    lda #6
    sec
    rts
@mil:
    lda #23
    sec
    rts
@tis:
    lda #24
    sec
    rts
@core:
    lda #25
    sec
    rts
@plan:
    lda #26
    sec
    rts
@team:
    lda #4
    ldy #2
    bra @med
@vet:
    lda #1
    ldy #0
    bra @med
@fox:
    lda #2
    ldy #1
    bra @med
@solid:
    lda #$10
    ldy #3
@med:
    and sv_medals
    beq @mno
    tya
    sec
    rts
@mno:
    lda #28
    clc
    rts

sto_sprites:
    rep #$30
    ; cursor: four gold corner brackets around the highlighted box
    lda sto_sel
    and #$0003
    asl a
    tax
    lda.l sto_cx,x
    sta sto_x
    lda sto_sel
    lsr a
    lsr a
    asl a
    tax
    lda.l sto_cy,x
    sta sto_y
    lda.b frame
    lsr a
    lsr a
    lsr a
    and #$0001
    sta sto_tmp             ; brackets breathe by 1 px
    stz rm_flip
    lda sto_x
    sec
    sbc #3
    sec
    sbc sto_tmp
    sta.b t0
    lda sto_y
    sec
    sbc #3
    sec
    sbc sto_tmp
    sta.b t1
    lda #29
    jsr icon_putf
    lda #$4000
    sta rm_flip
    lda sto_x
    clc
    adc #23
    clc
    adc sto_tmp
    sta.b t0
    lda #29
    jsr icon_putf
    lda #$C000
    sta rm_flip
    lda sto_y
    clc
    adc #13
    clc
    adc sto_tmp
    sta.b t1
    lda #29
    jsr icon_putf
    lda #$8000
    sta rm_flip
    lda sto_x
    sec
    sbc #3
    sec
    sbc sto_tmp
    sta.b t0
    lda #29
    jsr icon_putf
    stz rm_flip
    ; every box's item
    stz sto_i
@b:
    lda sto_i
    sta sto_tmp
    jsr sto_item
    sta sto_cell
    lda sto_i
    and #$0003
    asl a
    tax
    lda.l sto_cx,x
    sta.b t0
    lda sto_i
    lsr a
    lsr a
    asl a
    tax
    lda.l sto_cy,x
    clc
    adc #5
    sta.b t1
    lda sto_wide
    beq @sm
    lda.b t0
    inc a
    sta.b t0
    lda sto_cell
    jsr icon_wide
    bra @nx
@sm:
    lda.b t0
    clc
    adc #9
    sta.b t0
    lda sto_cell
    jsr icon_put
@nx:
    inc sto_i
    lda sto_i
    cmp #16
    bne @b
    ; the selected item, large in the display window
    lda sto_sel
    sta sto_tmp
    jsr sto_item
    sta sto_cell
    lda #42
    sta.b t1
    lda sto_wide
    beq @s2
    lda #193
    sta.b t0
    lda sto_cell
    jsr icon_wide
    rts
@s2:
    lda #201
    sta.b t0
    lda sto_cell
    jsr icon_put
    rts
sto_cx:
    .dw STO_X0, STO_X0+38, STO_X0+76, STO_X0+114
sto_cy:
    .dw STO_Y0, STO_Y0+30, STO_Y0+60, STO_Y0+90

; name + detail of the highlighted box on rows 23-24
sto_info:
    rep #$30
    lda #23
    sta.b t0
    lda #2
    sta.b t1
    jsl text_clear_rows
    rep #$30
    lda sto_sel
    sta sto_tmp
    jsr sto_item
    bcs @have
    PRINT 2, 23, $3000, str_sto_unknown
    PRINT 2, 24, $3000, str_sto_unk2
    rts
@have:
    lda sto_sel
    asl a
    tax
    lda.l sto_names,x
    sta.b ptr0
    lda #(sto_names >> 16)
    cpx #14
    bcs @lb
    lda #(wep_n_ptrs >> 16)
@lb:
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #23
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    lda sto_sel
    cmp #7
    bcs @nong
    ; gun: grade + MK2
    PRINT 2, 24, $2000, str_grade
    lda sto_sel
    asl a
    tax
    lda sv_wlvl,x
    pha
    lda #9
    sta.b t0
    lda #24
    sta.b t1
    pla
    jsr st_num
    lda sto_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_mk2
    beq @x
    PRINT 13, 24, $2800, str_sto_mk2
@x:
    rts
@nong:
    cmp #7
    bne @nv
    PRINT 2, 24, $2000, str_sto_sets
    lda #14
    sta.b t0
    lda #24
    sta.b t1
    lda sv_armor
    jsr st_num
    rts
@nv:
    cmp #12
    bcs @med
    PRINT 2, 24, $2000, str_sto_count
    lda sto_sel
    sec
    sbc #8
    asl a
    tax
    lda sv_salv,x
    pha
    lda #9
    sta.b t0
    lda #24
    sta.b t1
    pla
    jsr st_num
    rts
@med:
    PRINT 2, 24, $2800, str_sto_earned
    rts
sto_names:
    .dw wep_n_0 & $FFFF, wep_n_1 & $FFFF, wep_n_2 & $FFFF, wep_n_3 & $FFFF, wep_n_4 & $FFFF, wep_n_5 & $FFFF, wep_n_6 & $FFFF
    .dw str_it_vest & $FFFF, str_it_mil & $FFFF, str_it_tis & $FFFF, str_it_core & $FFFF, str_it_plan & $FFFF
    .dw str_it_team & $FFFF, str_it_vet & $FFFF, str_it_fox & $FFFF, str_it_solid & $FFFF

; ------------------------------------------------------------------ FRAGMENTATION: the specimen lab
fac_fragment2:
    rep #$30
    jsl scene_begin
    lda #4
    jsr room_pic
    lda #$0015
    sta s_tm
    lda #26
    sta st_sayrow
    PRINT 1, 1, $2C00, st_n4
    LDPTR ptr1, frag2_opts
    lda #18
    sta tmp_a
    lda #3
    sta tmp_b
    jsl menu_draw
    lda #24
    sta.b t1
    jsr salv_row
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    lda #18
    sta tmp_a
    lda #3
    sta tmp_b
    jsl menu_cursor
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #2
    beq @back
    jsr frag_do
    lda #24
    sta.b t1
    jsr salv_row
@n:
    jsl wait_frame
    bra @loop
@back:
    stz st_sayrow
    jsl fade_out
    rts

str_salv_line:   .db "MIL     TIS     COR     PLN", 0
str_pdn_lr:      .db "<                  >", 0
str_pdn_blank:   .db "            ", 0
str_pdn_need:    .db "NEEDS MANUAL", 0
str_pdn_owned:   .db "OWNED", 0
str_sto_armor:   .db "ARMOR +", 0
str_sto_gren:    .db "GRENADES", 0
str_sto_kills:   .db "KILLS", 0
str_sto_save:    .db "A: SAVE", 0
str_sto_leave:   .db "B: LEAVE", 0
str_sto_unknown: .db "???", 0
str_sto_unk2:    .db "NOT FOUND YET", 0
str_sto_mk2:     .db "MK2 STOCK", 0
str_sto_sets:    .db "ARMOUR SETS", 0
str_sto_count:   .db "COUNT", 0
str_sto_earned:  .db "EARNED", 0
str_it_vest:     .db "BODY ARMOUR", 0
str_it_mil:      .db "MILITARY PARTS", 0
str_it_tis:      .db "ALIEN TISSUE", 0
str_it_core:     .db "ENERGY CORES", 0
str_it_plan:     .db "BLUEPRINTS", 0
str_it_team:     .db "TEAMWORK MEDAL", 0
str_it_vet:      .db "VETERAN MEDAL", 0
str_it_fox:      .db "FOXHOUND PATCH", 0
str_it_solid:    .db "SOLID HOUND MEDAL", 0
pdn_opts:   .dw o_pd1, o_pd2, o_lv2
frag2_opts: .dw o_fr1, o_fr2, o_lv2
o_lv2:      .db "LEAVE", 0
o_pd1:      .db "PRODUCE", 0
o_pd2:      .db "ARMOR MOD", 0
o_fr1:      .db "3 TISSUE > 1 CORE", 0
o_fr2:      .db "4 PARTS > 1 TISSUE", 0
