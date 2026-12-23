; Above the application stack and below the C68 monitor's input buffer.
        .org 0x9b66
menu_notice_check:
        ldx string_ptr
        tst ansi_mode
        beq menu_notice_regular
        ldaa sid
        cmpa #1
        bne menu_notice_regular
        ldaa proc
        cmpa #16
        bne menu_notice_regular
        tst graphics_active
        bne menu_notice_regular
        jsr message_append_pascal
        jsr menu_notice_show
        jmp vm_step
menu_notice_regular:
        jmp runtime_string_body

message_append_pascal:
        ldab 0,x
        beq message_pad_done
        inx
        stx graphics_log_src
        cmpb #40
        bls message_copy_text
        ldab #40
message_copy_text:
        ldx #message_stage
        stx graphics_log_dst
        jsr graphics_log_copy
message_pad_append:
        ldx graphics_log_dst
        ldaa #' '
message_pad_text:
        cpx #message_stage+40
        beq message_append_stage
        staa 0,x
        inx
        bra message_pad_text
message_append_stage:
        ldx #message_stage
        jmp graphics_append_row
message_pad_done:
        rts

; Menus show only notices issued during the current Camp or town visit.
menu_message_show:
        jsr menu_message_start
        cmpa #25
        beq menu_message_done
        staa graphics_line_row
menu_message_line:
        ldaa graphics_line_row
        jsr menu_message_column
        jsr ansi_pos
        ldab #40
menu_message_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne menu_message_char
        inc graphics_line_row
        ldaa graphics_line_row
        cmpa #25
        bne menu_message_line
menu_message_done:
        rts

message_clear:
        clr graphics_recent_pending
        clr graphics_special_pending
        ldx #message_base
        ldaa #' '
message_clear_row:
        staa 0,x
        inx
        cpx #message_end
        bne message_clear_row
        rts

ansi_combat_options_draw:
        jsr graphics_render_rows
        jmp ansi_screen_done
menu_message_row: .byte 25

; Between the BIOS NMI state at $9B24–$9B26 and monitor scratch at $9B40.
        .org 0x9b27
menu_notice_show:
        ldaa menu_message_row
        cmpa #21
        bls menu_notice_draw
        dec menu_message_row
menu_notice_draw:
        jmp menu_message_show

; The BIOS uses $9C00–$9CFF. FLEX and the monitor stack use higher RAM.
        .org 0x9d00
camp_spell_check:
        tst ansi_mode
        beq camp_spell_regular
        ldaa sid
        cmpa #18
        bne camp_spell_regular
        ldaa proc
        cmpa #6
        bne camp_spell_regular
        ldx pc
        cpx #camp_spell_pc            ; CAMP_P06 reads the spell name
        bne camp_spell_regular
        ldx lex_parent          ; CAMP_P03 local 2 is the inspected character
        ldx 4,x
        ldab 2,x
        jmp spell_actor_start
camp_spell_regular:
        jmp call_regular

camp_spell_finish:
        tsta
        bne camp_spell_redraw
        ldx #camp_spell_cancel_pc            ; return from CAMP_P06 on cancellation
        stx pc
camp_spell_redraw:
        jsr ansi_render
        jmp vm_step

spell_actor_title:
        ldx #spell_title
        ldaa sid
        cmpa #18
        bne spell_actor_title_emit
        ldx #camp_spell_title
spell_actor_title_emit:
        jsr emit_text
        ldx spell_record
        ldab 0,x
spell_actor_name:
        beq spell_actor_name_done
        inx
        ldaa 0,x
        jsr outch
        decb
        bra spell_actor_name
spell_actor_name_done:
        rts

; These IDs are the named spell branches in CAMP_P06.
spell_available_here:
        ldaa sid
        cmpa #18
        beq camp_spell_available
        ldaa spell_id
        cmpa #4                ; DUMAPIC
        beq spell_unavailable
        cmpa #42               ; KANDI
        beq spell_unavailable
        bra spell_available
camp_spell_available:
        ldx #camp_spell_ids
camp_spell_next:
        ldaa 0,x
        beq spell_unavailable
        inx
        cmpa spell_id
        bne camp_spell_next
spell_available:
        clc
        rts
spell_unavailable:
        sec
        rts
camp_spell_ids: .byte 4,19,23,25,31,32,35,37,38,39,42,43,46,50,0
camp_spell_title: .ascii "CAMP SPELLS FOR "
        .byte 4

menu_message_redraw:
        tst graphics_recent_pending
        beq menu_message_footer
        tst input_context
        bne menu_message_footer
        jsr menu_message_show
menu_message_footer:
        jmp ansi_debug

resource_key_pending: .ascii "\r\n[RESOURCE device.WIZARDRY_P29 site="
        .byte 4

; A single cell per level keeps both schools within the right pane.
spell_counter_digit:
        tst 1,x
        bmi spell_counter_zero
        bne spell_counter_large
        ldaa 0,x
        cmpa #9
        bhi spell_counter_large
        adda #'0'
        rts
spell_counter_zero:
        ldaa #'0'
        rts
spell_counter_large:
        ldaa #'+'
        rts

spell_remaining:
        ldaa #24                ; last row of the right list column is free
        ldab #41
        jsr ansi_pos
        ldx #spell_mage_label
        jsr emit_text
        ldab #0x92              ; seven Mage counters, then seven Priest counters
        jsr spell_slot_address
        jsr spell_print_counters
        jmp spell_remaining_priest

; Between the SD scratch area and the BIOS warm signature.
        .org 0x9b12
encounter_pending_text: .ascii "AN ENCOUNTER!"
        .byte 4

