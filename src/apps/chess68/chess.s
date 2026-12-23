; CHESS68 for C68 FLEX. Coordinate notation, the player at the near edge.
        .equ outch, 0xad0f
        .equ warms, 0xad03
        .equ getc, 0xbf00

        .equ pawn, 1
        .equ knight, 2
        .equ bishop, 3
        .equ rook, 4
        .equ queen, 5
        .equ king, 6
        .equ black, 8
        .equ offboard, 255
        .equ a8, 21
        .equ e8, 25
        .equ a1, 91
        .equ e1, 95

        .org 0x0300
start:
        clr player_side
        ldaa #2
        staa search_mode
        ldx #screen_enter
        jsr print
new_game:
        jsr reset_position
        clr game_over
        jsr draw_screen
        tst player_side
        beq player_turn
        jmp computer_turn
player_turn:
        ldx #root_moves
        jsr generate
        jsr find_legal
        tsta
        beq end_game
        jsr in_check
        tsta
        beq player_ready
        ldx #check_text
        bra player_status
player_ready:
        ldx #empty_text
player_status:
        jsr show_status
        bra prompt
end_game:
        jsr in_check
        ldx #stalemate_text
        tsta
        beq show_result
        ldx #black_wins
        tst side
        beq show_result
        ldx #white_wins
show_result:
        jsr show_status
        inc game_over
prompt:
        ldx #white_prompt
        tst player_side
        beq check_game_over
        ldx #black_prompt
check_game_over:
        tst game_over
        beq read_command
        ldx #end_prompt
read_command:
        jsr show_prompt
        jsr read_line
        jsr clear_prompt
        ldaa input_length
        cmpa #1
        bne try_move
        ldaa input
        cmpa #'q'
        bne try_new
        ldx #screen_leave
        jsr print
        jmp warms
try_new:
        cmpa #'n'
        beq restart_game
        cmpa #'f'
        bne try_level
        ldaa player_side
        eora #black
        staa player_side
restart_game:
        jmp new_game
try_level:
        cmpa #'l'
        bne try_depth
        ldaa #little_brother
        bra set_level
try_depth:
        suba #'0'
        cmpa #2
        blo try_move
        cmpa #4
        bhi try_move
set_level:
        staa search_mode
        jsr show_level
        jmp prompt
try_move:
        tst game_over
        bne prompt
        jsr parse_move
        tsta
        bne legal_input
        ldx #syntax_text
        bra input_error
legal_input:
        jsr play_player
        tsta
        bne player_committed
        ldx #illegal_text
input_error:
        jsr show_status
        bra prompt

player_committed:
        jsr update_move
computer_turn:
        ldx #white_thinking
        tst side
        beq show_thinking
        ldx #black_thinking
show_thinking:
        jsr show_status
        jsr choose_move
        tsta
        bne computer_committed
        jmp end_game
computer_committed:
        jsr update_move
        jsr show_node_count
        jmp player_turn

; Enter coordinates in lower or upper case. Buffer length saturates so
; overlong input cannot accidentally be accepted as a valid first move.
read_line:
        clr input_length
        clr input_overflow
read_key:
        jsr getc
        cmpa #13
        beq line_done
        cmpa #10
        bne check_backspace
        tst input_length
        beq read_key
line_done:
        rts
check_backspace:
        cmpa #8
        beq erase_key
        cmpa #127
        beq erase_key
        cmpa #' '
        blo read_key
        cmpa #'~'
        bhi read_key
        tst input_overflow
        bne extra_key
        ldab input_length
        cmpb #5
        beq extra_key
        jsr outch
        cmpa #'A'
        blo store_key
        cmpa #'Z'
        bhi store_key
        adda #32
store_key:
        ldx #input
advance_key:
        tstb
        beq save_key
        inx
        decb
        bra advance_key
save_key:
        staa 0,x
        inc input_length
        bra read_key
extra_key:
        inc input_overflow
        bne read_key
        dec input_overflow
        bra read_key
erase_key:
        tst input_overflow
        beq erase_buffer
        dec input_overflow
        bra read_key
erase_buffer:
        tst input_length
        beq read_key
        dec input_length
echo_erase:
        ldx #erase_text
        jsr print
        bra read_key

parse_move:
        tst input_overflow
        bne parse_failed
        ldaa input_length
        cmpa #4
        beq read_squares
        cmpa #5
        bne parse_failed
read_squares:
        ldx #input
        jsr parse_square
        tsta
        beq parse_failed
        staa requested_from
        ldx #input+2
        jsr parse_square
        tsta
        beq parse_failed
        staa requested_to
        clr requested_promo
        ldaa input_length
        cmpa #4
        beq parse_ok
        ldx #promo_letters
        ldab #knight
        ldaa input+4
parse_promo:
        cmpa 0,x
        beq save_promo
        inx
        incb
        cmpb #queen
        bls parse_promo
parse_failed:
        clra
        rts
save_promo:
        stab requested_promo
parse_ok:
        ldaa #1
        rts

parse_square:
        ldaa 0,x
        suba #'a'
        cmpa #7
        bhi parse_failed
        ldab #'8'
        subb 1,x
        cmpb #7
        bhi parse_failed
        adda #a8
parse_rank:
        tstb
        beq parsed_square
        adda #10
        decb
        bra parse_rank
parsed_square:
        rts

print_square:
        ldab #'8'
        suba #a8
square_rank:
        cmpa #10
        blo square_file
        suba #10
        decb
        bra square_rank
square_file:
        pshb
        adda #'a'
        jsr outch
        pula
        jmp outch

print:
        ldaa 0,x
        beq print_done
        jsr outch
        inx
        bra print
print_done:
        rts

check_text:     .ascii "Check.",0
white_prompt:   .ascii "White > ",0
black_prompt:   .ascii "Black > ",0
end_prompt:     .ascii "Game over > ",0
syntax_text:    .ascii "Enter a move like e2e4.",0
illegal_text:   .ascii "Illegal move.",0
white_thinking: .ascii "White is thinking...",0
black_thinking: .ascii "Black is thinking...",0
black_wins:     .ascii "Checkmate. Black wins.",0
white_wins:     .ascii "Checkmate. White wins.",0
stalemate_text: .ascii "Stalemate.",0
promo_letters:  .ascii "nbrq"

game_over:       .byte 0
player_side:     .byte 0
input_length:    .byte 0
input_overflow:  .byte 0
input:           .space 5

        .include "screen.inc"
        .include "moves.inc"
        .include "position.inc"
        .include "opponent.inc"

        .balign 256
board:          .space 120
; Indexed through the board pointer. Bits are WK, WQ, BK and BQ.
; Visiting a rook's home square clears that right, including a capture.
        .space 21,15
        .byte 7,15,15,15,3,15,15,11
        .space 62,15
        .byte 13,15,15,15,12,15,15,14
        .space 21,15
