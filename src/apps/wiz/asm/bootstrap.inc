; UTILITIE_P24 has only two coordinate parameters and recurses over a
; 20-by-20 map. Keep three bytes per recursive return in the inactive CINIT
; code buffer. The overlay loader refills that buffer before CINIT runs.
        .org 0x0200
flood_call:
        ldaa sid
        cmpa #7
        bne flood_regular_call
        ldaa proc
        cmpa #24
        bne flood_regular_call
        ldaa call_proc
        cmpa #24
        bne flood_regular_call
        ldx flood_sp
        cpx #code11_base+1200
        beq flood_overflow
        ldaa pc+1
        staa 0,x
        ldx base
        ldaa 0,x
        ldab 2,x
        ldx flood_sp
        staa 1,x
        stab 2,x
        inx
        inx
        inx
        stx flood_sp
        ldx #0x0e58             ; UTILITIE_P24 entry
        stx pc
        jsr copy_params
        jmp vm_step
flood_overflow:
        jmp failed
flood_regular_call:
        jsr maze_prepare_call
        jmp call_segment_ready

flood_return:
        ldx flood_sp
        cpx #code11_base
        beq flood_regular_return
        dex
        dex
        dex
        stx flood_sp
        ldaa #0x0e              ; all four recursive continuation PCs
        staa pc
        ldaa 0,x
        staa pc+1
        ldaa 1,x
        ldab 2,x
        ldx base
        staa 0,x
        stab 2,x
        clr 1,x
        clr 3,x
        jmp vm_step
flood_regular_return:
        jsr fetch
        jmp return_decoded
flood_sp: .word code11_base

; RUNNER_P20 sends the direction as a separate string before the prompt.
stairs_capture:
        ldaa sid
        cmpa #20
        bne stairs_text
        ldaa proc
        cmpa #20
        bne stairs_text
        ldx pc
        cpx #0x08e7             ; just printed UP.
        bne stairs_check_down
        clr stairs_descending
        bra stairs_text
stairs_check_down:
        cpx #0x08f4             ; just printed DOWN.
        bne stairs_text
        ldaa #1
        staa stairs_descending
stairs_text:
        jmp graphics_check_begin
stairs_descending: .byte 0

ansi_stairs_title_ptr:
        ldx #ansi_stairs_title
        tst stairs_descending
        beq ansi_stairs_ptr_ready
        ldx #ansi_stairs_down_title
ansi_stairs_ptr_ready:
        rts
ansi_stairs_controls_ptr:
        ldx #ansi_stairs_controls
        tst stairs_descending
        beq ansi_stairs_ptr_ready
        ldx #ansi_stairs_down_controls
        rts
ansi_stairs_down_title: .ascii "STAIRS GOING DOWN"
        .byte 4
ansi_stairs_down_controls: .ascii "STAIRS: Y down  N stay in maze"
        .byte 4

; Leave four character rows for the farthest face so a door can still show.
maze_depths: .byte 0,3,4,5,6,7,8
maze_top_edges: .byte 92,'/'
maze_bottom_edges: .byte '/',92
maze_front_edges: .ascii "||"
maze_side_edges: .ascii "||"
maze_edge_chars: .word 0

        .org 0x0300
start:
        sts flex_sp
        clr fixture_mode
        clr ansi_mode
        bra common_start
castle_entry:
        sts flex_sp
        ldaa #1
        staa fixture_mode
        clr ansi_mode
        bra common_start
castle_ansi_entry:
        sts flex_sp
        ldaa #1
        staa fixture_mode
        staa ansi_mode
common_start:
        lds #0x9aff
        tst ansi_mode
        beq start_frame_init
        jsr splash_show
start_frame_init:
        clr text_preview_sid
        ldx #frames
        ldab #224
frame_init_loop:
        clr 0,x
        inx
        decb
        bne frame_init_loop
        clr maze_ready
        clr graphics_active
        clr graphics_ptr
        clr graphics_ptr+1
        clr last_key
        clr ansi_busy
        ldaa #1
        staa call_sid
        ldx #seg1base
        stx load_dest
        ldx #3410
        stx load_left
        jsr load_segment
        bcc start_loaded
        jmp startup_failed
start_loaded:
        ldx #seg1base
        stx code_copy_src
        ldx #code1_base
        stx code_copy_dst
        ldx #3410
        stx code_copy_left
        jsr copy_code
        ; Guest global frame and the first two consumed parameter words.
        ldx #globals
        stx base
        ldx #globals+3438
        stx frame_next
        ldx #eval_area
        stx vm_sp
        ldaa #1
        staa sid
        staa proc
        staa frame_count
        ldx #frames
        stx frame_ptr
        clr lex_parent
        clr lex_parent+1
        jsr proc_lookup
        bcs startup_failed
        tst fixture_mode
        beq normal_entry
        clr call_sid
        ldx #globals
        stx load_dest
        ldx #3438
        stx load_left
        jsr load_segment
        bcs startup_failed
        ldx load_dest
        stx frame_next
        ldx #0x076a
        stx pc
        bra entry_ready
normal_entry:
        jsr clear_locals
entry_ready:
        clr party_suspended
        clr party_file
        jsr party_pack
        jsr party_mark_saved
        ldaa #10
        staa apple_window_y
        jsr screen_clear
        jsr message_clear
        bra vm_step
startup_failed:
        jmp failed
