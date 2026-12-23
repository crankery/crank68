; FLEX has already left the cold-boot sector when it loads W68.CMD.
        .org 0x0100
maze_roster:
        tst graphics_party_ready
        beq maze_roster_return
        ldaa graphics_col
        psha
        ldx #globals+party_records
        stx graphics_live_record
        clr graphics_line_row
maze_roster_next:
        inc graphics_line_row
        ldaa graphics_line_row
        cmpa globals+4
        bhi maze_roster_done
        ldab #1
        jsr ansi_pos
        bsr maze_roster_line
        ldaa graphics_live_record+1
        adda #208
        staa graphics_live_record+1
        bcc maze_roster_next
        inc graphics_live_record
        bra maze_roster_next
maze_roster_done:
        pula
        staa graphics_col
maze_roster_return:
        rts

maze_roster_line:
        ldx #graphics_live_field
        stx graphics_log_dst
        ldx graphics_live_record
        ldaa 0x87,x
        ldab 0x86,x
        jsr maze_roster_hp
        ldx graphics_log_dst
        ldaa #'/'
        staa 0,x
        inx
        stx graphics_log_dst
        ldx graphics_live_record
        ldaa 0x89,x
        ldab 0x88,x
        bsr maze_roster_hp
        ldx graphics_log_dst
        ldaa #4
        staa 0,x
        ; Six columns for HP with an ordinary name. Longer totals borrow
        ; columns from the name field so the status always fits at right.
        ldaa #<graphics_live_field+6
        suba graphics_log_dst+1
        staa maze_roster_slack
        ldab #1
        bsr maze_roster_address
        ldab #17
        ldaa maze_roster_slack
        bpl maze_roster_name
        aba
        tab
maze_roster_name:
        bsr maze_roster_emit
        ldab #18
        bsr maze_roster_address
        ldab #9
        bsr maze_roster_emit
        ldaa #' '
        jsr outch
        ldab maze_roster_slack
        beq maze_roster_pair
        bmi maze_roster_pair
maze_roster_pad:
        jsr outch
        decb
        bne maze_roster_pad
maze_roster_pair:
        ldx #graphics_live_field
        jsr emit_text
        ldaa #' '
        jsr outch
        ldx graphics_live_record
        ldaa 0x28,x
        oraa 0xc8,x
        oraa 0xc9,x
        beq maze_roster_ok
        ; RUNNER already formatted the six-letter condition in this field.
        ldab #33
        bsr maze_roster_address
        ldab #6
        bra maze_roster_emit
maze_roster_ok:
        ldx #maze_roster_healthy
        jmp emit_text

maze_roster_address:
        ldaa graphics_line_row
        adda #16
        jmp graphics_position
maze_roster_emit:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne maze_roster_emit
        rts

maze_roster_hp:
        tsta
        bpl maze_roster_hp_valid
        clra
        clrb
maze_roster_hp_valid:
        staa decimal_value
        stab decimal_value+1
        jsr format_decimal
        ldx #decimal_buffer
        stx graphics_log_src
        ldab decimal_count
        jmp graphics_log_copy
maze_roster_slack: .byte 0
maze_roster_healthy: .ascii "OK    "
        .byte 4

camp_message_enter:
        ldx call_sid
        cpx #0x1201             ; CAMP_P01 starts a new visit
        bne camp_message_enter_done
menu_message_reset:
        ldaa #25
        staa menu_message_row
camp_message_enter_done:
        rts
