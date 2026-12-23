; Startup-only code and art. The first demand load can reuse this space.
        .org overlay_base
splash_show:
        ldx #ansi_cursor_hide
        jsr emit_text
        ldx #ansi_clear
        jsr emit_text
        ldaa #1
        staa ansi_row
        ldx #splash_art
splash_row:
        ldaa ansi_row
        ldab #1
        jsr ansi_pos
splash_character:
        cpx #splash_art_end
        beq splash_footer
        ldaa 0,x
        inx
        cmpa #10
        beq splash_next_row
        jsr outch
        bra splash_character
splash_next_row:
        inc ansi_row
        cpx #splash_art_end
        bne splash_row
splash_footer:
        ldaa #21
        ldab #19
        jsr ansi_pos
        ldx #splash_original_credit
        jsr emit_text
        ldaa #22
        ldab #16
        jsr ansi_pos
        ldx #splash_port_credit
        jsr emit_text
        .ifdef WIZARDRY_II
        ldaa #23
        ldab #30
        jsr ansi_pos
        ldx #splash_scenario_title
        jsr emit_text
        .endif
        ldaa #24
        ldab #30
        jsr ansi_pos
        ldx #splash_prompt
        jsr emit_text
splash_wait:
        jsr 0xbf00
        ldx #ansi_clear
        jmp emit_text
splash_original_credit: .ascii "by Andrew Greenberg and Robert Woodhead 1981"
        .byte 4
splash_port_credit: .ascii "Motorola 6800 Flex 2 Version by Dave Hamilton 2026"
        .byte 4
splash_prompt: .ascii "Press any key to enter"
        .byte 4
        .ifdef WIZARDRY_II
splash_scenario_title: .ascii "The Knight of Diamonds"
        .byte 4
        .endif
splash_art:
        .incbin "assets/splash.txt"
splash_art_end:
