; ANSI display, using ASCII card faces and board holes.
draw_layout:
        ldx #layout
        jmp print

show_cut:
        ldx #cut_line
        jsr print
        ldaa first_cut
        jsr draw_card
        ldx #cut_cpu
        jsr print
        ldaa second_cut
        jsr draw_card
        ldx #cut_hint
        jmp print

draw_scores:
        ldx #score_line
        jsr print
        ldaa #human
        jsr draw_score_name
        ldx #score_gap
        jsr print
        ldaa #cpu
        jsr draw_score_name
        ldx #board_lines
        jsr print
        clr peg_lane
        jsr draw_player_pegs
        ldaa #cpu
        staa peg_lane
draw_player_pegs:
        ldab peg_lane
        ldx #hscore
        jsr index_b
        ldaa 1,x
        ldab #'o'
        jsr draw_board_peg
        ldab peg_lane
        ldx #hscore
        jsr index_b
        ldaa 0,x
        ldab #'@'
draw_board_peg:
        stab peg_glyph
        tst peg_lane
        beq peg_human_color
        ldx #cpu_color
        bra peg_pick_color
peg_human_color:
        ldx #human_color
peg_pick_color:
        psha
        jsr print
        pula
        cmpa #121
        beq peg_finish
        tsta
        beq peg_start
        cmpa #60
        bls peg_first_lap
        suba #60
peg_first_lap:
        cmpa #30
        bhi peg_return
        deca
        asla
        adda #13
        staa screen_col
        ldaa #5
        tst peg_lane
        beq peg_position
        inca
        bra peg_position
peg_return:
        staa screen_col
        ldaa #60
        suba screen_col
        asla
        adda #13
        staa screen_col
        bra peg_return_row
peg_finish:
        ldaa #9
        staa screen_col
peg_return_row:
        ldaa #9
        tst peg_lane
        beq peg_position
        deca
        bra peg_position
peg_start:
        ldaa #9
        staa screen_col
        ldaa peg_glyph
        cmpa #'o'
        bne peg_start_row
        ldab peg_lane
        ldx #hscore
        jsr index_b
        tst 0,x
        bne peg_start_row
        ldaa #7
        staa screen_col
peg_start_row:
        ldaa #5
        tst peg_lane
        beq peg_position
        inca
peg_position:
        staa screen_row
        jsr cursor
        ldaa peg_glyph
        jsr outch
        ldx #normal
        jmp print

draw_score_name:
        staa score_side
        tsta
        bne draw_cpu_score
        ldx #human_name
        bra draw_score_prefix
draw_cpu_score:
        ldx #cpu_name
draw_score_prefix:
        jsr print
        ldx #hscore
        ldab score_side
        jsr index_b
        ldaa 0,x
        staa score_number
        jsr decimal
        ldx #lap_prefix
        jsr print
        ldaa #'1'
        ldab score_number
        cmpb #60
        bls lap_text_end
        inca
lap_text_end:
        jsr outch
        ldx #lap_suffix
        jmp print

show_discard:
        jsr draw_scores
        jsr draw_table
        ldx #your_line
        jsr print
        ldx #human_six
        stx render_next
        ldaa #6
        staa render_left
        ldaa selected
        staa render_selection
        jsr draw_numbered_hand
        ldx #hidden_line
        jsr print
        ldaa #6
        jsr draw_backs
        ldx #discard_prompt
        jmp set_prompt

show_pegging:
        jsr draw_table
        ldx #your_line
        jsr print
        ldx #peg_live
        stx render_next
        ldaa #4
        staa render_left
        clr render_selection
        jsr draw_numbered_hand
        ldx #hidden_line
        jsr print
        ldx #peg_live+4
        clr render_left
count_backs:
        tst 0,x
        beq count_back_next
        inc render_left
count_back_next:
        inx
        cpx #peg_live+8
        bne count_backs
        ldaa render_left
        jsr draw_backs
        ldx #your_event_line
        jsr print
        ldx #peg_message
        jsr draw_event
        ldx #cpu_event_line
        jsr print
        ldx #peg_message+8
        jmp draw_event

draw_table:
        ldx #table_line
        jsr print
        ldx #you_text
        tst dealer
        beq table_dealer
        ldx #cpu_text
table_dealer:
        jsr print
        ldx #starter_label
        jsr print
        ldaa starter
        beq table_no_starter
        jsr draw_card
        ldx #count_label
        jsr print
        ldaa peg_count
        jmp decimal
table_no_starter:
        ldx #card_back
        jmp print

draw_numbered_hand:
        ldaa #'1'
        staa render_key
numbered_card:
        ldaa render_key
        jsr outch
        ldaa #':'
        jsr outch
        lsr render_selection
        bcc unselected_card
        ldx #reverse
        jsr print
unselected_card:
        ldx render_next
        ldaa 0,x
        inx
        stx render_next
        jsr draw_card
        ldx #normal
        jsr print
        ldaa #' '
        jsr outch
        inc render_key
        dec render_left
        bne numbered_card
        rts

draw_backs:
        staa render_left
        beq backs_done
backs_loop:
        ldx #card_back
        jsr print
        dec render_left
        bne backs_loop
backs_done:
        rts

draw_card:
        staa render_card
        beq empty_card
        ldaa #'['
        jsr outch
        ldab render_card
        lsrb
        lsrb
        lsrb
        lsrb
        ldx #suit_text
        jsr index_b
        ldaa 0,x
        staa render_suit
        cmpb #0
        beq black_suit
        cmpb #3
        beq black_suit
        ldx #red_suit
        bra card_color
black_suit:
        ldx #bright_suit
card_color:
        jsr print
        ldab render_card
        andb #15
        ldx #rank_text
        jsr index_b
        ldaa 0,x
        jsr outch
        ldaa render_suit
        jsr outch
        ldx #foreground
        jsr print
        ldaa #']'
        jmp outch
empty_card:
        ldx #empty_face
        jmp print

; Retain one event per side so the player's last move remains visible
; after the computer responds.
clear_events:
        clr 0,x
        clr 8,x
        ldx #event_clear
        jmp print
record_play:
        ldab live_player
        aslb
        ldx #peg_message
        jsr index_b
        ldaa live_card
        staa 0,x
        ldaa peg_play_count
        staa 1,x
        ldaa peg_points
        staa 2,x
        ldaa peg_end
        staa 3,x
        ldaa peg_pass
        staa 4,x
        rts

draw_event:
        ldaa 0,x
        beq event_done
        stx event_pointer
        jsr draw_card
        ldx #event_count
        jsr print
        ldx event_pointer
        ldaa 1,x
        jsr decimal
        ldx event_pointer
        tst 2,x
        beq event_end
        ldx #event_points
        jsr print
        ldx event_pointer
        ldaa 2,x
        jsr decimal
event_end:
        ldx event_pointer
        ldaa 3,x
        cmpa #2
        beq event_31
        tst 3,x
        bne event_last
        ldaa 4,x
        beq event_done
        cmpa #1
        beq event_you_go
        ldx #cpu_go_text
        jmp print
event_you_go:
        ldx #your_go_text
        jmp print
event_31:
        ldx #thirty_one_text
        jmp print
event_last:
        ldx #last_card_text
        jmp print
event_done:
        rts

show_counting:
        ldx #show_line
        jsr print
        ldx show_name
        jsr print
        tst show_player
        bne show_cpu_name
        ldx #you_text
        bra show_owner
show_cpu_name:
        ldx #cpu_text
show_owner:
        jsr print
        ldx #show_separator
        jsr print
        ldx #score_cards
        stx render_next
show_faces:
        ldx render_next
        ldaa 0,x
        jsr draw_card
        ldaa #' '
        jsr outch
        ldx render_next
        inx
        stx render_next
        cpx #score_cards+4
        bne show_faces
        ldx #show_plus
        jsr print
        ldaa starter
        jsr draw_card
        ldx #breakdown_line
        jsr print
        ldaa show_points
        jsr decimal
        ldx #points_text
        jsr print
        ldaa score_flush
        beq count_nobs
        ldx #flush_text
        jsr print
        ldaa score_flush
        jsr decimal
count_nobs:
        tst score_nobs
        beq count_continue
        ldx #nobs_text
        jsr print
count_continue:
        ldx #count_prompt
        jmp set_prompt

set_prompt:
        stx prompt_pointer
        ldx #prompt_line
        jsr print
        ldx prompt_pointer
        jmp print

cursor:
        ldx #csi
        jsr print
        ldaa screen_row
        jsr decimal
        ldaa #59
        jsr outch
        ldaa screen_col
        jsr decimal
        ldaa #'H'
        jmp outch

; A is an unsigned byte. Keep printing independent of FLEX's number format.
decimal:
        clr decimal_tens
        cmpa #100
        blo decimal_collect
        suba #100
        psha
        ldaa #'1'
        jsr outch
        pula
        inc decimal_tens
decimal_collect:
        ldab #'0'
decimal_loop:
        cmpa #10
        blo decimal_emit
        suba #10
        incb
        bra decimal_loop
decimal_emit:
        psha
        cmpb #'0'
        bne decimal_digit
        tst decimal_tens
        beq decimal_ones
decimal_digit:
        tba
        jsr outch
decimal_ones:
        pula
        adda #'0'
        jmp outch

print:
        ldaa 0,x
        beq print_done
        jsr outch
        inx
        bra print
print_done:
        rts

screen_enter:      .byte 27
                   .ascii "[?25l"
                   .byte 27
                   .ascii "[2J"
                   .byte 27
                   .ascii "[H"
                   .byte 0
screen_leave:      .byte 27
                   .ascii "[0m"
                   .byte 27
                   .ascii "[?25h"
                   .byte 27
                   .ascii "[25;1H"
                   .byte 13,10,0
csi:               .byte 27,'[',0
normal:            .byte 27
                   .asciz "[0m"
reverse:           .byte 27
                   .asciz "[7m"
foreground:        .byte 27
                   .asciz "[39m"
red_suit:          .byte 27
                   .asciz "[91m"
bright_suit:       .byte 27
                   .asciz "[97m"
human_color:       .byte 27
                   .asciz "[96m"
cpu_color:         .byte 27
                   .asciz "[93m"
layout:            .byte 27
                   .ascii "[2J"
                   .byte 27
                   .ascii "[H"
                   .byte 27
                   .ascii "[1;36m  C R I B B A G E"
                   .byte 27
                   .ascii "[0m"
                   .ascii "                                      FIRST TO 121"
                   .byte 27
                   .ascii "[4;9HSTART   1 / 61   ------------------------------>          30 / 90"
                   .byte 27
                   .ascii "[7;73H| |"
                   .byte 27
                   .ascii "[10;9HFINISH  60 / 120  <-----------------------------          31 / 91"
                   .byte 27
                   .ascii "[11;3H------------------------------------------------------------------------"
                   .byte 27
                   .ascii "[24;3HQ  Quit to FLEX"
                   .byte 27
                   .asciz "[24;48H@ Current peg    o Previous peg"
board_lines:
                   .byte 27
                   .ascii "[5;3HYou . .   "
                   .ascii ". . . . : . . . . : . . . . : . . . . : . . . . : . . . . :---+"
                   .byte 27
                   .ascii "[6;3HCPU . .   "
                   .ascii ". . . . : . . . . : . . . . : . . . . : . . . . : . . . . :-+ |"
                   .byte 27
                   .ascii "[8;3HCPU   .   "
                   .ascii ": . . . . : . . . . : . . . . : . . . . : . . . . : . . . .-+ |"
                   .byte 27
                   .ascii "[9;3HYou   .   "
                   .asciz ": . . . . : . . . . : . . . . : . . . . : . . . . : . . . .---+"
score_line:        .byte 27
                   .ascii "[3;3H"
                   .byte 27
                   .asciz "[K"
table_line:        .byte 27
                   .ascii "[12;3H"
                   .byte 27
                   .asciz "[KDealer "
your_line:         .byte 27
                   .ascii "[14;3H"
                   .byte 27
                   .asciz "[KYou       "
hidden_line:       .byte 27
                   .ascii "[15;3H"
                   .byte 27
                   .asciz "[KComputer  "
your_event_line:   .byte 27
                   .ascii "[17;3H"
                   .byte 27
                   .asciz "[KYou       "
cpu_event_line:    .byte 27
                   .ascii "[18;3H"
                   .byte 27
                   .asciz "[KComputer  "
event_clear:       .byte 27
                   .ascii "[17;1H"
                   .byte 27
                   .ascii "[K"
                   .byte 27
                   .ascii "[18;1H"
                   .byte 27
                   .ascii "[K"
                   .byte 27
                   .ascii "[20;1H"
                   .byte 27
                   .ascii "[K"
                   .byte 27
                   .ascii "[21;1H"
                   .byte 27
                   .asciz "[K"
show_line:         .byte 27
                   .ascii "[20;3H"
                   .byte 27
                   .asciz "[K"
breakdown_line:    .byte 27
                   .ascii "[21;3H"
                   .byte 27
                   .asciz "[K"
prompt_line:       .byte 27
                   .ascii "[23;3H"
                   .byte 27
                   .asciz "[K"
cut_prompt:        .asciz "CRIBBAGE   Enter / Space to cut for first deal.  Low card deals.  Q quits."
cut_line:          .byte 27
                   .ascii "[3;1H"
                   .byte 27
                   .asciz "[KYour cut "
cut_cpu:           .asciz "    Computer cut "
cut_hint:          .asciz "    Enter / Space to continue (ties cut again)"
score_gap:         .asciz "          "
human_name:        .byte 27
                   .asciz "[96mYou "
cpu_name:          .byte 27
                   .asciz "[93mComputer "
lap_prefix:        .asciz " (lap "
lap_suffix:        .byte ')',27
                   .asciz "[0m"
you_text:          .asciz "You"
cpu_text:          .asciz "Computer"
starter_label:     .asciz "       Starter "
count_label:       .asciz "       Count "
rank_text:         .ascii " A23456789TJQK"
suit_text:         .ascii "CDHS"
card_back:         .asciz "[..] "
empty_face:        .asciz " -- "
event_count:       .asciz "  count "
event_points:      .asciz "  +"
your_go_text:      .asciz "   You: go"
cpu_go_text:       .asciz "   Computer: go"
thirty_one_text:   .asciz "   Thirty-one"
last_card_text:    .asciz "   One for last"
show_plus:         .asciz "+ "
show_separator:    .asciz "    "
pone_text:         .asciz "Pone hand    "
dealer_hand_text:  .asciz "Dealer hand  "
crib_text:         .asciz "Crib         "
points_text:       .asciz " points"
flush_text:        .asciz "   flush "
nobs_text:         .asciz "   nobs 1"
discard_prompt:    .asciz "1-6 Mark two discards   Enter Confirm"
discard_thinking:  .asciz "Computer is choosing discards..."
starter_prompt:    .asciz "Enter / Space to cut the starter"
heels_message:     .asciz "His heels: dealer scores 2   Enter / Space to play"
peg_prompt:        .asciz "1-4 Play a card"
bad_play:          .asciz "Choose a remaining card that keeps the count at 31 or below."
peg_thinking:      .asciz "Computer is looking ahead..."
computer_continue: .asciz "Enter / Space for the computer's next play"
count_prompt:      .asciz "Enter / Space to continue"
human_win_text:    .asciz "You win!   N New game   Q Quit"
cpu_win_text:      .asciz "Computer wins.   N New game   Q Quit"

peg_message:       .space 16
peg_lane:          .byte 0
peg_glyph:         .byte 0
score_side:        .byte 0
score_number:      .byte 0
screen_row:        .byte 0
screen_col:        .byte 0
render_left:       .byte 0
render_selection:  .byte 0
render_key:        .byte 0
render_card:       .byte 0
render_suit:       .byte 0
render_next:       .word 0
event_pointer:     .word 0
prompt_pointer:    .word 0
decimal_tens:      .byte 0
