graphics_check_announcement:
        cpx #graphics_base+453  ; CUTIL puts the encounter banner at (14,12)
        bne graphics_other_message
        ldaa 0,x
        cmpa #'A'
        bne graphics_other_message
        ldaa 1,x
        cmpa #'N'
        bne graphics_other_message
        ldaa 3,x
        cmpa #'E'
        bne graphics_other_message
        sec
        rts
graphics_other_message:
        clc
        rts

graphics_combat_pane:
        ldaa input_context
        cmpa #5
        beq graphics_portrait
        ldx #graphics_base
        jmp ansi_maze_begin

; CINIT_P02 and REWARDS_P02 display the fetched Apple picture. WIZARDRY_P03
; records its two-block page in global 4 and returns offset 0 or 512, the
; drawing routine's first parameter. The scenario header gives the start
; of the picture table (global 749).
portrait_select:
        cmpa #11
        beq portrait_check_proc
        cmpa #19
        bne portrait_select_done
portrait_check_proc:
        ldaa proc
        cmpa #2
        bne portrait_select_done
        ldx pc
        cpx #7
        bne portrait_select_done
        ldx base
        ldab 1,x
        lsrb
        ldaa globals+6
        suba globals+1496
        aba
        staa portrait_id
portrait_select_done:
        rts

graphics_portrait:
        ldaa portrait_id
        cmpa #20
        bcs portrait_open
        jmp ansi_debug
portrait_open:
        staa portrait_skip
        jsr ansi_activity
        jsr clear_file_fcb
        ldx #file_fcb
        ldaa #'A'
        staa 4,x
        staa 13,x
        ldaa #'R'
        staa 5,x
        ldaa #'T'
        staa 6,x
        staa 14,x
        ldaa #'D'
        staa 12,x
        ldaa #1
        staa 3,x
        staa 0,x
        jsr fms
        bne portrait_done
        ldaa #0xff
        staa file_fcb+59
        ; ART.DAT stores one portrait per 252-byte sector payload.
        ; A normal FMS read with index zero follows the next file link.
portrait_sector:
        ldx #file_fcb
        clr 34,x
        clr 0,x
        jsr fms
        bne portrait_close
        dec portrait_skip
        bpl portrait_sector
        ldaa #6
        staa graphics_line_row
        ldx #file_fcb+68        ; first byte of the final sector's payload
graphics_portrait_line:
        ldaa graphics_line_row
        ldab #53
        jsr ansi_pos
        ldab #15
graphics_portrait_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne graphics_portrait_char
        inc graphics_line_row
        ldaa graphics_line_row
        cmpa #21
        bne graphics_portrait_line
portrait_close:
        jsr load_close
portrait_done:
        jmp menu_message_redraw

portrait_id: .byte 0xff
portrait_skip: .byte 0

; RUNNER and combat have their own panes. At other waits, CAMP owns its
; dungeon menus and ROLLER owns character creation. In town the Castle
; header identifies the room even when several prompts share a caller.
ansi_location_art:
        jsr ansi_dungeon_level
        beq location_town
        ldaa party_caller_sid
        cmpa #18
        bne location_maze
        ldaa #26
        bra location_draw
location_maze:
        jmp ansi_check_maze_ready
location_town:
        ldaa party_caller_sid
        cmpa #17
        beq location_training
        ldaa screen_base+40
        cmpa #'!'
        bne location_check_training
        ldaa screen_base+76       ; penultimate letter of the room name
        cmpa #'O'                ; SHOP
        bne location_lookup_room
        ldaa #27
        bra location_draw
location_lookup_room:
        ldx #location_rooms
        ldab #20
location_room_loop:
        cmpa 0,x
        beq location_room_found
        inx
        incb
        cmpb #25
        bne location_room_loop
location_no_art:
        jmp menu_message_redraw
location_room_found:
        tba
        bra location_draw
location_check_training:
        ldaa party_caller_sid
        cmpa #1
        bne location_no_art
        ldaa party_caller_proc
        cmpa #14
        bne location_no_art
        ldaa screen_base+12       ; TRAINING GROUNDS heading
        cmpa #'T'
        bne location_no_art
location_training:
        ldaa #25
location_draw:
        jmp portrait_open
location_rooms: .ascii "NLREI"  ; INN, TEMPLE, TAVERN, MARKET, EXIT

; The town character inspector uses -1 instead of zero for its level.
; Both mean there is no active dungeon level to show.
ansi_dungeon_level:
        tst globals+47
        bne ansi_level_town
        ldaa globals+46
        rts
ansi_level_town:
        clra
        rts
