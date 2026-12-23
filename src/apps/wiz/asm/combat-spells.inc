; Return a Pascal spell name to the guest, which validates and casts it.
        .equ spell_choices, 0x83c0
        .org 0x8900
native_extra:
        cmpa #17
        beq native_message_pause
        cmpa #18
        bne native_extra_check_key
native_message_pause:
        jmp graphics_note_delay
native_extra_check_key:
        cmpa #29
        bne spell_check_call
        jmp native_key_pending
spell_check_call:
        cmpa #14
        bne spell_check_combat
        jmp camp_spell_check
spell_check_combat:
        cmpa #25
        bne spell_regular_call
        tst ansi_mode
        beq spell_regular_call
        ldaa sid
        cmpa #12
        bne spell_regular_call
        ldaa proc
        cmpa #11
        bne spell_regular_call
        ldx pc
        cpx #combat_spell_pc
        beq spell_picker
spell_regular_call:
        jmp call_regular

spell_picker:
        ldx lex_parent          ; CUTIL_P02 owns the zero-based actor
        ldx 4,x
        ldab combat_spell_actor,x
spell_actor_start:
        ldx #globals+party_records
        stx spell_record
spell_actor_seek:
        tstb
        beq spell_menu
        ldaa spell_record+1
        adda #208
        staa spell_record+1
        bcc spell_actor_next
        inc spell_record
spell_actor_next:
        decb
        bra spell_actor_seek

spell_menu:
        ldx #ansi_clear
        jsr emit_text
        ldaa #25
        ldab #1
        jsr ansi_pos
        jsr spell_actor_title
        jsr spell_remaining
        clr spell_count
        ldaa #1
        staa spell_row
        ldaa #1
        staa spell_col
        ldx #spell_catalog
spell_scan:
        ldaa 0,x
        bne spell_scan_entry
        jmp spell_prompt_reset
spell_scan_entry:
        staa spell_id
        ldab 1,x
        inx
        inx
        stx spell_name
        jsr spell_available_here
        bcs spell_skip
        ldx spell_name
        dex
        ldab 0,x
        jsr spell_slot_address
        ldaa 1,x
        bmi spell_skip
        oraa 0,x
        beq spell_skip
        ldaa spell_id
        anda #7
        tab
        ldaa #1
spell_bit_shift:
        tstb
        beq spell_bit_ready
        asla
        decb
        bra spell_bit_shift
spell_bit_ready:
        staa spell_mask
        ldaa spell_id
        lsra
        lsra
        lsra
        adda #0x8a
        tab
        ldx spell_record
spell_known_seek:
        inx
        decb
        bne spell_known_seek
        ldaa 0,x
        bita spell_mask
        beq spell_skip
        jsr spell_menu_item
spell_skip:
        ldx spell_name
spell_name_end:
        ldaa 0,x
        inx
        cmpa #4
        bne spell_name_end
        bra spell_scan

spell_menu_item:
        ldx #spell_choices
        ldab spell_count
        beq spell_choice_store
spell_choice_seek:
        inx
        decb
        bne spell_choice_seek
spell_choice_store:
        ldaa spell_id
        staa 0,x
        inc spell_count
        ldaa spell_row
        ldab spell_col
        jsr ansi_pos
        ldaa spell_count
        jsr ansi_number
        ldaa #')'
        jsr outch
        ldaa #' '
        jsr outch
        ldx spell_name
        jsr emit_text
        jsr spell_show_translation
        inc spell_row
        ldaa spell_row
        cmpa #25
        bne spell_item_done
        ldaa #1
        staa spell_row
        ldaa #41
        staa spell_col
spell_item_done:
        rts

spell_prompt_reset:
        clr spell_number
        clr spell_digits
spell_prompt_draw:
        jsr spell_prompt_position
        ldx #spell_prompt
        tst spell_count
        bne spell_prompt_print
        ldx #spell_empty
spell_prompt_print:
        jsr emit_text
        tst spell_digits
        beq spell_wait
        ldaa spell_number
        jsr ansi_number
spell_wait:
        jsr 0xbf00
        cmpa #27
        bne spell_check_return
        jmp spell_cancel
spell_check_return:
        cmpa #13
        beq spell_select
        cmpa #8
        beq spell_backspace
        cmpa #127
        beq spell_backspace
        ldab spell_digits
        cmpb #2
        bcc spell_wait
        cmpa #'0'
        bcs spell_wait
        cmpa #'9'
        bhi spell_wait
        staa spell_key
        suba #'0'
        staa spell_digit
        ldaa spell_number
        asla
        staa spell_number
        asla
        asla
        adda spell_number
        adda spell_digit
        staa spell_number
        inc spell_digits
        ldaa spell_key
        jsr outch
        bra spell_wait

spell_backspace:
        ldaa spell_digits
        cmpa #2
        bne spell_prompt_reset
        dec spell_digits
        ldab #0
        ldaa spell_number
spell_backspace_divide:
        suba #10
        bcs spell_backspace_done
        incb
        bra spell_backspace_divide
spell_backspace_done:
        stab spell_number
        jmp spell_prompt_draw

spell_select:
        tst spell_digits
        beq spell_cancel
        ldab spell_number
        beq spell_bad_choice
        cmpb spell_count
        bls spell_pick
spell_bad_choice:
        clr spell_number
        clr spell_digits
        jsr spell_prompt_position
        ldx #spell_invalid
        jsr emit_text
        jmp spell_wait
spell_prompt_position:
        ldaa #25
        ldab #41
        jsr ansi_pos
        ldx #ansi_erase_line_tail
        jmp emit_text
spell_pick:
        ldx #spell_choices-1
spell_pick_seek:
        inx
        decb
        bne spell_pick_seek
        ldaa 0,x
        staa spell_id
        ldx #spell_catalog
spell_find:
        ldaa 0,x
        inx
        inx
        cmpa spell_id
        beq spell_result
spell_find_end:
        ldaa 0,x
        inx
        cmpa #4
        bne spell_find_end
        bra spell_find
spell_cancel:
        ldx #spell_blank
spell_result:
        stx spell_name
        jsr spell_prompt_position
        jsr ansi_clear_prompt
        ldaa sid
        cmpa #18
        beq spell_pop_dest
        jsr pop                 ; P25 row
        jsr pop                 ; P25 column
spell_pop_dest:
        jsr pop                 ; destination Pascal string
        ldx value
        stx spell_dest
        clr spell_digits
spell_copy:
        ldx spell_name
        ldaa 0,x
        cmpa #4
        beq spell_finish
        inx
        stx spell_name
        ldx spell_dest
        staa 1,x
        inx
        stx spell_dest
        inc spell_digits
        bra spell_copy
spell_finish:
        ldx value
        ldaa spell_digits
        staa 0,x
        ldab sid
        cmpb #18
        bne spell_finish_guest
        jmp camp_spell_finish
spell_finish_guest:
        jmp vm_step

spell_title: .ascii "COMBAT SPELLS FOR "
        .byte 4
spell_prompt: .ascii "Number + Return, Esc "
        .byte 4
spell_empty: .ascii "No spells available. Enter/Esc"
        .byte 4
spell_invalid: .ascii "Choose a number from the list. "
        .byte 4
ansi_erase_line_tail: .byte 27
        .ascii "[K"
        .byte 4
spell_blank: .byte 4
spell_slot_address:
        ldx spell_record
spell_slot_seek:
        inx
        decb
        bne spell_slot_seek
        rts
spell_record: .word 0
spell_name: .word 0
spell_dest: .word 0
spell_id: .byte 0
spell_mask: .byte 0
spell_row: .byte 0
spell_col: .byte 0
spell_count: .byte 0
spell_number: .byte 0
spell_digits: .byte 0
spell_digit: .byte 0
spell_key: .byte 0

; WIZARDRY_P29 polls the keyboard during an Inn stay.
native_key_pending:
        ldx #resource_key_pending
        stx resource_ptr
        ldaa #2
        staa resource_count
        jsr resource_emit
        jsr pop
        jsr pop
        clr value
        ldaa 0xe010
        anda #1
        staa value+1
        jmp push_loop

; After the immutable segment 11 image and before the VM frame descriptors.
        .org 0x9230
; Spell ID, byte offset of that level's slot count, then the input name.
; IDs come from the guest's combat spell dispatch. The hash table in the
; guest validates these names when it receives the selection.
spell_catalog:
        .byte 1, 0x92
        .ascii "HALITO"
        .byte 4
        .byte 2, 0x92
        .ascii "MOGREF"
        .byte 4
        .byte 3, 0x92
        .ascii "KATINO"
        .byte 4
        .byte 4, 0x92
        .ascii "DUMAPIC"
        .byte 4
        .byte 5, 0x94
        .ascii "DILTO"
        .byte 4
        .byte 6, 0x94
        .ascii "SOPIC"
        .byte 4
        .byte 7, 0x96
        .ascii "MAHALITO"
        .byte 4
        .byte 8, 0x96
        .ascii "MOLITO"
        .byte 4
        .byte 9, 0x98
        .ascii "MORLIS"
        .byte 4
        .byte 10, 0x98
        .ascii "DALTO"
        .byte 4
        .byte 11, 0x98
        .ascii "LAHALITO"
        .byte 4
        .byte 12, 0x9a
        .ascii "MAMORLIS"
        .byte 4
        .byte 13, 0x9a
        .ascii "MAKANITO"
        .byte 4
        .byte 14, 0x9a
        .ascii "MADALTO"
        .byte 4
        .byte 15, 0x9c
        .ascii "LAKANITO"
        .byte 4
        .byte 16, 0x9c
        .ascii "ZILWAN"
        .byte 4
        .byte 17, 0x9c
        .ascii "MASOPIC"
        .byte 4
        .byte 18, 0x9c
        .ascii "HAMAN"
        .byte 4
        .byte 19, 0x9e
        .ascii "MALOR"
        .byte 4
        .byte 20, 0x9e
        .ascii "MAHAMAN"
        .byte 4
        .byte 21, 0x9e
        .ascii "TILTOWAIT"
        .byte 4
        .byte 22, 0xa0
        .ascii "KALKI"
        .byte 4
        .byte 23, 0xa0
        .ascii "DIOS"
        .byte 4
        .byte 24, 0xa0
        .ascii "BADIOS"
        .byte 4
        .byte 25, 0xa0
        .ascii "MILWA"
        .byte 4
        .byte 26, 0xa0
        .ascii "PORFIC"
        .byte 4
        .byte 27, 0xa2
        .ascii "MATU"
        .byte 4
        .byte 29, 0xa2
        .ascii "MANIFO"
        .byte 4
        .byte 30, 0xa2
        .ascii "MONTINO"
        .byte 4
        .byte 31, 0xa4
        .ascii "LOMILWA"
        .byte 4
        .byte 32, 0xa4
        .ascii "DIALKO"
        .byte 4
        .byte 33, 0xa4
        .ascii "LATUMAPIC"
        .byte 4
        .byte 34, 0xa4
        .ascii "BAMATU"
        .byte 4
        .byte 35, 0xa6
        .ascii "DIAL"
        .byte 4
        .byte 36, 0xa6
        .ascii "BADIAL"
        .byte 4
        .byte 37, 0xa6
        .ascii "LATUMOFIS"
        .byte 4
        .byte 38, 0xa6
        .ascii "MAPORFIC"
        .byte 4
        .byte 39, 0xa8
        .ascii "DIALMA"
        .byte 4
        .byte 40, 0xa8
        .ascii "BADIALMA"
        .byte 4
        .byte 41, 0xa8
        .ascii "LITOKAN"
        .byte 4
        .byte 42, 0xa8
        .ascii "KANDI"
        .byte 4
        .byte 43, 0xa8
        .ascii "DI"
        .byte 4
        .byte 44, 0xa8
        .ascii "BADI"
        .byte 4
        .byte 45, 0xaa
        .ascii "LORTO"
        .byte 4
        .byte 46, 0xaa
        .ascii "MADI"
        .byte 4
        .byte 47, 0xaa
        .ascii "MABADI"
        .byte 4
        .byte 48, 0xaa
        .ascii "LOKTOFEIT"
        .byte 4
        .byte 49, 0xac
        .ascii "MALIKTO"
        .byte 4
        .byte 50, 0xac
        .ascii "KADORTO"
        .byte 4
        .byte 0

; Native display code and strings in the CUTIL overlay. The original
; procedure dictionary still ends at the unextended segment size.
        .org overlay_base+cutil_size
spell_overlay_start:
spell_show_translation:
        ldx #spell_separator
        jsr emit_text
        ldaa spell_id
        ldx #spell_translation_table
spell_translation_seek:
        inx
        deca
        bne spell_translation_seek
        ldab 0,x
        ldx #spell_translation_first
        ldaa spell_id
        cmpa #27
        bcs spell_translation_text
        ldx #spell_translation_second
spell_translation_text:
        tstb
        beq spell_translation_emit
        inx
        decb
        bra spell_translation_text
spell_translation_emit:
        jmp emit_text
spell_separator: .ascii " - "
        .byte 4
        .include "build/spell-translations.inc"
spell_mage_label: .ascii "Mage "
        .byte 4
spell_priest_label: .ascii " Priest "
        .byte 4
spell_overlay_end:
