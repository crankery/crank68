; Native display for paged dungeon messages. Resident in Wizardry II.
        .org specials_bank
specials_overlay_start:
specials_capture_message:
        ldx pc
        cpx #specials_text_pc    ; just printed a scenario line
        bne specials_capture_done
        ; The guest starts at row 11. W68A's log has twelve rows, so page
        ; at row 23 instead of row 15. The overlay is private to this run.
        ldaa #23                ; SLDC 23 at the page-limit comparison
        staa overlay_base+specials_page_pc
        ldaa #2
        staa graphics_special_pending
        ldx string_ptr
        jsr message_append_pascal
        jmp graphics_render_log
specials_capture_done:
        rts

specials_render_wait:
        ldaa graphics_special_pending
        cmpa #2
        bne specials_other_wait
        ldaa party_caller_sid
        cmpa #9
        bne specials_other_wait
        ldaa party_caller_proc
        cmpa #19
        beq specials_render_message
        cmpa #specials_wait_proc
        beq specials_render_message
specials_other_wait:
        jmp ansi_regular_scene
specials_render_message:
        jsr graphics_party_if_ready
        jsr graphics_render_log
        ldaa #25
        ldab #1
        jsr ansi_pos
        ldx #specials_return_prompt
        jsr emit_text
        jmp ansi_check_maze_ready
specials_return_prompt: .ascii "Press Return to continue"
        .byte 4
specials_overlay_end:
