call_regular:
        jmp flood_call
call_segment_ready:
        bcc call_load_ok
        jmp failed
call_load_ok:
        ldaa frame_count
        cmpa #16
        bcs call_capacity_ok
        jmp unsupported
call_capacity_ok:
        ldaa call_kind
        beq parent_global
        cmpa #1
        beq parent_current
        ldx lex_parent
        bra parent_selected
parent_global:
        ldx #frames
        bra parent_selected
parent_current:
        ldx frame_ptr
parent_selected:
        stx next_lex_parent
        ldx frame_ptr
        ldaa sid
        staa 0,x
        ldaa proc
        staa 1,x
        ldaa pc
        staa 2,x
        ldaa pc+1
        staa 3,x
        ldaa base
        staa 4,x
        ldaa base+1
        staa 5,x
        ldaa attr_ptr
        staa 6,x
        ldaa attr_ptr+1
        staa 7,x
        ldaa frame_next
        staa 8,x
        ldaa frame_next+1
        staa 9,x
        ldaa vm_sp
        staa 10,x
        ldaa vm_sp+1
        staa 11,x
        ldaa lex_parent
        staa 12,x
        ldaa lex_parent+1
        staa 13,x
        ldab #frame_size
save_frame_advance:
        inx
        decb
        bne save_frame_advance
        stx frame_ptr
        ldx next_lex_parent
        stx lex_parent
        ldaa call_sid
        staa sid
        ldaa call_proc
        staa proc
        inc frame_count
        ldx attr_ptr
        stx caller_attr
        jsr proc_lookup
        bcc call_lookup_ok
        jmp failed
call_lookup_ok:
        ldaa call_kind
        cmpa #2
        bne call_parent_ready
        ldx caller_attr
        ldaa 1,x
        ldx attr_ptr
        suba 1,x
        staa scope_count
call_parent_climb:
        tst scope_count
        beq call_parent_ready
        ldx lex_parent
        cpx #0
        beq call_parent_ready
        ldx 12,x
        stx lex_parent
        dec scope_count
        bra call_parent_climb
call_parent_ready:
        ldx frame_next
        stx base
        jsr clear_locals
        jsr copy_params
        jmp vm_step

copy_params:
        ldx base
        stx param_dest
        ldaa params_bytes+1
        lsra
        staa param_count
param_loop:
        tst param_count
        beq param_done
        jsr pop
        ldx param_dest
        ldaa value+1
        staa 0,x
        ldaa value
        staa 1,x
        inx
        inx
        stx param_dest
        dec param_count
        bra param_loop
param_done:
        ldx frame_ptr
        ldab #frame_size
param_prev_frame:
        dex
        decb
        bne param_prev_frame
        ldaa vm_sp
        staa 10,x
        ldaa vm_sp+1
        staa 11,x
        rts

op_rnp:
        jmp flood_return
return_decoded:
        staa return_count
        beq return_restore
        cmpa #1
        beq return_one
        jmp return_bad
return_one:
        ldx base
        ldaa 1,x
        staa return_value
        ldaa 0,x
        staa return_value+1
return_restore:
        jsr restore_frame
        bcs return_bad
        tst return_count
        beq return_finish
        ldx return_value
        stx value
        jsr push
return_finish:
        jmp party_after_return
restore_frame:
        ldaa frame_count
        cmpa #1
        beq restore_bad
        ldx frame_ptr
        ldab #frame_size
return_rewind:
        dex
        decb
        bne return_rewind
        stx frame_ptr
        ldaa 0,x
        staa sid
        ldaa 1,x
        staa proc
        ldaa 2,x
        staa pc
        ldaa 3,x
        staa pc+1
        ldaa 4,x
        staa base
        ldaa 5,x
        staa base+1
        ldaa 6,x
        staa attr_ptr
        ldaa 7,x
        staa attr_ptr+1
        ldaa 8,x
        staa frame_next
        ldaa 9,x
        staa frame_next+1
        ldaa 10,x
        staa vm_sp
        ldaa 11,x
        staa vm_sp+1
        ldaa 12,x
        staa lex_parent
        ldaa 13,x
        staa lex_parent+1
        dec frame_count
        ; A caller in an evicted overlay needs its segment before fetching.
        ldaa sid
        staa call_sid
        jsr ensure_segment
        rts
restore_bad:
        sec
        rts
return_bad:
        jmp unsupported

; Lookup uses the segment's own backwards procedure dictionary.
; slot = segment-end - 2 - 2*procedure; attr = slot - LE16(slot).
proc_lookup:
        ldaa sid
        cmpa #1
        beq lookup_1
        ldx overlay_size
        dex
        dex
        stx lookup_ptr
        ldab sid
        cmpb #11
        beq lookup_code11
        ldaa lookup_ptr
        adda #>overlay_base
        staa lookup_ptr
        ldx lookup_ptr
        bra lookup_slot
lookup_code11:
        ldaa lookup_ptr
        adda #>code11_base
        staa lookup_ptr
        ldx lookup_ptr
        bra lookup_slot
lookup_1:
        ldx #code1_base+3410-2
lookup_slot:
        stx lookup_ptr
        ldab proc
lookup_sub:
        dex
        dex
        decb
        bne lookup_sub
        ; Read little endian displacement, subtract it from slot.
        ldaa 1,x
        ldab 0,x
        staa operand
        stab operand+1
        stx lookup_ptr
        ldaa lookup_ptr+1
        suba operand+1
        staa lookup_ptr+1
        ldaa lookup_ptr
        sbca operand
        staa lookup_ptr
        ldx lookup_ptr
        stx attr_ptr
        ; attribute - 2 has backwards entry offset.
        dex
        dex
        ldaa 1,x
        ldab 0,x
        staa operand
        stab operand+1
        ldaa lookup_ptr+1
        suba operand+1
        staa pc+1
        ldaa lookup_ptr
        sbca operand
        staa pc
        ldaa pc+1
        suba #2
        staa pc+1
        ldaa pc
        sbca #0
        staa pc
        ; Convert absolute segment address back to relative PC.
        ldaa sid
        cmpa #1
        beq lookup_pc1
        cmpa #11
        beq lookup_pc11
        ldaa pc
        suba #>overlay_base
        staa pc
        bra lookup_sizes
lookup_pc11:
        ldaa pc
        suba #>code11_base
        staa pc
        bra lookup_sizes
lookup_pc1:
        ldaa pc
        suba #>code1_base
        staa pc
lookup_sizes:
        ldx lookup_ptr
        dex
        dex
        dex
        dex
        dex
        dex
        dex
        dex
        ldaa 0,x
        ldab 1,x
        staa local_bytes+1
        stab local_bytes
        ldaa 2,x
        ldab 3,x
        staa params_bytes+1
        stab params_bytes
        adda local_bytes+1
        adcb local_bytes
        staa local_bytes+1
        stab local_bytes
        clc
        rts
lookup_bad:
        sec
        rts
clear_locals:
        jsr graphics_frame_guard
        ldx base
        ldaa local_bytes
        staa clear_left
        ldaa local_bytes+1
        staa clear_left+1
clear_loop:
        ldaa clear_left
        oraa clear_left+1
        beq clear_done
        clr 0,x
        inx
        ldaa clear_left+1
        suba #1
        staa clear_left+1
        ldaa clear_left
        sbca #0
        staa clear_left
        bra clear_loop
clear_done:
        stx frame_next
        rts

; Big operands are unsigned, with the high-bit form encoded high byte first.
fetch_big:
        jsr fetch
        bita #0x80
        beq fetch_small
        anda #0x7f
        staa operand
        jsr fetch
        staa operand+1
        rts
fetch_small:
        clr operand
        staa operand+1
        rts
fetch:
        jsr code_addr
        ldx address
        ldaa 0,x
        inc pc+1
        bne fetch_done
        inc pc
fetch_done:
        rts
code_addr:
        jsr guest_addr
        ldaa sid
        cmpa #1
        beq code_addr_main
        cmpa #11
        bne code_addr_done
        ldaa address
        adda #0x57              ; $8C00 immutable copy - $3500 data image
        staa address
        bra code_addr_done
code_addr_main:
        ldaa address
        adda #0x4b              ; $7200 immutable copy - $2700 data image
        staa address
code_addr_done:
        rts
guest_addr:
        ldaa sid
        cmpa #1
        beq guest_1
        ldaa #>overlay_base
        bra guest_base
guest_1:
        ldaa #>seg1base
guest_base:
        adda pc
        staa address
        ldaa pc+1
        staa address+1
        rts
global_addr:
        ldx #globals
        bra offset_addr
local_addr:
        ldx base
offset_addr:
        dex
        dex
        stx address
        asl operand+1
        rol operand
        ldaa operand+1
        adda address+1
        staa address+1
        ldaa operand
        adca address
        staa address
        rts
load_global_b:
        clr operand
        stab operand+1
        jsr global_addr
        bra load_address
load_local_b:
        clr operand
        stab operand+1
        jsr local_addr
load_address:
        ldx address
        ldaa 1,x
        staa value
        ldaa 0,x
        staa value+1
push_loop:
        jsr push
        jmp vm_step
push:
        ldx vm_sp
        cpx #eval_end
        bne push_space
        jmp failed
push_space:
        ldaa value
        staa 0,x
        ldaa value+1
        staa 1,x
        inx
        inx
        stx vm_sp
        rts
pop:
        ldx vm_sp
        dex
        dex
        stx vm_sp
        ldaa 0,x
        staa value
        ldaa 1,x
        staa value+1
        rts
