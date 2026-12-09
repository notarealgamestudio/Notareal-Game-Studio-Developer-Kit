; ===================================================================== Outpost Zero stations (modelled on the original game's town)
; Operations (missions, squad, intel) | Shop | Production (Arkon) | Electronica (upgrades) | Fragmentation (Sant)
; Storage (Shaw) | Skill Trainer | Private Room | PvP Lobby

; st_open: A = station index. Draws backdrop, station name and the NPC's greeting.
st_open:
    rep #$30
    stz st_mrow
    sta st_cur
    jsl scene_menu
    lda st_cur
    asl a
    tax
    lda.l hub_names,x
    sta.b ptr0
    lda #(st_n0 >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #1
    sta.b t1
    lda #$2400
    sta.b t2
    jsl print
    lda st_cur
    asl a
    tax
    lda.l st_npc,x
    sta.b ptr0
    lda #2
    sta.b t0
    lda #3
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    stz st_msg
    rts
st_show:
    jsl scene_end
    jsl fade_in
    stz.b sel
    rts
; st_say: A = message string (low word, text bank) on row 22
st_say:
    pha
    lda st_sayrow           ; screens with a footer bar print there
    bne @r
    lda #22
@r:
    sta rm_tmp2
    sta.b t0
    lda #1
    sta.b t1
    jsl text_clear_rows
    pla
    sta.b ptr0
    lda #(st_n0 >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda rm_tmp2
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rts
; generic options menu: ptr1 = option table, tmp_b = count, rows from 12
st_menu_draw:
    lda st_mrow
    bne @r
    lda #12
@r:
    sta tmp_a
    jsl menu_draw
    rts
st_menu_step:   ; returns A = 1 accept / 2 back / 0
    lda st_mrow
    bne @r
    lda #12
@r:
    sta tmp_a
    jsl menu_cursor
    jsl menu_input
    rts
; salvage inventory rows 5-6
draw_salvage:
    PRINT 2, 5, $2000, str_salvage_names
    ldy #0
@s:
    phy
    tya
    asl a
    tax
    lda sv_salv,x
    pha
    tya
    asl a
    asl a
    asl a
    clc
    adc #3
    sta.b t0
    lda #6
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    lda #1
    sta.b t7
    pla
    jsl print_num
    ply
    iny
    cpy #4
    bne @s
    rts
; spend: t4 = MIL, t5 = TISSUE, t6 = CORES, t8 = PLANS -> carry set if affordable (and deducted)
spend:
    lda sv_salv
    cmp.b t4
    bcc @no
    lda sv_salv+2
    cmp.b t5
    bcc @no
    lda sv_salv+4
    cmp.b t6
    bcc @no
    lda sv_salv+6
    cmp.b t8
    bcc @no
    lda sv_salv
    sec
    sbc.b t4
    sta sv_salv
    lda sv_salv+2
    sec
    sbc.b t5
    sta sv_salv+2
    lda sv_salv+4
    sec
    sbc.b t6
    sta sv_salv+4
    lda sv_salv+6
    sec
    sbc.b t8
    sta sv_salv+6
    sec
    rts
@no:
    lda #(str_no_mats & $FFFF)
    jsr st_say
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    clc
    rts
st_ok_sfx:
    lda #SFX_RELOAD
    ldx #0
    jsl sfx_play
    jsl save_write
    rts
; weapon selector shown on row 8 (st_wep, < > to change)
st_weapon_line:
    PRINT 2, 7, $2000, str_ref_weapon
    lda st_wep
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(wep_n_ptrs >> 16)
    sta.b ptr0+2
    lda #11
    sta.b t0
    lda #7
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rts
st_weapon_input:    ; returns A nonzero if changed
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda st_wep
    bne @l
    lda #6
@l:
    dec a
    sta st_wep
    bra @ch
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @no
    lda st_wep
    inc a
    cmp #6
    bcc @r
    lda #0
@r:
    sta st_wep
@ch:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    lda #1
    rts
@no:
    lda #0
    rts
st_num:     ; A value, t0 col, t1 row (2 digits, amber)
    pha
    lda #$2C00
    sta.b t2
    lda #2
    sta.b t3
    lda #1
    sta.b t7
    pla
    jsl print_num
    rts

; ------------------------------------------------------------------ OPERATIONS: mission board, squad chatter, intel
fac_ops:
    rep #$30
    lda #0
    jsr st_open
    LDPTR ptr1, ops_opts
    lda #4
    sta tmp_b
    jsr st_menu_draw
    jsr st_show
@loop:
    rep #$30
    lda #4
    sta tmp_b
    jsr st_menu_step
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #3
    beq @back
    pha
    jsl fade_out
    pla
    cmp #0
    bne @o1
    jsr fac_command
    rep #$30
    lda.b game_state
    cmp #ST_HUB
    beq @again
    rts
@o1:
    cmp #1
    bne @o2
    jsr fac_mess
    bra @again
@o2:
    jsr fac_medlab
@again:
    jmp fac_ops
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts

; ------------------------------------------------------------------ SHOP: manuals, grenade pouches, selling
fac_shop:
    ; GENERAL STORE (weapon & armor): buy guns as the campaign unlocks them, MK2 stock with the Teamwork medal,
    ; body armour sets, and locker sharing so squadmates use your guns, upgrades and armour.
    rep #$30
    jsl scene_begin
    stz ko_on               ; (Korean: the store stays in English, see README)
    UPLOAD $0000, store_chr, store_chr_SIZE
    UPLOAD VRAM_BG1MAP, store_map, 2048
    PALLOAD 32, store_pal, 96
    lda #$0015
    sta s_tm
    lda shop_w
    bne @w0
    lda #1
    sta shop_w
@w0:
    LDPTR ptr1, shop2_opts
    lda #21
    sta tmp_a
    lda #7
    sta tmp_b
    jsl menu_draw
    jsr shop2_info
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    lda #21
    sta tmp_a
    lda #7
    sta tmp_b
    jsl menu_cursor
    ; weapon row: LEFT / RIGHT browse the rack
    lda.b sel
    bne @nb
    lda.b joyn
    and #BTN_LEFT|BTN_RIGHT
    beq @nb
    and #BTN_RIGHT
    beq @lft
    jsr shop2_next
    bra @upd
@lft:
    jsr shop2_prev
@upd:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
    jsr shop2_info
@nb:
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #6
    beq @back
    jsr shop2_act
    jsr shop2_info
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
shop2_next:
    lda shop_w
@a:
    inc a
    cmp #7
    bcc @b
    lda #1
@b:
    cmp #5                  ; pistol is not sold
    beq @a
    sta shop_w
    rts
shop2_prev:
    lda shop_w
@a:
    dec a
    bne @b
    lda #6
@b:
    cmp #5
    beq @a
    sta shop_w
    rts
; required campaign mission (done bit) per weapon; $FF = medal reward only
shop2_req:
    .dw 0, 0, 1, 3, 5, 0, $FF
shop2_info:
    rep #$30
    ; salvage (rows 19-20)
    PRINT 2, 19, $2000, str_salvage_names
    ldy #0
@s:
    phy
    tya
    asl a
    tax
    lda sv_salv,x
    pha
    tya
    asl a
    asl a
    asl a
    clc
    adc #3
    sta.b t0
    lda #20
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    lda #1
    sta.b t7
    pla
    jsl print_num
    ply
    iny
    cpy #4
    bne @s
    ; weapon name + status
    PRINT 15, 21, $2000, str_blank16
    lda shop_w
    asl a
    tax
    lda.l wep_s_ptrs,x
    sta.b ptr0
    lda #(wep_s_ptrs >> 16)
    sta.b ptr0+2
    lda #15
    sta.b t0
    lda #21
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    jsr shop2_owned
    beq @nown
    lda shop_w
    asl a
    tax
    lda.l bit_ch,x
    and sv_mk2
    beq @own
    PRINT 18, 21, $2800, str_sh_mk2
    bra @w2
@own:
    PRINT 18, 21, $2800, str_sh_owned
    bra @w2
@nown:
    jsr shop2_avail
    bcs @avl
    PRINT 18, 21, $3000, str_sh_locked
    bra @w2
@avl:
    PRINT 18, 21, $2000, str_sh_price
    lda shop_w
    asl a
    clc
    adc #4
    sta.b t4
    lda #24
    sta.b t0
    lda #21
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    lda.b t4
    jsl print_num
@w2:
    ; armour sets + sharing
    lda #24
    sta.b t0
    lda #23
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    lda sv_armor
    jsl print_num
    lda sv_share
    beq @off
    PRINT 22, 24, $2800, str_sh_on
    bra @x
@off:
    PRINT 22, 24, $3000, str_sh_off
@x:
    rts
shop2_owned:    ; Z clear if shop_w unlocked
    lda shop_w
    asl a
    tax
    lda.l bit_ch,x
    and sv_wunlock
    rts
shop2_avail:    ; carry set if the campaign has reached it
    lda shop_w
    asl a
    tax
    lda.l shop2_req,x
    cmp #$FF
    beq @no
    asl a
    tax
    lda.l bit_ch,x
    and sv_done
    beq @no
    sec
    rts
@no:
    clc
    rts
shop2_act:
    stz.b t4
    stz.b t5
    stz.b t6
    stz.b t8
    lda.b sel
    bne @a1
    ; buy weapon
    jsr shop2_owned
    bne @have
    jsr shop2_avail
    bcc @lock
    lda shop_w
    asl a
    clc
    adc #4
    sta.b t4
    lda shop_w
    sta.b t5
    jsr spend
    bcc @x
    lda shop_w
    asl a
    tax
    lda.l bit_ch,x
    ora sv_wunlock
    sta sv_wunlock
    lda #(str_sh_bought & $FFFF)
    jmp @ok
@have:
    lda #(str_sh_have & $FFFF)
    jsr shop2_say
    rts
@lock:
    lda #(str_sh_needm & $FFFF)
    jsr shop2_say
    rts
@a1:
    cmp #1
    bne @a2
    ; MK2 upgrade (Teamwork Leadership medal)
    lda sv_medals
    and #4
    bne @m1
    lda #(str_sh_needt & $FFFF)
    jsr shop2_say
    rts
@m1:
    jsr shop2_owned
    beq @lock2
    lda shop_w
    asl a
    tax
    lda.l bit_ch,x
    and sv_mk2
    bne @have
    lda #8
    sta.b t4
    lda #4
    sta.b t5
    lda #2
    sta.b t6
    jsr spend
    bcc @x
    lda shop_w
    asl a
    tax
    lda.l bit_ch,x
    ora sv_mk2
    sta sv_mk2
    lda #(str_sh_mk2ok & $FFFF)
    bra @ok
@lock2:
    lda #(str_sh_buyfirst & $FFFF)
    jsr shop2_say
    rts
@a2:
    cmp #2
    bne @a3
    lda sv_armor
    bne @ar
    lda #(str_sh_noarm & $FFFF)
    jsr shop2_say
    rts
@ar:
    lda #(str_sh_arm & $FFFF)
    jsr shop2_say
    rts
@a3:
    cmp #3
    bne @a4
    lda sv_share
    eor #1
    sta sv_share
    lda #(str_sh_shared & $FFFF)
    bra @ok
@a4:
    cmp #4
    bne @a5
    lda #6
    sta.b t4
    jsr spend
    bcc @x
    inc sv_salv+6
    lda #(str_bought_manual & $FFFF)
    bra @ok
@a5:
    lda sv_grencap
    cmp #2
    bcs @max
    lda #5
    sta.b t4
    lda #2
    sta.b t5
    jsr spend
    bcc @x
    inc sv_grencap
    lda #(str_bought_pouch & $FFFF)
@ok:
    jsr shop2_say
    jsr st_ok_sfx
    jsl save_write
@x:
    rts
@max:
    lda #(str_maxed & $FFFF)
    jsr shop2_say
    rts
shop2_say:      ; message on rows 0-1 (above the sign)
    pha
    lda #0
    sta.b t0
    lda #2
    sta.b t1
    jsl text_clear_rows
    pla
    sta.b ptr0
    lda #(st_n0 >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #0
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rts

; ------------------------------------------------------------------ PRODUCTION ([AAC] Maintenance Man Arkon): crafting + armor modification
fac_production:
    rep #$30
    lda #2
    jsr st_open
    lda #13
    sta st_mrow
    LDPTR ptr1, prod_opts
    lda #3
    sta tmp_b
    jsr st_menu_draw
    jsr prod_info
    jsr st_show
@loop:
    rep #$30
    jsr st_weapon_input
    beq @nw
    jsr prod_info
@nw:
    lda #3
    sta tmp_b
    jsr st_menu_step
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #2
    beq @back
    jsr prod_do
    jsr prod_info
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
prod_info:
    jsr draw_salvage
    jsr st_weapon_line
    lda #9
    sta.b t0
    lda #4
    sta.b t1
    jsl text_clear_rows
    lda st_wep
    jsr wep_unlocked
    bne @have
    PRINT 4, 9, $2400, str_need_manual
    bra @arm
@have:
    PRINT 4, 9, $2800, str_owned
@arm:
    PRINT 4, 11, $2000, str_armor_lvl
    lda #12
    sta.b t0
    lda #11
    sta.b t1
    lda sv_alvl
    jsr st_num
    PRINT 2, 19, $2000, str_prod_costs
    rts
prod_do:
    stz.b t4
    stz.b t5
    stz.b t6
    stz.b t8
    lda.b sel
    bne @arm
    lda st_wep
    jsr wep_unlocked
    bne @own
    lda #4
    sta.b t4
    lda #1
    sta.b t8
    jsr spend
    bcc @x
    lda st_wep
    asl a
    tax
    lda.l bit_ch,x
    ora sv_wunlock
    sta sv_wunlock
    lda #(str_crafted & $FFFF)
    jsr st_say
    jsr st_ok_sfx
@x:
    rts
@own:
    lda #(str_owned_already & $FFFF)
    jsr st_say
    rts
@arm:
    lda sv_alvl
    cmp #3
    bcs @max
    inc a
    sta.b t5
    asl a
    adc.b t5                ; tissue = (lvl+1)*3
    sta.b t5
    lda #2
    sta.b t6
    jsr spend
    bcc @x
    inc sv_alvl
    lda #(str_armor_done & $FFFF)
    jsr st_say
    jsr st_ok_sfx
    rts
@max:
    lda #(str_maxed & $FFFF)
    jsr st_say
    rts

; ------------------------------------------------------------------ ELECTRONICA: weapon upgrades with a success chance (falls with grade)
fac_electronica_old:
    rep #$30
    lda #3
    jsr st_open
    LDPTR ptr1, elec_opts
    lda #2
    sta tmp_b
    jsr st_menu_draw
    jsr elec_info
    jsr st_show
@loop:
    rep #$30
    jsr st_weapon_input
    beq @nw
    jsr elec_info
@nw:
    lda #2
    sta tmp_b
    jsr st_menu_step
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #1
    beq @back
    jsr elec_do
    jsr elec_info
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
elec_info:
    jsr draw_salvage
    jsr st_weapon_line
    PRINT 2, 9, $2000, str_grade
    lda st_wep
    asl a
    tax
    lda sv_wlvl,x
    sta.b t9
    lda #10
    sta.b t0
    lda #9
    sta.b t1
    lda.b t9
    jsr st_num
    PRINT 14, 9, $2000, str_chance
    lda.b t9
    cmp #5
    bcs @mx
    asl a
    tax
    lda.l elec_chance,x
    pha
    lda #22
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
    lda #25
    sta.b t0
    lda #'%'|$2C00
    jsl put_tile
    bra @c
@mx:
    PRINT 22, 9, $2800, str_max
@c:
    PRINT 2, 18, $2000, str_elec_costs
    rts
elec_chance:
    .dw 100, 80, 60, 45, 30
elec_do:
    lda st_wep
    jsr wep_unlocked
    bne @own
    lda #(str_need_manual & $FFFF)
    jsr st_say
    rts
@own:
    lda st_wep
    asl a
    tax
    lda sv_wlvl,x
    cmp #5
    bcc @ok
    lda #(str_maxed & $FFFF)
    jsr st_say
    rts
@ok:
    sta.b t9
    inc a
    asl a
    sta.b t4                ; MIL = (lvl+1)*2
    lda.b t9
    sta.b t6                ; CORES = lvl
    stz.b t5
    stz.b t8
    jsr spend
    bcc @x
    ; roll
    jsl rand
    and #$007F
    cmp #100
    bcc @r
    sbc #28
@r:
    sta.b t5
    lda.b t9
    asl a
    tax
    lda.l elec_chance,x
    cmp.b t5
    bcc @fail
    beq @fail
    lda st_wep
    asl a
    tax
    inc sv_wlvl,x
    lda #(str_up_ok & $FFFF)
    jsr st_say
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    jsl save_write
    rts
@fail:
    lda #(str_up_fail & $FFFF)
    jsr st_say
    lda #SFX_EXPLODE
    ldx #0
    jsl sfx_play
    jsl save_write
@x:
    rts

; ------------------------------------------------------------------ FRAGMENTATION (Sant): break items down into materials
fac_fragment:
    rep #$30
    lda #4
    jsr st_open
    LDPTR ptr1, frag_opts
    lda #3
    sta tmp_b
    jsr st_menu_draw
    jsr draw_salvage
    PRINT 2, 18, $2000, str_frag_costs
    jsr st_show
@loop:
    rep #$30
    lda #3
    sta tmp_b
    jsr st_menu_step
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #2
    beq @back
    jsr frag_do
    jsr draw_salvage
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
frag_do:
    stz.b t4
    stz.b t5
    stz.b t6
    stz.b t8
    lda.b sel
    bne @f1
    lda #3
    sta.b t5
    jsr spend
    bcc @x
    inc sv_salv+4
    lda #(str_frag1 & $FFFF)
    bra @ok
@f1:
    lda #4
    sta.b t4
    jsr spend
    bcc @x
    inc sv_salv+2
    jsl rand
    and #$0003
    bne @nb
    inc sv_salv+4           ; lucky core
@nb:
    lda #(str_frag2 & $FFFF)
@ok:
    jsr st_say
    jsr st_ok_sfx
@x:
    rts

; ------------------------------------------------------------------ STORAGE ([Storage] Shaw): inventory overview + save
fac_storage:
    rep #$30
    lda #5
    jsr st_open
    jsr draw_salvage
    ; weapons with grades
    ldy #0
@w:
    phy
    tya
    asl a
    tax
    lda.l bit_ch,x
    and sv_wunlock
    beq @lk
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(wep_n_ptrs >> 16)
    sta.b ptr0+2
    lda #$2000
    bra @pw
@lk:
    lda #(str_unknown & $FFFF)
    sta.b ptr0
    lda #(str_unknown >> 16)
    sta.b ptr0+2
    lda #$3000
@pw:
    sta.b t2
    lda #4
    sta.b t0
    lda.b 1,s
    clc
    adc #8
    sta.b t1
    jsl print_en
    lda.b 1,s
    asl a
    tax
    lda sv_wlvl,x
    pha
    lda #22
    sta.b t0
    lda #'+'|$2C00
    jsl put_tile
    lda #23
    sta.b t0
    pla
    jsr st_num
    ply
    iny
    cpy #6
    bne @w
    PRINT 4, 15, $2000, str_storage_more
    lda #22
    sta.b t0
    lda #15
    sta.b t1
    lda sv_alvl
    jsr st_num
    lda #22
    sta.b t0
    lda #16
    sta.b t1
    lda sv_grencap
    clc
    adc #3
    jsr st_num
    lda #22
    sta.b t0
    lda #17
    sta.b t1
    lda sv_kills
    jsr st_num
    LDPTR ptr1, stor_opts
    lda #2
    sta tmp_b
    lda #19
    sta tmp_a
    jsl menu_draw
    jsr st_show
@loop:
    rep #$30
    lda #19
    sta tmp_a
    lda #2
    sta tmp_b
    jsl menu_cursor
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    bne @back
    jsl save_write
    lda #(str_saved & $FFFF)
    jsr st_say
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts

; ------------------------------------------------------------------ SKILL TRAINER: class skills and gun skills are separate
; skill points: every 40 class XP across all classes = 1 SP
sp_free:
    lda sv_xp
    clc
    adc sv_xp+2
    adc sv_xp+4
    adc sv_xp+6
    ldx #40
    jsl div16
    sec
    sbc sv_sp
    bpl @p
    lda #0
@p:
    rts
fac_trainer:
    rep #$30
    lda #6
    jsr st_open
    LDPTR ptr1, train_opts
    lda #3
    sta tmp_b
    jsr st_menu_draw
    jsr train_info
    jsr st_show
@loop:
    rep #$30
    lda #3
    sta tmp_b
    jsr st_menu_step
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #2
    beq @back
    jsr train_do
    jsr train_info
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
train_info:
    PRINT 2, 5, $2000, str_sp
    jsr sp_free
    pha
    lda #18
    sta.b t0
    lda #5
    sta.b t1
    pla
    jsr st_num
    ; class skill of the last-used class
    PRINT 2, 7, $2000, str_cls_skill
    lda sv_lastcls
    and #$0003
    asl a
    tax
    lda.l skill_ptrs,x
    sta.b ptr0
    lda #(skill_ptrs >> 16)
    sta.b ptr0+2
    lda #15
    sta.b t0
    lda #7
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda sv_lastcls
    and #$0003
    asl a
    tax
    lda sv_skill,x
    pha
    lda #24
    sta.b t0
    lda #7
    sta.b t1
    pla
    jsr st_num
    ; gun skill of the selected primary
    PRINT 2, 9, $2000, str_gun_skill
    lda sv_lastwep
    asl a
    tax
    lda.l wep_s_ptrs,x
    sta.b ptr0
    lda #(wep_s_ptrs >> 16)
    sta.b ptr0+2
    lda #15
    sta.b t0
    lda #9
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda sv_lastwep
    asl a
    tax
    lda sv_gun,x
    pha
    lda #24
    sta.b t0
    lda #9
    sta.b t1
    pla
    jsr st_num
    PRINT 2, 18, $2000, str_train_help
    rts
train_do:
    lda.b sel
    bne @gun
    lda sv_lastcls
    and #$0003
    asl a
    tax
    bra @rank
@gun:
    lda sv_lastwep
    asl a
    clc
    adc #(sv_gun - sv_skill)
    tax
@rank:
    lda sv_skill,x
    cmp #3
    bcs @max
    inc a
    sta.b t9                ; cost = new rank
    phx
    jsr sp_free
    plx
    cmp.b t9
    bcc @nosp
    lda sv_sp
    clc
    adc.b t9
    sta sv_sp
    inc sv_skill,x
    lda #(str_trained & $FFFF)
    jsr st_say
    jsr st_ok_sfx
    rts
@nosp:
    lda #(str_no_sp & $FFFF)
    jsr st_say
    rts
@max:
    lda #(str_maxed & $FFFF)
    jsr st_say
    rts

; ------------------------------------------------------------------ PRIVATE ROOM (appearance / trophies) and PVP LOBBY
fac_private_old:
    jsr fac_locker
    rts
fac_pvp:
    rep #$30
    lda #1
    sta rl_from_hub
    lda #ST_RELOADED
    sta.b game_state
    rts
