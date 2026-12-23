; Evaluate each of the 15 throws by the exact mean hand over the 46
; unseen starters. Add or subtract the crib prior according to ownership.
choose_discards:
        jsr mark_cpu_cards
        clr human_limit
        jsr build_pool
        ldaa #0x80
        staa discard_best
        clr discard_best+1
        clr discard_i
discard_outer:
        ldaa discard_i
        inca
        staa discard_j
discard_inner:
        ldx #slot_bits
        ldab discard_i
        jsr index_b
        ldaa 0,x
        ldx #slot_bits
        ldab discard_j
        jsr index_b
        oraa 0,x
        staa selected
        ldx #cpu_six
        stx split_source
        ldx #score_cards
        stx split_keep
        ldx #discard_pair
        stx split_crib
        jsr split_hand
        clr hand_crib
        clr discard_sum
        clr discard_sum+1
        ldx #discard_cache+1
        ldaa #255
discard_clear_cache:
        staa 0,x
        inx
        cpx #discard_cache+14
        bne discard_clear_cache
        ldx #sample_pool
discard_starter:
        ldaa 0,x
        staa score_cards+4
        inx
        stx discard_next
        anda #15
        tab
        ldx #discard_cache
        jsr index_b
        stx discard_cache_slot
        ldaa 0,x
        bpl discard_rank_cached
        jsr hand_rank_points
        ldx discard_cache_slot
        staa 0,x
discard_rank_cached:
        psha
        jsr score_suits
        pula
        adda score_nobs
        adda score_flush
        adda discard_sum+1
        staa discard_sum+1
        bcc discard_no_carry
        inc discard_sum
discard_no_carry:
        ldx discard_next
        cpx #sample_pool+46
        bne discard_starter

        ; Each prior row holds 13 unsuited/suited word pairs.
        ldaa discard_pair
        anda #15
        deca
        ldx #crib_prior
discard_row:
        tsta
        beq discard_column
        ldab #52
        jsr index_b
        deca
        bra discard_row
discard_column:
        ldab discard_pair+1
        andb #15
        decb
        aslb
        aslb
        ldaa discard_pair
        eora discard_pair+1
        bita #0xf0
        bne discard_prior
        addb #2
discard_prior:
        jsr index_b
        tst dealer
        beq subtract_prior
        ldaa discard_sum+1
        adda 1,x
        staa discard_sum+1
        ldaa discard_sum
        adca 0,x
        bra compare_discard
subtract_prior:
        ldaa discard_sum+1
        suba 1,x
        staa discard_sum+1
        ldaa discard_sum
        sbca 0,x
compare_discard:
        staa discard_sum
        cmpa discard_best
        blt discard_advance
        bgt discard_improve
        ldab discard_sum+1
        cmpb discard_best+1
        bls discard_advance
discard_improve:
        ldx discard_sum
        stx discard_best
        ldaa selected
        staa best_discard
discard_advance:
        inc discard_j
        ldaa discard_j
        cmpa #6
        beq discard_next_i
        jmp discard_inner
discard_next_i:
        inc discard_i
        ldaa discard_i
        cmpa #5
        beq discard_done
        jmp discard_outer
discard_done:
        rts

; Build the public information available to the computer.
mark_cpu_cards:
        ldx #seen
mark_clear:
        clr 0,x
        inx
        cpx #seen+64
        bne mark_clear
        ldx #cpu_six
mark_own:
        ldab 0,x
        inx
        stx mark_next
        jsr mark_card
        ldx mark_next
        cpx #cpu_six+6
        bne mark_own
        rts
mark_card:
        ldx #seen
        jsr index_b
        inc 0,x
        rts

build_pool:
        clr pool_size
        ldx #deck_template
pool_card:
        ldab 0,x
        inx
        stx pool_next
        ldx #seen
        jsr index_b
        tst 0,x
        bne pool_skip
        tba
        anda #15
        cmpa #10
        bls pool_compare
        ldaa #10
pool_compare:
        cmpa human_limit
        bls pool_skip
        tba
        ldab pool_size
        ldx #sample_pool
        jsr index_b
        staa 0,x
        inc pool_size
pool_skip:
        ldx pool_next
        cpx #deck_template+52
        bne pool_card
        rts

; For each sampled opponent holding, solve the remaining perfect-
; information pegging tree. All root moves see the same samples.
        .equ sample_count, 5
choose_peg:
        clr root_legal
        ldaa #cpu
        staa root_slot
root_find:
        ldaa root_slot
        jsr legal_slot
        beq root_find_next
        inc root_legal
        ldaa root_slot
        staa root_best_slot
root_find_next:
        inc root_slot
        ldaa root_slot
        cmpa #8
        bne root_find
        ldaa root_legal
        cmpa #1
        bhi root_search
        ldaa root_best_slot
        rts
root_search:
        jsr mark_cpu_cards
        ldab starter
        jsr mark_card
        clr unseen_count
        ldx #revealed
root_seen:
        ldab 0,x
        inx
        stx mark_next
        tstb
        beq root_unseen
        jsr mark_card
        bra root_seen_next
root_unseen:
        inc unseen_count
root_seen_next:
        ldx mark_next
        cpx #revealed+4
        bne root_seen
        jsr build_pool
        ldx #root_totals
root_clear_totals:
        clr 0,x
        inx
        cpx #root_totals+8
        bne root_clear_totals
        ldx #peg_sim
        stx peg_active
        ldaa peg_live+4
        staa peg_sim+4
        ldaa peg_live+5
        staa peg_sim+5
        ldaa peg_live+6
        staa peg_sim+6
        ldaa peg_live+7
        staa peg_sim+7
        ldaa hscore
        staa search_hscore
        ldaa cscore
        staa search_cscore
        ldaa #sample_count
        ldab peg_len
        cmpb #2
        bhs root_check_unseen
        ldaa #3
root_check_unseen:
        tst unseen_count
        bne root_sample_number
        ldaa #1
root_sample_number:
        staa samples_left
root_sample:
        jsr sample_hand
        ldaa #cpu
        staa root_slot
root_move:
        ldaa root_slot
        jsr legal_slot
        beq root_next
        jsr open_search_window
        jsr search_move
        clrb
        tsta
        bpl root_sign
        decb
root_sign:
        stab root_sign_byte
        ldab root_slot
        subb #cpu
        aslb
        ldx #root_totals
        jsr index_b
        adda 1,x
        staa 1,x
        ldaa root_sign_byte
        adca 0,x
        staa 0,x
root_next:
        inc root_slot
        ldaa root_slot
        cmpa #8
        bne root_move
        dec samples_left
        bne root_sample

        ldx #peg_live
        stx peg_active
        ldaa #0x80
        staa root_best
        clr root_best+1
        ldaa #cpu
        staa root_slot
root_select:
        ldaa root_slot
        jsr legal_slot
        beq root_select_next
        ldab root_slot
        subb #cpu
        aslb
        ldx #root_totals
        jsr index_b
        ldaa 0,x
        cmpa root_best
        blt root_select_next
        bgt root_improve
        ldaa 1,x
        cmpa root_best+1
        bls root_select_next
root_improve:
        ldx 0,x
        stx root_best
        ldaa root_slot
        staa root_best_slot
root_select_next:
        inc root_slot
        ldaa root_slot
        cmpa #8
        bne root_select
        ldaa root_best_slot
        rts

; Sample without replacement by swapping each draw with the last card
; in the pool's active prefix. The entire pool is available next sample.
sample_hand:
        clr peg_sim
        clr peg_sim+1
        clr peg_sim+2
        clr peg_sim+3
        ldaa unseen_count
        staa sample_left
        beq sample_done
        ldx #peg_sim
        stx sample_slot
        ldaa pool_size
        staa sample_available
sample_draw:
        ldab sample_available
        jsr random_below
        tab
        ldx #sample_pool
        jsr index_b
        stx sample_choice
        ldaa 0,x
        ldx sample_slot
        staa 0,x
        inx
        stx sample_slot
        dec sample_available
        ldab sample_available
        ldx #sample_pool
        jsr index_b
        ldab 0,x
        staa 0,x
        ldx sample_choice
        stab 0,x
        dec sample_left
        bne sample_draw
sample_done:
        rts

; Apply and undo one child. History below peg_len is immutable, so the
; stack frame only needs the slot, segment boundaries, turn and scores.
search_move:
        stx search_slot_ptr
        ldaa search_slot_ptr
        psha
        ldaa search_slot_ptr+1
        psha
        ldaa 0,x
        psha
        ldaa peg_len
        psha
        ldaa peg_base
        psha
        ldaa peg_count
        psha
        ldaa peg_turn
        psha
        ldaa search_hscore
        psha
        ldaa search_cscore
        psha
        jsr apply_peg
        tsx
        ldaa peg_points
        tst 2,x
        beq search_add_human
        adda search_cscore
        staa search_cscore
        cmpa #121
        blo search_descend
        ldaa #127
        bra search_restore
search_add_human:
        adda search_hscore
        staa search_hscore
        cmpa #121
        blo search_descend
        ldaa #-127
        bra search_restore
search_descend:
        jsr minimax
search_restore:
        tab
        pula
        staa search_cscore
        pula
        staa search_hscore
        pula
        staa peg_turn
        pula
        staa peg_count
        pula
        staa peg_base
        pula
        staa peg_len
        pula
        staa search_saved_card
        pula
        staa search_slot_ptr+1
        pula
        staa search_slot_ptr
        ldx search_slot_ptr
        ldaa search_saved_card
        staa 0,x
        tba
        rts

open_search_window:
        ldaa #-127
        staa search_alpha
        ldaa #127
        staa search_beta
        rts

; Each frame holds the next slot, end slot, best value and search bounds.
; A cutoff leaves other branches for this sampled hand unexamined.
minimax:
        ldaa peg_len
        cmpa #8
        bne minimax_open
        ldaa search_cscore
        suba search_hscore
        rts
minimax_open:
        ldaa search_alpha
        psha
        ldaa search_beta
        psha
        ldaa #-127
        tst peg_turn
        bne minimax_push
        ldaa #127
minimax_push:
        psha
        ldaa peg_turn
        psha
        adda #4
        psha
minimax_next:
        tsx
        ldaa 1,x
        cmpa 0,x
        beq minimax_done
        inc 1,x
        ldaa 4,x
        staa search_alpha
        ldaa 3,x
        staa search_beta
        ldaa 1,x
        deca
        jsr legal_slot
        beq minimax_next
        jsr search_move
        tsx
        tst peg_turn
        beq minimax_min
        cmpa 2,x
        ble minimax_next
        staa 2,x
        cmpa 3,x
        bge minimax_done
        cmpa 4,x
        ble minimax_next
        staa 4,x
        bra minimax_next
minimax_min:
        cmpa 2,x
        bge minimax_next
        staa 2,x
        cmpa 4,x
        ble minimax_done
        cmpa 3,x
        bge minimax_next
        staa 3,x
        bra minimax_next
minimax_done:
        ldaa 2,x
        ins
        ins
        ins
        ins
        ins
        rts

seen:              .space 64
revealed:          .space 4
sample_pool:       .space 52
pool_size:         .byte 0
pool_next:         .word 0
mark_next:         .word 0
discard_i:         .byte 0
discard_j:         .byte 0
discard_pair:      .space 2
discard_next:      .word 0
discard_cache_slot:.word 0
discard_cache:     .space 14
discard_sum:       .word 0
discard_best:      .word 0
best_discard:      .byte 0
root_slot:         .byte 0
root_legal:        .byte 0
root_best_slot:    .byte 0
root_best:         .word 0
root_sign_byte:    .byte 0
root_totals:       .space 8
samples_left:      .byte 0
unseen_count:      .byte 0
sample_left:       .byte 0
sample_slot:       .word 0
sample_available:  .byte 0
sample_choice:     .word 0
search_alpha:      .byte -127
search_beta:       .byte 127
search_hscore:     .byte 0
search_cscore:     .byte 0
search_slot_ptr:   .word 0
search_saved_card: .byte 0
