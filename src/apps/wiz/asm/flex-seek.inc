scenario_seek_read:
        ldx #0
        tst scenario_block
        bne scenario_seek_start
        ldaa scenario_block+1
        cmpa #item_block
        bne scenario_seek_second
        ldx #item_page_first
        bra scenario_seek_start
scenario_seek_second:
        cmpa #item_block+2
        bne scenario_seek_start
        ldx #item_page_second
scenario_seek_start:
        stx scenario_anchor
        beq scenario_seek_sectors
        tst 1,x
        beq scenario_seek_sectors
        ldaa 2,x
        staa scenario_skip+1
        clr scenario_skip
        ldaa 3,x
        staa file_fcb+33
        ldx 0,x
        stx file_fcb+64
        jmp scenario_skip_loop

; Use normal FMS reads to follow the file links. A zero data index makes
; FLEX read the next sector, so one read can skip each 252-byte payload.
scenario_seek_sectors:
        tst scenario_skip
        bne scenario_seek_skip_sector
        ldaa scenario_skip+1
        cmpa #252
        bcs scenario_seek_record
scenario_seek_skip_sector:
        clr file_fcb
        ldx #file_fcb
        jsr fms
        beq scenario_seek_advance
        jmp scenario_error
scenario_seek_advance:
        clr file_fcb+34
        ldaa scenario_skip+1
        suba #252
        staa scenario_skip+1
        ldaa scenario_skip
        sbca #0
        staa scenario_skip
        bra scenario_seek_sectors
scenario_seek_record:
        ldx scenario_anchor
        beq scenario_seek_tail
        ldaa file_fcb+64
        staa 0,x
        ldaa file_fcb+65
        staa 1,x
        ldaa scenario_skip+1
        staa 2,x
        ldaa file_fcb+33
        staa 3,x
scenario_seek_tail:
        jmp scenario_skip_loop
scenario_anchor: .word 0
item_page_first: .space 4,0
item_page_second: .space 4,0
