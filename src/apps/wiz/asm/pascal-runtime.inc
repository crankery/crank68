; Runtime calls exercised by the first screen. The parameters are still
; consumed in their original order, so the guest stack follows UCSD calls.
runtime_call:
        ldaa call_proc
        cmpa #11
        bne runtime_not11
        jmp runtime_compare11
runtime_not11:
        cmpa #13
        bne runtime_not13
        jmp runtime_integer
runtime_not13:
        cmpa #17
        bne runtime_not17
        jmp runtime_char
runtime_not17:
        cmpa #19
        bne runtime_not19
        jmp runtime_string
runtime_not19:
        cmpa #25
        bne runtime_not25
        jmp runtime_substring
runtime_not25:
        cmpa #22
        bne runtime_not_newline
        jmp runtime_newline
runtime_not_newline:
        cmpa #29
        bne runtime_unknown
        jmp runtime_goto
runtime_unknown:
        cmpa #23
        bne runtime_unhandled
        jmp runtime_concat
runtime_unhandled:
        jmp runtime_check_leave
runtime_integer:
        jsr pop
        ldaa value+1
        staa text_width
        jsr pop
        ldx value
        stx decimal_value
        jsr pop
        jsr format_decimal
        jmp integer_pad_width
format_decimal:
        clr decimal_count
        clr decimal_started
        ldx #decimal_buffer
        stx decimal_out_ptr
        tst decimal_value
        bpl integer_positive
        ldx decimal_value
        stx value
        jsr negate_value
        ldx value
        stx decimal_value
        ldx decimal_out_ptr
        ldaa #'-'
        staa 0,x
        inx
        stx decimal_out_ptr
        inc decimal_count
integer_positive:
        ldx #decimal_places
        stx decimal_table_ptr
        ldaa #5
        staa decimal_places_left
integer_place:
        ldx decimal_table_ptr
        ldaa 0,x
        staa compare_rhs
        ldaa 1,x
        staa compare_rhs+1
        inx
        inx
        stx decimal_table_ptr
        clr decimal_digit
integer_subtract:
        ldaa decimal_value
        cmpa compare_rhs
        bcs integer_digit_ready
        bhi integer_do_subtract
        ldaa decimal_value+1
        cmpa compare_rhs+1
        bcs integer_digit_ready
integer_do_subtract:
        ldaa decimal_value+1
        suba compare_rhs+1
        staa decimal_value+1
        ldaa decimal_value
        sbca compare_rhs
        staa decimal_value
        inc decimal_digit
        bra integer_subtract
integer_digit_ready:
        tst decimal_digit
        bne integer_emit_digit
        tst decimal_started
        bne integer_emit_digit
        ldaa decimal_places_left
        cmpa #1
        bne integer_next_place
integer_emit_digit:
        ldaa #1
        staa decimal_started
        ldaa decimal_digit
        adda #'0'
        ldx decimal_out_ptr
        staa 0,x
        inx
        stx decimal_out_ptr
        inc decimal_count
integer_next_place:
        dec decimal_places_left
        bne integer_place
        rts
integer_pad_width:
        ldaa text_width
        suba decimal_count
        bcs integer_emit
        staa text_padding
integer_pad:
        tst text_padding
        beq integer_emit
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bra integer_pad
integer_emit:
        ldx #decimal_buffer
        stx decimal_out_ptr
integer_emit_loop:
        tst decimal_count
        beq integer_done
        ldx decimal_out_ptr
        ldaa 0,x
        inx
        stx decimal_out_ptr
        jsr screen_putc
        dec decimal_count
        bra integer_emit_loop
integer_done:
        jmp vm_step
decimal_places: .word 10000,1000,100,10,1
runtime_char:
        jsr pop                 ; width
        ldaa value+1
        staa text_width
        jsr pop                 ; character
        ldaa value+1
        staa output_char
        jsr pop                 ; file variable
        ldaa output_char
        cmpa #12
        beq runtime_clear
        cmpa #11
        beq runtime_clear_bottom
        cmpa #29
        beq runtime_clear_line
        ldaa text_width
        cmpa #2
        bcs char_emit
        deca
        staa text_padding
char_pad:
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bne char_pad
char_emit:
        ldaa output_char
        jsr screen_putc
        jmp vm_step
runtime_clear:
        jsr screen_clear
        jmp vm_step
runtime_clear_bottom:
        ldx screen_pos
clear_bottom_loop:
        cpx #screen_end
        beq clear_bottom_done
        ldaa #' '
        staa 0,x
        inx
        bra clear_bottom_loop
clear_bottom_done:
        jmp vm_step
runtime_clear_line:
        ldaa #40
        suba cursor_x
        staa text_padding
        ldx screen_pos
clear_line_loop:
        tst text_padding
        beq clear_line_done
        ldaa #' '
        staa 0,x
        inx
        dec text_padding
        bra clear_line_loop
clear_line_done:
        jmp vm_step
runtime_string:
        jsr pop                 ; width
        ldaa value+1
        staa text_width
        jsr pop                 ; Pascal string pointer
        ldx value
        stx string_ptr
        jsr pop                 ; file variable
        jmp menu_notice_check
runtime_string_body:
        ldab 0,x
        stab ab_count
        ldaa text_width
        suba ab_count
        bcs string_loop
        staa text_padding
string_pad:
        tst text_padding
        beq string_loop
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bra string_pad
string_loop:
        tst ab_count
        beq string_done
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        jsr screen_putc
        dec ab_count
        bra string_loop
string_done:
        jmp vm_step
runtime_substring:
        jsr pop
        ldaa value+1
        staa string_limit
        jsr pop
        ldaa value+1
        deca
        staa string_index
        jsr pop
        ldx value
        stx string_dst
        jsr pop
        ldx value
        stx string_ptr
        ldaa 0,x
        suba string_index
        bcs substring_empty
        beq substring_empty
        cmpa string_limit
        bcs substring_length
        ldaa string_limit
substring_length:
        staa ab_count
        ldx string_dst
        staa 0,x
        ldx string_ptr
        ldab string_index
substring_seek:
        tstb
        beq substring_copy
        inx
        decb
        bra substring_seek
substring_copy:
        tst ab_count
        beq substring_done
        inx
        ldaa 0,x
        stx string_ptr
        ldx string_dst
        inx
        stx string_dst
        staa 0,x
        ldx string_ptr
        dec ab_count
        bra substring_copy
substring_empty:
        ldx string_dst
        clr 0,x
substring_done:
        jmp vm_step
runtime_goto:
        jsr pop                 ; y (zero based)
        ldaa value+1
        staa cursor_y
        jsr pop                 ; x (zero based)
        ldaa value+1
        staa cursor_x
        jsr screen_goto
        jmp vm_step
screen_goto:
        ldx #screen_base
        ldab cursor_y
goto_row:
        tstb
        beq goto_column
        stx screen_pos
        ldaa screen_pos+1
        adda #40
        staa screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        ldx screen_pos
        decb
        bra goto_row
goto_column:
        stx screen_pos
        ldaa screen_pos+1
        adda cursor_x
        staa screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        rts
runtime_newline:
        jsr pop                 ; file variable
        ldaa #40
        suba cursor_x
        staa screen_delta
        ldab screen_pos+1
        addb screen_delta
        stab screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        clr cursor_x
        inc cursor_y
        jmp vm_step
