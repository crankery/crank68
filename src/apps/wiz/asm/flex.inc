; One demand-loaded overlay. All segment file reads go through FLEX FMS.
ensure_segment:
        ldaa call_sid
        cmpa #1
        beq segment_ready
        cmpa overlay_sid
        beq segment_ready
        cmpa #7
        bcs segment_bad
        cmpa #21
        bcc segment_bad
        suba #7
        tab
        ldx #segment_sizes
size_seek:
        tstb
        beq size_found
        inx
        inx
        decb
        bra size_seek
size_found:
        ldaa 0,x
        staa overlay_size
        ldaa 1,x
        staa overlay_size+1
        ldx overlay_size
        jsr native_overlay_size
        stx load_left
        ldx #overlay_base
        stx load_dest
        jsr load_segment
        bcs segment_bad
        ldaa call_sid
        cmpa #11
        bne segment_no_copy
        ldx #overlay_base
        stx code_copy_src
        ldx #code11_base
        stx code_copy_dst
        ldx overlay_size
        stx code_copy_left
        jsr copy_code
segment_no_copy:
        ldaa call_sid
        staa overlay_sid
segment_ready:
        clc
        rts
segment_bad:
        sec
        rts
copy_code:
code_copy_loop:
        ldx code_copy_src
        ldaa 0,x
        inx
        stx code_copy_src
        ldx code_copy_dst
        staa 0,x
        inx
        stx code_copy_dst
        ldx code_copy_left
        dex
        stx code_copy_left
        bne code_copy_loop
        rts

; Segment IDs 7-20 in file order. Each is < 8 KiB, so one fits the overlay.
segment_sizes:
        .ifdef WIZARDRY_II
        .word 7794,7476,6122,50,1736,cutil_size,196
        .word 4942,3650,5710,3570,6270,4744,runner_size
        .else
        .word 7766,7012,5588,50,1584,cutil_size,196
        .word 4740,3486,5736,5900,6334,5034,runner_size
        .endif

; FMS sequential byte reads from the drive holding the W68 data files.
        .ifndef W68_DATA_DRIVE
        .equ W68_DATA_DRIVE, 1
        .endif
init_file_fcb:
        ldx #file_fcb
        ldab #0
clear_fcb:
        clr 0,x
        inx
        decb
        bne clear_fcb
        ldab #64
clear_fcb_tail:
        clr 0,x
        inx
        decb
        bne clear_fcb_tail
        ldx #0x5736             ; W6
        stx file_fcb+4
        ldaa #'8'
        staa file_fcb+6
        ldx #0x4441             ; DA
        stx file_fcb+12
        ldaa #'T'
        staa file_fcb+14
        ldaa #W68_DATA_DRIVE
        staa file_fcb+3
        rts
load_segment:
        jsr resource_asset_emit
        jsr init_file_fcb
        ldaa call_sid
        cmpa #10
        bcs name_one_digit
        suba #10
        cmpa #10
        bcs name_ten
        suba #10
        ldab #'2'
        bra name_tens_ready
name_ten:
        ldab #'1'
name_tens_ready:
        stab file_fcb+7
        adda #'0'
        staa file_fcb+8
        bra name_done
name_one_digit:
        adda #'0'
        staa file_fcb+7
name_done:
        ldaa #1
        staa file_fcb
        ldx #file_fcb
        jsr fms
        bne load_error
        ldaa #0xff
        staa file_fcb+59
load_loop:
        ldaa load_left
        oraa load_left+1
        beq load_close
        clr file_fcb
        ldx #file_fcb
        jsr fms
        bne load_error
        ldx load_dest
        staa 0,x
        inx
        stx load_dest
        ldaa load_left+1
        suba #1
        staa load_left+1
        ldaa load_left
        sbca #0
        staa load_left
        bra load_loop
load_close:
        ldaa #4
        staa file_fcb
        ldx #file_fcb
        jsr fms
        bne load_error
        clc
        rts
load_error:
        sec
        rts
csp_unitread:
        clr scenario_mode
        bra csp_unitio
csp_unitwrite:
        ldaa #1
        staa scenario_mode
csp_unitio:
        jsr pop                 ; mode
        jsr pop                 ; block
        ldx value
        stx scenario_block
        jsr pop                 ; size
        ldx value
        stx load_left
        jsr pop                 ; offset
        ldx value
        stx operand
        jsr pop                 ; pointer
        ldaa value+1
        adda operand+1
        staa load_dest+1
        ldaa value
        adca operand
        staa load_dest
        jsr pop                 ; unit
        ldaa value+1
        cmpa #2
        beq unit_keyboard
        cmpa #4
        bne unit_bad_early
        jsr scenario_read
        bcs unit_bad_early
        jmp vm_step
unit_bad_early:
        jmp unit_bad
unit_keyboard:
        tst scenario_mode
        beq keyboard_read_allowed
        jmp unit_bad
keyboard_read_allowed:
        ldx load_left
        cpx #1
        beq keyboard_size_ok
        jmp unit_bad
keyboard_size_ok:
        ldx load_dest
        stx keyboard_dest
        clr input_context
        ldx frame_ptr
        ldab #frame_size
keyboard_caller_back:
        dex
        decb
        bne keyboard_caller_back
        ldaa 0,x
        cmpa #12
        beq keyboard_check_combat
        cmpa #20
        bne keyboard_context_done
        ldaa 1,x
        cmpa #stairs_proc
        bne keyboard_check_runner
        ldaa #1
        staa input_context
        bra keyboard_context_done
keyboard_check_runner:
        cmpa #runner_input_proc
        bne keyboard_context_done
        ldaa #2
        staa input_context
        bra keyboard_context_done
keyboard_check_combat:
        ldaa 1,x
        cmpa #2
        bne keyboard_context_done
        ldaa #3
        staa input_context
keyboard_context_done:
        jsr party_maintain
        tst ansi_mode
        beq keyboard_plain
        jsr ansi_render
        bra input_wait
keyboard_plain:
        ldx #screen_header
        jsr emit_text
        jsr screen_print
        tst maze_ready
        beq input_wait
        jsr maze_print
input_wait:
        jsr 0xbf00
        cmpa #'a'
        bcs input_store
        cmpa #'z'
        bhi input_store
        suba #32
input_store:
        tst ansi_mode
        beq input_guest_key
        ldab input_context
        cmpb #2
        bne input_guest_key
        cmpa #'V'
        beq input_maze_view
        cmpa #'?'
        bne input_maze_command
        jsr maze_help_show
        bra input_maze_redraw
input_maze_view:
        com maze_map_mode
input_maze_redraw:
        jsr ansi_render
        bra input_wait
input_maze_command:
        cmpa #13
        bne input_maze_action
        staa last_key
        jsr message_clear
        bra input_maze_redraw
input_maze_action:
        clr graphics_special_pending
input_guest_key:
        staa last_key
        ldaa globals+maze_east
        staa previous_x
        ldaa globals+maze_north
        staa previous_y
        ldaa last_key
        ldx keyboard_dest
        staa 0,x
        jsr ansi_clear_prompt
        jmp input_ack
unit_bad:
        jmp unsupported
scenario_read:
        ; Both supported images put the start of data below block 256 and
        ; the message table above it. Each file spans fewer than 128 blocks.
        ldab scenario_block
        ldaa scenario_block+1
        tstb
        beq scenario_check_low
        decb
        bne scenario_bad_block
        cmpa #<messages_first
        bcc scenario_check_messages
        adda #256-scenario_first
        bra scenario_select
scenario_check_low:
        cmpa #scenario_first
        bcc scenario_low_data
        cmpa #6
        bcc scenario_bad_block
        incb                   ; W68DIR.DAT
        bra scenario_read_only
scenario_low_data:
        suba #scenario_first
        bra scenario_select
scenario_check_messages:
        cmpa #<messages_end
        bcc scenario_bad_block
        ldab #2
        suba #<messages_first
scenario_read_only:
        tst scenario_mode
        bne scenario_bad_block
scenario_select:
        asla
        staa scenario_skip
        clr scenario_skip+1
        stab scenario_file
        bra scenario_prepare
scenario_bad_block:
        jmp scenario_error
scenario_prepare:
        jsr resource_disk_emit
        jsr init_file_fcb
        ldaa #1
        tst scenario_mode
        beq scenario_open_read
        ldaa #3
scenario_open_read:
        staa file_fcb
        ldaa scenario_file
        beq scenario_name_data
        deca
        bne scenario_name_messages
        ldx #0x4449             ; DI
        stx file_fcb+7
        ldaa #'R'
        staa file_fcb+9
        bra scenario_open
scenario_name_messages:
        ldx #0x4d45             ; ME
        stx file_fcb+7
        ldx #0x5347             ; SG
        stx file_fcb+9
        ldaa #'S'
        staa file_fcb+11
        bra scenario_open
scenario_name_data:
        tst party_file
        beq scenario_name_scenario
        ldx #0x5041             ; PA
        stx file_fcb+7
        ldx #0x5254             ; RT
        stx file_fcb+9
        ldaa #'Y'
        staa file_fcb+11
        bra scenario_open
scenario_name_scenario:
        ldx #0x5343             ; SC
        stx file_fcb+7
        ldx #0x454e             ; EN
        stx file_fcb+9
scenario_open:
        ldx #file_fcb
        jsr fms
        beq scenario_opened
        jmp scenario_error
scenario_opened:
        ldaa #0xff
        staa file_fcb+59
        tst scenario_mode
        bne scenario_skip_loop
        jmp scenario_seek_read
scenario_skip_loop:
        ldaa scenario_skip
        oraa scenario_skip+1
        beq scenario_load
        clr file_fcb
        ldx #file_fcb
        jsr fms
        bne scenario_error
        ldaa scenario_skip+1
        suba #1
        staa scenario_skip+1
        ldaa scenario_skip
        sbca #0
        staa scenario_skip
        bra scenario_skip_loop
scenario_load:
        tst scenario_mode
        bne scenario_write_loop
        jmp load_loop
scenario_write_loop:
        ldx load_left
        cpx #0
        beq scenario_write_close
        tst file_fcb+34
        bne scenario_write_byte
        ldaa #15
        staa file_fcb
        ldx #file_fcb
        jsr fms
        bne scenario_error
scenario_write_byte:
        clr file_fcb
        ldx #file_fcb
        jsr fms
        bne scenario_error
        ldaa file_fcb+34
        deca
        staa file_fcb+35
        ldaa #18
        staa file_fcb
        ldx load_dest
        ldaa 0,x
        inx
        stx load_dest
        ldx #file_fcb
        jsr fms
        bne scenario_error
        ldx load_left
        dex
        stx load_left
        bra scenario_write_loop
scenario_write_close:
        jmp load_close
scenario_error:
        sec
        rts
