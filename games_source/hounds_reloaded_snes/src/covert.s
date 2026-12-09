; ===================================================================== COVERT OPS: stealth extraction missions (unlocked after the campaign)
; Alien sentries patrol hallway routes and see in a cone ahead (line of sight tested on the collision grid).
; Being seen fills the detection meter; full = spotted = mission failed. Gunshots are loud.
; Hide inside closets (A), sneak up behind a sentry for a silent takedown (B), reach the 3 survivors, then extract.

COV_SPEED = 9           ; patrol speed (12.4 px / frame)

; ------------------------------------------------------------------ level setup (from m3_level_setup)
cov_setup:
    rep #$30
    stz cov_det
    stz cov_resc
    stz cov_noise
    stz cov_rr
    stz cov_hudt
    stz cov_seen
    ldx #0
@h:
    stz s_hidden,x
    inx
    inx
    cpx #8
    bne @h
    ; survivors: the first three hide spots are the office centres
    ldy #0
@sv:
    tya
    asl a
    clc
    adc m3_info
    tax
    lda.l m3_lvl_info+LI_HIDE,x
    sta surv_x,y
    lda.l m3_lvl_info+LI_HIDE+2,x
    sta surv_y,y
    lda #0
    sta surv_st,y
    iny
    iny
    cpy #6
    bne @sv
    ; survivor palette replaces the infected row (no infected indoors)
    lda #(pal_surv3d & $FFFF)
    sta.b ptr0
    lda #(pal_surv3d >> 16)
    sta.b ptr0+2
    lda #128
    sta.b t0
    lda #16
    sta.b t1
    jsl pal_load
    ; sentries along their patrol routes
    lda m3_room
    sec
    sbc #12
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                   ; *64 bytes per level
    sta m3_tmp2
    stz m3_q
@g:
    lda m3_q
    asl a
    asl a
    asl a
    clc
    adc m3_tmp2
    tax
    lda.l m3_patrols+6,x    ; length
    beq @gn
    lda m3_q
    and #$0001
    bne @liz
    lda #10                 ; guard
    bra @sp
@liz:
    lda #9                  ; hunter (lizard)
@sp:
    jsl spawn_enemy
    rep #$30
    bcs @gd
    lda m3_q
    asl a
    asl a
    asl a
    clc
    adc m3_tmp2
    tay                     ; Y = patrol record offset
    ldx new_ent
    lda #2
    sta e_hide,x
    phx
    tyx
    lda.l m3_patrols,x
    sta m3_tmp
    lda.l m3_patrols+2,x
    sta m3_v
    lda.l m3_patrols+4,x
    sta m3_l
    lda.l m3_patrols+6,x
    plx
    asl a
    asl a
    asl a
    asl a
    sta.l PAT_LEN,x
    lda m3_l
    sta.l PAT_AX,x
    lda m3_tmp
    asl a
    asl a
    asl a
    asl a
    sta.l PAT_OX,x
    sta e_x,x
    lda m3_v
    asl a
    asl a
    asl a
    asl a
    sta.l PAT_OY,x
    sta e_y,x
    lda #0
    sta.l PAT_POS,x
    sta.l PAT_WAIT,x
    sta.l PAT_SEEN,x
    lda #1
    sta.l PAT_DIR,x
@gn:
    inc m3_q
    lda m3_q
    cmp #8
    bcc @g
@gd:
    ; extraction opens only once every survivor is out
    stz door_open
    ; the cell key (hide spot 3) and the warden standing guard over it (level boss spot)
    stz cov_key
    stz cov_hint
    lda #$FFFF
    sta cov_ward
    lda m3_info
    clc
    adc #12
    tax
    lda.l m3_lvl_info+LI_HIDE,x
    sta cov_kx
    lda.l m3_lvl_info+LI_HIDE+2,x
    sta cov_ky
    lda #10
    jsl spawn_enemy
    rep #$30
    bcs @nw
    ldx new_ent
    stx cov_ward
    lda #2
    sta e_hide,x
    lda #30000
    sta e_hp,x
    sta e_hpmax,x
    phx
    ldx m3_info
    lda.l m3_lvl_info+LI_BOSS,x
    asl a
    asl a
    asl a
    asl a
    sta m3_tmp
    lda.l m3_lvl_info+LI_BOSS+2,x
    asl a
    asl a
    asl a
    asl a
    plx
    sta e_y,x
    sta.l PAT_OY,x
    lda m3_tmp
    sta e_x,x
    sta.l PAT_OX,x
    lda #0
    sta.l PAT_LEN,x         ; stands still, turning to look around
    sta.l PAT_AX,x
    sta.l PAT_POS,x
    sta.l PAT_SEEN,x
    lda #40
    sta.l PAT_WAIT,x
    lda #1
    sta.l PAT_DIR,x
@nw:
    rts

; ------------------------------------------------------------------ patrol movement (from m3_wake_l when e_hide = 2); carry set
cov_patrol:
    lda.l PAT_WAIT,x
    beq @mv
    dec a
    sta.l PAT_WAIT,x
    stz e_vx,x
    stz e_vy,x
    sec
    rtl
@mv:
    lda.l PAT_DIR,x
    bmi @back
    lda.l PAT_POS,x
    clc
    adc #COV_SPEED
    cmp.l PAT_LEN,x
    bcc @set
    lda.l PAT_LEN,x
    pha
    lda #$FFFF
    sta.l PAT_DIR,x
    lda #70                 ; look around at the end of the route
    cpx cov_ward
    bne @lw
    lda #95
@lw:
    sta.l PAT_WAIT,x
    pla
    bra @set
@back:
    lda.l PAT_POS,x
    sec
    sbc #COV_SPEED
    bpl @set
    lda #1
    sta.l PAT_DIR,x
    lda #70
    sta.l PAT_WAIT,x
    cpx cov_ward
    bne @nt
    lda.l PAT_AX,x          ; the warden: next quarter turn
    eor #1
    sta.l PAT_AX,x
    lda #95
    sta.l PAT_WAIT,x
@nt:
    lda #0
@set:
    sta.l PAT_POS,x
    sta m3_tmp
    lda.l PAT_AX,x
    bne @ay
    lda.l PAT_OX,x
    clc
    adc m3_tmp
    sta e_x,x
    lda.l PAT_OY,x
    sta e_y,x
    lda.l PAT_DIR,x
    bmi @nx
    lda #COV_SPEED
    bra @sx
@nx:
    lda #$FFF7
@sx:
    sta e_vx,x
    stz e_vy,x
    sec
    rtl
@ay:
    lda.l PAT_OY,x
    clc
    adc m3_tmp
    sta e_y,x
    lda.l PAT_OX,x
    sta e_x,x
    lda.l PAT_DIR,x
    bmi @ny
    lda #COV_SPEED
    bra @sy
@ny:
    lda #$FFF7
@sy:
    sta e_vy,x
    stz e_vx,x
    sec
    rtl

; ------------------------------------------------------------------ per frame (from the 3D prepass)
cov_frame:
    lda m3_stealth
    bne @on
    rts
@on:
    lda mission_over
    beq @go
    rts
@go:
    lda cov_hint
    beq @h0
    dec cov_hint
@h0:
    jsr cov_rescue
    jsr cov_noise_check
    ; vision: two sentries per frame
    lda #2
    sta m3_q
@vl:
    lda cov_rr
    clc
    adc #2
    cmp #MAXE*2
    bcc @w
    lda #E_FIRST
@w:
    sta cov_rr
    tax
    lda e_type,x
    cmp #ET_ENEMY
    bne @vn
    lda e_hide,x
    cmp #2
    bne @vn
    jsr cov_vision
@vn:
    dec m3_q
    bne @vl
    ; meter decays slowly while nobody is seen
    lda.b frame
    and #$0007
    bne @nd
    lda cov_seen
    bne @sn
    lda cov_det
    beq @nd
    dec cov_det
    bra @nd
@sn:
    stz cov_seen
@nd:
    lda cov_det
    cmp #100
    bcc @hud
    ; spotted!
    lda #2
    sta mission_over
    lda #SFX_ALARM
    ldx #0
    jsl sfx_play
    rep #$30
    LDPTR ptr0, str_cov_spotted
    lda #4
    sta.b t0
    lda radio_row
    sta.b t1
    lda #$2400
    sta.b t2
    jsl print
    rep #$30
@hud:
    jmp cov_hud

; X = sentry: can it see a human soldier?
cov_vision:
    ldy #0
@l:
    sty m3_tmp
    lda e_type,y
    cmp #ET_SOLDIER
    beq @c0
    jmp @n
@c0:
    lda s_ctrl,y
    cmp #4
    bcc @c1
    jmp @n
@c1:
    lda s_hidden,y
    beq @c2
    cmp #2
    beq @cbx
    jmp @n                  ; in a closet
@cbx:
    lda e_vx,y              ; under the box: a box that stands still is just a box
    ora e_vy,y
    bne @c2
    jmp @n
@c2:
    ; dx, dy in px (signed)
    lda e_x,y
    sec
    sbc e_x,x
    jsr cov_sar4
    sta m3_rx
    lda e_y,y
    sec
    sbc e_y,x
    jsr cov_sar4
    sta m3_ry
    ; forward / lateral relative to the patrol direction
    lda.l PAT_AX,x
    bne @vy
    lda m3_rx
    sta m3_d
    lda m3_ry
    bra @lat
@vy:
    lda m3_ry
    sta m3_d
    lda m3_rx
@lat:
    bpl @lp
    eor #$FFFF
    inc a
@lp:
    sta m3_al
    lda.l PAT_DIR,x
    bpl @fp
    lda m3_d
    eor #$FFFF
    inc a
    sta m3_d
@fp:
    lda m3_d
    bmi @n
    cmp #8
    bcc @close
    cmp #140
    bcs @n
    ; cone: lateral*5 < forward*4  (about +-38 degrees)
    lda m3_al
    asl a
    asl a
    clc
    adc m3_al
    sta m3_l
    lda m3_d
    asl a
    asl a
    cmp m3_l
    bcc @n
@close:
    ; line of sight: 12 samples on the collision grid
    jsr cov_los
    bcs @n
    ; seen!
    lda #1
    sta cov_seen
    lda #40
    sta.l PAT_SEEN,x
    ldy m3_tmp
    lda s_hidden,y
    beq @nb
    lda #2                  ; a box that moves... suspicious, but slow to place
    bra @add
@nb:
    lda m3_d
    cmp #60
    bcc @fast
    lda #6
    bra @add
@fast:
    lda #12
@add:
    clc
    adc cov_det
    sta cov_det
@n:
    ldy m3_tmp
    iny
    iny
    cpy #8
    beq @x
    jmp @l
@x:
    rts

; line of sight from sentry X to (m3_rx, m3_ry) px away: carry set = blocked
cov_los:
    phx
    lda m3_rx
    jsr cov_div12
    sta m3_p                ; step x (12.4)
    lda m3_ry
    jsr cov_div12
    sta m3_v                ; step y (12.4)
    lda e_x,x
    sta.b t4
    lda e_y,x
    sec
    sbc #(4<<4)
    sta.b t5
    lda #11
    sta m3_cls
@s:
    lda.b t4
    clc
    adc m3_p
    sta.b t4
    lda.b t5
    clc
    adc m3_v
    sta.b t5
    lda.b t4
    pha
    lda.b t5
    pha
    jsl m3_collide_l
    rep #$30
    pla
    sta.b t5
    pla
    sta.b t4
    bcs @blk
    dec m3_cls
    bne @s
    plx
    clc
    rts
@blk:
    plx
    sec
    rts
; A = px (signed) -> A = px*16/12 (12.4 step for 12 samples)
cov_div12:
    stz m3_neg
    cmp #$8000
    bcc @p
    eor #$FFFF
    inc a
    inc m3_neg
@p:
    asl a
    asl a
    asl a
    asl a
    sta $4204
    sep #$20
    lda #12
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
    ldy m3_neg
    beq @r
    eor #$FFFF
    inc a
@r:
    rts
cov_sar4:
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    rts

; the cell key: a human soldier touching it takes it
cov_keycheck:
    lda cov_key
    bne @x
    ldx #0
@s:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @n
    lda s_ctrl,x
    cmp #4
    bcs @n
    lda e_x,x
    jsr cov_sar4
    sec
    sbc cov_kx
    clc
    adc #14
    cmp #28
    bcs @n
    lda e_y,x
    jsr cov_sar4
    sec
    sbc cov_ky
    clc
    adc #14
    cmp #28
    bcs @n
    lda #1
    sta cov_key
    stz cov_hudt
    lda #SFX_PICKUP
    ldx #0
    jsl sfx_play
    rep #$30
    LDPTR ptr0, str_cov_key
    lda #4
    sta.b t0
    lda radio_row
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    lda #150
    sta radio_timer
    rts
@n:
    inx
    inx
    cpx #8
    bne @s
@x:
    rts

; survivors: a human soldier reaching one gets them out (the cells open with the warden's key)
cov_rescue:
    jsr cov_keycheck
    ldy #0
@l:
    lda surv_st,y
    bne @n
    ldx #0
@s:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @sn
    lda s_ctrl,x
    cmp #4
    bcs @sn
    lda e_x,x
    jsr cov_sar4
    sec
    sbc surv_x,y
    clc
    adc #18
    cmp #36
    bcs @sn
    lda e_y,x
    jsr cov_sar4
    sec
    sbc surv_y,y
    clc
    adc #18
    cmp #36
    bcs @sn
    lda cov_key
    bne @open
    ; locked cell: tell them once in a while
    lda cov_hint
    bne @sn
    lda #240
    sta cov_hint
    phy
    LDPTR ptr0, str_cov_locked
    lda #4
    sta.b t0
    lda radio_row
    sta.b t1
    lda #$2400
    sta.b t2
    jsl print
    rep #$30
    lda #120
    sta radio_timer
    ply
    bra @sn
@open:
    ; rescued
    lda #1
    sta surv_st,y
    inc cov_resc
    phy
    lda #SFX_PICKUP
    ldx #0
    jsl sfx_play
    rep #$30
    LDPTR ptr0, str_cov_saved
    lda #4
    sta.b t0
    lda radio_row
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    lda #120
    sta radio_timer
    ply
    lda cov_resc
    cmp #3
    bcc @n
    lda #1
    sta door_open
    sta go_arrow
    LDPTR ptr0, str_cov_extract
    lda #4
    sta.b t0
    lda radio_row
    inc a
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    rep #$30
    bra @n
@sn:
    inx
    inx
    cpx #8
    bne @s
@n:
    iny
    iny
    cpy #6
    bne @l
    rts

; a gunshot alerts every sentry within ~160 px of the shooter
cov_noise_check:
    lda cov_noise
    bne @go
    rts
@go:
    dec a
    tay
    stz cov_noise
    ldx #E_FIRST
@l:
    lda e_type,x
    cmp #ET_ENEMY
    bne @n
    lda e_x,x
    sec
    sbc e_x,y
    clc
    adc #(160<<4)
    cmp #(320<<4)
    bcs @n
    lda e_y,x
    sec
    sbc e_y,y
    clc
    adc #(160<<4)
    cmp #(320<<4)
    bcs @n
    lda cov_det
    clc
    adc #45
    sta cov_det
    lda #60
    sta.l PAT_SEEN,x
@n:
    inx
    inx
    cpx #MAXE*2
    bne @l
    rts

; detection meter + survivors on BG3 row 3
cov_hud:
    lda cov_hudt
    beq @go
    dec cov_hudt
    rts
@go:
    lda #8
    sta cov_hudt
    lda #3
    sta.b t1
    LDPTR ptr0, str_cov_det
    lda #2
    sta.b t0
    lda #$2000
    sta.b t2
    jsl print
    rep #$30
    ; bar: 10 cells
    lda cov_det
    cmp #100
    bcc @c
    lda #99
@c:
    sta $4204
    sep #$20
    lda #10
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
    sta m3_q                ; filled cells
    stz m3_tmp
@b:
    lda m3_tmp
    clc
    adc #12
    sta.b t0
    lda #3
    sta.b t1
    lda m3_tmp
    cmp m3_q
    bcs @e
    lda m3_q
    cmp #7
    bcs @red
    lda #'#'|$2C00
    bra @pt
@red:
    lda #'#'|$2400
    bra @pt
@e:
    lda #'-'|$3000
@pt:
    jsl put_tile
    rep #$30
    inc m3_tmp
    lda m3_tmp
    cmp #10
    bne @b
    ; survivors n/3
    lda #24
    sta.b t0
    lda #3
    sta.b t1
    lda cov_resc
    clc
    adc #'0'|$2C00
    jsl put_tile
    rep #$30
    lda #25
    sta.b t0
    lda #'/'|$2000
    jsl put_tile
    rep #$30
    lda #26
    sta.b t0
    lda #'3'|$2000
    jsl put_tile
    rep #$30
    lda #28
    sta.b t0
    lda cov_key
    beq @nk
    lda #'K'|$2C00
    bra @kp
@nk:
    lda #'-'|$3000
@kp:
    jsl put_tile
    rep #$30
    rts

; ------------------------------------------------------------------ player actions in stealth (from m3d_move_l): carry set = soldier stays put
; t0 = newly pressed A/SELECT bits (before remap)
cov_actions:
    ldx cur_sol
    lda s_hidden,x
    beq @out
    cmp #2
    bne @closet
    ; under the cardboard box: A takes it off, no shooting, walking is allowed
    lda.b t0
    and #BTN_A
    beq @bx
    stz s_hidden,x
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
    ldx cur_sol
    stz s_btnn,x
    sec
    rts
@bx:
    lda s_btn,x
    and #$FFFF-(BTN_B|BTN_Y|BTN_X|BTN_R|BTN_L)
    sta s_btn,x
    lda s_btnn,x
    and #$FFFF-(BTN_B|BTN_Y|BTN_X|BTN_R|BTN_L)
    sta s_btnn,x
    clc
    rts
@closet:
    ; inside a closet: A to leave, nothing else
    lda.b t0
    and #BTN_A
    beq @stay
    stz s_hidden,x
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    rep #$30
@stay:
    ldx cur_sol
    stz s_btn,x
    stz s_btnn,x
    sec
    rts
@out:
    lda.b t0
    and #BTN_A
    beq @tk
    jsr cov_find_closet
    bcs @cl
    ; no closet here: duck under the cardboard box
    ldx cur_sol
    lda #2
    sta s_hidden,x
    stz s_btnn,x
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
    sec
    rts
@cl:
    ldx cur_sol
    lda #1
    sta s_hidden,x
    stz s_btn,x
    stz s_btnn,x
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    rep #$30
    sec
    rts
@tk:
    ; silent takedown: B next to a sentry that is not facing you
    ldx cur_sol
    lda s_btnn,x
    and #BTN_B
    beq @no
    ldy #E_FIRST
@g:
    lda e_type,y
    cmp #ET_ENEMY
    bne @gn
    cpy cov_ward            ; the warden can't be taken down: get past him
    beq @gn
    lda e_x,x
    sec
    sbc e_x,y
    jsr cov_sar4
    sta m3_rx
    clc
    adc #26
    cmp #52
    bcs @gn
    lda e_y,x
    sec
    sbc e_y,y
    jsr cov_sar4
    sta m3_ry
    clc
    adc #26
    cmp #52
    bcs @gn
    ; facing away? forward component (sentry -> soldier) must be <= 4
    phx
    tyx
    lda.l PAT_AX,x
    bne @fy
    lda m3_rx
    bra @fd
@fy:
    lda m3_ry
@fd:
    sta m3_d
    lda.l PAT_DIR,x
    bpl @fq
    lda m3_d
    eor #$FFFF
    inc a
    sta m3_d
@fq:
    plx
    lda e_hide,y
    cmp #2
    bne @take               ; not on patrol (no cone): always works
    lda m3_d
    bmi @take
    cmp #5
    bcs @gn
@take:
    phx
    tyx
    stz e_hp,x
    jsl kill_enemy
    rep #$30
    plx
    lda #SFX_HIT
    ldx #0
    jsl sfx_play
    rep #$30
    ldx cur_sol
    stz s_btnn,x
    lda s_btn,x
    and #$7FFF
    sta s_btn,x
    clc
    rts
@gn:
    iny
    iny
    cpy #MAXE*2
    bne @g
@no:
    clc
    rts

; closet prop within 22 px of cur_sol -> carry set
cov_find_closet:
    lda m3_props
    sta.b ptr3
    lda m3_props+2
    sta.b ptr3+2
    lda.b [ptr3]
    and #$00FF
    sta m3_np
    ldy #1
@l:
    lda m3_np
    beq @no
    lda.b [ptr3],y
    sta m3_rx
    iny
    iny
    lda.b [ptr3],y
    sta m3_ry
    iny
    iny
    lda.b [ptr3],y
    and #$000F
    iny
    phy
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
    cmp #ART_CLOSET
    bne @n
    ldx cur_sol
    lda e_x,x
    jsr cov_sar4
    sec
    sbc m3_rx
    clc
    adc #22
    cmp #44
    bcs @n
    lda e_y,x
    jsr cov_sar4
    sec
    sbc m3_ry
    clc
    adc #26
    cmp #48
    bcs @n
    ply
    sec
    rts
@n:
    ply
    dec m3_np
    bra @l
@no:
    clc
    rts

; draw survivors + sentry alert markers (from m3_collect)
cov_collect:
    lda m3_stealth
    bne @on
    rts
@on:
    ldy #0
@s:
    lda surv_st,y
    bne @sn
    phy
    lda surv_x,y
    asl a
    sta.b t0
    lda surv_y,y
    asl a
    sta.b t1
    lda.b frame
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0001
    xba
    ora #ART_SURVIVOR
    sta.b t3
    stz.b t2
    stz.b t4                ; palette row 0 (survivor)
    lda #50
    sta.b t5
    jsr m3_add
    ply
    ; locked cell: bars between the survivor and this view's camera
    lda cov_key
    bne @sn
    phy
    jsr @bars
    ply
@sn:
    iny
    iny
    cpy #6
    bne @s
    ; the key (until taken), with a marker above it
    lda cov_key
    bne @nk
    lda cov_kx
    asl a
    sta.b t0
    lda cov_ky
    asl a
    sta.b t1
    lda #ART_PICKUP
    sta.b t3
    stz.b t2
    lda #$04
    sta.b t4
    lda #26
    sta.b t5
    jsr m3_add
    lda cov_kx
    asl a
    sta.b t0
    lda cov_ky
    asl a
    sta.b t1
    lda #30
    sta.b t2
    lda #$8007
    sta.b t3
    lda #$06
    sta.b t4
    lda #8
    sta.b t5
    jsr m3_add
@nk:
    ; markers: yellow while a sentry has you in sight, red once the meter is high
    ldx #E_FIRST
@g:
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    bne @gn
    lda.l PAT_SEEN,x
    beq @gn
    dec a
    sta.l PAT_SEEN,x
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
    lda #82
    sta.b t2
    lda cov_det
    cmp #66
    bcs @r
    lda #$8007
    bra @m
@r:
    lda #$8005
@m:
    sta.b t3
    lda #$06
    sta.b t4
    lda #8
    sta.b t5
    jsr m3_add
    ldx cur_ent
@gn:
    inx
    inx
    cpx #MAXE*2
    bne @g
    rts

; Y = survivor*2: cell bars 12 px towards the camera (world units are px*2)
@bars:
    lda surv_x,y
    asl a
    sta.b t0
    lda m3_bx
    sec
    sbc.b t0
    jsr @clamp
    clc
    adc.b t0
    sta.b t0
    lda surv_y,y
    asl a
    sta.b t1
    lda m3_by
    sec
    sbc.b t1
    jsr @clamp
    clc
    adc.b t1
    sta.b t1
    lda #ART_BARS
    sta.b t3
    stz.b t2
    lda #$04                ; prop palette row
    sta.b t4
    lda #70
    sta.b t5
    jmp m3_add
@clamp:     ; A (signed) / 4, limited to +-24
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    bmi @cn
    cmp #24
    bcc @cr
    lda #24
@cr:
    rts
@cn:
    cmp #$FFE8
    bcs @cr
    lda #$FFE8
    rts

; exit reached in a covert op -> mission complete (from td_rooms_update via m3_at_exit)
cov_rooms_l:
    rep #$30
    lda door_open
    beq @x
    jsl m3_at_exit_l
    rep #$30
    bcc @x
    lda #1
    sta mission_over
@x:
    rtl

str_cov_det:     .db "DETECTION", 0
str_cov_spotted: .db "SPOTTED! MISSION ABORTED", 0
str_cov_saved:   .db "SURVIVOR SECURED!       ", 0
str_cov_extract: .db "VERTIBIRD INBOUND: EXIT! ", 0
str_cov_key:     .db "KEY TAKEN! OPEN THE CELLS", 0
str_cov_locked:  .db "CELL LOCKED: GET THE KEY ", 0
