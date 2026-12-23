; Spare RAM between the maze and the CPU stack. No disk payload is cached.
        .org 0x9820
        .include "asm/flex-seek.inc"
        .include "asm/portraits.inc"

; The Apple program offers a new game after SHOPS has finished leaving.
; At that exact READLN call, return to the FLEX command line instead.
runtime_check_leave:
        cmpa #21
        bne runtime_leave_other
        ldaa sid
        cmpa #1
        bne runtime_leave_other
        ldaa proc
        cmpa #1
        bne runtime_leave_other
        ldx pc
        cpx #leave_return_pc
        bne runtime_leave_other
        tst ansi_mode
        beq return_to_flex
        ldx #ansi_clear
        jsr emit_text
        ldaa #1
        ldab #1
        jsr ansi_pos
        ldx #ansi_cursor_show
        jsr emit_text
return_to_flex:
        lds flex_sp
        jmp warms
runtime_leave_other:
        jmp unsupported

ansi_clear_prompt:
        tst ansi_mode
        beq ansi_prompt_done
        ldaa input_context
        beq ansi_clear_transition
        cmpa #5
        beq ansi_clear_rewards
        bhi ansi_clear_commands
        ldaa #25
        ldab #26
        jsr ansi_blank_left
        ldaa input_context
        cmpa #2
        beq ansi_prompt_done
        cmpa #3
        beq ansi_clear_actor_options
        cmpa #4
        bne ansi_clear_commands
        jsr ansi_clear_actor_options
ansi_clear_commands:
        ldaa #10
        ldab #13
        bra ansi_blank_left
ansi_clear_actor_options:
        ldaa #22
        ldab #25
        bra ansi_blank_left
ansi_clear_rewards:
        ldaa #10
        ldab #13
        jsr ansi_blank_left
        jmp graphics_render_log
ansi_clear_transition:
        ldaa party_caller_sid
        cmpa #18
        bne ansi_clear_edge
        ldaa last_key
        cmpa #'L'
        beq ansi_clear_menu
        rts
ansi_clear_edge:
        cmpa #8
        bne ansi_prompt_done
        ldaa last_key
        cmpa #'M'
        bne ansi_prompt_done
ansi_clear_menu:
        ldaa #12
        ldab #23
; Clear columns 1–40 of rows A through B-1, leaving the right pane intact.
ansi_blank_left:
        staa ansi_row
        stab ansi_blank_limit
ansi_blank_row:
        ldaa ansi_row
        ldab #1
        jsr ansi_pos
        ldaa #' '
        ldab #40
ansi_blank_char:
        jsr outch
        decb
        bne ansi_blank_char
        inc ansi_row
        ldaa ansi_row
        cmpa ansi_blank_limit
        bne ansi_blank_row
ansi_prompt_done:
        rts
ansi_blank_limit: .byte 0

graphics_live_digits:
        ldab decimal_count
graphics_live_align:
        dex
        decb
        bne graphics_live_align
        stx graphics_log_dst
        ldx #decimal_buffer
        stx graphics_log_src
        ldab decimal_count
        jmp graphics_log_copy
spell_remaining_priest:
        stx spell_name
        ldx #spell_priest_label
        jsr emit_text
        ldx spell_name
        jmp spell_print_counters
ansi_encounter_pending:
        ldaa #20
        staa ansi_row
ansi_encounter_clear_row:
        ldaa ansi_row
        ldab #41
        jsr ansi_pos
        ldx #ansi_erase_line_tail
        jsr emit_text
        dec ansi_row
        bne ansi_encounter_clear_row
        jmp ansi_encounter_title
stack_floor:

; Sixteen frame descriptors end at $94E0. The maze buffer starts at $9500.
        .org frames+16*frame_size
; Save the completed line at a guest message pause before it is erased.
graphics_append_cursor:
        ldaa graphics_cursor_row
        bne graphics_append_locate
        rts
graphics_append_locate:
        ldab graphics_col
        pshb
        ldab #1
        jsr graphics_position
        pulb
        stab graphics_col
        jmp graphics_append_row

; Use the space between the message log and $A000.
        .org message_end
graphics_delay_live:
        tsta                    ; maze input, before combat asks for a key
        bne graphics_delay_render
        ldx sid
        cpx #0x0c13             ; CUTIL_P19 only pauses to announce surprise
        bne graphics_delay_continue
        clr input_context
        jsr ansi_render
        ldaa #4                 ; round resolution, including live roster updates
        staa input_context
        bra graphics_delay_continue
graphics_delay_render:
        jsr graphics_render_log
graphics_delay_continue:
        jmp call_regular
