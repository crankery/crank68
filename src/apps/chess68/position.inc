; Move application leaves side unchanged. The caller assigns an undo record
; before each trial and can inspect move_gain before making another move.
        .equ saved_from, 0
        .equ saved_to, 1
        .equ saved_piece, 2
        .equ saved_capture, 3
        .equ saved_capture_sq, 4
        .equ saved_ep, 5
        .equ saved_rights, 6
        .equ saved_rook_from, 7
        .equ saved_rook_to, 8
        .equ undo_size, 9

reset_position:
        ldx #board
        stx square_ptr
        stx reset_dest
        ldx #initial_board
reset_square:
        ldaa 0,x
        inx
        stx reset_source
        ldx reset_dest
        staa 0,x
        inx
        stx reset_dest
        ldx reset_source
        cpx #initial_board+120
        bne reset_square
        ldaa #e1
        staa white_king
        ldaa #e8
        staa black_king
        ldaa #15
        staa castle_rights
        clr en_passant
        clr side
        rts

; A=square. read_square returns X=&board[square], A=piece. B is preserved.
read_square:
        staa square_ptr+1
        ldx square_ptr
        ldaa 0,x
        rts

; A=from, B=to, promotion=type (queen for trials).
make_move:
        ldx undo
        staa saved_from,x
        stab saved_to,x
        stab move_to
        staa move_from
        clr saved_rook_from,x
        ldaa en_passant
        staa saved_ep,x
        clr en_passant
        ldaa castle_rights
        staa saved_rights,x
        clr move_gain
        ldaa move_from
        jsr read_square
        staa moving_piece
        clr 0,x
        ldaa 120,x
        anda castle_rights
        staa castle_rights
        ldaa move_to
        jsr read_square
        ldab 120,x
        andb castle_rights
        stab castle_rights
        staa taken_piece
        ldaa move_to
        staa taken_square
        ldab moving_piece
        stab 0,x
        andb #7
        cmpb #pawn
        beq make_pawn
        cmpb #king
        beq make_king
        jmp save_capture
make_king:

        ldaa move_to
        jsr set_king_square
        suba move_from
        cmpa #2
        beq castle_short_rook
        cmpa #-2
        beq castle_long_rook
        jmp save_capture
castle_long_rook:
        ldaa move_from
        deca
        ldab move_from
        subb #4
        bra move_rook
castle_short_rook:
        ldaa move_from
        inca
        ldab move_from
        addb #3
move_rook:
        ldx undo
        staa saved_rook_to,x
        stab saved_rook_from,x
        tba
        jsr read_square
        clr 0,x
        ldx undo
        ldaa saved_rook_to,x
        jsr read_square
        ldaa #rook
        oraa side
        staa 0,x
        bra save_capture

make_pawn:
        ldx undo
        ldaa move_to
        cmpa saved_ep,x
        bne pawn_double_step
        ldab #10
        tst side
        beq remove_ep_pawn
        negb
remove_ep_pawn:
        aba
        staa taken_square
        jsr read_square
        staa taken_piece
        clr 0,x
        bra save_capture
pawn_double_step:
        suba move_from
        cmpa #20
        beq new_ep_square
        cmpa #-20
        bne pawn_promote
new_ep_square:
        asra
        adda move_from
        staa en_passant
        bra save_capture
pawn_promote:
        ldaa move_to
        cmpa #a8+7
        bls promote_pawn
        cmpa #a1
        blo save_capture
promote_pawn:
        jsr read_square
        ldaa promotion
        oraa side
        staa 0,x
        ldaa promotion
        jsr piece_value
        suba #4
        staa move_gain

save_capture:
        ldx undo
        ldaa moving_piece
        staa saved_piece,x
        ldaa taken_piece
        staa saved_capture,x
        ldab taken_square
        stab saved_capture_sq,x
        jsr piece_value
        adda move_gain
        staa move_gain
        rts

unmake_move:
        ldx undo
        ldaa saved_ep,x
        staa en_passant
        ldaa saved_rights,x
        staa castle_rights
        ldaa saved_to,x
        jsr read_square
        clr 0,x
        ldx undo
        ldaa saved_capture_sq,x
        ldab saved_capture,x
        jsr read_square
        stab 0,x
        ldx undo
        ldab saved_piece,x
        ldaa saved_from,x
        jsr read_square
        stab 0,x
        andb #7
        cmpb #king
        bne unmake_done
        ldx undo
        ldaa saved_from,x
        jsr set_king_square
        ldaa saved_rook_from,x
        beq unmake_done
        jsr read_square
        ldaa #rook
        oraa side
        staa 0,x
        ldx undo
        ldaa saved_rook_to,x
        jsr read_square
        clr 0,x
unmake_done:
        rts

set_king_square:
        tst side
        bne set_black_king
        staa white_king
        rts
set_black_king:
        staa black_king
        rts

piece_value:
        anda #7
        ldx #values
value_index:
        tsta
        beq value_found
        inx
        deca
        bra value_index
value_found:
        ldaa 0,x
        rts
values:         .byte 0,4,12,12,20,36,0

side:           .byte 0
white_king:     .byte 0
black_king:     .byte 0
castle_rights:  .byte 0
en_passant:     .byte 0
promotion:      .byte 0
move_gain:      .byte 0
undo:           .word 0
root_undo:      .space undo_size
square_ptr:     .word 0
reset_source:   .word 0
reset_dest:     .word 0
move_from:      .byte 0
move_to:        .byte 0
moving_piece:   .byte 0
taken_piece:    .byte 0
taken_square:   .byte 0

initial_board:
        .space 20,offboard
        .byte offboard,12,10,11,13,14,11,10,12,offboard
        .byte offboard,9,9,9,9,9,9,9,9,offboard
        .rept 4
        .byte offboard,0,0,0,0,0,0,0,0,offboard
        .endr
        .byte offboard,1,1,1,1,1,1,1,1,offboard
        .byte offboard,4,2,3,5,6,3,2,4,offboard
        .space 20,offboard
