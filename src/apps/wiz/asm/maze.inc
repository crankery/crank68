; Dispatch guest text and message pauses to their native display hooks.
        .org eval_end
graphics_check_text:
        ldaa sid
        cmpa #9
        bne graphics_normal_text
        ldaa proc
        cmpa #specials_text_proc
        bne graphics_normal_text
        jmp specials_capture_message
graphics_normal_text:
        jmp stairs_capture

graphics_note_delay:
        tst graphics_active
        beq graphics_delay_done
        ldaa sid
        cmpa #19
        bne graphics_delay_combat
        jmp rewards_pause
graphics_delay_combat:
        ldaa input_context
        cmpa #4
        bne graphics_delay_capture
        ldaa graphics_cursor_row
        cmpa #11
        bcs graphics_delay_capture
        cmpa #15
        bcs graphics_delay_done
graphics_delay_capture:
        jsr graphics_append_cursor
        ldaa input_context
        suba #2
        cmpa #3
        bcc graphics_delay_done
        jmp graphics_delay_live
graphics_delay_done:
        jmp call_regular

native_overlay_size:
        ldaa call_sid
        cmpa #20
        bne native_size_spells
        ldx #maze_overlay_end-overlay_base
        rts
native_size_spells:
        cmpa #12
        beq native_size_shared_spells
        cmpa #18
        bne native_size_rewards
native_size_shared_spells:
        ldx #spell_overlay_end-overlay_base
        rts
native_size_rewards:
        .ifndef WIZARDRY_II
        cmpa #19
        bne native_size_specials
        ldx #reward_overlay_end-overlay_base
        rts
native_size_specials:
        cmpa #9
        bne native_size_done
        ldx #specials_overlay_end-overlay_base
native_size_done:
        .endif
        rts

; Replace the maze before COMBAT_P01 and CINIT page in their data.
encounter_prepare_segment:
        jsr camp_message_enter
        ldaa call_sid
        cmpa #10
        bne encounter_load_segment
        tst ansi_mode
        beq encounter_load_segment
        jsr ansi_encounter_pending
encounter_load_segment:
        jmp ensure_segment

; Native display code appended to the RUNNER overlay by package.py.
; These routines run only while RUNNER's guest segment is resident.
        .org overlay_base+runner_size
maze_overlay_start:
; RUNNER_P02 gets left, right and front wall types from P05, P06
; and P04. Capture the returns at the three center-cell call sites.
maze_cell_return:
        ldx pc
        cpx #maze_left_pc
        beq maze_left_return
        cpx #maze_right_pc
        beq maze_right_return
        cpx #maze_left_flank_pc
        beq maze_left_flank
        cpx #maze_right_flank_pc
        beq maze_right_flank
        cpx #maze_front_pc
        beq maze_front_return
maze_cell_done:
        rts
maze_left_flank:
        ldaa return_value+1
        staa maze_flank_left
        rts
maze_right_flank:
        ldaa return_value+1
        staa maze_flank_right
        rts
maze_left_return:
        clr maze_flank_left
        clr maze_flank_right
        ldx #maze_wall_left
        bra maze_side_return
maze_right_return:
        ldx #maze_wall_right
maze_side_return:
        ldab return_value+1
maze_draw_side:
        ldaa 0,x
        stab 0,x
        jsr maze_post_glyph
        beq maze_cell_done
        clrb
        cpx #maze_wall_left
        beq maze_post_pair
        tab
        clra
maze_post_pair:
        staa maze_side_edges
        stab maze_side_edges+1
        ldx #maze_side_edges
        bsr maze_draw_posts
        rts
maze_front_return:
        bsr maze_draw_slice
        jmp maze_add_distance
maze_draw_slice:
        jsr maze_map_capture
        ldx #maze_depths+1
        ldab maze_depth
maze_find_depth:
        tstb
        beq maze_depth_found
        inx
        decb
        bra maze_find_depth
maze_depth_found:
        inc maze_depth
        ldaa 0,x
        staa maze_far
maze_diagonals:
        jsr maze_texture_sides
        ldaa maze_inset
        inca
        staa maze_draw_row
        ldx #maze_top_edges
        jsr maze_edges
        ldaa #20
        suba maze_inset
        staa maze_draw_row
        ldx #maze_bottom_edges
        jsr maze_edges
        inc maze_inset
        ldaa maze_inset
        cmpa maze_far
        bcs maze_diagonals
        tst return_value+1
        bne maze_clip_walls
        jsr maze_draw_returns
maze_clip_walls:
        ; A side wall hides the adjoining room beyond its far jamb.
        tst maze_wall_left
        beq maze_clip_check_right
        ldaa maze_inset
        adda #9
        staa maze_clip_left
maze_clip_check_right:
        tst maze_wall_right
        beq maze_clip_ready
        ldaa #32
        suba maze_inset
        staa maze_clip_right
maze_clip_ready:
        tst return_value+1
        beq maze_slice_open
        jmp maze_front_wall
maze_slice_open:
        rts

maze_front_posts:
        ldx #maze_front_edges
maze_draw_posts:
        ldaa #21
        suba maze_inset
        staa maze_post_limit
        ldaa maze_inset
        inca
        staa maze_draw_row
maze_draw_posts_span:
        stx maze_edge_chars
maze_posts_row:
        ldx maze_edge_chars
        ldaa 0,x
        beq maze_post_right
        jsr maze_left_corner
        jsr maze_store_edge
maze_post_right:
        ldx maze_edge_chars
        ldaa 1,x
        beq maze_post_next
        jsr maze_right_corner
        jsr maze_store_edge
maze_post_next:
        inc maze_draw_row
        ldaa maze_post_limit
        cmpa maze_draw_row
        bne maze_posts_row
        rts
maze_front_outline:
        ldx #0x7c7c              ; vertical edges of a bounded face
        stx maze_front_edges
        ldaa maze_inset
        adda #9
        tst maze_flank_left
        beq maze_front_left_ready
        ldaa maze_clip_left
        clr maze_front_edges
maze_front_left_ready:
        staa maze_front_left
        ldaa #32
        suba maze_inset
        tst maze_flank_right
        beq maze_front_right_ready
        ldaa maze_clip_right
        clr maze_front_edges+1
maze_front_right_ready:
        staa maze_front_right
maze_draw_face:
        bsr maze_front_posts
maze_draw_face_borders:
        dec maze_draw_row
        bsr maze_front_horizontal
        ldaa maze_inset
        inca
        staa maze_draw_row
        bra maze_front_horizontal
maze_front_horizontal:
        ldab maze_front_left
        jsr maze_address
        ldab maze_front_left
        cmpb #1
        bsr maze_front_corner_glyph
        staa 0,x
        ldab maze_front_right
        subb maze_front_left
        decb
        beq maze_front_horizontal_end
        ldaa #'-'
maze_front_fill:
        inx
        staa 0,x
        decb
        bne maze_front_fill
maze_front_horizontal_end:
        inx
        ldab maze_front_right
        cmpb #40
        bsr maze_front_corner_glyph
        staa 0,x
        rts
maze_front_corner_glyph:
        beq maze_front_screen_edge
        ldaa #'+'
        rts
maze_front_screen_edge:
        ldaa #'-'
        rts

; An open side can expose a wall across the adjoining cell even as the
; center corridor continues. Its jamb also clips faces farther down the hall.
maze_draw_returns:
        tst maze_flank_left
        beq maze_right_return_face
        ldaa maze_clip_left
        staa maze_front_left
        ldaa maze_inset
        adda #9
        staa maze_front_right
        staa maze_clip_left
        ldx #0x7c00             ; upright at the left edge of the corridor
        stx maze_front_edges
        ldab maze_flank_left
        bsr maze_draw_return
maze_right_return_face:
        tst maze_flank_right
        beq maze_returns_done
        ldaa maze_clip_right
        staa maze_front_right
        ldaa #32
        suba maze_inset
        staa maze_front_left
        staa maze_clip_right
        ldx #0x007c             ; upright at the right edge of the corridor
        stx maze_front_edges
        ldab maze_flank_right
maze_draw_return:
        pshb
        jsr maze_draw_face
        pulb
        cmpb #2
        bne maze_texture_wall
maze_returns_done:
        rts

; Pick a repeatable height for each dot so redrawing a face never flickers.
maze_texture_wall:
        ldaa maze_depth
        inca
        staa maze_dot_step
        lsra
        adda maze_front_left
        staa maze_dot_column
        ldaa maze_inset
        asla
        nega
        adda #18
        staa maze_dot_height
        ldaa maze_front_left
        eora maze_front_right
        staa maze_dot_seed
maze_texture_char:
        ldab maze_dot_column
        cmpb maze_front_right
        bcc maze_texture_done
        ldaa maze_dot_seed
        lsra
        bcc maze_texture_seeded
        eora #0xb8              ; 8-bit feedback shift register
maze_texture_seeded:
        staa maze_dot_seed
        anda #15
maze_texture_wrap:
        cmpa maze_dot_height
        bcs maze_texture_row
        suba maze_dot_height
        bra maze_texture_wrap
maze_texture_row:
        adda maze_inset
        adda #2
        staa maze_draw_row
        jsr maze_address
        ldaa 0,x
        cmpa #' '
        bne maze_texture_next
        ldaa #'.'
        staa 0,x
maze_texture_next:
        ldaa maze_dot_column
        adda maze_dot_step
        staa maze_dot_column
        bra maze_texture_char
maze_texture_done:
        rts
maze_dot_step: .byte 0
maze_dot_column: .byte 0
maze_dot_height: .byte 0
maze_dot_seed: .byte 0

maze_edges:
        stx maze_edge_chars
        tst maze_wall_left
        beq maze_right_edge
        ldaa 0,x
        jsr maze_left_corner
        bsr maze_store_edge
maze_right_edge:
        tst maze_wall_right
        beq maze_edges_done
        ldx maze_edge_chars
        ldaa 1,x
        jsr maze_right_corner
        bra maze_store_edge
maze_store_edge:
        ldab 0,x
        cmpa #'.'
        bne maze_store_outline
        cmpb #' '
        bne maze_edges_done
maze_store_outline:
        cmpb #'+'
        beq maze_edges_done
        staa 0,x
maze_edges_done:
        rts
maze_left_corner:
        ldab maze_inset
        addb #9
        bra maze_corner
maze_right_corner:
        ldab #32
        subb maze_inset
maze_corner:
        psha
        bsr maze_address
        pula
        rts
maze_address:
        ldaa maze_draw_row
        jsr graphics_position
        stx address
        ldaa address
        adda #>(maze_base-graphics_base)
        staa address
        ldx address
        rts

maze_add_distance:
        tst return_value+1
        beq maze_check_depth
        rts
maze_check_depth:
        ldx base
        ldaa 24,x               ; remaining cells in the Pascal view
        deca
        beq maze_extra_coordinates
        rts
maze_extra_coordinates:
        ldx base
        ldaa 22,x               ; east of the last Pascal slice
        staa maze_extra_east
        ldaa 20,x
        staa maze_extra_north
        ldaa globals+maze_heading
        jsr maze_step_cell
        jsr maze_floor_base

        ; The scene index is a four-bit cell value at floor offset 560.
        ldaa maze_extra_east
        asla
        tab
        asla
        asla
        aba                    ; east * 10
        ldab maze_extra_north
        lsrb
        aba
        ldab #2
        adda #54                ; record at local 4, then +560
        adcb #0
        jsr maze_map_address
        ldaa 0,x
        ldab maze_extra_north
        bitb #1
        beq maze_check_cell
        lsra
        lsra
        lsra
        lsra
maze_check_cell:
        ; The event class table starts at local 384 (offset 766).
        anda #15
        psha
        lsra
        ldab #2
        adda #254
        adcb #0
        jsr maze_map_address
        ldab 0,x
        pula
        bita #1
        beq maze_check_class
        lsrb
        lsrb
        lsrb
        lsrb
maze_check_class:
        andb #15
        cmpb #5                 ; darkness stops the view
        beq maze_extra_done
        cmpb #6                 ; leave scripted view redirects to Pascal
        beq maze_extra_done

maze_extra_walls:
        clr maze_flank_left
        clr maze_flank_right
        jsr maze_locate_walls
        ldaa globals+maze_heading
        deca
        jsr maze_map_wall
        tab
        ldx #maze_wall_left
        jsr maze_draw_side
        ldaa globals+maze_heading
        inca
        jsr maze_map_wall
        tab
        ldx #maze_wall_right
        jsr maze_draw_side
        ldaa globals+maze_heading
        jsr maze_map_wall
        staa return_value+1
        ldx maze_extra_east
        stx maze_center_cell
        tst maze_wall_left
        bne maze_extra_right_flank
        ldaa globals+maze_heading
        deca
        bsr maze_neighbor_front
        staa maze_flank_left
maze_extra_right_flank:
        tst maze_wall_right
        bne maze_extra_draw
        ldaa globals+maze_heading
        inca
        bsr maze_neighbor_front
        staa maze_flank_right
maze_extra_draw:
        jsr maze_draw_slice
        clr return_value+1
maze_extra_done:
        rts
maze_neighbor_front:
        bsr maze_step_cell
        bsr maze_locate_walls
        ldaa globals+maze_heading
        jsr maze_map_wall
        ldx maze_center_cell
        stx maze_extra_east
        rts
maze_step_cell:
        anda #3
        asla
        tab
        ldx #maze_direction_steps
        jsr maze_index_x
        ldab 0,x
        ldaa 1,x
        addb maze_extra_east
        adda maze_extra_north
        bsr maze_wrap
        staa maze_extra_north
        tba
        bsr maze_wrap
        staa maze_extra_east
        rts
maze_floor_base:
        ldx lex_parent          ; RUNNER_P01 owns the floor record
        ldx 4,x
        stx maze_extra_map
        rts
maze_locate_walls:
        bsr maze_floor_base
        ldaa maze_extra_east
        tab
        asla
        aba
        asla                    ; east * 6
        ldab maze_extra_north
        lsrb
        lsrb
        aba
        adda #6
        clrb
        jsr maze_map_address
        stx maze_extra_map
        rts
maze_wrap:
        bpl maze_wrap_high
        ldaa #19
maze_wrap_high:
        cmpa #20
        bcs maze_wrap_done
        clra
maze_wrap_done:
        rts
maze_map_wall:
        anda #3
        asla
        tab
        ldx #maze_wall_offsets
        jsr maze_index_x
        ldab 0,x
        ldaa 1,x
        jsr maze_map_address
        ldaa 0,x
        ldab maze_extra_north
        andb #3
maze_unpack_wall:
        tstb
        beq maze_wall_read
        lsra
        lsra
        decb
        bra maze_unpack_wall
maze_wall_read:
        anda #3
        rts
maze_direction_steps: .byte 0,1,1,0,0,-1,-1,0
maze_wall_offsets: .word 360,240,120,0

maze_map_address:
        adda maze_extra_map+1
        adcb maze_extra_map
        staa address+1
        stab address
        ldx address
        rts
maze_index_x:
        tstb
        beq maze_index_done
        inx
        decb
        bra maze_index_x
maze_index_done:
        rts
; Frame a visible door inside its front wall using the same line palette.
maze_front_wall:
        jsr maze_front_outline
        ldaa return_value+1
        cmpa #2
        beq maze_front_check_door
        jmp maze_texture_wall
maze_front_check_door:
        ldaa maze_inset
        cmpa #9
        bcc maze_front_door_done
        psha
        ldaa #21                ; keep the surrounding wall's floor row
        suba maze_inset
        staa maze_post_limit
        ldaa maze_inset
        inca
        cmpa #8
        bcc maze_door_inset
        inca
maze_door_inset:
        staa maze_inset
        adda #9
        staa maze_front_left
        ldaa #32
        suba maze_inset
        staa maze_front_right
        ldaa maze_inset
        inca
        staa maze_draw_row
        ldx #0x7c7c
        stx maze_front_edges
        ldx #maze_front_edges
        jsr maze_draw_posts_span
        jsr maze_draw_face_borders
        pula
        staa maze_inset
maze_front_door_done:
        rts

; An opening has a jamb at either end.
maze_post_glyph:
        cmpb #2
        beq maze_post_door
        tstb
        bne maze_start_wall
        tsta
        beq maze_no_post
maze_wall_post:
        ldaa #'|'
        rts
maze_start_wall:
        tsta
        bne maze_no_post
        tst maze_inset
        bne maze_wall_post
maze_no_post:
        clra
        rts
maze_post_door:
        ldaa #':'
        rts
maze_flank_left: .byte 0
maze_flank_right: .byte 0
maze_front_left: .byte 0
maze_front_right: .byte 0
maze_post_limit: .byte 0
maze_center_cell: .word 0

; Replace the left pane temporarily, leaving the maze and footer status visible.
maze_help_show:
        ldaa #1
        ldab #26
        jsr ansi_blank_left
        ldaa #2
        staa ansi_row
        ldx #maze_help_text
maze_help_row:
        ldaa ansi_row
        ldab #1
        jsr ansi_pos
maze_help_char:
        ldaa 0,x
        inx
        cmpa #4
        beq maze_help_footer
        cmpa #10
        beq maze_help_next
        jsr outch
        bra maze_help_char
maze_help_next:
        inc ansi_row
        bra maze_help_row
maze_help_footer:
        ldaa #25
        ldab #1
        jsr ansi_pos
        ldx #maze_help_return
        jsr emit_text
maze_help_wait:
        jsr 0xbf00
        rts
maze_help_text:
        .ascii "Maze help\n\n"
        .ascii "F / W   Move forward one square.\n"
        .ascii "L / A   Turn left.\n"
        .ascii "R / D   Turn right.\n"
        .ascii "K       Kick the door ahead.\n"
        .ascii "C       Enter camp.\n"
        .ascii "S       Refresh party status.\n"
        .ascii "I       Inspect for fallen adventurers.\n"
        .ascii "Q       Toggle quick plotting in light.\n"
        .ascii "T       Set the combat message delay.\n"
        .ascii "V       Switch view (^ you, D door)."
        .byte 4
maze_help_return: .ascii "Press any key to return"
        .byte 4
; Alternate view of the same visible cells, with the forward direction up.
; This tail fits above the spell overlay and is loaded with RUNNER.
        .org 0x529d
maze_map_render:
        ldaa maze_map_count
        staa maze_map_remaining
        ldaa #19
        staa maze_map_row
        ldx #maze_map_cells
maze_map_render_cell:
        ldaa maze_map_row
        ldab #56
        jsr ansi_pos
        ldaa 0,x
        bsr maze_map_wall_glyph
        bsr maze_map_floor
        ldaa #'.'
        cpx #maze_map_cells
        bne maze_map_render_center
        ldaa #'^'
maze_map_render_center:
        jsr outch
        bsr maze_map_floor
        ldaa 1,x
        bsr maze_map_wall_glyph
        dec maze_map_row
        ldaa maze_map_row
        ldab #56
        jsr ansi_pos
        ldaa 2,x
        beq maze_map_open_front
        bsr maze_map_front_half
        ldaa 2,x
        bsr maze_map_wall_glyph
        bsr maze_map_front_half
        bra maze_map_next_cell
maze_map_open_front:
        ldaa 0,x
        bsr maze_map_wall_glyph
        ldaa #' '
        ldab #7
maze_map_gap:
        jsr outch
        decb
        bne maze_map_gap
        ldaa 1,x
        bsr maze_map_wall_glyph
maze_map_next_cell:
        inx
        inx
        inx
        dec maze_map_row
        dec maze_map_remaining
        bne maze_map_render_cell
        rts
maze_map_floor:
        ldaa #'.'
        ldab #3
        bra maze_map_floor_char
maze_map_front_half:
        ldaa #'#'
        ldab #4
maze_map_floor_char:
        jsr outch
        decb
        bne maze_map_floor_char
        rts
maze_map_wall_glyph:
        tsta
        beq maze_map_no_wall
        cmpa #2
        beq maze_map_is_door
        ldaa #'#'
        jmp outch
maze_map_is_door:
        ldaa #'D'
        jmp outch
maze_map_no_wall:
        ldaa #' '
        jmp outch

; Each sloping wall column has a taller span and closer dots nearer the party.
maze_texture_sides:
        ldaa maze_inset
        adda #3
maze_texture_side_row:
        staa maze_draw_row
        ldx #maze_dot_edges
        jsr maze_edges
        ldaa maze_draw_row
        adda maze_inset
        adda #3
        tab
        addb maze_inset
        cmpb #20
        bcs maze_texture_side_row
        rts
maze_dot_edges: .ascii ".."
maze_overlay_end:
