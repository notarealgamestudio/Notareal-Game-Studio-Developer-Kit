; ===================================================================== base screens in the style of the original game:
; WEAPON UPGRADE (Electronica) and PRIVATE ROOM: pre-drawn backdrops with your soldier, gold-trimmed panels,
; sprite icons for the weapon, the trophy shelf, the gun rack and (cheat) the skateboard.

; figure in the backdrops: P1's skin if worn, else P1's class
room_fig:
    rep #$30
    lda sv_equip
    cmp #6
    bcc @c
    cmp #8
    bcs @c
    sec
    sbc #2                  ; 6,7 -> 4,5
    rts
@c:
    lda sv_lastcls
    and #$0003
    rts

; A = picture set (0 upgrade, 1 private room): upload BG1 chr/map/palettes for the current figure
room_pic:
    rep #$30
    sta rm_tmp
    asl a
    adc rm_tmp
    asl a                   ; set*6
    sta rm_tmp
    jsr room_fig
    clc
    adc rm_tmp
    asl a
    asl a
    sta rm_tmp2             ; *4
    asl a
    clc
    adc rm_tmp2             ; *12
    tax
    lda #$0000
    sta.b t0
    lda.l room_tab,x
    sta.b ptr0
    lda.l room_tab+2,x
    and #$00FF
    sta.b ptr0+2
    lda.l room_tab+3,x
    sta.b t1
    phx
    jsl vram_upload_now
    rep #$30
    plx
    lda #VRAM_BG1MAP
    sta.b t0
    lda.l room_tab+5,x
    sta.b ptr0
    lda.l room_tab+7,x
    and #$00FF
    sta.b ptr0+2
    lda #2048
    sta.b t1
    phx
    jsl vram_upload_now
    rep #$30
    plx
    lda.l room_tab+8,x
    sta.b ptr0
    lda.l room_tab+10,x
    and #$00FF
    sta.b ptr0+2
    lda #32
    sta.b t0
    lda #96
    sta.b t1
    jsl pal_load
    rep #$30
    rts

room_tab:     ; per picture: chr, size, map, palettes (12 bytes); sets: upgrade, private, production, storage, lab
    .dl upg0_chr
    .dw upg0_chr_SIZE
    .dl upg0_map
    .dl upg0_pal
    .db 0
    .dl upg1_chr
    .dw upg1_chr_SIZE
    .dl upg1_map
    .dl upg1_pal
    .db 0
    .dl upg2_chr
    .dw upg2_chr_SIZE
    .dl upg2_map
    .dl upg2_pal
    .db 0
    .dl upg3_chr
    .dw upg3_chr_SIZE
    .dl upg3_map
    .dl upg3_pal
    .db 0
    .dl upg4_chr
    .dw upg4_chr_SIZE
    .dl upg4_map
    .dl upg4_pal
    .db 0
    .dl upg5_chr
    .dw upg5_chr_SIZE
    .dl upg5_map
    .dl upg5_pal
    .db 0
    .dl prv0_chr
    .dw prv0_chr_SIZE
    .dl prv0_map
    .dl prv0_pal
    .db 0
    .dl prv1_chr
    .dw prv1_chr_SIZE
    .dl prv1_map
    .dl prv1_pal
    .db 0
    .dl prv2_chr
    .dw prv2_chr_SIZE
    .dl prv2_map
    .dl prv2_pal
    .db 0
    .dl prv3_chr
    .dw prv3_chr_SIZE
    .dl prv3_map
    .dl prv3_pal
    .db 0
    .dl prv4_chr
    .dw prv4_chr_SIZE
    .dl prv4_map
    .dl prv4_pal
    .db 0
    .dl prv5_chr
    .dw prv5_chr_SIZE
    .dl prv5_map
    .dl prv5_pal
    .db 0
    .dl pdn0_chr
    .dw pdn0_chr_SIZE
    .dl pdn0_map
    .dl pdn0_pal
    .db 0
    .dl pdn1_chr
    .dw pdn1_chr_SIZE
    .dl pdn1_map
    .dl pdn1_pal
    .db 0
    .dl pdn2_chr
    .dw pdn2_chr_SIZE
    .dl pdn2_map
    .dl pdn2_pal
    .db 0
    .dl pdn3_chr
    .dw pdn3_chr_SIZE
    .dl pdn3_map
    .dl pdn3_pal
    .db 0
    .dl pdn4_chr
    .dw pdn4_chr_SIZE
    .dl pdn4_map
    .dl pdn4_pal
    .db 0
    .dl pdn5_chr
    .dw pdn5_chr_SIZE
    .dl pdn5_map
    .dl pdn5_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl sto0_chr
    .dw sto0_chr_SIZE
    .dl sto0_map
    .dl sto0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0
    .dl lab0_chr
    .dw lab0_chr_SIZE
    .dl lab0_map
    .dl lab0_pal
    .db 0

; OBJ icon sheet -> tiles 256+ (VRAM $7000), palette OBJ row 0
icons_load:
    rep #$30
    lda #$7000
    sta.b t0
    LDPTR ptr0, icons_chr
    lda #icons_chr_SIZE
    sta.b t1
    jsl vram_upload_now
    rep #$30
    PALLOAD 128, icons_pal, 16
    rep #$30
    rts

; A = icon cell, t0 = x, t1 = y: one 16x16 sprite
icon_put:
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
    asl a                   ; row*32
    clc
    adc.b t2
    ora #$3100              ; tile 256+, palette 0, priority 3
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    rep #$30
    rts
; A = first cell of a 32x16 item
icon_wide:
    rep #$30
    pha
    jsr icon_put
    lda.b t0
    clc
    adc #16
    sta.b t0
    pla
    inc a
    jsr icon_put
    lda.b t0
    sec
    sbc #16
    sta.b t0
    rts

; ------------------------------------------------------------------ WEAPON UPGRADE
fac_electronica:
    rep #$30
    jsl scene_begin
    lda #0
    jsr room_pic
    jsr icons_load
    lda #$0015              ; BG1 + BG3 + OBJ
    sta s_tm
    lda #26
    sta st_sayrow
    PRINT 2, 1, $2C00, str_upg_title
    PRINT 2, 3, $3000, str_upg_weapon
    PRINT 2, 11, $3000, str_upg_cost
    PRINT 2, 19, $3000, str_upg_fail1
    PRINT 2, 21, $3000, str_upg_fail2
    PRINT 2, 23, $2000, str_upg_help
    PRINT 22, 2, $2C00, str_upg_salv
    PRINT 22, 3, $2000, str_upg_mil
    PRINT 22, 4, $2000, str_upg_tis
    PRINT 22, 5, $2000, str_upg_core
    PRINT 22, 6, $2000, str_upg_plan
    LDPTR ptr1, elec2_opts
    lda #15
    sta tmp_a
    lda #3
    sta tmp_b
    jsl menu_draw
    jsr upg_info
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    jsr st_weapon_input
    beq @nw
    jsr upg_info
@nw:
    lda #15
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
    cmp #1
    bne @up
    jsr class_card          ; returns after the screen was rebuilt
    jmp fac_electronica
@up:
    jsr elec_do
    jsr upg_info
@n:
    ; the selected gun, next to its grade
    lda #120
    sta.b t0
    lda #54
    sta.b t1
    lda st_wep
    asl a
    clc
    adc #7
    jsr icon_wide
    jsl wait_frame
    bra @loop
@back:
    stz st_sayrow
    jsl fade_out
    rts

upg_info:
    rep #$30
    ; weapon name between arrows
    PRINT 1, 5, $2000, str_upg_lr
    lda st_wep
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(wep_n_ptrs >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #5
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    ; grade
    PRINT 2, 7, $2000, str_grade
    lda st_wep
    asl a
    tax
    lda sv_wlvl,x
    sta.b t9
    lda #9
    sta.b t0
    lda #7
    sta.b t1
    lda.b t9
    jsr st_num
    ; success chance / manual needed / max
    PRINT 2, 9, $2000, str_upg_blank
    lda st_wep
    jsr wep_unlocked
    bne @own
    PRINT 2, 9, $2400, str_upg_manual
    bra @cost
@own:
    PRINT 2, 9, $2000, str_chance
    lda.b t9
    cmp #5
    bcs @mx
    asl a
    tax
    lda.l elec_chance,x
    pha
    lda #11
    sta.b t0
    lda #9
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    lda #1
    sta.b t7
    pla
    jsl print_num
    lda #14
    sta.b t0
    lda #9
    sta.b t1
    lda #'%'|$2C00
    jsl put_tile
    rep #$30
    bra @cost
@mx:
    PRINT 11, 9, $2800, str_max
@cost:
    ; cost of the next grade: (grade+1)*2 MIL + grade CORE
    PRINT 2, 13, $2000, str_upg_costl
    lda.b t9
    inc a
    asl a
    pha
    lda #2
    sta.b t0
    lda #13
    sta.b t1
    pla
    jsr st_num
    lda.b t9
    pha
    lda #10
    sta.b t0
    lda #13
    sta.b t1
    pla
    jsr st_num
    ; salvage box
    ldy #0
@s:
    phy
    tya
    asl a
    tax
    lda sv_salv,x
    pha
    tya
    clc
    adc #3
    sta.b t1
    lda #28
    sta.b t0
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    lda #1
    sta.b t7
    pla
    jsl print_num
    rep #$30
    ply
    iny
    cpy #4
    bne @s
    rts

str_upg_title:  .db "WEAPON UPGRADE", 0
str_upg_weapon: .db "WEAPON", 0
str_upg_lr:     .db "<                 >", 0
str_upg_cost:   .db "NEXT GRADE COSTS", 0
str_upg_costl:  .db "   MIL     CORE", 0
str_upg_fail1:  .db "A FAILED UPGRADE", 0
str_upg_fail2:  .db "LOSES THE PARTS", 0
str_upg_help:   .db "<> CHANGE WEAPON", 0
str_upg_salv:   .db "SALVAGE", 0
str_upg_mil:    .db "MIL", 0
str_upg_tis:    .db "TISSUE", 0
str_upg_core:   .db "CORE", 0
str_upg_plan:   .db "PLANS", 0
str_upg_blank:  .db "                ", 0
str_upg_manual: .db "NEEDS A MANUAL", 0

; ------------------------------------------------------------------ PRIVATE ROOM: outfits (armour schemes / skins), trophy shelf, gun rack
fac_private:
    rep #$30
    stz lk_player
    lda sv_equip
    sta lk_sel
fac_private_re:
    rep #$30
    jsl scene_begin
    lda #1
    jsr room_pic
    jsr icons_load
    lda #$0015
    sta s_tm
    lda #26
    sta st_sayrow
    jsr room_fig
    sta rm_var
    PRINT 22, 1, $2C00, str_pr_title1
    PRINT 22, 2, $2C00, str_pr_title2
    PRINT 22, 6, $3000, str_pr_outfit
    PRINT 22, 18, $2000, str_pr_h1
    PRINT 22, 20, $2000, str_pr_h2
    PRINT 22, 22, $2000, str_pr_h3
    PRINT 22, 24, $2000, str_pr_h4
    jsr pr_counts
    jsr pr_info
    jsl scene_end
    jsl fade_in
@loop:
    rep #$30
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda lk_sel
    bne @l1
    lda #ARMOR_COUNT
@l1:
    dec a
    sta lk_sel
    jsr pr_move
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nr
    lda lk_sel
    inc a
    cmp #ARMOR_COUNT
    bcc @r1
    lda #0
@r1:
    sta lk_sel
    jsr pr_move
@nr:
    lda #(BTN_UP|BTN_DOWN)
    jsl pressed_any
    beq @np
    lda lk_player
    eor #1
    sta lk_player
    asl a
    tax
    lda sv_equip,x
    sta lk_sel
    jsr pr_move
@np:
    lda #BTN_A
    jsl pressed_any
    beq @na
    lda lk_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_cos
    bne @eq
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    bra @na
@eq:
    lda lk_player
    asl a
    tax
    lda lk_sel
    sta sv_equip,x
    jsl save_write
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
    jsr pr_info
    ; new look for player 1 -> the room shows it
    jsr room_fig
    cmp rm_var
    beq @na
    jsl fade_out
    jmp fac_private_re
@na:
    lda #BTN_B
    jsl pressed_any
    bne @back
    jsr pr_sprites
    jsl wait_frame
    jmp @loop
@back:
    stz st_sayrow
    jsl fade_out
    rts
pr_move:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
    jsr pr_info
    rts

pr_info:
    rep #$30
    PRINT 22, 4, $2000, str_pr_player
    lda lk_player
    inc a
    pha
    lda #31
    sta.b t0
    lda #4
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    pla
    jsl print_num
    rep #$30
    PRINT 22, 8, $2000, str_pr_blank
    lda lk_sel
    asl a
    tax
    lda.l armor_name_ptrs,x
    sta.b ptr0
    lda #(armor_name_ptrs >> 16)
    sta.b ptr0+2
    lda #22
    sta.b t0
    lda #8
    sta.b t1
    lda #$2C00
    sta.b t2
    lda lk_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_cos
    bne @u
    lda #$3000
    sta.b t2
@u:
    jsl print
    rep #$30
    ; status line
    lda lk_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_cos
    bne @un
    PRINT 22, 10, $2400, str_pr_locked
    lda lk_sel
    cmp #6
    bcc @x0
    PRINT 1, 26, $2400, str_pr_needsh
    rts
@x0:
    PRINT 1, 26, $2000, str_blank28
    rts
@un:
    lda lk_player
    asl a
    tax
    lda sv_equip,x
    cmp lk_sel
    bne @ne
    PRINT 22, 10, $2800, str_pr_worn
    bra @ft
@ne:
    PRINT 22, 10, $2000, str_pr_aeq
@ft:
    lda lk_sel
    cmp #6
    bne @f7
    PRINT 1, 26, $2C00, str_pr_grin
    rts
@f7:
    cmp #7
    bne @f8
    PRINT 1, 26, $2C00, str_pr_kira
    rts
@f8:
    PRINT 1, 26, $2000, str_blank28
    rts

; counts of what is on the shelf / rack
pr_counts:
    rep #$30
    PRINT 22, 13, $2000, str_pr_medals
    lda sv_medals
    and #$17
    jsr popcount
    pha
    lda #29
    sta.b t0
    lda #13
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    pla
    jsl print_num
    rep #$30
    PRINT 22, 15, $2000, str_pr_guns
    lda sv_wunlock
    ora #1
    and #$7F
    jsr popcount
    pha
    lda #29
    sta.b t0
    lda #15
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    pla
    jsl print_num
    rep #$30
    rts
popcount:
    ldx #0
@l:
    lsr a
    bcc @z
    inx
@z:
    cmp #0
    bne @l
    txa
    rts

; shelf (medals, cups, armour), gun rack, skateboard
pr_sprites:
    rep #$30
    stz rm_tmp              ; shelf slot
    ldy #0
@m:
    phy
    tyx
    lda.l pr_shelf_test,x
    jsr pr_have
    ply
    bcc @mn
    lda rm_tmp
    asl a
    asl a
    asl a
    asl a
    clc
    adc rm_tmp
    clc
    adc #43
    sta.b t0
    lda #36
    sta.b t1
    tya
    lsr a
    phy
    jsr icon_put
    ply
    inc rm_tmp
@mn:
    iny
    iny
    cpy #14
    bne @m
    ; gun rack: 2 columns x 4 rows, guns you own
    stz rm_tmp
    ldy #0
@g:
    phy
    tya
    lsr a
    tax
    lda.l bit_ch,x
    ply
    cpy #0
    beq @gh
    and sv_wunlock
    beq @gn
@gh:
    lda rm_tmp
    and #$0001
    beq @gc0
    lda #86
    bra @gc1
@gc0:
    lda #46
@gc1:
    sta.b t0
    lda rm_tmp
    lsr a
    sta rm_tmp2
    asl a
    asl a
    asl a
    asl a
    clc
    adc rm_tmp2             ; row*17
    clc
    adc #68
    sta.b t1
    tya
    clc
    adc #7
    phy
    jsr icon_wide
    ply
    inc rm_tmp
@gn:
    iny
    iny
    cpy #14
    bne @g
    ; THUG cheat: a skateboard by the arcade cabinet
    lda sv_cheat
    and #CHEAT_THUG
    beq @x
    lda #14
    sta.b t0
    lda #186
    sta.b t1
    lda #21
    jsr icon_wide
@x:
    rts
; A = test id -> carry set if earned
pr_have:
    asl a
    tax
    jmp (pr_have_tab,x)
pr_have_tab:
    .dw @vet, @fox, @team, @solid, @cup1, @cup2, @vest
@vet:
    lda #1
    bra @bit
@fox:
    lda #2
    bra @bit
@team:
    lda #4
    bra @bit
@solid:
    lda #$10
@bit:
    and sv_medals
    beq @no
    sec
    rts
@cup1:
    lda sv_done
    and #$00FF
    cmp #$00FF
    bne @no
    sec
    rts
@cup2:
    lda sv_rlwins
    beq @no
    sec
    rts
@vest:
    lda sv_armor
    beq @no
    sec
    rts
@no:
    clc
    rts
pr_shelf_test:
    .dw 0, 1, 2, 3, 4, 5, 6

str_pr_title1:  .db "PRIVATE", 0
str_pr_title2:  .db "ROOM", 0
str_pr_player:  .db "PLAYER", 0
str_pr_outfit:  .db "OUTFIT", 0
str_pr_blank:   .db "          ", 0
str_pr_locked:  .db "LOCKED    ", 0
str_pr_worn:    .db "EQUIPPED  ", 0
str_pr_aeq:     .db "A: EQUIP  ", 0
str_pr_medals:  .db "MEDALS", 0
str_pr_guns:    .db "GUNS", 0
str_pr_h1:      .db "<> OUTFIT", 0
str_pr_h2:      .db "UD PLAYER", 0
str_pr_h3:      .db "A  EQUIP", 0
str_pr_h4:      .db "B  LEAVE", 0
str_pr_needsh:  .db "SOLID HOUND MEDAL UNLOCKS IT", 0
str_pr_grin:    .db "DR. GRIN: LAUGHS, NO CALLOUT", 0
str_pr_kira:    .db "KIRA: OPERATOR, FEMALE VOICE", 0

; ------------------------------------------------------------------ CLASS CARD (Electronica): switch class, see each class's attributes
class_card:
    rep #$30
    lda sv_lastcls
    and #$0003
    sta cc_cls
    sta cc_orig
    jsr cc_draw
    jsl wait_frame
@loop:
    rep #$30
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda cc_cls
    dec a
    and #$0003
    sta cc_cls
    jsr cc_swap
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nr
    lda cc_cls
    inc a
    and #$0003
    sta cc_cls
    jsr cc_swap
@nr:
    lda #BTN_A
    jsl pressed_any
    beq @na
    lda cc_cls
    sta sv_lastcls
    asl a
    tax
    lda.l cls_tab_def,x      ; the class's signature weapon becomes the loadout default (if owned)
    sta sv_lastwep
    jsr wep_unlocked
    bne @own
    stz sv_lastwep
@own:
    jsl save_write
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    jsl fade_out
    rts
@na:
    lda #BTN_B
    jsl pressed_any
    beq @nb
    lda cc_orig
    sta sv_lastcls
    jsl fade_out
    rts
@nb:
    jsl wait_frame
    bra @loop

; preview: rebuild the backdrop with the newly selected class standing in it
cc_swap:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
    lda cc_cls
    sta sv_lastcls
    jsl fade_out
    sep #$20
    lda #$80
    sta $2100
    sta s_inidisp
    rep #$20
    lda #0
    jsr room_pic
    sep #$20
    stz s_inidisp
    rep #$20
    jsr cc_draw
    jsl fade_in
    rts

cc_draw:
    rep #$30
    lda #3
    sta.b t0
    lda #21
    sta.b t1
    jsl text_clear_rows
    rep #$30
    PRINT 2, 3, $3000, str_cc_class
    PRINT 1, 5, $2000, str_upg_lr
    lda cc_cls
    asl a
    tax
    lda.l cls_ptrs,x
    sta.b ptr0
    lda #(cls_ptrs >> 16)
    sta.b ptr0+2
    lda #3
    sta.b t0
    lda #5
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    ; role (two short lines, from the original game's class guide)
    lda cc_cls
    asl a
    asl a
    tax
    lda.l cc_role,x
    sta.b ptr0
    lda #(cc_role >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #7
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    lda cc_cls
    asl a
    asl a
    tax
    lda.l cc_role+2,x
    sta.b ptr0
    lda #(cc_role >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #8
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    ; attributes
    PRINT 2, 10, $3000, str_cc_hp
    PRINT 2, 11, $3000, str_cc_arm
    PRINT 2, 12, $3000, str_cc_off
    PRINT 2, 13, $3000, str_cc_def
    lda cc_cls
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab,x
    and #$00FF
    pha
    lda #10
    sta.b t0
    lda #10
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    stz.b t7
    pla
    jsl print_num
    rep #$30
    lda cc_cls
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+2,x
    and #$00FF
    pha
    lda #10
    sta.b t0
    lda #11
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    stz.b t7
    pla
    jsl print_num
    rep #$30
    lda #13
    sta.b t0
    lda #11
    sta.b t1
    lda #'%'|$2C00
    jsl put_tile
    rep #$30
    lda cc_cls
    asl a
    tax
    lda.l cc_offense,x
    ldy #12
    jsr cc_bar
    lda cc_cls
    asl a
    tax
    lda.l cc_defense,x
    ldy #13
    jsr cc_bar
    ; signature weapon + skills
    PRINT 2, 15, $3000, str_cc_wep
    lda cc_cls
    asl a
    tax
    lda.l cls_tab_def,x
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(wep_n_ptrs >> 16)
    sta.b ptr0+2
    lda #4
    sta.b t0
    lda #16
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    PRINT 2, 17, $3000, str_cc_r
    PRINT 2, 18, $3000, str_cc_x
    lda cc_cls
    asl a
    tax
    lda.l skill_ptrs,x
    sta.b ptr0
    lda #(skill_ptrs >> 16)
    sta.b ptr0+2
    lda #5
    sta.b t0
    lda #17
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    lda cc_cls
    asl a
    tax
    lda.l gadget_ptrs,x
    sta.b ptr0
    lda #(gadget_ptrs >> 16)
    sta.b ptr0+2
    lda #5
    sta.b t0
    lda #18
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    lda cc_cls
    cmp cc_orig
    bne @np
    PRINT 2, 20, $2800, str_cc_cur
@np:
    PRINT 2, 22, $2000, str_cc_help1
    PRINT 2, 23, $2000, str_cc_help2
    rts
; A = rating 1-5, Y = row: five blocks at col 10
cc_bar:
    sta cc_tmp
    sty.b t1
    ldy #0
@l:
    tya
    clc
    adc #10
    sta.b t0
    lda #'#'|$2400
    cpy cc_tmp
    bcc @p
    lda #'-'|$3000
@p:
    phy
    jsl put_tile
    rep #$30
    ply
    iny
    cpy #5
    bne @l
    rts
cls_tab_def:        ; signature weapons (original game): shield pistol, grenade launcher, minigun, sniper rifle
    .dw 5, 4, 3, 2
cc_offense:
    .dw 4, 3, 4, 5
cc_defense:
    .dw 5, 3, 3, 1
cc_role:
    .dw str_ccr0a, str_ccr0b, str_ccr1a, str_ccr1b, str_ccr2a, str_ccr2b, str_ccr3a, str_ccr3b
str_ccr0a:  .db "TANK: A WALL", 0
str_ccr0b:  .db "BETWEEN ALLIES", 0
str_ccr1a:  .db "SUPPLIES TEAM,", 0
str_ccr1b:  .db "SENTRY, SHIELDS", 0
str_ccr2a:  .db "ONE MAN ARMY:", 0
str_ccr2b:  .db "HEALS, SMOKES", 0
str_ccr3a:  .db "MOST DAMAGE,", 0
str_ccr3b:  .db "WEAKEST ARMOUR", 0
str_cc_class:   .db "CLASS", 0
str_cc_hp:      .db "HEALTH", 0
str_cc_arm:     .db "ARMOUR", 0
str_cc_off:     .db "OFFENSE", 0
str_cc_def:     .db "DEFENSE", 0
str_cc_wep:     .db "SIGNATURE WEAPON", 0
str_cc_r:       .db "R", 0
str_cc_x:       .db "X", 0
str_cc_cur:     .db "CURRENT CLASS", 0
str_cc_help1:   .db "<> CLASS  A: PICK", 0
str_cc_help2:   .db "B: KEEP CURRENT", 0

; ------------------------------------------------------------------ SETTINGS (title menu): cheats keyboard, language
LANG_KO = $0100             ; sv_cheat high byte: 1 = Korean text
settings_menu_l:
    jsr settings_menu
    rtl
settings_menu:
    rep #$30
@top:
    jsl scene_menu
    PRINT 2, 1, $2400, str_set_title
    PRINT 2, 24, $3000, str_set_help
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    PRINT 6, 8, $2000, str_set_cheats
    lda sv_cheat
    and #LANG_KO
    bne @ko
    PRINT 6, 10, $2000, str_set_lang_en
    bra @l2
@ko:
    PRINT 6, 10, $2000, str_set_lang_ko
@l2:
    PRINT 6, 12, $2000, str_set_back
    ; cursor rows 8,10,12
    ldy #0
@c:
    tya
    asl a
    clc
    adc #8
    sta.b t1
    lda #4
    sta.b t0
    lda #' '|$2000
    cpy sel
    bne @cp
    lda #'>'|$2C00
@cp:
    phy
    jsl put_tile
    rep #$30
    ply
    iny
    cpy #3
    bne @c
    lda #3
    sta tmp_b
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    beq @cheats
    cmp #1
    beq @lang
    bra @back
@lang:
    lda sv_cheat
    eor #LANG_KO
    sta sv_cheat
    jsl save_write
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
    jsl fade_out
    jmp @top                ; redraw in the new language
@cheats:
    jsl fade_out
    jsr cheat_keyboard
    jmp @top
@n:
    jsl wait_frame
    jmp @loop
@back:
    jsl fade_out
    rts

; on-screen keyboard: d-pad moves, A types, B deletes, START (or OK) enters
KB_COLS = 10
cheat_keyboard:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_kb_title
    PRINT 2, 4, $2000, str_kb_prompt
    PRINT 2, 22, $3000, str_kb_help
    jsl scene_end
    jsl fade_in
    stz kb_x
    stz kb_y
    stz kb_len
    stz kb_dirty
@loop:
    rep #$30
    jsr kb_draw
    ; move
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda kb_x
    bne @l1
    lda #KB_COLS
@l1:
    dec a
    sta kb_x
    jsr kb_snd
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nr
    lda kb_x
    inc a
    cmp #KB_COLS
    bcc @r1
    lda #0
@r1:
    sta kb_x
    jsr kb_snd
@nr:
    lda #BTN_UP
    jsl pressed_any
    beq @nu
    lda kb_y
    bne @u1
    lda #4
@u1:
    dec a
    sta kb_y
    jsr kb_snd
@nu:
    lda #BTN_DOWN
    jsl pressed_any
    beq @nd
    lda kb_y
    inc a
    cmp #4
    bcc @d1
    lda #0
@d1:
    sta kb_y
    jsr kb_snd
@nd:
    lda #BTN_B
    jsl pressed_any
    beq @nb
    lda kb_len              ; B with nothing typed leaves
    bne @bd
    jmp @quit
@bd:
    jsr kb_del
@nb:
    lda #BTN_START
    jsl pressed_any
    beq @ns
    jmp @enter
@ns:
    lda #BTN_A
    jsl pressed_any
    beq @na
    ; key under the cursor
    lda kb_y
    asl a
    asl a
    asl a
    clc
    adc kb_y
    adc kb_y                ; *10
    clc
    adc kb_x
    tax
    lda.l kb_keys,x
    and #$00FF
    cmp #1
    beq @del
    cmp #2
    beq @enter
    cmp #3
    beq @quit
    cmp #' '
    beq @na
    ldx kb_len
    cpx #8
    bcs @na
    sep #$20
    sta kb_buf,x
    rep #$20
    inc kb_len
    jsr kb_snd
    bra @na
@del:
    jsr kb_del
@na:
    jsl wait_frame
    jmp @loop
@quit:
    jsl fade_out
    rts
@enter:
    jsr cheat_try
    stz kb_len
    jsl wait_frame
    jmp @loop
kb_snd:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
    rts
kb_del:
    lda kb_len
    beq @x
    dec kb_len
    jsr kb_snd
@x:
    rts

kb_draw:
    rep #$30
    ; typed text: 8 slots
    ldy #0
@t:
    tya
    asl a
    clc
    adc #12
    sta.b t0
    lda #6
    sta.b t1
    lda #'_'|$3000
    cpy kb_len
    bcs @tp
    tyx
    lda kb_buf,x
    and #$00FF
    ora #$2C00
@tp:
    phy
    jsl put_tile
    rep #$30
    ply
    iny
    cpy #8
    bne @t
    ; key grid: rows 10,12,14,16 ; cols 6 + 2*x
    stz kb_i
@k:
    lda kb_i
    tax
    lda.l kb_keys,x
    and #$00FF
    sta kb_ch
    ; position
    lda kb_i
    ldx #0
@dv:
    cmp #KB_COLS
    bcc @dd
    sbc #KB_COLS
    inx
    bra @dv
@dd:
    sta kb_cx
    stx kb_cy
    asl a
    clc
    adc #6
    sta.b t0
    lda kb_cy
    asl a
    clc
    adc #10
    sta.b t1
    ; highlight
    lda #$2000
    sta kb_at
    lda kb_cx
    cmp kb_x
    bne @nh
    lda kb_cy
    cmp kb_y
    bne @nh
    lda #$2C00
    sta kb_at
@nh:
    lda kb_ch
    cmp #' '
    beq @kn
    cmp #4
    bcs @plain
    ; special keys print their label (DEL / OK / ESC) in red when not highlighted
    pha
    lda kb_at
    cmp #$2C00
    beq @sp1
    lda #$2400
    sta kb_at
@sp1:
    pla
    dec a
    asl a
    tax
    lda.l kb_lbl,x
    sta.b ptr0
    lda #(kb_lbl >> 16)
    sta.b ptr0+2
    lda kb_at
    sta.b t2
    jsl print
    rep #$30
    bra @kn
@plain:
    ora kb_at
    jsl put_tile
    rep #$30
@kn:
    inc kb_i
    lda kb_i
    cmp #40
    bcs @kx
    jmp @k
@kx:
    rts

kb_keys:
    .db "ABCDEFGHIJ"
    .db "KLMNOPQRST"
    .db "UVWXYZ0123"
    .db "456789", 1, ' ', 2, ' '
kb_lbl:
    .dw str_kb_del & $FFFF, str_kb_ok & $FFFF, str_kb_esc & $FFFF

; compare the typed password with the cheat list
cheat_try:
    rep #$30
    ldy #0
@c:
    tya
    asl a
    tax
    lda.l cheat_words,x
    beq @wrong
    sta.b ptr0
    lda #(cheat_words >> 16)
    sta.b ptr0+2
    ; length match + chars
    phy
    ldy #0
@m:
    lda.b [ptr0],y
    and #$00FF
    beq @end
    cpy kb_len
    bcs @no
    tyx
    sep #$20
    cmp kb_buf,x
    rep #$20
    bne @no
    iny
    bra @m
@end:
    cpy kb_len
    bne @no
    ply
    tya
    asl a
    tax
    jsr (cheat_fx,x)
    jsl save_write
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
    rts
@no:
    ply
    iny
    bra @c
@wrong:
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    rep #$30
    LDPTR ptr0, str_ch_wrong
    jmp cheat_say

cheat_words:
    .dw cw_pop & $FFFF, cw_gta & $FFFF, cw_god & $FFFF, cw_hdl & $FFFF, cw_thug & $FFFF, 0
cheat_fx:
    .dw ch_popcorn, ch_gta, ch_god, ch_hdl, ch_thug
cw_pop:  .db "POPCORN", 0
cw_gta:  .db "GTA", 0
cw_god:  .db "GOD", 0
cw_hdl:  .db "HDL", 0
cw_thug: .db "THUG", 0

cheat_say:  ; ptr0 = message, row 18
    lda #18
    sta.b t0
    lda #1
    sta.b t1
    jsl text_clear_rows
    rep #$30
    lda #2
    sta.b t0
    lda #18
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    rts

; POPCORN: best armour and the best gun
ch_popcorn:
    lda #3
    sta sv_alvl
    lda #4
    sta sv_armor
    lda sv_wunlock
    ora #$007F
    sta sv_wunlock
    lda sv_mk2
    ora #$0040
    sta sv_mk2
    lda #6
    sta sv_lastwep
    ldx #0
    lda #5
@w:
    sta sv_wlvl,x
    inx
    inx
    cpx #12
    bne @w
    LDPTR ptr0, str_ch_pop
    jmp cheat_say
; GTA: everything, as if every mission (campaign + covert ops) were done
ch_gta:
    lda #$0FFF
    sta sv_done
    lda #7
    sta sv_unlocked
    lda #$000F
    sta sv_covert
    lda #$001F
    sta sv_medals
    lda #$00FF
    sta sv_cos
    lda #$007F
    sta sv_wunlock
    sta sv_mk2
    lda #3
    sta sv_alvl
    lda #4
    sta sv_armor
    lda #1
    sta sv_ending
    lda sv_rlwins
    bne @rw
    inc sv_rlwins
@rw:
    lda #$FFFF
    sta sv_codex
    sta sv_codex+2
    ldx #0
@s:
    lda #99
    sta sv_salv,x
    inx
    inx
    cpx #8
    bne @s
    ldx #0
    lda #5
@w:
    sta sv_wlvl,x
    inx
    inx
    cpx #12
    bne @w
    LDPTR ptr0, str_ch_gta
    jmp cheat_say
ch_god:
    lda sv_cheat
    eor #CHEAT_GOD
    sta sv_cheat
    and #CHEAT_GOD
    bne @on
    LDPTR ptr0, str_ch_god0
    jmp cheat_say
@on:
    LDPTR ptr0, str_ch_god1
    jmp cheat_say
ch_hdl:
    lda sv_cheat
    eor #CHEAT_BLUE
    sta sv_cheat
    and #CHEAT_BLUE
    bne @on
    LDPTR ptr0, str_ch_hdl0
    jmp cheat_say
@on:
    LDPTR ptr0, str_ch_hdl1
    jmp cheat_say
ch_thug:
    lda sv_cheat
    eor #CHEAT_THUG
    sta sv_cheat
    and #CHEAT_THUG
    bne @on
    LDPTR ptr0, str_ch_thug0
    jmp cheat_say
@on:
    LDPTR ptr0, str_ch_thug1
    jmp cheat_say

; HDL: A = first colour of a 16-colour row -> recolour it in blues (PAL_BUF + PAL_BASE)
pal_blueify:
    rep #$30
    asl a
    tax
    ldy #15
    inx
    inx                     ; keep colour 0
@l:
    lda PAL_BASE,x
    and #$001F
    sta rm_tmp              ; r
    lda PAL_BASE,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$001F
    clc
    adc rm_tmp
    sta rm_tmp
    lda PAL_BASE,x
    xba
    lsr a
    lsr a
    and #$001F
    clc
    adc rm_tmp              ; r+g+b (0-93)
    sta rm_tmp2
    lsr a
    lsr a
    sta rm_tmp
    lda rm_tmp2
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc rm_tmp              ; ~sum*5/16 (0-29)
    adc #2
    cmp #32
    bcc @b
    lda #31
@b:
    sta rm_tmp              ; blue
    lsr a
    sta rm_tmp2
    lsr a
    lsr a
    clc
    adc rm_tmp2
    sta rm_tmp2             ; green = b*5/8
    lda rm_tmp
    lsr a
    lsr a                   ; red = b/4
    sta.b t9
    lda rm_tmp
    xba
    asl a
    asl a                   ; b << 10
    sta rm_tmp
    lda rm_tmp2
    asl a
    asl a
    asl a
    asl a
    asl a
    ora rm_tmp
    ora.b t9
    sta PAL_BASE,x
    sta PAL_BUF,x
    inx
    inx
    dey
    bne @l
    lda #1
    sta pal_dirty
    rts
pal_blueify_l:
    jsr pal_blueify
    rtl

str_set_title:   .db "SETTINGS", 0
str_set_help:    .db "A CHOOSE   B BACK", 0
str_set_cheats:  .db "CHEATS", 0
str_set_lang_en: .db "LANGUAGE: ENGLISH", 0
str_set_lang_ko: .db "LANGUAGE: KOREAN ", 0
str_set_back:    .db "BACK", 0
str_kb_title:    .db "CHEATS", 0
str_kb_prompt:   .db "ENTER A PASSWORD", 0
str_kb_help:     .db "A TYPE  B DEL/EXIT  START OK", 0
str_kb_del:      .db "DEL", 0
str_kb_ok:       .db "OK", 0
str_kb_esc:      .db "ESC", 0
str_ch_wrong:    .db "WRONG PASSWORD", 0
str_ch_pop:      .db "POPCORN: BEST ARMOUR + X9 RAILGUN", 0
str_ch_gta:      .db "GTA: EVERYTHING UNLOCKED!", 0
str_ch_god0:     .db "GOD MODE: OFF", 0
str_ch_god1:     .db "GOD MODE: ON - INVINCIBLE", 0
str_ch_hdl0:     .db "HDL: BLUE HOUND OFF", 0
str_ch_hdl1:     .db "HDL: BLUE HOUND ON", 0
str_ch_thug0:    .db "THUG: SKATEBOARD PUT AWAY", 0
str_ch_thug1:    .db "THUG: SKATEBOARD IN YOUR ROOM", 0
