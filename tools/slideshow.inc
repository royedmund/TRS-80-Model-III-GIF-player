; New project-authored LDOS 5.3.1 / Model III slideshow glue.
; 25 Hz default, change slide_hz to 30 for 60 Hz LDOS timer.
slide_hz equ 25
slide_seconds equ 20
slide_max equ 32
slide_pan_ticks equ (slide_hz+3)/4 ; about four redraws per second
slide_init:
    ld hl,$429f
    res 0,(hl)
    in a,($ff)
    ld (slide_port),a
    or $10
    out ($ec),a
    xor a
    ld (slide_count),a
    ld (slide_index),a
    ld (slide_open),a
    out ($e8),a
    ld a,$ff
    out ($e9),a
    ld a,$6f
    out ($ea),a
    ld a,$f4                 ; close stale live session if present
    call slide_tx
    xor a
    out ($c4),a
    call slide_require
    and 8
    jp z,slide_fail
    in a,($c3)
    cp 6
    jp nz,slide_fail
    call slide_drain
    ld a,2
    out ($c3),a
    ld a,8
    out ($c4),a
    call slide_require
    ld a,'/'
    out ($c2),a
    xor a
    out ($c2),a
    call slide_require
slide_scan:
    call slide_break
    ld a,9
    out ($c4),a
    call slide_require
    and 8
    jp z,slide_scan_end
    in a,($c3)
    cp 22
    jp c,slide_fail
    call slide_drain
    ld a,(slide_buffer+8)
    and $1e
    jp nz,slide_scan
    ld hl,slide_buffer+9
    ld b,13
    ld a,(hl)
    or a
    jp z,slide_scan
    cp '.'
    jp z,slide_scan
slide_find_dot:
    ld a,(hl)
    inc hl
    or a
    jp z,slide_scan
    cp '.'
    jr z,slide_check_ext
    djnz slide_find_dot
    jp slide_scan
slide_check_ext:
    ld a,b
    cp 5
    jp c,slide_scan
    ld a,(hl)
    and $df
    cp 'G'
    jp nz,slide_scan
    inc hl
    ld a,(hl)
    and $df
    cp 'I'
    jp nz,slide_scan
    inc hl
    ld a,(hl)
    and $df
    cp 'F'
    jp nz,slide_scan
    inc hl
    ld a,(hl)
    or a
    jp nz,slide_scan
    ld a,(slide_count)
    call slide_slot
    ex de,hl
    ld hl,slide_buffer+9
    ld bc,13
    ldir
    ld a,(slide_count)
    inc a
    ld (slide_count),a
    cp slide_max
    jp c,slide_scan
slide_scan_end:
    ld a,(slide_count)
    or a
    jp z,slide_fail
    ret

; A=index -> HL=13-byte name slot.
slide_slot:
    ld hl,slide_names
    ld de,13
    or a
    ret z
slide_slot_loop:
    add hl,de
    dec a
    jr nz,slide_slot_loop
    ret

; Reset decoder's per-file state but NOT its saved original opcode.
slide_next:
    di
    ld sp,stack
    call slide_break
    ld hl,dynmem0
    ld (mem0),hl
    ld hl,dynmem1
    ld (mem1),hl
    ld hl,$5200
    ld (mem2),hl
    ld hl,0
    ld (slide_lines),hl
    xor a
    ld (blkrem),a
    ld (slide_started),a
    ld a,$3a                 ; LD A,(nn), restored after GIF terminator
    ld (fill),a
    ld hl,$3c00
    ld de,$3c01
    ld bc,1023
    ld (hl),$80
    ldir
    ld a,(slide_index)
    call slide_slot
    ld de,slide_path+1
    ld bc,13
    ldir
    ld hl,slide_path
    jp opt_done             ; open selected FAT file

; First release: opaque, full-frame, non-interlaced GIFs.
; Upstream 128x48 driver halves source height and stores 8-pixel chunks.
; Bound source to 256x192; pad widths to 8 and heights to 6 on PC.
slide_validate:
    ld hl,(image_width)
    ld a,l
    and 7
    jp nz,slide_fail
    ld de,8
    or a
    sbc hl,de
    jp c,slide_fail
    ld de,249
    or a
    sbc hl,de
    jp nc,slide_fail
    ld hl,(image_height)
    ld de,6
    or a
    sbc hl,de
    jp c,slide_fail
    ld de,187
    or a
    sbc hl,de
    jp nc,slide_fail
    ld hl,(image_height)
    ld c,6
    call div_hl_c
    or a
    jp nz,slide_fail
    ld hl,(image_x)
    ld a,h
    or l
    jp nz,slide_fail
    ld hl,(image_y)
    ld a,h
    or l
    jp nz,slide_fail
    ld hl,(screen_width)
    ld de,(image_width)
    or a
    sbc hl,de
    jp nz,slide_fail
    ld hl,(screen_height)
    ld de,(image_height)
    or a
    sbc hl,de
    jp nz,slide_fail
    ld a,(image_flags)
    and $40
    jp nz,slide_fail
    ld a,(image_flags)
    or a
    ret m
    ld a,(screen_flags)
    or a
    ret m
    jp slide_fail

slide_count_line:
    push af
    push hl
    push de
    ld hl,(slide_lines)
    inc hl
    ld (slide_lines),hl
    ld de,(image_height)
    or a
    sbc hl,de
    jr z,slide_line_ok
    jp nc,slide_fail
slide_line_ok:
    pop de
    pop hl
    pop af
    ret

; Re-entered after each complete upstream viewport redraw (movelp).
; Music starts only on first entry. Timer counts actual elapsed LDOS ticks,
; including redraw time. Minimum hold AND entire pan must finish.
slide_hold:
    ld a,(slide_started)
    or a
    jr nz,slide_poll
    ld hl,(slide_lines)
    ld de,(image_height)
    or a
    sbc hl,de
    jp nz,slide_fail
    ld hl,(row_size)
    ld de,16
    or a
    sbc hl,de
    jr nc,slide_xmax_ok
    ld hl,0
slide_xmax_ok:
    ld (slide_xmax),hl
    ld hl,(row3_cnt)
    ld de,16
    or a
    sbc hl,de
    jr nc,slide_ymax_ok
    ld hl,0
slide_ymax_ok:
    ld (slide_ymax),hl
    xor a
    ld (slide_phase),a
    ld (slide_pan_clock),a
    ld hl,0
    ld (slide_elapsed),hl
    call slide_music_start
    ld a,1
    ld (slide_started),a
    ei
    ld a,($4288)
    ld (slide_tick),a
slide_poll:
    call slide_break
    ld a,($4288)
    ld b,a
    ld a,(slide_tick)
    ld c,a
    ld a,b
    sub c
    jr z,slide_poll
    ld c,a                  ; elapsed modulo 256
    ld a,b
    ld (slide_tick),a
    ld b,0
    ld hl,(slide_elapsed)
    add hl,bc
    ld (slide_elapsed),hl
    call slide_music_tick
    ld a,(slide_phase)
    cp 3
    jr z,slide_duration
    ld a,(slide_pan_clock)
    add a,c
    jr c,slide_do_pan
    cp slide_pan_ticks
    jr c,slide_pan_wait
slide_do_pan:
    xor a
    ld (slide_pan_clock),a
    jp slide_step
slide_pan_wait:
    ld (slide_pan_clock),a
    jr slide_poll
slide_duration:
    ld de,slide_hz*slide_seconds
    or a
    sbc hl,de
    jr c,slide_poll
    di
    call slide_music_stop
    ld a,(slide_index)
    inc a
    ld b,a
    ld a,(slide_count)
    cp b
    ld a,b
    jr nz,slide_index_ok
    xor a
slide_index_ok:
    ld (slide_index),a
    jp slide_next

; Sweep top edge left->right, right edge top->bottom, bottom edge
; right->left. With the 2x maximum canvas every pixel enters viewport.
; Horizontal step = 8 pixels; vertical step = 3 displayed pixels.
slide_step:
    ld a,(slide_phase)
    or a
    jr z,slide_right
    cp 1
    jr z,slide_down
    jr slide_left
slide_right:
    ld hl,(row_x)
    ld de,(slide_xmax)
    or a
    sbc hl,de
    jr nc,slide_phase_down
    ld hl,(row_x)
    inc hl
    ld (row_x),hl
    jp movelp
slide_phase_down:
    ld a,1
    ld (slide_phase),a
slide_down:
    ld hl,(row_y)
    ld de,(slide_ymax)
    or a
    sbc hl,de
    jr nc,slide_phase_left
    ld hl,(row_y)
    inc hl
    ld (row_y),hl
    jp movelp
slide_phase_left:
    ld a,2
    ld (slide_phase),a
    ; A purely wide image needs only one pass across the top.
    ld hl,(slide_ymax)
    ld a,h
    or l
    jr z,slide_pan_done
slide_left:
    ld hl,(row_x)
    ld a,h
    or l
    jr z,slide_pan_done
    dec hl
    ld (row_x),hl
    jp movelp
slide_pan_done:
    ld a,3
    ld (slide_phase),a
    jp slide_poll

slide_break:
    ld a,($3840)
    and 4
    jp nz,os_exit
    ld a,($429f)
    and 1
    jp nz,os_exit
    ret

; Original eight-bar piano phrase from project soundtrack.
; All timing now local; no application-specific firmware.
slide_music_start:
    ld a,$58
    call slide_tx
    ret c
    ld a,$c0
    call slide_tx
    ret c
    xor a
    call slide_tx
    ret c
    xor a
    ld (music_clock),a
    ld (music_old),a
    ld (music_bass),a
    ld a,1
    ld (music_on),a
    jp slide_music_step

slide_music_stop:
    xor a
    ld (music_on),a
    ld a,$f4
    jp slide_tx

; C elapsed LDOS ticks, preserve registers used by pan logic.
slide_music_tick:
    push af
    push bc
    push de
    push hl
    ld a,(music_on)
    or a
    jr z,music_tick_done
    ld a,(music_clock)
    add a,c
    jr c,music_tick_due
    cp (slide_hz*5+6)/12
    jr nc,music_tick_due
    ld (music_clock),a
    jr music_tick_done
music_tick_due:
    xor a
    ld (music_clock),a
    call slide_music_step
music_tick_done:
    pop hl
    pop de
    pop bc
    pop af
    ret

slide_music_step:
    ld a,(music_old)
    call music_note_off
    ld a,(music_index)
    and 7
    jr nz,music_treble
    ld a,(music_bass)
    call music_note_off
    ld a,(music_index)
    srl a
    srl a
    srl a
    ld e,a
    ld d,0
    ld hl,music_basses
    add hl,de
    ld a,(hl)
    ld (music_bass),a
    ld b,43
    call music_note_on
music_treble:
    ld a,(music_index)
    ld e,a
    ld d,0
    ld hl,music_notes
    add hl,de
    ld a,(hl)
    ld (music_old),a
    ld b,48
    call music_note_on
    ld a,(music_index)
    inc a
    and 63
    ld (music_index),a
    ret

music_note_off:
    or a
    ret z
    ld b,0
music_note_on:
    ld c,a
    ld a,$90
    call slide_tx
    ret c
    ld a,c
    call slide_tx
    ret c
    ld a,b
    jp slide_tx
music_on: db 0
music_clock: db 0
music_index: db 0
music_old: db 0
music_bass: db 0
music_basses: db 48,52,45,53,50,43,53,48
music_notes:
    db 60,64,67,71,76,74,72,67
    db 59,64,67,74,76,79,76,71
    db 57,60,64,67,72,76,74,69
    db 60,65,69,72,77,76,72,69
    db 57,62,65,69,74,72,69,65
    db 59,62,67,69,71,74,76,74
    db 60,65,69,72,76,77,76,72
    db 60,64,67,69,72,76,74,72

; Preserve BC and DE/HL, use bounded UART polling.
slide_tx:
    push bc
    ld c,a
    ld b,0
slide_tx_wait:
    in a,($ea)
    bit 6,a
    jr nz,slide_tx_ready
    djnz slide_tx_wait
    pop bc
    scf
    ret
slide_tx_ready:
    ld a,c
    out ($eb),a
    pop bc
    or a
    ret

slide_wait:
    push bc
    ld bc,0
slide_wait_loop:
    in a,($cf)
    cp 255
    jr z,slide_wait_bad
    bit 7,a
    jr z,slide_wait_ready
    dec bc
    ld a,b
    or c
    jr nz,slide_wait_loop
slide_wait_bad:
    pop bc
    scf
    ret
slide_wait_ready:
    pop bc
    bit 0,a
    jr nz,slide_wait_bad2
    or a
    ret
slide_wait_bad2:
    scf
    ret
slide_require:
    call slide_wait
    jp c,slide_fail
    ret
slide_drain:
    ; A=nonzero count, drain into shared sector buffer.
    ld b,a
    ld c,$c2
    ld hl,slide_buffer
    inir
    ret

; Decoder input interface. No DOS file I/O or writes to FAT media.
os_open:
    push hl
    ld b,2
slide_strlen:
    ld a,(hl)
    inc hl
    inc b
    or a
    jr nz,slide_strlen
    dec b
    ld a,b
    out ($c3),a
    ld a,3
    out ($c4),a
    call slide_require
    ld a,1
    ld (slide_open),a
    out ($c2),a
    pop hl
    dec b
    ld c,$c2
    otir
    call slide_require
    and 8
    jp z,slide_fail
    in a,($c3)
    cp 4
    jr z,slide_open_reply
    cp 8
    jp nz,slide_fail
slide_open_reply:
    call slide_drain
    xor a
    ld (slide_avail),a
    ret
os_close:
    ld a,(slide_open)
    or a
    ret z
    xor a
    ld (slide_open),a
    ld a,6
    out ($c4),a
    call slide_wait
    ret
getc:
    call slide_break
    push bc
    push hl
    ld a,(slide_avail)
    or a
    jr nz,slide_have
    ld a,255
    out ($c3),a
    ld a,4
    out ($c4),a
    call slide_require
    and 8
    jp z,slide_fail
    in a,($c3)
    or a
    jp z,slide_fail
    ld (slide_avail),a
    call slide_drain
    ld hl,slide_buffer
    ld (slide_ptr),hl
    ld a,(slide_avail)
slide_have:
    dec a
    ld (slide_avail),a
    ld hl,(slide_ptr)
    ld a,(hl)
    inc hl
    ld (slide_ptr),hl
    pop hl
    pop bc
    scf
    ret

; Keep decoder diagnostic output off the picture.
putc:
    ret
os_64col:
    ret
slide_fail:
    ld a,1
    ld (slide_error),a
os_exit:
    di
    ld sp,stack
    ld a,$f5
    call slide_tx
    call os_close
    ld a,(slide_port)
    out ($ec),a
    ld sp,(slide_savedsp)
    ld hl,$429f
    res 0,(hl)
    ei
    ld a,(slide_error)
    or a
    jp z,$402d
    ; LDOS abort after failure (no return into decoder).
    jp $4030
slide_savedsp: dw 0
slide_port: db 0
slide_error: db 0
slide_open: db 0
slide_count: db 0
slide_index: db 0
slide_tick: db 0
slide_avail: db 0
slide_ptr: dw 0
slide_lines: dw 0
slide_started: db 0
slide_phase: db 0
slide_pan_clock: db 0
slide_elapsed: dw 0
slide_xmax: dw 0
slide_ymax: dw 0
slide_path: db '/',0
    defs 12
slide_names: defs 13*slide_max
slide_buffer: defs 256
