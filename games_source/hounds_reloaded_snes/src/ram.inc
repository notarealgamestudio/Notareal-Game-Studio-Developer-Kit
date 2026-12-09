; ===================================================================== RAM map
; Direct page ($0000-$00FF) : temporaries and hot variables
.enum $0000
t0 2
t1 2
t2 2
t3 2
t4 2
t5 2
t6 2
t7 2
t8 2
t9 2
ptr0 4
ptr1 4
ptr2 4
ptr3 4
nmi_ready 2      ; main loop sets 1 when frame data is ready
frame 2          ; frame counter (incremented in NMI)
lagframe 2
joy 8            ; current buttons pad0..3
joyp 8           ; previous
joyn 8           ; newly pressed
rng 2
apu_seq 2
game_state 2     ; top-level state
next_state 2
state_timer 2
sel 2            ; generic menu cursor
sel2 2
dlg_ptr 4        ; dialogue script pointer
dlg_pos 2
dlg_active 2
cam_x 2          ; camera (world) x
cam_y 2
cam_lock 2
cur_ent 2        ; current entity index*2 while updating
cur_sol 2
nmi_tmp 2
cpu_load 2
.ende

; Shadow buffers (low WRAM, DB=$80 abs addressing)
OAM_BUF     = $0200     ; 544 bytes
OAM_HI_TMP  = $0420     ; 128 bytes: 2-bit high attrs per sprite (unpacked)
PAL_BUF     = $0500     ; 512 bytes palette shadow (CGRAM)
PAL_BASE    = $0700     ; 512 bytes "true" palette (fades/swaps are computed from here)
DMAQ        = $0900     ; DMA queue entries (8 bytes each, 64 entries = 512 bytes)
; DMAQ entry: +0 vram word addr, +2 src addr lo16, +4 src bank, +5 vmain, +6 length (bytes)

.enum $0B00
oam_idx 2           ; next free OAM slot * 4
oam_hidx 2          ; next free slot index
dmaq_n 2            ; number of entries
pal_dirty 2
hud_dirty 4         ; bitmask of BG3 rows to upload (32 rows)
s_inidisp 2
s_bgmode 2
s_tm 2
s_ts 2
s_tmw 2
s_tsw 2
s_cgwsel 2
s_cgadsub 2
s_coldata 2         ; 15-bit fixed color
s_w12sel 2
s_w34sel 2
s_wobjsel 2
s_wbglog 2
s_w1l 2
s_w1r 2
s_bg1h 2
s_bg1v 2
s_bg2h 2
s_bg2v 2
s_bg3h 2
s_bg3v 2
s_hdmaen 2
s_m7a 2
s_m7b 2
s_m7c 2
s_m7d 2
s_m7x 2
s_m7y 2
s_m7sel 2
hdma_buf 2          ; 0/1 which buffer set the main loop is writing
hdma_ptrs 16        ; per-channel table address (0 = channel unused)
hdma_ctrl 16        ; per-channel ctrl | bbus<<8
hdma_bank 16        ; per-channel source bank
fade_level 2        ; 0..15 brightness target
fade_cur 2
fade_speed 2
flash_timer 2       ; screen flash (color math add)
flash_color 2
shake_timer 2
shake_x 2
pal_cycle 2
sfxq 8              ; up to 4 queued sound commands (cmd<<8|arg)
sfxq_arg 8
sfxq_n 2
music_cur 2
voice_pending 2
voice_cool 2        ; prevent overlapping voice lines
mtap_on 2
mtap_p4 2
mtap_tmp 2
.ende

; Game RAM ($0B00-$1EFF)
.include "game_ram.inc"

; Large buffers in bank $7E (above $2000), accessed with long addressing or as DMA source
BG3_MAP     = $7E2000   ; 32x32 words (2KB) HUD/text layer shadow
BG1_COLBUF  = $7E2800   ; 32 words column buffer for streaming
BG1_COLBUF2 = $7E2840   ; second column (BG1 64-wide map, two halves)
HDMA_A      = $7E3000   ; HDMA tables buffer A (0x800)
HDMA_B      = $7E3800   ; buffer B
SCRATCH     = $7E4000   ; 16KB scratch (decompression / map building)
MAPBUF      = $7E8000   ; level map (column data) 32KB
