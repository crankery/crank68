; Common C68 ROM services for the polled PCF8584 expansion board.
; Fixed ABI at $F500. SD READ/WRITE take A=track, B=sector, X=buffer.
; READY preserves X. SD returns B=0/Z=1/C=0 or B=$10/Z=0/C=1.
; DATE takes X pointing at three bytes, returns C=0 and binary month/day/year,
; or C=1 without changing those bytes. These services are not reentrant.
    .equ I2CDATA, 0xe090
    .equ I2CCTL,  0xe091
; The two ROM transports share scratch and are never called concurrently.
; W68 uses $9B27..$9B33 for live code.
    .equ I2CCOUNT, 0x9b00
    .equ I2CWAITOUT, 0x9b01
    .equ I2CTRACK, 0x9b02
    .equ I2CSECTOR, 0x9b03
    .equ I2CDEST, 0x9b04
    .equ I2CCALENDAR, 0x9b06
    .equ I2CTENS, 0x9b0d
    .equ I2CEEADDR, 0x9b0e
; Only the detected EEPROM geometry must survive between ROM calls.
    .equ I2CEELAST, 0x9b35

    jmp i2c_sd_read
    jmp i2c_sd_write
    jmp i2c_sd_ready
    jmp i2c_date
    .byte 0x49,0x32,1
    jmp i2c_eeprom_read          ; $F50F: same register ABI as SD READ
    jmp i2c_eeprom_boot          ; $F512: boot if present, return if absent
    jmp i2c_boot_error           ; $F515: return a failed boot to the monitor

i2c_stop:
    ldaa #0xc3
    staa I2CCTL
    rts

; Wait for PIN to clear. Preserve B and X for buffer and loop counters.
i2c_wait:
    pshb
    ldaa #64
    staa I2CWAITOUT
i2c_wait_outer:
    clrb
i2c_wait_inner:
    ldaa I2CCTL
    bpl i2c_byte_done
    decb
    bne i2c_wait_inner
    dec I2CWAITOUT
    bne i2c_wait_outer
    pulb
    sec
    rts
i2c_byte_done:
    pulb
    clc
    rts

i2c_send:
    staa I2CDATA
i2c_tx_wait:
    bsr i2c_wait
    bcs i2c_tx_return
    bita #0x18
    beq i2c_tx_return
    sec
i2c_tx_return:
    rts

; Initialize the 12 MHz oscillator divider for a 90 kHz I2C bus.
; A contains the address byte for an initial START.
i2c_start:
    psha
    ldaa #0x80
    staa I2CCTL
    ldaa #0x30
    staa I2CDATA
    ldaa #0xa0
    staa I2CCTL
    ldaa #0x1c
    staa I2CDATA
    ldaa #0xc1
    staa I2CCTL
    pula
    staa I2CDATA
    ldaa #0xc5
    staa I2CCTL
    bra i2c_tx_wait

i2c_restart_read:
    ldab #0x45
    stab I2CCTL
    bra i2c_send

; The first S0 read primes the receive latch. Read the final byte after STOP.
; X is the buffer, I2CCOUNT is 2..255 or zero for 256.
i2c_read_bytes:
    ldaa I2CDATA
i2c_read_loop:
    bsr i2c_wait
    bcs i2c_read_return
    dec I2CCOUNT
    beq i2c_read_last
    ldaa I2CCOUNT
    cmpa #1
    bne i2c_read_next
    ldaa #0x40
    staa I2CCTL
i2c_read_next:
    ldaa I2CDATA
    staa 0,x
    inx
    bra i2c_read_loop
i2c_read_last:
    bsr i2c_stop
    ldaa I2CDATA
    staa 0,x
    clc
i2c_read_return:
    rts

i2c_sd_error:
    jsr i2c_stop
    ldab #0x10
    sec
    rts
i2c_sd_ok:
    clrb
    clc
    rts

; FLEX block commands target the existing /FLEX.DSK without changing its size.
i2c_sd_ready:
    ldaa #0xaa
    jsr i2c_start
    bcs i2c_sd_error
    ldaa #0x49                  ; I = check for a usable image
    jsr i2c_send
    bcs i2c_sd_error
    jsr i2c_stop
    bra i2c_sd_ok

i2c_sd_read:
    staa I2CTRACK
    stab I2CSECTOR
    ldab #0x42                  ; B = read a block
    bsr i2c_sd_request
    bcs i2c_sd_error
    ldaa #0xab
    jsr i2c_restart_read
    bcs i2c_sd_error
    clr I2CCOUNT
    jsr i2c_read_bytes
    bcs i2c_sd_error
    bra i2c_sd_ok

i2c_sd_write:
    staa I2CTRACK
    stab I2CSECTOR
    ldab #0x50                  ; P = write a block
    bsr i2c_sd_request
    bcs i2c_sd_error
    clr I2CCOUNT
i2c_sd_write_loop:
    ldaa 0,x
    jsr i2c_send
    bcs i2c_sd_error
    inx
    dec I2CCOUNT
    bne i2c_sd_write_loop
    jsr i2c_stop
    bra i2c_sd_ok

i2c_sd_request:
    ldaa #0xaa
    jsr i2c_start
    bcs i2c_sd_request_done
    tba
    jsr i2c_send
    bcs i2c_sd_request_done
    ldaa I2CTRACK
    jsr i2c_send
    bcs i2c_sd_request_done
    ldaa I2CSECTOR
    jmp i2c_send
i2c_sd_request_done:
    rts

i2c_date:
    stx I2CDEST
    ldaa #0xd0
    jsr i2c_start
    bcs i2c_date_error
    clra
    jsr i2c_send
    bcs i2c_date_error
    ldaa #0xd1
    jsr i2c_restart_read
    bcs i2c_date_error
    ldaa #7
    staa I2CCOUNT
    ldx #I2CCALENDAR
    jsr i2c_read_bytes
    bcs i2c_date_error
    tst I2CCALENDAR              ; CH set means the clock is halted.
    bmi i2c_date_error
    ldaa I2CCALENDAR+5
    bsr i2c_decode_bcd
    bcs i2c_date_error
    cmpa #1
    bcs i2c_date_error
    cmpa #12
    bhi i2c_date_error
    staa I2CCALENDAR+5
    ldaa I2CCALENDAR+4
    bsr i2c_decode_bcd
    bcs i2c_date_error
    cmpa #1
    bcs i2c_date_error
    cmpa #31
    bhi i2c_date_error
    staa I2CCALENDAR+4
    ldaa I2CCALENDAR+6
    bsr i2c_decode_bcd
    bcs i2c_date_error
    ldx I2CDEST
    staa 2,x
    ldaa I2CCALENDAR+5
    staa 0,x
    ldaa I2CCALENDAR+4
    staa 1,x
    clc
    rts
i2c_date_error:
    jsr i2c_stop
    sec
    rts

i2c_decode_bcd:
    tab
    andb #0x0f
    cmpb #9
    bhi i2c_bcd_invalid
    lsra
    lsra
    lsra
    lsra
    cmpa #9
    bhi i2c_bcd_invalid
    asla
    staa I2CTENS
    asla
    asla
    adda I2CTENS
    aba
    clc
    rts
i2c_bcd_invalid:
    sec
    rts

i2c_eeprom_read:
    cmpa I2CEELAST
    bhi i2c_eeprom_error
i2c_eeprom_raw_read:
    cmpa #64
    bhs i2c_eeprom_error
    cmpb #1
    blo i2c_eeprom_error
    cmpb #16
    bhi i2c_eeprom_error
    staa I2CTRACK
    decb
    stab I2CSECTOR
    lsra
    lsra
    lsra
    lsra
    asla
    oraa #0xa0
    staa I2CEEADDR
    jsr i2c_start
    bcs i2c_eeprom_error
    ldaa I2CTRACK
    asla
    asla
    asla
    asla
    oraa I2CSECTOR
    jsr i2c_send                 ; Upper byte within this 64 KiB chip
    bcs i2c_eeprom_error
    clra
    jsr i2c_send                 ; Sector starts on a 256-byte boundary
    bcs i2c_eeprom_error
    ldaa I2CEEADDR
    oraa #1
    jsr i2c_restart_read
    bcs i2c_eeprom_error
    clr I2CCOUNT
    jsr i2c_read_bytes
    bcs i2c_eeprom_error
    jmp i2c_sd_ok
i2c_eeprom_error:
    jmp i2c_sd_error

i2c_eeprom_boot:
    ldaa I2CCTL
    cmpa #0xff
    beq i2c_no_eeprom
    ldaa #0xa0
    jsr i2c_start
    bcs i2c_eeprom_absent
    jsr i2c_stop
    clra
    ldab #3
    ldx #0x0200
    bsr i2c_eeprom_raw_read
    bcs i2c_boot_error
    ldaa 0x0227                  ; SIR last sector
    cmpa #16
    bne i2c_boot_error
    ldaa 0x0226                  ; SIR last track
    cmpa #64
    bhs i2c_boot_error
    staa I2CEELAST
    anda #0x0f
    cmpa #15
    bne i2c_boot_error
    ldaa I2CEELAST
    lsra
    lsra
    lsra
    lsra
    beq i2c_load_boot
    tab
    ldaa #0xa0
    staa I2CEEADDR
i2c_probe_chip:
    inc I2CEEADDR
    inc I2CEEADDR
    ldaa I2CEEADDR
    jsr i2c_start
    bcs i2c_boot_error
    jsr i2c_stop
    decb
    bne i2c_probe_chip
i2c_load_boot:
    clra
    ldab #1
    ldx #0x0100
    jsr i2c_eeprom_read
    bcs i2c_boot_error
    ldx 0x0102
    cpx #0x4336
    bne i2c_boot_error
    ldaa 0x0104
    cmpa #0x45
    bne i2c_boot_error
    jmp 0x0100
i2c_eeprom_absent:
    jsr i2c_stop
i2c_no_eeprom:
    rts

i2c_boot_error:
    jsr i2c_stop
    ldx #i2c_boot_message
i2c_boot_print:
    ldaa 0,x
    beq i2c_boot_monitor
i2c_boot_wait:
    ldab 0xe010
    bitb #2
    beq i2c_boot_wait
    staa 0xe011
    inx
    bra i2c_boot_print
i2c_boot_monitor:
    ldx 0xfffe
    jmp 0,x
i2c_boot_message:
    .byte 13,10
    .byte "EEPROM FLEX boot failed",13,10,0

; The C68 BIOS uses these only from the monitor, between FLEX sessions.
    .global i2c_sd_get_name
    .global i2c_sd_mount
i2c_sd_get_name:
    jsr i2c_sd_admin_start
    bcs i2c_sd_admin_fail
    ldaa #0xab
    jsr i2c_restart_read
    bcs i2c_sd_admin_fail
    ldaa #13
    staa I2CCOUNT
    jsr i2c_read_bytes
    bcs i2c_sd_admin_fail
    rts

i2c_sd_mount:
    ldaa #0x4d                  ; M, followed by a NUL-terminated name
    bsr i2c_sd_admin_start
    bcs i2c_sd_admin_fail
    ldab #13
i2c_sd_mount_byte:
    ldaa 0,x
    beq i2c_sd_mount_end
    cmpa #0x20
    beq i2c_sd_mount_space
    jsr i2c_send
    bcs i2c_sd_admin_fail
    inx
    decb
    bne i2c_sd_mount_byte
    bra i2c_sd_admin_fail
i2c_sd_mount_space:
    inx
    ldaa 0,x
    cmpa #0x20
    beq i2c_sd_mount_space
    tsta
    bne i2c_sd_admin_fail
i2c_sd_mount_end:
    clra
    jsr i2c_send
    bcs i2c_sd_admin_fail
    jsr i2c_stop
    clc
    rts

i2c_sd_admin_start:
    tab
    ldaa I2CCTL
    cmpa #0xff
    beq i2c_sd_admin_fail
    ldaa #0xaa
    jsr i2c_start
    bcs i2c_sd_admin_fail
    tba
    jmp i2c_send
i2c_sd_admin_fail:
    jsr i2c_stop
    sec
    rts
