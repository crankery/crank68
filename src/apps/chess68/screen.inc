; 80x25 view. The 40x24 board occupies rows 1-24, columns 4-43.
; The file labels are on row 25. The panel begins at column 49.
        .equ board_column, 4
        .equ panel_column, 49
        .equ panel_tens, '0'+panel_column/10
        .equ panel_ones, '0'+panel_column%10
        .equ log_top, 7
        .equ log_lines, 12
        .equ log_size, 4
        .equ node_count_row, log_top+log_lines
        .equ status_row, 20
        .equ prompt_row, 22

draw_screen:
        ldx #screen_clear
        jsr print
        clr log_count
        ldx #move_log
        stx log_next
        ldaa #a8
        staa board_square
draw_board_square:
        ldaa board_square
        jsr paint_square
        inc board_square
        ldab board_square
        cmpb #a1+8
        bhs draw_rank_labels
        tba
        jsr read_square
        cmpa #offboard
        bne draw_board_square
        inc board_square
        inc board_square
        bra draw_board_square

draw_rank_labels:
        ldx #muted_ink
        jsr print
        ldaa #2
        staa label_row
        ldaa #'8'
        staa rank_label
draw_rank_label:
        ldaa label_row
        ldab #2
        jsr cursor_at
        ldaa rank_label
        tst player_side
        beq rank_label_ready
        nega
        adda #'1'+'8'
rank_label_ready:
        jsr outch
        ldaa label_row
        adda #3
        staa label_row
        dec rank_label
        ldaa rank_label
        cmpa #'0'
        bne draw_rank_label
        ldaa #25
        ldab #board_column
        jsr cursor_at
        ldx #file_labels
        tst player_side
        beq file_labels_ready
        ldx #flipped_files
file_labels_ready:
        jsr print
        ldx #panel_layout
        jsr print
        ldaa #3
        ldab #panel_column
        jsr cursor_at
        ldx #playing_white
        tst player_side
        beq color_label_ready
        ldx #playing_black
color_label_ready:
        jsr print

show_level:
        ldaa #5
        ldab #panel_column
        jsr cursor_at
        ldx #level_prefix
        jsr print
        ldaa search_mode
        cmpa #little_brother
        bne show_depth
        ldx #little_brother_text
        jmp print
show_depth:
        adda #'0'
        jsr outch
        ldx #ply_text
        jmp print

; A contains a playable mailbox square. Only its three rows are written.
paint_square:
        staa paint_index
        tst player_side
        beq orient_square
        nega
        adda #a8+a1+7
orient_square:
        suba #a8
        ldab #1
        clr paint_shade
paint_find_rank:
        cmpa #10
        blo paint_find_file
        suba #10
        addb #3
        com paint_shade
        bra paint_find_rank
paint_find_file:
        stab paint_row
        tab
        asla
        asla
        aba
        adda #board_column
        staa paint_col
        bitb #1
        beq paint_read_piece
        com paint_shade
paint_read_piece:
        ldaa paint_index
        jsr read_square
        tab
        asla
        ldx #glyphs
paint_choose_glyph:
        tsta
        beq paint_glyph_ready
        inx
        deca
        bra paint_choose_glyph
paint_glyph_ready:
        ldx 0,x
        stx paint_glyph
        tstb
        beq paint_black_ink
        bitb #black
        bne paint_black_ink
        ldx #light_white
        tst paint_shade
        beq paint_style
        ldx #dark_white
        bra paint_style
paint_black_ink:
        ldx #light_black
        tst paint_shade
        beq paint_style
        ldx #dark_black
paint_style:
        jsr print
        ldaa #3
        staa paint_lines
paint_line:
        ldaa paint_row
        ldab paint_col
        jsr cursor_at
        ldaa #' '
        jsr outch
        ldx paint_glyph
        ldaa 0,x
        jsr outch
        ldaa 1,x
        jsr outch
        ldaa 2,x
        jsr outch
        inx
        inx
        inx
        stx paint_glyph
        ldaa #' '
        jsr outch
        inc paint_row
        dec paint_lines
        bne paint_line
        rts

; A committed move leaves its dirty squares in root_undo and the next
; player in side. Repaint the capture square only for en passant.
update_move:
        ldaa root_undo+saved_from
        jsr paint_square
        ldaa root_undo+saved_to
        jsr paint_square
        ldaa root_undo+saved_capture_sq
        cmpa root_undo+saved_to
        beq update_rook
        jsr paint_square
update_rook:
        ldaa root_undo+saved_rook_from
        beq append_move
        jsr paint_square
        ldaa root_undo+saved_rook_to
        jsr paint_square

; One fixed-width record per half-move. A full log overwrites its oldest
; entry and starts displaying from the next insertion point.
append_move:
        ldx log_next
        ldaa root_undo+saved_from
        staa 0,x
        ldaa root_undo+saved_to
        staa 1,x
        ldab side
        eorb #black
        stab 2,x
        jsr read_square
        cmpa root_undo+saved_piece
        bne record_promotion
        clra
record_promotion:
        anda #7
        ldx log_next
        staa 3,x
        jsr next_log_entry
        stx log_next
        ldaa log_count
        cmpa #log_lines
        beq draw_log
        inc log_count

draw_log:
        ldx #panel_ink
        jsr print
        ldx #move_log
        ldaa log_count
        cmpa #log_lines
        blo begin_log
        ldx log_next
begin_log:
        stx log_read
        ldaa #log_top
        staa log_row
draw_log_line:
        ldaa log_row
        ldab #panel_column
        jsr cursor_at
        ldx log_read
        ldaa 2,x
        ldx #log_white
        tsta
        beq move_label
        ldx #log_black
move_label:
        jsr print
        ldx log_read
        ldaa 0,x
        jsr print_square
        ldx log_read
        ldaa 1,x
        jsr print_square
        ldx log_read
        ldaa 3,x
        beq move_padding
        suba #knight
        ldx #promo_letters
promo_index:
        tsta
        beq promo_glyph
        inx
        deca
        bra promo_index
promo_glyph:
        ldaa 0,x
        bra end_log_line
move_padding:
        ldaa #' '
end_log_line:
        jsr outch
        ldx log_read
        jsr next_log_entry
        stx log_read
        inc log_row
        ldaa log_row
        suba #log_top
        cmpa log_count
        blo draw_log_line
        rts

next_log_entry:
        inx
        inx
        inx
        inx
        cpx #move_log+log_lines*log_size
        bne log_entry_ready
        ldx #move_log
log_entry_ready:
        rts

show_node_count:
        ldaa #node_count_row
        ldab #panel_column
        jsr cursor_at
        ldx #panel_ink
        jsr print
        ldx #node_count_label
        jsr print
        ldx #search_nodes+node_count_bytes-1
        clrb
node_count_digits:
        ldaa 0,x
        lsra
        lsra
        lsra
        lsra
        jsr print_node_digit
        ldaa 0,x
        anda #15
        cpx #search_nodes
        beq emit_node_digit
        jsr print_node_digit
        dex
        bra node_count_digits
print_node_digit:
        tsta
        bne emit_node_digit
        tstb
        beq skip_node_digit
emit_node_digit:
        ldab #1
        adda #'0'
        jmp outch
skip_node_digit:
        rts

show_status:
        stx panel_text
        ldaa #status_row
        ldab #panel_column
        jsr cursor_at
        ldx #status_start
        jsr print
        ldx panel_text
        jmp print

show_prompt:
        stx panel_text
        ldaa #prompt_row
        ldab #panel_column
        jsr cursor_at
        ldx #prompt_start
        jsr print
        ldx panel_text
        jmp print

clear_prompt:
        ldx #cursor_hide
        jsr print
        ldaa #prompt_row
        ldab #panel_column
        jsr cursor_at
        ldx #clear_line
        jmp print

; CUP takes a one-based binary row in A and column in B.
cursor_at:
        pshb
        psha
        ldx #csi
        jsr print
        pula
        jsr print_decimal
        ldaa #';'
        jsr outch
        pula
        jsr print_decimal
        ldaa #'H'
        jmp outch

print_decimal:
        ldab #'0'
decimal_tens:
        cmpa #10
        blo decimal_units
        suba #10
        incb
        bra decimal_tens
decimal_units:
        cmpb #'0'
        beq decimal_last
        psha
        tba
        jsr outch
        pula
decimal_last:
        adda #'0'
        jmp outch

screen_enter:   .ascii 27,"[?1049h",27,"[?25l",0
screen_leave:   .ascii 27,"[0m",27,"[?1049l",27,"[?25h",0
screen_clear:   .ascii 27,"[0;37;40m",27,"[2J",0
cursor_hide:    .ascii 27,"[?25l",0
clear_line:     .ascii 27,"[K",0
csi:            .ascii 27,"[",0
muted_ink:      .ascii 27,"[0;90;40m",0
panel_ink:      .ascii 27,"[0;37;40m",0
status_start:   .ascii 27,"[0;93;40m",27,"[K",0
prompt_start:   .ascii 27,"[0;97;40m",27,"[?25h",0
erase_text:     .ascii 27,"[D ",27,"[D",0
empty_text:     .byte 0

panel_layout:
        .ascii 27,"[2;",panel_tens,panel_ones,"H",27,"[0;1;96;40mCHESS68"
        .ascii 27,"[4;",panel_tens,panel_ones,"H",27,"[0;90;40m------------------------------"
        .ascii 27,"[6;",panel_tens,panel_ones,"H",27,"[0;96;40mMove log"
        .ascii 27,"[21;",panel_tens,panel_ones,"H",27,"[0;37;40m2/3/4 Depth  l Little Brother"
        .ascii 27,"[23;",panel_tens,panel_ones,"H",27,"[0;90;40m------------------------------"
        .ascii 27,"[24;",panel_tens,panel_ones,"H",27,"[0;37;40mMove e2e4  /  Promote e7e8n"
        .ascii 27,"[25;",panel_tens,panel_ones,"Hn New  f New/swap sides  q Quit",0
file_labels:    .ascii "  a    b    c    d    e    f    g    h  ",0
flipped_files:   .ascii "  h    g    f    e    d    c    b    a  ",0
playing_white:  .ascii "You play White",0
playing_black:  .ascii "You play Black",0
level_prefix:   .ascii 27,"[0;37;40m",27,"[KLevel: ",0
little_brother_text: .ascii "Little Brother",0
ply_text:       .ascii " ply",0
log_white:      .ascii "White  ",0
log_black:      .ascii "Black  ",0
node_count_label: .ascii 27,"[KNodes visited: ",0

light_white:    .ascii 27,"[97;47m",0
dark_white:     .ascii 27,"[97;44m",0
light_black:    .ascii 27,"[90;47m",0
dark_black:     .ascii 27,"[90;44m",0

; Each glyph is three rows of three ASCII cells. Case identifies the side.
glyphs:
        .word blank_tile,white_pawn,white_knight,white_bishop
        .word white_rook,white_queen,white_king_glyph,blank_tile,blank_tile
        .word black_pawn,black_knight,black_bishop,black_rook,black_queen,black_king_glyph
blank_tile:       .ascii "         "
white_pawn:       .ascii " o "," P "," = "
white_knight:     .ascii " /]"," N "," = "
white_bishop:     .ascii " / "," B "," = "
white_rook:       .ascii "|_|"," R "," = "
white_queen:      .ascii 92,"|/"," Q "," = "
white_king_glyph: .ascii " + "," K "," = "
black_pawn:       .ascii " o "," p "," = "
black_knight:     .ascii " /]"," n "," = "
black_bishop:     .ascii " / "," b "," = "
black_rook:       .ascii "|_|"," r "," = "
black_queen:      .ascii 92,"|/"," q "," = "
black_king_glyph: .ascii " + "," k "," = "

board_square:   .byte 0
label_row:      .byte 0
rank_label:     .byte 0
paint_index:    .byte 0
paint_row:      .byte 0
paint_col:      .byte 0
paint_shade:    .byte 0
paint_lines:    .byte 0
paint_glyph:    .word 0
panel_text:     .word 0
log_next:       .word 0
log_read:       .word 0
log_count:      .byte 0
log_row:        .byte 0
move_log:       .space log_lines*log_size
