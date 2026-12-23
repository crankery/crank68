; Score four cards and a starter in score_cards. hand_crib is nonzero
; for the crib. A returns the total, score_flush and score_nobs the bonuses.
score_hand:
        jsr score_suits
        jsr hand_rank_points
        adda score_nobs
        adda score_flush
        rts

score_suits:
        clr score_flush
        clr score_nobs
        ldaa score_cards+4
        anda #0xf0
        staa starter_suit
        oraa #11
        staa nobs_card
        ldaa score_cards
        anda #0xf0
        staa flush_suit
        clr flush_matches
        ldx #score_cards
hand_suits:
        ldaa 0,x
        cmpa nobs_card
        bne hand_flush_test
        inc score_nobs
hand_flush_test:
        anda #0xf0
        cmpa flush_suit
        bne hand_suit_next
        inc flush_matches
hand_suit_next:
        inx
        cpx #score_cards+4
        bne hand_suits
        ldaa flush_matches
        cmpa #4
        bne hand_suits_done
        ldaa flush_suit
        cmpa starter_suit
        bne hand_four_flush
        ldaa #5
        bra hand_save_flush
hand_four_flush:
        tst hand_crib
        bne hand_suits_done
        ldaa #4
hand_save_flush:
        staa score_flush

hand_suits_done:
        rts

hand_rank_points:
        ldx #score_cards
        ldab #5
hand_rank_copy:
        ldaa 0,x
        anda #15
        staa score_ranks-score_cards,x
        inx
        decb
        bne hand_rank_copy

; Sort five ranks by insertion, then use the combinatorial index
; sum(C(rank[i] - 1 + i, i + 1)) into the generated rank scores.
rank_score:
        ldx #score_ranks+1
rank_sort:
        stx rank_next
        ldaa 0,x
rank_insert:
        dex
        cmpa 0,x
        bhs rank_store
        ldab 0,x
        stab 1,x
        cpx #score_ranks
        bne rank_insert
        dex
rank_store:
        staa 1,x
        ldx rank_next
        inx
        cpx #score_ranks+5
        bne rank_sort
        ldx #rank_scores
        stx rank_address
        ldx #rank_weight_0
        stx rank_weights
        ldx #score_ranks
        stx rank_next
rank_sum:
        ldx rank_next
        ldab 0,x
        aslb
        ldx rank_weights
        jsr index_b
        ldaa rank_address+1
        adda 1,x
        staa rank_address+1
        ldaa rank_address
        adca 0,x
        staa rank_address
        ldab #28
        ldx rank_weights
        jsr index_b
        stx rank_weights
        ldx rank_next
        inx
        stx rank_next
        cpx #score_ranks+5
        bne rank_sum
        ldx rank_address
        ldaa 0,x
        rts

; Both slot arrays share a page. A is the slot, X returns its address.
peg_slot_x:
        adda peg_active+1
        staa peg_slot_ptr+1
        ldx peg_slot_ptr
        rts

; A is a slot. Return X pointing to it and A = nonzero iff playable.
legal_slot:
        jsr peg_slot_x
        ldaa 0,x
        beq slot_illegal
        anda #15
        cmpa #10
        bls slot_count
        ldaa #10
slot_count:
        adda peg_count
        cmpa #31
        bhi slot_illegal
        tsta
        rts
slot_illegal:
        clra
        rts

; A is a player. Return A = 1 if at least one of their cards fits.
legal_for:
        jsr peg_slot_x
        ldab #4
legal_for_loop:
        ldaa 0,x
        beq legal_for_next
        tst peg_count
        beq legal_for_yes
        anda #15
        cmpa #10
        bls legal_for_count
        ldaa #10
legal_for_count:
        adda peg_count
        cmpa #31
        bls legal_for_yes
legal_for_next:
        inx
        decb
        bne legal_for_loop
        clra
        rts
legal_for_yes:
        ldaa #1
        rts

; Play the legal card at X. Scores are returned in peg_points. A count
; ends on 31, when both players are blocked, or when all cards are gone.
apply_peg:
        ldaa 0,x
        clr 0,x
        anda #15
        staa peg_rank
        cmpa #10
        bls peg_add
        ldaa #10
peg_add:
        adda peg_count
        staa peg_count
        staa peg_play_count
        clr peg_points
        clr peg_end
        clr peg_pass
        clr peg_hlimit
        ldaa peg_len
        adda #(peg_history&255)
        staa peg_history_ptr+1
        ldx peg_history_ptr
        ldaa peg_rank
        staa 0,x
        inc peg_len
        jsr peg_suffix

        ldaa peg_count
        cmpa #31
        beq peg_thirty_one
        cmpa #15
        bne peg_check_last
        inc peg_points
        inc peg_points
peg_check_last:
        ldaa peg_len
        cmpa #8
        beq peg_last
        ldaa peg_turn
        eora #cpu
        jsr legal_for
        bne peg_switch
        ldaa peg_turn
        eora #cpu
        inca
        staa peg_pass
        cmpa #human+1
        bne peg_check_actor
        jsr note_human_limit
peg_check_actor:
        ldaa peg_turn
        jsr legal_for
        bne peg_applied
        tst peg_turn
        bne peg_last
        jsr note_human_limit
peg_last:
        inc peg_points
        inc peg_end
        bra peg_reset
peg_thirty_one:
        inc peg_points
        inc peg_points
        ldaa #2
        staa peg_end
peg_reset:
        clr peg_count
        ldaa peg_len
        staa peg_base
        ldaa peg_turn
        eora #cpu
        jsr legal_for
        beq peg_applied
peg_switch:
        ldaa peg_turn
        eora #cpu
        staa peg_turn
peg_applied:
        rts

note_human_limit:
        ldaa #31
        suba peg_count
        staa peg_hlimit
        rts

; X points to the card just placed in chronological peg_history.
; The first duplicate ends the run scan. A pair instead counts the
; consecutive matching ranks, with successive increments of 2, 4 and 6.
peg_suffix:
        stx suffix_card
        ldab peg_len
        subb peg_base
        cmpb #2
        blo suffix_done
        stab suffix_left
        dex
        ldaa peg_rank
        cmpa 0,x
        bne suffix_runs
        clrb
suffix_pairs:
        addb #2
        ldaa peg_points
        aba
        staa peg_points
        dec suffix_left
        ldaa suffix_left
        cmpa #2
        blo suffix_done
        dex
        ldaa peg_rank
        cmpa 0,x
        beq suffix_pairs
suffix_done:
        rts
suffix_runs:
        ldab suffix_left
        cmpb #3
        blo suffix_done
        ldx suffix_card
        clr suffix_seen
        clr suffix_seen+1
        clr suffix_size
        clr suffix_high
        ldaa #14
        staa suffix_low
suffix_scan:
        stx suffix_card
        ldaa 0,x
        staa suffix_rank
        cmpa suffix_high
        bls suffix_check_low
        staa suffix_high
suffix_check_low:
        cmpa suffix_low
        bhs suffix_bit
        staa suffix_low
suffix_bit:
        tab
        aslb
        ldx #rank_bits
        jsr index_b
        ldaa 0,x
        bita suffix_seen
        bne suffix_done
        ldab 1,x
        bitb suffix_seen+1
        bne suffix_done
        oraa suffix_seen
        orab suffix_seen+1
        staa suffix_seen
        stab suffix_seen+1
        inc suffix_size
        ldab suffix_size
        cmpb #3
        blo suffix_continue
        ldaa suffix_high
        suba suffix_low
        inca
        cba
        bne suffix_continue
        stab peg_points
suffix_continue:
        ldx suffix_card
        dex
        dec suffix_left
        bne suffix_scan
        rts

rank_bits:      .word 0,1,2,4,8,16,32,64,128,256,512,1024,2048,4096
score_cards:    .space 5
score_ranks:    .space 5
score_flush:    .byte 0
score_nobs:     .byte 0
hand_crib:      .byte 0
starter_suit:   .byte 0
nobs_card:      .byte 0
flush_suit:     .byte 0
flush_matches:  .byte 0
rank_next:      .word 0
rank_weights:   .word 0
rank_address:   .word 0

        .balign 16
peg_live:       .space 8
peg_sim:        .space 8
peg_history:    .space 8
peg_active:     .word peg_live
peg_slot_ptr:   .word peg_live
peg_history_ptr:.word peg_history
peg_len:        .byte 0
peg_base:       .byte 0
peg_count:      .byte 0
peg_turn:       .byte 0
peg_points:     .byte 0
peg_rank:       .byte 0
peg_end:        .byte 0
peg_pass:       .byte 0
peg_play_count: .byte 0
peg_hlimit:     .byte 0
suffix_card:    .word 0
suffix_left:    .byte 0
suffix_seen:    .word 0
suffix_size:    .byte 0
suffix_high:    .byte 0
suffix_low:     .byte 0
suffix_rank:    .byte 0
