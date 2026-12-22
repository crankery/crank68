guest_call:
        ; Native WIZARDRY entry points used by the Castle route.
        ldaa call_sid
        cmpa #1
        beq native_check
        jmp call_regular
native_check:
        ldaa call_proc
        cmpa #23
        beq native_text
        cmpa #26
        bne native_check_27
        jmp native_window
native_check_27:
        cmpa #27
        bne native_check_28
        jmp native_line
native_check_28:
        cmpa #28
        bne native_not28
        jmp native_random
native_not28:
        cmpa #30
        bne native_check_31
        jmp native_window
native_check_31:
        cmpa #31
        beq native_device
        cmpa #32
        bne native_check_regular
        jmp native_glyph
native_check_regular:
        jmp native_extra
native_text:
        tst ansi_mode
        beq native_text_done
        jsr combat_capture_actor
        ldx vm_sp
        dex
        dex
        ldx 0,x
        stx string_ptr
        jsr graphics_check_text
        ldx string_ptr
        ldab 0,x
        cmpb #12
        bcs native_text_done
        cmpb #40
        bhi native_text_done
        stab ab_count
native_text_validate:
        inx
        ldaa 0,x
        cmpa #32
        bcs native_text_done
        cmpa #127
        bcc native_text_done
        decb
        bne native_text_validate
        ldx #text_preview
        ldab #40
native_text_blank:
        ldaa #' '
        staa 0,x
        inx
        decb
        bne native_text_blank
        ldaa #4
        staa 0,x
        ldx #text_preview
        stx string_dst
native_text_loop:
        tst ab_count
        beq native_text_ready
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        ldx string_dst
        staa 0,x
        inx
        stx string_dst
        dec ab_count
        bra native_text_loop
native_text_ready:
        ldaa sid
        staa text_preview_sid
native_text_done:
        jmp call_regular
native_device:
        jsr graphics_set_cursor
        ldx #resource_p31
        stx resource_ptr
        ldaa #2
        staa resource_count
        jsr resource_emit
        jsr pop
        jsr pop
        jmp vm_step
native_window:
        ldaa call_proc
        cmpa #30
        bne native_window_skip_clear
        jsr graphics_clear_rect
native_window_skip_clear:
        ldaa call_proc
        cmpa #26
        beq native_window_graphics
        ldx #resource_p30
        bra native_window_label
native_window_graphics:
        ldaa sid
        jsr portrait_select
        ldx #resource_p26
native_window_label:
        stx resource_ptr
        ldaa #4
        staa resource_count
        jsr resource_emit
        jsr pop
        jsr pop
        jsr pop
        jsr pop
        jmp vm_step
native_line:
        ldx #resource_p27
        stx resource_ptr
        ldaa #5
        staa resource_count
        jsr resource_emit
        jsr pop
        jsr pop
        jsr pop
        jsr pop
        jsr pop
        jmp vm_step
native_glyph:
        jsr graphics_put_glyph
        ldx #resource_p32
        stx resource_ptr
        ldaa #1
        staa resource_count
        jsr resource_emit
        jsr pop
        jmp vm_step
native_random:
        jsr pop
        jsr pop
        ldab #8
native_random_round:
        asl rng_seed+3
        rol rng_seed+2
        rol rng_seed+1
        rol rng_seed
        ldaa rng_seed
        eora rng_seed+3
        anda #0x80
        beq native_random_next
        inc rng_seed+3
native_random_next:
        decb
        bne native_random_round
        ldaa rng_seed+3
        lsra
        staa value
        ldaa rng_seed+1
        staa value+1
        jmp push_loop
resource_emit:
        ldx resource_ptr
        jsr resource_prefix
        bcc resource_emit_site
        rts
resource_emit_site:
        ldaa sid
        jsr emit_hex_byte
        ldaa #':'
        jsr outch
        ldaa proc
        jsr emit_hex_byte
        ldaa #':'
        jsr outch
        ldaa #2
        staa resource_site_delta
        ldaa opcode
        cmpa #0xcd
        bne resource_site_ready
        inc resource_site_delta
resource_site_ready:
        ldaa pc+1
        suba resource_site_delta
        staa value+1
        ldaa pc
        sbca #0
        staa value
        jsr emit_hex_word
        ldx #resource_args
        jsr emit_text
        ldx vm_sp
        ldab resource_count
resource_arg_seek:
        tstb
        beq resource_arg_start
        dex
        dex
        decb
        bra resource_arg_seek
resource_arg_start:
        stx resource_arg_ptr
resource_arg_loop:
        ldx resource_arg_ptr
        ldaa 0,x
        staa value
        ldaa 1,x
        staa value+1
        inx
        inx
        stx resource_arg_ptr
        jsr emit_hex_word
        dec resource_count
        beq resource_finish
        ldaa #','
        jsr outch
        bra resource_arg_loop
resource_finish:
        jmp resource_suffix
resource_disk_emit:
        tst party_file
        bne resource_party_write
        tst scenario_mode
        beq resource_disk_read
        ldx #resource_disk_write
        bra resource_disk_prefix
resource_disk_read:
        ldaa scenario_file
        beq resource_scenario_read
        deca
        bne resource_messages_read
        ldx #resource_disk_directory
        bra resource_disk_prefix
resource_messages_read:
        ldx #resource_disk_messages
        bra resource_disk_prefix
resource_scenario_read:
        ldx #resource_disk_read_text
        bra resource_disk_prefix
resource_party_write:
        ldx #resource_party_disk_write
resource_disk_prefix:
        jsr resource_prefix
        bcs resource_done
        ldx scenario_block
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx load_left
        stx value
        jsr emit_hex_word
        jmp resource_suffix
resource_asset_emit:
        ldx #resource_asset
        jsr resource_prefix
        bcs resource_done
        ldaa call_sid
        jsr emit_hex_byte
        jmp resource_suffix
resource_prefix:
        tst ansi_mode
        beq resource_prefix_plain
        jsr ansi_activity
        sec
        rts
resource_prefix_plain:
        jsr emit_text
        clc
resource_done:
        rts
ansi_activity:
        tst ansi_busy
        bne resource_done
        inc ansi_busy
        jsr ansi_busy_pos
        ldaa #'*'
        jmp outch
ansi_busy_pos:
        ldaa #25
        ldab #65
        jmp ansi_pos
resource_suffix:
        ldx #resource_end
        jmp emit_text
emit_text:
        stx emit_ptr
emit_text_loop:
        ldx emit_ptr
        ldaa 0,x
        cmpa #4
        beq emit_text_done
        inx
        stx emit_ptr
        jsr outch
        bra emit_text_loop
emit_text_done:
        rts
emit_hex_byte:
        staa hex_input
        lsra
        lsra
        lsra
        lsra
        jsr emit_hex_nibble
        ldaa hex_input
        anda #15
emit_hex_nibble:
        tab
        ldx #hex_digits
hex_seek:
        tstb
        beq hex_found
        inx
        decb
        bra hex_seek
hex_found:
        ldaa 0,x
        jmp outch
hex_digits: .ascii "0123456789ABCDEF"
resource_p26: .ascii "\r\n[RESOURCE graphics.WIZARDRY_P26 site="
        .byte 4
resource_p27: .ascii "\r\n[RESOURCE graphics.WIZARDRY_P27 site="
        .byte 4
resource_p30: .ascii "\r\n[RESOURCE device.WIZARDRY_P30 site="
        .byte 4
resource_p31: .ascii "\r\n[RESOURCE device.WIZARDRY_P31 site="
        .byte 4
resource_p32: .ascii "\r\n[RESOURCE graphics.WIZARDRY_P32 site="
        .byte 4
resource_args: .ascii " args="
        .byte 4
resource_end: .ascii "]\r\n"
        .byte 4
resource_disk_read_text: .ascii "\r\n[RESOURCE disk.read file=W68SCEN.DAT block="
        .byte 4
resource_disk_directory: .ascii "\r\n[RESOURCE disk.read file=W68DIR.DAT block="
        .byte 4
resource_disk_messages: .ascii "\r\n[RESOURCE disk.read file=W68MESGS.DAT block="
        .byte 4
resource_disk_write: .ascii "\r\n[RESOURCE disk.write file=W68SCEN.DAT block="
        .byte 4
resource_disk_bytes: .ascii " bytes="
        .byte 4
resource_asset: .ascii "\r\n[RESOURCE asset.W68 segment="
        .byte 4
resource_hgr: .ascii "\r\n[RESOURCE graphics.HGR dst="
        .byte 4
hgr_one_byte: .ascii "0001"
        .byte 4
hgr_two_bytes: .ascii "0002"
        .byte 4
