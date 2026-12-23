; Super Claudio World scroll test for C68 FLEX.
        .equ outch, 0xad0f
        .equ warms, 0xad03
        .equ getc,  0xbf00
        .equ poll,  0xbf2a
        .equ view_width, 80
        .equ first_screen_row, 6
        .equ view_height, 15
        .equ tick_delay, 10000

        .org 0x0300
start:
        ldx #screen_enter
        jsr print
restart:
        ldx #visible_map+view_width-1
        stx right_edge
        clr paused
        ldx #running_text
        jsr show_status
        ldx #visible_map
        ldab #view_width
        jsr draw_strip

main_loop:
        ldx #tick_delay
wait_tick:
        dex
        bne wait_tick
        jsr poll
        bcc advance
        jsr getc
        cmpa #' '
        beq toggle_pause
        anda #0xdf             ; Normalize command letters to uppercase.
        cmpa #'R'
        beq restart
        cmpa #'Q'
        beq quit
advance:
        tst paused
        bne main_loop
        ldx right_edge
        cpx #visible_map+level_width-1
        beq main_loop
        inx
        stx right_edge
        ldx #scroll_left
        jsr print
        ldx right_edge
        ldab #1
        jsr draw_strip
        ldx right_edge
        cpx #visible_map+level_width-1
        bne main_loop
        ldx #finished_text
        jsr show_status
        bra main_loop

toggle_pause:
        ldx right_edge
        cpx #visible_map+level_width-1
        beq main_loop
        com paused
        ldx #paused_text
        tst paused
        bne show_state
        ldx #running_text
show_state:
        jsr show_status
        bra main_loop

quit:
        ldx #screen_leave
        jsr print
        jmp warms

; X points to the top row's first tile. B is the number of cells to paint
; per row, either the full viewport or the single newly exposed column.
draw_strip:
        stx row_start
        stab strip_width
        ldaa #first_screen_row
        staa display_row        ; Packed decimal for CUP.
        ldaa #view_height
        staa rows_left
        ldaa #0xff
        staa active_tile
draw_row:
        jsr position_cursor
        ldaa strip_width
        staa cells_left
        ldx row_start
draw_cell:
        ldaa 0,x
        inx
        stx tile_next
        jsr put_tile
        ldx tile_next
        dec cells_left
        bne draw_cell
        dec rows_left
        beq strip_done
        ldaa row_start+1
        adda #level_width
        staa row_start+1
        bcc next_row
        inc row_start
next_row:
        ldaa display_row
        adda #1
        daa
        staa display_row
        bra draw_row
strip_done:
        rts

position_cursor:
        ldx #csi
        jsr print
        ldaa display_row
        lsra
        lsra
        lsra
        lsra
        beq row_ones
        adda #'0'
        jsr outch
row_ones:
        ldaa display_row
        anda #15
        adda #'0'
        jsr outch
        ldx #left_column
        ldaa strip_width
        cmpa #1
        bne print
        ldx #right_column
        bra print

; Each style has an eight-byte SGR prefix, a glyph, and a NUL terminator.
put_tile:
        psha
        asla
        ldab #(tile_styles>>8)
        adda #(tile_styles&255)
        adcb #0
        stab style_ptr
        staa style_ptr+1
        ldx style_ptr
        ldx 0,x
        pula
        cmpa active_tile
        beq same_tile
        staa active_tile
        bra print
same_tile:
        ldaa 8,x
        jmp outch

show_status:
        stx status_ptr
        ldx #status_line
        jsr print
        ldx status_ptr

print:
        ldaa 0,x
        beq print_done
        jsr outch
        inx
        bra print
print_done:
        rts

screen_enter:
        .byte 27
        .ascii "[?1049h"       ; Alternate screen.
        .byte 27
        .ascii "[?25l"
        .byte 27
        .ascii "[?7l"          ; Allow writing the last column without wrap.
        .byte 27
        .ascii "[?6l"          ; Absolute cursor addressing.
        .byte 27
        .ascii "[0m"
        .byte 27
        .ascii "[2J"
        .byte 27
        .byte '[','0'+first_screen_row
        .ascii ";20r"          ; Keep the controls below the scrolling region.
        .byte 27
        .ascii "[22;1HSuper Claudio World   Space Pause   R Restart   Q Quit"
        .byte 0
screen_leave:
        .byte 27
        .ascii "[0m"
        .byte 27
        .ascii "[r"
        .byte 27
        .ascii "[?7h"
        .byte 27
        .ascii "[?1049l"
        .byte 27
        .ascii "[?25h"
        .byte 0
scroll_left:
        .byte 27
        .ascii "[0m"           ; Clear new cells with the default background.
        .byte 27
        .byte '[','0'+first_screen_row,'H' ; SL needs the cursor inside the region.
        .byte 27
        .ascii "[1 @"
        .byte 0
csi:    .byte 27,'[',0
left_column:  .ascii "H"
        .byte 0
right_column: .ascii ";80H"
        .byte 0
status_line:
        .byte 27
        .ascii "[0m"
        .byte 27
        .ascii "[23;1H"
        .byte 27
        .ascii "[2K"
        .byte 0
running_text: .ascii "Scrolling"
        .byte 0
paused_text: .ascii "Paused"
        .byte 0
finished_text: .ascii "End of level"
        .byte 0

right_edge:   .word 0
row_start:    .word 0
tile_next:    .word 0
style_ptr:    .word 0
status_ptr:   .word 0
strip_width:  .byte 0
display_row:  .byte 0
rows_left:    .byte 0
cells_left:   .byte 0
active_tile:  .byte 0
paused:       .byte 0

        .include "level.inc"
        .equ visible_map, level_map+(first_screen_row-1)*level_width
