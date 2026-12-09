; ===================================================================== front end: boot, title, hub, facilities, dialogue
; ------------------------------------------------------------------ helpers
; any of the given buttons newly pressed on pad 0 or 1 -> A nonzero
pressed_any:
    rep #$30
    sta.b t9
    lda.b joyn
    ora.b joyn+2
    and.b t9
    rtl

; wait N frames (A)
wait_n:
    rep #$30
    sta tmp_c
@l:
    jsl wait_frame
    dec tmp_c
    bne @l
    rtl

; ------------------------------------------------------------------ dialogue (typewriter radio text)
; run_dialogue: ptr script in dlg_ptr (long). Blocking. Uses rows 19-26.
run_dialogue:
    rep #$30
    stz ko_dlg
    lda ko_on
    beq run_dialogue_entry
    lda.b dlg_ptr
    sta.b ptr0
    lda.b dlg_ptr+2
    sta.b ptr0+2
    jsl ko_find_l
    bcc run_dialogue_entry
    lda.b ptr0
    sta.b dlg_ptr
    lda.b ptr0+2
    sta.b dlg_ptr+2
    lda #1
    sta ko_dlg
    lda ko_n                ; whatever is on screen now stays; pages reuse the rest of the cache
    sta ko_pin
run_dialogue_entry:
    lda.b [dlg_ptr]
    and #$00FF
    cmp #$00FF
    bne @go
    ; clear panel
    lda #19
    ldx ko_dlg
    beq @c1
    lda #17
@c1:
    sta.b t0
    lda #10
    sta.b t1
    jsl text_clear_rows
    jsl wait_frame
    rtl
@go:
    ldx ko_dlg
    beq @eng
    jmp ko_page
@eng:
    sta tmp_a               ; speaker
    ; panel
    lda #1
    sta.b t0
    lda #19
    sta.b t1
    lda #30
    sta.b t2
    lda #7
    sta.b t3
    jsl draw_panel
    ; speaker name (amber)
    lda tmp_a
    asl a
    tax
    lda.l spk_ptrs,x
    sta.b ptr0
    lda #(spk_ptrs >> 16)
    sta.b ptr0+2
    lda #3
    sta.b t0
    lda #20
    sta.b t1
    lda #$2C00              ; palette 3, prio
    sta.b t2
    jsl print
    lda #SFX_RADIO
    ldx #0
    jsl sfx_play
    ; typewriter: advance pointer past speaker byte
    inc.b dlg_ptr
    lda #3
    sta dlg_pos             ; column
    lda #22
    sta tmp_b               ; row
@type:
    lda.b [dlg_ptr]
    and #$00FF
    beq @eol
    inc.b dlg_ptr
    cmp #10
    bne @ch
    lda #3
    sta dlg_pos
    inc tmp_b
    bra @type
@ch:
    ora #$2000              ; palette 0 + prio
    pha
    lda dlg_pos
    sta.b t0
    lda tmp_b
    sta.b t1
    pla
    jsl put_tile
    inc dlg_pos
    ; skip delay if button held
    lda.b joy
    and #(BTN_A|BTN_B)
    bne @type
    lda.b frame
    and #$0003
    bne @nb
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nb:
    jsl wait_frame
    bra @type
@eol:
    inc.b dlg_ptr           ; skip terminator
    ; prompt arrow
    lda #28
    sta.b t0
    lda #25
    sta.b t1
    lda #$2C10
    jsl put_tile
@wait:
    jsl wait_frame
    lda #(BTN_A|BTN_B|BTN_START)
    jsl pressed_any
    beq @wait
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    jmp run_dialogue_entry
run_dialogue_next:
    rep #$30
    jmp run_dialogue_entry

; Korean page: bigger box (rows 17-26), 16x16 glyph lines two rows apart
ko_page:
    sta tmp_a
    jsl ko_flush_l
    lda #1
    sta.b t0
    lda #17
    sta.b t1
    lda #30
    sta.b t2
    lda #10
    sta.b t3
    jsl draw_panel
    lda tmp_a
    asl a
    tax
    lda.l spk_ptrs,x
    sta.b ptr0
    lda #(spk_ptrs >> 16)
    sta.b ptr0+2
    lda #3
    sta.b t0
    lda #18
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda #SFX_RADIO
    ldx #0
    jsl sfx_play
    inc.b dlg_ptr
    lda #3
    sta dlg_pos
    lda #20
    sta tmp_b
@type:
    rep #$30
    lda.b [dlg_ptr]
    and #$00FF
    beq @eol
    cmp #10
    bne @ch
    inc.b dlg_ptr
    lda #3
    sta dlg_pos
    inc tmp_b
    inc tmp_b
    bra @type
@ch:
    jsl ko_type_char_l
    lda.b joy
    and #(BTN_A|BTN_B)
    bne @type
    lda.b frame
    and #$0003
    bne @nb
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nb:
    jsl wait_frame
    bra @type
@eol:
    inc.b dlg_ptr
    lda #28
    sta.b t0
    lda #25
    sta.b t1
    lda #$2C10
    jsl put_tile
@wait:
    jsl wait_frame
    lda #(BTN_A|BTN_B|BTN_START)
    jsl pressed_any
    beq @wait
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    jmp run_dialogue_next

; set dlg_ptr from a word pointer table entry (bank of text): A = label low word
set_dlg:
    rep #$30
    sta.b dlg_ptr
    lda #(mis_tab >> 16)
    sta.b dlg_ptr+2
    rtl

; ------------------------------------------------------------------ generic vertical menu
; menu_run: ptr1 = table of word string pointers (bank of text), t9 = count, tmp_a = first row, col 6
; returns A = index or $FFFF (B pressed). sel preserved between calls by caller.
menu_draw:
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
    pla
    pha
    jsl menu_row
    sta.b t1
    lda #6
    sta.b t0
    lda #$2000
    sta.b t2
    jsl print
    ply
    iny
    cpy tmp_b
    bne @l
    rtl
; A = item index -> screen row (tmp_a + i; Korean: two rows per item, kept on screen)
menu_row:
    rep #$30
    ldx ko_on
    bne @ko
    clc
    adc tmp_a
    rtl
@ko:
    asl a
    sta ko_t
    lda tmp_b
    dec a
    asl a
    clc
    adc tmp_a
    cmp #26
    bcc @fit
    lda #25
    sec
    sbc tmp_b
    sbc tmp_b
    inc a
    inc a
    bra @b
@fit:
    lda tmp_a
@b:
    clc
    adc ko_t
    rtl
menu_cursor_c12:
    rep #$30
    lda #12
    sta cur_col
    bra mc_go
menu_cursor:
    ; draw cursor at row tmp_a + sel, clear others (count tmp_b)
    rep #$30
    lda #4
    sta cur_col
mc_go:
    ldy #0
@l:
    phy
    tya
    jsl menu_row
    sta.b t1
    lda cur_col
    sta.b t0
    pla
    pha
    cmp.b sel
    bne @blank
    lda #$2C10
    bra @p
@blank:
    lda #$2020
@p:
    jsl put_tile
    ply
    iny
    cpy tmp_b
    bne @l
    rtl
; menu_input: handles up/down on sel with count tmp_b; returns A = 1 accept, 2 back, 0 none
menu_input:
    rep #$30
    lda #BTN_UP
    jsl pressed_any
    beq @nu
    lda.b sel
    bne @u
    lda tmp_b
@u:
    dec a
    sta.b sel
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nu:
    lda #BTN_DOWN
    jsl pressed_any
    beq @nd
    lda.b sel
    inc a
    cmp tmp_b
    bcc @d
    lda #0
@d:
    sta.b sel
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nd:
    lda #(BTN_A|BTN_START)
    jsl pressed_any
    beq @na
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    lda #1
    rtl
@na:
    lda #BTN_B
    jsl pressed_any
    beq @no
    lda #SFX_UI_BACK
    ldx #0
    jsl sfx_play
    lda #2
    rtl
@no:
    lda #0
    rtl

; ------------------------------------------------------------------ BOOT: your splash screens, then the fan-project notice
boot_scene:
    rep #$30
    ldx #0
@sp:
    lda.l splash_tab+4,x        ; chr size (0 = end of table)
    bne @show
    jmp @notice
@show:
    phx
    stx tmp_d
    jsl scene_begin
    ldx tmp_d
    lda.l splash_tab,x
    sta.b ptr0
    lda.l splash_tab+2,x
    sta.b ptr0+2
    lda.l splash_tab+4,x
    sta.b t1
    stz.b t0
    jsl vram_upload_now
    ldx tmp_d
    lda.l splash_tab+6,x
    sta.b ptr0
    lda.l splash_tab+8,x
    sta.b ptr0+2
    lda #VRAM_BG1MAP
    sta.b t0
    lda #2048
    sta.b t1
    jsl vram_upload_now
    ldx tmp_d
    lda.l splash_tab+10,x
    sta.b ptr0
    lda.l splash_tab+12,x
    sta.b ptr0+2
    lda #32
    sta.b t0
    lda #96
    sta.b t1
    jsl pal_load
    lda PAL_BUF+66              ; backdrop = first palette colour 1 region fallback
    lda #$0011                  ; BG1 + OBJ
    sta s_tm
    jsl scene_end
    jsl fade_in
    lda #180
    sta.b state_timer
@hold:
    jsl wait_frame
    lda #(BTN_A|BTN_START|BTN_B)
    jsl pressed_any
    bne @skip
    dec.b state_timer
    bne @hold
@skip:
    jsl fade_out
    plx
    txa
    clc
    adc #14
    tax
    jmp @sp
@notice:
    jsl cutscene_play
    rep #$30
    lda #ST_TITLE
    sta.b game_state
    rtl
black_backdrop:
    lda #0
    sta PAL_BUF
    sta PAL_BASE
    lda #1
    sta pal_dirty
    rts

draw_insignia:
    ; copy insignia_map (6x6 words) into BG3 shadow at col 13 row 3
    rep #$30
    ldy #0
    lda #(3*32+13)*2
    sta.b t4
@r:
    ldx.b t4
    lda #6
    sta.b t5
@c:
    phx
    tyx
    lda.l insignia_map,x
    plx
    sta.l BG3_MAP,x
    inx
    inx
    iny
    iny
    dec.b t5
    bne @c
    lda.b t4
    clc
    adc #64
    sta.b t4
    cpy #72
    bne @r
    lda #$FFFF
    sta hud_dirty
    sta hud_dirty+2
    rts

; ------------------------------------------------------------------ TITLE: key art + menu
title_scene:
    rep #$30
    jsl scene_begin
    UPLOAD $0000, title_chr, title_chr_SIZE
    UPLOAD VRAM_BG1MAP, title_map, 2048
    PALLOAD 32, title_pal, 96
    jsr black_backdrop
    lda #$0015                  ; BG1 + BG3 + OBJ
    sta s_tm
    PRINT 11, 27, $3000, str_fan
    jsl scene_end
    lda #MUS_TITLE
    jsl music_play
    stz.b sel
    stz tmp_d                   ; 0 = press start, 1 = menu
    jsl fade_in
@loop:
    rep #$30
    ; lightning flicker on the eyes: brief red additive flash every few seconds
    lda.b frame
    and #$00FF
    cmp #8
    bcs @nofl
    lda #$0000
    sta s_cgwsel
    lda #$0001                  ; add fixed colour on BG1
    sta s_cgadsub
    lda.b frame
    and #$0002
    beq @f2
    lda #$000C
    bra @f3
@f2:
    lda #$0006
@f3:
    sta s_coldata
    bra @fdone
@nofl:
    stz s_cgadsub
@fdone:
    lda tmp_d
    bne @menu
    lda.b frame
    and #$0020
    beq @hide
    PRINT 15, 23, $2C00, str_press_start
    bra @chk
@hide:
    PRINT 15, 23, $2000, str_blank16
@chk:
    lda #(BTN_START|BTN_A)
    jsl pressed_any
    beq @next
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    lda #1
    sta tmp_d
    PRINT 15, 23, $2000, str_blank16
    bra @next
@menu:
    lda #22
    sta tmp_a
    lda #4
    sta tmp_b
    ldy #0
@tm:
    phy
    tya
    jsl menu_row
    sta.b t1
    lda #14
    sta.b t0
    lda #$2000
    sta.b t2
    tya
    asl a
    tax
    lda.l title_items,x
    sta.b ptr0
    lda #(str_menu_campaign >> 16)
    sta.b ptr0+2
    jsl print
    ply
    iny
    cpy #4
    bne @tm
    jsl menu_cursor_c12
    jsl menu_input
    cmp #1
    beq @accept
@next:
    jsl wait_frame
    jmp @loop
@accept:
    rep #$30
    stz s_cgadsub
    lda.b sel
    cmp #3
    bne @nset
    jsl fade_out
    jsl settings_menu_l
    rtl                     ; back to the title
@nset:
    cmp #2
    beq @rl
    cmp #1
    beq @cont
    jsl save_defaults
    jsl save_write
@cont:
    jsl fade_out
    lda #ST_HUB
    sta.b game_state
    stz hub_intro_done
    rtl
@rl:
    jsl fade_out
    lda #ST_RELOADED
    sta.b game_state
    rtl
title_items:
    .dw str_menu_campaign & $FFFF, str_menu_continue & $FFFF, str_menu_reloaded & $FFFF, str_menu_settings & $FFFF
title_heading:
    .dw 0, 1, 0, 31

; ------------------------------------------------------------------ HUB: Outpost Zero (Mode 7 rotating base)
hub_scene:
    rep #$30
    lda hub_intro_done
    bne @nointro
    lda #1
    sta hub_intro_done
    lda sv_done
    bne @nointro
    ; first arrival: Kane's welcome over the comms (text scene)
    jsl scene_menu
    jsr draw_insignia
    jsl scene_end
    jsl fade_in
    lda #(hub_intro & $FFFF)
    jsl set_dlg
    jsl run_dialogue
    jsl fade_out
@nointro:
    lda #1
    jsl m7_scene
    jsl scene_end
    lda #MUS_HUB
    jsl music_play
    lda hub_sel
    asl a
    tax
    lda.l hub_angles,x
    sta hub_ang
    sta hub_target
    jsl fade_in
@loop:
    rep #$30
    ; rotate toward target heading (shortest way, 1 step per 2 frames)
    lda.b frame
    and #$0001
    bne @rotdone
    lda hub_target
    sec
    sbc hub_ang
    and #$001F
    beq @rotdone
    cmp #16
    bcc @cw
    dec hub_ang
    bra @rm
@cw:
    inc hub_ang
@rm:
    lda hub_ang
    and #$001F
    sta hub_ang
@rotdone:
    lda hub_ang
    jsl m7_set_angle
    ; camera: 120px behind the yard centre opposite to heading
    lda hub_ang
    asl a
    asl a
    asl a                   ; 0..248 (256 = full turn)
    asl a
    tax
    lda.l sine,x
    jsr sext8
    sta.b t2                ; sin
    txa
    clc
    adc #128                ; cos = sin(a+64) -> +64 entries*2 bytes
    and #$01FF
    tax
    lda.l sine,x
    jsr sext8
    sta.b t3                ; cos
    ; cam = centre + forward*72 ; forward = (sin, -cos): the station fills the view
    lda.b t2
    jsr mul72
    clc
    adc #512
    sta.b t0
    lda.b t3
    jsr mul72
    sta.b t4
    lda #512
    sec
    sbc.b t4
    sta.b t1
    jsl m7_camera
    ; HUD: title + facility name + prompt
    PRINT 2, 1, $2400, str_outpost
    lda hub_sel
    asl a
    tax
    lda.l hub_names,x
    sta.b ptr0
    lda #(st_n0 >> 16)
    sta.b ptr0+2
    lda #8
    sta.b t0
    lda #4
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 2, 7, $2000, str_hub_help
    jsr hub_status
    ; input
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda hub_sel
    bne @l1
    lda #HUB_N
@l1:
    dec a
    sta hub_sel
    jsr hub_retarget
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nr
    lda hub_sel
    inc a
    cmp #HUB_N
    bcc @r1
    lda #0
@r1:
    sta hub_sel
    jsr hub_retarget
@nr:
    lda #(BTN_A|BTN_START)
    jsl pressed_any
    beq @na
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    jsl fade_out
    lda hub_sel
    asl a
    tax
    jsr (hub_actions,x)
    rep #$30
    lda.b game_state
    cmp #ST_HUB
    beq @stay
    rtl
@stay:
    jmp hub_scene
@na:
    lda #BTN_SEL
    jsl pressed_any
    beq @nsel
    jsl fade_out
    lda #ST_TITLE
    sta.b game_state
    rtl
@nsel:
    jsl wait_frame
    jmp @loop

hub_retarget:
    rep #$30
    lda hub_sel
    asl a
    tax
    lda.l hub_angles,x
    sta hub_target
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    ; clear name row
    PRINT 0, 4, $2000, str_blank32
    rts
sext8:
    and #$00FF
    cmp #$0080
    bcc @p
    ora #$FF00
@p:
    rts
; A (signed -127..127) * 120 / 128
mul72:      ; A (signed -127..127) * 72 / 128 = A*9/16
    sta.b t5
    asl a
    asl a
    asl a
    clc
    adc.b t5
    cmp #$8000
    bcs @n
    lsr a
    lsr a
    lsr a
    lsr a
    rts
@n:
    eor #$FFFF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    eor #$FFFF
    inc a
    rts
mul120:
    sta.b t5
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b t5                ; *15
    asl a
    asl a
    asl a                   ; *120
    cmp #$8000
    bcs @neg
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    rts
@neg:
    eor #$FFFF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    eor #$FFFF
    inc a
    rts
hub_status:
    ; missions cleared / salvage summary on row 26
    PRINT 2, 11, $2000, str_cleared
    lda sv_done
    ldx #0
    stz.b t4
@c:
    lsr a
    bcc @z
    inc.b t4
@z:
    inx
    cpx #8
    bne @c
    lda #22
    sta.b t0
    lda #11
    sta.b t1
    lda #$2C00
    sta.b t2
    lda #1
    sta.b t3
    stz.b t7
    lda.b t4
    jsl print_num
    rts
hub_angles:
    .dw 0, 4, 7, 11, 14, 18, 21, 25, 28
hub_names:
    .dw st_n0 & $FFFF, st_n1 & $FFFF, st_n2 & $FFFF, st_n3 & $FFFF, st_n4 & $FFFF, st_n5 & $FFFF, st_n6 & $FFFF, st_n7 & $FFFF, st_n8 & $FFFF
hub_actions:
    .dw fac_ops, fac_shop, fac_production2, fac_electronica, fac_fragment2, fac_storage2, fac_trainer, fac_private, fac_pvp

; ------------------------------------------------------------------ COMMAND CENTER: mission board -> briefing -> loadout
fac_command:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_hub_cmd
    PRINT 2, 3, $2000, str_mission_board
    jsr draw_missions
    jsl scene_end
    jsl fade_in
    lda mis_sel
    sta.b sel
@loop:
    rep #$30
    lda #6
    sta tmp_a
    jsr mis_count
    sta tmp_b
    jsl menu_cursor
    ; show location + objective of selected
    PRINT 2, 19, $2000, str_blank32
    PRINT 2, 20, $2000, str_blank32
    lda.b sel
    asl a
    tax
    lda.l mis_loc_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #4
    sta.b t0
    lda #19
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda.b sel
    asl a
    tax
    lda.l mis_obj_ptrs,x
    sta.b ptr0
    lda #4
    sta.b t0
    lda #20
    sta.b t1
    lda #$2800
    sta.b t2
    jsl print
    jsr mis_count
    sta tmp_b
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @next
    ; locked?
    lda.b sel
    cmp #8
    bcs @ok                 ; covert ops (listed only once unlocked)
    cmp sv_unlocked
    beq @ok
    bcc @ok
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    bra @next
@ok:
    lda.b sel
    sta mis_sel
    sta mission
    ; briefing
    lda.b sel
    asl a
    tax
    lda.l mis_brief_ptrs,x
    jsl set_dlg
    jsl run_dialogue
    jsl loadout_screen
    rep #$30
    cmp #0
    bne @back2
    jsl fade_out
    jsl deploy_scene
    lda #ST_MISSION
    sta.b game_state
    rts
@next:
    jsl wait_frame
    jmp @loop
@back2:
    jsl fade_out
    jmp fac_command
@back:
    jsl fade_out
    rts

draw_missions:
    rep #$30
    ldy #0
@l:
    phy
    tya
    asl a
    tax
    lda.l mis_name_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #8
    sta.b t0
    lda.b 1,s
    clc
    adc #6
    sta.b t1
    ; locked missions grey
    lda.b 1,s
    cmp #8
    bcs @av
    cmp sv_unlocked
    beq @av
    bcc @av
    lda #$3000
    bra @at
@av:
    lda #$2000
@at:
    sta.b t2
    jsl print
    ; number
    lda #5
    sta.b t0
    lda.b 1,s
    inc a
    ldx #2
    stx.b t3
    stz.b t7
    pha
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    ; cleared check
    lda.b 1,s
    asl a
    tax
    lda.l bit_ch,x
    and sv_done
    beq @nc
    lda #26
    sta.b t0
    lda #$2814
    jsl put_tile
@nc:
    ply
    iny
    phy
    jsr mis_count
    sta.b t9
    ply
    cpy.b t9
    bne @l
    rts
; 8 campaign missions, 12 once the Veteran medal unlocks Covert Ops
mis_count:
    lda sv_medals
    and #1
    beq @e
    lda #12
    rts
@e:
    lda #8
    rts

; ------------------------------------------------------------------ LOADOUT: class, weapon, co-op join
; returns A = 0 deploy, 1 back
loadout_screen:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_loadout
    PRINT 2, 24, $2000, str_loadout_help
    jsl scene_end
    lda sv_lastcls
    and #$0003
    sta s_class
    lda sv_lastwep
    sta lo_wep
    lda sv_lastcls+2
    and #$0003
    sta lo_cls+2
    lda #1
    sta lo_cls+4
    lda #2
    sta lo_cls+6
    jsl fade_in
@loop:
    rep #$30
    ; class name + description
    PRINT 4, 4, $2000, str_class_lbl
    PRINT 10, 4, $2000, str_blank16
    lda s_class
    asl a
    tax
    lda.l cls_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #11
    sta.b t0
    lda #4
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 4, 7, $2000, str_blank28
    PRINT 4, 8, $2000, str_blank28
    lda s_class
    asl a
    tax
    lda.l cls_desc_ptrs,x
    sta.b ptr0
    lda #4
    sta.b t0
    lda #7
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    ; weapon
    PRINT 4, 11, $2000, str_weapon_lbl
    PRINT 12, 11, $2000, str_blank16
    lda lo_wep
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #12
    sta.b t0
    lda #11
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 4, 12, $2000, str_wlvl
    lda lo_wep
    asl a
    tax
    lda sv_wlvl,x
    ldx #1
    stx.b t3
    stz.b t7
    pha
    lda #12
    sta.b t0
    lda #12
    sta.b t1
    lda #$2000
    sta.b t2
    pla
    jsl print_num
    ; squad: players 2-4 join with START on their own pad (3 and 4 via Super Multitap)
    jsr lo_squad
@sel:
    ; preview soldier (sprite) with armor palette
    lda #0
    ldx sv_equip
    ldy s_class
    jsl build_sol_pal
    jsr preview_soldier
    ; input (P1 pad only)
    lda.b joyn
    and #BTN_LEFT
    beq @nl
    lda s_class
    dec a
    and #$0003
    sta s_class
    jsr lo_default_wep
@nl:
    lda.b joyn
    and #BTN_RIGHT
    beq @nr
    lda s_class
    inc a
    and #$0003
    sta s_class
    jsr lo_default_wep
@nr:
    lda.b joyn
    and #(BTN_UP|BTN_DOWN)
    beq @nw
    jsr lo_next_wep
@nw:
    jsr lo_squad_input
@np2:
    lda.b joyn
    and #(BTN_A|BTN_START)
    beq @na
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    lda s_class
    sta sv_lastcls
    sta lo_cls
    lda lo_cls+2
    sta sv_lastcls+2
    lda lo_wep
    sta sv_lastwep
    jsl save_write
    lda #0
    rtl
@na:
    lda.b joyn
    and #BTN_B
    beq @nb
    lda #1
    rtl
@nb:
    ; SELECT: 3D behind-the-back view / classic 2D view (saved, also used by HOUNDS: RELOADED)
    lda.b joyn
    and #BTN_SEL
    beq @nv
    lda sv_view
    eor #1
    sta sv_view
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nv:
    lda sv_view
    bne @v2
    PRINT 4, 18, $2C00, str_view3d
    bra @v3
@v2:
    PRINT 4, 18, $2C00, str_view2d
@v3:
    jsl wait_frame
    jmp @loop
lo_squad:
    ldy #2
@l:
    phy
    tya
    clc
    adc #13                 ; rows 14,15,16 for P2,P3,P4 (y = 2,4,6)
    lsr a
    clc
    adc #8
    sta.b t1
    lda #4
    sta.b t0
    lda.b 1,s
    tax
    lda.l lo_plbl,x
    sta.b ptr0
    lda #(str_p1 >> 16)
    sta.b ptr0+2
    lda #$2C00
    sta.b t2
    jsl print
    lda #7
    sta.b t0
    lda #$2000
    sta.b t2
    LDPTR ptr0, str_blank20
    jsl print
    plx
    phx
    lda.l bit_ch,x
    and lo_join
    bne @in
    LDPTR ptr0, str_press_join
    lda #$3000
    sta.b t2
    bra @pr
@in:
    lda lo_cls,x
    asl a
    tax
    lda.l cls_ptrs,x
    sta.b ptr0
    lda #(cls_ptrs >> 16)
    sta.b ptr0+2
    lda #$2400
    sta.b t2
@pr:
    jsl print
    ply
    iny
    iny
    cpy #8
    bne @l
    rts
lo_squad_input:
    ldy #2
@l:
    lda joyn,y
    and #BTN_START
    beq @ns
    tyx
    lda.l bit_ch,x
    eor lo_join
    sta lo_join
    phy
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
    ply
@ns:
    tyx
    lda.l bit_ch,x
    and lo_join
    beq @nx
    lda joyn,y
    and #(BTN_LEFT|BTN_RIGHT)
    beq @nx
    and #BTN_LEFT
    beq @r
    lda lo_cls,y
    dec a
    bra @st
@r:
    lda lo_cls,y
    inc a
@st:
    and #$0003
    sta lo_cls,y
    phy
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    ply
@nx:
    iny
    iny
    cpy #8
    bne @l
    rts
lo_plbl:
    .dw str_p1 & $FFFF, str_p2 & $FFFF, str_p3 & $FFFF, str_p4 & $FFFF
lo_default_wep:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    lda s_class
    asl a
    asl a
    asl a
    tax
    lda.l cls_tab+3,x
    and #$00FF
    sta lo_wep
    jsr wep_unlocked
    bne @ok
    stz lo_wep
@ok:
    rts
lo_next_wep:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@again:
    lda lo_wep
    inc a
    cmp #5                  ; primaries 0-4 and 6 (pistol 5 is the sidearm)
    bne @w6
    inc a
@w6:
    cmp #7
    bcc @w
    lda #0
@w:
    sta lo_wep
    jsr wep_unlocked
    beq @again
    rts
wep_unlocked:   ; A = weapon -> Z clear if unlocked
    asl a
    tax
    lda.l bit_ch,x
    and sv_wunlock
    rts
preview_soldier:
    ; draw class sprite from slot 0 streaming (uses entity 0 mechanism)
    lda #ET_SOLDIER
    sta e_type
    stz e_slot
    lda #1
    sta mode
    lda s_class
    xba
    sta.b t0
    lda.b frame
    lsr a
    lsr a
    lsr a
    and #$0003
    inc a                   ; run1-4
    ora.b t0
    sta e_frame
    jsl stream_entities
    lda #200
    sta.b t0
    lda #88
    sta.b t1
    lda #$3000              ; tile 0, pal 0, prio 3
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    lda #200
    sta.b t0
    lda #104
    sta.b t1
    lda #$3020
    sta.b t2
    jsl oam_put
    rts

; ------------------------------------------------------------------ DEPLOY: Mode 7 dropship fly-over
deploy_scene:
    rep #$30
    lda #0
    jsl m7_scene
    PRINT 2, 2, $2400, str_deploying
    lda mission
    asl a
    tax
    lda.l mis_name_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #2
    sta.b t0
    lda #4
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    lda mission
    asl a
    tax
    lda.l mis_loc_ptrs,x
    sta.b ptr0
    lda #2
    sta.b t0
    lda #5
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    jsl scene_end
    lda #MUS_MISSION
    jsl music_play
    jsl fade_in
    lda #300
    sta tmp_a
    lda #200
    sta tmp_b
    lda #0
    sta tmp_d               ; heading
    lda #180
    sta.b state_timer
@l:
    rep #$30
    lda tmp_b
    sec
    sbc #3
    and #$03FF
    sta tmp_b
    ; bank turn halfway
    lda.b state_timer
    cmp #100
    bne @nt
    lda #4
    sta tmp_d
@nt:
    lda tmp_d
    jsl m7_set_angle
    lda tmp_a
    sta.b t0
    lda tmp_b
    sta.b t1
    jsl m7_camera
    ; dropship sprite (4x2 tiles = two 16x16) + bob
    lda.b frame
    lsr a
    lsr a
    lsr a
    and #$0001
    clc
    adc #120
    sta.b t1
    lda #112
    sta.b t0
    lda #(FXT_DROPSHIP|$0100|$3C00)
    sta.b t2
    lda #1
    sta.b t3
    jsl oam_put
    lda #128
    sta.b t0
    lda #(FXT_DROPSHIP+2|$0100|$3C00)
    sta.b t2
    jsl oam_put
    ; shadow on the ground
    lda #120
    sta.b t0
    lda #170
    sta.b t1
    lda #(FXT_SMOKE0|$0100|$3E00)
    sta.b t2
    jsl oam_put
    jsl wait_frame
    dec.b state_timer
    bne @l
    jsl fade_out
    rtl

; ------------------------------------------------------------------ MESS HALL: squad conversations (gated by progress)
fac_mess:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_hub_mess
    PRINT 2, 3, $2000, str_mess_help
    LDPTR ptr1, talk_names
    lda #6
    sta tmp_a
    lda #5
    sta tmp_b
    jsl menu_draw
    jsl scene_end
    jsl fade_in
    stz.b sel
@loop:
    rep #$30
    lda #6
    sta tmp_a
    lda #5
    sta tmp_b
    jsl menu_cursor
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    jsr pick_talk
    jsl run_dialogue
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
; choose the most recent conversation unlocked for character sel, cycling older ones
pick_talk:
    rep #$30
    lda sv_done
    stz.b t4
    ldx #8
@c:
    lsr a
    bcc @z
    inc.b t4
@z:
    dex
    bne @c
    lda.b sel
    asl a
    asl a
    sta.b t5
    asl a
    clc
    adc.b t5                ; *12
    sta.b t5
    ldy #0
@cnt:
    tya
    sta.b t6
    asl a
    clc
    adc.b t6
    clc
    adc.b t5
    tax
    lda.l talk_tab,x
    and #$00FF
    cmp.b t4
    beq @av
    bcs @end
@av:
    iny
    cpy #4
    bne @cnt
@end:
    sty.b t6                ; available count
    lda.b sel
    asl a
    tax
    lda talk_rot,x
    inc talk_rot,x
@mod:
    cmp.b t6
    bcc @m
    sec
    sbc.b t6
    bra @mod
@m:
    sta.b t8
    lda.b t6
    dec a
    sec
    sbc.b t8                ; newest first, then older ones
    sta.b t7
    asl a
    clc
    adc.b t7
    clc
    adc.b t5
    tax
    lda.l talk_tab+1,x
    jsl set_dlg
    rts

; ------------------------------------------------------------------ MEDICAL LAB: enemy encyclopedia
fac_medlab:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_hub_med
    PRINT 2, 25, $2000, str_codex_help
    jsl scene_end
    jsl fade_in
    stz.b sel
    lda #1
    sta tmp_d               ; redraw
@loop:
    rep #$30
    lda tmp_d
    beq @nr
    stz tmp_d
    jsr codex_draw
@nr:
    lda #(BTN_DOWN|BTN_RIGHT)
    jsl pressed_any
    beq @nd
    lda.b sel
    inc a
    cmp #CODEX_COUNT
    bcc @d
    lda #0
@d:
    sta.b sel
    inc tmp_d
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nd:
    lda #(BTN_UP|BTN_LEFT)
    jsl pressed_any
    beq @nu
    lda.b sel
    bne @u
    lda #CODEX_COUNT
@u:
    dec a
    sta.b sel
    inc tmp_d
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
@nu:
    lda #BTN_B
    jsl pressed_any
    bne @back
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    rts
codex_draw:
    lda #4
    sta.b t0
    lda #18
    sta.b t1
    jsl text_clear_rows
    PRINT 4, 4, $2000, str_entry
    lda.b sel
    inc a
    ldx #2
    stx.b t3
    stz.b t7
    pha
    lda #11
    sta.b t0
    lda #4
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    ; unlocked?
    lda.b sel
    cmp #16
    bcs @hi
    asl a
    tax
    lda.l bit_ch16,x
    and sv_codex
    bra @tst
@hi:
    sec
    sbc #16
    asl a
    tax
    lda.l bit_ch16,x
    and sv_codex+2
@tst:
    bne @show
    PRINT 4, 7, $3000, str_unknown
    PRINT 4, 9, $3000, str_codex_locked
    rts
@show:
    lda.b sel
    asl a
    tax
    lda.l codex_n_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #4
    sta.b t0
    lda #7
    sta.b t1
    lda #$2400
    sta.b t2
    jsl print
    lda.b sel
    asl a
    tax
    lda.l codex_d_ptrs,x
    sta.b ptr0
    lda #4
    sta.b t0
    lda #9
    sta.b t1
    lda #$2000
    sta.b t2
    jsl print
    rts
bit_ch16:
    .dw $0001,$0002,$0004,$0008,$0010,$0020,$0040,$0080,$0100,$0200,$0400,$0800,$1000,$2000,$4000,$8000

; ------------------------------------------------------------------ WEAPONS REFINERY: upgrades, crafting, recycling
fac_refinery:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_hub_ref
    LDPTR ptr1, ref_opts
    lda #12
    sta tmp_a
    lda #5
    sta tmp_b
    jsl menu_draw
    jsl scene_end
    jsl fade_in
    stz.b sel
    stz ref_wep
    lda #1
    sta tmp_d
@loop:
    rep #$30
    lda tmp_d
    beq @nr
    stz tmp_d
    jsr ref_draw
@nr:
    lda #12
    sta tmp_a
    lda #5
    sta tmp_b
    jsl menu_cursor
    ; left/right selects weapon for upgrade/craft
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda ref_wep
    bne @l1
    lda #6
@l1:
    dec a
    sta ref_wep
    inc tmp_d
@nl:
    lda #BTN_RIGHT
    jsl pressed_any
    beq @nrr
    lda ref_wep
    inc a
    cmp #6
    bcc @r1
    lda #0
@r1:
    sta ref_wep
    inc tmp_d
@nrr:
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @next
    jsr ref_action
    inc tmp_d
    jsl save_write
@next:
    jsl wait_frame
    jmp @loop
@back:
    jsl fade_out
    rts
ref_draw:
    rep #$30
    lda #3
    sta.b t0
    lda #8
    sta.b t1
    jsl text_clear_rows
    ; salvage inventory
    PRINT 2, 3, $2000, str_salvage_hdr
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
    lda #5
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
    PRINT 2, 4, $2000, str_salvage_names
    ; selected weapon & level / unlock
    PRINT 2, 8, $2000, str_ref_weapon
    lda ref_wep
    asl a
    tax
    lda.l wep_n_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda #11
    sta.b t0
    lda #8
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    lda ref_wep
    jsr wep_unlocked
    bne @un
    PRINT 4, 9, $2400, str_locked_bp
    bra @arm
@un:
    PRINT 4, 9, $2000, str_wlvl
    lda ref_wep
    asl a
    tax
    lda sv_wlvl,x
    ldx #1
    stx.b t3
    stz.b t7
    pha
    lda #12
    sta.b t0
    lda #9
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
@arm:
    PRINT 18, 9, $2000, str_armor_lvl
    lda sv_alvl
    ldx #1
    stx.b t3
    stz.b t7
    pha
    lda #26
    sta.b t0
    lda #9
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    PRINT 2, 19, $2000, str_ref_costs
    rts
; costs: upgrade weapon: (lvl+1)*3 mil + lvl*2 cores ; armor: (lvl+1)*3 tissue + 2 cores ; craft: 1 blueprint + 4 mil ; recycle 3 tissue -> 1 core
ref_action:
    rep #$30
    lda.b sel
    bne @a1
    ; upgrade weapon
    lda ref_wep
    jsr wep_unlocked
    beq @fail
    lda ref_wep
    asl a
    tax
    lda sv_wlvl,x
    cmp #3
    bcs @fail
    inc a
    sta.b t4
    asl a
    adc.b t4                ; mil = (lvl+1)*3
    cmp sv_salv
    beq @u1
    bcs @fail
@u1:
    sta.b t5
    lda.b t4
    dec a
    asl a                   ; cores = lvl*2
    cmp sv_salv+4
    beq @u2
    bcs @fail
@u2:
    sta.b t6
    lda sv_salv
    sec
    sbc.b t5
    sta sv_salv
    lda sv_salv+4
    sec
    sbc.b t6
    sta sv_salv+4
    lda ref_wep
    asl a
    tax
    inc sv_wlvl,x
    jmp @ok
@a1:
    cmp #1
    bne @a2
    lda sv_alvl
    cmp #3
    bcs @fail
    inc a
    sta.b t4
    asl a
    adc.b t4
    cmp sv_salv+2
    beq @v1
    bcs @fail
@v1:
    sta.b t5
    lda sv_salv+4
    cmp #2
    bcc @fail
    sbc #2
    sta sv_salv+4
    lda sv_salv+2
    sec
    sbc.b t5
    sta sv_salv+2
    inc sv_alvl
    bra @ok
@a2:
    cmp #2
    bne @a3
    lda ref_wep
    jsr wep_unlocked
    bne @fail
    lda sv_salv+6
    beq @fail
    lda sv_salv
    cmp #4
    bcc @fail
    sbc #4
    sta sv_salv
    dec sv_salv+6
    lda ref_wep
    asl a
    tax
    lda.l bit_ch,x
    ora sv_wunlock
    sta sv_wunlock
    bra @ok
@a3:
    cmp #3
    bne @a4
    lda sv_salv+2
    cmp #3
    bcc @fail
    sbc #3
    sta sv_salv+2
    inc sv_salv+4
    bra @ok
@a4:
    rts
@fail:
    lda #SFX_EMPTY
    ldx #0
    jsl sfx_play
    rts
@ok:
    lda #SFX_RELOAD
    ldx #0
    jsl sfx_play
    rts

; ------------------------------------------------------------------ LOCKER ROOM: armor schemes (palette swap), trophies
fac_locker:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_hub_lock
    PRINT 2, 22, $2000, str_locker_help
    PRINT 2, 13, $2000, str_trophies
    jsr draw_trophies
    jsl scene_end
    jsl fade_in
    lda sv_equip
    sta lk_sel
    stz lk_player
@loop:
    rep #$30
    PRINT 4, 4, $2000, str_player_lbl
    lda lk_player
    inc a
    ldx #1
    stx.b t3
    stz.b t7
    pha
    lda #11
    sta.b t0
    lda #4
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    PRINT 4, 6, $2000, str_blank16
    lda lk_sel
    asl a
    tax
    lda.l armor_name_ptrs,x
    sta.b ptr0
    lda #(armor_name_ptrs >> 16)
    sta.b ptr0+2
    lda #4
    sta.b t0
    lda #6
    sta.b t1
    ; locked scheme?
    lda lk_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_cos
    bne @ul
    lda #$3000
    sta.b t2
    jsl print
    PRINT 4, 8, $2400, str_scheme_locked
    bra @inp
@ul:
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 4, 8, $2000, str_blank28
@inp:
    ; live preview: palette swap on OBJ palette 0
    lda #0
    ldx lk_sel
    ldy sv_lastcls
    jsl build_sol_pal
    lda sv_lastcls
    sta s_class
    jsr preview_soldier
    lda #BTN_LEFT
    jsl pressed_any
    beq @nl
    lda lk_sel
    bne @l1
    lda #ARMOR_COUNT
@l1:
    dec a
    sta lk_sel
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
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
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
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
@np:
    lda #BTN_A
    jsl pressed_any
    beq @na
    lda lk_sel
    asl a
    tax
    lda.l bit_ch,x
    and sv_cos
    beq @na
    lda lk_player
    asl a
    tax
    lda lk_sel
    sta sv_equip,x
    jsl save_write
    lda #SFX_UI_OK
    ldx #0
    jsl sfx_play
@na:
    lda #BTN_B
    jsl pressed_any
    bne @back
    jsl wait_frame
    jmp @loop
@back:
    jsl fade_out
    rts
draw_trophies:
    ldy #0
@l:
    phy
    tya
    asl a
    tax
    lda.l bit_ch,x
    and sv_done
    beq @n
    lda.b 1,s
    clc
    adc #12
    asl a
    tax
    lda.l codex_n_ptrs,x
    sta.b ptr0
    lda #(mis_tab >> 16)
    sta.b ptr0+2
    lda.b 1,s
    and #$0001
    beq @c0
    lda #17
    bra @c1
@c0:
    lda #4
@c1:
    sta.b t0
    lda.b 1,s
    lsr a
    clc
    adc #15
    sta.b t1
    lda #$2800
    sta.b t2
    jsl print
@n:
    ply
    iny
    cpy #8
    bne @l
    rts

; ------------------------------------------------------------------ RELOADED setup menu
reloaded_menu:
    rep #$30
    jsl scene_menu
    PRINT 2, 1, $2400, str_reloaded_title
    PRINT 2, 3, $2000, str_rl_sub
    PRINT 2, 24, $2000, str_rl_help
    jsl scene_end
    lda #MUS_RELOADED
    jsl music_play
    jsl fade_in
    stz.b sel
    lda rl_limit
    bne @hl
    lda #1
    sta rl_limit
    sta rl_mode             ; default 2V2
@hl:
    lda rl_humans
    bne @hh
    lda #1
    sta rl_humans
@hh:
@loop:
    rep #$30
    jsr rl_draw
    lda #7
    sta tmp_a
    lda #8
    sta tmp_b
    jsl menu_cursor
    lda #(BTN_LEFT|BTN_RIGHT)
    jsl pressed_any
    beq @nlr
    jsr rl_change
@nlr:
    jsl menu_input
    cmp #2
    beq @back
    cmp #1
    bne @n
    lda.b sel
    cmp #7
    bne @n
    jsl fade_out
    jsl reloaded_match
    rep #$30
    lda #ST_RELOADED
    sta.b game_state
    rtl
@n:
    jsl wait_frame
    bra @loop
@back:
    jsl fade_out
    lda #ST_TITLE
    ldx rl_from_hub
    beq @t
    lda #ST_HUB
@t:
    sta.b game_state
    stz rl_from_hub
    rtl
rl_change:
    lda #SFX_UI_MOVE
    ldx #0
    jsl sfx_play
    lda.b sel
    bne @c1
    lda rl_mode
    inc a
    cmp #3
    bcc @m
    lda #0
@m:
    sta rl_mode
    rts
@c1:
    cmp #1
    bne @c2
    lda rl_arena
    inc a
    and #$0003
    sta rl_arena
    rts
@c2:
    cmp #2
    bne @c3
    lda rl_limit
    inc a
    cmp #4
    bcc @l
    lda #1
@l:
    sta rl_limit
    rts
@c3:
    cmp #3
    bne @c4
    lda rl_timesel
    inc a
    cmp #3
    bcc @t
    lda #0
@t:
    sta rl_timesel
    rts
@c4:
    cmp #4
    bne @c5
    lda rl_ff
    eor #1
    sta rl_ff
    rts
@c5:
    cmp #5
    bne @c6
    lda rl_humans
    inc a
    cmp #5
    bcc @p
    lda #1
@p:
    sta rl_humans
    rts
@c6:
    cmp #6
    bne @c7
    lda rl_teamsel
    eor #1
    sta rl_teamsel
@c7:
    rts
rl_draw:
    PRINT 6, 7, $2000, str_rl_mode
    lda rl_mode
    asl a
    tax
    lda.l rl_mode_names,x
    sta.b ptr0
    lda #(str_tdm >> 16)
    sta.b ptr0+2
    lda #21
    sta.b t0
    lda #7
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 6, 8, $2000, str_rl_arena
    lda rl_arena
    asl a
    tax
    lda.l arena_name_ptrs,x
    sta.b ptr0
    lda #(arena_name_ptrs >> 16)
    sta.b ptr0+2
    lda #21
    sta.b t0
    lda #8
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 6, 9, $2000, str_rl_limit
    lda rl_limit
    asl a
    asl a
    adc rl_limit            ; *5
    ldx #2
    stx.b t3
    stz.b t7
    pha
    lda #21
    sta.b t0
    lda #9
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    PRINT 6, 10, $2000, str_rl_time
    lda rl_timesel
    asl a
    tax
    lda.l time_name_ptrs,x
    sta.b ptr0
    lda #(time_name_ptrs >> 16)
    sta.b ptr0+2
    lda #21
    sta.b t0
    lda #10
    sta.b t1
    lda #$2C00
    sta.b t2
    jsl print
    PRINT 6, 11, $2000, str_rl_ff
    lda rl_ff
    beq @off
    PRINT 21, 11, $2400, str_on
    bra @tm
@off:
    PRINT 21, 11, $2C00, str_off
@tm:
    PRINT 6, 12, $2000, str_rl_players
    lda rl_humans
    ldx #1
    stx.b t3
    stz.b t7
    pha
    lda #21
    sta.b t0
    lda #12
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    PRINT 6, 13, $2000, str_rl_teams
    lda rl_teamsel
    beq @co
    PRINT 21, 13, $2C00, str_versus
    bra @st
@co:
    PRINT 21, 13, $2C00, str_coop
@st:
    PRINT 6, 14, $2400, str_rl_start
    ; record
    PRINT 6, 17, $2000, str_rl_record
    lda sv_rlwins
    ldx #3
    stx.b t3
    stz.b t7
    pha
    lda #21
    sta.b t0
    lda #17
    sta.b t1
    lda #$2C00
    sta.b t2
    pla
    jsl print_num
    rts
rl_mode_names:
    .dw str_1v1 & $FFFF, str_tdm & $FFFF, str_ffa & $FFFF

; ------------------------------------------------------------------ ENDING
ending_scene:
    rep #$30
    jsl scene_menu
    jsr draw_insignia
    jsl scene_end
    lda #MUS_VICTORY
    jsl music_play
    jsl fade_in
    lda #(ending_script & $FFFF)
    jsl set_dlg
    jsl run_dialogue
    PRINT 4, 11, $2000, credits_text
    lda #300
    jsl wait_n
    lda #3
    sta.b t0
    lda #22
    sta.b t1
    jsl text_clear_rows
    lda #MUS_DEFEAT
    jsl music_play
    lda #SFX_RADIO
    ldx #0
    jsl sfx_play
    lda #(postcredit_script & $FFFF)
    jsl set_dlg
    jsl run_dialogue
    jsl fade_out
    lda #ST_HUB
    sta.b game_state
    rtl
