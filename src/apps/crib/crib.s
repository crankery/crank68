; CRIB for C68 FLEX. Cards are suit:rank nibbles, with ace at rank 1.
        .equ outch, 0xad0f
        .equ warms, 0xad03
        .equ getc,  0xbf00
        .equ poll,  0xbf2a
        .equ human, 0
        .equ cpu,   4

        .org 0x0300
start:
        sts entry_stack
        ldx #screen_enter
        jsr print
        ldx #cut_prompt
        jsr print
        jsr continue_key
cut_for_deal:
        jsr shuffle
        ldaa deck
        staa first_cut
        ldaa deck+1
        staa second_cut
        jsr show_cut
        ldaa first_cut
        anda #15
        ldab second_cut
        andb #15
        cba
        beq tied_cut
        ldaa #human
        blo set_first_dealer
        ldaa #cpu
set_first_dealer:
        staa dealer
        jsr continue_key
        bra new_game
tied_cut:
        jsr continue_key
        bra cut_for_deal

new_game:
        clr hscore
        clr cscore
        clr hrear
        clr crear
        jsr draw_layout
new_deal:
        clr starter
        clr selected
        clr first_discard
        clr last_points
        ldx #peg_message
        jsr clear_events
        jsr shuffle
        ; The stock is random. Deal alternate cards, starting with pone.
        ldx #deck
        ldaa #6
        staa deal_left
        clr deal_slot
deal_loop:
        ldaa 0,x
        ldab dealer
        bne deal_human_first
        staa deal_card
        ldaa 1,x
        bra deal_store
deal_human_first:
        ldab 1,x
        stab deal_card
deal_store:
        inx
        inx
        stx deal_next
        ldab deal_slot
        ldx #human_six
        jsr index_b
        staa 0,x
        ldaa deal_card
        staa 6,x
        ldx deal_next
        inc deal_slot
        dec deal_left
        bne deal_loop

        jsr show_discard
discard_key:
        jsr read_key
        cmpa #13
        beq commit_discard
        suba #'1'
        cmpa #5
        bhi discard_key
        tab
        ldx #slot_bits
        jsr index_b
        ldaa selected
        bita 0,x
        bne unmark
        ldab first_discard
        beq mark_first
        cmpb selected
        bne discard_key
        bra mark
mark_first:
        ldab 0,x
        stab first_discard
mark:
        oraa 0,x
        bra change_discard
unmark:
        eora 0,x
        ldab 0,x
        cmpb first_discard
        bne change_discard
        staa first_discard
change_discard:
        staa selected
        jsr show_discard
        bra discard_key
commit_discard:
        tst selected
        beq discard_key
        ldaa selected
        cmpa first_discard
        beq discard_key
        ldx #human_six
        stx split_source
        ldx #human_hand
        stx split_keep
        ldx #crib
        stx split_crib
        jsr split_hand
        ldx #discard_thinking
        jsr set_prompt
        jsr choose_discards
        ldaa best_discard
        staa selected
        ldx #cpu_six
        stx split_source
        ldx #cpu_hand
        stx split_keep
        ldx #crib+2
        stx split_crib
        jsr split_hand

        ; A physical cut leaves at least four cards on each side.
        ; Deck offsets 16..48 cover all such cuts in the forty-card stock.
        tst dealer
        beq cut_starter
        ldx #starter_prompt
        jsr set_prompt
        jsr continue_key
cut_starter:
        ldab #33
        jsr random_below
        adda #16
        tab
        ldx #deck
        jsr index_b
        ldaa 0,x
        staa starter
        ldx #human_hand
        ldaa 0,x
        staa 0+peg_live
        ldaa 1,x
        staa 1+peg_live
        ldaa 2,x
        staa 2+peg_live
        ldaa 3,x
        staa 3+peg_live
        ldaa 4,x
        staa 4+peg_live
        ldaa 5,x
        staa 5+peg_live
        ldaa 6,x
        staa 6+peg_live
        ldaa 7,x
        staa 7+peg_live
        clr peg_count
        clr peg_len
        clr peg_base
        clr revealed
        clr revealed+1
        clr revealed+2
        clr revealed+3
        clr human_limit
        ldaa dealer
        eora #cpu
        staa peg_turn
        jsr show_pegging
        ldaa starter
        anda #15
        cmpa #11
        bne peg_loop
        ldx #heels_message
        jsr set_prompt
        ldaa #2
        ldab dealer
        jsr award
        jsr continue_key

peg_loop:
        ldaa peg_len
        cmpa #8
        bne active_peg_turn
        jmp count_hands
active_peg_turn:
        tst peg_turn
        bne computer_peg
        ldx #peg_prompt
        jsr set_prompt
player_peg_key:
        jsr read_key
        suba #'1'
        cmpa #3
        bhi player_peg_key
        staa live_slot
        jsr legal_slot
        bne live_move
        ldx #bad_play
        jsr set_prompt
        bra player_peg_key
computer_peg:
        ldx #peg_thinking
        jsr set_prompt
        jsr choose_peg
        staa live_slot
        jsr legal_slot
live_move:
        ldaa 0,x
        staa live_card
        ldaa peg_turn
        staa live_player
        bne live_apply
        ldab live_slot
        ldx #revealed
        jsr index_b
        ldaa live_card
        staa 0,x
        ldx #peg_live
        jsr index_b
live_apply:
        jsr apply_peg
        ldaa peg_hlimit
        cmpa human_limit
        bls keep_human_limit
        staa human_limit
keep_human_limit:
        jsr record_play
        jsr show_pegging
        ldaa peg_points
        ldab peg_end
        cmpb #1
        bne award_play
        ; A card's combinations peg before the separate go/last point.
        deca
        ldab live_player
        jsr award
        ldaa #1
award_play:
        ldab live_player
        jsr award
        ldaa peg_len
        cmpa #8
        beq next_peg
        tst live_player
        beq next_peg
        tst peg_turn
        beq next_peg
        ldx #computer_continue
        jsr set_prompt
        jsr continue_key
next_peg:
        jmp peg_loop

count_hands:
        ldaa dealer
        eora #cpu
        staa show_player
        ldx #human_hand
        tst show_player
        beq show_pone
        ldx #cpu_hand
show_pone:
        stx show_cards
        ldx #pone_text
        stx show_name
        clr hand_crib
        jsr present_hand
        ldaa dealer
        staa show_player
        ldx #human_hand
        tsta
        beq show_dealer
        ldx #cpu_hand
show_dealer:
        stx show_cards
        ldx #dealer_hand_text
        stx show_name
        jsr present_hand
        inc hand_crib
        ldx #crib
        stx show_cards
        ldx #crib_text
        stx show_name
        jsr present_hand
        ldaa dealer
        eora #cpu
        staa dealer
        jmp new_deal

present_hand:
        ldaa starter
        staa score_cards+4
        ldx show_cards
        ldaa 0,x
        staa score_cards
        ldaa 1,x
        staa score_cards+1
        ldaa 2,x
        staa score_cards+2
        ldaa 3,x
        staa score_cards+3
        jsr score_hand
        staa show_points
        jsr show_counting
        ldaa show_points
        ldab show_player
        jsr award
        jmp continue_key

; The only routine that advances a real peg. A = points, B = player.
award:
        tsta
        beq award_done
        staa last_points
        stab award_player
        ldx #hscore
        jsr index_b
        ldaa 0,x
        staa 1,x
        adda last_points
        cmpa #121
        blo store_award
        ldaa #121
store_award:
        staa 0,x
        jsr draw_scores
        ldaa hscore
        cmpa #121
        beq human_wins
        ldaa cscore
        cmpa #121
        beq cpu_wins
award_done:
        rts
human_wins:
        ldx #human_win_text
        ldab #cpu
        bra game_end
cpu_wins:
        ldx #cpu_win_text
        ldab #human
game_end:
        stab dealer
        jsr set_prompt
game_end_key:
        jsr read_key
        cmpa #'n'
        bne game_end_key
        ; Returning here would resume the deal at the winning action.
        lds entry_stack
        jmp new_game

continue_key:
        jsr read_key
        cmpa #13
        beq continue_done
        cmpa #' '
        bne continue_key
continue_done:
        rts

read_key:
        ; Polling adds the player's key timing to the random sequence.
        jsr next_random
        jsr poll
        bcc read_key
        jsr getc
        cmpa #'A'
        blo key_normalized
        cmpa #'Z'
        bhi key_normalized
        adda #32
key_normalized:
        cmpa #'q'
        beq quit
        cmpa #10
        bne key_done
        ldaa #13
key_done:
        rts
quit:
        ldx #screen_leave
        jsr print
        jmp warms

; 16-bit maximal-period Galois LFSR. A returns the low byte.
next_random:
        ldaa random_state
        lsra
        ror random_state+1
        bcc save_random
        eora #0xb4
save_random:
        staa random_state
        ldaa random_state+1
        rts

; Uniform A in [0,B) by masking to the next power of two and rejecting.
random_below:
        stab random_bound
        decb
        ldaa #0
random_mask_loop:
        tstb
        beq random_mask_ready
        asla
        inca
        lsrb
        bra random_mask_loop
random_mask_ready:
        staa random_mask
random_retry:
        jsr next_random
        anda random_mask
        cmpa random_bound
        bhs random_retry
        rts

shuffle:
        ldx #deck_template
        ldaa #52
        staa shuffle_left
shuffle_fill:
        ldab shuffle_left
        decb
        ldx #deck_template
        jsr index_b
        ldaa 0,x
        ldx #deck
        jsr index_b
        staa 0,x
        dec shuffle_left
        bne shuffle_fill
        ldaa #52
        staa shuffle_left
shuffle_swap:
        ldab shuffle_left
        jsr random_below
        tab
        ldx #deck
        jsr index_b
        ldaa 0,x
        stx shuffle_other
        ldab shuffle_left
        decb
        ldx #deck
        jsr index_b
        ldab 0,x
        staa 0,x
        ldx shuffle_other
        stab 0,x
        dec shuffle_left
        ldaa shuffle_left
        cmpa #1
        bhi shuffle_swap
        rts

; Move the cards marked by selected to the crib and the others to the hand.
split_hand:
        ldaa selected
        staa split_mask
split_next:
        ldx split_source
        ldaa 0,x
        inx
        stx split_source
        lsr split_mask
        bcs split_throw
        ldx split_keep
        staa 0,x
        inx
        stx split_keep
        bra split_check
split_throw:
        ldx split_crib
        staa 0,x
        inx
        stx split_crib
split_check:
        ldx split_source
        cpx #human_six+6
        beq split_done
        cpx #cpu_six+6
        bne split_next
split_done:
        rts

; X += B, preserving A and B.
index_b:
        stx index_ptr
        psha
        pshb
        addb index_ptr+1
        ldaa index_ptr
        adca #0
        stab index_ptr+1
        staa index_ptr
        pulb
        pula
        ldx index_ptr
        rts

        .include "rules.inc"
        .include "opponent.inc"
        .include "screen.inc"

deck_template:
        .byte 1,2,3,4,5,6,7,8,9,10,11,12,13
        .byte 17,18,19,20,21,22,23,24,25,26,27,28,29
        .byte 33,34,35,36,37,38,39,40,41,42,43,44,45
        .byte 49,50,51,52,53,54,55,56,57,58,59,60,61
slot_bits:      .byte 1,2,4,8,16,32
index_ptr:      .word 0
entry_stack:    .word 0
random_state:   .word 0x8e35
random_mask:    .byte 0
random_bound:   .byte 0
shuffle_left:   .byte 0
shuffle_other:  .word 0
deck:           .space 52
deal_card:      .byte 0
deal_left:      .byte 0
deal_slot:      .byte 0
deal_next:      .word 0
first_cut:      .byte 0
second_cut:     .byte 0
dealer:         .byte 0
selected:       .byte 0
first_discard:  .byte 0
human_six:      .space 6
cpu_six:        .space 6
human_hand:     .space 4
cpu_hand:       .space 4
crib:           .space 4
starter:        .byte 0
split_source:   .word 0
split_keep:     .word 0
split_crib:     .word 0
split_mask:     .byte 0
hscore:         .byte 0
hrear:          .byte 0
                .space 2
cscore:         .byte 0
crear:          .byte 0
last_points:    .byte 0
award_player:   .byte 0
live_card:      .byte 0
live_slot:      .byte 0
live_player:    .byte 0
human_limit:    .byte 0
show_player:    .byte 0
show_points:    .byte 0
show_cards:     .word 0
show_name:      .word 0

        .include "build/tables.inc"
