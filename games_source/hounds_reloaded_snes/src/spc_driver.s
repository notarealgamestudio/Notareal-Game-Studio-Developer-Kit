; Hounds: Reloaded - SPC700 sound driver
; Channels 0-3 music, 4-6 SFX (priority/round-robin), 7 voice callouts.
; CPU protocol: write $2141=cmd, $2142=arg1, $2143=arg2, then $2140=seq (changes each command).
; Driver echoes seq on port0 after executing. Port3 out = $5A when ready.
.include "../build/audio.inc"

lastseq   = $00
t0        = $01
t1        = $02
t2        = $03
ptr       = $04      ; word
ptr2      = $06      ; word
konbits   = $08
kofbits   = $09
argA      = $0A
argB      = $0B
cmd       = $0C
sfxbase   = $0E      ; word
mus_on    = $10      ; [4]
mus_wait  = $14
mus_ptrl  = $18
mus_ptrh  = $1C
mus_vol   = $20
mus_inst  = $24
mus_ls_l  = $28      ; loop start
mus_ls_h  = $2C
sfx_on    = $30      ; [3]
sfx_time  = $34
sfx_vol   = $38
sfx_decay = $3C
sfx_pl    = $40
sfx_ph    = $44
sfx_slide = $48
sfx_pri   = $4C
sfx_pan   = $50
rr        = $54
musmaster = $55
cur_track = $56
chbit     = $57
chreg     = $58
duck      = $59

.org $0200
start:
    clrp
    mov x,#$EF
    mov sp,x
    mov a,#0
    mov x,#0
@clr:
    mov (x)+,a
    cmp x,#$E0
    bne @clr
    ; DSP init from table
    mov x,#0
@dsp:
    mov a,!dsp_init_tab+x
    cmp a,#$FF
    beq @dspdone
    mov $F2,a
    inc x
    mov a,!dsp_init_tab+x
    mov $F3,a
    inc x
    bra @dsp
@dspdone:
    mov $F2,#$5C
    mov $F3,#$00
    mov sfxbase,#<AUDIO_SFXTAB
    mov sfxbase+1,#>AUDIO_SFXTAB
    mov musmaster,#$7F
    mov rr,#0
    mov $FA,#80          ; timer0: 8000/80 = 100 Hz
    mov $F1,#$01         ; timer0 on, IPL ROM off
    mov a,$F4
    mov lastseq,a
    mov $F7,#$5A         ; ready
    mov $F4,a

mainloop:
    mov a,$FD
    beq @cmdchk
    mov t2,a
@tk:
    call tick
    dbnz t2,@tk
@cmdchk:
    mov a,$F4
    cmp a,$F4
    bne mainloop
    cmp a,lastseq
    beq mainloop
    mov lastseq,a
    mov cmd,$F5
    mov argA,$F6
    mov argB,$F7
    mov a,cmd
    cmp a,#1
    bne @n1
    call cmd_sfx
    bra @ack
@n1:
    cmp a,#2
    bne @n2
    call cmd_music
    bra @ack
@n2:
    cmp a,#3
    bne @n3
    call stop_music
    bra @ack
@n3:
    cmp a,#4
    bne @n4
    call cmd_voice
    bra @ack
@n4:
    cmp a,#5
    bne @ack
    mov musmaster,argA
@ack:
    call flush_keys
    mov a,lastseq
    mov $F4,a
    jmp !mainloop

; ------------------------------------------------------------ key flush
flush_keys:
    mov $F2,#$5C
    mov $F3,#$00
    mov a,konbits
    beq @nokon
    mov $F2,#$4C
    mov $F3,a
@nokon:
    mov a,kofbits
    beq @nokof
    mov $F2,#$5C
    mov $F3,a
@nokof:
    mov konbits,#0
    mov kofbits,#0
    ret

; ------------------------------------------------------------ voice callout (channel 7)
cmd_voice:
    mov $F2,#$74         ; V7 SRCN
    mov $F3,argA
    mov $F2,#$75
    mov $F3,#$00         ; ADSR off -> GAIN
    mov $F2,#$77
    mov $F3,#$7F
    mov $F2,#$72
    mov $F3,#$00
    mov a,argB
    bne @p
    mov a,#$06           ; pitch $0600 = 12 kHz (recorded voice lines)
@p:
    mov $F2,#$73
    mov $F3,a
    mov $F2,#$70
    mov $F3,#$7F
    mov $F2,#$71
    mov $F3,#$7F
    mov a,konbits
    or a,#$80
    mov konbits,a
    mov duck,#140        ; duck music for ~1.4s
    ret

; ------------------------------------------------------------ SFX
; argA = sfx id, argB = pan (0 centre, 1 left, 2 right)
cmd_sfx:
    mov a,argA
    cmp a,#SFX_COUNT
    bcc @ok
    ret
@ok:
    mov y,#8
    mul ya
    addw ya,sfxbase
    movw ptr,ya
    mov y,#7
    mov a,[ptr]+y
    mov t0,a             ; new priority
    ; find free slot
    mov x,#0
@free:
    mov a,sfx_on+x
    beq @got
    inc x
    cmp x,#3
    bne @free
    ; none free: steal lowest priority slot if <= new
    mov x,#0
    mov t1,#$FF
    mov y,#0
@scan:
    mov a,sfx_pri+x
    cmp a,t1
    bcs @nl
    mov t1,a
    mov a,x
    mov y,a
@nl:
    inc x
    cmp x,#3
    bne @scan
    mov a,t0
    cmp a,t1
    bcs @steal
    ret
@steal:
    mov a,y
    mov x,a
@got:
    ; x = slot
    mov y,#0
    mov a,[ptr]+y
    mov t1,a             ; sample
    inc y
    mov a,[ptr]+y
    mov sfx_pl+x,a
    inc y
    mov a,[ptr]+y
    mov sfx_ph+x,a
    inc y
    mov a,[ptr]+y
    mov sfx_slide+x,a
    inc y
    mov a,[ptr]+y
    mov sfx_vol+x,a
    inc y
    mov a,[ptr]+y
    mov sfx_decay+x,a
    inc y
    mov a,[ptr]+y
    mov sfx_time+x,a
    mov a,t0
    mov sfx_pri+x,a
    mov a,argB
    mov sfx_pan+x,a
    mov a,#1
    mov sfx_on+x,a
    ; channel = slot+4 -> reg base = (slot+4)*16
    mov a,x
    clrc
    adc a,#4
    xcn a
    mov chreg,a
    or a,#4
    mov $F2,a
    mov $F3,t1           ; SRCN
    mov a,chreg
    or a,#5
    mov $F2,a
    mov $F3,#0           ; ADSR1 off
    mov a,chreg
    or a,#7
    mov $F2,a
    mov $F3,#$7F         ; GAIN direct max
    call sfx_update_regs
    ; kon bit
    mov a,x
    mov y,a
    mov a,!bit_tab+4+y
    or a,konbits
    mov konbits,a
    mov a,!bit_tab+4+y
    eor a,#$FF
    and a,kofbits
    mov kofbits,a
    ret

; write volume & pitch for slot x (chreg must be set)
sfx_update_regs:
    mov a,chreg
    or a,#2
    mov $F2,a
    mov a,sfx_pl+x
    mov $F3,a
    mov a,chreg
    or a,#3
    mov $F2,a
    mov a,sfx_ph+x
    mov $F3,a
    mov a,sfx_vol+x
    mov t1,a
    mov a,sfx_pan+x
    cmp a,#1
    bne @nl
    ; left: right channel half
    mov $F2,chreg
    mov $F3,t1
    mov a,chreg
    or a,#1
    mov $F2,a
    mov a,t1
    lsr a
    mov $F3,a
    ret
@nl:
    cmp a,#2
    bne @ctr
    mov $F2,chreg
    mov a,t1
    lsr a
    mov $F3,a
    mov a,chreg
    or a,#1
    mov $F2,a
    mov $F3,t1
    ret
@ctr:
    mov $F2,chreg
    mov $F3,t1
    mov a,chreg
    or a,#1
    mov $F2,a
    mov $F3,t1
    ret

; ------------------------------------------------------------ music commands
cmd_music:
    mov a,argA
    cmp a,cur_track
    bne @new
    mov a,mus_on
    or a,mus_on+1
    beq @new
    ret                  ; already playing
@new:
    call stop_music
    mov a,argA
    mov cur_track,a
    asl a
    asl a
    asl a                ; *8 bytes (4 ptrs)
    mov y,a
    mov x,#0
@lp:
    mov a,!AUDIO_MUSPTR+y
    mov mus_ptrl+x,a
    mov mus_ls_l+x,a
    inc y
    mov a,!AUDIO_MUSPTR+y
    mov mus_ptrh+x,a
    mov mus_ls_h+x,a
    inc y
    mov a,#1
    mov mus_on+x,a
    mov mus_wait+x,a
    mov a,#100
    mov mus_vol+x,a
    inc x
    cmp x,#4
    bne @lp
    ret

stop_music:
    mov x,#0
    mov a,#0
@lp:
    mov mus_on+x,a
    inc x
    cmp x,#4
    bne @lp
    mov a,kofbits
    or a,#$0F
    mov kofbits,a
    mov cur_track,#$FF
    ret

; ------------------------------------------------------------ tick (100 Hz)
tick:
    mov a,duck
    beq @noduck
    dec duck
@noduck:
    mov x,#0
@mus:
    mov a,mus_on+x
    beq @mnext
    mov a,mus_wait+x
    dec a
    mov mus_wait+x,a
    bne @mnext
    push x
    call mus_events
    pop x
@mnext:
    inc x
    cmp x,#4
    bne @mus
    ; sfx envelopes
    mov x,#0
@sfx:
    mov a,sfx_on+x
    beq @snext
    mov a,x
    clrc
    adc a,#4
    xcn a
    mov chreg,a
    ; vol -= decay
    mov a,sfx_vol+x
    setc
    sbc a,sfx_decay+x
    bcs @v
    mov a,#0
@v:
    mov sfx_vol+x,a
    ; pitch += slide*4 (signed)
    mov a,sfx_slide+x
    beq @nos
    mov t1,a
    mov a,#0
    mov t0,#0
    mov a,t1
    bpl @pos
    mov t0,#$FF
@pos:
    ; t0:t1 = sign-extended slide ; shift left 2
    asl t1
    rol t0
    asl t1
    rol t0
    mov a,sfx_pl+x
    clrc
    adc a,t1
    mov sfx_pl+x,a
    mov a,sfx_ph+x
    adc a,t0
    and a,#$3F
    mov sfx_ph+x,a
@nos:
    push x
    call sfx_update_regs
    pop x
    mov a,sfx_time+x
    dec a
    mov sfx_time+x,a
    beq @off
    mov a,sfx_vol+x
    bne @snext
@off:
    mov a,#0
    mov sfx_on+x,a
    mov sfx_pri+x,a
    mov a,x
    mov y,a
    mov a,!bit_tab+4+y
    or a,kofbits
    mov kofbits,a
@snext:
    inc x
    cmp x,#3
    bne @sfx
    jmp !flush_keys

; process music events for channel x until a note/rest sets wait
mus_events:
    mov chbit,x
    mov a,mus_ptrl+x
    mov ptr,a
    mov a,mus_ptrh+x
    mov ptr+1,a
@ev:
    mov y,#0
    mov a,[ptr]+y
    cmp a,#$60
    bcc @note
    beq @rest
    cmp a,#$E0
    beq @inst
    cmp a,#$E1
    beq @vol
    cmp a,#$FE
    beq @loop
    ; $FF end
    mov a,#0
    mov mus_on+x,a
    mov a,!bit_tab+x
    or a,kofbits
    mov kofbits,a
    ret
@loop:
    mov a,mus_ls_l+x
    mov ptr,a
    mov a,mus_ls_h+x
    mov ptr+1,a
    bra @ev
@inst:
    inc y
    mov a,[ptr]+y
    mov mus_inst+x,a
    call adv2
    bra @ev
@vol:
    inc y
    mov a,[ptr]+y
    mov mus_vol+x,a
    call adv2
    bra @ev
@rest:
    inc y
    mov a,[ptr]+y
    mov mus_wait+x,a
    call adv2
    mov a,!bit_tab+x
    or a,kofbits
    mov kofbits,a
    jmp !@store
@note:
    ; a = note index -> pitch table
    asl a
    mov y,a
    mov a,!AUDIO_PITCH+y
    mov t0,a
    mov a,!AUDIO_PITCH+1+y
    mov t1,a
    mov a,x
    xcn a
    mov chreg,a
    or a,#2
    mov $F2,a
    mov $F3,t0
    mov a,chreg
    or a,#3
    mov $F2,a
    mov $F3,t1
    ; instrument
    mov a,mus_inst+x
    asl a
    asl a
    mov y,a
    mov a,chreg
    or a,#4
    mov $F2,a
    mov a,!AUDIO_INST+y
    mov $F3,a
    mov a,chreg
    or a,#5
    mov $F2,a
    mov a,!AUDIO_INST+1+y
    mov $F3,a
    mov a,chreg
    or a,#6
    mov $F2,a
    mov a,!AUDIO_INST+2+y
    mov $F3,a
    ; volume = mus_vol * musmaster / 128 (ducked by half while voice plays)
    mov a,mus_vol+x
    mov y,musmaster
    mul ya
    mov a,y
    asl a
    mov t1,a
    mov a,duck
    beq @nd
    lsr t1
@nd:
    mov $F2,chreg
    mov $F3,t1
    mov a,chreg
    or a,#1
    mov $F2,a
    mov $F3,t1
    ; duration
    mov y,#1
    mov a,[ptr]+y
    mov mus_wait+x,a
    call adv2
    mov a,!bit_tab+x
    or a,konbits
    mov konbits,a
    mov a,!bit_tab+x
    eor a,#$FF
    and a,kofbits
    mov kofbits,a
@store:
    mov a,ptr
    mov mus_ptrl+x,a
    mov a,ptr+1
    mov mus_ptrh+x,a
    ret

adv2:
    mov a,ptr
    clrc
    adc a,#2
    mov ptr,a
    mov a,ptr+1
    adc a,#0
    mov ptr+1,a
    ret

bit_tab:
    .db $01,$02,$04,$08,$10,$20,$40,$80

dsp_init_tab:
    .db $6C,$20, $0C,$4C, $1C,$4C, $2C,$00, $3C,$00, $3D,$00, $4D,$00, $2D,$00
    .db $5D,AUDIO_DIR_PAGE, $6D,$FF, $7D,$00, $0D,$00, $5C,$FF
    .db $00,$00,$01,$00,$10,$00,$11,$00,$20,$00,$21,$00,$30,$00,$31,$00
    .db $40,$00,$41,$00,$50,$00,$51,$00,$60,$00,$61,$00,$70,$00,$71,$00
    .db $FF

driver_end:
.assert driver_end < AUDIO_DATA_BASE, "driver overlaps audio data"
