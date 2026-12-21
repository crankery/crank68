; Native chest and reward display loaded with REWARDS. Leave room below
; this entry point for the native RUNNER renderer in the command image.
        .org 0x4f20
reward_overlay_start:
rewards_render:
        ldaa party_caller_sid
        cmpa #19
        bne rewards_render_chest
        ldaa party_caller_proc
        cmpa #8
        beq rewards_render_chest
        cmpa #21
        bcs rewards_render_other
        cmpa #25
        bls rewards_render_chest
rewards_render_other:
        clr graphics_chest
        ldaa #24
        jsr rewards_render_top
        jmp ansi_screen_done
rewards_render_chest:
        ldaa #1
        staa graphics_chest
        jsr graphics_render_log
        ldaa party_caller_proc
        cmpa #8
        bne rewards_current_prompt
        ldaa #11
        staa graphics_line_limit
        ldaa #10
        staa graphics_line_row
        ldx #graphics_base+200
        stx graphics_line_ptr
        jsr graphics_render_rows
        ldx #graphics_base+280
        stx graphics_line_ptr
        ldaa #13
        bra rewards_draw_prompt
rewards_current_prompt:
        ; WIZARDRY_P25 draws '@' as its Apple II cursor before reading a
        ; key. Hide only that last glyph, keeping any typed '@' in the line.
        ldaa party_caller_sid
        cmpa #1
        bne rewards_prompt_position
        ldaa party_caller_proc
        cmpa #25
        bne rewards_prompt_position
        ldx frame_ptr
        ldab #frame_size
rewards_prompt_caller:
        dex
        decb
        bne rewards_prompt_caller
        ldx 4,x                 ; P25 local base
        ldab 2,x                ; starting column plus typed length
        addb 10,x
        beq rewards_prompt_position
        cmpb #41
        bcc rewards_prompt_position
        ldaa 0,x                ; input row
        beq rewards_prompt_position
        cmpa #25
        bcc rewards_prompt_position
        jsr graphics_position
        ldaa 0,x
        cmpa #'@'
        bne rewards_prompt_position
        ldaa #' '
        staa 0,x
rewards_prompt_position:
        ldaa graphics_cursor_row
        beq rewards_render_done
        ldab #1
        jsr graphics_position
        stx graphics_line_ptr
        ldaa #10
        staa graphics_line_row
        ldaa #11
rewards_draw_prompt:
        staa graphics_line_limit
        jsr graphics_render_rows
rewards_render_done:
        jmp ansi_screen_done
rewards_render_top:
        staa graphics_line_limit
        ldx #graphics_base
        stx graphics_line_ptr
        ldaa #10
        staa graphics_line_row
        jmp graphics_render_rows
rewards_pause:
        ldaa proc
        cmpa #19               ; P11 already paused after printing the trap
        beq rewards_resume
        cmpa #20
        beq rewards_resume
        cmpa #31
        beq rewards_experience
        jsr graphics_append_cursor
        bra rewards_redraw_log
rewards_experience:
        ldx #graphics_base
        ldab #3
        jsr message_append_rows
rewards_redraw_log:
        jsr graphics_render_log
rewards_resume:
        jmp call_regular

; CALFO's guest routine exits silently for a character who cannot cast it.
rewards_note_exit:
        ldaa proc
        cmpa #22
        bne rewards_exit_done
        ldaa last_key
        cmpa #'1'
        bcs rewards_exit_done
        cmpa #'6'
        bhi rewards_exit_done
        ldx #rewards_calfo_unavailable
        jmp graphics_append_row
rewards_exit_done:
        rts
rewards_calfo_unavailable:
        .ascii "CALFO unavailable for that character."
rewards_calfo_end:
        .space 40-(rewards_calfo_end-rewards_calfo_unavailable),32
reward_overlay_end:
