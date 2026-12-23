; Search keeps one move list and undo record per ply. At the horizon
; it probes for a legal move so it can recognize mate and stalemate.
        .equ move_list_size, 2*16*27+1
        .equ search_floor, -127
        .equ search_ceiling, 127
        .equ mate_score, 120
        .equ little_brother, 1
        .equ console_ticks, 0xbff9
        .equ node_count_bytes, 6

        .equ node_alpha, 0
        .equ node_beta, 1
        .equ node_eval, 2
        .equ node_best, 3
        .equ node_cursor, 4
        .equ node_list, 6
        .equ node_undo, 8
        .equ node_parent, 10
        .equ node_child, 12

root_moves:       .space move_list_size
child_moves:      .space 3*move_list_size
child_undos:      .space 4*undo_size
first_node:       .byte 0,0,0,0
                  .word 0,child_moves,child_undos,0,second_node
second_node:      .byte 0,0,0,0
                  .word 0,child_moves+move_list_size,child_undos+undo_size,first_node,third_node
third_node:       .byte 0,0,0,0
                  .word 0,child_moves+2*move_list_size,child_undos+2*undo_size,second_node,fourth_node
fourth_node:      .byte 0,0,0,0
                  .word 0,0,child_undos+3*undo_size,third_node,0

root_cursor:      .word 0
requested_from:   .byte 0
requested_to:     .byte 0
requested_promo:  .byte 0
search_mode:      .byte 2
search_depth:     .byte 0
search_left:      .byte 0
search_node_ptr:  .word 0
search_nodes:     .space node_count_bytes
next_eval:        .byte 0
best_from:        .byte 0
best_to:          .byte 0
best_score:       .byte 0
alternate_from:   .byte 0
alternate_to:     .byte 0
alternate_score:  .byte 0
candidate_from:   .byte 0
candidate_to:     .byte 0
candidate_score:  .byte 0
center_to:        .byte 0
random_state:     .byte 0xa7

; Find any legal move in root_moves without changing the position.
find_legal:
        ldx #root_moves
        stx root_cursor
find_next:
        jsr next_root
        tsta
        beq find_done
        jsr make_root
        jsr in_check
        psha
        jsr unmake_move
        pula
        tsta
        bne find_next
        ldaa #1
find_done:
        rts

; Play the requested move if it is generated and leaves the king safe.
play_player:
        ldx #root_moves
        stx root_cursor
player_next:
        jsr next_root
        tsta
        beq player_bad
        cmpa requested_from
        bne player_next
        cmpb requested_to
        bne player_next
        jsr make_root
        ldaa requested_promo
        beq player_check
        ldx #root_undo
        ldaa saved_piece,x
        anda #7
        cmpa #pawn
        bne player_undo
        ldaa requested_to
        jsr read_square
        anda #7
        cmpa #queen          ; The trial move automatically queens a pawn.
        bne player_undo
        ldaa requested_promo
        oraa side
        staa 0,x
player_check:
        jsr in_check
        tsta
        bne player_undo
        jsr swap_side
        ldaa #1
        rts
player_undo:
        jsr unmake_move
player_bad:
        clra
        rts

next_root:
        ldx root_cursor
        ldaa 0,x
        ldab 1,x
        inx
        inx
        stx root_cursor
        rts
make_root:
        ldx #root_undo
        stx undo
        ; Promotion is a byte. Preserve the source and destination.
        psha
        ldaa #queen
        staa promotion
        pula
        jmp make_move

choose_move:
        ; Count the root and each legal position entered by the search.
        ldx #search_nodes
        clra
clear_node_count:
        staa 0,x
        inx
        cpx #search_nodes+node_count_bytes
        bne clear_node_count
        inc search_nodes
        clr best_from
        clr alternate_from
        ldaa #search_floor
        staa best_score
        staa alternate_score
        ldaa search_mode
        cmpa #little_brother
        bne set_search_depth
        ldaa #2
set_search_depth:
        staa search_depth
        ldx #root_moves
        jsr generate
        ldx #root_moves
        stx root_cursor
search_next:
        jsr next_root
        tsta
        beq search_done
        staa candidate_from
        stab candidate_to
        jsr make_root
        jsr in_check
        tsta
        bne reject_root

        ; Half-value material keeps even four promotions/captures in range.
        ; The root alone adds a small bonus for moving toward the center.
        ldaa candidate_to
        jsr centrality
        staa center_to
        ldaa candidate_from
        jsr centrality
        nega
        adda center_to
        ldab move_gain
        lsrb
        aba
        nega
        staa first_node+node_eval
        ldaa #search_floor
        staa first_node+node_alpha
        ldaa #search_ceiling
        ldab search_mode
        cmpb #little_brother
        beq root_window
        ldaa best_score
        nega
root_window:
        staa first_node+node_beta
        ldaa search_depth
        deca
        staa search_left
        ldx #first_node
        stx search_node_ptr
        jsr swap_side
        jsr search_node
        jsr swap_side
        nega
        jsr rank_candidate
reject_root:
        ldx #root_undo
        stx undo
        jsr unmake_move
        jmp search_next
search_done:
        ldaa best_from
        beq search_empty
        jsr choose_alternate
        ldaa best_from
        ldab best_to
        jsr make_root
        jsr swap_side
        ldaa #1
search_empty:
        rts

rank_candidate:
        cmpa best_score
        ble rank_lower
        ldab best_score
        stab alternate_score
        ldab best_from
        stab alternate_from
        ldab best_to
        stab alternate_to
        staa best_score
        ldaa candidate_from
        staa best_from
        ldaa candidate_to
        staa best_to
        rts
rank_lower:
        beq rank_done
        cmpa alternate_score
        ble rank_done
        staa alternate_score
        ldaa candidate_from
        staa alternate_from
        ldaa candidate_to
        staa alternate_to
rank_done:
        rts

choose_alternate:
        ldaa search_mode
        cmpa #little_brother
        bne rank_done
        tst alternate_from
        beq rank_done
        ; Mix FLEX's console wait counter with an advancing LFSR.
        ldaa random_state
        lsra
        bcc mix_ticks
        eora #0xb8
mix_ticks:
        staa random_state
        eora console_ticks
        anda #3
        bne rank_done
        ldaa alternate_from
        staa best_from
        ldaa alternate_to
        staa best_to
        rts

; Scores and windows are signed bytes from the side-to-move's perspective.
; Each child negates its accumulated material score and the parent's window.
search_node:
        ; The count is packed decimal, least significant byte first.
        ldaa search_nodes
        adda #1
        daa
        staa search_nodes
        bcc node_counted
        ldx #search_nodes+1
node_count_carry:
        ldaa 0,x
        adda #1
        daa
        staa 0,x
        inx
        bcs node_count_carry
node_counted:
        tst search_left
        bne expand_node
        ldx search_node_ptr
        ldx node_undo,x
        stx undo
        jsr probe_legal
        tsta
        bne horizon_legal
        jmp node_terminal
horizon_legal:
        ldx search_node_ptr
        ldaa node_eval,x
        rts
expand_node:
        ldx search_node_ptr
        ldaa #search_floor
        staa node_best,x
        ldx node_list,x
        jsr generate
        ldx search_node_ptr
        ldaa node_list,x
        ldab node_list+1,x
        staa node_cursor,x
        stab node_cursor+1,x
node_next:
        ldx search_node_ptr
        ldx node_cursor,x
        ldaa 0,x
        bne node_trial
        jmp node_exhausted
node_trial:
        ldx search_node_ptr
        ldaa node_cursor+1,x
        adda #2
        staa node_cursor+1,x
        bcc node_cursor_ready
        inc node_cursor,x
node_cursor_ready:
        ldx node_undo,x
        stx undo
        ldx search_node_ptr
        ldx node_cursor,x
        dex
        dex
        ldaa 0,x
        ldab 1,x
        jsr make_move
        jsr in_check
        tsta
        bne discard_trial

        ldx search_node_ptr
        ldaa move_gain
        lsra
        adda node_eval,x
        nega
        staa next_eval
        ldaa node_beta,x
        nega
        ldab node_alpha,x
        negb
        ldx node_child,x
        stx search_node_ptr
        staa node_alpha,x
        stab node_beta,x
        ldaa next_eval
        staa node_eval,x
        dec search_left
        jsr swap_side
        jsr search_node
        jsr swap_side
        nega
        inc search_left
        ldx search_node_ptr
        ldx node_parent,x
        stx search_node_ptr
        ldx node_undo,x
        stx undo
        psha
        jsr unmake_move
        pula

        ldx search_node_ptr
        cmpa node_best,x
        ble node_continue
        staa node_best,x
        cmpa node_beta,x
        bge node_return
        cmpa node_alpha,x
        ble node_continue
        staa node_alpha,x
node_continue:
        jmp node_next
discard_trial:
        jsr unmake_move
        jmp node_next
node_return:
        rts
node_exhausted:
        ldx search_node_ptr
        ldaa node_best,x
        cmpa #search_floor
        bne node_return
node_terminal:
        jsr in_check
        tsta
        beq node_draw
        ; A shorter mate scores higher for the winner, lower for the loser.
        ldaa #-mate_score
        adda search_depth
        suba search_left
        rts
node_draw:
        clra
        rts

; Keep A intact so the search can switch back with the reply score in A.
swap_side:
        ldab side
        eorb #black
        stab side
        rts

; A small center bonus derived from the distance to the nearest edges.
centrality:
        suba #a8
        clrb
center_rank:
        cmpa #10
        blo center_edges
        suba #10
        incb
        bra center_rank
center_edges:
        cmpa #4
        blo center_file
        nega
        adda #7
center_file:
        cmpb #4
        blo center_sum
        negb
        addb #7
center_sum:
        aba
        lsra
        lsra
        rts
