screen_clear:
        ldx #screen_base
screen_clear_loop:
        ldaa #' '
        staa 0,x
        inx
        cpx #screen_end
        bne screen_clear_loop
        ldx #screen_base
        stx screen_pos
        clr cursor_x
        clr cursor_y
        rts
screen_putc:
        ldx screen_pos
        cpx #screen_end
        beq screen_putc_done
        staa 0,x
        inx
        stx screen_pos
        inc cursor_x
screen_putc_done:
        rts
screen_print:
        ldx #screen_base
        ldab #24
screen_print_row:
        stab screen_rows
        ldab #40
screen_print_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne screen_print_char
        stx screen_print_ptr
        ldaa #13
        jsr outch
        ldaa #10
        jsr outch
        ldx screen_print_ptr
        ldab screen_rows
        decb
        bne screen_print_row
        rts
maze_clear:
        ldaa #1
        staa maze_ready
        ldx #maze_base
maze_clear_loop:
        ldaa #' '
        staa 0,x
        inx
        cpx #maze_end
        bne maze_clear_loop
        rts
note_guest_exit:
        ; RUNNER_P02 exits here when it encounters a dark square.
        ; A completed slice means the darkness is farther down the view.
        tst ansi_mode
        beq maze_note_dark_done
        ldaa sid
        cmpa #19
        bne maze_check_dark
        jmp rewards_note_exit
maze_check_dark:
        cmpa #20
        bne maze_note_dark_done
        ldaa proc
        cmpa #2
        bne maze_note_dark_done
        ldx pc
        cpx #maze_dark_pc
        bne maze_note_dark_done
        inc maze_map_dark
        tst maze_depth
        bne maze_note_dark_done
        ldx #0x4441             ; "DA"
        stx maze_base+9*40+18
        ldx #0x524b             ; "RK"
        stx maze_base+9*40+20
maze_note_dark_done:
        rts
maze_map_capture:
        tst maze_map_dark
        bne maze_map_capture_done
        ldab maze_map_count
        cmpb #6
        bcc maze_map_capture_done
        aslb
        addb maze_map_count
        ldx #maze_map_cells
maze_map_index:
        tstb
        beq maze_map_store
        inx
        decb
        bra maze_map_index
maze_map_store:
        ldaa maze_wall_left
        staa 0,x
        ldaa maze_wall_right
        staa 1,x
        ldaa return_value+1
        staa 2,x
        inc maze_map_count
maze_map_capture_done:
        rts
maze_return_dispatch:
        ldaa sid
        cmpa #20
        bne maze_return_dispatch_done
        ldaa proc
        cmpa #2
        bne maze_return_dispatch_done
        jsr maze_cell_return
maze_return_dispatch_done:
        jmp vm_step

maze_print:
        ldx #maze_header
        jsr emit_text
        ldx #maze_base
        ldab #20
        jmp screen_print_row
; In-place 80x25 view: 24x40 game text at left, 20x40 maze at right.
; The bottom row holds controls and diagnostics.
ansi_render:
        ldx #ansi_clear
        jsr emit_text
        clr ansi_busy
        ldaa overlay_sid
        cmpa #9
        bne ansi_regular_scene
        jmp specials_render_wait
ansi_regular_scene:
        jsr graphics_screen_state
        ldaa input_context
        bne ansi_check_stairs
        tst graphics_active
        beq ansi_screen_start
        jmp graphics_reward_screen
ansi_check_stairs:
        cmpa #1
        beq ansi_stairs_screen
        cmpa #3
        bne ansi_runner_screen
        ldaa text_preview
        cmpa #'G'
        bne ansi_combat_default
        ldaa text_preview+1
        cmpa #'O'
        bne ansi_combat_default
        ldaa text_preview+3
        cmpa #'B'
        bne ansi_combat_default
        jmp ansi_combat_confirm
ansi_combat_default:
        jmp ansi_combat_screen
ansi_runner_screen:
        jmp graphics_runner_overlay
ansi_stairs_screen:
        jsr menu_message_reset
        jsr graphics_party_if_ready
        ldaa #9
        ldab #1
        jsr ansi_pos
        jsr ansi_stairs_title_ptr
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #ansi_stairs_prompt
        jsr emit_text
        bra ansi_screen_done
ansi_screen_start:
        ldx #screen_base
        ldaa #1
        staa ansi_row
ansi_screen_row:
        ldaa ansi_row
        ldab #1
        jsr ansi_pos
        ldab #40
ansi_screen_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne ansi_screen_char
        stx screen_print_ptr
        inc ansi_row
        ldaa ansi_row
        cmpa #25
        beq ansi_screen_done
        ldx screen_print_ptr
        bra ansi_screen_row
ansi_screen_done:
        tst input_context
        bne ansi_preview_done
        jsr ansi_scene_preview
ansi_preview_done:
        tst graphics_active
        beq ansi_maze_ready
        jmp graphics_combat_pane
ansi_maze_ready:
        tst input_context
        bne ansi_check_maze_ready
        jmp ansi_location_art
ansi_check_maze_ready:
        tst maze_ready
        beq ansi_debug
        ldaa input_context
        cmpa #2
        bne ansi_maze_visible
        tst maze_map_mode
        beq ansi_maze_visible
        tst maze_map_count
        beq ansi_maze_visible
        jsr maze_map_render
        bra ansi_debug
ansi_maze_visible:
        ldx #maze_base
ansi_maze_begin:
        ldaa #1
        staa ansi_row
ansi_maze_row:
        ldaa ansi_row
        ldab #41
        jsr ansi_pos
        ldab #40
ansi_maze_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne ansi_maze_char
        stx maze_print_ptr
        inc ansi_row
        ldaa ansi_row
        cmpa #21
        beq ansi_debug
        tst graphics_active
        beq ansi_maze_continue
        cmpa #5
        bne ansi_maze_continue
        jmp graphics_portrait
ansi_maze_continue:
        ldx maze_print_ptr
        bra ansi_maze_row
ansi_debug:
        ldaa input_context
        cmpa #1
        bne ansi_controls_check_runner
        jsr ansi_stairs_controls_ptr
        bra ansi_controls_emit
ansi_controls_check_runner:
        cmpa #2
        bne ansi_controls_check_combat
        jmp ansi_maze_footer
ansi_controls_check_combat:
        cmpa #3
        bne ansi_debug_state
ansi_controls_combat:
        ldx #ansi_combat_controls
ansi_controls_emit:
        ldaa #25
        ldab #1
        jsr ansi_pos
        jsr emit_text
ansi_debug_state:
        ldaa #25
        ldab #41
        jsr ansi_pos
        jsr ansi_dungeon_level
        beq ansi_key_label
        ldaa #'@'
        jsr outch
        ; Spoiler-free position token. See scripts/maze_position.py.
        ldaa globals+maze_north
        eora #0x6d
        jsr emit_hex_byte
        jsr ansi_dungeon_level
        asla
        asla
        ldab globals+maze_heading
        andb #3
        aba
        eora #0xa9
        jsr emit_hex_byte
        ldaa globals+maze_east
        eora #0xb7
        jsr emit_hex_byte
        ldaa #' '
        jsr outch
        ldaa #' '
        jsr outch
ansi_key_label:
        ldx #ansi_last_key
        jsr emit_text
        ldaa last_key
        cmpa #32
        bcs ansi_key_other
        cmpa #127
        bcc ansi_key_other
        bra ansi_key_emit
ansi_key_other:
        ldaa #'?'
ansi_key_emit:
        jsr outch
        ldaa input_context
        cmpa #2
        bne ansi_key_done
        ldaa last_key
        cmpa #'W'
        beq ansi_check_blocked
        cmpa #'F'
        bne ansi_key_done
ansi_check_blocked:
        ldaa globals+maze_east
        cmpa previous_x
        bne ansi_key_done
        ldaa globals+maze_north
        cmpa previous_y
        bne ansi_key_done
        ldx #ansi_blocked_text
        jsr emit_text
ansi_key_done:
        tst ansi_busy
        beq ansi_render_done
        clr ansi_busy
        jsr ansi_busy_pos
        ldaa #' '
        jmp outch
ansi_render_done:
        rts
; A=row, B=column. Preserve X, which points into a screen buffer.
ansi_pos:
        stx ansi_saved_x
        staa ansi_number_value
        stab ansi_column
        ldx #ansi_csi
        jsr emit_text
        ldaa ansi_number_value
        jsr ansi_number
        ldaa #';'
        jsr outch
        ldaa ansi_column
        jsr ansi_number
        ldaa #'H'
        jsr outch
        ldx ansi_saved_x
        rts
ansi_number:
        clrb
ansi_number_tens:
        cmpa #10
        bcs ansi_number_ones
        suba #10
        incb
        bra ansi_number_tens
ansi_number_ones:
        staa ansi_number_value
        tstb
        beq ansi_number_last
        tba
        adda #'0'
        jsr outch
ansi_number_last:
        ldaa ansi_number_value
        adda #'0'
        jmp outch
ansi_clear: .byte 27
        .ascii "[2J"
        .byte 4
ansi_cursor_hide: .byte 27
        .ascii "[?25l"
        .byte 4
ansi_cursor_show: .byte 27
        .ascii "[?25h"
        .byte 4
ansi_csi: .byte 27
        .ascii "["
        .byte 4
ansi_controls: .ascii "?) Help  V) View"
        .byte 4
ansi_stairs_controls: .ascii "STAIRS: Y up  N stay in maze"
        .byte 4
ansi_stairs_title: .ascii "STAIRS GOING UP"
        .byte 4
ansi_stairs_prompt: .ascii "TAKE THEM (Y/N)?"
        .byte 4
ansi_last_key: .ascii "Key "
        .byte 4
ansi_blocked_text: .ascii "  BLOCKED"
        .byte 4
maze_header: .ascii "W68 MAZE\r\n"
        .byte 4

; The combat frame keeps party HP and status live until CUTIL copies them
; back to the character records. Keep the roster's hit/status columns current.
graphics_update_party:
        ldx graphics_enemy_group
        beq graphics_live_done
        ldaa graphics_enemy_group+1
        suba #<(combat_group_size-8) ; previous group, then its first member
        staa graphics_live_member+1
        ldaa graphics_enemy_group
        sbca #>(combat_group_size-8)
        staa graphics_live_member
        ldx #globals+party_records
        stx graphics_live_record
        ldaa #2
        staa graphics_line_row
graphics_live_next:
        ldaa graphics_line_row
        suba #2
        cmpa globals+4
        bcc graphics_live_done
        jsr graphics_live_format
        jsr graphics_live_draw
        ldab #combat_member_size
        ldx graphics_live_member
graphics_live_step:
        inx
        decb
        bne graphics_live_step
        stx graphics_live_member
        ldaa graphics_live_record+1
        adda #208
        staa graphics_live_record+1
        bcc graphics_live_advance
        inc graphics_live_record
graphics_live_advance:
        inc graphics_line_row
        bra graphics_live_next
graphics_live_done:
        rts

graphics_live_format:
        ldx #graphics_live_field
graphics_live_blank:
        ldaa #' '
        staa 0,x
        inx
        cpx #graphics_live_field+14
        bne graphics_live_blank
        ldx graphics_live_member
        ldab combat_member_status,x
        cmpb #5
        bcc graphics_live_zero
        ldaa 7,x
        bmi graphics_live_zero
        ldab 6,x
        bra graphics_live_hp
graphics_live_zero:
        clra
        clrb
graphics_live_hp:
        staa decimal_value
        stab decimal_value+1
        jsr format_decimal
        ldx #graphics_live_field+5
        jsr graphics_live_digits
        ldx graphics_live_member
        ldaa combat_member_status,x
        beq graphics_live_healthy
        cmpa #7
        bhi graphics_live_done
        asla
        tab
        asla
        asla
        aba
        ldx #globals+status_table       ; RUNNER_P12 status strings, ten bytes each
graphics_live_status_seek:
        tsta
        beq graphics_live_status
        inx
        deca
        bra graphics_live_status_seek
graphics_live_status:
        ldab 0,x
        inx
        bra graphics_live_status_copy
graphics_live_healthy:
        ldx graphics_live_record
        ldaa 0xc8,x
        oraa 0xc9,x
        beq graphics_live_max
        ldx #graphics_live_poison
        ldab #6
graphics_live_status_copy:
        stx graphics_log_src
        ldx #graphics_live_field+6
        stx graphics_log_dst
        jmp graphics_log_copy
graphics_live_max:
        ldaa 0x89,x
        staa decimal_value
        ldaa 0x88,x
        staa decimal_value+1
        jsr format_decimal
        ldx #graphics_live_field+10
        jmp graphics_live_digits

graphics_live_draw:
        ldaa graphics_line_row
        adda #15
        ldab #27
        jsr graphics_position
        stx graphics_line_ptr
        stx graphics_log_dst
        ldx #graphics_live_field
        stx graphics_log_src
        ldab #14
graphics_live_compare:
        ldx graphics_log_src
        ldaa 0,x
        inx
        stx graphics_log_src
        ldx graphics_log_dst
        cmpa 0,x
        bne graphics_live_changed
        inx
        stx graphics_log_dst
        decb
        bne graphics_live_compare
        rts
graphics_live_changed:
        ldx graphics_line_ptr
        stx graphics_log_dst
        ldx #graphics_live_field
        stx graphics_log_src
        ldab #14
        jsr graphics_log_copy
        ldaa graphics_line_row
        ldab #27
        jsr ansi_pos
        ldx #graphics_live_field
        jmp emit_text
graphics_live_poison: .ascii "POISON"
graphics_live_field: .space 14,32
        .byte 4
graphics_live_member: .word 0
graphics_live_record: .word 0
