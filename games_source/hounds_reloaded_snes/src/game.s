; ===================================================================== combat engine (soldiers, weapons, bullets, effects, HUD, camera)
GROUND = 184
LEVEL_W = LEVEL_COLS*8
; weapon record offsets
W_DMG = 0
W_CD = 1
W_MAG = 2
W_RES = 3
W_REL = 5
W_SPD = 6
W_PEL = 7
W_SPR = 8
W_LIFE = 9
W_SFX = 10
W_FLAG = 11
W_BUL = 12
; fx types
FX_NONE = 0
FX_EXPLO = 1
FX_BLOOD = 2
FX_GOO = 3
FX_SPARK = 4
FX_MUZZLE = 5
FX_SMOKE = 6
FX_FREEZE = 7
FX_HEAL = 8
FX_SONIC = 9
FX_SALVAGE = 10
FX_HEALTH = 11
FX_TEXT = 12
; ally objects
AO_SENTRY = 1
AO_SMOKE = 2
AO_CRATE = 3
AO_POISON = 4
AO_OBJECTIVE = 5

; ------------------------------------------------------------------ mission entry
mission_run:
    rep #$30
    jsl mission_init
    rep #$30
@frame:
    jsl game_frame
    rep #$30
    lda mission_over
    beq @frame
    lda over_timer
    beq @end
    dec over_timer
    bra @frame
@end:
    jsl fade_out
    jsl results_screen
    rtl

; ------------------------------------------------------------------ init
mission_init:
    rep #$30
    ; clear game RAM region $0C00-$16FF
    ldx #$0C00
@clr:
    stz $0000,x
    inx
    inx
    cpx #$1600
    bne @clr
    ; mission record
    lda mission
    asl a
    asl a
    asl a
    asl a
    tax
    lda.l mis_tab,x
    and #$00FF
    sta theme
    lda.l mis_tab+1,x
    and #$00FF
    sta mode
    lda.l mis_tab+2,x
    and #$00FF
    sta boss_idx
    lda.l mis_tab+3,x
    and #$00FF
    sta obj_type
    lda #25
    sta radio_row
    stz m3_want
    stz m3_stealth
    lda mission
    cmp #8
    bcc @nco
    inc m3_stealth          ; covert ops: stealth, always 3D
    bra @c3d
@nco:
    lda sv_view
    bne @n3
@c3d:
    inc m3_want
    ; 3D view: every mission is fought on foot through connected arenas (rooms -> boss chamber)
    lda #2
    sta mode
    stz obj_type
@n3:
    lda mode
    cmp #1
    bne @nd                 ; flashlight darkness only in side-scrolling missions
    lda theme
    cmp #THEME_SUBWAY
    beq @dk
    cmp #THEME_HIVE
    bne @nd
@dk:
    lda #1
    sta dark
@nd:
    ; soldiers
    ldx #0
@sc:
    lda #$00FF
    sta s_ctrl,x
    inx
    inx
    cpx #8
    bne @sc
    ; humans: P1 always, P2-P4 if they joined on the loadout screen (multitap for 3-4)
    stz players
    ldy #0                  ; pad index*2
    ldx #0                  ; soldier slot*2
@hum:
    cpy #0
    beq @join
    phx
    tyx
    lda.l bit16_l,x
    plx
    and lo_join
    beq @nexth
@join:
    tya
    lsr a
    sta s_ctrl,x            ; pad number
    lda lo_cls,y
    and #$0003
    sta s_class,x
    ; weapon: P1 chose one; others use their class favourite (if unlocked)
    cpy #0
    bne @dw
    lda sv_lastwep
    bra @sw
@dw:
    phx
    lda s_class,x
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+3,x
    and #$00FF
    jsr unlocked_or_ar
    plx
@sw:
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
    lda.l pad_voice,x       ; x = slot*2 ; voice per player
    sta s_voice,x
    phy
    lda.l pad_scheme_src,x
    tay
    lda SAVE,y
    cpx #4
    bcc @eq
    lda.l pad_scheme_fixed,x
@eq:
    sta s_scheme,x
    ply
    inc players
    inx
    inx
@nexth:
    iny
    iny
    cpy #8
    bne @hum
    ; solo: Sgt. Mercer joins as the AI squadmate (not on covert ops: he is no ghost)
    lda players
    cmp #1
    bne @spawn
    lda m3_stealth
    bne @spawn
    lda #4
    sta s_ctrl+2
    stz s_class+2
    lda #1
    jsr unlocked_or_ar
    sta s_wep+4
    lda #5
    sta s_wep+6
    lda #S_VOX_MERCER
    sta s_voice+2
    lda #5
    sta s_scheme+2
@spawn:
    ; locker sharing off: other human players draw the standard-issue rifle, not your locker
    lda sv_share
    bne @shr
    ldy #2
@ls:
    lda s_ctrl,y
    cmp #4
    bcs @lsn
    tya
    asl a
    tax
    stz s_wep,x
@lsn:
    iny
    iny
    cpy #8
    bne @ls
@shr:
    ; spawn soldier entities + build each one's palette (rows 0,1,4,5)
    ldx #0
@sp:
    lda s_ctrl,x
    cmp #$00FF
    beq @spn
    stx tmp_a
    jsr spawn_soldier
    ldx tmp_a
    lda.l sol_pal_row,x
    pha
    lda s_class,x
    tay
    lda s_scheme,x
    tax
    pla
    jsl build_sol_pal
    ldx tmp_a
    lda sv_cheat            ; HDL cheat: human players in blue
    and #CHEAT_BLUE
    beq @nbl
    lda s_ctrl,x
    cmp #4
    bcs @nbl
    lda.l sol_pal_row,x
    clc
    adc #8
    asl a
    asl a
    asl a
    asl a                   ; OBJ row -> colour index
    jsl pal_blueify_l
    ldx tmp_a
@nbl:
@spn:
    inx
    inx
    cpx #8
    bne @sp
    ; scene
    lda mode
    cmp #1
    bne @td
    jsl side_scene_init
    bra @go
@td:
    stz room
    lda $1DF0               ; debug/test hook: start in a later area (0 in normal play)
    and #$0003
    sta room
    jsl td_room_init
@go:
    rep #$30
    lda #MUS_MISSION
    jsl music_play
    stz section
    lda #120
    sta announce_t
    jsl fade_in
    rtl

bit16_l:
    .dw $0001,$0002,$0004,$0008
sol_pal_row:
    .dw 0, 1, 4, 5
; reload callout voice: the recorded female or male line, chosen by the soldier who ran dry.
; Gender follows the character: Assault + Specialist male, Tech + Support female; Sgt. Mercer male (deeper).
vox_pick:
    lda s_ctrl,x
    cmp #4
    beq @merc
    lda s_scheme,x
    cmp #6
    bne @nclown
    lda #S_VOX_LAUGH|$0500     ; DR. GRIN: no callout, just the laugh
    rts
@nclown:
    cmp #7
    bne @nkira
    lda #S_VOX_FEMALE|$0600    ; KIRA
    rts
@nkira:
    lda s_class,x
    and #$0003
    asl a
    phx
    tax
    lda.l vox_gender,x
    plx
    ora #$0600
    rts
@merc:
    lda #S_VOX_MALE|$0500
    rts
vox_gender:
    .dw S_VOX_MALE, S_VOX_FEMALE, S_VOX_MALE, S_VOX_FEMALE
; effective weapon grade: X = weapon*2, cur_sol = shooter -> A (Z set if 0)
; squadmates (other human players) only get your upgrades when locker sharing is on; MK2 stock adds a grade
wlvl_eff:
    cpx #12
    bcc @n
    lda #3                  ; X9 railgun: full grade
    bra @mk
@n:
    lda sv_wlvl,x
    sta.b t9
    lda cur_sol
    beq @own
    phx
    ldx cur_sol
    lda s_ctrl,x
    plx
    cmp #4
    bcs @own
    lda sv_share
    bne @own
    stz.b t9
@own:
    lda.b t9
@mk:
    sta.b t9
    lda.l bit_ch,x
    and sv_mk2
    beq @r
    inc.b t9
@r:
    lda.b t9
    rts
; body armour sets from the locker: P1 wears one; with sharing on, squadmates take the others
armour_set:     ; X = soldier -> carry set if wearing a set
    lda s_ctrl,x
    cmp #4
    bcs @no
    txa
    lsr a
    beq @p1
    lda sv_share
    beq @no
    txa
    lsr a
    cmp sv_armor
    bcs @no
    sec
    rts
@p1:
    lda sv_armor
    beq @no
    sec
    rts
@no:
    clc
    rts
pad_voice:      ; sample | pitch-high byte (0 = normal 8 kHz)
    .dw S_VOX_P1, S_VOX_P2, S_VOX_MERCER|$0400, S_VOX_P1|$0300
pad_scheme_src:
    .dw sv_equip-SAVE, sv_equip+2-SAVE, 0, 0
pad_scheme_fixed:
    .dw 0, 0, 2, 1
unlocked_or_ar:
    sta.b t0
    asl a
    tax
    lda.l bit_ch,x
    and sv_wunlock
    bne @ok
    stz.b t0
@ok:
    lda.b t0
    rts

; spawn_soldier: X = soldier index*2 (entity slot same)
spawn_soldier:
    rep #$30
    lda #ET_SOLDIER
    sta e_type,x
    txa
    lsr a
    sta e_slot,x
    lda #$FFFF
    sta e_up,x
    txa
    xba
    clc
    adc #(40<<4)
    sta e_x,x
    lda #(GROUND<<4)
    sta e_y,x
    stz e_vx,x
    stz e_vy,x
    stz e_face,x
    lda.l sol_pal_row,x
    sta e_pal,x
    ; class stats
    lda s_class,x
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l cls_tab,x
    and #$00FF
    sta.b t0
    lda.l cls_tab+2,x
    and #$00FF
    sta.b t1
    lda.l cls_tab+6,x
    and #$00FF
    sta.b t2
    plx
    ; armor upgrades add HP
    lda sv_alvl
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b t0
    sta e_hp,x
    sta e_hpmax,x
    lda.b t1
    sta s_armor,x
    lda.b t2
    sta s_dmgmul,x
    lda #6
    sta e_w,x
    lda #28
    sta e_h,x
    lda #3
    clc
    adc sv_grencap
    sta s_gren,x
    stz s_skillcd,x
    stz s_gadcd,x
    stz s_down,x
    stz s_empty,x
    stz s_reload,x
    stz s_wsel,x
    ; fill both weapons' magazines/reserves
    txa
    asl a
    tay                     ; y = sol*4 (two words per soldier)
    phx
    lda s_wep,y
    jsr wep_rec
    lda.l wep_tab+W_MAG,x
    and #$00FF
    sta s_mag,y
    lda.l wep_tab+W_RES,x
    sta s_res,y
    lda s_wep+2,y
    jsr wep_rec
    lda.l wep_tab+W_MAG,x
    and #$00FF
    sta s_mag+2,y
    lda.l wep_tab+W_RES,x
    sta s_res+2,y
    plx
    rts
; wep_rec: A = weapon id -> X = record offset
wep_rec:
    and #$0007
    asl a
    asl a
    asl a
    asl a
    tax
    rts

damage_soldier_far:
    rep #$30
    jsr damage_soldier
    rtl
bullet_explode_far:
    rep #$30
    jsr bullet_explode
    rtl
td_collide_far:
    jsr td_collide
    rtl
spawn_soldier_far:
    rep #$30
    jsr spawn_soldier
    rtl
; campaign failure: every soldier down, or every human bled out
fail_check_c:
    lda mode
    cmp #3
    beq @x
    lda mission_over
    bne @x
    stz.b t0                ; standing
    stz.b t1                ; humans not bled out
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_down,x
    bne @dn
    inc.b t0
@dn:
    lda s_ctrl,x
    cmp #4
    bcs @n
    lda s_down,x
    cmp #$7FFF
    beq @n
    inc.b t1
@n:
    inx
    inx
    cpx #8
    bne @l
    lda.b t0
    beq @fail
    lda.b t1
    bne @x
@fail:
    lda #2
    sta mission_over
    lda #120
    sta over_timer
    lda #MUS_DEFEAT
    jsl music_play
@x:
    rts

; ------------------------------------------------------------------ side-scroll scene
side_scene_init:
    rep #$30
    jsl scene_begin
    lda theme
    asl a
    asl a
    asl a
    tax
    ; theme asset table: chr, chr bank, bg2, lvl, pal, sky (each long ptr word + bank)
    lda.l theme_assets,x
    sta.b ptr0
    lda.l theme_assets+2,x
    sta.b ptr0+2
    stz.b t0
    lda #$3800              ; up to 896 tiles
    sta.b t1
    jsl vram_upload_now
    lda theme
    asl a
    asl a
    asl a
    tax
    lda.l theme_assets+4,x
    sta.b ptr0
    lda.l theme_assets+6,x
    sta.b ptr0+2
    lda #VRAM_BG2MAP
    sta.b t0
    lda #4096
    sta.b t1
    jsl vram_upload_now
    ; level map pointer (BG1 columns)
    lda theme
    asl a
    asl a
    tax
    lda.l theme_lvl,x
    sta lvl_ptr
    lda.l theme_lvl+2,x
    sta lvl_ptr+2
    ; first 64 columns
    stz stream_col
@cols:
    jsr stream_column_now
    inc stream_col
    lda stream_col
    cmp #64
    bne @cols
    ; palettes
    lda theme
    asl a
    asl a
    tax
    lda.l theme_pal,x
    sta.b ptr0
    lda.l theme_pal+2,x
    sta.b ptr0+2
    lda #32
    sta.b t0
    lda #48
    sta.b t1
    jsl pal_load
    ; boss sprite sheet
    jsr load_boss_gfx
    ; HDMA: ch0 sky gradient, ch5 BG2 parallax, ch6 BG1 floor, ch7 flashlight
    lda theme
    asl a
    asl a
    tax
    lda.l theme_sky,x
    sta.b ptr0
    lda.l theme_sky+2,x
    sta.b ptr0+2
    stz.b t0
    jsl hdma_rom_cgram
    jsl build_parallax
    jsl build_floor
    lda #5
    sta.b t0
    lda #$0F02              ; mode 2 (write twice) -> $210F
    sta.b t1
    lda #(HD_BG2 & $FFFF)
    sta.b ptr0
    lda #$007E
    sta.b ptr0+2
    jsl hdma_set
    lda #6
    sta.b t0
    lda #$0D02
    sta.b t1
    lda #(HD_BG1 & $FFFF)
    sta.b ptr0
    jsl hdma_set
    lda dark
    beq @nl
    lda #80
    sta flashlight_x
    lda #160
    sta flashlight_y
    jsl build_flashlight
    lda #7
    sta.b t0
    lda #$2601              ; mode 1 -> $2126,$2127
    sta.b t1
    lda #(HD_WIN & $FFFF)
    sta.b ptr0
    lda #$007E
    sta.b ptr0+2
    jsl hdma_set
@nl:
    lda #$0017              ; BG1 BG2 BG3 OBJ
    sta s_tm
    lda #$0003
    sta s_ts
    stz cam_x
    lda #(LEVEL_W-256)
    sta cam_max
    ; section lock positions
    ldx #0
@sx:
    lda.l section_pos,x
    sta section_x,x
    inx
    inx
    cpx #10
    bne @sx
    jsl update_colormath
    jsl hud_init
    jsl scene_end
    rtl
section_pos:
    .dw 0, 448, 896, 1344, LEVEL_W-256

; stream_column_now: column stream_col -> VRAM immediately (forced blank)
stream_column_now:
    rep #$30
    jsr col_addr
    lda.b t0
    pha
    sep #$20
    lda #$81
    sta $2115
    rep #$20
    pla
    sta $2116
    lda #$1801
    sta $4300
    lda.b ptr0
    sta $4302
    sep #$20
    lda.b ptr0+2
    sta $4304
    rep #$20
    lda #56
    sta $4305
    sep #$20
    lda #$01
    sta $420B
    lda #$80
    sta $2115
    rep #$20
    rts
; col_addr: stream_col -> t0 = VRAM word addr, ptr0 = source
col_addr:
    lda stream_col
    and #$001F
    sta.b t0
    lda stream_col
    and #$0020
    beq @a
    lda #$0400
@a:
    clc
    adc.b t0
    clc
    adc #VRAM_BG1MAP
    sta.b t0
    lda stream_col
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                   ; *64 bytes
    clc
    adc lvl_ptr
    sta.b ptr0
    lda lvl_ptr+2
    sta.b ptr0+2
    rts
; stream ahead of camera during gameplay (one column per frame max)
stream_update:
    rep #$30
    lda cam_x
    lsr a
    lsr a
    lsr a
    clc
    adc #40
    cmp stream_col
    bcc @done
    beq @done
    lda stream_col
    cmp #LEVEL_COLS
    bcs @done
    jsr col_addr
    lda #56
    sta.b t1
    jsl dmaq_add_col
    inc stream_col
@done:
    rtl

load_boss_gfx:
    rep #$30
    lda boss_idx
    asl a
    asl a
    tax
    lda.l boss_gfx,x
    sta.b ptr0
    lda.l boss_gfx+2,x
    sta.b ptr0+2
    lda #VRAM_OBJ+$0800
    sta.b t0
    lda #4096
    sta.b t1
    jsl vram_upload_now
    rts

; ------------------------------------------------------------------ per-frame
game_frame:
    rep #$30
    lda pause
    beq @run
    jmp pause_frame
@run:
    lda.b joyn
    and #BTN_START
    beq @np
    lda #1
    sta pause
    PRINT 12, 6, $2400, str_paused
    lda #MUS_HUB
    jsl music_stop
@np:
    ; 3D: fixed timestep - if the renderer missed a frame, run one extra logic step (no new presses)
    lda m3d_on
    beq @np1
    lda.b frame
    sec
    sbc m3_lastf
    pha
    lda.b frame
    sta m3_lastf
    pla
    cmp #2
    bcc @np1
    cmp #6
    bcs @np1
    pha
    jsr sim3d_extra
    rep #$30
    pla
    cmp #3
    bcc @np1
    jsr sim3d_extra
    rep #$30
@np1:
    inc ai_frame
    jsr fail_check_c
    jsl soldiers_update
    jsl enemies_update
    jsl boss_update
    jsl bullets_update
    jsl allies_update
    jsl fx_update
    lda mode
    cmp #1
    bne @td
    jsl sections_update
    jsl camera_update
    jsl stream_update
    jsl build_parallax
    jsl build_floor
    lda dark
    beq @nd
    jsr flashlight_follow
@nd:
    bra @com
@td:
    cmp #2
    bne @rl
    jsl td_rooms_update
    bra @com
@rl:
    jsl reloaded_update
@com:
    jsl spawner_update
    jsl objective_update
    jsl hud_update
    lda m3d_on
    beq @flat
    jsl m3d_frame_l
    rep #$30
    bra @drawn
@flat:
    jsl draw_all
    jsl stream_entities
    jsl update_colormath
    jsl cycle_lights
@drawn:
    ; screen shake
    lda shake_timer
    beq @ns
    dec shake_timer
    lda.b frame
    and #$0002
    dec a
    sta shake_x
    bra @sh
@ns:
    stz shake_x
@sh:
    lda mode
    cmp #1
    beq @side_scroll
    stz s_bg1h
    stz s_bg1v
    bra @w
@side_scroll:
    lda cam_x
    sta s_bg1h
@w:
    jsl wait_frame
    rtl
sim3d_extra:
    ldx #0
@s:
    lda.b joyn,x
    sta m3_sjoy,x
    stz.b joyn,x
    inx
    inx
    cpx #8
    bne @s
    inc ai_frame
    jsr fail_check_c
    jsl soldiers_update
    jsl enemies_update
    jsl boss_update
    jsl bullets_update
    jsl allies_update
    jsl fx_update
    rep #$30
    lda mode
    cmp #3
    beq @rl
    jsl td_rooms_update
    bra @c
@rl:
    jsl reloaded_update
@c:
    jsl spawner_update
    jsl objective_update
    rep #$30
    ldx #0
@r:
    lda m3_sjoy,x
    sta.b joyn,x
    inx
    inx
    cpx #8
    bne @r
    rts
pause_frame:
    lda.b joyn
    and #BTN_START
    beq @w
    stz pause
    PRINT 12, 13, $2000, str_blank16
    lda #$FFFF
    sta music_cur
    lda #MUS_MISSION
    jsl music_play
@w:
    lda.b joyn
    and #BTN_SEL
    beq @w2
    ; abort mission
    stz pause
    lda #2
    sta mission_over
    lda #1
    sta over_timer
@w2:
    jsl draw_all
    jsl wait_frame
    rtl

flashlight_follow:
    ; beam from P1 at gun height, pointing the way P1 faces
    lda e_x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc cam_x
    sta flashlight_x
    lda e_face
    sta flash_dir
    lda e_y
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc #14
    sta flashlight_y
    jsl build_flashlight
    rts

; ------------------------------------------------------------------ camera (side)
camera_update:
    rep #$30
    ; target = average x of active soldiers - 112
    stz.b t0
    stz.b t1
    ldx #0
@l:
    lda e_type,x
    beq @n
    lda s_ctrl,x
    cmp #4
    bcs @n                  ; follow humans only
    lda e_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b t0
    sta.b t0
    inc.b t1
@n:
    inx
    inx
    cpx #8
    bne @l
    lda.b t1
    beq @done
    cmp #2
    bne @one
    lsr.b t0
@one:
    lda.b t0
    sec
    sbc #112
    bpl @p
    lda #0
@p:
    ; forward only, max 2px/frame
    cmp cam_x
    bcc @done
    beq @done
    sec
    sbc cam_x
    cmp #3
    bcc @st
    lda #2
@st:
    clc
    adc cam_x
    ; lock
    ldx cam_lock
    beq @nl
    cmp lock_x
    bcc @nl
    lda lock_x
@nl:
    cmp cam_max
    bcc @set
    lda cam_max
@set:
    sta cam_x
@done:
    rtl

; ------------------------------------------------------------------ soldiers
soldiers_update:
    rep #$30
    ldx #0
@l:
    stx cur_sol
    lda e_type,x
    beq @n
    jsr soldier_input
    ldx cur_sol
    jsr soldier_one
@n:
    ldx cur_sol
    inx
    inx
    cpx #8
    bne @l
    rtl

; build s_btn/s_btnn for soldier X
soldier_input:
    lda s_ctrl,x
    cmp #4
    bcs @ai
    asl a
    tay
    lda joy,y
    sta.b t0
    lda joyn,y
    sta s_btnn,x
    lda.b t0
    sta s_btn,x
    rts
@ai:
    jsl ai_soldier          ; game2: synthesizes s_btn/s_btnn
    rts

soldier_one:
    ldx cur_sol
    ; timers
    lda s_inv,x
    beq @t1
    dec s_inv,x
@t1:
    lda s_firecd,x
    beq @t2
    dec s_firecd,x
@t2:
    lda s_skillcd,x
    beq @t3
    dec s_skillcd,x
@t3:
    lda s_gadcd,x
    beq @t4
    dec s_gadcd,x
@t4:
    lda e_freeze,x
    beq @t5
    dec e_freeze,x
    stz s_btn,x
    stz s_btnn,x
@t5:
    ; respawn (reloaded)
    lda s_respawn,x
    beq @alive
    dec s_respawn,x
    bne @dead
    jsl rl_respawn
@dead:
    rts
@alive:
    lda s_down,x
    beq @up
    jmp soldier_downed
@up:
    lda mode
    cmp #1
    beq @side
    jsr soldier_move_td
    bra @act
@side:
    jsr soldier_move_side
@act:
    ldx cur_sol
    jsr soldier_weapon
    ldx cur_sol
    jsr soldier_skills
    ldx cur_sol
    jsr soldier_anim
    rts

soldier_move_side:
    ldx cur_sol
    lda s_class,x
    asl a
    asl a
    asl a
    phx
    tax
    lda.l cls_tab+1,x
    and #$00FF
    plx
    sta.b t0                ; speed
    lda s_rush,x
    beq @nr
    dec s_rush,x
    lda #64
    sta.b t0
    lda e_face,x
    beq @rr
    lda #0
    sec
    sbc.b t0
    sta e_vx,x
    bra @apply
@rr:
    lda.b t0
    sta e_vx,x
    bra @apply
@nr:
    stz e_vx,x
    lda s_btn,x
    and #BTN_UP
    beq @noup
    ; aiming up: diag if moving
    lda s_btn,x
    and #(BTN_LEFT|BTN_RIGHT)
    beq @aimup
    lda #1
    bra @aims
@aimup:
    lda #2
@aims:
    sta s_aim,x
    bra @mv
@noup:
    stz s_aim,x
@mv:
    lda s_btn,x
    and #BTN_LEFT
    beq @nleft
    lda #0
    sec
    sbc.b t0
    sta e_vx,x
    lda #1
    sta e_face,x
@nleft:
    lda s_btn,x
    and #BTN_RIGHT
    beq @nright
    lda.b t0
    sta e_vx,x
    stz e_face,x
@nright:
    ; aiming straight up stops movement
    lda s_aim,x
    cmp #2
    bne @jump
    stz e_vx,x
@jump:
    lda s_btnn,x
    and #BTN_A
    beq @apply
    lda s_ground,x
    beq @apply
    lda #-64 & $FFFF
    sta e_vy,x
    stz s_ground,x
@apply:
    ; gravity
    lda e_vy,x
    clc
    adc #4
    sta e_vy,x
    lda e_y,x
    clc
    adc e_vy,x
    cmp #(GROUND<<4)
    bcc @air
    lda #(GROUND<<4)
    stz e_vy,x
    pha
    lda #1
    sta s_ground,x
    pla
@air:
    sta e_y,x
    lda e_x,x
    clc
    adc e_vx,x
    ; clamp to camera view (+8..+248) and level
    sta.b t1
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc cam_x
    bmi @cl
    cmp #8
    bcc @cl
    cmp #248
    bcs @cr
    lda.b t1
    sta e_x,x
    rts
@cl:
    lda cam_x
    clc
    adc #8
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    rts
@cr:
    lda cam_x
    clc
    adc #247
    asl a
    asl a
    asl a
    asl a
    sta e_x,x
    rts

; top-down movement: 8 directions, facing = move dir unless firing (strafe)
soldier_move_td:
    jsl m3d_move_l
    rep #$30
    bcc @td
    rts
@td:
    ldx cur_sol
    lda s_class,x
    asl a
    asl a
    asl a
    phx
    tax
    lda.l cls_tab+1,x
    and #$00FF
    plx
    sta.b t0
    stz.b t1                ; dx
    stz.b t2                ; dy
    lda s_btn,x
    and #BTN_LEFT
    beq @a
    dec.b t1
@a:
    lda s_btn,x
    and #BTN_RIGHT
    beq @b
    inc.b t1
@b:
    lda s_btn,x
    and #BTN_UP
    beq @c
    dec.b t2
@c:
    lda s_btn,x
    and #BTN_DOWN
    beq @d
    inc.b t2
@d:
    lda s_rush,x
    beq @nr
    dec s_rush,x
    lda #60
    sta.b t0
    lda e_face,x
    jsr dir_to_d
@nr:
    ; facing
    lda.b t1
    ora.b t2
    beq @stand
    lda s_btn,x
    and #BTN_B
    bne @keep
    jsr d_to_dir
    sta e_face,x
@keep:
    inc e_anim,x
@stand:
    ; vx/vy (diagonals scaled ~0.7)
    lda.b t1
    beq @vx0
    lda.b t2
    beq @full
    lda.b t0
    lsr a
    sta.b t3
    lsr a
    lsr a
    clc
    adc.b t3
    bra @sp
@full:
    lda.b t0
@sp:
    sta.b t3
    bra @vxs
@vx0:
    lda.b t0
    sta.b t3
@vxs:
    lda.b t1
    beq @nx
    bmi @negx
    lda.b t3
    bra @setx
@negx:
    lda #0
    sec
    sbc.b t3
@setx:
    clc
    adc e_x,x
    sta.b t4
    lda e_y,x
    sta.b t5
    jsr td_collide          ; carry set if blocked
    bcs @nx
    lda.b t4
    sta e_x,x
@nx:
    lda.b t2
    beq @done
    bmi @negy
    lda.b t3
    bra @sety
@negy:
    lda #0
    sec
    sbc.b t3
@sety:
    clc
    adc e_y,x
    sta.b t5
    lda e_x,x
    sta.b t4
    jsr td_collide
    bcs @done
    lda.b t5
    sta e_y,x
@done:
    lda #1
    sta s_ground,x
    rts
; td_collide: t4 = x (12.4), t5 = y (12.4), entity box 6x6 around feet -> carry set if blocked
td_collide:
    lda m3d_on
    beq @flat
    jsl m3_collide_l
    rts
@flat:
    phx
    lda.b t4
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t6
    lda.b t5
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t7
    ; outer bounds (playfield 8..247, 28..214)
    lda.b t6
    cmp #12
    bcc @blk
    cmp #244
    bcs @blk
    lda.b t7
    cmp #30
    bcc @door
    cmp #214
    bcs @blk
    ; rect list
    lda td_rect_ptr
    sta.b ptr2
    lda td_rect_ptr+2
    sta.b ptr2+2
    ldy #0
    lda.b [ptr2],y
    and #$00FF
    sta.b t8
    iny
@r:
    lda.b t8
    beq @free
    ; x0-5 <= px <= x1+5 and y0-2 <= py <= y1+4
    lda.b [ptr2],y
    and #$00FF
    sec
    sbc #5
    cmp.b t6
    beq @x1
    bcs @nxr
@x1:
    iny
    iny
    lda.b [ptr2],y
    and #$00FF
    clc
    adc #5
    cmp.b t6
    bcc @nxr2
    dey
    lda.b [ptr2],y
    and #$00FF
    sec
    sbc #2
    cmp.b t7
    beq @y1
    bcs @nxr3
@y1:
    iny
    iny
    lda.b [ptr2],y
    and #$00FF
    clc
    adc #4
    cmp.b t7
    bcc @nxr4
    bra @blk
@nxr:
    iny
    iny
@nxr2:
    iny
@nxr3:
    iny
@nxr4:
    iny
    dec.b t8
    bra @r
@door:
    ; open door at top centre leads out
    lda door_open
    beq @blk
    lda.b t6
    cmp #112
    bcc @blk
    cmp #144
    bcs @blk
    lda.b t7
    cmp #18
    bcc @blk
@free:
    plx
    clc
    rts
@blk:
    plx
    sec
    rts
; 8-dir helpers: t1,t2 (-1..1) <-> dir 0..7 (0=right, clockwise: 1=down-right, 2=down ...)
d_to_dir:
    lda.b t2
    inc a
    asl a
    asl a
    clc
    adc.b t1
    inc a
    tax
    lda.l dtab,x
    and #$00FF
    ldx cur_sol
    rts
dtab:
    .db 5,6,7,0, 4,0,0,0, 3,2,1,0
dir_to_d:
    and #$0007
    asl a
    tax
    lda.l ddx,x
    sta.b t1
    lda.l ddy,x
    sta.b t2
    ldx cur_sol
    rts
ddx:
    .dw 1, 1, 0, $FFFF, $FFFF, $FFFF, 0, 1
ddy:
    .dw 0, 1, 1, 1, 0, $FFFF, $FFFF, $FFFF

; ------------------------------------------------------------------ weapons
; current weapon index into s_wep/s_mag/s_res arrays: y = sol*4 + wsel*2
sol_wy:
    ldx cur_sol
    txa
    asl a
    clc
    adc s_wsel,x
    adc s_wsel,x
    tay
    rts

soldier_weapon:
    ldx cur_sol
    ; weapon swap (L)
    lda s_btnn,x
    and #BTN_L
    beq @nsw
    lda s_wsel,x
    eor #1
    sta s_wsel,x
    stz s_reload,x
    lda #SFX_RELOAD
    ldx #0
    jsl sfx_play
    ldx cur_sol
@nsw:
    ; reloading?
    lda s_reload,x
    beq @nrel
    dec s_reload,x
    bne @rdone
    jsr finish_reload
@rdone:
    rts
@nrel:
    ; manual reload (Y)
    lda s_btnn,x
    and #BTN_Y
    beq @nman
    jsr sol_wy
    lda s_wep,y
    jsr wep_rec
    lda.l wep_tab+W_MAG,x
    and #$00FF
    cmp s_mag,y
    beq @nman
    lda s_res,y
    beq @nman
    ldx cur_sol
    jsr start_reload
    rts
@nman:
    ldx cur_sol
    lda s_btn,x
    and #BTN_B
    bne @fire
    stz s_spin,x
    rts
@fire:
    lda s_firecd,x
    beq @f1
    rts
@f1:
    jsr sol_wy
    lda s_mag,y
    bne @shoot
    ; empty magazine and trigger held: reload (counts as running dry)
    lda s_res,y
    bne @dry
    ; no reserve: click and switch to sidearm
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    ldx cur_sol
    lda #20
    sta s_firecd,x
    lda s_wsel,x
    eor #1
    sta s_wsel,x
    rts
@dry:
    ldx cur_sol
    jsr empty_reload
    rts
@shoot:
    lda s_mag,y
    dec a
    sta s_mag,y
    sty tmp_b
    lda s_wep,y
    sta tmp_a
    jsr wep_rec
    stx tmp_c               ; record offset
    lda.l wep_tab+W_CD,x
    and #$00FF
    ; minigun spin-up: slower first shots
    ldx cur_sol
    sta s_firecd,x
    lda tmp_a
    cmp #3
    bne @nspin
    lda s_spin,x
    cmp #20
    bcs @spun
    inc s_spin,x
    lda #8
    sta s_firecd,x
@spun:
@nspin:
    ; Specialist suppression: faster fire
    lda s_class,x
    cmp #2
    bne @nsp
    lda s_firecd,x
    lsr a
    lsr a
    eor #$FFFF
    sec
    adc s_firecd,x
    sta s_firecd,x
@nsp:
    jsr spawn_shot
    ldx cur_sol
    ; if that emptied the magazine -> automatic reload, this is "running out of bullets"
    ldy tmp_b
    lda s_mag,y
    bne @nempty
    lda s_res,y
    beq @nempty
    jsr empty_reload
@nempty:
    rts

; empty_reload: soldier X ran dry -> count it; every 3rd time the "Cover me, I'm reloading!" callout plays
empty_reload:
    ldx cur_sol
    inc s_empty,x
    lda s_empty,x
    cmp #3
    bcc @nocall
    stz s_empty,x
    jsr vox_pick
    jsl voice_play
    ldx cur_sol
    jsl radio_reload_line
    ldx cur_sol
@nocall:
    jsr start_reload
    rts

start_reload:
    ldx cur_sol
    jsr sol_wy
    lda s_wep,y
    jsr wep_rec
    lda.l wep_tab+W_REL,x
    and #$00FF
    ldx cur_sol
    sta.b t0
    ; class reload multiplier (x/8)
    lda s_class,x
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+7,x
    and #$00FF
    tax
    lda.b t0
    jsl mul8
    lsr a
    lsr a
    lsr a
    sta.b t0
    ; gun skill: -12% reload time per rank
    ldx cur_sol
    jsr sol_wy
    lda s_wep,y
    cmp #6
    bcs @ng                 ; railgun: no gun-skill track
    asl a
    tay
    lda sv_gun,y
    beq @ng
    tay
@gr:
    lda.b t0
    lsr a
    lsr a
    lsr a
    eor #$FFFF
    sec
    adc.b t0
    sta.b t0
    dey
    bne @gr
@ng:
    lda.b t0
    ldx cur_sol
    sta s_reload,x
    lda #SFX_RELOAD
    jsr sol_sfx
    rts

finish_reload:
    ldx cur_sol
    jsr sol_wy
    lda s_wep,y
    jsr wep_rec
    lda.l wep_tab+W_MAG,x
    and #$00FF
    sec
    sbc s_mag,y             ; needed
    sta.b t0
    lda s_wep,y
    cmp #5
    beq @inf                ; pistol: infinite reserve
    lda s_res,y
    cmp.b t0
    bcs @enough
    sta.b t0
@enough:
    lda s_res,y
    sec
    sbc.b t0
    sta s_res,y
@inf:
    lda s_mag,y
    clc
    adc.b t0
    sta s_mag,y
    ldx cur_sol
    rts

; play SFX panned by soldier screen position (A = sfx)
sol_sfx:
    pha
    ldx cur_sol
    lda e_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc cam_x
    ldx #1
    cmp #90
    bcc @p
    ldx #0
    cmp #170
    bcc @p
    ldx #2
@p:
    pla
    jsl sfx_play
    ldx cur_sol
    rts

; spawn_shot: weapon record at tmp_c, weapon id tmp_a, soldier cur_sol
spawn_shot:
    ldx tmp_c
    lda.l wep_tab+W_SFX,x
    and #$00FF
    jsr sol_sfx
    ldx tmp_c
    lda.l wep_tab+W_PEL,x
    and #$00FF
    sta tmp_d               ; pellets
@pel:
    jsr alloc_bullet        ; y = bullet index*2 or carry set
    bcc @got
    rts
@got:
    ldx cur_sol
    ; origin: gun position
    lda mode
    cmp #1
    beq @side
    ; top-down: from centre, direction e_face (0-7)
    lda e_x,x
    sta b_x,y
    lda e_y,x
    sec
    sbc #(6<<4)
    sta b_y,y
    lda m3d_on
    beq @td8
    jsl m3d_shot_vel_l
    rep #$30
    bra @stats
@td8:
    lda e_face,x
    and #$0007
    asl a
    tax
    lda.l dvx,x
    sta b_vx,y
    lda.l dvy,x
    sta b_vy,y
    bra @stats
@side:
    lda s_aim,x
    asl a
    tax
    lda.l aim_oy,x
    sta.b t0
    lda.l aim_vx,x
    sta.b t1
    lda.l aim_vy,x
    sta b_vy,y
    ldx cur_sol
    lda e_y,x
    sec
    sbc.b t0
    sta b_y,y
    lda e_face,x
    beq @fr
    lda e_x,x
    sec
    sbc #(8<<4)
    sta b_x,y
    lda #0
    sec
    sbc.b t1
    sta b_vx,y
    bra @stats
@fr:
    lda e_x,x
    clc
    adc #(8<<4)
    sta b_x,y
    lda.b t1
    sta b_vx,y
@stats:
    ldx tmp_c
    ; scale velocity by weapon speed (vel*speed/128)
    lda.l wep_tab+W_SPD,x
    and #$00FF
    cmp #128
    beq @nscale
    sta.b t2
    lda b_vx,y
    jsr scale_t2
    sta b_vx,y
    lda b_vy,y
    jsr scale_t2
    sta b_vy,y
    ldx tmp_c
@nscale:
    ; spread for pellets / minigun
    lda.l wep_tab+W_SPR,x
    and #$00FF
    beq @nspr
    sta.b t2
    phy
    jsl rand
    ply
    and #$00FF
    sta.b t3
    lda.b t2
    asl a
    sta.b t4
    lda.b t3
    jsr mod_t4
    sec
    sbc.b t2
    ldx mode
    cpx #1
    bne @sprtd
    clc
    adc b_vy,y
    sta b_vy,y
    bra @sprd
@sprtd:
    ; top-down: perpendicular-ish spread on both axes
    pha
    clc
    adc b_vy,y
    sta b_vy,y
    pla
    clc
    adc b_vx,y
    sta b_vx,y
@sprd:
    ldx tmp_c
@nspr:
    ; damage (weapon level +20% each, class multiplier)
    lda.l wep_tab+W_DMG,x
    and #$00FF
    sta.b t0
    lda tmp_a
    asl a
    tax
    jsr wlvl_eff
    beq @nl
    sta.b t1
@lv:
    lda.b t0
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b t0
    sta.b t0
    dec.b t1
    bne @lv
@nl:
    ldx cur_sol
    lda s_dmgmul,x
    tax
    lda.b t0
    jsl mul8
    lsr a
    lsr a
    lsr a
    sta b_dmg,y
    ldx tmp_c
    lda.l wep_tab+W_LIFE,x
    and #$00FF
    sta b_life,y
    lda.l wep_tab+W_FLAG,x
    and #$00FF
    sta b_flag,y
    lda.l wep_tab+W_BUL,x
    and #$00FF
    sta b_type,y
    lda cur_sol
    sta b_own,y
    dec tmp_d
    beq @mz
    jmp @pel
@mz:
    ; muzzle flash fx at bullet origin
    lda b_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda b_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t1
    lda #FX_MUZZLE
    jsl fx_spawn
    rts
aim_oy:
    .dw 21<<4, 26<<4, 31<<4
aim_vx:
    .dw 128, 90, 0
aim_vy:
    .dw 0, -90 & $FFFF, -128 & $FFFF
dvx:
    .dw 128, 90, 0, -90 & $FFFF, -128 & $FFFF, -90 & $FFFF, 0, 90
dvy:
    .dw 0, 90, 128, 90, 0, -90 & $FFFF, -128 & $FFFF, -90 & $FFFF
; A (signed) * t2 / 128
scale_t2:
    cmp #$8000
    bcs @neg
    tax
    lda.b t2
    jsr mul16x8
    rts
@neg:
    eor #$FFFF
    inc a
    tax
    lda.b t2
    jsr mul16x8
    eor #$FFFF
    inc a
    rts
mul16x8:    ; X (0..255) * A (0..255) / 128
    phy
    txy
    tax
    tya
    jsl mul8
    ply
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    rts
mod_t4:     ; A mod t4
@l:
    cmp.b t4
    bcc @d
    sec
    sbc.b t4
    bra @l
@d:
    rts

alloc_bullet:
    ldy #0
@l:
    lda b_life,y
    beq @ok
    iny
    iny
    cpy #MAXB*2
    bne @l
    sec
    rts
@ok:
    clc
    rts

; ------------------------------------------------------------------ class skills (R) and gadgets (X)
soldier_skills:
    ldx cur_sol
    lda s_btnn,x
    and #BTN_R
    beq @nsk
    lda s_skillcd,x
    bne @nsk
    lda s_class,x
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l cls_tab+4,x
    and #$00FF
    plx
    ; skill trainer: -2 s cooldown per class-skill rank (humans' progression)
    sta.b t0
    lda s_class,x
    asl a
    tay
    lda sv_skill,y
    asl a
    eor #$FFFF
    sec
    adc.b t0
    jsr secs
    sta s_skillcd,x
    lda #SFX_SKILL
    jsr sol_sfx
    lda s_class,x
    asl a
    tax
    jsr (skill_tab,x)
@nsk:
    ldx cur_sol
    lda s_btnn,x
    and #BTN_X
    beq @ngd
    lda s_gadcd,x
    bne @ngd
    lda s_gren,x
    beq @ngd
    dec s_gren,x
    lda s_class,x
    asl a
    asl a
    asl a
    tay
    phx
    tyx
    lda.l cls_tab+5,x
    and #$00FF
    plx
    jsr secs
    sta s_gadcd,x
    lda s_class,x
    asl a
    tax
    jsr (gadget_tab,x)
@ngd:
    rts
secs:       ; A seconds -> frames (x60)
    sta.b t0
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b t0                ; *15
    asl a
    asl a                   ; *60
    rts
skill_tab:
    .dw skill_rush, skill_sentry, skill_heal, skill_scan
gadget_tab:
    .dw gad_poison, gad_crate, gad_smoke, gad_freeze

skill_rush:     ; Assault: invulnerable charge that slams enemies (sonic wave)
    ldx cur_sol
    lda #24
    sta s_rush,x
    lda #30
    sta s_inv,x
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
    lda #FX_SONIC
    jsl fx_spawn
    ; knock back + damage enemies within 48px in front
    ldx cur_sol
    lda #48
    sta.b t4
    lda #40
    sta.b t6
    jsl area_damage
    rts
skill_sentry:   ; Tech: deploy auto turret
    ldx cur_sol
    lda #AO_SENTRY
    ldy #720
    jsl ally_spawn
    rts
skill_heal:     ; Specialist: team heal + quick revive
    ldy #0
@l:
    lda e_type,y
    beq @n
    lda s_down,y
    beq @hp
    lda #0
    sta s_down,y
    lda e_hpmax,y
    lsr a
    sta e_hp,y
    lda #90
    sta s_inv,y
    bra @fx
@hp:
    lda e_hp,y
    clc
    adc #40
    cmp e_hpmax,y
    bcc @s
    lda e_hpmax,y
@s:
    sta e_hp,y
@fx:
    phy
    lda e_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda e_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc #24
    sta.b t1
    lda #FX_HEAL
    jsl fx_spawn
    ply
@n:
    iny
    iny
    cpy #8
    bne @l
    lda #SFX_HEAL
    ldx #0
    jsl sfx_play
    rts
skill_scan:     ; Support: mark all enemies -> double damage
    ldy #8
@l:
    lda e_type,y
    beq @n
    lda #480
    sta e_mark,y
@n:
    iny
    iny
    cpy #MAXE*2
    bne @l
    lda #480
    sta scan_t
    lda #SFX_ALARM
    ldx #0
    jsl sfx_play
    rts
gad_poison:
    lda #8
    bra throw_grenade
gad_smoke:
    lda #9
    bra throw_grenade
gad_freeze:
    lda #10
throw_grenade:  ; A = flag set (8 poison, 9 smoke, 10 freeze) ; arcing grenade bullet
    sta.b t7
    jsr alloc_bullet
    bcc @ok
    rts
@ok:
    ldx cur_sol
    lda e_x,x
    sta b_x,y
    lda e_y,x
    sec
    sbc #(24<<4)
    sta b_y,y
    lda mode
    cmp #1
    bne @td
    lda #56
    ldx cur_sol
    lda e_face,x
    beq @r
    lda #-56 & $FFFF
    bra @v
@r:
    lda #56
@v:
    sta b_vx,y
    lda #-60 & $FFFF
    sta b_vy,y
    lda #$0004              ; gravity flag
    bra @set
@td:
    lda e_face,x
    and #$0007
    asl a
    tax
    lda.l dvx,x
    lsr a
    cmp #$4000
    bcc @p1
    ora #$8000
@p1:
    sta b_vx,y
    lda.l dvy,x
    lsr a
    cmp #$4000
    bcc @p2
    ora #$8000
@p2:
    sta b_vy,y
    lda #0
@set:
    ora #$0002              ; explosive
    sta b_flag,y
    lda.b t7
    xba
    ora b_flag,y
    sta b_flag,y
    lda #3
    sta b_type,y
    lda #50
    sta b_life,y
    lda #30
    sta b_dmg,y
    lda cur_sol
    sta b_own,y
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    rts
gad_crate:
    ldx cur_sol
    lda #AO_CRATE
    ldy #900
    jsl ally_spawn
    lda #SFX_PICKUP
    ldx #0
    jsl sfx_play
    rts

; ------------------------------------------------------------------ downed / revive
soldier_downed:
    ldx cur_sol
    dec s_down,x
    bne @bleed
    ; bled out: dead until section clear / room clear
    lda #$7FFF
    sta s_down,x
@bleed:
    ; revive: any other alive soldier within 20px for 90 frames
    ldy #0
@l:
    cpy cur_sol
    beq @n
    lda e_type,y
    beq @n
    lda s_down,y
    bne @n
    lda e_x,y
    sec
    sbc e_x,x
    bpl @p
    eor #$FFFF
    inc a
@p:
    cmp #(20<<4)
    bcs @n
    lda e_y,y
    sec
    sbc e_y,x
    bpl @p2
    eor #$FFFF
    inc a
@p2:
    cmp #(24<<4)
    bcs @n
    inc s_revive,x
    lda s_revive,x
    cmp #90
    bcc @anim
    stz s_down,x
    stz s_revive,x
    lda e_hpmax,x
    lsr a
    sta e_hp,x
    lda #90
    sta s_inv,x
    lda #SFX_HEAL
    ldx #0
    jsl sfx_play
    ldx cur_sol
    bra @anim
@n:
    iny
    iny
    cpy #8
    bne @l
@anim:
    ; downed frame
    lda mode
    cmp #1
    bne @tdf
    lda s_class,x
    xba
    ora #$0066              ; top 6 (downed), bottom 6 (downed)
    sta e_frame,x
    rts
@tdf:
    lda s_class,x
    xba
    sta e_frame,x
    rts

; damage_soldier: X = soldier, A = raw damage
damage_soldier:
    sta.b t0
    lda s_inv,x
    bne @no
    lda sv_cheat            ; GOD cheat: human players take no damage (not in versus)
    and #CHEAT_GOD
    beq @ng
    lda s_ctrl,x
    cmp #4
    bcs @ng
    lda mode
    cmp #3
    bne @no
@ng:
    lda s_down,x
    bne @no
    lda s_respawn,x
    bne @no
    lda s_rush,x
    bne @no
    ; armor % reduction + armor level (+20% with a body armour set)
    lda s_armor,x
    clc
    adc sv_alvl
    adc sv_alvl
    adc sv_alvl
    adc sv_alvl
    adc sv_alvl
    sta.b t1
    ; Assault with the Shield Pistol: the riot shield takes 15% more
    lda s_class,x
    bne @nsh
    phx
    txa
    asl a
    clc
    adc s_wsel,x
    adc s_wsel,x
    tay
    plx
    lda s_wep,y
    cmp #5
    bne @nsh
    lda.b t1
    clc
    adc #15
    sta.b t1
@nsh:
    jsr armour_set
    bcc @nas
    lda.b t1
    clc
    adc #20
    sta.b t1
@nas:
    lda #100
    sec
    sbc.b t1
    tay
    phx
    tyx
    lda.b t0
    jsl mul8
    plx
    ldy #100
    phx
    tyx
    jsl div16
    plx
    bne @nz
    lda #1
@nz:
    sta.b t0
    lda e_hp,x
    sec
    sbc.b t0
    beq @down
    bmi @down
    sta e_hp,x
    lda #40
    sta s_inv,x
    stx tmp_d
    lda #SFX_HURT
    ldx #0
    jsl sfx_play
    ldx tmp_d
    lda s_ctrl,x
    cmp #4
    bcs @no
    lda #6
    ldx #1
    jsl fx_flash
    ldx tmp_d
@no:
    rts
@down:
    stz e_hp,x
    lda mode
    cmp #3
    beq @rl
    lda #1500
    sta s_down,x
    stz s_revive,x
    lda #SFX_DIE
    stx tmp_d
    ldx #0
    jsl sfx_play
    ldx tmp_d
    rts
@rl:
    jsl rl_killed
    rts

; ------------------------------------------------------------------ animation keys for streaming
soldier_anim:
    ldx cur_sol
    lda mode
    cmp #1
    bne @td
    ; top frame: aim (+3 recoil while firecd high)
    lda s_aim,x
    sta.b t0
    lda s_firecd,x
    cmp #3
    bcc @nr
    lda s_reload,x
    bne @nr
    lda.b t0
    clc
    adc #3
    sta.b t0
@nr:
    ; bottom: jump / run / idle
    lda s_ground,x
    bne @g
    lda #5
    bra @b
@g:
    lda e_vx,x
    beq @idle
    inc e_anim,x
    lda e_anim,x
    lsr a
    lsr a
    lsr a
    and #$0003
    inc a
    bra @b
@idle:
    lda #0
@b:
    sta.b t1
    lda.b t0
    asl a
    asl a
    asl a
    asl a
    ora.b t1
    sta.b t1
    lda s_class,x
    xba
    ora.b t1
    sta e_frame,x
    rts
@td:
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
    lda s_class,x
    xba
    ora.b t0
    sta e_frame,x
    rts

; ------------------------------------------------------------------ radio line helper
; radio_reload_line: show "COVER ME, I'M RELOADING!" for soldier X on the radio row
radio_reload_line:
    rep #$30
    lda s_scheme,x
    cmp #6
    bne @cm
    lda #(str_clown_laugh & $FFFF)
    sta radio_ptr
    lda #(str_clown_laugh >> 16)
    sta radio_ptr+2
    bra @tm
@cm:
    lda #(str_cover_me & $FFFF)
    sta radio_ptr
    lda #(str_cover_me >> 16)
    sta radio_ptr+2
@tm:
    lda #120
    sta radio_timer
    txa
    lsr a
    sta radio_who
    lda #1
    sta radio_new
    rtl

; radio: A = message word ptr (text bank), X = speaker id
radio_say:
    rep #$30
    sta radio_ptr
    lda #(mis_tab >> 16)
    sta radio_ptr+2
    lda #200
    sta radio_timer
    txa
    ora #$0080              ; speaker id flag (not a soldier)
    sta radio_who
    lda #1
    sta radio_new
    lda #SFX_RADIO
    ldx #0
    jsl sfx_play
    rtl

; ------------------------------------------------------------------ bullets
bullets_update:
    rep #$30
    ldy #0
@l:
    sty cur_bul
    lda b_life,y
    bne @live
    jmp @n
@live:
    dec a
    sta b_life,y
    bne @alive
    ; grenade explodes at end of life
    lda b_flag,y
    and #$0002
    beq @n2
    jsr bullet_explode
@n2:
    jmp @n
@alive:
    ; gravity
    lda b_flag,y
    and #$0004
    beq @ng
    lda b_vy,y
    clc
    adc #4
    sta b_vy,y
@ng:
    lda b_x,y
    clc
    adc b_vx,y
    sta b_x,y
    lda b_y,y
    clc
    adc b_vy,y
    sta b_y,y
    ; ground hit (side) for gravity projectiles
    lda mode
    cmp #1
    bne @nog
    lda b_y,y
    cmp #(GROUND<<4)
    bcc @nog
    lda b_flag,y
    and #$0002
    beq @kill
    jsr bullet_explode
    bra @kill
@nog:
    lda m3d_on
    beq @scr
    jmp @on3
@scr:
    ; off-screen
    lda b_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc cam_x
    cmp #264
    bcc @on
    cmp #$FFF8
    bcc @kill
@on:
    lda b_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    cmp #228
    bcs @kill
@on3:
    ; top-down walls
    lda mode
    cmp #1
    beq @coll
    lda b_x,y
    sta.b t4
    lda b_y,y
    clc
    adc #(4<<4)
    sta.b t5
    ldx #0
    sty tmp_a
    jsr td_collide
    ldy tmp_a
    bcc @coll
    lda b_flag,y
    and #$0002
    beq @kill
    jsr bullet_explode
    bra @kill
@coll:
    sty tmp_a
    lda b_own,y
    cmp #$10
    bcs @enemyb
    jsl bullet_vs_enemies   ; carry set = consumed
    bra @hit
@enemyb:
    jsl bullet_vs_soldiers
@hit:
    ldy tmp_a
    bcc @n
@kill:
    ldy cur_bul
    lda #0
    sta b_life,y
@n:
    ldy cur_bul
    iny
    iny
    cpy #MAXB*2
    beq @done
    jmp @l
@done:
    rtl

; explosive bullet (grenade / GL / exploder): Y = bullet
bullet_explode:
    sty tmp_b
    lda b_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t0
    lda b_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b t1
    lda b_flag,y
    xba
    and #$00FF
    cmp #9
    beq @smoke
    cmp #10
    beq @freeze
    cmp #8
    beq @poison
    ; frag / GL explosion
    lda #FX_EXPLO
    jsl fx_spawn
    lda #SFX_EXPLODE
    ldx #0
    jsl sfx_play
    lda #10
    sta shake_timer
    lda #4
    ldx #0
    jsl fx_flash
    ldy tmp_b
    lda b_dmg,y
    sta.b t6
    lda #36
    sta.b t4
    lda b_x,y
    sta.b t2
    lda b_y,y
    sta.b t3
    lda b_own,y
    sta.b t7
    jsl blast_at
    rts
@poison:
    lda #FX_GOO
    jsl fx_spawn
    lda #AO_POISON
    bra @cloud
@smoke:
    lda #AO_SMOKE
@cloud:
    pha
    ldy tmp_b
    lda b_x,y
    sta.b t2
    lda b_y,y
    sta.b t3
    pla
    ldy #480
    jsl ally_spawn_at
    lda #SFX_SPIT
    ldx #0
    jsl sfx_play
    rts
@freeze:
    lda #FX_FREEZE
    jsl fx_spawn
    lda #SFX_FREEZE
    ldx #0
    jsl sfx_play
    ldy tmp_b
    lda b_x,y
    sta.b t2
    lda b_y,y
    sta.b t3
    jsl freeze_at
    rts

; ------------------------------------------------------------------ effects
; fx_spawn: A = type, t0 = x (world px), t1 = y (px)
fx_spawn:
    rep #$30
    pha
    ldx #0
@l:
    lda f_type,x
    beq @ok
    inx
    inx
    cpx #MAXF*2
    bne @l
    pla
    rtl
@ok:
    pla
    sta f_type,x
    lda.b t0
    sta f_x,x
    lda.b t1
    sta f_y,x
    stz f_t,x
    stz f_v,x
    rtl
fx_update:
    rep #$30
    ldx #0
@l:
    lda f_type,x
    beq @n
    inc f_t,x
    lda f_type,x
    cmp #FX_SALVAGE
    bcs @pick
    asl a
    phx
    tax
    lda.l fx_life-2,x
    plx
    cmp f_t,x
    beq @kill
    bcs @n
@kill:
    stz f_type,x
    bra @n
@pick:
    cmp #FX_TEXT
    beq @n
    ; pickups: collected by soldiers touching; expire after 10s
    lda f_t,x
    cmp #600
    bcc @chk
    stz f_type,x
    bra @n
@chk:
    stx tmp_a
    jsl pickup_check
    ldx tmp_a
@n:
    inx
    inx
    cpx #MAXF*2
    bne @l
    rtl
fx_life:
    .dw 24, 16, 16, 8, 3, 30, 30, 30, 20

; ------------------------------------------------------------------ HUD (BG3)
hud_init:
    rep #$30
    ; dark panel top rows 0-2
    ldx #0
    lda #$2012              ; solid dark tile, prio
@l:
    sta.l BG3_MAP,x
    inx
    inx
    cpx #192
    bne @l
    lda #$FFFF
    sta hud_dirty
    sta hud_dirty+2
    stz hud_tick
    rtl
hud_update:
    rep #$30
    inc hud_tick
    lda hud_tick
    and #$0003
    beq @full
    jmp @radio
@full:
    ; 3+ soldiers: compact two-per-row HUD
    jsr count_soldiers
    cmp #3
    bcc @wide
    jsr hud_compact
    jmp @row2
@wide:
    ; per soldier rows 0 and 1
    ldx #0
@sl:
    stx cur_sol
    lda e_type,x
    bne @draw
    jmp @next
@draw:
    txa
    lsr a
    sta.b t1                ; row
    ; label P1/P2/MERCER/BOT
    lda s_ctrl,x
    asl a
    tay
    phx
    tyx
    lda.l hud_lbl_ptrs,x
    plx
    sta.b ptr0
    lda #(hud_lbl_ptrs >> 16)
    sta.b ptr0+2
    lda #0
    sta.b t0
    lda #$2C12
    and #$FF00
    sta.b t2
    lda.b t1
    pha
    jsl print
    pla
    sta.b t1
    ldx cur_sol
    ; HP bar: 8 segments
    lda s_down,x
    beq @hp
    lda #4
    sta.b t0
    lda #$2400
    sta.b t2
    LDPTR ptr0, str_down_hud
    jsl print
    ldx cur_sol
    txa
    lsr a
    sta.b t1
    jmp @ammo
@hp:
    lda e_hp,x
    asl a
    asl a
    asl a
    asl a                   ; hp*16
    pha
    lda e_hpmax,x
    tax
    pla
    jsl div16               ; segments*2 (0..16)
    sta.b t5
    ldx cur_sol
    txa
    lsr a
    sta.b t1
    lda #4
    sta.b t0
    ldy #0
@seg:
    lda.b t5
    cmp #2
    bcs @fullseg
    cmp #1
    beq @half
    lda #$2409+2
    bra @ps
@half:
    lda #$240A
    bra @ps
@fullseg:
    lda #$2409
@ps:
    phy
    jsl put_tile
    ply
    lda.b t5
    sec
    sbc #2
    bpl @s2
    lda #0
@s2:
    sta.b t5
    inc.b t0
    iny
    cpy #8
    bne @seg
@ammo:
    ; weapon short name + mag/res
    ldx cur_sol
    jsr sol_wy
    lda s_wep,y
    asl a
    tax
    lda.l wep_s_ptrs,x
    sta.b ptr0
    lda #(wep_s_ptrs >> 16)
    sta.b ptr0+2
    lda #13
    sta.b t0
    lda #$2C00
    sta.b t2
    lda.b t1
    pha
    jsl print
    pla
    sta.b t1
    ldx cur_sol
    jsr sol_wy
    ldx cur_sol
    lda s_reload,x
    beq @mag
    lda #16
    sta.b t0
    lda #$2400
    sta.b t2
    lda.b t1
    pha
    LDPTR ptr0, str_reload_hud
    jsl print
    pla
    sta.b t1
    bra @gren
@mag:
    lda #16
    sta.b t0
    lda #$2000
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    lda s_mag,y
    jsl print_num
    lda #18
    sta.b t0
    lda #'/'|$2000
    jsl put_tile
    lda #19
    sta.b t0
    lda #3
    sta.b t3
    ldx cur_sol
    jsr sol_wy
    lda s_res,y
    cmp #999
    bcc @r
    lda #999
@r:
    jsl print_num
@gren:
    ; grenades + skill ready
    ldx cur_sol
    lda #23
    sta.b t0
    lda #$200D
    jsl put_tile
    lda #24
    sta.b t0
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    ldx cur_sol
    lda s_gren,x
    jsl print_num
    ldx cur_sol
    lda #26
    sta.b t0
    lda s_skillcd,x
    beq @rdy
    lda #$300F
    bra @sk
@rdy:
    lda #$2C0F
@sk:
    jsl put_tile
    ldx cur_sol
    lda s_gadcd,x
    bne @gnr
    lda #27
    sta.b t0
    lda #$2816
    jsl put_tile
    bra @next
@gnr:
    lda #27
    sta.b t0
    lda #$3016
    jsl put_tile
@next:
    ldx cur_sol
    inx
    inx
    cpx #4                  ; rows for soldiers 0,1 only (reloaded uses score row)
    bcs @row2
    jmp @sl
@row2:
    jsl hud_row2            ; game2: objective / wave / boss bar / reloaded score
@radio:
    rep #$30
    lda radio_new
    beq @rt
    stz radio_new
    jsr radio_draw
@rt:
    lda radio_timer
    beq @ann
    dec radio_timer
    bne @ann
    lda radio_row
    sta.b t0
    lda #3
    sta.b t1
    jsl text_clear_rows
@ann:
    rtl
count_soldiers:
    ldx #0
    stz.b t0
@l:
    lda e_type,x
    beq @n
    inc.b t0
@n:
    inx
    inx
    cpx #8
    bne @l
    lda.b t0
    rts
; compact HUD: soldier k at row k/2, column (k&1)*16
;  LL HHHHH WW MM gS
hud_compact:
    ldx #0
@sl:
    stx cur_sol
    lda e_type,x
    bne @d
    jmp @next
@d:
    txa
    lsr a
    lsr a
    sta.b t1                ; row
    txa
    and #$0002
    asl a
    asl a
    asl a                   ; 0 or 16
    sta tmp_c               ; base column
    sta.b t0
    lda s_ctrl,x
    asl a
    tax
    lda.l hud_lbl_ptrs,x
    sta.b ptr0
    lda #(hud_lbl_ptrs >> 16)
    sta.b ptr0+2
    lda #$2C00
    sta.b t2
    lda.b t1
    pha
    jsl print
    pla
    sta.b t1
    ldx cur_sol
    ; 5-segment HP bar (or DOWN)
    lda tmp_c
    clc
    adc #2
    sta.b t0
    lda s_down,x
    beq @hp
    lda #$2400
    sta.b t2
    LDPTR ptr0, str_down_short
    jsl print
    bra @ammo
@hp:
    lda e_hp,x
    asl a
    asl a
    sta.b t5
    asl a
    clc
    adc.b t5                ; hp*10... (*12 approx with shifts) -> use *10
    sec
    sbc.b t5
    sbc.b t5
    sbc.b t5
    sbc.b t5
    sbc.b t5
    sbc.b t5
    sta.b t5
    lda e_hp,x
    asl a
    sta.b t6
    asl a
    asl a
    clc
    adc.b t6                ; hp*10
    pha
    lda e_hpmax,x
    tax
    pla
    jsl div16
    sta.b t5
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
    bpl @s2
    lda #0
@s2:
    sta.b t5
    inc.b t0
    iny
    cpy #5
    bne @seg
@ammo:
    ldx cur_sol
    jsr sol_wy
    lda s_wep,y
    asl a
    tax
    lda.l wep_s_ptrs,x
    sta.b ptr0
    lda #(wep_s_ptrs >> 16)
    sta.b ptr0+2
    lda tmp_c
    clc
    adc #8
    sta.b t0
    lda #$2C00
    sta.b t2
    lda.b t1
    pha
    jsl print
    pla
    sta.b t1
    lda tmp_c
    clc
    adc #11
    sta.b t0
    ldx cur_sol
    lda s_reload,x
    beq @mag
    lda #'R'|$2400
    jsl put_tile
    inc.b t0
    lda #'L'|$2400
    jsl put_tile
    bra @gr
@mag:
    lda #$2000
    sta.b t2
    lda #2
    sta.b t3
    stz.b t7
    ldx cur_sol
    jsr sol_wy
    lda s_mag,y
    cmp #99
    bcc @m
    lda #99
@m:
    jsl print_num
@gr:
    lda tmp_c
    clc
    adc #14
    sta.b t0
    ldx cur_sol
    lda s_skillcd,x
    beq @rdy
    lda #$300F
    bra @sk
@rdy:
    lda #$2C0F
@sk:
    jsl put_tile
@next:
    ldx cur_sol
    inx
    inx
    cpx #8
    beq @x
    jmp @sl
@x:
    rts

radio_draw:
    lda radio_row
    sta.b t0
    lda #3
    sta.b t1
    jsl text_clear_rows
    lda radio_who
    and #$0080
    bne @spk
    ; soldier callout: name from HUD label
    lda radio_who
    asl a
    tax
    lda s_ctrl,x
    asl a
    tax
    lda.l hud_lbl_ptrs,x
    bra @nm
@spk:
    lda radio_who
    and #$007F
    asl a
    tax
    lda.l spk_ptrs,x
@nm:
    sta.b ptr0
    lda #(spk_ptrs >> 16)
    sta.b ptr0+2
    lda #1
    sta.b t0
    lda radio_row
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda radio_ptr
    sta.b ptr0
    lda radio_ptr+2
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda radio_row
    inc a
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rts
