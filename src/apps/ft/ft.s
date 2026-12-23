; FT, a falling tetronimo game for Crank68 FLEX 2.
        .equ warms, 0xad03
        .equ acia_status, 0xe010
        .equ acia_data, 0xe011
        .equ sn76489, 0xe060
        .equ console_ticks, 0xbff8
        .equ width, 10
        .equ height, 20
        .equ row_stride, 32
        .equ desired, width
        .equ shown, width*2
        .equ first_row, 4
        .equ first_col, 6
        .equ preview_row, 6
        .equ preview_col, 34
        .equ stats_col, 39
        .equ fastest_level, 8
        .equ line_bytes, 3
        .equ score_bytes, 7
        .equ rotate_priority, 1
        .equ land_priority, 2
        .equ clear_priority, 3

        .ifndef SOUND_BOARD_REV
        .equ SOUND_BOARD_REV, 1
        .endif

        .org 0x0300
start:
        ldx console_ticks
        bne seed_ready
        ldx #1
seed_ready:
        stx rng
restart:
        jsr stop_music
        jsr silence_effect
        clr escape_state
        clr game_over
        ldx #lines
reset_game_ram:
        clr 0,x
        inx
        cpx #board_end
        bne reset_game_ram
        jsr draw_frame
        jsr draw_stats
        jsr random_piece
        staa next_shape
        jsr spawn
        jsr reset_dancer
        jsr start_music

main_loop:
        jsr wait_player_poll
        ldaa #101              ; About 10 ms in units of 100 CPU cycles.
        jsr advance_music
        jsr tick_sound
        jsr read_key
        cmpa #'Q'
        beq quit
        cmpa #3
        beq quit
        cmpa #'R'
        beq restart
        tst game_over
        bne main_loop
        cmpa #'S'
        beq fall_now
        cmpa #' '
        beq drop_now
        jsr handle_move
        dec gravity
        bne main_loop
fall_now:
        jsr step_down
        bra main_loop
drop_now:
        jsr hard_drop
        bra main_loop

quit:
        jsr stop_music
        jsr silence_effect
        ldx #screen_exit
        jsr print
        jmp warms

handle_move:
        cmpa #'A'
        beq move_left
        cmpa #'D'
        beq move_right
        cmpa #'W'
        beq rotate
        rts
move_left:
        jsr copy_position
        dec trial_x
        bra apply_move
move_right:
        jsr copy_position
        inc trial_x
        bra apply_move
rotate:
        jsr copy_position
        ; The square keeps the same orientation.
        ldaa shape
        cmpa #2
        beq move_done
        inc trial_turn
        ldaa trial_turn
        anda #3
        staa trial_turn
        jsr try_piece
        bcs move_done
        ldx #rotate_sound
        ldaa #rotate_priority
        jsr play_sound
        jmp draw_board
apply_move:
        jsr try_piece
        bcs move_done
        jmp draw_board
move_done:
        rts

step_down:
        jsr reload_gravity
        clr drop_distance
        jsr lower_piece
        bcs lock_piece
        jmp draw_board
hard_drop:
        clr drop_distance
drop_step:
        jsr lower_piece
        bcs lock_piece
        inc drop_distance
        bra drop_step
lower_piece:
        jsr copy_position
        inc trial_y
        jmp try_piece

lock_piece:
        ldaa shape
        ldx active_cells
        staa 0,x
        ldx active_cells+2
        staa 0,x
        ldx active_cells+4
        staa 0,x
        ldx active_cells+6
        staa 0,x
        jsr clear_rows
        jsr queue_dancer_jump
        jsr play_lock_sound
        jsr score_piece
        ; Fall through to promote the preview and generate a replacement.
spawn:
        jsr reload_gravity
        ldaa next_shape
        staa shape
        jsr random_piece
        staa next_shape
        ldaa #3
        staa trial_x
        clr trial_y
        clr trial_turn
        jsr try_piece
        bcc spawn_draw
        inc game_over
        jsr stop_music
        ldaa #standing_frame
        staa dancer_frame
        ldx #game_over_text
        jsr print
spawn_draw:
        jsr draw_preview
        jmp draw_board

play_lock_sound:
        ldx #clear_sound
        ldaa #clear_priority
        tst rows_cleared
        bne play_sound
        ldx #land_sound
        ldaa #land_priority
        tst drop_distance
        beq play_sound
        ldx #drop_sound

; Short effects advance during input polling. A lower-priority
; event cannot interrupt a sound that is already playing.
play_sound:
        cmpa sound_priority
        blo sound_done
        staa sound_priority
next_sound_step:
        ldaa 0,x
        beq silence_effect
        staa sound_ticks
        ldaa 1,x
        staa sound_writes
        inx
        inx
sound_write_step:
        ldaa 0,x
        jsr write_sound
        inx
        dec sound_writes
        bne sound_write_step
        stx sound_next
        rts

tick_sound:
        tst sound_ticks
        beq sound_done
        dec sound_ticks
        bne sound_done
        ldx sound_next
        bra next_sound_step
sound_done:
        rts

silence_effect:
        clr sound_ticks
        clr sound_priority
        ldaa #0xdf
        jsr write_sound
        ldaa #0xff
write_sound:
        .if SOUND_BOARD_REV=1
        ; Revision 1 connects TI D0 (MSB) to CPU D0 (LSB).
        ldab #8
        clr sound_byte
reverse_sound_bits:
        lsra
        rol sound_byte
        decb
        bne reverse_sound_bits
        ldaa sound_byte
        .endif
        staa sn76489
        rts

start_music:
        clr music_phase
        ldx #duet_loop
        bra music_packet

stop_music:
        clr music_ticks
        ldaa #0x9f
        jsr write_sound
        ldaa #0xbf
        jmp write_sound

; Charge elapsed CPU time in units of about 100 cycles. The foreground wait,
; board scans, and serial output all service music. Preserve B and X.
advance_music:
        tst music_ticks
        beq music_done
        adda music_phase
        bcs music_tick
        cmpa music_interval
        blo music_save_phase
music_tick:
        suba music_interval
        staa music_phase
        jsr tick_dancer
        dec music_ticks
        bne music_done
        pshb
        stx music_caller_x
        ldx music_next
        jsr music_packet
        ldx music_caller_x
        pulb
        rts
music_save_phase:
        staa music_phase
music_done:
        rts

; One packet gives the ticks until the next change and the PSG writes due now.
music_packet:
        ldaa 0,x
        bne music_duration
        ldx #duet_loop
        ldaa 0,x
music_duration:
        staa music_ticks
        ldaa 1,x
        staa music_writes
        inx
        inx
music_write:
        ldaa 0,x
        cmpa #0xe0
        blo music_send
        tst sound_priority     ; Effects have first use of the noise channel.
        bne music_next_write
music_send:
        jsr write_sound
music_next_write:
        inx
        dec music_writes
        bne music_write
        stx music_next
        rts

; The tens digit of the line count is the level until the speed caps.
reload_gravity:
        ldaa lines+1
        oraa lines+2
        bne gravity_fastest
        ldab lines
        lsrb
        lsrb
        lsrb
        lsrb
        cmpb #fastest_level
        blo gravity_lookup
gravity_fastest:
        ldab #fastest_level
gravity_lookup:
        ldx #gravity_delays
        tstb
        beq gravity_ready
gravity_index:
        inx
        decb
        bne gravity_index
gravity_ready:
        ldaa 0,x
        staa gravity
        ldaa music_intervals-gravity_delays,x
        staa music_interval
        rts

copy_position:
        ldx piece_x
        stx trial_x
        ldaa piece_turn
        staa trial_turn
        rts

; Try a position without disturbing the active piece on collision.
; On success, commit the position and the addresses of its four cells.
try_piece:
        ldaa shape
        jsr shape_address
        ldab trial_turn
        aslb
        aslb
        tstb
        beq trial_begin
trial_skip:
        inx
        decb
        bne trial_skip
trial_begin:
        ldaa #4
        staa blocks_left
        stx offsets_ptr
        ldx #trial_cells
        stx cells_ptr
trial_cell:
        ldx offsets_ptr
        ldaa 0,x
        inx
        stx offsets_ptr
        tab
        anda #15
        adda trial_x
        cmpa #width
        bhs collision
        psha
        tba
        lsra
        lsra
        lsra
        lsra
        adda trial_y
        cmpa #height
        bhs collision_x
        jsr board_row
        pulb
        tstb
        beq trial_test
trial_column:
        inx
        decb
        bne trial_column
trial_test:
        tst 0,x
        bne collision
        stx cell_address
        ldx cells_ptr
        ldaa cell_address
        ldab cell_address+1
        staa 0,x
        stab 1,x
        inx
        inx
        stx cells_ptr
        dec blocks_left
        bne trial_cell

        ldx trial_x
        stx piece_x
        ldaa trial_turn
        staa piece_turn
        ldx trial_cells
        stx active_cells
        ldx trial_cells+2
        stx active_cells+2
        ldx trial_cells+4
        stx active_cells+4
        ldx trial_cells+6
        stx active_cells+6
        clc
        rts
collision_x:
        pula
collision:
        sec
        rts

; A is the zero-based row. Return X = board + A * 32.
board_row:
        clrb
        asla
        rolb
        asla
        rolb
        asla
        rolb
        asla
        rolb
        asla
        rolb
        adda #<board
        adcb #>board
        stab row_address
        staa row_address+1
        ldx row_address
        rts

; Compact surviving rows from the bottom up, touching only settled cells.
clear_rows:
        clr rows_cleared
        ldaa #height-1
        staa read_row
        staa write_row
check_row:
        ldaa read_row
        jsr board_row
        ldab #width
check_cell:
        tst 0,x
        beq keep_row
        inx
        decb
        bne check_cell
        inc rows_cleared
        bra continue_clear
keep_row:
        ldaa read_row
        cmpa write_row
        beq keep_in_place
        jsr board_row
        stx copy_from
        ldaa write_row
        jsr board_row
        stx copy_to
        ldab #width
copy_cell:
        ldx copy_from
        ldaa 0,x
        inx
        stx copy_from
        ldx copy_to
        staa 0,x
        inx
        stx copy_to
        decb
        bne copy_cell
keep_in_place:
        dec write_row
continue_clear:
        dec read_row
        bpl check_row
blank_row:
        ldaa write_row
        bmi clear_done
        jsr board_row
        ldab #width
blank_cell:
        clr 0,x
        inx
        decb
        bne blank_cell
        dec write_row
        bra blank_row
clear_done:
        rts

; Score with the level before this piece's cleared rows are counted.
; The score, line count and working award use packed decimal, low byte first.
score_piece:
        ldaa rows_cleared
        oraa drop_distance
        bne score_begin
        rts
score_begin:
        ldx #award
        ldab #score_bytes
clear_award:
        clr 0,x
        inx
        decb
        bne clear_award
        ldx #line_points
        ldab rows_cleared
        beq base_ready
base_index:
        inx
        inx
        decb
        bne base_index
base_ready:
        ldaa drop_distance
        cmpa #10
        blo distance_ready
        adda #6                  ; Convert binary 10–19 to packed decimal.
distance_ready:
        adda 0,x
        daa
        staa award
        ldaa 1,x
        adca #0
        daa
        staa award+1
        jsr add_award            ; The +1 in (level + 1).

        ; Multiply by the level's digits, using the line count without
        ; its units digit. Shift the award one decimal place per digit.
        ldx #lines
        ldaa 0,x
        jsr add_award_high_digit
        ldaa lines+1
        oraa lines+2
        beq update_line_count
        ldx #lines+1
score_level_pair:
        stx line_digit_ptr
        jsr shift_award
        ldx line_digit_ptr
        ldaa 0,x
        anda #15
        jsr add_award_times
        jsr shift_award
        ldx line_digit_ptr
        ldaa 0,x
        jsr add_award_high_digit
        ldx line_digit_ptr
        inx
        cpx #lines+line_bytes
        bne score_level_pair

update_line_count:
        ldx #lines
        ldaa rows_cleared
        adda 0,x
        daa
        staa 0,x
        ldab #line_bytes-1
count_lines:
        inx
        ldaa 0,x
        adca #0
        daa
        staa 0,x
        decb
        bne count_lines
        jmp draw_stats

add_award_high_digit:
        lsra
        lsra
        lsra
        lsra
add_award_times:
        tsta
        beq award_done
        staa awards_left
award_repeat:
        jsr add_award
        dec awards_left
        bne award_repeat
award_done:
        rts

shift_award:
        ldaa #4
shift_award_bit:
        ldx #award
        ldab #score_bytes
        clc
shift_award_byte:
        rol 0,x
        inx
        decb
        bne shift_award_byte
        deca
        bne shift_award_bit
        rts

add_award:
        ldx #score
        ldab #score_bytes
        clc
add_award_byte:
        ldaa 0,x
        adca award-score,x
        daa
        staa 0,x
        inx
        decb
        bne add_award_byte
        rts

; One-based shape number in A. Each shape has 4 orientations of 4 bytes.
shape_address:
        deca
        asla
        asla
        asla
        asla
        adda #<shapes
        ldab #>shapes
        adcb #0
        stab shape_pointer
        staa shape_pointer+1
        ldx shape_pointer
        rts

; A 16-bit Galois LFSR, with rejection of the eighth three-bit value.
random_piece:
        lsr rng
        ror rng+1
        bcc random_sample
        ldaa rng
        eora #0xb4
        staa rng
random_sample:
        ldaa rng+1
        anda #7
        cmpa #7
        beq random_piece
        inca
        rts

; Nonblocking keyboard input. Accept plain letters, CSI arrows and SS3 arrows.
read_key:
        ldaa acia_status
        lsra
        bcc no_key
        ldaa acia_data
        anda #0x7f
        cmpa #27
        bne key_state
        ldaa #1
        staa escape_state
        bra no_key
key_state:
        ldab escape_state
        beq plain_key
        clr escape_state
        decb
        bne arrow_key
        cmpa #'['
        beq arrow_prefix
        cmpa #'O'
        bne plain_key
arrow_prefix:
        ldaa #2
        staa escape_state
        bra no_key
arrow_key:
        cmpa #'A'
        beq arrow_up
        cmpa #'B'
        beq arrow_down
        cmpa #'C'
        beq arrow_right
        cmpa #'D'
        bne no_key
        ldaa #'A'
        rts
arrow_up:
        ldaa #'W'
        rts
arrow_down:
        ldaa #'S'
        rts
arrow_right:
        ldaa #'D'
        rts
plain_key:
        cmpa #'a'
        blo key_ready
        cmpa #'z'
        bhi key_ready
        suba #32
key_ready:
        rts
no_key:
        clra
        rts

draw_frame:
        ldx #screen_enter
        jsr print
        ldaa #first_row
        staa screen_row
frame_row:
        ldaa screen_row
        ldab #first_col-1
        jsr position
        ldaa #'|'
        jsr outch
        ldaa screen_row
        ldab #first_col+2*width
        jsr position
        ldaa #'|'
        jsr outch
        inc screen_row
        ldaa screen_row
        cmpa #first_row+height
        blo frame_row
        rts

draw_stats:
        ldaa #19
        ldab #stats_col
        jsr position
        ldx #score+score_bytes-1
        ldab #score_bytes*2
        jsr print_bcd
        ldaa #20
        ldab #stats_col
        jsr position
        ldx #lines+line_bytes-1
        ldab #line_bytes*2
        jsr print_bcd
        ldaa #21
        ldab #stats_col
        jsr position
        ldx #lines+line_bytes-1
        ldab #line_bytes*2-1      ; The line count without its units digit.

; X points to the most significant byte. B is the number of digits to print.
print_bcd:
        clr digit_seen
bcd_pair:
        ldaa 0,x
        lsra
        lsra
        lsra
        lsra
        jsr print_bcd_digit
        decb
        beq bcd_done
        ldaa 0,x
        anda #15
        jsr print_bcd_digit
        dex
        decb
        bne bcd_pair
bcd_done:
        rts

print_bcd_digit:
        tsta
        bne emit_bcd_digit
        tst digit_seen
        bne emit_bcd_digit
        cmpb #1
        bne bcd_done
emit_bcd_digit:
        inc digit_seen
        adda #'0'
        jmp outch

draw_preview:
        ldaa #preview_row
        ldab #preview_col
        jsr position
        ldx #preview_blank
        jsr print
        ldaa #preview_row+1
        ldab #preview_col
        jsr position
        ldx #preview_blank
        jsr print

        ldaa next_shape
        jsr shape_address
        stx offsets_ptr
        ldaa #4
        staa blocks_left
preview_cell:
        ldx offsets_ptr
        ldaa 0,x
        inx
        stx offsets_ptr
        tab
        andb #15
        aslb
        addb #preview_col
        lsra
        lsra
        lsra
        lsra
        adda #preview_row
        jsr position
        ldaa next_shape
        jsr paint_cell
        dec blocks_left
        bne preview_cell
        jmp reset_style

; Compose each row from the settled grid and overlay the active cells.
; Send updates only for cells that differ from the terminal shadow.
draw_board:
        ldx #board
compose_row:
        ldab #width
compose_cell:
        ldaa 0,x
        staa desired,x
        inx
        decb
        bne compose_cell
        ldab #row_stride-width
compose_padding:
        inx
        decb
        bne compose_padding
        ldaa #4
        jsr advance_music
        cpx #board_end
        bne compose_row
        tst game_over
        bne scan_begin
        ldaa shape
        ldx active_cells
        staa desired,x
        ldx active_cells+2
        staa desired,x
        ldx active_cells+4
        staa desired,x
        ldx active_cells+6
        staa desired,x
scan_begin:
        ldaa #first_row
        staa screen_row
        ldx #board
scan_row:
        ldaa #first_col
        staa screen_col
scan_cell:
        ldaa desired,x
        cmpa shown,x
        beq scan_next
        staa shown,x
        psha
        stx scan_pointer
        ldaa screen_row
        ldab screen_col
        jsr position
        pula
        jsr paint_cell
        ldx scan_pointer
scan_next:
        inx
        inc screen_col
        inc screen_col
        ldaa screen_col
        cmpa #first_col+2*width
        blo scan_cell
        ldab #row_stride-width
scan_padding:
        inx
        decb
        bne scan_padding
        ldaa #5
        jsr advance_music
        inc screen_row
        cpx #board_end
        bne scan_row
        jmp reset_style

; ANSI output through the console ACIA. Service music even while a physical
; terminal is busy transmitting. Preserve the FLEX OUTCH register convention.
outch:
        tst dancer_partial
        beq write_console
        jsr suspend_dancer
write_console:
        psha
        pshb
        ldab #7
wait_for_transmit:
        ldaa acia_status
        bita #2
        bne transmit_char
        decb
        bne wait_for_transmit
        ldaa #1
        jsr advance_music
        ldab #7
        bra wait_for_transmit
transmit_char:
        pulb
        pula
        staa acia_data
        psha
        ldaa #1
        jsr advance_music
        pula
        rts

; Position the cursor at binary row A and column B.
position:
        pshb
        psha
        ldaa #27
        jsr outch
        ldaa #'['
        jsr outch
        pula
        jsr print_number
        ldaa #';'
        jsr outch
        pula
        jsr print_number
        ldaa #'H'
        jmp outch

print_number:
        ldab #'0'
number_tens:
        cmpa #10
        blo number_digits
        suba #10
        incb
        bra number_tens
number_digits:
        cmpb #'0'
        beq number_ones
        psha
        tba
        jsr outch
        pula
number_ones:
        adda #'0'
        jmp outch

; Emit one block as two spaces on the shape's ANSI background.
paint_cell:
        ldx #color_prefix
        psha
        jsr print
        pula
        adda #<colors
        ldab #>colors
        adcb #0
        stab color_pointer
        staa color_pointer+1
        ldx color_pointer
        ldaa 0,x
        jsr outch
        ldx #color_suffix
        bra print
reset_style:
        ldx #normal_style
print:
        ldaa 0,x
        beq print_done
        jsr outch
        inx
        bra print
print_done:
        rts

        .include "dancer_player.inc"

screen_enter:
        .byte 27
        .ascii "[0m"
        .byte 27
        .ascii "[2J"
        .byte 27
        .ascii "[?25l"
        .byte 27
        .ascii "[1;5HFT  /  FALLING TETRONIMOS"
        .byte 27
        .ascii "[3;5H+--------------------+"
        .byte 27
        .ascii "[24;5H+--------------------+"
        .byte 27
        .ascii "[4;32HNext"
        .byte 27
        .ascii "[10;32HArrows or A/D   Move"
        .byte 27
        .ascii "[11;32HUp or W         Rotate"
        .byte 27
        .ascii "[12;32HDown or S    Step down"
        .byte 27
        .ascii "[13;32HSpace           Drop"
        .byte 27
        .ascii "[15;32HR               Restart"
        .byte 27
        .ascii "[16;32HQ               Quit"
        .byte 27
        .ascii "[19;32HScore"
        .byte 27
        .ascii "[20;32HLines"
        .byte 27
        .asciz "[21;32HLevel"
screen_exit:
        .byte 27
        .ascii "[0m"
        .byte 27
        .ascii "[?25h"
        .byte 27
        .ascii "[2J"
        .byte 27
        .asciz "[H"
game_over_text:
        .byte 27
        .asciz "[23;32HGame over"
normal_style:
        .byte 27
        .asciz "[0m"
preview_blank:
        .asciz "        "
color_prefix:
        .byte 27
        .asciz "[4"
color_suffix:
        .asciz "m  "
colors:
        ; Empty (default), I blue, O yellow, T magenta, J cyan,
        ; L white, S green, Z red.
        .ascii "94356721"

; Packed decimal bases for clearing zero through four rows.
line_points:
        .byte 0x00,0x00, 0x40,0x00, 0x00,0x01, 0x00,0x03, 0x00,0x12
gravity_delays:
        .byte 55,45,36,28,21,15,10,5,1
music_intervals:
        ; About 80 BPM at level 0, rising to 100 BPM at level 8.
        .byte 232,226,221,215,209,204,198,192,188

; Duration in poll ticks, PSG byte count, then native PSG writes.
; A zero duration ends the effect and mutes tone 3 and noise.
rotate_sound:
        .byte 2,2,0xe5,0xfa, 0
land_sound:
        .byte 2,5,0xe6,0xf9,0xcd,0x1d,0xd8  ; C4
        .byte 2,4,0xfc,0xce,0x27,0xdb       ; G3
        .byte 0
drop_sound:
        .byte 2,5,0xe4,0xf8,0xcb,0x17,0xd6  ; E4
        .byte 4,5,0xe6,0xf9,0xc8,0x23,0xd8  ; A3
        .byte 2,4,0xfc,0xc2,0x35,0xdb       ; D3
        .byte 0
clear_sound:
        .byte 3,3,0xdf,0xe2,0xf7
        .byte 3,2,0xe1,0xf6
        .byte 4,2,0xe0,0xf8
        .byte 3,1,0xfb
        .byte 0

        .include "duet.inc"
        .include "dancer_data.inc"

; Clockwise orientations, normalized to the upper left.
; Each byte is a cell offset, with Y in the high nibble and X in the low.
shapes:
        ; I
        .byte 0x00,0x01,0x02,0x03,   0x00,0x10,0x20,0x30
        .byte 0x00,0x01,0x02,0x03,   0x00,0x10,0x20,0x30
        ; O
        .byte 0x00,0x01,0x10,0x11,   0x00,0x01,0x10,0x11
        .byte 0x00,0x01,0x10,0x11,   0x00,0x01,0x10,0x11
        ; T
        .byte 0x01,0x10,0x11,0x12,   0x00,0x10,0x11,0x20
        .byte 0x00,0x01,0x02,0x11,   0x01,0x10,0x11,0x21
        ; J
        .byte 0x00,0x10,0x11,0x12,   0x00,0x01,0x10,0x20
        .byte 0x00,0x01,0x02,0x12,   0x01,0x11,0x20,0x21
        ; L
        .byte 0x02,0x10,0x11,0x12,   0x00,0x10,0x20,0x21
        .byte 0x00,0x01,0x02,0x10,   0x00,0x01,0x11,0x21
        ; S
        .byte 0x01,0x02,0x10,0x11,   0x00,0x10,0x11,0x21
        .byte 0x01,0x02,0x10,0x11,   0x00,0x10,0x11,0x21
        ; Z
        .byte 0x00,0x01,0x11,0x12,   0x01,0x10,0x11,0x20
        .byte 0x00,0x01,0x11,0x12,   0x01,0x10,0x11,0x20

rng:            .space 2
escape_state:   .space 1
game_over:      .space 1
gravity:        .space 1
shape:          .space 1
next_shape:     .space 1
piece_x:        .space 1
piece_y:        .space 1
piece_turn:     .space 1
trial_x:        .space 1
trial_y:        .space 1
trial_turn:     .space 1
active_cells:   .space 8
trial_cells:    .space 8
blocks_left:    .space 1
offsets_ptr:    .space 2
cells_ptr:      .space 2
cell_address:   .space 2
row_address:    .space 2
shape_pointer:  .space 2
color_pointer:  .space 2
read_row:       .space 1
write_row:      .space 1
copy_from:      .space 2
copy_to:        .space 2
screen_row:     .space 1
screen_col:     .space 1
scan_pointer:   .space 2
drop_distance:  .space 1
rows_cleared:   .space 1
awards_left:    .space 1
line_digit_ptr: .space 2
digit_seen:     .space 1
sound_ticks:    .space 1
sound_priority: .space 1
sound_writes:   .space 1
sound_next:     .space 2
music_ticks:    .space 1
music_phase:    .space 1
music_interval: .space 1
music_writes:   .space 1
music_next:     .space 2
music_caller_x: .space 2
        .if SOUND_BOARD_REV=1
sound_byte:     .space 1
        .endif

; These counters and the board are cleared together on restart.
lines:          .space line_bytes
score:          .space score_bytes
award:          .space score_bytes

; Each row stores ten settled, ten desired and ten last-painted cells.
board:          .space height*row_stride
board_end:
