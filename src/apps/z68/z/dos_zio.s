; C68 DOS backend for Z68. The command tail supplied by the shell is in
; fixed DOS RAM. Copy the pathname into app RAM for the SWI request.
story_open:
        clr story_opened
        ldx dos_tail
        ldaa 0,x
        beq story_usage
        ldx #dos_story_path
        stx dos_copy_path
dos_copy_story:
        ldx dos_tail
        ldaa 0,x
        beq dos_path_end
        cmpa #' '
        beq dos_path_end
        inx
        stx dos_tail
        ldx dos_copy_path
        staa 0,x
        inx
        stx dos_copy_path
        bra dos_copy_story
dos_path_end:
        ldx dos_copy_path
        clr 0,x
        ldx #dos_open_args
        ldaa #dos_open
        swi
        bcs story_open_failed
        stab dos_story_handle
        stab story_io_handle
        stab dos_seek_handle
        inc story_opened
        clc
        rts
story_usage:
        ldx #usage_message
        jsr pstrng
        sec
        rts
story_open_failed:
        staa io_error
        ldx #open_message
        jsr io_report
        sec
        rts

; Read the requested count; retain the error before any subsequent close.
story_read_some:
        ldx #story_io_handle
        ldaa #dos_read
        swi
        bcc story_io_done
        staa io_error
        sec
story_io_done:
        rts

story_read_into:
        bsr story_read_some
        bcs story_io_done
        cmpa story_io_count
        bne story_short
        cmpb story_io_count+1
        bne story_short
        clc
        rts
story_short:
        ldaa #8
        staa io_error
        sec
        rts

story_seek:
        ldx #dos_seek_handle
        ldaa #dos_seek
        swi
        bcc story_io_done
        staa io_error
        sec
        rts

story_close:
        tst story_opened
        beq story_close_done
        clr story_opened
        ldx #dos_story_handle
        ldaa #dos_close
        swi
        bcc story_close_done
        staa io_error
        ldx #close_message
        jsr io_report
story_close_done:
        rts
io_report:
        jsr pstrng
        ldx #io_error
        jsr print_hex_byte
        jmp pcrlf

usage_message:
        .ascii "Usage: z68 /games/story.z3 [RUN [VT100]]"
        .byte 4
open_message:
        .ascii "Z68: cannot open story; DOS error $"
        .byte 4
close_message:
        .ascii "Z68: cannot close story; DOS error $"
        .byte 4

dos_tail:         .word 0
dos_copy_path:    .word 0
dos_story_path:   .space 256,0
dos_open_args:    .word dos_story_path
dos_story_handle: .byte 0
story_io_handle:  .byte 0
story_io_buffer:  .word 0
story_io_count:   .word 0
dos_seek_handle:  .byte 0
dos_seek_offset:  .space 4,0
dos_line_end:     .byte 0
