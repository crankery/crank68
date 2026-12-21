; Apple graphics text occupies the same 40-column pane as the maze. During an
; encounter, P31 positions the cursor and P32 draws one glyph. The 24-row
; capture uses its own buffer, so combat can leave the maze view intact.
; Reserve display code space starting at $6B00 above the guest frames. Reject
; deeper guest frames before they can overwrite this capture code and state.
        .org 0x6b00
graphics_frame_guard:
        ldaa base+1
        adda local_bytes+1
        ldaa base
        adca local_bytes
        cmpa #0x6b
        bcs graphics_frame_ok
        jmp failed
graphics_frame_ok:
        rts
maze_prepare_call:
        ldaa call_sid
        cmpa #20
        bne maze_prepare_segment
        ldaa call_proc
        cmpa #2                 ; RUNNER_P02 may return early in darkness
        bne maze_prepare_segment
        clr maze_depth
        clr maze_inset
        clr maze_map_count
        clr maze_map_dark
        ldx #0x0128             ; full pane, columns 1 through 40
        stx maze_clip_left
        ldx #0
        stx maze_wall_left
        jsr maze_clear
maze_prepare_segment:
        jmp encounter_prepare_segment
graphics_check_begin:
        tst ansi_mode
        beq graphics_begin_done
        ldx string_ptr
        ldaa 0,x
        cmpa #12
        bne graphics_begin_done
        ldaa 1,x
        cmpa #'A'
        bne graphics_begin_done
        ldaa 2,x
        cmpa #'N'
        bne graphics_begin_done
        ldaa 3,x
        cmpa #' '
        bne graphics_begin_done
        ldaa 4,x
        cmpa #'E'
        bne graphics_begin_done
        ldaa #1
        staa graphics_active
        clr graphics_special_pending
        clr graphics_chest
        clr graphics_enemy_group
        clr graphics_enemy_group+1
        ldx #graphics_base
graphics_begin_clear:
        ldaa #' '
        staa 0,x
        inx
        cpx #graphics_end
        bne graphics_begin_clear
graphics_begin_done:
        rts

graphics_screen_state:
        tst graphics_active
        beq graphics_state_done
        ldaa input_context
        cmpa #2
        beq graphics_state_maze
        ldaa party_caller_sid
        cmpa #18
        bne graphics_state_done
graphics_state_maze:
        clr graphics_active
        clr graphics_chest
        ldaa #0xff
        staa portrait_id
graphics_state_done:
        rts

graphics_set_cursor:
        tst ansi_mode
        beq graphics_cursor_done
        jsr graphics_find_enemies
        ldx vm_sp
        dex
        dex
        ldaa 0,x
        bne graphics_cursor_done
        ldab 1,x
        beq graphics_cursor_done
        cmpb #25
        bcc graphics_cursor_done
        stab graphics_y
        dex
        dex
        ldaa 0,x
        bne graphics_cursor_done
        ldab 1,x
        beq graphics_cursor_done
        cmpb #41
        bcc graphics_cursor_done
        ldaa graphics_y
        staa graphics_cursor_row
        jsr graphics_position
        stx graphics_ptr
graphics_cursor_done:
        rts

; A=one-based row, B=one-based column; return address in X.
graphics_position:
        stab graphics_col
        ldx #graphics_rows
graphics_row_seek:
        deca
        beq graphics_row_found
        inx
        inx
        bra graphics_row_seek
graphics_row_found:
        ldx 0,x
        ldab graphics_col
graphics_col_seek:
        decb
        beq graphics_position_done
        inx
        bra graphics_col_seek
graphics_position_done:
        rts

graphics_clear_rect:
        tst ansi_mode
        beq graphics_rect_skip
        ldaa sid
        cmpa #20
        bne graphics_clear_combat
        ldx pc
        cpx #0x065f             ; RUNNER_P11 clears the six party rows
        bne graphics_clear_combat
        ldaa #1
        staa graphics_party_ready
        bra graphics_rect_args
graphics_clear_combat:
        tst graphics_active
        beq graphics_rect_skip
        clra
        bra graphics_rect_args
graphics_rect_skip:
        rts
graphics_rect_args:
        ldx vm_sp
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_h
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_w
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_y
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_x
        tsta
        beq graphics_rect_capture
        ldab #40                ; pad the guest's 38-column party field
        stab graphics_w
graphics_rect_capture:
        jsr graphics_log_snapshot
graphics_rect_row:
        ldaa graphics_y
        cmpa #25
        bcc graphics_rect_done
        ldab graphics_x
        cmpb #41
        bcc graphics_rect_done
        jsr graphics_position
        ldaa graphics_w
        staa graphics_n
graphics_rect_char:
        ldaa #' '
        staa 0,x
        inx
        dec graphics_n
        beq graphics_rect_next
        inc graphics_col
        ldaa graphics_col
        cmpa #41
        bcs graphics_rect_char
graphics_rect_next:
        inc graphics_y
        dec graphics_h
        bne graphics_rect_row
graphics_rect_done:
        rts

; P30 clears the four-line attack window before the next action.
graphics_log_snapshot:
        ldaa graphics_x
        cmpa #1
        bne graphics_log_done
        ldaa graphics_y
        cmpa #11
        bne graphics_log_done
        ; Only fight windows belong here. RUNNER also clears the window
        ; after gold has already been captured by the reward pause.
        ldaa sid
        cmpa #19
        beq graphics_log_done
        cmpa #20
        beq graphics_log_done
        cmpa #9
        beq graphics_log_done
        ldx #graphics_base+400
graphics_log_scan:
        ldaa 0,x
        cmpa #' '
        bne graphics_log_save
        inx
        cpx #graphics_base+560
        bne graphics_log_scan
        bra graphics_log_done
graphics_log_save:
        jsr graphics_check_announcement
        bcs graphics_log_done
        ldx #graphics_base+400
        ldab #4
        jsr message_append_rows
        ; Update the visible log and combat stats between guest actions.
        ldaa input_context
        cmpa #4
        bne graphics_log_done
        ldaa last_key
        cmpa #13
        bne graphics_log_done
        jsr graphics_render_log
        jsr graphics_update_party
        jsr graphics_update_enemies
graphics_log_done:
        rts

; CUTIL_P37 draws the group list at this P31 call. Its LDA 2,16
; addresses the combat frame's group table, with group zero for the party.
graphics_find_enemies:
        ldaa sid
        cmpa #12
        bne graphics_enemy_found
        ldx pc
        cpx #0x1706
        bne graphics_enemy_found
        ldx lex_parent
        ldx 12,x
        ldaa 5,x
        adda #0x42              ; 30-byte frame offset plus 292-byte party group
        staa graphics_enemy_group+1
        ldaa 4,x
        adca #1
        staa graphics_enemy_group
graphics_enemy_found:
        rts

; The guest keeps defeated monster slots until the round ends. Read their
; statuses to show the remaining count and the count still able to act.
graphics_update_enemies:
        ldx graphics_enemy_group
        beq graphics_enemies_done
        stx graphics_enemy_ptr
        ldaa #1
        staa graphics_enemy_row
graphics_enemy_next:
        ldx graphics_enemy_ptr
        ldab 2,x               ; slots in this group, at most nine
        beq graphics_enemy_advance
        cmpb #10
        bcc graphics_enemy_advance
        ldaa #'0'
        staa graphics_enemy_alive
        staa graphics_enemy_able
graphics_enemy_count:
        ldaa 20,x              ; first member at +8, status at member +12
        cmpa #5
        bcc graphics_enemy_member_done
        inc graphics_enemy_alive
        tsta
        bne graphics_enemy_member_done
        inc graphics_enemy_able
graphics_enemy_member_done:
        ldaa #14               ; seven words per member
graphics_enemy_member_step:
        inx
        deca
        bne graphics_enemy_member_step
        decb
        bne graphics_enemy_count
        jsr graphics_render_enemy_counts
graphics_enemy_advance:
        ldaa graphics_enemy_ptr+1
        adda #0x24
        staa graphics_enemy_ptr+1
        ldaa graphics_enemy_ptr
        adca #1
        staa graphics_enemy_ptr
        inc graphics_enemy_row
        ldaa graphics_enemy_row
        cmpa #5
        bne graphics_enemy_next
graphics_enemies_done:
        rts

graphics_render_enemy_counts:
        ldaa graphics_enemy_row
        ldab #16               ; count after "1) " on the guest row
        jsr graphics_position
        ldaa 0,x
        cmpa #'0'
        bcs graphics_enemy_counts_done
        cmpa #'9'
        bhi graphics_enemy_counts_done
        ldaa graphics_enemy_alive
        cmpa 0,x
        beq graphics_enemy_scan_start
        staa 0,x
        ldaa graphics_enemy_row
        ldab #56
        jsr ansi_pos
        ldaa graphics_enemy_alive
        jsr outch
graphics_enemy_scan_start:
        ldaa graphics_enemy_row
        ldab #38               ; end of the 26-column guest group field
        jsr graphics_position
        ldab #78
graphics_enemy_scan:
        dex
        decb
        cmpb #56
        bls graphics_enemy_counts_done
        ldaa 1,x
        cmpa #')'
        bne graphics_enemy_scan
        ldaa graphics_enemy_able
        cmpa 0,x
        beq graphics_enemy_counts_done
        staa 0,x
        ldaa graphics_enemy_row
        jsr ansi_pos
        ldaa graphics_enemy_able
        jmp outch
graphics_enemy_counts_done:
        rts

graphics_log_copy:
graphics_log_copy_byte:
        ldx graphics_log_src
        ldaa 0,x
        inx
        stx graphics_log_src
        ldx graphics_log_dst
        staa 0,x
        inx
        stx graphics_log_dst
        decb
        bne graphics_log_copy_byte
        rts

; Append B consecutive rows, ignoring blank lines left in the Apple window.
message_append_rows:
        pshb
        jsr graphics_append_row
        ldx graphics_line_ptr
        ldab #40
message_advance_row:
        inx
        decb
        bne message_advance_row
        pulb
        decb
        bne message_append_rows
        rts

graphics_append_row:
        stx graphics_line_ptr
        ldab #40
graphics_append_scan:
        ldaa 0,x
        cmpa #' '
        bne graphics_append_nonblank
        inx
        decb
        bne graphics_append_scan
graphics_append_done:
        rts
graphics_append_nonblank:
        stx message_text_ptr
        stab message_text_length
        ldaa #1
        staa graphics_recent_pending
        ldx #message_base+40
        stx graphics_log_src
        ldx #message_base
        stx graphics_log_dst
        ldab #240
        jsr graphics_log_copy
        ldab #200
        jsr graphics_log_copy
        ldx message_text_ptr
        stx graphics_log_src
        ldab message_text_length
        jsr graphics_log_copy
        ldaa #' '
message_pad_history:
        cpx #message_end
        beq graphics_append_done
        staa 0,x
        inx
        bra message_pad_history

graphics_put_glyph:
        tst graphics_active
        bne graphics_glyph_cursor
        tst graphics_party_ready
        beq graphics_glyph_skip
        ldaa graphics_cursor_row
        cmpa #17
        bcs graphics_glyph_skip
        cmpa #23
        bcs graphics_glyph_cursor
graphics_glyph_skip:
        rts
graphics_glyph_cursor:
        ldx graphics_ptr
        beq graphics_glyph_done
        ; P31 validates the position; column 41 stops a row from overflowing.
        ldaa graphics_col
        cmpa #41
        bcc graphics_glyph_done
        ldx vm_sp
        dex
        dex
        ldab 1,x
        subb #<graphics_glyph_base
        stab graphics_delta+1
        ldaa 0,x
        sbca #>graphics_glyph_base
        bcs graphics_glyph_done
        cmpa #3
        bcc graphics_glyph_done
        staa graphics_delta
        ldab graphics_delta+1
        andb #7
        bne graphics_glyph_done
        lsr graphics_delta
        ror graphics_delta+1
        lsr graphics_delta
        ror graphics_delta+1
        lsr graphics_delta
        ror graphics_delta+1
        ldaa graphics_delta
        bne graphics_glyph_done
        ldaa graphics_delta+1
        adda #32
        cmpa #127
        bcc graphics_glyph_done
        ldx graphics_ptr
        staa 0,x
        inx
        stx graphics_ptr
        inc graphics_col
graphics_glyph_done:
        rts

graphics_reward_screen:
        ldaa #5
        staa input_context
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #graphics_reward_title
        ldaa party_caller_sid
        cmpa #19
        beq graphics_reward_rows
        tst graphics_chest
        bne graphics_reward_rows
        ldaa #6
        staa input_context
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #text_preview
        jsr emit_text
        jmp graphics_party_and_done
graphics_reward_rows:
        jsr emit_text
        jsr graphics_render_party
        jmp rewards_render

graphics_runner_overlay:
        jsr maze_roster
        jsr graphics_render_log
        jmp ansi_screen_done
graphics_party_if_ready:
        tst graphics_party_ready
        bne graphics_render_party
        rts

graphics_party_and_done:
        jsr graphics_render_party
        jsr graphics_render_log
        jmp ansi_screen_done
graphics_render_party:
        ldaa #1
        ldab #1
        jsr ansi_pos
        ldx #graphics_party_title
        jsr emit_text
        ldx #graphics_base+640       ; original graphics rows 17..22
        stx graphics_line_ptr
        ldaa #2
        staa graphics_line_row
        ldaa #8
        staa graphics_line_limit
        jmp graphics_render_rows
graphics_render_log:
        ldaa #13
        ldab #25
graphics_log_view:
        tst graphics_recent_pending
        bne graphics_render_log_ready
        rts
graphics_render_log_ready:
        staa graphics_line_row
        stab graphics_line_limit
        ldx #message_base
        stx graphics_line_ptr
graphics_render_rows:
graphics_party_row:
        ldaa graphics_line_row
        ldab #1
        jsr ansi_pos
        ldx graphics_line_ptr
        ldab #40
graphics_party_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne graphics_party_char
        stx graphics_line_ptr
        inc graphics_line_row
        ldaa graphics_line_row
        cmpa graphics_line_limit
        bne graphics_party_row
        rts

graphics_party_title: .ascii "PARTY"
        .byte 4
graphics_reward_title: .ascii "ENCOUNTER / REWARDS"
        .byte 4
graphics_rows:
        .word graphics_base,graphics_base+40,graphics_base+80,graphics_base+120
        .word graphics_base+160,graphics_base+200,graphics_base+240,graphics_base+280
        .word graphics_base+320,graphics_base+360,graphics_base+400,graphics_base+440
        .word graphics_base+480,graphics_base+520,graphics_base+560,graphics_base+600
        .word graphics_base+640,graphics_base+680,graphics_base+720,graphics_base+760
        .word graphics_base+800,graphics_base+840,graphics_base+880,graphics_base+920
graphics_active: .byte 0
graphics_party_ready: .byte 0
graphics_cursor_row: .byte 0
graphics_ptr: .word 0
graphics_col: .byte 0
graphics_x: .byte 0
graphics_y: .byte 0
graphics_w: .byte 0
graphics_h: .byte 0
graphics_n: .byte 0
graphics_delta: .word 0
graphics_line_ptr: .word 0
graphics_line_row: .byte 0
graphics_line_limit: .byte 0
graphics_log_src: .word 0
graphics_log_dst: .word 0
graphics_special_pending: .byte 0
graphics_recent_pending: .byte 0
graphics_chest: .byte 0
graphics_enemy_group: .word 0
graphics_enemy_ptr: .word 0
graphics_enemy_row: .byte 0
graphics_enemy_alive: .byte 0
graphics_enemy_able: .byte 0

spell_print_counters:
        ldab #7
spell_print_counter:
        jsr spell_counter_digit
        jsr outch
        inx
        inx
        decb
        beq spell_print_counters_done
        ldaa #'/'
        jsr outch
        bra spell_print_counter
spell_print_counters_done:
        rts

message_choice_label:
        stx message_action_ptr
        ldx #combat_actor
        stx graphics_log_src
        clrb
message_choice_actor:
        ldaa 0,x
        cmpa #4
        beq message_choice_actor_done
        inx
        incb
        bra message_choice_actor
message_choice_actor_done:
        tstb
        beq message_choice_empty
        ldx #message_stage
        stx graphics_log_dst
        jsr graphics_log_copy
        ldx graphics_log_dst
        ldaa #':'
        staa 0,x
        ldaa #' '
        staa 1,x
        inx
        inx
        stx graphics_log_dst
        ldx message_action_ptr
        stx graphics_log_src
        ldab #5
        jsr graphics_log_copy
        jsr message_pad_append
        jmp graphics_render_log
message_choice_empty:
        rts

graphics_combat_history:
        jsr graphics_render_party
        ldaa #10
        ldab #22
        jsr graphics_log_view
        jmp ansi_combat_prompt
