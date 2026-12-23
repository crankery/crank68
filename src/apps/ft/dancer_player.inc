        .equ last_dance_frame, 15
        .equ first_jump_frame, 16
        .equ last_jump_frame, 31
        .equ standing_frame, 17

reset_dancer:
        clr dancer_frame
        clr dancer_phase
        clr dancer_jump
        clr dancer_rows_left
        clr dancer_stream
        clr dancer_stream+1
        clr dancer_partial
        ldaa #4
        staa dancer_ticks
        ldaa #0xff
        staa dancer_frame_in_progress
        ldx #dancer_shown
dancer_erase_shadow:
        staa 0,x
        inx
        cpx #dancer_shown+dancer_height
        bne dancer_erase_shadow
        rts

queue_dancer_jump:
        tst rows_cleared
        beq dancer_tick_done
        ldaa #1
        staa dancer_jump
        rts

; Called on each song tick. Keep the dance phase synced during a jump.
tick_dancer:
        dec dancer_ticks
        bne dancer_tick_done
        ldaa #4
        staa dancer_ticks
        ldaa dancer_phase
        inca
        anda #last_dance_frame
        staa dancer_phase
        ldaa dancer_frame
        cmpa #first_jump_frame
        blo dancer_jump_boundary
        cmpa dancer_frame_in_progress
        bne dancer_tick_done
        tst dancer_rows_left
        bne dancer_tick_done
        cmpa #last_jump_frame
        blo dancer_jump_step
dancer_jump_boundary:
        tst dancer_jump
        beq dancer_normal_step
        clr dancer_jump
        ldaa #first_jump_frame
        bra dancer_set_frame
dancer_normal_step:
        ldaa dancer_phase
        bra dancer_set_frame
dancer_jump_step:
        inca
dancer_set_frame:
        staa dancer_frame
dancer_tick_done:
        rts

; Use the normal ~10 ms input wait to paint in the background.
; Each pass tries one serial byte or works on the next row.
wait_player_poll:
        ldab #174
dancer_wait_loop:
        jsr pump_dancer
        decb
        bne dancer_wait_loop
        rts

pump_dancer:
        ldx dancer_stream
        beq dancer_prepare
        ldaa acia_status
        bita #2
        beq dancer_uart_busy
        ldaa 0,x
        beq dancer_commit_row
        staa acia_data
        staa dancer_partial
        inx
        stx dancer_stream
        rts
dancer_uart_busy:
        ldaa #4
        bra dancer_wait_delay

dancer_prepare:
        tst dancer_rows_left
        bne dancer_prepare_row
        ldaa dancer_frame
        cmpa dancer_frame_in_progress
        bne dancer_begin_frame
        ldaa #3
dancer_wait_delay:
        deca
        bne dancer_wait_delay
        rts

dancer_begin_frame:
        staa dancer_frame_in_progress
        pshb
        asla
        ldab #>dancer_frames
        adda #<dancer_frames
        adcb #0
        staa dancer_lookup+1
        stab dancer_lookup
        ldx dancer_lookup
        ldx 0,x
        stx dancer_frame_at
        ldx #dancer_shown
        stx dancer_shadow_at
        ldaa #dancer_height
        staa dancer_rows_left
        pulb
        rts

dancer_prepare_row:
        ldx dancer_frame_at
        ldaa 0,x
        ldx dancer_shadow_at
        cmpa 0,x
        beq dancer_advance_row
        staa dancer_row_id
        pshb
        ldab #>dancer_ansi_rows
        asla
        adcb #0
        adda #<dancer_ansi_rows
        adcb #0
        staa dancer_lookup+1
        stab dancer_lookup
        ldx dancer_lookup
        ldx 0,x
        stx dancer_row_start
        stx dancer_stream
        pulb
        rts

dancer_commit_row:
        clr dancer_partial
        clr dancer_stream
        clr dancer_stream+1
        ldx dancer_shadow_at
        ldaa dancer_row_id
        staa 0,x
dancer_advance_row:
        inx
        stx dancer_shadow_at
        ldx dancer_frame_at
        inx
        stx dancer_frame_at
        dec dancer_rows_left
        rts

; Foreground output can arrive partway through a dancer row. Cancel any
; incomplete CSI, reset the colors, and replay that row on the next idle pass.
suspend_dancer:
        psha
        stx dancer_caller_x
        clr dancer_partial
        ldx dancer_row_start
        stx dancer_stream
        ldaa #24
        jsr write_console
        ldx #normal_style
        jsr print
        ldx dancer_caller_x
        pula
        rts

dancer_frame:              .space 1
dancer_phase:              .space 1
dancer_jump:               .space 1
dancer_ticks:              .space 1
dancer_rows_left:          .space 1
dancer_frame_in_progress:  .space 1
dancer_frame_at:           .space 2
dancer_shadow_at:          .space 2
dancer_row_id:             .space 1
dancer_lookup:             .space 2
dancer_row_start:          .space 2
dancer_stream:             .space 2
dancer_partial:            .space 1
dancer_caller_x:           .space 2
dancer_shown:              .space dancer_height
