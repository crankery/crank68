; Segment 1 occupies $2700..$3451. Keep party bookkeeping in the gap before
; the demand-loaded overlay at $3500, so the main command stays below $2700.
        .org 0x3452
party_maintain:
        ldaa 0,x
        staa party_caller_sid
        ldaa 1,x
        staa party_caller_proc
        tst party_suspended
        bne party_maintain_done
        ldaa party_caller_sid
        cmpa #1
        bne party_check_castle
        ldaa party_caller_proc
        cmpa #14
        bne party_maintain_done
        tst globals+4
        bne party_maintain_done
        tst party_saved
        beq party_maintain_done
        inc party_suspended
        rts
party_check_castle:
        jsr party_pack
        ldx #party_buffer
        stx party_src
        ldx #party_saved
        stx party_dst
        ldab #7
party_compare:
        ldx party_src
        ldaa 0,x
        inx
        stx party_src
        ldx party_dst
        cmpa 0,x
        bne party_changed
        inx
        stx party_dst
        decb
        bne party_compare
party_maintain_done:
        rts
party_changed:
        jmp party_save

; Restore the party at the return from ROLLER_P01, before CASTLE draws it.
party_after_return:
        tst party_suspended
        beq party_return_continue
        ldaa sid
        cmpa #1
        bne party_return_continue
        ldx pc
        cpx #0x0784
        bne party_return_continue
        ldaa party_saved
        staa globals+4
        clr party_suspended
party_return_continue:
        jmp maze_return_dispatch

party_pack:
        ldaa globals+4
        staa party_buffer
        ldx #globals+134
        stx party_src
        ldx #party_buffer+1
        stx party_dst
        ldab #6
party_pack_loop:
        ldx party_src
        ldaa 0,x
        inx
        inx
        stx party_src
        ldx party_dst
        staa 0,x
        inx
        stx party_dst
        decb
        bne party_pack_loop
        rts

emit_hex_word:
        ldaa value
        jsr emit_hex_byte
        ldaa value+1
        jmp emit_hex_byte

; The largest overlay ends at $5355. This area holds the saved choice and
; the small FLEX write routine, clear of globals at $5400.
        .org 0x5356
party_mark_saved:
        ldx #party_buffer
        stx party_src
        ldx #party_saved
        stx party_dst
        ldab #7
party_mark_loop:
        ldx party_src
        ldaa 0,x
        inx
        stx party_src
        ldx party_dst
        staa 0,x
        inx
        stx party_dst
        decb
        bne party_mark_loop
        rts
party_save:
        ldaa #1
        staa party_file
        staa scenario_mode
        clr scenario_file
        clr scenario_skip
        clr scenario_skip+1
        clr scenario_block
        clr scenario_block+1
        ldx #party_buffer
        stx load_dest
        ldx #7
        stx load_left
        jsr scenario_prepare
        clr party_file
        bcs party_save_done
        jsr party_mark_saved
party_save_done:
        rts
resource_party_disk_write: .ascii "\r\n[RESOURCE disk.write file=PARTY.DAT block="
        .byte 4
party_buffer: .space 7,0
party_saved: .space 7,0
party_src: .word 0
party_dst: .word 0
party_caller_sid: .byte 0
party_caller_proc: .byte 0
party_suspended: .byte 0
party_file: .byte 0
combat_actor: .space 16,4
case_low_hi: .byte 0
case_high_hi: .byte 0
