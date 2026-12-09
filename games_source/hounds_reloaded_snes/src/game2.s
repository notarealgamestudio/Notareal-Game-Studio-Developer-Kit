; ===================================================================== enemies, waves, bosses, AI, top-down rooms, Reloaded, results, drawing
E_FIRST = 8             ; entity index*2 of first enemy slot (slot 4)
BOSS_E = 8              ; boss uses entity 4
; enemy record offsets
EN_HP = 0
EN_SPD = 2
EN_DMG = 3
EN_W = 4
EN_H = 5
EN_PAL = 6
EN_BEH = 7
EN_DROP = 8
EN_CODEX = 9
EN_WIDE = 10

; ------------------------------------------------------------------ helpers
absa:
    bpl @p
    eor #$FFFF
    inc a
@p:
    rts
; nearest alive soldier to entity X -> tmp_c = soldier index*2 ($FFFF none), t0 = dx (px signed), t1 = dy
; in Reloaded the caller sets t9 = team to exclude ($FF none)
nearest_soldier:
    lda #$FFFF
    sta tmp_c
    lda #$7FFF
    sta.b t8
    ldy #0
@l:
    lda e_type,y
    beq @n
    lda s_down,y
    bne @n
    lda s_respawn,y
    bne @n
    lda s_team,y
    cmp.b t9
    beq @n
    cpy cur_ent
    beq @n
    lda e_x,y
    sec
    sbc e_x,x
    jsr absa
    sta.b t2
    lda e_y,y
    sec
    sbc e_y,x
    jsr absa
    clc
    adc.b t2
    cmp.b t8
    bcs @n
    sta.b t8
    sty tmp_c
@n:
    iny
    iny
    cpy #8
    bne @l
    ldy tmp_c
    bmi @none
    lda e_x,y
    sec
    sbc e_x,x
    jsr sar4
    sta.b t0
    lda e_y,y
    sec
    sbc e_y,x
    jsr sar4
    sta.b t1
    rts
@none:
    stz.b t0
    stz.b t1
    rts
sar4:
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    cmp #$8000
    ror a
    rts
sign:   ; A -> -1,0,1
    beq @z
    bmi @m
    lda #1
@z:
    rts
@m:
    lda #$FFFF
    rts

; ------------------------------------------------------------------ enemy spawning
; spawn_enemy: A = type, tmp_a = side (0 left, 1 right / top-down: spawn point 0-3). returns carry clear if spawned
spawn_enemy:
    rep #$30
    sta tmp_b
    ; VRAM slot(s)
    tax
    lda.l en_wide_tab,x
    and #$00FF
    sta.b t6
    jsr alloc_vslot
    bcc @vs
    rtl
@vs:
    sta.b t5
    ; entity slot
    ldx #E_FIRST+2          ; keep entity 4 for boss
@e:
    lda e_type,x
    beq @got
    inx
    inx
    cpx #MAXE*2
    bne @e
    jsr free_vslot_t5
    sec
    rtl
@got:
    stx new_ent
    lda #ET_ENEMY
    sta e_type,x
    lda.b t5
    sta e_slot,x
    lda #$FFFF
    sta e_up,x
    stz e_state,x
    stz e_timer,x
    stz e_timer2,x
    stz e_flash,x
    stz e_freeze,x
    stz e_mark,x
    stz e_vy,x
    stz e_anim,x
    lda #60
    sta e_cool,x
    ; stats
    lda tmp_b
    sta e_dmg,x             ; temp: type
    asl a
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l enemy_tab+EN_HP,x
    sta.b t0
    lda.l enemy_tab+EN_SPD,x
    and #$00FF
    sta.b t1
    lda.l enemy_tab+EN_DMG,x
    and #$00FF
    sta.b t2
    lda.l enemy_tab+EN_W,x
    and #$00FF
    sta.b t3
    lda.l enemy_tab+EN_H,x
    and #$00FF
    sta.b t4
    lda.l enemy_tab+EN_PAL,x
    and #$00FF
    sta.b t7
    lda.l enemy_tab+EN_BEH,x
    and #$00FF
    sta.b t8
    plx
    ; hp scales with mission (+1/8 per mission) and co-op (+50%)
    lda.b t0
    lsr a
    lsr a
    lsr a
    sta.b t9
    lda mission
    tay
    lda.b t0
@hs:
    cpy #0
    beq @hd
    clc
    adc.b t9
    dey
    bra @hs
@hd:
    ; more players -> tougher enemies: +3/8 hp per extra player
    ldy players
    sta.b t9
    lsr a
    lsr a
    sta tmp_d
    lsr a
    clc
    adc tmp_d               ; 3/8
    sta tmp_d
    lda.b t9
@hc:
    cpy #2
    bcc @hcd
    clc
    adc tmp_d
    dey
    bra @hc
@hcd:
    sta e_hp,x
    sta e_hpmax,x
    lda.b t1
    sta e_spd,x
    lda tmp_b
    sta e_tgt,x             ; enemy type kept in e_tgt high? (we store type in e_kind hi)
    lda.b t8
    sta e_kind,x
    lda tmp_b
    xba
    ora e_kind,x
    sta e_kind,x            ; kind = type<<8 | behaviour
    lda.b t2
    sta e_dmg,x
    lda.b t3
    sta e_w,x
    lda.b t4
    sta e_h,x
    lda.b t7
    sta e_pal,x
    ; position
    lda mode
    cmp #1
    bne @tdpos
    lda tmp_a
    beq @left
    lda cam_x
    clc
    adc #272
    bra @px
@left:
    lda cam_x
    sec
    sbc #16
    bpl @px
    lda #0
@px:
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    lda #(GROUND<<4)
    sta e_y,x
    lda tmp_a
    eor #1
    sta e_face,x
    bra @codex
@tdpos:
    lda m3d_on
    beq @tdp0
    jsl m3_spawn_pos_l
    rep #$30
    jmp @codex
@tdp0:
    phx
    lda tmp_a
    and #$0003
    asl a
    tax
    lda.l td_spawn_x,x
    sta.b t0
    lda.l td_spawn_y,x
    plx
    sta e_y,x
    lda.b t0
    sta e_x,x
@codex:
    ; encyclopedia unlock
    lda tmp_b
    asl a
    tay
    lda.l bit16_tab,x       ; (unused read)
    tyx
    lda.l bit16_tab,x
    ora sv_codex
    sta sv_codex
    ldx new_ent
    ; aliens screech on arrival
    lda e_pal,x
    cmp #3
    bne @nsc
    lda #SFX_ALIEN
    ldx #0
    jsl sfx_play
@nsc:
    clc
    rtl
td_spawn_x:
    .dw 128<<4, 20<<4, 236<<4, 128<<4
td_spawn_y:
    .dw 34<<4, 120<<4, 120<<4, 206<<4
en_wide_tab:
    .db 0,0,0,0,0,0,0,0,1,0,0,0
bit16_tab:
    .dw $0001,$0002,$0004,$0008,$0010,$0020,$0040,$0080,$0100,$0200,$0400,$0800,$1000,$2000,$4000,$8000

; VRAM slots 4-15 for enemies. t6 = 1 for wide (2 consecutive). returns A = slot, carry clear
alloc_vslot:
    ldx #4
@l:
    txa
    asl a
    tay
    lda.l bit16_tab,x       ; dummy
    phx
    tyx
    lda.l bit16_tab,x
    plx
    and slot_used
    bne @n
    lda.b t6
    beq @ok
    cpx #15
    bcs @n
    phx
    inx
    txa
    asl a
    tax
    lda.l bit16_tab,x
    plx
    and slot_used
    bne @n
    ; mark both
    phx
    inx
    txa
    asl a
    tax
    lda.l bit16_tab,x
    ora slot_used
    sta slot_used
    plx
@ok:
    phx
    txa
    asl a
    tax
    lda.l bit16_tab,x
    ora slot_used
    sta slot_used
    pla
    clc
    rts
@n:
    inx
    cpx #16
    bne @l
    sec
    rts
free_vslot_t5:
    lda.b t5
    jsr free_vslot
    rts
; free slot A (and A+1 if t6)
free_vslot:
    asl a
    tax
    lda.l bit16_tab,x
    eor #$FFFF
    and slot_used
    sta slot_used
    lda.b t6
    beq @d
    lda.l bit16_tab+2,x
    eor #$FFFF
    and slot_used
    sta slot_used
@d:
    rts

; ------------------------------------------------------------------ wave spawner (queue drains over time)
spawner_update:
    rep #$30
    lda spawn_qn
    beq @done
    lda spawn_delay
    beq @go
    dec spawn_delay
    bra @done
@go:
    ; pop first
    lda spawn_q
    and #$00FF
    sta.b t0
    lda spawn_side
    eor #1
    sta spawn_side
    lda mode
    cmp #1
    beq @s
    jsl rand
    and #$0003
    sta tmp_a
    bra @sp
@s:
    lda spawn_side
    sta tmp_a
@sp:
    lda.b t0
    jsl spawn_enemy
    bcs @retry
    ; shift queue
    ldx #0
@sh:
    lda spawn_q+1,x
    sta spawn_q,x
    inx
    cpx #30
    bne @sh
    dec spawn_qn
    jsl rand
    and #$001F
    clc
    adc #18
    sta spawn_delay
@done:
    rtl
@retry:
    lda #20
    sta spawn_delay
    rtl

; queue_wave: wave record at ptr (4 bytes: typeA countA typeB countB) -> adds to spawn queue
queue_pair:     ; A = type, X = count (scaled: +50% per extra player)
    stx.b t5
    sta.b t4
    txa
    lsr a
    sta.b t3
    ldy players
@sc:
    cpy #2
    bcc @scd
    lda.b t5
    clc
    adc.b t3
    sta.b t5
    dey
    bra @sc
@scd:
    lda.b t5
    beq @d
    lda.b t3
    bne @l
    ; odd single elites still +1 per two extra players
    lda players
    cmp #3
    bcc @l
    inc.b t5
@l:
    lda.b t5
    beq @d
    ldx spawn_qn
    cpx #30
    bcs @d
    sep #$20
    lda.b t4
    sta spawn_q,x
    rep #$20
    inc spawn_qn
    dec.b t5
    bra @l
@d:
    rts
; queue wave W of section S for current mission: offset = mission*48 + S*12 + W*4
queue_wave:
    rep #$30
    lda mission
    asl a
    asl a
    asl a
    asl a
    sta.b t0
    asl a
    clc
    adc.b t0                ; *48
    sta.b t0
    lda section
    and #$0003
    asl a
    asl a
    sta.b t1
    asl a
    clc
    adc.b t1                ; *12
    clc
    adc.b t0
    sta.b t0
    lda wave
    asl a
    asl a
    clc
    adc.b t0
    tax
    phx
    lda.l mis_waves+1,x
    and #$00FF
    pha
    lda.l mis_waves,x
    and #$00FF
    plx
    jsr queue_pair
    plx
    phx
    lda.l mis_waves+3,x
    and #$00FF
    pha
    lda.l mis_waves+2,x
    and #$00FF
    plx
    jsr queue_pair
    plx
    rtl

; ------------------------------------------------------------------ sections (side-scroll campaign flow)
; sect_state: 0 advancing, 1 locked fighting, 2 objective, 3 boss, 4 done
sections_update:
    rep #$30
    lda sect_state
    bne @locked
    ; reached lock point?
    lda section
    asl a
    tax
    lda section_x,x
    cmp cam_x
    beq @lock
    bcs @adv
@lock:
    sta lock_x
    sta cam_x
    lda #1
    sta cam_lock
    stz go_arrow
    lda section
    cmp #4
    bne @fight
    jsl boss_start
    lda #3
    sta sect_state
    rtl
@fight:
    lda #1
    sta sect_state
    stz wave
    jsl queue_wave
    lda #90
    sta announce_t
    ; radio line for this section
    lda mission
    asl a
    asl a
    asl a
    sta.b t0
    lda section
    asl a
    clc
    adc.b t0
    tax
    lda.l mis_radio_ptrs,x
    sta.b ptr0
    lda #(mis_radio_ptrs >> 16)
    sta.b ptr0+2
    lda.b [ptr0]
    and #$00FF
    tax
    lda.b ptr0
    inc a
    jsl radio_say
@adv:
    ; lock target for camera
    lda section
    asl a
    tax
    lda section_x,x
    sta lock_x
    lda #1
    sta cam_lock
    rtl
@locked:
    cmp #1
    bne @obj
    ; wave cleared when queue empty and no enemies
    lda spawn_qn
    bne @r
    jsr count_enemies
    bne @r
    inc wave
    lda wave
    cmp #3
    bcs @secdone
    jsl queue_wave
    lda #60
    sta announce_t
@r:
    rtl
@secdone:
    ; objective section?
    lda section
    cmp #3
    bne @clear
    lda obj_done
    bne @clear
    jsl objective_start
    lda #2
    sta sect_state
    rtl
@clear:
    jsr section_clear
    rtl
@obj:
    cmp #2
    bne @b
    lda obj_done
    beq @r2
    jsr section_clear
@r2:
    rtl
@b:
    rtl
section_clear:
    inc section
    stz sect_state
    lda #1
    sta go_arrow
    lda #120
    sta announce_t
    ; respawn bled-out squadmates
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_down,x
    cmp #$7FFF
    bne @n
    stz s_down,x
    lda e_hpmax,x
    lsr a
    sta e_hp,x
@n:
    inx
    inx
    cpx #8
    bne @l
    ; release camera to the next lock point
    lda section
    asl a
    tax
    lda section_x,x
    sta lock_x
    rts
count_enemies:
    ldx #E_FIRST
    lda #0
    sta.b t0
@l:
    lda e_type,x
    cmp #ET_ENEMY
    bne @n
    inc.b t0
@n:
    inx
    inx
    cpx #MAXE*2
    bne @l
    lda.b t0
    rts

; ------------------------------------------------------------------ objectives (section 3)
; type 1 REACH (pick up the objective item), 2 HOLD (stand in zone), 3 DESTROY (shoot target), 0 = top-down search
objective_start:
    rep #$30
    lda obj_type
    beq @done
    cmp #2
    beq @hold
    ; place objective object ahead on the right side of the screen
    lda cam_x
    clc
    adc #200
    asl a
    asl a
    asl a
    asl a
    sta.b t2
    lda #(GROUND<<4)
    sta.b t3
    lda #AO_OBJECTIVE
    ldy #$7FFF
    jsl ally_spawn_at
    lda obj_type
    cmp #3
    bne @r
    lda #300
    sta obj_need
    stz obj_prog
@r:
    lda #120
    sta announce_t
    lda #SFX_ALARM
    ldx #0
    jsl sfx_play
@done:
    rtl
@hold:
    lda cam_x
    clc
    adc #128
    asl a
    asl a
    asl a
    asl a
    sta.b t2
    lda #(GROUND<<4)
    sta.b t3
    lda #AO_OBJECTIVE
    ldy #$7FFF
    jsl ally_spawn_at
    lda #600
    sta obj_need
    stz obj_prog
    ; defenders keep coming while holding
    lda #2
    sta wave
    jsl queue_wave
    bra @r
objective_update:
    rep #$30
    lda sect_state
    cmp #2
    bne @done
    lda obj_type
    cmp #2
    bne @done
    ; hold: keep spawning pressure
    lda spawn_qn
    bne @done
    jsr count_enemies
    cmp #3
    bcs @done
    lda #2
    sta wave
    jsl queue_wave
@done:
    rtl

; ------------------------------------------------------------------ ally objects (sentry, smoke, crate, poison, objective)
ally_spawn:     ; A = type, Y = lifetime, from soldier cur_sol position
    rep #$30
    pha
    ldx cur_sol
    lda e_x,x
    sta.b t2
    lda e_y,x
    sta.b t3
    pla
ally_spawn_at:  ; A = type, Y = lifetime, t2/t3 = position (12.4)
    rep #$30
    pha
    ldx #0
@l:
    lda a_type,x
    beq @ok
    inx
    inx
    cpx #MAXA*2
    bne @l
    pla
    rtl
@ok:
    pla
    sta a_type,x
    lda.b t2
    sta a_x,x
    lda.b t3
    sta a_y,x
    tya
    sta a_t,x
    stz a_cool,x
    lda cur_sol
    sta a_own,x
    rtl
allies_update:
    rep #$30
    ldx #0
@l:
    stx tmp_a
    lda a_type,x
    bne @live
    jmp @n
@live:
    dec a_t,x
    bne @alive
    stz a_type,x
    jmp @n
@alive:
    lda a_type,x
    cmp #AO_SENTRY
    bne @ns
    ; sentry: fire at nearest enemy every 14 frames
    lda a_cool,x
    beq @sf
    dec a_cool,x
    jmp @n
@sf:
    lda #14
    sta a_cool,x
    jsr sentry_fire
    jmp @n
@ns:
    cmp #AO_CRATE
    bne @nc
    ; ammo crate: refill reserves of soldiers touching it
    ldy #0
@cl:
    lda e_type,y
    beq @cn
    lda e_x,y
    sec
    sbc a_x,x
    jsr absa
    cmp #(16<<4)
    bcs @cn
    lda e_y,y
    sec
    sbc a_y,x
    jsr absa
    cmp #(24<<4)
    bcs @cn
    phx
    tya
    asl a
    tax
    lda s_res,x
    cmp #120
    bcs @f1
    lda #120
    sta s_res,x
@f1:
    lda s_res+2,x
    cmp #120
    bcs @f2
    lda #120
    sta s_res+2,x
@f2:
    plx
@cn:
    iny
    iny
    cpy #8
    bne @cl
    jmp @n
@nc:
    cmp #AO_POISON
    beq @area
    cmp #AO_SMOKE
    bne @nobj
@area:
    ; affect enemies inside radius 28px: poison damages, smoke slows (flag e_timer2 bit)
    ldy #E_FIRST
@al:
    lda e_type,y
    cmp #ET_ENEMY
    bne @an
    lda e_x,y
    sec
    sbc a_x,x
    jsr absa
    cmp #(28<<4)
    bcs @an
    lda e_y,y
    sec
    sbc a_y,x
    jsr absa
    cmp #(28<<4)
    bcs @an
    lda a_type,x
    cmp #AO_SMOKE
    beq @slow
    lda.b frame
    and #$0007
    bne @an
    lda e_hp,y
    sec
    sbc #3
    bpl @ps
    lda #0
@ps:
    sta e_hp,y
    bne @an
    phx
    phy
    tyx
    jsl kill_enemy
    ply
    plx
    bra @an
@slow:
    lda #8
    sta e_timer2,y          ; slowed / blinded for 8 frames
@an:
    iny
    iny
    cpy #MAXE*2
    bne @al
    jmp @n
@nobj:
    cmp #AO_OBJECTIVE
    bne @n
    ; objective interaction
    lda obj_type
    cmp #3
    beq @n                  ; destroy: handled by bullets
    ldy #0
@ol:
    lda e_type,y
    beq @on
    lda s_ctrl,y
    cmp #4
    bcs @on
    lda e_x,y
    sec
    sbc a_x,x
    jsr absa
    cmp #(20<<4)
    bcs @on
    lda obj_type
    cmp #1
    bne @holdp
    ; reach: collected
    lda #1
    sta obj_done
    stz a_type,x
    lda #SFX_PICKUP
    phx
    ldx #0
    jsl sfx_play
    plx
    bra @n
@holdp:
    inc obj_prog
    lda obj_prog
    cmp obj_need
    bcc @on
    lda #1
    sta obj_done
    stz a_type,x
    bra @n
@on:
    iny
    iny
    cpy #8
    bne @ol
@n:
    ldx tmp_a
    inx
    inx
    cpx #MAXA*2
    beq @dn
    jmp @l
@dn:
    rtl
sentry_fire:
    ; find nearest enemy within 180px
    ldy #E_FIRST
    lda #$7FFF
    sta.b t8
    lda #$FFFF
    sta.b t9
@l:
    lda e_type,y
    beq @n
    cmp #ET_SOLDIER
    beq @n
    lda e_state,y
    cmp #$00FE              ; burrowed / invisible
    beq @n
    lda e_x,y
    sec
    sbc a_x,x
    jsr absa
    cmp.b t8
    bcs @n
    cmp #(180<<4)
    bcs @n
    sta.b t8
    sty.b t9
@n:
    iny
    iny
    cpy #MAXE*2
    bne @l
    lda.b t9
    bmi @none
    phx
    jsl alloc_bullet_l
    plx
    bcs @none
    lda a_x,x
    sta b_x,y
    lda a_y,x
    sec
    sbc #(12<<4)
    sta b_y,y
    lda #0
    sta b_vy,y
    ldy.b t9
    lda e_x,y
    cmp a_x,x
    php
    jsl alloc_bullet_l      ; same free slot again
    plp
    bcc @lft
    lda #128
    bra @sv
@lft:
    lda #-128 & $FFFF
@sv:
    sta b_vx,y
    lda #8
    sta b_dmg,y
    lda #40
    sta b_life,y
    lda #0
    sta b_type,y
    sta b_flag,y
    lda a_own,x
    sta b_own,y
    phx
    lda #SFX_RIFLE
    ldx #0
    jsl sfx_play
    plx
@none:
    rts
alloc_bullet_l:
    rep #$30
    ldy #0
@l:
    lda b_life,y
    beq @ok
    iny
    iny
    cpy #MAXB*2
    bne @l
    sec
    rtl
@ok:
    clc
    rtl

; ------------------------------------------------------------------ enemies update
enemies_update:
    rep #$30
    ldx #E_FIRST
@l:
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    bne @n
    jsr enemy_one
@n:
    ldx cur_ent
    inx
    inx
    cpx #MAXE*2
    bne @l
    rtl

enemy_one:
    ldx cur_ent
    lda e_flash,x
    beq @f
    dec e_flash,x
@f:
    lda e_mark,x
    beq @m
    dec e_mark,x
@m:
    lda e_cool,x
    beq @c
    dec e_cool,x
@c:
    lda e_freeze,x
    beq @nf
    dec e_freeze,x
    rts
@nf:
    lda m3d_on
    beq @aw
    lda e_hide,x
    beq @aw
    jsl m3_wake_l
    rep #$30
    bcc @aw
    rts
@aw:
    lda #$00FF
    sta.b t9                ; no team exclusion
    jsr nearest_soldier
    ldx cur_ent
    lda tmp_c
    bpl @tg
    stz e_vx,x
    jmp enemy_anim
@tg:
    ; face target
    lda.b t0
    bmi @fl
    stz e_face,x
    bra @ff
@fl:
    lda #1
    sta e_face,x
@ff:
    ; behaviour dispatch
    lda e_kind,x
    and #$00FF
    asl a
    tay
    phx
    tyx
    lda.l beh_tab,x
    plx
    sta.b t7
    jmp (t7)
beh_tab:
    .dw beh_walk, beh_runner, beh_walk, beh_exploder, beh_screamer, beh_spitter, beh_stalker, beh_brute, beh_hunter, beh_guard, beh_commander

; move toward target at speed (A = speed 12.4), 2D in top-down
move_toward:
    ldx cur_ent
    sta.b t3
    lda e_timer2,x          ; smoke: half speed
    beq @ns
    dec e_timer2,x
    lsr.b t3
@ns:
    lda.b t0
    jsr sign
    beq @z
    bmi @neg
    lda.b t3
    bra @sx
@neg:
    lda #0
    sec
    sbc.b t3
    bra @sx
@z:
    lda #0
@sx:
    sta e_vx,x
    lda mode
    cmp #1
    beq @side
    ; top-down 2D
    lda.b t1
    jsr sign
    beq @vz
    bmi @vn
    lda.b t3
    bra @vy
@vn:
    lda #0
    sec
    sbc.b t3
    bra @vy
@vz:
    lda #0
@vy:
    sta e_vy,x
    lda m3d_on
    beq @flat
    jsl m3_steer_l
    rep #$30
    rts
@flat:
    ; apply with collision (x then y)
    lda e_x,x
    clc
    adc e_vx,x
    sta.b t4
    lda e_y,x
    sta.b t5
    phx
    jsl td_collide_l
    plx
    bcs @bx
    lda.b t4
    sta e_x,x
@bx:
    lda e_y,x
    clc
    adc e_vy,x
    sta.b t5
    lda e_x,x
    sta.b t4
    phx
    jsl td_collide_l
    plx
    bcs @by
    lda.b t5
    sta e_y,x
@by:
    ; facing angle from dx,dy
    rts
@side:
    lda e_x,x
    clc
    adc e_vx,x
    sta e_x,x
    ; gravity for leapers
    lda e_y,x
    cmp #(GROUND<<4)
    bcs @g
    lda e_vy,x
    clc
    adc #4
    sta e_vy,x
    lda e_y,x
    clc
    adc e_vy,x
    cmp #(GROUND<<4)
    bcc @ga
    lda #(GROUND<<4)
@ga:
    sta e_y,x
@g:
    rts

in_reach:   ; |dx| < 14 and |dy| < 22 -> carry set
    lda.b t0
    jsr absa
    cmp #14
    bcs @no
    lda.b t1
    jsr absa
    cmp #22
    bcs @no
    sec
    rts
@no:
    clc
    rts

; melee: state 1 = winding up/attacking (frame 2) for 16 frames, damage at tick 8
melee:
    ldx cur_ent
    lda e_state,x
    cmp #1
    beq @att
    jsr in_reach
    bcc @no
    lda e_cool,x
    bne @no
    lda #1
    sta e_state,x
    lda #16
    sta e_timer,x
    stz e_vx,x
    sec
    rts
@att:
    stz e_vx,x
    dec e_timer,x
    lda e_timer,x
    cmp #8
    bne @t
    jsr in_reach
    bcc @t
    ldx tmp_c
    ldy cur_ent
    lda e_dmg,y
    jsl damage_soldier_l
    ldx cur_ent
@t:
    lda e_timer,x
    bne @busy
    stz e_state,x
    lda #50
    sta e_cool,x
@busy:
    sec
    rts
@no:
    clc
    rts

beh_walk:
    jsr melee
    bcs @a
    ldx cur_ent
    lda e_spd,x
    jsr move_toward
@a:
    jmp enemy_anim
beh_runner:
    jsr melee
    bcs @a
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #50
    lda e_spd,x
    bcs @n
    asl a                   ; lunge
@n:
    jsr move_toward
@a:
    jmp enemy_anim
beh_brute:
    jsr melee
    bcc @mv
    ldx cur_ent
    lda e_timer,x
    cmp #8
    bne @a
    lda #8
    sta shake_timer
    bra @a
@mv:
    ldx cur_ent
    lda e_spd,x
    jsr move_toward
@a:
    jmp enemy_anim
beh_exploder:
    ldx cur_ent
    lda e_state,x
    cmp #2
    beq @fuse
    lda.b t0
    jsr absa
    cmp #22
    bcs @walk
    lda.b t1
    jsr absa
    cmp #24
    bcs @walk
    lda #2
    sta e_state,x
    lda #40
    sta e_timer,x
    stz e_vx,x
    lda #SFX_ALARM
    ldx #0
    jsl sfx_play
    ldx cur_ent
@fuse:
    ; swelling: palette flash (swap to white palette every 4 frames)
    lda e_timer,x
    and #$0004
    beq @nf
    lda #2
    sta e_flash,x
@nf:
    dec e_timer,x
    bne @a
    jsl enemy_explode
    rts
@walk:
    ldx cur_ent
    lda e_spd,x
    jsr move_toward
@a:
    jmp enemy_anim
beh_screamer:
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #100
    bcc @stop
    lda e_spd,x
    jsr move_toward
    jmp enemy_anim
@stop:
    stz e_vx,x
    stz e_vy,x
    lda e_cool,x
    bne @a
    lda #240
    sta e_cool,x
    lda #20
    sta e_timer,x
    lda #SFX_INFECTED
    ldx #0
    jsl sfx_play
    ; call the horde: two civilians from both sides
    lda #0
    sta tmp_a
    lda #0
    jsl spawn_enemy
    lda #1
    sta tmp_a
    lda #2
    jsl spawn_enemy
    ldx cur_ent
@a:
    jmp enemy_anim
beh_spitter:
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #70
    bcs @far
    ; back off
    lda.b t0
    eor #$FFFF
    inc a
    sta.b t0
    lda.b t1
    eor #$FFFF
    inc a
    sta.b t1
    lda e_spd,x
    jsr move_toward
    bra @sh
@far:
    cmp #130
    bcc @hold
    lda e_spd,x
    jsr move_toward
    bra @sh
@hold:
    stz e_vx,x
@sh:
    ldx cur_ent
    lda e_cool,x
    bne @a
    lda #110
    sta e_cool,x
    lda #4
    sta.b t7                ; bullet type spit
    lda #$0004              ; gravity
    sta.b t8
    jsr enemy_shoot
@a:
    jmp enemy_anim
beh_stalker:
    ldx cur_ent
    jsr melee
    bcs @a
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #56
    lda e_spd,x
    bcc @fast
    lsr a
    bra @m
@fast:
    asl a
@m:
    jsr move_toward
@a:
    jmp enemy_anim
beh_hunter:
    ldx cur_ent
    jsr melee
    bcs @a
    ldx cur_ent
    lda mode
    cmp #1
    bne @run
    ; leap when 40..100 px away and grounded
    lda e_y,x
    cmp #(GROUND<<4)
    bcc @air
    lda e_cool,x
    bne @run
    lda.b t0
    jsr absa
    cmp #100
    bcs @run
    cmp #40
    bcc @run
    lda #-56 & $FFFF
    sta e_vy,x
    lda #-4 & $FFFF
    sta e_y,x
    lda e_y,x
    lda #(GROUND<<4)-16
    sta e_y,x
    lda #70
    sta e_cool,x
    lda #SFX_ALIEN
    ldx #0
    jsl sfx_play
    ldx cur_ent
@air:
    lda e_spd,x
    asl a
    jsr move_toward
    bra @a
@run:
    lda e_spd,x
    jsr move_toward
@a:
    jmp enemy_anim
beh_guard:
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #120
    bcc @hold
    lda e_spd,x
    jsr move_toward
    bra @sh
@hold:
    stz e_vx,x
    stz e_vy,x
@sh:
    ldx cur_ent
    lda e_cool,x
    bne @a
    lda #90
    sta e_cool,x
    lda #5
    sta.b t7                ; plasma
    stz.b t8
    jsr enemy_shoot
@a:
    jmp enemy_anim
beh_commander:
    ldx cur_ent
    lda e_cool,x
    bne @mv
    lda #150
    sta e_cool,x
    ; teleport behind target + 3-way plasma
    lda #FX_SPARK
    jsr fx_here
    ldx cur_ent
    ldy tmp_c
    lda e_x,y
    ldy.b t0
    bmi @tl
    sec
    sbc #(70<<4)
    bra @tp
@tl:
    clc
    adc #(70<<4)
@tp:
    sta e_x,x
    lda #FX_SPARK
    jsr fx_here
    lda #SFX_ALIEN
    ldx #0
    jsl sfx_play
    ldx cur_ent
    jsr nearest_soldier
    ldx cur_ent
    lda #5
    sta.b t7
    stz.b t8
    jsr enemy_shoot
    lda #$FFE0
    sta.b t8
    jsr enemy_shoot_vy
    lda #$0020
    sta.b t8
    jsr enemy_shoot_vy
    jmp enemy_anim
@mv:
    jsr melee
    bcs @a
    ldx cur_ent
    lda.b t0
    jsr absa
    cmp #110
    bcc @a
    lda e_spd,x
    jsr move_toward
@a:
    jmp enemy_anim

fx_here:    ; A = fx type at entity cur_ent
    pha
    ldx cur_ent
    lda e_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda e_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc #16
    sta.b t1
    pla
    jsl fx_spawn
    rts

; enemy_shoot: projectile toward target (t0/t1 dx,dy px), t7 = bullet type, t8 = flags
enemy_shoot:
    stz tmp_d
    bra es_go
enemy_shoot_vy:     ; same but with vy offset t8 (no gravity)
    lda.b t8
    sta tmp_d
    stz.b t8
es_go:
    jsl alloc_bullet_l
    bcc @ok
    rts
@ok:
    ldx cur_ent
    lda e_x,x
    sta b_x,y
    lda e_y,x
    sec
    sbc #(18<<4)
    sta b_y,y
    ; horizontal speed by side, top-down: 8-dir toward target
    lda.b t0
    bmi @l
    lda #48
    bra @v
@l:
    lda #-48 & $FFFF
@v:
    sta b_vx,y
    lda mode
    cmp #1
    beq @side
    lda.b t1
    jsr sign
    beq @vz
    bmi @vn
    lda #40
    bra @vs
@vn:
    lda #-40 & $FFFF
    bra @vs
@vz:
    lda #0
@vs:
    sta b_vy,y
    lda.b t0
    jsr absa
    cmp #12
    bcs @fin
    lda #0
    sta b_vx,y
    bra @fin
@side:
    lda.b t8
    and #$0004
    beq @flat
    lda #-48 & $FFFF        ; lob
    sta b_vy,y
    bra @fin
@flat:
    lda tmp_d
    sta b_vy,y
@fin:
    lda.b t8
    sta b_flag,y
    lda.b t7
    sta b_type,y
    lda #90
    sta b_life,y
    lda e_dmg,x
    sta b_dmg,y
    lda #$10
    sta b_own,y
    lda #SFX_SPIT
    ldx #0
    jsl sfx_play
    rts

enemy_anim:
    ldx cur_ent
    inc e_anim,x
    lda mode
    cmp #1
    bne @td
    lda e_state,x
    cmp #1
    beq @att
    lda e_anim,x
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0001
    bra @k
@att:
    lda #2
@k:
    sta.b t0
    lda e_kind,x
    and #$FF00
    ora.b t0
    sta e_frame,x
    rts
@td:
    ; kind: 0 infected, 1 alien, 2 brute ; angle from vx/vy
    lda e_vx,x
    jsr sign
    sta.b t1
    lda e_vy,x
    jsr sign
    sta.b t2
    ora.b t1
    beq @keep
    jsr dir8
    sta e_face,x
@keep:
    lda e_face,x
    and #$0007
    asl a
    sta.b t0
    lda e_anim,x
    lsr a
    lsr a
    lsr a
    and #$0001
    ora.b t0
    sta.b t0
    lda e_kind,x
    and #$00FF
    cmp #BEH_BRUTE
    beq @br
    lda e_pal,x
    cmp #3
    beq @al
    lda #0
    bra @kk
@al:
    lda #$0100
    bra @kk
@br:
    lda #$0200
@kk:
    ora.b t0
    sta e_frame,x
    rts
dir8:   ; t1,t2 in -1..1 -> 0-7
    lda.b t2
    inc a
    asl a
    asl a
    clc
    adc.b t1
    inc a
    tax
    lda.l dtab8,x
    and #$00FF
    ldx cur_ent
    rts
dtab8:
    .db 5,6,7,0, 4,0,0,0, 3,2,1,0

; enemy death
kill_enemy:     ; X = entity
    rep #$30
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    beq @ok
    rtl
@ok:
    lda e_pal,x
    cmp #3
    beq @alien
    lda #FX_BLOOD
    bra @fx
@alien:
    lda #FX_GOO
@fx:
    jsr fx_here
    lda #FX_BLOOD
    jsr fx_here
    ldx cur_ent
    lda e_pal,x
    cmp #3
    beq @asnd
    lda #SFX_DIE_ZOMBIE     ; infected: cartoon splat
    bra @dsnd
@asnd:
    lda #SFX_DIE_ALIEN      ; aliens: wet impact
@dsnd:
    ldx #0
    jsl sfx_play
    ldx cur_ent
    inc kills_mission
    inc sv_kills
    ; drop
    lda e_kind,x
    xba
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l enemy_tab+EN_DROP,x
    and #$00FF
    plx
    sta.b t5
    jsl rand
    and #$007F
    cmp.b t5
    bcs @nodrop
    lda #FX_SALVAGE
    sta.b t6
    lda.b rng
    and #$0300
    bne @sv
    lda #FX_HEALTH
    sta.b t6
@sv:
    ldx cur_ent
    lda e_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda e_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc #8
    sta.b t1
    lda.b t6
    jsl fx_spawn
@nodrop:
    ldx cur_ent
    stz e_type,x
    lda e_kind,x
    and #$00FF
    cmp #BEH_BRUTE
    bne @nw
    lda #1
    bra @fs
@nw:
    lda #0
@fs:
    sta.b t6
    lda e_slot,x
    jsr free_vslot
    ldx cur_ent
    lda #$00FF
    sta e_slot,x
    rtl

enemy_explode:
    rep #$30
    ldx cur_ent
    lda e_x,x
    sta.b t2
    lda e_y,x
    sec
    sbc #(12<<4)
    sta.b t3
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t1
    lda e_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda #FX_EXPLO
    jsl fx_spawn
    lda #SFX_EXPLODE
    ldx #0
    jsl sfx_play
    lda #12
    sta shake_timer
    ; hurts soldiers in radius
    ldy #0
@l:
    lda e_type,y
    beq @n
    lda e_x,y
    sec
    sbc.b t2
    jsr absa
    cmp #(36<<4)
    bcs @n
    lda e_y,y
    sec
    sbc.b t3
    jsr absa
    cmp #(40<<4)
    bcs @n
    phy
    tyx
    ldy cur_ent
    lda e_dmg,y
    jsl damage_soldier_l
    ply
@n:
    iny
    iny
    cpy #8
    bne @l
    ldx cur_ent
    stz e_hp,x
    jsl kill_enemy
    rtl

damage_soldier_l:
    rep #$30
    jsl damage_soldier_far
    rtl

; ------------------------------------------------------------------ bullet collisions
; bullet Y (tmp_a) vs enemies/boss ; carry set if consumed
bullet_vs_enemies:
    rep #$30
    ldy tmp_a
    lda b_x,y
    jsr sar4
    sta.b t2
    lda b_y,y
    jsr sar4
    sta.b t3
    ; Reloaded: hits soldiers of other teams instead
    lda mode
    cmp #3
    bne @pve
    jmp bullet_vs_soldiers_pvp
@pve:
    ldx #E_FIRST
@l:
    lda e_type,x
    cmp #ET_ENEMY
    beq @t
    cmp #ET_BOSS
    bne @n
@t:
    lda e_state,x
    cmp #$00FE
    beq @n                  ; burrowed: immune
    ; box: |bx - ex| <= w, ey-h <= by <= ey
    lda e_x,x
    jsr sar4
    sec
    sbc.b t2
    jsr absa
    cmp e_w,x
    bcs @n
    lda e_y,x
    jsr sar4
    sta.b t4
    lda.b t3
    cmp.b t4
    bcs @n2
    lda.b t4
    sec
    sbc e_h,x
    cmp.b t3
    bcs @n
    jmp @hit
@n2:
@n:
    inx
    inx
    cpx #MAXE*2
    bne @l
    ; objective target (destroy)
    lda obj_type
    cmp #3
    bne @no
    lda sect_state
    cmp #2
    bne @no
    jsr hit_objective
    bcs @consumed
@no:
    clc
    rtl
@consumed:
    sec
    rtl
@hit:
    ldy tmp_a
    lda b_flag,y
    and #$0002
    beq @direct
    ; explosive: detonate here
    phx
    jsl bullet_explode_l
    plx
    sec
    rtl
@direct:
    lda b_dmg,y
    sta.b t5
    ; scanned enemies take double damage
    lda e_mark,x
    beq @nm
    asl.b t5
@nm:
    lda e_type,x
    cmp #ET_BOSS
    bne @nb
    jsl boss_damage
    bra @after
@nb:
    lda e_hp,x
    sec
    sbc.b t5
    beq @dead
    bmi @dead
    sta e_hp,x
    lda #4
    sta e_flash,x
    ; knockback
    lda b_vx,y
    bmi @kl
    lda e_x,x
    clc
    adc #16
    bra @ks
@kl:
    lda e_x,x
    sec
    sbc #16
@ks:
    sta e_x,x
    phx
    lda #SFX_HIT
    ldx #0
    jsl sfx_play
    plx
    bra @after
@dead:
    stz e_hp,x
    lda e_kind,x
    and #$00FF
    cmp #BEH_EXPLODE
    bne @kd
    stx cur_ent
    jsl enemy_explode
    bra @after
@kd:
    jsl kill_enemy
@after:
    ; spark
    lda.b t2
    sta.b t0
    lda.b t3
    sta.b t1
    lda #FX_SPARK
    jsl fx_spawn
    ldy tmp_a
    lda b_flag,y
    and #$0001
    bne @pierce
    sec
    rtl
@pierce:
    clc
    rtl
hit_objective:
    ldx #0
@l:
    lda a_type,x
    cmp #AO_OBJECTIVE
    bne @n
    lda a_x,x
    jsr sar4
    sec
    sbc.b t2
    jsr absa
    cmp #12
    bcs @n
    ldy tmp_a
    lda obj_prog
    clc
    adc b_dmg,y
    sta obj_prog
    cmp obj_need
    bcc @h
    lda #1
    sta obj_done
    stz a_type,x
    lda a_x,x
    jsr sar4
    sta.b t0
    lda #170
    sta.b t1
    lda #FX_EXPLO
    jsl fx_spawn
    lda #SFX_EXPLODE
    ldx #0
    jsl sfx_play
@h:
    sec
    rts
@n:
    inx
    inx
    cpx #MAXA*2
    bne @l
    clc
    rts
bullet_explode_l:
    rep #$30
    ldy tmp_a
    jsl bullet_explode_far
    rtl

; enemy bullet vs soldiers
bullet_vs_soldiers:
    rep #$30
    ldy tmp_a
    lda b_x,y
    jsr sar4
    sta.b t2
    lda b_y,y
    jsr sar4
    sta.b t3
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_down,x
    bne @n
    lda e_x,x
    jsr sar4
    sec
    sbc.b t2
    jsr absa
    cmp #7
    bcs @n
    lda e_y,x
    jsr sar4
    sec
    sbc.b t3
    bmi @n
    cmp #30
    bcs @n
    lda b_dmg,y
    jsl damage_soldier_l
    sec
    rtl
@n:
    inx
    inx
    cpx #8
    bne @l
    clc
    rtl
; Reloaded PvP: player bullet hits soldiers of other teams (or all if friendly fire)
bullet_vs_soldiers_pvp:
    ldy tmp_a
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_respawn,x
    bne @n
    txa
    cmp b_own,y
    beq @n
    lda rl_ff
    bne @any
    phx
    lda b_own,y
    tax
    lda s_team,x
    plx
    cmp s_team,x
    beq @n
@any:
    lda e_x,x
    jsr sar4
    sec
    sbc.b t2
    jsr absa
    cmp #8
    bcs @n
    lda e_y,x
    jsr sar4
    sec
    sbc.b t3
    clc
    adc #8
    cmp #20
    bcs @n
    lda b_own,y
    sta s_last_hit,x
    lda b_flag,y
    and #$0002
    beq @d
    phx
    jsl bullet_explode_l
    plx
    sec
    rtl
@d:
    lda b_dmg,y
    jsl damage_soldier_l
    sec
    rtl
@n:
    inx
    inx
    cpx #8
    bne @l
    clc
    rtl

; area_damage: soldier cur_sol rush: t5 = range px, t6 = dmg (enemies in front)
area_damage:
    rep #$30
    ldx cur_sol
    lda e_x,x
    sta.b t2
    lda e_y,x
    sta.b t3
    lda cur_sol
    sta.b t7
blast_at:       ; t2,t3 (12.4) centre, t4 radius px, t6 damage, t7 owner
    rep #$30
    lda.b t4
    asl a
    asl a
    asl a
    asl a
    sta.b t4
    lda mode
    cmp #3
    beq @pvp
    ldx #E_FIRST
@l:
    lda e_type,x
    cmp #ET_ENEMY
    beq @t
    cmp #ET_BOSS
    bne @n
@t:
    lda e_x,x
    sec
    sbc.b t2
    jsr absa
    cmp.b t4
    bcs @n
    lda e_y,x
    sec
    sbc.b t3
    jsr absa
    cmp.b t4
    bcs @n
    lda e_type,x
    cmp #ET_BOSS
    bne @en
    lda.b t6
    sta.b t5
    jsl boss_damage
    bra @n
@en:
    lda e_hp,x
    sec
    sbc.b t6
    beq @k
    bmi @k
    sta e_hp,x
    lda #6
    sta e_flash,x
    bra @n
@k:
    phx
    jsl kill_enemy
    plx
@n:
    inx
    inx
    cpx #MAXE*2
    bne @l
    rtl
@pvp:
    ldx #0
@pl:
    lda e_type,x
    beq @pn
    txa
    cmp.b t7
    beq @pn
    lda e_x,x
    sec
    sbc.b t2
    jsr absa
    cmp.b t4
    bcs @pn
    lda e_y,x
    sec
    sbc.b t3
    jsr absa
    cmp.b t4
    bcs @pn
    lda.b t7
    sta s_last_hit,x
    lda.b t6
    jsl damage_soldier_l
@pn:
    inx
    inx
    cpx #8
    bne @pl
    rtl
; freeze grenade: t2,t3 centre
freeze_at:
    rep #$30
    ldx #E_FIRST
@l:
    lda e_type,x
    cmp #ET_ENEMY
    bne @n
    lda e_x,x
    sec
    sbc.b t2
    jsr absa
    cmp #(44<<4)
    bcs @n
    lda e_y,x
    sec
    sbc.b t3
    jsr absa
    cmp #(44<<4)
    bcs @n
    lda #180
    sta e_freeze,x
@n:
    inx
    inx
    cpx #MAXE*2
    bne @l
    lda mode
    cmp #3
    bne @d
    ; Reloaded: freezes enemy soldiers
    ldx #0
@s:
    lda e_type,x
    beq @sn
    lda e_x,x
    sec
    sbc.b t2
    jsr absa
    cmp #(40<<4)
    bcs @sn
    lda e_y,x
    sec
    sbc.b t3
    jsr absa
    cmp #(40<<4)
    bcs @sn
    lda #90
    sta e_freeze,x
@sn:
    inx
    inx
    cpx #8
    bne @s
@d:
    rtl

; pickups (FX salvage/health): fx index tmp_a
pickup_check:
    rep #$30
    ldx tmp_a
    ldy #0
@l:
    lda e_type,y
    beq @n
    lda s_ctrl,y
    cmp #5
    bcs @n
    lda e_x,y
    jsr sar4
    sec
    sbc f_x,x
    jsr absa
    cmp #12
    bcs @n
    lda e_y,y
    jsr sar4
    sec
    sbc f_y,x
    clc
    adc #4
    cmp #36
    bcs @n
    ; collect
    lda f_type,x
    cmp #FX_HEALTH
    beq @hp
    jsl rand
    and #$0003
    asl a
    tay
    lda salv_mission,y
    inc a
    sta salv_mission,y
    bra @c
@hp:
    lda e_hp,y
    clc
    adc #30
    cmp e_hpmax,y
    bcc @s
    lda e_hpmax,y
@s:
    sta e_hp,y
@c:
    stz f_type,x
    lda #SFX_PICKUP
    ldx #0
    jsl sfx_play
    rtl
@n:
    iny
    iny
    cpy #8
    bne @l
    rtl

; ------------------------------------------------------------------ AI soldier (Mercer / Reloaded bots)
ai_soldier:
    rep #$30
    jsr ai_soldier_in
    rtl
ai_soldier_in:
    ldx cur_sol
    stz s_btn,x
    stz s_btnn,x
    lda mode
    cmp #3
    bne @camp
    jmp ai_bot
@camp:
    stx cur_ent
    lda #$00FF
    sta.b t9
    ; revive priority: a downed human?
    lda s_down
    beq @nrv
    cmp #$7FFF
    beq @nrv
    lda e_x
    sec
    sbc e_x,x
    jsr sar4
    sta.b t0
    jmp @follow_dx
@nrv:
    ; nearest enemy
    jsr nearest_enemy
    lda tmp_c
    bmi @follow
    ; face it and shoot when within 200px
    lda.b t0
    jsr absa
    cmp #200
    bcs @follow
    lda.b t0
    bmi @fl
    lda #BTN_B
    sta s_btn,x
    lda e_face,x
    beq @shoot
    lda #(BTN_B|BTN_RIGHT)
    sta s_btn,x
    bra @shoot
@fl:
    lda #BTN_B
    sta s_btn,x
    lda e_face,x
    bne @shoot
    lda #(BTN_B|BTN_LEFT)
    sta s_btn,x
@shoot:
    ; jump over close threats, use skill when crowded
    lda.b t0
    jsr absa
    cmp #24
    bcs @nj
    lda ai_frame
    and #$001F
    bne @nj
    lda #BTN_A
    sta s_btnn,x
@nj:
    lda s_skillcd,x
    bne @ns
    lda.b t0
    jsr absa
    cmp #40
    bcs @ns
    lda #BTN_R
    ora s_btnn,x
    sta s_btnn,x
@ns:
    rts
@follow:
    ; stay ~40px behind P1
    lda e_x
    sec
    sbc e_x,x
    jsr sar4
    sta.b t0
    lda e_face
    beq @behind
    lda.b t0
    clc
    adc #40
    bra @fd
@behind:
    lda.b t0
    sec
    sbc #40
@fd:
    sta.b t0
@follow_dx:
    lda.b t0
    jsr absa
    cmp #8
    bcc @idle
    lda.b t0
    bmi @gl
    lda #BTN_RIGHT
    sta s_btn,x
    rts
@gl:
    lda #BTN_LEFT
    sta s_btn,x
@idle:
    rts
nearest_enemy:  ; from soldier X: tmp_c = enemy index, t0 = dx px, t1 = dy
    lda #$FFFF
    sta tmp_c
    lda #$7FFF
    sta.b t8
    ldy #E_FIRST
@l:
    lda e_type,y
    cmp #ET_ENEMY
    beq @t
    cmp #ET_BOSS
    bne @n
@t:
    lda e_x,y
    sec
    sbc e_x,x
    jsr absa
    cmp.b t8
    bcs @n
    sta.b t8
    sty tmp_c
@n:
    iny
    iny
    cpy #MAXE*2
    bne @l
    ldy tmp_c
    bmi @x
    lda e_x,y
    sec
    sbc e_x,x
    jsr sar4
    sta.b t0
    lda e_y,y
    sec
    sbc e_y,x
    jsr sar4
    sta.b t1
@x:
    rts
; Reloaded bot: hunt nearest enemy soldier, strafe, shoot when lined up
ai_bot:
    ldx cur_sol
    stx cur_ent
    lda rl_mode
    cmp #2
    bne @tdm
    lda #$00FF
    sta.b t9
    bra @f
@tdm:
    lda s_team,x
    sta.b t9
@f:
    jsr nearest_soldier
    ldx cur_sol
    lda tmp_c
    bpl @tg
    rts
@tg:
    ; desired facing toward target (8-dir)
    lda.b t0
    sta.b t5
    lda.b t1
    sta.b t6
    ; dir signs with dead zone 10
    lda.b t5
    jsr dz
    sta tmp_a
    lda.b t6
    jsr dz
    sta tmp_b
    ; distance
    lda.b t5
    jsr absa
    sta.b t7
    lda.b t6
    jsr absa
    clc
    adc.b t7
    sta.b t7
    ; buttons: move toward if far, away if very close; strafe sideways using frame parity
    stz.b t8
    lda.b t7
    cmp #70
    bcc @close
    lda tmp_a
    jsr dir_btn_x
    ora.b t8
    sta.b t8
    lda tmp_b
    jsr dir_btn_y
    ora.b t8
    sta.b t8
    bra @aim
@close:
    lda ai_frame
    and #$0040
    beq @sa
    lda #BTN_UP
    bra @sb
@sa:
    lda #BTN_DOWN
@sb:
    sta.b t8
@aim:
    ; lined up? |dx|<12 or |dy|<12 or ||dx|-|dy||<12
    lda.b t5
    jsr absa
    cmp #12
    bcc @fire
    lda.b t6
    jsr absa
    cmp #12
    bcc @fire
    lda.b t5
    jsr absa
    sta.b t9
    lda.b t6
    jsr absa
    sec
    sbc.b t9
    jsr absa
    cmp #12
    bcs @nof
@fire:
    ; set facing directly toward target and shoot
    lda tmp_a
    sta.b t1
    lda tmp_b
    sta.b t2
    jsr dir8
    ldx cur_sol
    sta e_face,x
    lda.b t8
    ora #BTN_B
    sta.b t8
@nof:
    ldx cur_sol
    lda.b t8
    sta s_btn,x
    ; occasional skill / gadget
    lda ai_frame
    and #$00FF
    cmp #17
    bne @ng
    lda #BTN_R
    sta s_btnn,x
@ng:
    cmp #133
    bne @nx
    lda.b t7
    cmp #90
    bcs @nx
    lda #BTN_X
    sta s_btnn,x
@nx:
    rts
dz:
    cmp #$8000
    bcs @neg
    cmp #10
    bcc @z
    lda #1
    rts
@neg:
    cmp #$FFF6
    bcs @z
    lda #$FFFF
    rts
@z:
    lda #0
    rts
dir_btn_x:
    beq @z
    bmi @l
    lda #BTN_RIGHT
    rts
@l:
    lda #BTN_LEFT
    rts
@z:
    lda #0
    rts
dir_btn_y:
    beq @z
    bmi @u
    lda #BTN_DOWN
    rts
@u:
    lda #BTN_UP
    rts
@z:
    lda #0
    rts

; ------------------------------------------------------------------ bosses
boss_start:
    rep #$30
    ldx #BOSS_E
    lda #ET_BOSS
    sta e_type,x
    lda #$00FF
    sta e_slot,x
    lda boss_idx
    asl a
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l boss_tab,x
    plx
    ; boss: +5/8 hp per extra player
    sta.b t0
    lsr a
    sta.b t1
    lsr a
    lsr a
    clc
    adc.b t1
    sta.b t1
    lda.b t0
    ldy players
@s:
    cpy #2
    bcc @sd
    clc
    adc.b t1
    dey
    bra @s
@sd:
    sta e_hp,x
    sta e_hpmax,x
    sta boss_hpmax
    ; size from table
    lda boss_idx
    asl a
    tay
    phx
    tyx
    lda.l boss_wtab,x
    plx
    sta e_w,x
    phx
    tyx
    lda.l boss_htab,x
    plx
    sta e_h,x
    lda mode
    cmp #1
    bne @td
    lda cam_x
    clc
    adc #210
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    lda #(GROUND<<4)
    sta e_y,x
    bra @c
@td:
    lda m3d_on
    beq @td0
    jsl m3_boss_pos_l
    rep #$30
    bra @c
@td0:
    lda #(128<<4)
    sta e_x,x
    lda #(80<<4)
    sta e_y,x
@c:
    lda #1
    sta e_face,x
    stz e_state,x
    lda #90
    sta e_timer,x
    stz boss_phase
    stz boss_atk
    lda #1
    sta boss_active
    lda #MUS_BOSS
    jsl music_play
    lda #SFX_BOSSROAR
    ldx #0
    jsl sfx_play
    lda #20
    sta shake_timer
    ; codex boss bit
    lda boss_idx
    clc
    adc #4
    asl a
    tax
    lda.l bit16_tab,x
    ora sv_codex+2
    sta sv_codex+2
    ; radio: boss line (4th radio entry)
    lda mission
    asl a
    asl a
    asl a
    clc
    adc #6
    tax
    lda.l mis_radio_ptrs,x
    sta.b ptr0
    lda #(mis_radio_ptrs >> 16)
    sta.b ptr0+2
    lda.b [ptr0]
    and #$00FF
    tax
    lda.b ptr0
    inc a
    jsl radio_say
    rtl
boss_wtab:  ; half widths px
    .dw BOSS0_W*4, BOSS1_W*4, BOSS2_W*4, BOSS3_W*4, BOSS4_W*4, BOSS5_W*4, BOSS6_W*4, BOSS7_W*4
boss_htab:
    .dw BOSS0_H*8, BOSS1_H*8, BOSS2_H*8, BOSS3_H*8, BOSS4_H*8, BOSS5_H*8, BOSS6_H*8, BOSS7_H*8

boss_damage:    ; X = boss, t5 = damage
    rep #$30
    lda e_state,x
    cmp #$00FE
    beq @no
    ; vulnerable (rest) doubles damage
    lda boss_atk
    cmp #6
    bne @nv
    asl.b t5
@nv:
    lda #1
    sta boss_hurt
    lda e_hp,x
    sec
    sbc.b t5
    beq @dead
    bmi @dead
    sta e_hp,x
    lda #3
    sta e_flash,x
    ; phase 2 at half health
    lda boss_phase
    bne @no
    lda boss_hpmax
    lsr a
    cmp e_hp,x
    bcc @no
    lda #1
    sta boss_phase
    sta alarm
    lda #SFX_BOSSROAR
    phx
    ldx #0
    jsl sfx_play
    plx
@no:
    rtl
@dead:
    stz e_hp,x
    stz e_type,x
    stz boss_active
    stz alarm
    ; big explosion chain
    lda e_x,x
    jsr sar4
    sta.b t0
    lda e_y,x
    jsr sar4
    sec
    sbc #20
    sta.b t1
    lda #FX_EXPLO
    jsl fx_spawn
    lda.b t0
    clc
    adc #16
    sta.b t0
    lda #FX_EXPLO
    jsl fx_spawn
    lda.b t1
    sec
    sbc #14
    sta.b t1
    lda #FX_EXPLO
    jsl fx_spawn
    lda #SFX_EXPLODE
    ldx #0
    jsl sfx_play
    lda #SFX_DIE_BOSS       ; the boss goes down with its slime death roar
    ldx #0
    jsl sfx_play
    lda #30
    sta shake_timer
    lda #7
    ldx #0
    jsl fx_flash
    ; clear remaining enemies
    ldx #E_FIRST
@cl:
    lda e_type,x
    cmp #ET_ENEMY
    bne @cn
    phx
    jsl kill_enemy
    plx
@cn:
    inx
    inx
    cpx #MAXE*2
    bne @cl
    stz spawn_qn
    lda #1
    sta mission_over
    lda #200
    sta over_timer
    lda #MUS_VICTORY
    jsl music_play
    lda #(str_extraction & $FFFF)
    ldx #3
    jsl radio_say_any
    rtl

radio_say_any:
    rep #$30
    jsl radio_say
    rtl

boss_update:
    rep #$30
    lda boss_active
    bne @go
    rtl
@go:
    ldx #BOSS_E
    stx cur_ent
    lda e_flash,x
    beq @f
    dec e_flash,x
@f:
    lda #$00FF
    sta.b t9
    jsr nearest_soldier
    ldx cur_ent
    lda tmp_c
    bpl @t
    rtl
@t:
    lda e_timer,x
    beq @next
    dec e_timer,x
    jsr boss_attack_tick
    rtl
@next:
    ; choose next attack from pattern (phase table)
    stz boss_hurt
    lda #$0000
    sta e_state,x
    lda boss_idx
    asl a
    asl a
    asl a
    asl a
    sta.b t4
    lda boss_phase
    asl a
    asl a
    clc
    adc.b t4
    sta.b t4
    lda boss_t
    inc a
    and #$0003
    sta boss_t
    clc
    adc.b t4
    clc
    adc #2
    tay
    phx
    tyx
    lda.l boss_tab,x
    plx
    and #$00FF
    sta boss_atk
    ; duration per attack (phase 2 faster)
    asl a
    tay
    phx
    tyx
    lda.l atk_len,x
    plx
    ldy boss_phase
    beq @d
    sta.b t4
    lsr a
    lsr a
    eor #$FFFF
    sec
    adc.b t4
@d:
    sta e_timer,x
    stz boss_dir
    lda.b t0
    bpl @fr
    lda #1
    sta boss_dir
    sta e_face,x
    bra @st
@fr:
    stz e_face,x
@st:
    ; attack entry effects
    lda boss_atk
    cmp #2
    bne @n2
    ; summon minions
    lda mission
    asl a
    asl a
    asl a
    asl a
    tax
    lda.l mis_tab+4,x
    and #$00FF
    pha
    lda #0
    sta tmp_a
    pla
    pha
    jsl spawn_enemy
    lda #1
    sta tmp_a
    pla
    jsl spawn_enemy
    lda #SFX_INFECTED
    ldx #0
    jsl sfx_play
    ldx #BOSS_E
    stx cur_ent
@n2:
    lda boss_atk
    cmp #4
    bne @n4
    lda #$00FE
    sta e_state,x           ; burrow: invisible + immune
    lda #SFX_EXPLODE
    phx
    ldx #0
    jsl sfx_play
    plx
@n4:
    lda boss_atk
    cmp #9
    bne @n9
    ; teleport to the other side of the target
    lda #FX_SPARK
    jsr fx_here
    ldx cur_ent
    ldy tmp_c
    lda e_x,y
    ldy boss_dir
    beq @tr
    clc
    adc #(80<<4)
    bra @tp
@tr:
    sec
    sbc #(80<<4)
@tp:
    sta e_x,x
    jsr boss_clamp
    lda boss_dir
    eor #1
    sta e_face,x
    lda #SFX_ALIEN
    phx
    ldx #0
    jsl sfx_play
    plx
@n9:
    rtl
atk_len:
    .dw 80, 70, 60, 80, 110, 90, 100, 90, 80, 70
boss_clamp:
    ldx cur_ent
    lda mode
    cmp #1
    bne @td
    lda cam_x
    clc
    adc #24
    asl a
    asl a
    asl a
    asl a
    cmp e_x,x
    bcc @c1
    sta e_x,x
@c1:
    lda cam_x
    clc
    adc #232
    asl a
    asl a
    asl a
    asl a
    cmp e_x,x
    bcs @c2
    sta e_x,x
@c2:
    rts
@td:
    lda m3d_on
    beq @tdc
    jsl m3_clamp_l
    rep #$30
    rts
@tdc:
    lda e_x,x
    cmp #(28<<4)
    bcs @t1
    lda #(28<<4)
    sta e_x,x
@t1:
    cmp #(228<<4)
    bcc @t2
    lda #(228<<4)
    sta e_x,x
@t2:
    lda e_y,x
    cmp #(60<<4)
    bcs @t3
    lda #(60<<4)
    sta e_y,x
@t3:
    cmp #(200<<4)
    bcc @t4
    lda #(200<<4)
    sta e_y,x
@t4:
    rts

; per-frame behaviour of the running attack
boss_attack_tick:
    ldx cur_ent
    lda boss_atk
    asl a
    tay
    phx
    tyx
    lda.l atk_tab,x
    plx
    sta.b t7
    jmp (t7)
atk_tab:
    .dw atk_charge, atk_slam, atk_idle, atk_shoot, atk_burrow, atk_drop, atk_rest, atk_regen, atk_sonic, atk_shoot
; 0 CHARGE: windup 30 frames (tell), then dash
atk_charge:
    lda e_timer,x
    cmp #50
    bcs @tell
    lda e_face,x
    beq @r
    lda e_x,x
    sec
    sbc #56
    bra @s
@r:
    lda e_x,x
    clc
    adc #56
@s:
    sta e_x,x
    lda mode
    cmp #1
    beq @side
    ldy tmp_c
    lda e_y,y
    cmp e_y,x
    bcc @up
    lda e_y,x
    clc
    adc #24
    bra @sy
@up:
    lda e_y,x
    sec
    sbc #24
@sy:
    sta e_y,x
@side:
    jsr boss_clamp
    jsr boss_contact
    rts
@tell:
    rts
; 1 SLAM: hop then shockwaves both directions on landing
atk_slam:
    lda e_timer,x
    cmp #40
    bne @n
    lda #SFX_EXPLODE
    phx
    ldx #0
    jsl sfx_play
    plx
    lda #16
    sta shake_timer
    lda #8
    sta.b t7
    lda #128
    jsr boss_wave
    lda #-128 & $FFFF
    jsr boss_wave
@n:
    rts
atk_idle:
    jsr boss_contact
    rts
; 3 SHOOT: spread of projectiles
atk_shoot:
    lda e_timer,x
    and #$000F
    bne @n
    stz.b t8
    lda #5
    sta.b t7
    jsr boss_shot
@n:
    jsr boss_contact
    rts
; 4 BURROW: hidden, emerges under target at the end
atk_burrow:
    lda e_timer,x
    cmp #20
    bne @n
    ldy tmp_c
    lda e_x,y
    sta e_x,x
    lda #FX_SMOKE
    jsr fx_here
    ldx cur_ent
@n:
    lda e_timer,x
    cmp #2
    bne @x
    stz e_state,x
    lda #SFX_BOSSROAR
    phx
    ldx #0
    jsl sfx_play
    plx
    lda #14
    sta shake_timer
    jsr boss_contact_big
@x:
    rts
; 5 DROP: rise and fall on target
atk_drop:
    lda e_timer,x
    cmp #40
    bcc @fall
    ; rise / track
    lda e_y,x
    cmp #(110<<4)
    bcc @tr
    sec
    sbc #48
    sta e_y,x
@tr:
    ldy tmp_c
    lda e_x,y
    sta e_x,x
    rts
@fall:
    lda e_y,x
    clc
    adc #64
    cmp #(GROUND<<4)
    bcc @s
    lda mode
    cmp #1
    bne @s
    lda #(GROUND<<4)
@s:
    sta e_y,x
    lda e_timer,x
    cmp #20
    bne @x
    lda #12
    sta shake_timer
    jsr boss_contact_big
@x:
    rts
; 6 REST: vulnerable window
atk_rest:
    lda mode
    cmp #1
    bne @x
    lda #(GROUND<<4)
    sta e_y,x
@x:
    rts
; 7 REGEN: heal unless hurt during the window
atk_regen:
    lda e_timer,x
    and #$000F
    bne @x
    lda boss_hurt
    bne @x
    lda e_hp,x
    clc
    adc #20
    cmp e_hpmax,x
    bcc @s
    lda e_hpmax,x
@s:
    sta e_hp,x
    lda #FX_HEAL
    jsr fx_here
@x:
    rts
; 8 SONIC: ground-hugging sonic waves (jump over them)
atk_sonic:
    lda e_timer,x
    and #$001F
    cmp #10
    bne @x
    lda #SFX_SONIC
    phx
    ldx #0
    jsl sfx_play
    plx
    lda #6
    sta.b t7
    lda e_face,x
    beq @r
    lda #-96 & $FFFF
    bra @w
@r:
    lda #96
@w:
    jsr boss_wave
@x:
    rts
; spawn a ground wave bullet with velocity A, sprite type t7
boss_wave:
    sta.b t6
    jsl alloc_bullet_l
    bcs @x
    ldx cur_ent
    lda e_x,x
    sta b_x,y
    lda e_y,x
    sec
    sbc #(6<<4)
    sta b_y,y
    lda.b t6
    sta b_vx,y
    lda #0
    sta b_vy,y
    sta b_flag,y
    lda.b t7
    sta b_type,y
    lda #80
    sta b_life,y
    lda #18
    sta b_dmg,y
    lda #$10
    sta b_own,y
@x:
    ldx cur_ent
    rts
boss_shot:
    lda #$FFD0
    sta tmp_d
@l:
    jsl alloc_bullet_l
    bcs @x
    ldx cur_ent
    lda e_x,x
    sta b_x,y
    lda e_y,x
    sec
    sbc e_h,x
    clc
    adc #0
    lda e_y,x
    sec
    sbc #(24<<4)
    sta b_y,y
    lda.b t0
    bmi @lft
    lda #56
    bra @v
@lft:
    lda #-56 & $FFFF
@v:
    sta b_vx,y
    lda tmp_d
    sta b_vy,y
    lda #0
    sta b_flag,y
    lda.b t7
    sta b_type,y
    lda #90
    sta b_life,y
    lda #12
    sta b_dmg,y
    lda #$10
    sta b_own,y
    lda tmp_d
    clc
    adc #$0018
    sta tmp_d
    cmp #$0040
    bne @l
@x:
    lda #SFX_SPIT
    ldx #0
    jsl sfx_play
    ldx cur_ent
    rts
boss_contact:
    ; touching soldiers takes damage
    lda #20
    sta.b t6
    bra bc_go
boss_contact_big:
    lda #34
    sta.b t6
bc_go:
    ldx cur_ent
    ldy #0
@l:
    lda e_type,y
    beq @n
    lda e_x,y
    sec
    sbc e_x,x
    jsr sar4
    jsr absa
    cmp e_w,x
    bcs @n
    lda e_y,y
    sec
    sbc e_y,x
    jsr sar4
    jsr absa
    cmp e_h,x
    bcs @n
    phy
    tyx
    lda.b t6
    jsl damage_soldier_l
    ply
    ldx cur_ent
@n:
    iny
    iny
    cpy #8
    bne @l
    rts

; ------------------------------------------------------------------ HUD row 2 / announcements
hud_row2:
    rep #$30
    lda mode
    cmp #3
    bne @camp
    jmp rl_hud
@camp:
    ; objective / wave (row redrawn from scratch)
    lda #2
    sta.b t0
    lda #1
    sta.b t1
    jsl text_clear_rows_hud
    lda boss_active
    beq @nb
    ; boss bar
    PRINT 0, 2, $2400, str_boss_hud
    lda boss_hpmax
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    tax
    lda e_hp+BOSS_E
    jsr div_wide
    sta.b t5                ; 0..32 half-segments over 16 tiles
    lda #6
    sta.b t0
    lda #2
    sta.b t1
    ldy #0
@seg:
    lda.b t5
    cmp #2
    bcs @f
    cmp #1
    beq @h
    lda #$240B
    bra @p
@h:
    lda #$240A
    bra @p
@f:
    lda #$2409
@p:
    phy
    jsl put_tile
    ply
    lda.b t5
    sec
    sbc #2
    bpl @s
    lda #0
@s:
    sta.b t5
    inc.b t0
    iny
    cpy #16
    bne @seg
    rtl
@nb:
    lda sect_state
    cmp #2
    bne @wave
    PRINT 0, 2, $2C00, str_obj_hud
    lda mission
    asl a
    tax
    lda.l mis_obj_ptrs,x
    sta.b ptr0
    lda #(mis_obj_ptrs >> 16)
    sta.b ptr0+2
    lda #5
    sta.b t0
    lda #2
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    lda obj_need
    beq @r
    lda obj_need
    lsr a
    lsr a
    lsr a
    inc a
    tax
    lda obj_prog
    jsr div_wide            ; 0..8
    sta.b t5
    lda #24
    sta.b t0
    ldy #0
@ob:
    lda #$240B
    cpy.b t5
    bcs @op
    lda #$2C09
@op:
    phy
    jsl put_tile
    ply
    inc.b t0
    iny
    cpy #8
    bne @ob
@r:
    rtl
@wave:
    lda go_arrow
    beq @w
    PRINT 0, 2, $2800, str_move_out
    rtl
@w:
    lda m3_stealth
    beq @w2
    PRINT 0, 2, $2000, str_covert_tag   ; no waves on covert ops
    bra @wn
@w2:
    PRINT 0, 2, $2000, str_wave_hud
    lda #6
    sta.b t0
    lda #2
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    lda wave
    inc a
    cmp #4
    bcc @wv
    lda #3
@wv:
    jsl print_num
    PRINT 9, 2, $2000, str_wave_of
@wn:
    lda mission
    asl a
    tax
    lda.l mis_name_ptrs,x
    sta.b ptr0
    lda #(mis_name_ptrs >> 16)
    sta.b ptr0+2
    lda #15
    sta.b t0
    lda #2
    sta.b t1
    lda #$2800
    sta.b t2
    jsl print
    rtl
; 16-bit A / 16-bit X (software)
div_wide:
    sta.b t8
    stx.b t9
    lda #0
    ldy #0
    lda.b t9
    beq @z
    lda.b t8
@l:
    cmp.b t9
    bcc @d
    sec
    sbc.b t9
    iny
    bra @l
@d:
    tya
    rts
@z:
    lda #0
    rts

; ------------------------------------------------------------------ drawing (OAM)
draw_all:
    rep #$30
    ; soldiers
    ldx #0
@s:
    stx cur_ent
    lda e_type,x
    beq @sn
    lda s_respawn,x
    bne @sn
    jsr draw_soldier
@sn:
    ldx cur_ent
    inx
    inx
    cpx #8
    bne @s
    ; boss
    lda boss_active
    beq @nb
    jsr draw_boss
@nb:
    ; enemies
    ldx #E_FIRST
@e:
    stx cur_ent
    lda e_type,x
    cmp #ET_ENEMY
    bne @en
    jsr draw_enemy
@en:
    ldx cur_ent
    inx
    inx
    cpx #MAXE*2
    bne @e
    jsr draw_allies
    jsr draw_bullets
    jsr draw_fx
    ; GO arrow
    lda go_arrow
    beq @ng
    lda.b frame
    and #$0010
    beq @ng
    lda #224
    sta.b t0
    lda #96
    sta.b t1
    lda #(FXT_ARROW|$0100|$3C00)
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
@ng:
    rtl

; screen coords of entity X -> t0 (x), t1 (y feet). carry set if offscreen
ent_screen:
    lda e_x,x
    jsr sar4
    sec
    sbc cam_x
    sta.b t0
    cmp #288
    bcc @ok
    cmp #$FFE0
    bcs @ok
    sec
    rts
@ok:
    lda e_y,x
    jsr sar4
    sta.b t1
    clc
    rts
draw_soldier:
    ldx cur_ent
    lda s_inv,x
    beq @vis
    lda.b frame
    and #$0002
    beq @vis
    rts
@vis:
    jsr ent_screen
    bcc @on
    rts
@on:
    ldx cur_ent
    ; attributes: slot tile, palette, flip, prio 3
    lda e_slot,x
    asl a
    tay
    phx
    tyx
    lda.l slot_tile_l,x
    plx
    sta.b t4
    lda e_pal,x
    lda e_freeze,x
    beq @np
    lda #7
    bra @pp
@np:
    lda e_pal,x
@pp:
    asl a
    xba
    ora #$3000
    sta.b t5
    lda mode
    cmp #1
    bne @td
    lda e_face,x
    beq @nf
    lda.b t5
    ora #$4000
    sta.b t5
@nf:
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #32
    sta.b t1
    lda.b t4
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    lda.b t1
    clc
    adc #16
    sta.b t1
    lda.b t4
    clc
    adc #32
    ora.b t5
    sta.b t2
    jsl oam_put
    rts
@td:
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #8
    sta.b t1
    lda.b t4
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    ; team marker in Reloaded: small dot above head showing team colour
    rts
slot_tile_l:
    .dw 0,2,4,6,8,10,12,14,64,66,68,70,72,74,76,78
draw_enemy:
    ldx cur_ent
    ; stalker: mostly invisible until close
    lda e_kind,x
    and #$00FF
    cmp #BEH_STALK
    bne @vis
    lda e_state,x
    cmp #1
    beq @vis
    lda.b frame
    and #$000F
    beq @vis
    jsr nearest_soldier_dist
    cmp #56
    bcc @vis
    rts
@vis:
    jsr ent_screen
    bcc @on
    rts
@on:
    ldx cur_ent
    lda e_slot,x
    asl a
    tay
    phx
    tyx
    lda.l slot_tile_l,x
    plx
    sta.b t4
    ; palette swap: flash (hit) -> 4, frozen -> 5
    lda e_freeze,x
    beq @nfz
    lda #7
    bra @pal
@nfz:
    lda e_flash,x
    beq @nfl
    lda #6
    bra @pal
@nfl:
    lda e_pal,x
@pal:
    asl a
    xba
    ora #$3000
    sta.b t5
    lda mode
    cmp #1
    beq @side
    ; top-down 16x16
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #8
    sta.b t1
    lda.b t4
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    bra @mark
@side:
    lda e_face,x
    beq @nf
    lda.b t5
    ora #$4000
    sta.b t5
@nf:
    lda e_kind,x
    and #$00FF
    cmp #BEH_BRUTE
    beq @wide
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #32
    sta.b t1
    lda.b t4
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    lda.b t1
    clc
    adc #16
    sta.b t1
    lda.b t4
    clc
    adc #32
    ora.b t5
    sta.b t2
    jsl oam_put
    bra @mark
@wide:
    ; two columns (slot k left, k+1 right); swapped when flipped
    lda.b t0
    sec
    sbc #16
    sta.b t0
    lda.b t1
    sec
    sbc #32
    sta.b t1
    lda.b t5
    and #$4000
    beq @wn
    lda.b t4
    clc
    adc #2
    bra @wl
@wn:
    lda.b t4
@wl:
    sta.b t6
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    lda.b t1
    clc
    adc #16
    sta.b t1
    lda.b t6
    clc
    adc #32
    ora.b t5
    sta.b t2
    jsl oam_put
    lda.b t0
    clc
    adc #16
    sta.b t0
    lda.b t5
    and #$4000
    beq @wn2
    lda.b t4
    bra @wl2
@wn2:
    lda.b t4
    clc
    adc #2
@wl2:
    sta.b t6
    clc
    adc #32
    ora.b t5
    sta.b t2
    jsl oam_put
    lda.b t1
    sec
    sbc #16
    sta.b t1
    lda.b t6
    ora.b t5
    sta.b t2
    jsl oam_put
@mark:
    ; scan marker
    ldx cur_ent
    lda e_mark,x
    beq @x
    lda.b frame
    and #$0001
    beq @x
    jsr ent_screen
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #48
    sta.b t1
    lda #(FXT_SCAN|$0100|$3E00)
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
@x:
    rts
nearest_soldier_dist:
    lda #$00FF
    sta.b t9
    jsr nearest_soldier
    lda.b t0
    jsr absa
    rts

draw_boss:
    ldx #BOSS_E
    stx cur_ent
    lda e_state,x
    cmp #$00FE
    bne @vis
    ; burrowed: dust only
    rts
@vis:
    jsr ent_screen
    bcc @on
    rts
@on:
    ldx cur_ent
    ; frame: tell frame (1) while charging/telegraphing, else idle bob
    lda e_timer,x
    and #$0010
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t8                ; frame 0/1
    lda boss_idx
    asl a
    tay
    phx
    tyx
    lda.l boss_wt,x
    sta.b t6                ; width in tiles
    lda.l boss_ht,x
    sta.b t7                ; height in tiles
    plx
    ; palette: 3 (alien) / 4 hit flash
    lda e_flash,x
    beq @np
    lda #$3C00              ; pal 6 (hit flash)
    bra @pa
@np:
    lda #$3600              ; pal 3
@pa:
    sta.b t5
    lda e_face,x
    beq @nf
    lda.b t5
    ora #$4000
    sta.b t5
@nf:
    ; top-left screen pos
    lda.b t6
    asl a
    asl a                   ; half width px = w*4
    sta.b t4
    lda.b t0
    sec
    sbc.b t4
    sta tmp_a               ; left x
    lda.b t7
    asl a
    asl a
    asl a
    sta.b t4
    lda.b t1
    sec
    sbc.b t4
    sta tmp_b               ; top y
    ; iterate 16x16 cells
    stz tmp_d               ; row
@row:
    stz.b t9                ; col
@col:
    ; tile = 128 + (8 - h + 2*row)*16 + frame*8 + 2*col
    lda #8
    sec
    sbc.b t7
    clc
    adc tmp_d
    adc tmp_d
    asl a
    asl a
    asl a
    asl a
    clc
    adc #128
    sta.b t2
    lda.b t8
    asl a
    asl a
    asl a
    clc
    adc.b t2
    adc.b t9
    adc.b t9
    sta.b t2
    ; x position (mirrored when flipped)
    lda.b t5
    and #$4000
    beq @nx
    lda.b t6
    lsr a
    dec a
    sec
    sbc.b t9
    bra @cx
@nx:
    lda.b t9
@cx:
    asl a
    asl a
    asl a
    asl a
    clc
    adc tmp_a
    sta.b t0
    lda tmp_d
    asl a
    asl a
    asl a
    asl a
    clc
    adc tmp_b
    sta.b t1
    lda.b t2
    ora.b t5
    sta.b t2
    lda #1
    sta.b t3
    lda.b t5
    pha
    lda.b t6
    pha
    lda.b t7
    pha
    lda.b t8
    pha
    lda.b t9
    pha
    jsl oam_put
    pla
    sta.b t9
    pla
    sta.b t8
    pla
    sta.b t7
    pla
    sta.b t6
    pla
    sta.b t5
    inc.b t9
    lda.b t9
    asl a
    cmp.b t6
    bcc @col
    inc tmp_d
    lda tmp_d
    asl a
    cmp.b t7
    bcc @row
    rts
boss_wt:
    .dw BOSS0_W, BOSS1_W, BOSS2_W, BOSS3_W, BOSS4_W, BOSS5_W, BOSS6_W, BOSS7_W
boss_ht:
    .dw BOSS0_H, BOSS1_H, BOSS2_H, BOSS3_H, BOSS4_H, BOSS5_H, BOSS6_H, BOSS7_H

draw_bullets:
    ldy #0
@l:
    lda b_life,y
    beq @n
    lda b_x,y
    jsr sar4
    sec
    sbc cam_x
    sec
    sbc #4
    sta.b t0
    lda b_y,y
    jsr sar4
    sec
    sbc #4
    sta.b t1
    lda b_type,y
    asl a
    tax
    lda.l bullet_tiles,x
    sta.b t2
    ; tracer orientation
    lda b_type,y
    bne @o
    lda b_vy,y
    beq @hz
    lda b_vx,y
    beq @vt
    lda #(FXT_TRACER_D|$0100|$3C00)
    sta.b t2
    lda b_vx,y
    bpl @o
    lda.b t2
    ora #$4000
    sta.b t2
    bra @o
@vt:
    lda #(FXT_TRACER_V|$0100|$3C00)
    sta.b t2
    bra @o
@hz:
    lda b_vx,y
    bpl @o
    lda.b t2
    ora #$4000
    sta.b t2
@o:
    stz.b t3
    phy
    jsl oam_put
    ply
@n:
    iny
    iny
    cpy #MAXB*2
    bne @l
    rts
bullet_tiles:
    .dw FXT_TRACER_H|$0100|$3C00, FXT_PELLET|$0100|$3C00, FXT_SNIPER|$0100|$3C00, FXT_GRENADE|$0100|$3C00
    .dw FXT_SPIT|$0100|$3C00, FXT_PLASMA|$0100|$3C00, FXT_SONIC|$0100|$3C00, FXT_SPARK|$0100|$3C00, FXT_SPARK|$0100|$3C00

draw_allies:
    ldx #0
@l:
    lda a_type,x
    beq @n
    lda a_x,x
    jsr sar4
    sec
    sbc cam_x
    sec
    sbc #8
    sta.b t0
    lda a_y,x
    jsr sar4
    sec
    sbc #16
    sta.b t1
    lda a_type,x
    asl a
    phx
    tax
    lda.l ally_tiles-2,x
    plx
    sta.b t2
    lda #1
    sta.b t3
    phx
    jsl oam_put
    plx
    ; smoke/poison clouds are bigger: second puff
    lda a_type,x
    cmp #AO_SMOKE
    beq @two
    cmp #AO_POISON
    bne @n
@two:
    lda.b t0
    clc
    adc #12
    sta.b t0
    lda.b t1
    sec
    sbc #6
    sta.b t1
    lda.b t2
    eor #$0002
    sta.b t2
    phx
    jsl oam_put
    plx
@n:
    inx
    inx
    cpx #MAXA*2
    bne @l
    rts
ally_tiles:
    .dw FXT_SENTRY|$0100|$3C00, FXT_SMOKE0|$0100|$3E00, FXT_CRATE|$0100|$3C00, FXT_SMOKE1|$0100|$3C00, FXT_PICKUP_SALVAGE|$0100|$3C00

draw_fx:
    ldx #0
@l:
    lda f_type,x
    bne @t
    jmp @n
@t:
    lda f_x,x
    sec
    sbc cam_x
    sta.b t0
    lda f_y,x
    sta.b t1
    lda f_type,x
    cmp #FX_EXPLO
    bne @ne
    ; explosion: 4 frames (16x16), centred
    lda f_t,x
    lsr a
    lsr a
    lsr a
    and #$0003
    asl a
    clc
    adc #FXT_EXPLO0
    ora #($0100|$3C00)
    sta.b t2
    lda #1
    sta.b t3
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #8
    sta.b t1
    bra @put
@ne:
    asl a
    phx
    tax
    lda.l fx_tiles-2,x
    sta.b t2
    lda.l fx_size-2,x
    plx
    sta.b t3
    beq @sm
    lda.b t0
    sec
    sbc #8
    sta.b t0
    lda.b t1
    sec
    sbc #8
    sta.b t1
    bra @put
@sm:
    lda.b t0
    sec
    sbc #4
    sta.b t0
    lda.b t1
    sec
    sbc #4
    sta.b t1
    ; blood/goo fall
    lda f_type,x
    cmp #FX_GOO+1
    bcs @put
    lda f_t,x
    lsr a
    clc
    adc.b t1
    sta.b t1
@put:
    ; pickups blink before expiring
    lda f_type,x
    cmp #FX_SALVAGE
    bcc @p2
    lda f_t,x
    cmp #480
    bcc @p2
    lda.b frame
    and #$0004
    bne @n
@p2:
    phx
    jsl oam_put
    plx
@n:
    inx
    inx
    cpx #MAXF*2
    beq @d
    jmp @l
@d:
    rts
fx_tiles:
    .dw FXT_EXPLO0|$0100|$3C00, FXT_BLOOD|$0100|$3C00, FXT_GOO|$0100|$3C00, FXT_SPARK|$0100|$3C00, FXT_MUZZLE|$0100|$3C00
    .dw FXT_SMOKE0|$0100|$3E00, FXT_FREEZE_BURST|$0100|$3C00, FXT_HEAL|$0100|$3C00, FXT_SONIC|$0100|$3C00
    .dw FXT_PICKUP_SALVAGE|$0100|$3C00, FXT_PICKUP_HEALTH|$0100|$3C00, FXT_SPARK|$0100|$3C00
fx_size:
    .dw 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0

; ------------------------------------------------------------------ top-down campaign rooms
td_room_init:
    rep #$30
    jsl scene_begin
    ; room index = base (mission 3 -> lab rooms 0-3, mission 6 -> facility rooms 4-7) + room
    lda mission
    cmp #8
    bcc @ncv
    lda #0                  ; covert ops: (TD art from room 0; the 3D level is picked in td_load_room)
    bra @b
@ncv:
    cmp #3
    beq @lab
    cmp #6
    beq @fac
    and #$0001              ; other missions (3D): alternate layouts
    beq @lab
@fac:
    lda #4
    bra @b
@lab:
    lda #0
@b:
    clc
    adc room
    jsr td_load_room
    ; boss gfx
    lda boss_idx
    asl a
    asl a
    tax
    lda.l boss_gfx_l,x
    sta.b ptr0
    lda.l boss_gfx_l+2,x
    sta.b ptr0+2
    lda #VRAM_OBJ+$0800
    sta.b t0
    lda #4096
    sta.b t1
    jsl vram_upload_now
    lda #$0015              ; BG1 + BG3 + OBJ
    sta s_tm
    stz cam_x
    ; soldiers enter from the bottom door
    ldx #0
@sp:
    lda e_type,x
    beq @sn
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #(112<<4)
    sta e_x,x
    lda #(196<<4)
    sta e_y,x
    lda #6
    sta e_face,x
@sn:
    inx
    inx
    cpx #8
    bne @sp
    stz door_open
    stz room_clear
    stz wave
    stz sect_state
    lda room
    cmp #3
    bne @w
    jsl boss_start
    bra @x
@w:
    lda #1
    sta sect_state
    lda room
    sta section
    jsl queue_wave
@x:
    jsl update_colormath
    jsl m3d_init_l
    rep #$30
    jsl hud_init
    jsl scene_end
    rtl
; A = td room index (0-11): load chr, map, pal, collision rects
td_load_room:
    sta m3_room
    pha
    lda m3_stealth
    beq @nst
    lda mission
    clc
    adc #4
    sta m3_room             ; covert ops: indoor levels 12-15
@nst:
    pla
    asl a
    sta.b t9
    asl a
    asl a
    asl a                   ; *16 (chr long, map long, pal long, rect ptr)
    tax
    lda.l td_assets,x
    sta.b ptr0
    lda.l td_assets+2,x
    sta.b ptr0+2
    phx
    stz.b t0
    lda #2048
    sta.b t1
    jsl vram_upload_now
    plx
    lda.l td_assets+4,x
    sta.b ptr0
    lda.l td_assets+6,x
    sta.b ptr0+2
    phx
    lda #VRAM_BG1MAP
    sta.b t0
    lda #2048
    sta.b t1
    jsl vram_upload_now
    plx
    lda.l td_assets+8,x
    sta.b ptr0
    lda.l td_assets+10,x
    sta.b ptr0+2
    phx
    lda #48
    sta.b t0
    lda #32
    sta.b t1
    jsl pal_load
    plx
    lda.l td_assets+12,x
    sta td_rect_ptr
    lda #(td_rects >> 16)
    sta td_rect_ptr+2
    ; BG1 32x32 for single-screen rooms
    sep #$20
    lda #$50
    sta $2107
    rep #$20
    rts
td_rooms_update:
    rep #$30
    lda m3_stealth
    beq @nst
    jsl cov_rooms_l
    rtl
@nst:
    lda room
    cmp #3
    beq @boss
    lda sect_state
    cmp #1
    bne @cl
    lda spawn_qn
    bne @x
    jsr count_enemies
    bne @x
    inc wave
    lda wave
    cmp #3
    bcs @clear
    jsl queue_wave
    rtl
@clear:
    stz sect_state
    lda #1
    sta door_open
    sta go_arrow
    lda #SFX_ALARM
    ldx #0
    jsl sfx_play
    ; radio
    lda mission
    asl a
    asl a
    asl a
    sta.b t0
    lda room
    asl a
    clc
    adc.b t0
    tax
    lda.l mis_radio_ptrs,x
    sta.b ptr0
    lda #(mis_radio_ptrs >> 16)
    sta.b ptr0+2
    lda.b [ptr0]
    and #$00FF
    tax
    lda.b ptr0
    inc a
    jsl radio_say
@x:
    rtl
@cl:
    ; door open: any human walks through the top door -> next room
    lda door_open
    beq @x
    lda m3d_on
    beq @cl0
    jsl m3_at_exit_l
    rep #$30
    bcs @cl1
    rtl
@cl0:
    lda e_y
    cmp #(26<<4)
    bcs @x
@cl1:
    jsl fade_out
    inc room
    stz go_arrow
    ; clear bullets/fx/allies
    ldx #0
@cb:
    stz b_life,x
    inx
    inx
    cpx #MAXB*2
    bne @cb
    ldx #0
@cf:
    stz f_type,x
    inx
    inx
    cpx #MAXF*2
    bne @cf
    ldx #0
@ca:
    stz a_type,x
    inx
    inx
    cpx #MAXA*2
    bne @ca
    jsl td_room_init
    jsl fade_in
    rtl
@boss:
    rtl

td_collide_l:
    rep #$30
    jsl td_collide_far
    rtl
boss_gfx_l:
    .dl spr_boss0
    .db 0
    .dl spr_boss1
    .db 0
    .dl spr_boss2
    .db 0
    .dl spr_boss3
    .db 0
    .dl spr_boss4
    .db 0
    .dl spr_boss5
    .db 0
    .dl spr_boss6
    .db 0
    .dl spr_boss7
    .db 0

; ------------------------------------------------------------------ HOUNDS: RELOADED match
reloaded_match:
    rep #$30
    ; clear game RAM
    ldx #$0C00
@clr:
    stz $0000,x
    inx
    inx
    cpx #$1600
    bne @clr
    lda #25
    sta radio_row
    stz m3_want
    lda sv_view
    bne @n3
    inc m3_want
@n3:
    lda #3
    sta mode
    lda #8
    clc
    adc rl_arena
    jsr td_load_room_scene
    ; soldiers: mode 0 = 1V1 (slots 0,2), 1 = 2V2 (red 0,1 / blue 2,3), 2 = FFA (4 teams)
    ldx #0
@cfg:
    lda #$00FF
    sta s_ctrl,x
    inx
    inx
    cpx #8
    bne @cfg
    ; slot fill order
    lda rl_mode
    asl a
    asl a
    asl a
    sta.b t0
    lda rl_mode
    cmp #1
    bne @ord
    lda rl_teamsel          ; 2V2 versus: alternate teams
    beq @ord
    lda #24
    sta.b t0
@ord:
    ldy #0                  ; k
@fill:
    tya
    asl a
    clc
    adc.b t0
    tax
    lda.l rl_order,x
    cmp #$FFFF
    beq @fdone
    tax                     ; slot*2
    tya
    cmp rl_humans
    bcc @h
    lda #5                  ; bot
@h:
    sta s_ctrl,x
    iny
    cpy #4
    bne @fill
@fdone:
    ; teams
    ldx #0
@tm:
    lda rl_mode
    cmp #2
    bne @tt
    txa
    lsr a
    bra @st
@tt:
    txa
    lsr a
    lsr a
@st:
    sta s_team,x
    inx
    inx
    cpx #8
    bne @tm
    ; classes, weapons, voices, spawn
    stz players
    ldx #0
@cl:
    lda s_ctrl,x
    cmp #$00FF
    bne @act
    jmp @clnext
@act:
    inc players
    cmp #5
    bne @hum
    jsl rand
    and #$0003
    bra @sc
@hum:
    asl a
    tay
    lda lo_cls,y
@sc:
    and #$0003
    sta s_class,x
    phx
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+3,x
    and #$00FF
    plx
    phx
    jsr unlocked_or_ar_l
    plx
    phx
    pha
    txa
    asl a
    tax
    pla
    sta s_wep,x
    lda #5
    sta s_wep+2,x
    plx
    lda.l rl_voice,x
    sta s_voice,x
    jsl spawn_soldier_l
    jsr rl_spawn_pos
@clnext:
    inx
    inx
    cpx #8
    beq @cld
    jmp @cl
@cld:
    ; palettes: teams red (row 0) / blue (row 1); FFA rows 0,1,4,5
    lda rl_mode
    cmp #2
    beq @ffa
    ldx #0
@pt:
    lda s_team,x
    sta e_pal,x
    inx
    inx
    cpx #8
    bne @pt
    lda #0
    ldx #$10
    ldy s_class
    jsl build_sol_pal
    lda #1
    ldx #$11
    ldy s_class+4
    jsl build_sol_pal
    bra @pd
@ffa:
    ldx #0
@pf:
    lda.l rl_ffa_row,x
    sta e_pal,x
    phx
    sta.b t4
    lda s_class,x
    sta.b t5
    lda.l ffa_scheme_w,x
    tax
    ldy.b t5
    lda.b t4
    jsl build_sol_pal
    plx
    inx
    inx
    cpx #8
    bne @pf
@pd:
    ; match parameters
    lda rl_limit
    asl a
    asl a
    adc rl_limit
    sta rl_killcap
    lda rl_timesel
    asl a
    tax
    lda.l rl_times,x
    sta rl_time
    stz rl_score
    stz rl_score+2
    stz rl_end
    lda #60
    sta rl_tick
    lda #MUS_RELOADED
    jsl music_play
    jsl update_colormath
    jsl m3d_init_l
    rep #$30
    jsl hud_init
    jsl scene_end
    jsl fade_in
@frame:
    jsl game_frame
    rep #$30
    lda mission_over
    bne @abort
    lda rl_end
    beq @frame
    dec rl_end
    bne @frame
    jsl fade_out
    jsl rl_results
    rtl
@abort:
    jsl fade_out
    rtl
ffa_scheme_w:
    .dw 4, 2, 3, 5
rl_ffa_row:
    .dw 0, 1, 4, 5
rl_voice:
    .dw S_VOX_P1, S_VOX_P2, S_VOX_MERCER|$0400, S_VOX_P1|$0300
rl_order:   ; slot*2 fill order per mode (terminated by $FFFF)
    .dw 0, 4, $FFFF, $FFFF          ; 1V1
    .dw 0, 2, 4, 6                  ; 2V2 co-op (humans fill red first)
    .dw 0, 2, 4, 6                  ; FFA
    .dw 0, 4, 2, 6                  ; 2V2 versus (alternate red / blue)
rl_times:
    .dw 180, 300, 0
unlocked_or_ar_l:
    sta.b t0
    asl a
    tax
    lda.l bit16_tab,x
    and sv_wunlock
    bne @ok
    stz.b t0
@ok:
    lda.b t0
    rts
spawn_soldier_l:
    rep #$30
    jsl spawn_soldier_far
    rtl
td_load_room_scene:
    pha
    jsl scene_begin
    pla
    jsr td_load_room
    lda #$0015
    sta s_tm
    stz cam_x
    rts
rl_spawn_pos:   ; X soldier: team side spawn
    lda m3d_on
    beq @flat
    jsl m3_team_spawn_l
    rep #$30
    rts
@flat:
    lda s_team,x
    and #$0001
    beq @l
    lda #(228<<4)
    sta e_x,x
    lda #4
    sta e_face,x
    bra @y
@l:
    lda #(28<<4)
    sta e_x,x
    stz e_face,x
@y:
    txa
    and #$0002
    beq @t
    lda #(170<<4)
    bra @s
@t:
    lda #(70<<4)
@s:
    sta e_y,x
    lda s_team,x
    cmp #2
    bcc @d
    ; FFA teams 2/3: top/bottom middle
    lda #(128<<4)
    sta e_x,x
    lda s_team,x
    cmp #2
    bne @b
    lda #(40<<4)
    bra @s2
@b:
    lda #(196<<4)
@s2:
    sta e_y,x
@d:
    rts
reloaded_update:
    rep #$30
    lda rl_end
    bne @x
    ; timer
    lda rl_time
    beq @nt
    dec rl_tick
    bne @nt
    lda #60
    sta rl_tick
    dec rl_time
    bne @nt
    jsr rl_finish
@nt:
@x:
    rtl
; soldier X killed in Reloaded
rl_killed:
    rep #$30
    stx tmp_d
    lda #180
    sta s_respawn,x
    inc s_deaths,x
    lda e_x,x
    jsr sar4
    sta.b t0
    lda e_y,x
    jsr sar4
    sta.b t1
    lda #FX_EXPLO
    jsl fx_spawn
    lda #SFX_DIE
    ldx #0
    jsl sfx_play
    ldx tmp_d
    ; credit killer
    lda s_last_hit,x
    cmp #8
    bcs @x
    tay
    cpy tmp_d
    beq @x
    lda s_kills,y
    inc a
    sta s_kills,y
    lda s_team,y
    asl a
    tax
    lda rl_score,x
    inc a
    sta rl_score,x
    cmp rl_killcap
    bcc @x
    jsr rl_finish
@x:
    ldx tmp_d
    rtl
rl_finish:
    lda #150
    sta rl_end
    lda #MUS_VICTORY
    jsl music_play
    ; winner: team with the highest score
    stz rl_winner
    lda rl_score
    sta.b t0
    ldx #2
@w:
    lda rl_score,x
    cmp.b t0
    bcc @n
    beq @n
    sta.b t0
    txa
    lsr a
    sta rl_winner
@n:
    inx
    inx
    cpx #8
    bne @w
    rts
rl_respawn:
    rep #$30
    ldx cur_sol
    lda e_hpmax,x
    sta e_hp,x
    lda #120
    sta s_inv,x
    stz e_freeze,x
    jsr rl_spawn_pos
    rtl
rl_hud:
    lda rl_mode
    cmp #2
    bne @tdm
    ; free-for-all: four scores
    ldx #0
@f:
    phx
    txa
    asl a
    asl a
    asl a
    adc #1
    sta.b t0
    lda #2
    sta.b t1
    lda.b 1,s
    lsr a
    clc
    adc #'1'
    ora #$2C00
    jsl put_tile
    inc.b t0
    lda #':'|$2000
    jsl put_tile
    inc.b t0
    lda #$2000
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    plx
    phx
    lda rl_score,x
    jsl print_num
    plx
    inx
    inx
    cpx #8
    bne @f
    rtl
@tdm:
    PRINT 1, 2, $2400, str_red
    lda #6
    sta.b t0
    lda #2
    sta.b t1
    lda #$2400
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    lda rl_score
    jsl print_num
    PRINT 22, 2, $3400, str_blue
    lda #28
    sta.b t0
    lda #$3400
    sta.b t2
    lda rl_score+2
    jsl print_num
    lda rl_time
    beq @x
    ; m:ss
    ldx #60
    jsl div16
    phx
    sta.b t5
    lda #13
    sta.b t0
    lda #$2000
    sta.b t2
    lda #1
    sta.b t3
    lda.b t5
    jsl print_num
    lda #14
    sta.b t0
    lda #':'|$2000
    jsl put_tile
    lda #15
    sta.b t0
    lda #2
    sta.b t3
    pla
    jsl print_num
@x:
    rtl
rl_results:
    rep #$30
    jsl scene_menu
    PRINT 6, 4, $2400, str_reloaded_title
    ; P1 team won?
    lda rl_winner
    cmp s_team
    bne @lose
    PRINT 8, 8, $2C00, str_victory
    inc sv_rlwins
    ; cosmetic rewards (never stats): win 1 -> crimson, win 3 -> black ops
    lda sv_rlwins
    cmp #1
    bne @w3
    lda sv_cos
    ora #%010000
    sta sv_cos
    PRINT 4, 18, $2800, str_unlock_scheme
@w3:
    lda sv_rlwins
    cmp #3
    bne @r
    lda sv_cos
    ora #%100000
    sta sv_cos
    PRINT 4, 18, $2800, str_unlock_scheme
    bra @r
@lose:
    PRINT 8, 8, $2400, str_defeat
@r:
    inc sv_rlplay
    lda sv_medals
    and #4
    bne @tm
    lda sv_medals
    ora #4
    sta sv_medals
    PRINT 4, 20, $2800, str_rw_teamwork
@tm:
    lda rl_humans
    cmp #2
    bcc @na
    lda sv_medals
    and #8
    bne @na
    lda sv_medals
    ora #8
    sta sv_medals
    lda #4
    sta sv_armor
    PRINT 4, 21, $2800, str_rw_armour
@na:
    jsl save_write
    ; scoreboard
    ldx #0
@sb:
    phx
    txa
    lsr a
    clc
    adc #11
    sta.b t1
    lda s_ctrl,x
    asl a
    tax
    lda.l hud_lbl_ptrs,x
    sta.b ptr0
    lda #(hud_lbl_ptrs >> 16)
    sta.b ptr0+2
    lda #6
    sta.b t0
    lda #$2000
    sta.b t2
    jsl print
    plx
    phx
    lda #16
    sta.b t0
    lda #$2C00
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    lda s_kills,x
    jsl print_num
    lda #21
    sta.b t0
    lda #$3000
    sta.b t2
    plx
    phx
    lda s_deaths,x
    jsl print_num
    plx
    inx
    inx
    cpx #8
    bne @sb
    PRINT 6, 10, $2000, str_kd_hdr
    jsl scene_end
    jsl fade_in
@w:
    jsl wait_frame
    lda #(BTN_A|BTN_START)
    jsl pressed_any
    beq @w
    jsl fade_out
    rtl

; ------------------------------------------------------------------ results (campaign)
results_screen:
    rep #$30
    lda mission_over
    cmp #1
    beq @win
    jmp @fail
@win:
    ; co-op: two or more human players -> rewards x2
    stz rw_coop
    stz rw_flags
    ldx #0
    ldy #0
@hc:
    lda e_type,x
    cmp #ET_SOLDIER
    bne @hn
    lda s_ctrl,x
    cmp #4
    bcs @hn
    iny
@hn:
    inx
    inx
    cpx #8
    bne @hc
    cpy #2
    bcc @rw0
    inc rw_coop
@rw0:
    ; rewards
    lda mission
    asl a
    asl a
    asl a
    asl a
    tax
    ldy #0
@rw:
    lda.l mis_tab+10,x
    and #$00FF
    clc
    adc salv_mission,y
    sta salv_mission,y
    clc
    adc sv_salv,y
    sta sv_salv,y
    inx
    iny
    iny
    cpy #8
    bne @rw
    lda rw_coop
    beq @prog
    stz rw_coop             ; second pass = the co-op bonus
    lda #2
    sta rw_flags
    lda mission
    asl a
    asl a
    asl a
    asl a
    tax
    ldy #0
    bra @rw
@prog:
    lda rw_flags
    and #2
    beq @pg2
    inc rw_coop
@pg2:
    ; progress
    lda mission
    asl a
    tax
    lda.l bit16_tab,x
    and sv_done
    sta tmp_d               ; already done before?
    lda.l bit16_tab,x
    ora sv_done
    sta sv_done
    lda mission
    inc a
    cmp #8
    bcs @nu
    cmp sv_unlocked
    bcc @nu
    sta sv_unlocked
@nu:
    ; VETERAN MEDAL: all 8 campaign missions -> X9 railgun + covert ops
    lda sv_done
    and #$00FF
    cmp #$00FF
    bne @nv
    lda sv_medals
    and #1
    bne @nv
    lda sv_medals
    ora #1
    sta sv_medals
    lda sv_wunlock
    ora #$0040
    sta sv_wunlock
    lda rw_flags
    ora #1
    sta rw_flags
@nv:
    ; covert ops progress -> FOXHOUND PATCH
    lda mission
    cmp #8
    bcc @nf
    sec
    sbc #8
    asl a
    tax
    lda.l bit16_tab,x
    ora sv_covert
    sta sv_covert
    and #$000F
    cmp #$000F
    bne @nf
    lda sv_medals
    and #2
    bne @nf
    lda sv_medals
    ora #2
    sta sv_medals
    lda rw_flags
    ora #4
    sta rw_flags
@nf:
    ; final covert op -> SOLID HOUND MEDAL: unlocks the DR. GRIN and KIRA skins (locker)
    lda mission
    cmp #11
    bne @nsh
    lda sv_cos
    ora #$00C0
    sta sv_cos
    lda sv_medals
    and #$10
    bne @nsh
    lda sv_medals
    ora #$10
    sta sv_medals
    lda rw_flags
    ora #8
    sta rw_flags
@nsh:
    ; cosmetic unlocks from campaign: after missions 2,4,6 -> schemes 1,2,3
    lda mission
    cmp #1
    bne @c2
    lda sv_cos
    ora #%0010
    sta sv_cos
@c2:
    lda mission
    cmp #3
    bne @c3
    lda sv_cos
    ora #%0100
    sta sv_cos
@c3:
    lda mission
    cmp #5
    bne @c4
    lda sv_cos
    ora #%1000
    sta sv_cos
@c4:
    ; class xp
    lda s_class
    asl a
    tax
    lda sv_xp,x
    clc
    adc kills_mission
    adc #50
    ldy rw_coop
    beq @x1
    clc
    adc kills_mission
    adc #50
@x1:
    sta sv_xp,x
    jsl save_write
    jsl heli_play            ; the squad is lifted out
    rep #$30
    jsl scene_menu
    lda rw_coop
    beq @nb1
    PRINT 4, 20, $2C00, str_rw_coop
@nb1:
    lda rw_flags
    and #1
    beq @nb2
    PRINT 4, 21, $2800, str_rw_veteran
@nb2:
    lda rw_flags
    and #4
    beq @nb3
    PRINT 4, 22, $2800, str_rw_foxhound
@nb3:
    lda rw_flags
    and #8
    beq @nb4
    PRINT 4, 23, $2C00, str_rw_solid
@nb4:
    PRINT 6, 3, $2800, str_mission_complete
    lda mission
    asl a
    tax
    lda.l mis_name_ptrs,x
    sta.b ptr0
    lda #(mis_name_ptrs >> 16)
    sta.b ptr0+2
    lda #6
    sta.b t0
    lda #5
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 6, 8, $2000, str_kills
    lda #23
    sta.b t0
    lda #8
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #3
    sta.b t3
    lda #1
    sta.b t7
    lda kills_mission
    jsl print_num
    PRINT 6, 10, $2000, str_salvage_names2
    ldy #0
@sv:
    phy
    tya
    clc
    adc #11
    sta.b t1
    lda #27
    sta.b t0
    tya
    asl a
    tax
    lda salv_mission,x
    jsl print_num
    ply
    iny
    cpy #4
    bne @sv
    PRINT 6, 16, $2000, str_xp_gain
    jsl scene_end
    lda #MUS_VICTORY
    jsl music_play
    jsl fade_in
    lda #(BTN_A|BTN_START)
@w:
    jsl wait_frame
    lda #(BTN_A|BTN_START)
    jsl pressed_any
    beq @w
    ; debrief
    lda mission
    asl a
    tax
    lda.l mis_debrief_ptrs,x
    jsl set_dlg
    jsl run_dialogue
    jsl fade_out
    lda mission
    cmp #7
    bne @hub
    lda tmp_d
    bne @hub
    lda #ST_ENDING
    sta.b game_state
    rtl
@hub:
    lda #ST_HUB
    sta.b game_state
    rtl
@fail:
    jsl scene_menu
    PRINT 6, 6, $2400, str_mission_failed
    PRINT 4, 10, $2000, str_retreat
    jsl scene_end
    lda #MUS_DEFEAT
    jsl music_play
    jsl fade_in
@wf:
    jsl wait_frame
    lda #(BTN_A|BTN_START)
    jsl pressed_any
    beq @wf
    jsl fade_out
    lda #ST_HUB
    sta.b game_state
    rtl

; mission failure check is done from soldiers: all humans down
fail_check:
    rtl
