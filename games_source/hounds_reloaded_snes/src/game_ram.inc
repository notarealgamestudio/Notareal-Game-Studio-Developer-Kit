; ===================================================================== game RAM ($0C00-$1DFF)
MAXE = 20       ; entities: 0-3 soldiers, 4-19 enemies/boss
MAXB = 24       ; bullets
MAXF = 16       ; effects
MAXA = 6        ; ally objects (sentry, smoke, crate, mine)
.enum $0C00
e_type MAXE*2
e_x MAXE*2          ; 12.4 fixed world x
e_y MAXE*2          ; 12.4 fixed world y (feet)
e_vx MAXE*2
e_vy MAXE*2
e_hp MAXE*2
e_hpmax MAXE*2
e_state MAXE*2
e_timer MAXE*2
e_timer2 MAXE*2
e_face MAXE*2       ; 0 right, 1 left (side) / angle 0-7 (top-down)
e_anim MAXE*2
e_frame MAXE*2      ; desired frame id (for VRAM streaming)
e_up MAXE*2         ; frame id currently in VRAM slot
e_slot MAXE*2       ; VRAM char slot (0-15), $FF none
e_pal MAXE*2
e_flash MAXE*2
e_freeze MAXE*2
e_mark MAXE*2
e_cool MAXE*2
e_kind MAXE*2       ; behaviour id
e_w MAXE*2          ; hit half-width (px)
e_h MAXE*2          ; hit height (px)
e_spd MAXE*2
e_dmg MAXE*2
e_tgt MAXE*2        ; target soldier index*2
b_x MAXB*2
b_y MAXB*2
b_vx MAXB*2
b_vy MAXB*2
b_dmg MAXB*2
b_life MAXB*2
b_type MAXB*2       ; sprite/behaviour
b_own MAXB*2        ; 0-3 soldier index (player side), $10 enemy
b_flag MAXB*2       ; bit0 pierce, bit1 explosive, bit2 gravity, bit3 freeze
f_type MAXF*2
f_x MAXF*2
f_y MAXF*2
f_t MAXF*2
f_v MAXF*2
a_type MAXA*2
a_x MAXA*2
a_y MAXA*2
a_t MAXA*2
a_cool MAXA*2
a_own MAXA*2
.ende
.enum $1300
s_ctrl 8            ; 0 pad0, 1 pad1, 2 AI ally, 3 bot, $FF unused
s_class 8
s_wsel 8            ; 0/1 current weapon slot
s_wep 16            ; weapon ids [slot*2 + sol*4]
s_mag 16
s_res 16
s_reload 8
s_firecd 8
s_skillcd 8
s_gadcd 8
s_gren 8
s_aim 8
s_ground 8
s_empty 8           ; number of empty-magazine reloads (callout every 3rd)
s_voice 8
s_down 8            ; downed bleed-out timer
s_revive 8
s_inv 8
s_team 8
s_kills 8
s_deaths 8
s_respawn 8
s_ai 8
s_ait 8
s_rush 8
s_armor 8
s_dmgmul 8
s_scheme 8
s_btn 8             ; buttons this frame (human or AI synthesized)
s_btnn 8            ; newly pressed
s_spin 8
s_last_hit 8
.ende
.enum $1440
mode 2              ; 1 side-scroll, 2 top-down campaign, 3 reloaded
theme 2
section 2
wave 2
wave_timer 2
spawn_left 2
spawn_type 2
spawn_side 2
spawn_delay 2
spawn_q 32          ; queued spawns (type)
spawn_qn 2
enemies_alive 2
stream_col 2
cam_target 2
cam_max 2
lock_x 2
boss_active 2
boss_idx 2
boss_ent 2
boss_phase 2
boss_atk 2
boss_hpmax 2
obj_type 2
obj_x 2
obj_prog 2
obj_need 2
obj_done 2
mission_over 2      ; 1 success, 2 fail
over_timer 2
radio_timer 2
radio_ptr 4
kills_mission 2
salv_mission 8
players 2           ; number of human players
room 2              ; top-down room index within mission
room_clear 2
door_open 2
td_rect_ptr 4
dark 2
light_frame 2
pal_tick 2
rl_time 2           ; seconds remaining
rl_score 8          ; team scores
rl_tick 2
hud_tick 2
announce_t 2
pause 2
section_x 10
tmp_a 2
tmp_b 2
tmp_c 2
tmp_d 2
ent_count 2
smoke_on 2
scan_t 2
alarm 2
victory_t 2
codex_new 2
ai_frame 2
flashlight_x 2
flashlight_y 2
flash_dir 2
lvl_ptr 4
radio_who 2
radio_new 2
slot_used 2
go_arrow 2
obj_ent 2
boss_t 2
boss_dir 2
boss_hurt 2
rl_end 2
rl_winner 2
wave_spawned 2
sect_state 2
.ende
.enum $1600         ; persistent across missions (not cleared)
mission 2
coop 2
lo_join 2
lo_cls 8
rl_mode 2
rl_arena 2
rl_limit 2
rl_ff 2
rl_teamsel 2
rl_killcap 2
rl_humans 2
new_ent 2
cur_col 2
cur_bul 2
m7cx 2
m7cy 2
hub_sel 2
hub_ang 2
hub_target 2
hub_intro_done 2
mis_sel 2
lo_wep 2
ref_wep 2
lk_sel 2
lk_player 2
rl_timesel 2
talk_rot 10
st_msg 2
st_cur 2
st_wep 2
rl_from_hub 2
.ende
; HDMA RAM tables
HD_BG2  = $7E3000   ; parallax bands for BG2 HOFS
HD_BG1  = $7E3100   ; floor perspective BG1 HOFS
HD_WIN  = $7E3400   ; flashlight window
; ---------------------------------------------------------------- save struct (copied to SRAM)
.enum $1700
SAVE 0
sv_done 2           ; bitmask missions completed
sv_unlocked 2       ; highest mission unlocked (0-7)
sv_salv 8           ; 4 salvage types
sv_wlvl 12          ; weapon levels 0-3 (6 weapons)
sv_alvl 2           ; armor level
sv_wunlock 2        ; weapon unlock bits
sv_xp 8             ; class xp
sv_cos 2            ; cosmetic unlock bits
sv_equip 4          ; armor scheme P1/P2
sv_codex 4          ; codex bits
sv_lastcls 4
sv_lastwep 4
sv_talk 4           ; mess hall flags
sv_rlwins 2
sv_rlplay 2
sv_kills 2
sv_ending 2
sv_skill 8          ; class skill ranks (skill trainer)
sv_gun 12           ; gun skill ranks
sv_grencap 2
sv_sp 2             ; skill points spent
sv_view 2          ; 0 = 3D view (default), 1 = classic 2D
sv_medals 2         ; 1 veteran medal, 2 foxhound patch, 4 teamwork leadership medal, 8 armour sets received, $10 solid hound medal
sv_share 2          ; locker sharing with squadmates
sv_mk2 2            ; MK2 upgrade bits per weapon (store, teamwork medal)
sv_armor 2          ; body armour sets in the locker (0-4)
sv_covert 2         ; covert ops completed (bits)
sv_cheat 2          ; cheat flags: 1 GOD, 2 HDL (blue), 4 THUG (skateboard)
SAVE_END 0
.ende
SAVE_SIZE = SAVE_END - SAVE
.enum $1780
save_valid 2
rm_flip 2
sto_sel 2
sto_tmp 2
sto_wide 2
sto_cell 2
sto_x 2
sto_y 2
sto_i 2
cc_cls 2
cc_orig 2
cc_tmp 2
.ende
