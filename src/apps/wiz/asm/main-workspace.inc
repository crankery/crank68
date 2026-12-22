unsupported:
        ldx #unsupported_text
        jsr emit_text
        ldaa sid
        jsr emit_hex_byte
        ldx #unsupported_proc
        jsr emit_text
        ldaa proc
        jsr emit_hex_byte
        ldx #unsupported_next
        jsr emit_text
        ldx pc
        stx value
        jsr emit_hex_word
        ldx #unsupported_op
        jsr emit_text
        ldaa opcode
        jsr emit_hex_byte
        ldx #unsupported_end
        jsr emit_text
        jmp failed
failed:
        tst ansi_mode
        beq failed_text_emit
        ldx #ansi_cursor_show
        jsr emit_text
failed_text_emit:
        ldx #failed_text
        jsr pstrng
        lds flex_sp
        jmp warms
screen_header: .ascii "\r\nW68 SCREEN\r\n"
        .byte 4
unsupported_text: .ascii "\r\nW68: unsupported seg="
        .byte 4
unsupported_proc: .ascii " proc="
        .byte 4
unsupported_next: .ascii " next="
        .byte 4
unsupported_op: .ascii " op="
        .byte 4
unsupported_end: .ascii "\r\n"
        .byte 4
failed_text: .ascii "\r\nW68: stopped\r\n"
        .byte 4
; Keep the workspace at its existing address while using part of the
; reserved command padding for resident helpers.
guest_alias_gap:
dispatch_absolute:
        cmpa #0x80              ; ABI, integer absolute value
        beq op_abi
        jmp unsupported
op_abi:
        jsr pop
        tst value
        bpl abi_positive
        jmp ngi_negate
abi_positive:
        jmp push_loop

ansi_maze_footer:
        ldaa #25
        ldab #1
        jsr ansi_pos
        ldx #ansi_controls
        jsr emit_text
        ; These are the same signed counters RUNNER uses for LIGHT and PROTECT.
        ldaa globals+29         ; global 15, MILWA or LOMILWA
        bmi ansi_maze_protect
        oraa globals+28
        beq ansi_maze_protect
        ldx #ansi_light_text
        jsr emit_text
ansi_maze_protect:
        ldaa globals+31         ; global 16, MAPORFIC
        bmi ansi_maze_footer_done
        oraa globals+30
        beq ansi_maze_footer_done
        ldx #ansi_protect_text
        jsr emit_text
ansi_maze_footer_done:
        jmp ansi_debug_state
ansi_light_text: .ascii "  LIGHT"
        .byte 4
ansi_protect_text: .ascii "  PROTECT"
        .byte 4

; A guest preview belongs to the segment that printed it.
ansi_scene_preview:
        ldaa text_preview_sid
        beq ansi_scene_preview_done
        cmpa party_caller_sid
        bne ansi_scene_preview_done
        ldaa #20
        ldab #1
        jsr ansi_pos
        ldx #text_preview
        jmp emit_text
ansi_scene_preview_done:
        rts
message_stage: .space 40,32
message_text_ptr: .word 0
message_text_length: .byte 0
message_action_ptr: .word 0
combat_choice_labels:
        .ascii "FFIGHTPPARRYSSPELLRRUN  UUSE  "
        .byte 0
message_combat_choice:
        ldaa input_context
        cmpa #3
        bne message_choice_done
        ldx #combat_choice_labels
message_choice_find:
        ldaa 0,x
        beq message_choice_done
        inx
        cmpa last_key
        bne message_choice_next
        jmp message_choice_label
message_choice_next:
        ldab #5
message_choice_skip:
        inx
        decb
        bne message_choice_skip
        bra message_choice_find
message_choice_done:
        rts
ansi_maze_footer_end:
        .space 224-(ansi_maze_footer_end-guest_alias_gap),0
flex_sp: .word 0
fixture_mode: .byte 0
maze_map_mode: .byte 0
maze_map_dark: .byte 0
maze_map_count: .byte 0
maze_map_row: .byte 0
maze_map_remaining: .byte 0
maze_map_cells: .space 18,0
load_dest: .word 0
load_left: .word 0
overlay_sid: .byte 0
overlay_size: .word 0
sid: .byte 0
proc: .byte 0
pc: .word 0
base: .word 0
frame_count: .byte 0
frame_ptr: .word 0
frame_next: .word 0
lex_parent: .word 0
next_lex_parent: .word 0
scope_ptr: .word 0
caller_attr: .word 0
scope_count: .byte 0
call_kind: .byte 0
target_sid: .byte 0
target_proc: .byte 0
vm_sp: .word 0
value: .word 0
operand: .word 0
address: .word 0
hgr_count_ptr: .word 0
lookup_ptr: .word 0
attr_ptr: .word 0
case_low: .byte 0
case_high: .byte 0
local_bytes: .word 0
params_bytes: .word 0
param_dest: .word 0
param_count: .byte 0
clear_left: .word 0
compare_rhs: .word 0
compare_temp: .word 0
ix_pointer: .word 0
ixp_ptr: .word 0
ixp_index: .word 0
ixp_per: .byte 0
ixp_bits: .byte 0
ixp_quotient: .byte 0
bit_shift: .byte 0
bit_count: .byte 0
bit_mask: .word 0
bit_value: .word 0
bit_ptr: .word 0
decimal_value: .word 0
decimal_table_ptr: .word 0
decimal_out_ptr: .word 0
decimal_buffer: .space 6,0
decimal_count: .byte 0
decimal_digit: .byte 0
decimal_started: .byte 0
decimal_places_left: .byte 0
string_index: .byte 0
division_sign: .byte 0
dividend_sign: .byte 0
division_mode: .byte 0
return_count: .byte 0
return_value: .word 0
copy_src: .word 0
copy_dst: .word 0
copy_left: .word 0
copy_offset: .word 0
scenario_block: .word 0
scenario_skip: .word 0
scenario_mode: .byte 0
scenario_file: .byte 0
resource_ptr: .word 0
resource_arg_ptr: .word 0
resource_count: .byte 0
resource_site_delta: .byte 0
hex_input: .byte 0
emit_ptr: .word 0
rng_seed: .byte 0x12,0x34,0x56,0x78
compare_lhs_hi: .byte 0
comparison_strict: .byte 0
compare_count: .byte 0
string_inverse: .byte 0
jump_byte: .byte 0
levels: .byte 0
opcode: .byte 0
call_sid: .byte 0
call_proc: .byte 0
string_ptr: .word 0
string_dst: .word 0
string_limit: .byte 0
ab_count: .byte 0
text_width: .byte 0
text_padding: .byte 0
output_char: .byte 0
cursor_x: .byte 0
cursor_y: .byte 0
screen_pos: .word 0
screen_print_ptr: .word 0
screen_rows: .byte 0
screen_delta: .byte 0
maze_ready: .byte 0
maze_depth: .byte 0
maze_inset: .byte 0
maze_far: .byte 0
maze_clip_left: .byte 1
maze_clip_right: .byte 40
maze_wall_left: .byte 0
maze_wall_right: .byte 0
maze_draw_row: .byte 0
maze_print_ptr: .word 0
ansi_mode: .byte 0
text_preview_sid: .byte 0
text_preview: .space 40,32
        .byte 4
ansi_row: .byte 0
ansi_column: .byte 0
ansi_number_value: .byte 0
ansi_saved_x: .word 0
last_key: .byte 0
input_context: .byte 0
previous_x: .byte 0
previous_y: .byte 0
ansi_busy: .byte 0
code_copy_src: .word 0
code_copy_dst: .word 0
code_copy_left: .word 0
apple_window_y: .byte 0
keyboard_dest: .word 0
file_fcb: .space 320,0

menu_message_start:
        ldx #message_end-160
        ldaa #21
menu_message_skip:
        cmpa menu_message_row
        bcc menu_message_start_done
        ldab #40
menu_message_skip_byte:
        inx
        decb
        bne menu_message_skip_byte
        inca
        bra menu_message_skip
menu_message_start_done:
        rts
app_end:
