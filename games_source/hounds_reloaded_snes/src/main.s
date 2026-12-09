; ===================================================================== HOUNDS: RELOADED  (SNES, LoROM FastROM 8Mbit + 8KB SRAM)
.include "ram.inc"
.include "m3d_ram.inc"
.include "../build/audio.inc"
.include "../build/sprites.inc"
.include "../build/bg.inc"
.include "../build/tables.inc"

; states
ST_BOOT = 0
ST_TITLE = 1
ST_HUB = 2
ST_MISSION = 3
ST_RELOADED = 4
ST_ENDING = 5
; entity types
ET_SOLDIER = 1
ET_ENEMY = 2
ET_BOSS = 3
; behaviours
BEH_WALK = 0
BEH_RUNNER = 1
BEH_CRAWL = 2
BEH_EXPLODE = 3
BEH_SCREAM = 4
BEH_SPIT = 5
BEH_STALK = 6
BEH_BRUTE = 7
BEH_HUNTER = 8
BEH_GUARD = 9
BEH_COMMAND = 10
; buttons
CHEAT_GOD = 1
CHEAT_BLUE = 2
CHEAT_THUG = 4
BTN_B = $8000
BTN_Y = $4000
BTN_SEL = $2000
BTN_START = $1000
BTN_UP = $0800
BTN_DOWN = $0400
BTN_LEFT = $0200
BTN_RIGHT = $0100
BTN_A = $0080
BTN_X = $0040
BTN_L = $0020
BTN_R = $0010

.bank 0
.org $8000
reset:
    sei
    clc
    xce
    rep #$38
    ldx #$1FFF
    txs
    jml reset_fast
nmi_stub:
    jml nmi_handler
irq_stub:
    rti
brk_stub:
    stp

main_loop:
    rep #$30
    lda.b game_state
    cmp #ST_BOOT
    bne @n0
    jsl boot_scene
    bra main_loop
@n0:
    cmp #ST_TITLE
    bne @n1
    jsl title_scene
    bra main_loop
@n1:
    cmp #ST_HUB
    bne @n2
    jsl hub_scene
    bra main_loop
@n2:
    cmp #ST_MISSION
    bne @n3
    jsl mission_run
    bra main_loop
@n3:
    cmp #ST_RELOADED
    bne @n4
    jsl reloaded_menu
    bra main_loop
@n4:
    jsl ending_scene
    bra main_loop

.include "sys.s"
.include "../build/spc_blocks.s"

; save defaults
save_defaults:
    rep #$30
    lda sv_cheat            ; settings (language, cheats) survive a new campaign
    pha
    ldx #0
@c:
    stz SAVE,x
    inx
    inx
    cpx #SAVE_SIZE
    bne @c
    pla
    sta sv_cheat
    lda #%100001            ; AR + pistol unlocked
    sta sv_wunlock
    lda #%000001            ; scheme 0
    sta sv_cos
    lda #1
    sta sv_lastcls+2
    rtl

; ---------------------------------------------------------------- header
.org $FFB0
    .db "HR", "HNDS", 0,0,0,0,0,0,0, 0, 0, 0
.org $FFC0
    .db "HOUNDS: RELOADED     "
    .db $30                 ; LoROM + FastROM
    .db $02                 ; ROM + RAM + battery
    .db $0C                 ; 4MB (32 Mbit LoROM)
    .db $03                 ; 8KB SRAM
    .db $01                 ; North America
    .db $33                 ; extended header
    .db $00                 ; version
    .dw $FFFF, $0000        ; checksum complement / checksum (patched)
    ; native vectors
    .dw 0, 0
    .dw brk_stub & $FFFF    ; COP
    .dw brk_stub & $FFFF    ; BRK
    .dw brk_stub & $FFFF    ; ABORT
    .dw nmi_stub & $FFFF    ; NMI
    .dw 0
    .dw irq_stub & $FFFF    ; IRQ
    ; emulation vectors
    .dw 0, 0
    .dw brk_stub & $FFFF
    .dw 0
    .dw brk_stub & $FFFF
    .dw nmi_stub & $FFFF
    .dw reset & $FFFF       ; RESET
    .dw irq_stub & $FFFF

.bank 1
.org $8000
.include "gfx.s"
.include "menus.s"
.include "stations.s"
.include "rooms.s"
.include "stations2.s"

.bank 2
.org $8000
.include "game.s"

.bank 3
.org $8000
.include "game2.s"

.bank 5
.org $8000
.include "m3d.s"
.include "cutscene.s"
.include "heli_play.s"
.include "covert.s"

.bank 4
.org $8000
.include "../build/text.s"
.include "../build/td_rects.s"
.include "data.s"
.include "../build/splash.s"

.include "../build/assets.s"
.bank 118                       ; Korean text (make_korean.py KO_BANK), glyphs in the banks after it
.org $8000
.include "../build/korean.s"
.include "../build/korean_gl.s"
