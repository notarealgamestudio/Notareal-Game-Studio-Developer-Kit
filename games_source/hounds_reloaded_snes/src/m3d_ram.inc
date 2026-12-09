; 3D renderer RAM / constants
M3_IND_AB = $4000       ; (bank $7E) indirect tables
M3_IND_CD = $4040
M3_DIR    = $4080       ; 2 buffers x $C0: XY +0, SC +$40, B2 +$80
M3_AB     = $4200
M3_CD     = $4480
M3_DUMMY  = $4700
M3_PA     = $7E5000     ; cached rotated prop coords (band*256 + prop*2)
M3_PB     = $7E5400
M3_SKIP   = $7E4A00     ; per band*128 + prop: frames to skip
M3_PH     = $7E4C00     ; per band*128 + prop: heading of the cached rotation (+1)
MAXD = 48
NCELL = 21
DB_CAM = 128             ; camera distance behind the soldier (texels)

.enum $1800
m3d_on 2
m3_lay 2
m3_nb 2
m3_bh 2
m3_hz 2
m3_g 2
m3_gs 2
m3_k4 2
m3_shift 2
m3_theme 2
m3_room 2
m3_buf 2
m3_stamp 2
m3_budget 2
m3_b 2                  ; current band*2
m3_top 2
m3_hzabs 2
m3_bx 2
m3_by 2
m3_head 2
m3_fa 4                 ; |sin|, |cos|
m3_fs 4                 ; sign flags
m3_neg 2
m3_v 2
m3_p 2
m3_rx 2
m3_ry 2
m3_d 2
m3_l 2
m3_al 2
m3_q 2
m3_up 2
m3_sx 2
m3_sy 2
m3_sz 2
m3_cls 2
m3_tmp 2
m3_tmp2 2
m3_wq_n 2
m3_wq 64                ; WRAM DMA queue: src lo, src bank, dst, size (8 bytes each)
s_hd 8                  ; soldier heading 8.8 (high byte = 0-255, 0 = north/up, clockwise)
s_aimh 8                ; aim heading 0-255
s_turnt 8
band_sol 8
band_hd 8               ; camera heading per band (8.8, smoothed)
m3_props 4
m3_np 2
m3_flash 2
dl_n 2
dl_d MAXD*2
dl_x MAXD*2
dl_y MAXD*2
dl_c MAXD*2
dl_a MAXD*2
dl_p MAXD*2
dl_next MAXD*2
bkt 128                 ; 64 depth buckets (head index*2+2, 0 = empty)
cell_key NCELL*2
cell_st NCELL*2
radio_row 2
oam_last 2
m3_rej 2
m3_pi 2
e_det 40
e_hide 40
m3_info 2
m3_gridp 4
m3_exx 2
m3_exy 2
m3_hint 2
m3_walk 8
sol_lastanim 8
bg3_vram 2
m3_af 2
m3_lastf 2
m3_boss 2
m3_sjoy 8
m3_pre 2
band_ch 8
m3_camd 2
m3_caml 2
m3_rot 2
m3_want 2
; ---- covert ops (stealth)
m3_stealth 2
rw_coop 2
ai_far 8
m3_bw 2
rm_tmp 2
ko_on 2
st_mrow 2
ko_qh 2
ko_qt 2
ko_nq 2
ko_dlg 2
ko_direct 2
ko_vbase 2
ko_base 2
ko_cap 2
ko_pin 2
ko_n 2
ko_khi 2
ko_lo 2
ko_hi 2
ko_mid 2
ko_t 2
ko_g 2
ko_tile 2
ko_row 2
ko_ls 2
ko_x 2
ko_col 2
kb_x 2
kb_y 2
kb_len 2
kb_dirty 2
kb_i 2
kb_ch 2
kb_cx 2
kb_cy 2
kb_at 2
kb_buf 8
rm_tmp2 2
rm_var 2
st_sayrow 2
m3_bmode 2
m3_bpass 2
m3_bhh 2
m3_bsc 2
m3_resv 2
m3_br0 2
m3_br1 2
m3_own 2
shop_w 2
rw_flags 2
cov_det 2           ; detection 0-100
cov_resc 2          ; survivors rescued
cov_noise 2         ; gunshot noise: shooter slot*2 + 1
cov_rr 2            ; round-robin guard index
cov_hudt 2
cov_seen 2
cov_key 2
cov_ward 2
cov_hint 2
cov_kx 2
cov_ky 2
s_hidden 8          ; per soldier: inside a closet
surv_x 6
surv_y 6
surv_st 6
M3_LB 112          ; per 4-line row: sprite tiles (low) / sprites (high)
.ende
PAT_OX   = $7E6000  ; per entity: patrol origin x, y (12.4), axis, length (12.4), position, dir, wait, seen
PAT_OY   = $7E6040
PAT_AX   = $7E6080
PAT_LEN  = $7E60C0
PAT_POS  = $7E6100
PAT_DIR  = $7E6140
PAT_WAIT = $7E6180
PAT_SEEN = $7E61C0
M3_LT    = $7E6200  ; per 4-line row: sprite tiles this frame (56 words)
M3_LS    = $7E6280  ; per 4-line row: sprite count
