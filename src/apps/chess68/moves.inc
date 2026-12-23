; The 10x12 mailbox has a two-rank border for knight jumps. Board squares
; are 21..98 with an extra sentinel at either side of each playable rank.
; A move list contains from/to byte pairs, with a zero from byte at the end.
generate:
        clr gen_probe
        bra gen_begin

; With undo and promotion already set, ask whether any legal move exists.
; Stop after the first piece with a legal move, without storing a list.
probe_legal:
        ldaa #1
        staa gen_probe
        jsr gen_begin
        ldaa gen_probe
        deca
        rts

gen_begin:
        stx gen_tail
        ldaa #a8
        staa gen_from
gen_piece:
        ldaa gen_from
        jsr read_square
        cmpa #offboard
        beq gen_next
        tab
        andb #black
        cmpb side
        bne gen_next
        anda #7
        beq gen_next
        cmpa #pawn
        bne gen_nonpawn
        jmp gen_pawn
gen_nonpawn:
        cmpa #knight
        bne gen_diagonal
        ldx #knight_steps
        bra gen_directions
gen_diagonal:
        cmpa #bishop
        bne gen_orthogonal
        ldx #bishop_steps
        bra gen_directions
gen_orthogonal:
        cmpa #rook
        bne gen_queen_king
        ldx #rook_steps
        bra gen_directions
gen_queen_king:
        ldx #queen_steps
gen_directions:
        stx gen_vector
        staa gen_type
gen_direction:
        ldx gen_vector
        ldaa 0,x
        beq gen_next
        inx
        stx gen_vector
        staa gen_delta
        ldaa gen_from
gen_ray:
        adda gen_delta
        staa gen_to
        jsr read_square
        cmpa #offboard
        beq gen_direction
        tsta
        beq gen_empty
        anda #black
        cmpa side
        beq gen_direction
        jsr emit_move
        bra gen_direction
gen_empty:
        jsr emit_move
        ldaa gen_type
        cmpa #bishop
        blo gen_direction
        cmpa #king
        beq gen_direction
        ldaa gen_to
        bra gen_ray
gen_next:
        ldaa gen_probe
        cmpa #2
        beq gen_done
        inc gen_from
        ldaa gen_from
        cmpa #a1+8
        bhi gen_finish
        jmp gen_piece
gen_finish:
        jsr gen_castles
        tst gen_probe
        bne gen_done
        ldx gen_tail
        clr 0,x
gen_done:
        rts

gen_pawn:
        ldaa #10
        tst side
        bne pawn_step
        nega
pawn_step:
        staa gen_delta
        adda gen_from
        staa gen_to
        jsr read_square
        tsta
        bne pawn_captures
        jsr emit_move
        ldaa gen_from
        tst side
        beq white_double
        cmpa #a8+10
        blo pawn_captures
        cmpa #a8+17
        bls pawn_double
        bra pawn_captures
white_double:
        cmpa #a1-10
        blo pawn_captures
        cmpa #a1-3
        bhi pawn_captures
pawn_double:
        ldaa gen_to
        adda gen_delta
        staa gen_to
        jsr read_square
        tsta
        bne pawn_captures
        jsr emit_move
pawn_captures:
        ldaa gen_from
        adda gen_delta
        deca
        staa gen_to
        jsr pawn_capture
        inc gen_to
        inc gen_to
        jsr pawn_capture
        jmp gen_next
pawn_capture:
        ldaa gen_to
        cmpa en_passant
        beq emit_move
        jsr read_square
        tsta
        beq emit_done
        cmpa #offboard
        beq emit_done
        anda #black
        cmpa side
        beq emit_done
emit_move:
        ldaa gen_probe
        bne probe_move
        ldx gen_tail
        ldaa gen_from
        staa 0,x
        ldaa gen_to
        staa 1,x
        inx
        inx
        stx gen_tail
emit_done:
        rts

probe_move:
        cmpa #2
        beq emit_done
        ldaa gen_from
        ldab gen_to
        jsr make_move
        jsr in_check
        psha
        jsr unmake_move
        pula
        tsta
        bne emit_done
        inc gen_probe
        rts

gen_castles:
        ldaa castle_rights
        ldab #e1
        tst side
        beq castle_side
        lsra
        lsra
        ldab #e8
castle_side:
        anda #3
        beq castle_done
        staa gen_castle
        stab gen_from
        jsr in_check
        tsta
        bne castle_done
        ldaa gen_castle
        bita #1
        beq long_castle
        ldaa gen_from
        jsr read_square
        tst 1,x
        bne long_castle
        tst 2,x
        bne long_castle
        ldaa gen_from
        inca
        jsr attacked
        tsta
        bne long_castle
        ldaa gen_from
        adda #2
        staa gen_to
        jsr emit_move
long_castle:
        ldaa gen_castle
        bita #2
        beq castle_done
        ldaa gen_from
        suba #3
        jsr read_square
        tsta
        bne castle_done
        tst 1,x
        bne castle_done
        tst 2,x
        bne castle_done
        ldaa gen_from
        deca
        jsr attacked
        tsta
        bne castle_done
        ldaa gen_from
        suba #2
        staa gen_to
        jmp emit_move
castle_done:
        rts

; A is the king's square or a castling transit square. Return A=1 if the
; other side attacks it. Pinned enemy pieces still count as attackers.
in_check:
        ldaa white_king
        tst side
        beq attacked
        ldaa black_king
attacked:
        staa attack_square
        ldab side
        eorb #black
        stab attack_color
        ldab #-10
        tst side
        beq attack_pawns
        ldab #10
attack_pawns:
        aba
        deca
        staa attack_ray
        jsr read_square
        ldab attack_color
        orab #pawn
        cba
        beq attack_yes
        ldaa attack_ray
        adda #2
        jsr read_square
        cba
        beq attack_yes

        ldx #knight_steps
        stx attack_vector
        ldab attack_color
        orab #knight
attack_knight:
        ldx attack_vector
        ldaa 0,x
        beq attack_sliders
        inx
        stx attack_vector
        adda attack_square
        jsr read_square
        cba
        bne attack_knight
attack_yes:
        ldaa #1
        rts

attack_sliders:
        ldx #slider_steps
        stx attack_vector
attack_direction:
        ldx attack_vector
        ldaa 0,x
        beq attack_no
        staa attack_delta
        ldab 1,x
        orab attack_color
        stab attack_slider
        inx
        inx
        stx attack_vector
        ldaa attack_square
        adda attack_delta
        staa attack_ray
        jsr read_square
        ldab attack_color
        orab #king
        cba
        beq attack_yes
        bra attack_piece
attack_next:
        ldaa attack_ray
        adda attack_delta
        staa attack_ray
        jsr read_square
attack_piece:
        tsta
        beq attack_next
        cmpa attack_slider
        beq attack_yes
        ldab attack_color
        orab #queen
        cba
        beq attack_yes
        bra attack_direction
attack_no:
        clra
        rts

knight_steps:   .byte -21,-19,-12,-8,8,12,19,21,0
queen_steps:    .byte -10,10,-1,1,-11,-9,9,11,0
bishop_steps:   .byte -11,-9,9,11,0
rook_steps:     .byte -10,10,-1,1,0
slider_steps:   .byte -10,rook,10,rook,-1,rook,1,rook
                .byte -11,bishop,-9,bishop,9,bishop,11,bishop,0

gen_tail:       .word 0
gen_probe:      .byte 0
gen_vector:     .word 0
gen_from:       .byte 0
gen_to:         .byte 0
gen_type:       .byte 0
gen_delta:      .byte 0
gen_castle:     .byte 0
attack_vector:  .word 0
attack_square:  .byte 0
attack_color:   .byte 0
attack_slider:  .byte 0
attack_ray:     .byte 0
attack_delta:   .byte 0
