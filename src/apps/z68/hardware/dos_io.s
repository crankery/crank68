; Console adapter for the shared Z68 interpreter. SWI itself preserves X.
getc:
        pshb
        stx dos_getc_x
        ldx #dos_input_request
        ldaa #dos_read
        swi
        ldx dos_getc_x
        pulb
        ldaa dos_console_byte
        anda #0x7f
        rts

outch:
        psha
        pshb
        stx dos_output_x
        staa dos_console_byte
        ldx #dos_output_request
        ldaa #dos_write
        swi
        ldx dos_output_x
        pulb
        pula
        rts

pstrng:
        jsr pcrlf
dos_put_string:
        ldaa 0,x
        cmpa #4
        beq dos_put_string_done
        jsr outch
        inx
        bra dos_put_string
dos_put_string_done:
        rts

pcrlf:
        psha
        ldaa #13
        jsr outch
        ldaa #10
        jsr outch
        pula
        rts

outhex:
        ldaa 0,x
        psha
        lsra
        lsra
        lsra
        lsra
        bsr dos_hex_digit
        pula
dos_hex_digit:
        anda #15
        adda #'0'
        cmpa #'9'
        bls dos_hex_send
        adda #7
dos_hex_send:
        jmp outch

warms:
        rts

dos_console_byte:   .byte 0
dos_getc_x:         .word 0
dos_output_x:      .word 0
dos_input_request: .byte 0
                   .word dos_console_byte,1
dos_output_request:.byte 1
                   .word dos_console_byte,1
