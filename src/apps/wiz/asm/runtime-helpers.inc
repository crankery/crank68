; Dynamic guest frames grow upward from $616E. Keep this interpreter island
; above their observed combat high-water mark and below segment 1 at $7200.
        .org 0x7000
xjp_extended:
        ; Pascal case bounds are signed little-endian words. Subtracting the
        ; lower bound yields the table slot for compact case ranges.
        ldaa pc+1
        anda #1
        beq xjp_aligned
        jsr fetch                 ; consume padding, including across a page boundary
xjp_aligned:
        jsr fetch
        staa case_low
        jsr fetch
        staa case_low_hi
        jsr fetch
        staa case_high
        jsr fetch
        staa case_high_hi
        jsr fetch
        cmpa #0xb9
        bne xjp_bad
        jsr fetch                 ; default UJP displacement
        jsr pop
        ldaa value+1
        suba case_low
        staa operand+1
        ldaa value
        sbca case_low_hi
        bne xjp_default          ; outside a compact case table
        ldaa case_high
        suba case_low
        staa compare_rhs+1
        ldaa case_high_hi
        sbca case_low_hi
        bne xjp_bad              ; tables over 256 entries are not supported
        ldaa operand+1
        cmpa compare_rhs+1
        bhi xjp_default
        tab
        jsr code_addr
        ldx address
xjp_seek:
        tstb
        beq xjp_slot
        inx
        inx
        decb
        bra xjp_seek
xjp_slot:
        stx address
        jsr back_to_pc
        jmp vm_step
xjp_default:
        ldaa pc+1
        suba #2
        staa pc+1
        ldaa pc
        sbca #0
        staa pc
        jmp vm_step
xjp_bad:
        jmp unsupported

; Acknowledge long FLEX paging and combat resolution before VM work begins.
input_ack:
        tst ansi_mode
        beq input_ack_done
        jsr message_combat_choice
        ldaa input_context
        cmpa #4
        bne input_ack_stairs
        ldaa last_key
        cmpa #13
        bne input_ack_done
        ldx #ansi_combat_loading
        bra input_ack_print
input_ack_stairs:
        cmpa #1
        bne input_ack_town
        ; The stairs screen draws its own question. Discard the captured
        ; copy when input resumes so it cannot cover a later menu.
        clr text_preview_sid
        ldaa last_key
        cmpa #'N'
        bne input_ack_done
        ldx #ansi_maze_loading
        bra input_ack_print
input_ack_town:
        ldaa party_caller_sid
        cmpa #8
        bne input_ack_camp
        ldaa last_key
        cmpa #'M'
        bne input_ack_done
        ldx #ansi_camp_loading
        bra input_ack_print
input_ack_camp:
        cmpa #18
        bne input_ack_done
        ldaa last_key
        cmpa #'L'
        bne input_ack_done
        ldx #ansi_stairs_loading
input_ack_print:
        ldaa #23
        ldab #1
        jsr ansi_pos
        jsr emit_text
input_ack_done:
        jmp vm_step

ansi_combat_confirm:
        ldaa #4
        staa input_context
        jsr graphics_render_party
        ldaa #10
        ldab #22
        jsr graphics_log_view
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #22
        ldab #1
        jsr ansi_pos
        ldx #ansi_confirm_prompt
        jsr emit_text
        ldaa #23
        ldab #1
        jsr ansi_pos
        ldx #ansi_confirm_back
        jsr emit_text
        jmp ansi_screen_done
ansi_confirm_prompt: .ascii "PRESS RETURN TO FIGHT"
        .byte 4
ansi_confirm_back: .ascii "B)ACK TO REDO OPTIONS"
        .byte 4
ansi_camp_loading: .ascii "Entering Camp; loading FLEX data..."
        .byte 4
ansi_stairs_loading: .ascii "Leaving Camp; loading FLEX data..."
        .byte 4
ansi_maze_loading: .ascii "Entering maze; loading FLEX data..."
        .byte 4
ansi_combat_loading: .ascii "Resolving combat round..."
        .byte 4

runtime_compare11:
        jsr pop
        jsr pop
        jsr pop
        clr value
        clr value+1
        jmp push_loop

; Keep the combat view below the maze grid at $8000 and above guest code.
ansi_encounter_title:
        ldaa #10
        ldab #54
        jsr ansi_pos
        ldx #encounter_pending_text
        jmp emit_text

menu_message_column:
        ldab screen_base+40
        cmpb #'!'
        bne menu_message_right
        ldab screen_base+76       ; penultimate letter of MARKET
        cmpb #'E'
        bne menu_message_right
        ldab #1
        rts
menu_message_right:
        ldab #41
        rts

        .org 0x7F52
ansi_combat_screen:
        jmp graphics_combat_history
ansi_combat_prompt:
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #22
        ldab #1
        jsr ansi_pos
        ldx #combat_actor
        jsr emit_text
        ldx #graphics_base+280  ; guest action menu at graphics rows 8 and 9
        stx graphics_line_ptr
        ldaa #23
        staa graphics_line_row
        ldaa #25
        staa graphics_line_limit
        jmp ansi_combat_options_draw
ansi_combat_title: .ascii "COMBAT"
        .byte 4
ansi_combat_controls: .ascii "Choose an action"
        .byte 4
combat_capture_actor:
        ldaa sid
        cmpa #12
        bne combat_capture_done
        ldx pc
        cpx #combat_actor_pc            ; CUTIL_P02 prints the acting character here
        bne combat_capture_done
        ldx vm_sp
        dex
        dex
        ldx 0,x
        ldab 0,x
        beq combat_capture_done
        cmpb #15
        bhi combat_capture_done
        stx string_ptr
        ldx #combat_actor
        stx string_dst
combat_capture_loop:
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        ldx string_dst
        staa 0,x
        inx
        stx string_dst
        decb
        bne combat_capture_loop
        ldaa #4
        staa 0,x
combat_capture_done:
        rts

; X is the destination Pascal string, A is the available length.
runtime_concat_copy:
        cmpa ab_count
        bcs concat_count
        ldaa ab_count
concat_count:
        staa ab_count
        ldab 0,x
        aba
        staa 0,x
concat_seek:
        tstb
        beq concat_ready
        inx
        decb
        bra concat_seek
concat_ready:
        stx string_dst
        ldx string_ptr
        jmp substring_copy
maze_extra_east: .byte 0
maze_extra_north: .byte 0
maze_extra_map: .word 0

; Screen text ends at $87C0 and the guest operand stack starts at $8800.
        .org 0x87c0
runtime_concat:
        jsr pop                 ; maximum combined length
        ldaa value+1
        tst value
        beq concat_limit
        ldaa #255              ; Pascal strings have a one-byte length
concat_limit:
        staa string_limit
        jsr pop                 ; source string
        ldx value
        stx string_ptr
        ldaa 0,x
        staa ab_count
        jsr pop                 ; destination string
        ldx value
        ldaa string_limit
        suba 0,x
        bcc concat_append
        ldaa string_limit
        staa 0,x
        jmp vm_step
concat_append:
        jmp runtime_concat_copy

csp_ioresult:
        clr value
        clr value+1
        jmp push_loop
