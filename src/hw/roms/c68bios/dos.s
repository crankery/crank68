    .include "../../../os/c68dos/abi.inc"
    .section ".bios","acr"
    .global dos_shell, dos_swi, dos_active

; ROM entry from cold boot or monitor C after a successful C68FS mount.
; This is a handoff, so start on the fixed shell stack at $BFFF. There
; is one running application at a time. The shell itself uses the BIOS
; console directly.
dos_shell:
    lds #0xbfff
    clr dos_active
dos_shell_loop:
    ldx #d_prompt
    jsr puts
    jsr gets_raw
    ldx #s_crlf
    jsr puts
    ldx #bios_tmp
    jsr skip_spaces
    ldaa 0,x
    beq dos_shell_loop
    stx d_command
    ; The command token ends at the first space. X then points to its tail.
; The BIOS line buffer holds both the command and its argument tail.
; Terminate the command in place and keep a pointer to the tail for X
; at application entry. The raw line reader preserves pathname case.
dos_shell_token:
    ldaa 0,x
    beq dos_shell_tail
    cmpa #' '
    beq dos_shell_split
    inx
    bra dos_shell_token
dos_shell_split:
    clr 0,x
    inx
    jsr skip_spaces
dos_shell_tail:
    stx d_tail
    ldx d_command
    ldaa 0,x
    cmpa #'e'
    bne dos_shell_path
    ldaa 1,x
    cmpa #'x'
    bne dos_shell_path
    ldaa 2,x
    cmpa #'i'
    bne dos_shell_path
    ldaa 3,x
    cmpa #'t'
    bne dos_shell_path
    ldaa 4,x
    bne dos_shell_path
    jmp monitor
dos_shell_path:
    ldaa 0,x
    beq dos_shell_bare
    cmpa #'/'
    beq dos_shell_lookup
    inx
    bra dos_shell_path
; A command containing '/' goes to lookup as typed. For a bare name,
; build /bin/<name> in fixed RAM. d_path is sized for the five-byte
; prefix, one maximum-size component and its terminating zero.
dos_shell_bare:
    ldx #d_path
    ldaa #'/'
    staa 0,x
    staa 4,x
    ldaa #'b'
    staa 1,x
    ldaa #'i'
    staa 2,x
    ldaa #'n'
    staa 3,x
    inx
    inx
    inx
    inx
    inx
    stx d_dest
    ldab #31                 ; up to 30 name bytes and a terminator
    ldx d_command
dos_shell_copy:
    ldaa 0,x
    inx
    stx d_command
    ldx d_dest
    staa 0,x
    beq dos_shell_prefixed
    inx
    stx d_dest
    decb
    bne dos_shell_copy_next
    jmp dos_shell_bad
dos_shell_copy_next:
    ldx d_command
    bra dos_shell_copy
dos_shell_prefixed:
    ldx #d_path
    bra dos_shell_lookup_ready
dos_shell_lookup:
    ldx d_command
; The image must be a nonempty regular file and fit in $0300–$7FFF.
; There is no executable header: byte zero is the entry instruction
; and the loader requests exactly the inode's size.
dos_shell_lookup_ready:
    jsr cfs_lookup
    bcs dos_shell_bad
    ldaa fs_type
    cmpa #1
    bne dos_shell_bad
    ldaa fs_size
    oraa fs_size+1
    bne dos_shell_bad
    ldaa fs_size+2
    ldab fs_size+3
    staa fs_count
    stab fs_count+1
    oraa fs_count+1
    beq dos_shell_bad
    ldaa fs_count
    cmpa #>(dos_app_limit-dos_app_base)
    blo dos_shell_load
    bhi dos_shell_bad
    tstb
    bne dos_shell_bad
; Load through the same file reader used by SWI READ. A mapping error
; can leave a partial copy in app RAM, but the shell only invokes a
; program after a successful load.
dos_shell_load:
    jsr cfs_clear_pos
    ldx #dos_app_base
    stx fs_buffer
    jsr cfs_read_file
    bcs dos_shell_bad
    ldx #d_handles
; Zero each descriptor's inode word before a new program starts.
; An inode word of zero marks a free slot. Each OPEN supplies a fresh
; position for the slot it takes.
dos_shell_clear_handles:
    clr 0,x
    clr 1,x
    inx
    inx
    inx
    inx
    inx
    inx
    cpx #d_handles_end
    bne dos_shell_clear_handles
    sts d_shell_sp
    ldaa #1
    staa dos_active
    ldx d_tail
    jsr dos_app_base
    clr d_status
; RTS arrives here with status zero after an ordinary call. EXIT jumps
; here with an explicit status and the shell stack already restored.
; A nonzero status is printed in hex before the next prompt.
dos_shell_app_done:
    clr dos_active
    tst d_status
    beq dos_shell_again
    ldx #d_exit_message
    jsr puts
    ldaa d_status
    jsr put_hex_byte
    ldx #s_crlf
    jsr puts
dos_shell_again:
    jmp dos_shell_loop
dos_shell_bad:
    ldx #d_launch_error
    jsr puts
    jmp dos_shell_loop

; EXIT discards the application's call stack and SWI frame by restoring
; the SP saved before JSR $0300. It can exit from a nested app call.
dos_app_exit:
    staa d_status
    lds d_shell_sp
    jmp dos_shell_app_done

; 6800 SWI frame at TSX: CC, B, A, X high/low, PC high/low.
; Take the service number and request pointer from the saved registers.
; The BIOS enters here only while dos_active is set. The shared
; workspace assumes a single call in progress.
dos_swi:
    tsx
    stx d_frame
    ldaa 3,x
    ldab 4,x
    staa d_request
    stab d_request+1
    ldaa 2,x
    cmpa #dos_open
    beq dos_swi_open
    cmpa #dos_read
    beq dos_swi_read
    cmpa #dos_write
    beq dos_swi_write
    cmpa #dos_seek
    beq dos_swi_seek
    cmpa #dos_close
    beq dos_swi_close
    cmpa #dos_exit
    bne dos_swi_bad
    ldx d_request
    ldab #1
    jsr d_small_range
    bcs dos_swi_bad
    ldaa 0,x
    jmp dos_app_exit
dos_swi_open:
    jsr d_open
    bra dos_swi_return
dos_swi_read:
    jsr d_read
    bra dos_swi_return
dos_swi_write:
    jsr d_write
    bra dos_swi_return
dos_swi_seek:
    jsr d_seek
    bra dos_swi_return
dos_swi_close:
    jsr d_close
    bra dos_swi_return
dos_swi_bad:
    ldaa #1
    sec
; Patch the saved A and B with the return value, then change only the
; carry bit in the saved CC. The stacked X and PC stay intact. RTI
; restores the edited frame and resumes after the caller's SWI.
dos_swi_return:
    ldx d_frame
    staa 2,x
    bcc dos_swi_ok
    clr 1,x
    ldaa 0,x
    oraa #1
    bra dos_swi_finish
dos_swi_ok:
    stab 1,x
    ldaa 0,x
    anda #0xfe
dos_swi_finish:
    staa 0,x
    rti

; Validate that a block starts in program RAM and ends at or below its limit.
; X = start, A:B = size, preserves X and B is scratch.
d_small_range:
    clra
d_range:
    stx d_address
    cpx #dos_app_base
    beq d_range_check_end
    psha
    ldaa d_address
    cmpa #>dos_app_base
    blo d_range_pop_bad
    cmpa #>dos_app_limit
    bhs d_range_pop_bad
    pula
d_range_check_end:
    addb d_address+1
    adca d_address
    bcs d_range_bad
    cmpa #>dos_app_limit
    blo d_range_ok
    bhi d_range_bad
    tstb
    bne d_range_bad
d_range_ok:
    clc
    rts
d_range_pop_bad:
    pula
d_range_bad:
    ldaa #1
    sec
    rts

; Validate the argument record first, then validate the pointed-to
; string within application RAM. At most 255 path bytes may
; precede the required NUL terminator.
d_open:
    ldx d_request
    ldab #2
    jsr d_small_range
    bcs d_open_return
    ldx 0,x
    ldab #1
    jsr d_small_range
    bcs d_open_return
    stx d_path_start
    ; Validate the full string before filesystem code walks it.
    clrb
d_open_path_byte:
    ldaa 0,x
    beq d_open_path_ready
    inx
    cpx #dos_app_limit
    beq d_open_bad
    incb
    bne d_open_path_byte
d_open_bad:
    ldaa #1
    sec
d_open_return:
    rts
; Resolve the path, require a regular file, and find a free slot.
; The handle identifies the slot; the slot stores the inode number
; and an independent 32-bit byte position.
d_open_path_ready:
    ldx d_path_start
    jsr cfs_lookup
    bcs d_open_return
    staa d_inode
    stab d_inode+1
    ldaa fs_type
    cmpa #1
    bne d_open_wrong_type
    ldx #d_handles
    ldab #3
d_open_slot:
    ldaa 0,x
    oraa 1,x
    beq d_open_free
    stx d_address
    ldaa d_address+1
    adda #6
    staa d_address+1
    bcc d_open_next_slot
    inc d_address
d_open_next_slot:
    ldx d_address
    incb
    cpx #d_handles_end
    bne d_open_slot
    ldaa #5
    sec
    rts
d_open_wrong_type:
    ldaa #3
    sec
    rts
d_open_free:
    ldaa d_inode
    staa 0,x
    ldaa d_inode+1
    staa 1,x
    clr 2,x
    clr 3,x
    clr 4,x
    clr 5,x
    clra
    rts

; B is 3..6, X on success is a live descriptor (inode, 32-bit offset).
d_file_handle:
    subb #3
    cmpb #4
    bhs d_file_handle_bad
    tba
    aslb
    aba
    asla
    adda #<d_handles
    staa d_address+1
    ldaa #>d_handles
    adca #0
    staa d_address
    ldx d_address
    ldaa 0,x
    oraa 1,x
    beq d_file_handle_bad
    stx d_handle_ptr
    clc
    rts
d_file_handle_bad:
    ldaa #4
    sec
    rts

; Copy all four offset bytes into the descriptor. Seeking past EOF is
; valid. READ compares against the inode length before mapping a block.
d_seek:
    ldx d_request
    ldab #5
    jsr d_small_range
    bcs d_seek_return
    ldab 0,x
    jsr d_file_handle
    bcs d_seek_return
    ldx d_request
    ldaa 1,x
    ldab 2,x
    ldx d_handle_ptr
    staa 2,x
    stab 3,x
    ldx d_request
    ldaa 3,x
    ldab 4,x
    ldx d_handle_ptr
    staa 4,x
    stab 5,x
    clra
    clrb
d_seek_return:
    rts

; Clear the inode word to release the slot. The old offset becomes
; irrelevant and OPEN clears it when the slot is reused.
d_close:
    ldx d_request
    ldab #1
    jsr d_small_range
    bcs d_close_return
    ldab 0,x
    jsr d_file_handle
    bcs d_close_return
    clr 0,x
    clr 1,x
    clra
    clrb
d_close_return:
    rts

; READ and WRITE share a five-byte record: handle, buffer address,
; count. Validate the record and the entire buffer range before doing
; any I/O. Return the descriptor byte in B.
d_io_request:
    ldx d_request
    ldab #5
    jsr d_small_range
    bcs d_io_request_return
    ldaa 3,x
    ldab 4,x
    staa fs_count
    stab fs_count+1
    ldx 1,x
    stx fs_buffer
    jsr d_range
    bcs d_io_request_return
    ldx d_request
    ldab 0,x
    clc
d_io_request_return:
    rts

; Handle zero reads the console. Regular files reload their inode and
; use one shared filesystem cursor, initialized from the descriptor.
; Copy the cursor back after a successful read, including a short read
; that delivered data before a mapping error.
d_read:
    jsr d_io_request
    bcs d_read_return
    tstb
    beq d_console_read
    jsr d_file_handle
    bcs d_read_return
    ldaa 0,x
    ldab 1,x
    jsr cfs_inode
    bcs d_read_return
    ldx d_handle_ptr
    ldaa 2,x
    ldab 3,x
    staa fs_pos
    stab fs_pos+1
    ldaa 4,x
    ldab 5,x
    staa fs_pos+2
    stab fs_pos+3
    jsr cfs_read_file
    bcc d_read_advance
    ; Report any bytes delivered before a bad sector as a short read.
    ldab fs_done
    orab fs_done+1
    beq d_read_return
d_read_advance:
    ldx d_handle_ptr
    ldaa fs_pos
    ldab fs_pos+1
    staa 2,x
    stab 3,x
    ldaa fs_pos+2
    ldab fs_pos+3
    staa 4,x
    stab 5,x
    ldaa fs_done
    ldab fs_done+1
    clc
d_read_return:
    rts

; A nonzero request waits for one raw console byte. The same BIOS input
; routine serves the line editor, which adds echo and editing itself.
d_console_read:
    ldaa fs_count
    oraa fs_count+1
    beq d_console_read_empty
    jsr getc
    ldx fs_buffer
    staa 0,x
    clra
    ldab #1
    clc
    rts
d_console_read_empty:
    clra
    clrb
    rts

; Handles one and two write bytes to the BIOS console. A live regular
; file descriptor returns error 7 for a write; invalid descriptors
; fail their normal handle check.
d_write:
    jsr d_io_request
    bcs d_write_return
    cmpb #1
    beq d_write_console
    cmpb #2
    beq d_write_console
    jsr d_file_handle
    bcs d_write_return
    ldaa #7
    sec
    rts
d_write_console:
    ldx fs_buffer
d_write_loop:
    ldaa fs_count
    oraa fs_count+1
    beq d_write_end
    ldaa 0,x
    jsr putc
    inx
    tst fs_count+1
    bne d_write_dec_low
    dec fs_count
d_write_dec_low:
    dec fs_count+1
    bra d_write_loop
d_write_end:
    ldx d_request
    ldaa 3,x
    ldab 4,x
    clc
d_write_return:
    rts

d_prompt:       .string "c68> "
d_launch_error: .string "Cannot load program\r\n"
d_exit_message: .string "Exit $"

    .section ".c68dos","aw",@nobits
; Shell inputs and SWI scratch live in .c68dos, which the linker places
; in fixed RAM at $9D00. d_frame points to the caller's stacked registers.
; d_handles contains four six-byte entries: inode word and file offset.
dos_active:   .space 1
d_command:    .space 2
d_tail:       .space 2
d_dest:       .space 2
d_shell_sp:   .space 2
d_status:     .space 1
d_frame:      .space 2
d_request:    .space 2
d_address:    .space 2
d_path_start: .space 2
d_inode:      .space 2
d_handle_ptr: .space 2
d_handles:    .space 24
d_handles_end:
d_path:       .space 36
