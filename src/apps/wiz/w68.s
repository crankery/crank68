; W68: first Apple Pascal path on C68 FLEX. Guest segments are loaded as raw
; files through FMS. All guest words are little endian; VM words here are big.
        .equ fms, 0xb406
        .equ outch, 0xad0f
        .equ pstrng, 0xad1e
        .equ warms, 0xad03
        .equ getfil, 0xad2d
        .equ seg1base, 0x2700
        .equ overlay_base, 0x3500
        .equ code1_base, 0x7200
        .equ code11_base, 0x8c00
        .equ frames, 0x9400
        .equ globals, 0x5400
        .equ maze_base, 0x9500
        .equ maze_end, maze_base+800
        .equ graphics_base, 0x8000
        .equ graphics_end, 0x83c0
        .equ graphics_glyph_base, 0x5f6a ; globals word 1462, ASCII space glyph
        .equ screen_base, 0x8400
        .equ screen_end, 0x87c0
        .equ eval_area, 0x8800
        .equ frame_size, 14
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
        clr text_preview_active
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
        clr last_resource_ptr
        clr last_resource_ptr+1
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
        bra vm_step
startup_failed:
        jmp failed
vm_step:
        ; Emulator test captures the pre-instruction state at this label.
        jsr fetch
        staa opcode
        cmpa #0x80
        bcc dispatch_high
        jmp op_sldc
dispatch_high:
        cmpa #0xf8
        bcs dispatch_overlay_short
        jmp op_sind
dispatch_overlay_short:
        cmpa #0xe8
        bcs dispatch_local_range
        jmp op_sldo
dispatch_local_range:
        cmpa #0xd8
        bcs dispatch_fixed
        cmpa #0xe8
        bcc dispatch_fixed
        jmp op_sldl
dispatch_fixed:
        cmpa #0xd7
        beq vm_step
        cmpa #0x95
        bne dispatch_sbi_next
        jmp op_sbi
dispatch_sbi_next:
        cmpa #0xc7
        bne dispatch_1
        jmp op_ldci
dispatch_1:
        cmpa #0xab
        bne dispatch_2
        jmp op_sro
dispatch_2:
        cmpa #0xa5
        bne dispatch_3
        jmp op_lao
dispatch_3:
        cmpa #0x9e
        bne dispatch_4
        jmp op_csp
dispatch_4:
        cmpa #0x91
        bne dispatch_5
        jmp op_ngi
dispatch_5:
        cmpa #0xcd
        bne dispatch_6
        jmp op_cxp
dispatch_6:
        cmpa #0xce
        bne dispatch_7
        jmp op_clp
dispatch_7:
        cmpa #0xcf
        bne dispatch_8
        jmp op_cgp
dispatch_8:
        cmpa #0xc3
        bne dispatch_9
        jmp op_equi
dispatch_9:
        cmpa #0xc9
        bne dispatch_10
        jmp op_lesi
dispatch_10:
        cmpa #0xa1
        bne dispatch_11
        jmp op_fjp
dispatch_11:
        cmpa #0xcc
        bne dispatch_12
        jmp op_stl
dispatch_12:
        cmpa #0xb6
        bne dispatch_13
        jmp op_lod
dispatch_13:
        cmpa #0xa6
        bne dispatch_14
        jmp op_lsa
dispatch_14:
        cmpa #0xc6
        bne dispatch_15
        jmp op_lla
dispatch_15:
        cmpa #0xf1
        bne dispatch_16
        jmp op_sldo
dispatch_16:
        cmpa #0xf2
        bne dispatch_17
        jmp op_sldo
dispatch_17:
        cmpa #0xed
        bne dispatch_18
        jmp op_sldo
dispatch_18:
        cmpa #0xd8
        bne dispatch_19
        jmp op_sldl
dispatch_19:
        cmpa #0xb9
        bne dispatch_20
        jmp op_ujp
dispatch_20:
        cmpa #0xac
        bne dispatch_21
        jmp op_xjp
dispatch_21:
        cmpa #0xad
        bne dispatch_22
        jmp op_rnp
dispatch_22:
        cmpa #0xbe
        bne dispatch_23
        jmp op_ldb
dispatch_23:
        cmpa #0xcb
        bne dispatch_24
        jmp op_neqi
dispatch_24:
        cmpa #0xaa
        bne dispatch_25
        jmp op_sas
dispatch_25:
        cmpa #0xae
        bne dispatch_26
        jmp op_cip
dispatch_26:
        cmpa #0xca
        bne dispatch_27
        jmp op_ldl
dispatch_27:
        cmpa #0xc8
        bne dispatch_28
        jmp op_leqi
dispatch_28:
        cmpa #0x82
        bne dispatch_29
        jmp op_adi
dispatch_29:
        cmpa #0x8d
        bne dispatch_30
        jmp op_lor
dispatch_30:
        cmpa #0x84
        bne dispatch_31
        jmp op_land
dispatch_31:
        cmpa #0xc5
        bne dispatch_32
        jmp op_grti
dispatch_32:
        cmpa #0xa4
        bne dispatch_33
        jmp op_ixa
dispatch_33:
        cmpa #0x8f
        bne dispatch_34
        jmp op_mpi
dispatch_34:
        cmpa #0x86
        bne dispatch_35
        jmp op_dvi
dispatch_35:
        cmpa #0x8e
        bne dispatch_36
        jmp op_modi
dispatch_36:
        cmpa #0xc4
        bne dispatch_37
        jmp op_geqi
dispatch_37:
        cmpa #0xbf
        bne dispatch_38
        jmp op_stb
dispatch_38:
        cmpa #0xaf
        bne dispatch_39
        jmp op_equ
dispatch_39:
        cmpa #0xb8
        bne dispatch_40
        jmp op_str
dispatch_40:
        cmpa #0xb2
        bne dispatch_41
        jmp op_lda
dispatch_41:
        cmpa #0xc0
        bne dispatch_42
        jmp op_ixp
dispatch_42:
        cmpa #0xbb
        bne dispatch_43
        jmp op_stp
dispatch_43:
        cmpa #0xba
        bne dispatch_44
        jmp op_ldp
dispatch_44:
        cmpa #0x9a
        bne dispatch_45
        jmp op_sto
dispatch_45:
        cmpa #0xa8
        bne dispatch_46
        jmp op_mov
dispatch_46:
        cmpa #0xb7
        bne dispatch_47
        jmp op_neq
dispatch_47:
        cmpa #0xa3
        bne dispatch_48
        jmp op_ind
dispatch_48:
        cmpa #0xa2
        bne dispatch_49
        jmp op_inc
dispatch_49:
        cmpa #0xa9
        bne dispatch_50
        jmp op_ldo
dispatch_50:
        cmpa #0x93
        bne dispatch_51
        jmp op_lnot
dispatch_51:
        jmp unsupported

op_sldc:
        clr value
        staa value+1
        jmp push_loop
op_ldci:
        jsr fetch
        staa value+1
        jsr fetch
        staa value
        jmp push_loop
op_sldo:
        ldab opcode
        subb #231
        jmp load_global_b
op_ldo:
        jsr fetch_big
        jsr global_addr
        jmp load_address
op_sldl:
        ldab opcode
        subb #215
        jmp load_local_b
op_sind:
        jsr pop
        ldaa opcode
        anda #7
        staa operand+1
        clr operand
        bra ind_addr
op_ind:
        jsr fetch_big
        jsr pop
ind_addr:
        ldx value
        inx
        inx
        jsr offset_addr
        jmp load_address
op_inc:
        jsr fetch_big
        jsr pop
        ldx value
        inx
        inx
        jsr offset_addr
        ldx address
        stx value
        jmp push_loop
op_ldl:
        jsr fetch_big
        jsr local_addr
        jmp load_address
op_sro:
        jsr fetch_big
        jsr global_addr
        jsr pop
        ldx address
        ldaa value+1
        staa 0,x
        ldaa value
        staa 1,x
        jmp vm_step
op_lao:
        jsr fetch_big
        jsr global_addr
        ldx address
        stx value
        jmp push_loop
op_stl:
        jsr fetch_big
        jsr local_addr
        jsr pop
        ldx address
        ldaa value+1
        staa 0,x
        ldaa value
        staa 1,x
        jmp vm_step
op_stb:
        jsr pop
        ldaa value+1
        staa output_char
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldab value+1
        addb compare_rhs+1
        stab address+1
        ldaa value
        adca compare_rhs
        staa address
        cmpa #0x20
        bcs stb_store
        cmpa #0x40
        bcs hgr_store_byte
stb_store:
        ldx address
        ldaa output_char
        staa 0,x
        jmp vm_step
op_sto:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        stx address
        ldaa address
        cmpa #0x20
        bcs sto_store
        cmpa #0x40
        bcs hgr_store_word
sto_store:
        ldaa compare_rhs+1
        staa 0,x
        ldaa compare_rhs
        staa 1,x
        jmp vm_step
hgr_store_byte:
        ldx #hgr_one_byte
        bra hgr_store_resource
hgr_store_word:
        ldx #hgr_two_bytes
hgr_store_resource:
        stx hgr_count_ptr
        ldx #resource_hgr
        jsr resource_prefix
        ldx address
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx hgr_count_ptr
        jsr emit_text
        jsr resource_suffix
        jmp vm_step
op_mov:
        jsr fetch_big
        asl operand+1
        rol operand
        ldx operand
        stx copy_left
        jsr pop
        ldx value
        stx copy_src
        jsr pop
        ldx value
        stx copy_dst
        ldaa copy_dst
        cmpa #0x20
        bcs mov_copy
        cmpa #0x40
        bcc mov_copy
hgr_bulk_resource:
        ldx #resource_hgr
        jsr resource_prefix
        ldx copy_dst
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx copy_left
        stx value
        jsr emit_hex_word
        jsr resource_suffix
        jmp vm_step
mov_copy:
        jmp csp_copy_loop
op_lla:
        jsr fetch_big
        jsr local_addr
        ldx address
        stx value
        jmp push_loop
op_lod:
        jsr fetch
        staa levels
        jsr fetch_big
        ldaa levels
        beq lod_current
        ldx lex_parent
        stx scope_ptr
        ldab levels
        decb
lod_parent_loop:
        tstb
        beq lod_scope
        ldx scope_ptr
        cpx #0
        beq lod_system
        ldx 12,x
        stx scope_ptr
        decb
        bra lod_parent_loop
lod_scope:
        ldx scope_ptr
        cpx #0
        beq lod_system
        ldx 4,x
        bra lod_address
lod_current:
        ldx base
lod_address:
        jsr offset_addr
        jmp load_address
lod_system:
        clr value
        clr value+1
        jmp push_loop
op_str:
        jsr fetch
        staa levels
        jsr fetch_big
        jsr pop
        ldx value
        stx compare_rhs
        ldaa levels
        beq str_current
        ldx lex_parent
        stx scope_ptr
        ldab levels
        decb
str_parent_loop:
        tstb
        beq str_scope
        ldx scope_ptr
        cpx #0
        beq str_bad
        ldx 12,x
        stx scope_ptr
        decb
        bra str_parent_loop
str_scope:
        ldx scope_ptr
        cpx #0
        beq str_bad
        ldx 4,x
        bra str_address
str_current:
        ldx base
str_address:
        jsr offset_addr
        ldx address
        ldaa compare_rhs+1
        staa 0,x
        ldaa compare_rhs
        staa 1,x
        jmp vm_step
str_bad:
        jmp unsupported
op_lda:
        jsr fetch
        staa levels
        jsr fetch_big
        ldaa levels
        beq lda_current
        ldx lex_parent
        stx scope_ptr
        ldab levels
        decb
lda_parent_loop:
        tstb
        beq lda_scope
        ldx scope_ptr
        cpx #0
        beq lda_bad
        ldx 12,x
        stx scope_ptr
        decb
        bra lda_parent_loop
lda_scope:
        ldx scope_ptr
        cpx #0
        beq lda_bad
        ldx 4,x
        bra lda_address
lda_current:
        ldx base
lda_address:
        jsr offset_addr
        ldx address
        stx value
        jmp push_loop
lda_bad:
        jmp unsupported
op_ngi:
        jsr pop
        com value
        com value+1
        inc value+1
        beq ngi_carry
        jmp push_loop
ngi_carry:
        inc value
        jmp push_loop
op_lnot:
        jsr pop
        com value
        com value+1
        jmp push_loop
op_equi:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        cpx compare_rhs
        bne compare_false
compare_true:
        clr value
        ldaa #1
        staa value+1
        jmp push_loop
op_equ:
        clr string_inverse
        bra equ_fetch
op_neq:
        ldaa #1
        staa string_inverse
equ_fetch:
        jsr fetch
        cmpa #4
        beq equ_strings
        jmp unsupported
equ_strings:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        ldaa 0,x
        staa compare_count
        ldx compare_rhs
        cmpa 0,x
        bne string_unequal
equ_string_loop:
        tst compare_count
        beq string_equal
        ldx value
        inx
        stx value
        ldaa 0,x
        ldx compare_rhs
        inx
        stx compare_rhs
        cmpa 0,x
        bne string_unequal
        dec compare_count
        bra equ_string_loop
string_equal:
        tst string_inverse
        bne string_false
        jmp compare_true
string_unequal:
        tst string_inverse
        bne string_true
string_false:
        jmp compare_false
string_true:
        jmp compare_true
compare_false:
        clr value
        clr value+1
        jmp push_loop
op_neqi:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        cpx compare_rhs
        beq neqi_false
        jmp compare_true
neqi_false:
        jmp compare_false
op_adi:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldab value+1
        addb compare_rhs+1
        stab value+1
        ldaa value
        adca compare_rhs
        staa value
        jmp push_loop
op_sbi:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldab value+1
        subb compare_rhs+1
        stab value+1
        ldaa value
        sbca compare_rhs
        staa value
        jmp push_loop
op_mpi:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        jsr multiply_words
        jmp push_loop
op_ixa:
        jsr fetch_big
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        stx ix_pointer
        ldaa operand+1
        asla
        staa value+1
        ldaa operand
        rola
        staa value
        jsr multiply_words
        ldab value+1
        addb ix_pointer+1
        stab value+1
        ldaa value
        adca ix_pointer
        staa value
        jmp push_loop
op_ixp:
        jsr fetch
        staa ixp_per
        jsr fetch
        staa ixp_bits
        jsr pop
        ldx value
        stx ixp_index
        jsr pop
        ldx value
        stx ixp_ptr
        clr ixp_quotient
ixp_divide:
        tst ixp_index
        bne ixp_subtract
        ldaa ixp_index+1
        cmpa ixp_per
        bcs ixp_divided
ixp_subtract:
        ldaa ixp_index+1
        suba ixp_per
        staa ixp_index+1
        ldaa ixp_index
        sbca #0
        staa ixp_index
        inc ixp_quotient
        bra ixp_divide
ixp_divided:
        ldaa ixp_quotient
        asla
        adda ixp_ptr+1
        staa ixp_ptr+1
        ldaa ixp_ptr
        adca #0
        staa ixp_ptr
        ldx ixp_ptr
        stx value
        jsr push
        clr value
        ldaa ixp_bits
        staa value+1
        jsr push
        clr value
        clr value+1
ixp_shift:
        tst ixp_index+1
        beq ixp_push_shift
        ldaa value+1
        adda ixp_bits
        staa value+1
        dec ixp_index+1
        bra ixp_shift
ixp_push_shift:
        jmp push_loop
op_ldp:
        jsr pop
        ldaa value+1
        staa bit_shift
        jsr pop
        ldaa value+1
        staa bit_count
        jsr pop
        ldx value
        ldaa 1,x
        staa value
        ldaa 0,x
        staa value+1
ldp_shift_loop:
        tst bit_shift
        beq ldp_mask
        lsr value
        ror value+1
        dec bit_shift
        bra ldp_shift_loop
ldp_mask:
        jsr build_bit_mask
        ldaa value
        anda bit_mask
        staa value
        ldaa value+1
        anda bit_mask+1
        staa value+1
        jmp push_loop
op_stp:
        jsr pop
        ldx value
        stx bit_value
        jsr pop
        ldaa value+1
        staa bit_shift
        jsr pop
        ldaa value+1
        staa bit_count
        jsr pop
        ldx value
        stx bit_ptr
        jsr build_bit_mask
        ldaa bit_value
        anda bit_mask
        staa bit_value
        ldaa bit_value+1
        anda bit_mask+1
        staa bit_value+1
stp_shift_loop:
        tst bit_shift
        beq stp_merge
        asl bit_value+1
        rol bit_value
        asl bit_mask+1
        rol bit_mask
        dec bit_shift
        bra stp_shift_loop
stp_merge:
        ldx bit_ptr
        stx address
        ldaa address
        cmpa #0x20
        bcs stp_store
        cmpa #0x40
        bcc stp_store
        jmp hgr_store_word
stp_store:
        ldaa bit_mask
        coma
        anda 1,x
        oraa bit_value
        staa 1,x
        ldaa bit_mask+1
        coma
        anda 0,x
        oraa bit_value+1
        staa 0,x
        jmp vm_step
build_bit_mask:
        clr bit_mask
        clr bit_mask+1
ldp_mask_loop:
        tst bit_count
        beq ldp_mask_done
        asl bit_mask+1
        rol bit_mask
        inc bit_mask+1
        dec bit_count
        bra ldp_mask_loop
ldp_mask_done:
        rts
multiply_words:
        clr compare_temp
        clr compare_temp+1
        ldab #16
mpi_loop:
        ldaa compare_rhs+1
        anda #1
        beq mpi_shift
        ldaa compare_temp+1
        adda value+1
        staa compare_temp+1
        ldaa compare_temp
        adca value
        staa compare_temp
mpi_shift:
        lsr compare_rhs
        ror compare_rhs+1
        asl value+1
        rol value
        decb
        bne mpi_loop
        ldx compare_temp
        stx value
        rts
op_dvi:
        clr division_mode
        bra divide_common
op_modi:
        ldaa #1
        staa division_mode
divide_common:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        clr division_sign
        clr dividend_sign
        tst value
        bpl dvi_rhs
        inc division_sign
        inc dividend_sign
        jsr negate_value
dvi_rhs:
        tst compare_rhs
        bpl dvi_start
        inc division_sign
        ldx value
        stx compare_temp
        ldx compare_rhs
        stx value
        jsr negate_value
        ldx value
        stx compare_rhs
        ldx compare_temp
        stx value
dvi_start:
        ldx compare_rhs
        cpx #0
        beq dvi_bad
        clr compare_temp
        clr compare_temp+1
dvi_loop:
        ldaa value
        cmpa compare_rhs
        bcs dvi_done
        bhi dvi_subtract
        ldaa value+1
        cmpa compare_rhs+1
        bcs dvi_done
dvi_subtract:
        ldab value+1
        subb compare_rhs+1
        stab value+1
        ldaa value
        sbca compare_rhs
        staa value
        inc compare_temp+1
        bne dvi_loop
        inc compare_temp
        bra dvi_loop
dvi_done:
        tst division_mode
        beq dvi_quotient
        tst dividend_sign
        beq dvi_push
        jsr negate_value
        bra dvi_push
dvi_quotient:
        ldx compare_temp
        stx value
        ldaa division_sign
        anda #1
        beq dvi_push
        jsr negate_value
dvi_push:
        jmp push_loop
dvi_bad:
        jmp unsupported
negate_value:
        com value
        com value+1
        inc value+1
        bne negate_done
        inc value
negate_done:
        rts
op_lor:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldaa value
        oraa compare_rhs
        staa value
        ldaa value+1
        oraa compare_rhs+1
        staa value+1
        jmp push_loop
op_land:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldaa value
        anda compare_rhs
        staa value
        ldaa value+1
        anda compare_rhs+1
        staa value+1
        jmp push_loop
op_lesi:
        ldaa #1
        staa comparison_strict
        bra compare_less
op_leqi:
        clr comparison_strict
compare_less:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
compare_do:
        ; Signed comparison: bias the high bytes then compare low bytes.
        ldaa value
        eora #0x80
        staa compare_lhs_hi
        ldaa compare_rhs
        eora #0x80
        cmpa compare_lhs_hi
        bcs less_false
        bhi less_true
        ldaa value+1
        cmpa compare_rhs+1
        bhi less_false
        bne less_true
        tst comparison_strict
        bne less_false
less_true:
        clr value
        ldaa #1
        staa value+1
        jmp push_loop
less_false:
        clr value
        clr value+1
        jmp push_loop
op_grti:
        ldaa #1
        staa comparison_strict
        bra compare_swap
op_geqi:
        clr comparison_strict
compare_swap:
        jsr pop
        ldx value
        stx compare_rhs
        jsr pop
        ldx value
        stx compare_temp
        ldx compare_rhs
        stx value
        ldx compare_temp
        stx compare_rhs
        jmp compare_do
op_fjp:
        jsr fetch
        staa jump_byte
        jsr pop
        ldaa value+1
        anda #1
        bne branch_done
        jsr branch_target
branch_done:
        jmp vm_step
op_ujp:
        jsr fetch
        staa jump_byte
        jsr branch_target
        jmp vm_step
branch_target:
        ldaa jump_byte
        bita #0x80
        bne branch_back
        ldab pc+1
        addb jump_byte
        stab pc+1
        ldaa pc
        adca #0
        staa pc
        rts
branch_back:
        ; Negative jumps index the backwards displacement table at attr+b-256.
        ldab attr_ptr+1
        addb jump_byte
        stab address+1
        ldaa attr_ptr
        adca #0
        suba #1
        staa address
        jsr back_to_pc
        rts
back_to_pc:
        ldx address
        ldaa 1,x
        staa operand
        ldaa 0,x
        staa operand+1
        ldaa address+1
        suba operand+1
        staa pc+1
        ldaa address
        sbca operand
        staa pc
        ldaa sid
        cmpa #1
        beq back_main
        cmpa #11
        beq back_code11
        ldaa pc
        suba #>overlay_base
        staa pc
        rts
back_code11:
        ldaa pc
        suba #>code11_base
        staa pc
        rts
back_main:
        ldaa pc
        suba #>code1_base
        staa pc
        rts
op_xjp:
        jmp xjp_extended
op_lsa:
        jsr guest_addr
        ldx address
        stx value
        jsr fetch
        tab
        addb pc+1
        stab pc+1
        ldaa pc
        adca #0
        staa pc
        jmp push_loop
op_ldb:
        jsr pop
        ldx value
        stx operand             ; signed byte offset on this path
        jsr pop
        ldx value
        cpx #0x0479
        bne ldb_regular
        ldaa operand
        oraa operand+1
        bne ldb_regular
        clr value
        ldaa apple_window_y
        staa value+1
        jmp push_loop
ldb_regular:
        ldaa value+1
        adda operand+1
        staa address+1
        ldaa value
        adca operand
        staa address
        ldx address
        clr value
        ldaa 0,x
        staa value+1
        jmp push_loop
op_sas:
        jsr fetch
        staa string_limit
        jsr pop
        ldx value
        stx string_ptr
        jsr pop
        ldx value
        stx string_dst
        ldx string_ptr
        ldaa string_ptr
        bne sas_string
        ldaa string_ptr+1
        staa output_char
        ldaa #1
        staa ab_count
        bra sas_length
sas_string:
        ldaa 0,x
        staa ab_count
sas_length:
        ldaa ab_count
        cmpa string_limit
        bcs sas_store_length
        ldaa string_limit
        staa ab_count
sas_store_length:
        ldx string_dst
        staa 0,x
        tst string_ptr
        beq sas_one_char
sas_copy:
        tst ab_count
        beq sas_done
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        ldx string_dst
        inx
        stx string_dst
        staa 0,x
        dec ab_count
        bra sas_copy
sas_one_char:
        ldaa output_char
        staa 1,x
sas_done:
        jmp vm_step
op_cxp:
        ldaa #1
        staa call_kind
        jsr fetch
        staa call_sid
        jsr fetch
        staa call_proc
        ldaa call_sid
        bne cxp_guest
        jmp runtime_call
cxp_guest:
        jmp guest_call
op_clp:
        ldaa #1
        staa call_kind
        ldaa sid
        staa call_sid
        jsr fetch
        staa call_proc
        jmp guest_call
op_cgp:
        clr call_kind
        ldaa #1
        staa call_sid
        jsr fetch
        staa call_proc
        jmp guest_call
op_cip:
        ldaa #2
        staa call_kind
        ldaa sid
        staa call_sid
        jsr fetch
        staa call_proc
        jmp guest_call
op_csp:
        jsr fetch
        cmpa #2
        beq csp_copy
        cmpa #10
        bne csp_not_fill
        jmp csp_fill
csp_not_fill:
        cmpa #38
        beq csp_heap
        cmpa #33
        beq csp_heap
        cmpa #34
        bne csp_not_ioresult
        jmp csp_ioresult
csp_not_ioresult:
        cmpa #4
        bne csp_not_exit
        jmp csp_exit
csp_not_exit:
        cmpa #6
        bne csp_not_write
        jmp csp_unitwrite
csp_not_write:
        cmpa #5
        bne csp_bad
        jmp csp_unitread
csp_bad:
        jmp unsupported
csp_heap:
        jsr pop
        jmp vm_step
csp_copy:
        jsr pop
        ldx value
        stx copy_left
        jsr pop
        ldx value
        stx operand
        jsr pop
        ldab value+1
        addb operand+1
        stab copy_dst+1
        ldaa value
        adca operand
        staa copy_dst
        ldaa copy_dst
        cmpa #0x20
        bcs csp_copy_source
        cmpa #0x40
        bcc csp_copy_source
        ldx #resource_hgr
        jsr resource_prefix
        ldx copy_dst
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx copy_left
        stx value
        jsr emit_hex_word
        jsr resource_suffix
        jmp csp_copy_skip_source
csp_copy_source:
        jsr pop
        ldx value
        stx copy_offset
        jsr pop
        ldab value+1
        addb copy_offset+1
        stab copy_src+1
        ldaa value
        adca copy_offset
        staa copy_src
csp_copy_skip_source:
        ldaa copy_dst
        cmpa #0x20
        bcs csp_copy_loop
        cmpa #0x40
        bcc csp_copy_loop
        jsr pop
        jsr pop
        jmp vm_step
csp_copy_loop:
        ldx copy_left
        cpx #0
        beq csp_copy_done
        ldx copy_src
        ldaa 0,x
        inx
        stx copy_src
        ldx copy_dst
        staa 0,x
        inx
        stx copy_dst
        ldx copy_left
        dex
        stx copy_left
        bra csp_copy_loop
csp_copy_done:
        jmp vm_step
csp_fill:
        jsr pop
        ldaa value+1
        staa output_char
        jsr pop
        ldx value
        stx copy_left
        jsr pop
        ldx value
        stx operand
        jsr pop
        ldab value+1
        addb operand+1
        stab copy_dst+1
        ldaa value
        adca operand
        staa copy_dst
        ; Encounter portraits use FILLCHAR to clear runs on the Apple
        ; graphics page, which overlaps the interpreter on C68.
        cmpa #0x20
        bcs csp_fill_loop
        cmpa #0x40
        bcc csp_fill_loop
        jmp hgr_bulk_resource
csp_fill_loop:
        ldx copy_left
        cpx #0
        beq csp_copy_done
        ldx copy_dst
        ldaa output_char
        staa 0,x
        inx
        stx copy_dst
        ldx copy_left
        dex
        stx copy_left
        bra csp_fill_loop
csp_exit:
        jsr pop
        ldaa value+1
        staa target_proc
        jsr pop
        ldaa value+1
        staa target_sid
csp_exit_loop:
        ldaa sid
        cmpa target_sid
        bne csp_exit_pop
        ldaa proc
        cmpa target_proc
        beq csp_exit_target
csp_exit_pop:
        jsr restore_frame
        bcc csp_exit_continue
        jmp csp_bad
csp_exit_continue:
        bra csp_exit_loop
csp_exit_target:
        ldaa attr_ptr+1
        suba #4
        staa address+1
        ldaa attr_ptr
        sbca #0
        staa address
        jsr back_to_pc
        jmp vm_step

; Runtime calls exercised by the first screen. The parameters are still
; consumed in their original order, so the guest stack follows UCSD calls.
runtime_call:
        ldaa call_proc
        cmpa #11
        bne runtime_not11
        jmp runtime_compare11
runtime_not11:
        cmpa #13
        bne runtime_not13
        jmp runtime_integer
runtime_not13:
        cmpa #17
        bne runtime_not17
        jmp runtime_char
runtime_not17:
        cmpa #19
        bne runtime_not19
        jmp runtime_string
runtime_not19:
        cmpa #25
        bne runtime_not25
        jmp runtime_substring
runtime_not25:
        cmpa #22
        bne runtime_not_newline
        jmp runtime_newline
runtime_not_newline:
        cmpa #29
        bne runtime_unknown
        jmp runtime_goto
runtime_unknown:
        cmpa #23
        bne runtime_unhandled
        jmp runtime_concat
runtime_unhandled:
        jmp runtime_check_leave
runtime_integer:
        jsr pop
        ldaa value+1
        staa text_width
        jsr pop
        ldx value
        stx decimal_value
        jsr pop
        clr decimal_count
        clr decimal_started
        ldx #decimal_buffer
        stx decimal_out_ptr
        tst decimal_value
        bpl integer_positive
        ldx decimal_value
        stx value
        jsr negate_value
        ldx value
        stx decimal_value
        ldx decimal_out_ptr
        ldaa #'-'
        staa 0,x
        inx
        stx decimal_out_ptr
        inc decimal_count
integer_positive:
        ldx #decimal_places
        stx decimal_table_ptr
        ldaa #5
        staa decimal_places_left
integer_place:
        ldx decimal_table_ptr
        ldaa 0,x
        staa compare_rhs
        ldaa 1,x
        staa compare_rhs+1
        inx
        inx
        stx decimal_table_ptr
        clr decimal_digit
integer_subtract:
        ldaa decimal_value
        cmpa compare_rhs
        bcs integer_digit_ready
        bhi integer_do_subtract
        ldaa decimal_value+1
        cmpa compare_rhs+1
        bcs integer_digit_ready
integer_do_subtract:
        ldaa decimal_value+1
        suba compare_rhs+1
        staa decimal_value+1
        ldaa decimal_value
        sbca compare_rhs
        staa decimal_value
        inc decimal_digit
        bra integer_subtract
integer_digit_ready:
        tst decimal_digit
        bne integer_emit_digit
        tst decimal_started
        bne integer_emit_digit
        ldaa decimal_places_left
        cmpa #1
        bne integer_next_place
integer_emit_digit:
        ldaa #1
        staa decimal_started
        ldaa decimal_digit
        adda #'0'
        ldx decimal_out_ptr
        staa 0,x
        inx
        stx decimal_out_ptr
        inc decimal_count
integer_next_place:
        dec decimal_places_left
        bne integer_place
        ldaa text_width
        suba decimal_count
        bcs integer_emit
        staa text_padding
integer_pad:
        tst text_padding
        beq integer_emit
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bra integer_pad
integer_emit:
        ldx #decimal_buffer
        stx decimal_out_ptr
integer_emit_loop:
        tst decimal_count
        beq integer_done
        ldx decimal_out_ptr
        ldaa 0,x
        inx
        stx decimal_out_ptr
        jsr screen_putc
        dec decimal_count
        bra integer_emit_loop
integer_done:
        jmp vm_step
decimal_places: .word 10000,1000,100,10,1
runtime_char:
        jsr pop                 ; width
        ldaa value+1
        staa text_width
        jsr pop                 ; character
        ldaa value+1
        staa output_char
        jsr pop                 ; file variable
        ldaa output_char
        cmpa #12
        beq runtime_clear
        cmpa #11
        beq runtime_clear_bottom
        cmpa #29
        beq runtime_clear_line
        ldaa text_width
        cmpa #2
        bcs char_emit
        deca
        staa text_padding
char_pad:
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bne char_pad
char_emit:
        ldaa output_char
        jsr screen_putc
        jmp vm_step
runtime_clear:
        jsr screen_clear
        jmp vm_step
runtime_clear_bottom:
        ldx screen_pos
clear_bottom_loop:
        cpx #screen_end
        beq clear_bottom_done
        ldaa #' '
        staa 0,x
        inx
        bra clear_bottom_loop
clear_bottom_done:
        jmp vm_step
runtime_clear_line:
        ldaa #40
        suba cursor_x
        staa text_padding
        ldx screen_pos
clear_line_loop:
        tst text_padding
        beq clear_line_done
        ldaa #' '
        staa 0,x
        inx
        dec text_padding
        bra clear_line_loop
clear_line_done:
        jmp vm_step
runtime_string:
        jsr pop                 ; width
        ldaa value+1
        staa text_width
        jsr pop                 ; Pascal string pointer
        ldx value
        stx string_ptr
        jsr pop                 ; file variable
        ldx string_ptr
        ldab 0,x
        stab ab_count
        ldaa text_width
        suba ab_count
        bcs string_loop
        staa text_padding
string_pad:
        tst text_padding
        beq string_loop
        ldaa #' '
        jsr screen_putc
        dec text_padding
        bra string_pad
string_loop:
        tst ab_count
        beq string_done
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        jsr screen_putc
        dec ab_count
        bra string_loop
string_done:
        jmp runtime_string_done
runtime_substring:
        jsr pop
        ldaa value+1
        staa string_limit
        jsr pop
        ldaa value+1
        deca
        staa string_index
        jsr pop
        ldx value
        stx string_dst
        jsr pop
        ldx value
        stx string_ptr
        ldaa 0,x
        suba string_index
        bcs substring_empty
        beq substring_empty
        cmpa string_limit
        bcs substring_length
        ldaa string_limit
substring_length:
        staa ab_count
        ldx string_dst
        staa 0,x
        ldx string_ptr
        ldab string_index
substring_seek:
        tstb
        beq substring_copy
        inx
        decb
        bra substring_seek
substring_copy:
        tst ab_count
        beq substring_done
        inx
        ldaa 0,x
        stx string_ptr
        ldx string_dst
        inx
        stx string_dst
        staa 0,x
        ldx string_ptr
        dec ab_count
        bra substring_copy
substring_empty:
        ldx string_dst
        clr 0,x
substring_done:
        jmp vm_step
runtime_goto:
        jsr pop                 ; y (zero based)
        ldaa value+1
        staa cursor_y
        jsr pop                 ; x (zero based)
        ldaa value+1
        staa cursor_x
        jsr screen_goto
        jmp vm_step
screen_goto:
        ldx #screen_base
        ldab cursor_y
goto_row:
        tstb
        beq goto_column
        stx screen_pos
        ldaa screen_pos+1
        adda #40
        staa screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        ldx screen_pos
        decb
        bra goto_row
goto_column:
        stx screen_pos
        ldaa screen_pos+1
        adda cursor_x
        staa screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        rts
runtime_newline:
        jsr pop                 ; file variable
        ldaa #40
        suba cursor_x
        staa screen_delta
        ldab screen_pos+1
        addb screen_delta
        stab screen_pos+1
        ldaa screen_pos
        adca #0
        staa screen_pos
        clr cursor_x
        inc cursor_y
        jmp vm_step

screen_clear:
        ldx #screen_base
screen_clear_loop:
        ldaa #' '
        staa 0,x
        inx
        cpx #screen_end
        bne screen_clear_loop
        ldx #screen_base
        stx screen_pos
        clr cursor_x
        clr cursor_y
        rts
screen_putc:
        ldx screen_pos
        cpx #screen_end
        beq screen_putc_done
        staa 0,x
        inx
        stx screen_pos
        inc cursor_x
screen_putc_done:
        rts
screen_print:
        ldx #screen_base
        ldab #24
screen_print_row:
        stab screen_rows
        ldab #40
screen_print_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne screen_print_char
        stx screen_print_ptr
        ldaa #13
        jsr outch
        ldaa #10
        jsr outch
        ldx screen_print_ptr
        ldab screen_rows
        decb
        bne screen_print_row
        rts
maze_clear:
        ldaa #1
        staa maze_ready
        ldx #maze_base
maze_clear_loop:
        ldaa #' '
        staa 0,x
        inx
        cpx #maze_end
        bne maze_clear_loop
        rts
maze_draw:
        ldaa sid
        cmpa #20
        beq maze_draw_runner
        rts
maze_draw_runner:
        ldx vm_sp
        ldab #10
maze_args_back:
        dex
        decb
        bne maze_args_back
        ldaa 0,x
        staa maze_x
        ldaa 1,x
        staa maze_x+1
        ldaa 2,x
        staa maze_y
        ldaa 3,x
        staa maze_y+1
        ldaa 4,x
        staa maze_dx
        ldaa 5,x
        staa maze_dx+1
        ldaa 6,x
        staa maze_dy
        ldaa 7,x
        staa maze_dy+1
        ldaa 8,x
        staa maze_left
        ldaa 9,x
        staa maze_left+1
        ldx maze_dx
        cpx #0
        bne maze_not_vertical
        ldaa #'|'
        bra maze_char_ready
maze_not_vertical:
        ldx maze_dy
        cpx #0
        bne maze_diagonal
        ldaa #'-'
        bra maze_char_ready
maze_diagonal:
        ldx maze_dx
        cpx maze_dy
        bne maze_slash
        ldaa #92
        bra maze_char_ready
maze_slash:
        ldaa #'/'
maze_char_ready:
        staa maze_char
maze_draw_loop:
        tst maze_x
        bne maze_next_pixel
        tst maze_y
        bne maze_next_pixel
        ldaa maze_x+1
        cmpa maze_min_x
        bcs maze_next_pixel
        cmpa maze_max_x
        bhi maze_next_pixel
        ldaa maze_y+1
        cmpa #80
        bcc maze_next_pixel
        ldaa maze_y+1
        lsra
        lsra
        staa maze_row
        ldaa maze_x+1
        lsra
        lsra
        staa maze_col
        ldx #maze_base
        ldab maze_row
maze_row_seek:
        tstb
        beq maze_col_seek_start
        stx address
        ldaa address+1
        adda #40
        staa address+1
        ldaa address
        adca #0
        staa address
        ldx address
        decb
        bra maze_row_seek
maze_col_seek_start:
        ldab maze_col
maze_col_seek:
        tstb
        beq maze_plot
        inx
        decb
        bra maze_col_seek
maze_plot:
        ldaa 0,x
        cmpa #' '
        beq maze_plot_char
        cmpa maze_char
        beq maze_plot_char
        ldaa #'+'
        bra maze_plot_store
maze_plot_char:
        ldaa maze_char
maze_plot_store:
        staa 0,x
maze_next_pixel:
        ldx maze_left
        cpx #0
        beq maze_draw_done
        dex
        stx maze_left
        ldaa maze_x+1
        adda maze_dx+1
        staa maze_x+1
        ldaa maze_x
        adca maze_dx
        staa maze_x
        ldaa maze_y+1
        adda maze_dy+1
        staa maze_y+1
        ldaa maze_y
        adca maze_dy
        staa maze_y
        jmp maze_draw_loop
maze_draw_done:
        rts
maze_print:
        ldx #maze_header
        jsr emit_text
        ldx #maze_base
        ldab #20
maze_print_row:
        stab maze_rows
        ldab #40
maze_print_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne maze_print_char
        stx maze_print_ptr
        ldaa #13
        jsr outch
        ldaa #10
        jsr outch
        ldx maze_print_ptr
        ldab maze_rows
        decb
        bne maze_print_row
        rts
; In-place 80x25 view: 24x40 game text at left, 20x40 maze at right.
; The lower right five rows remain available for controls and diagnostics.
ansi_render:
        ldx #ansi_clear
        jsr emit_text
        jsr graphics_screen_state
        ldaa input_context
        bne ansi_check_stairs
        tst graphics_active
        beq ansi_screen_start
        jmp graphics_reward_screen
ansi_check_stairs:
        cmpa #1
        beq ansi_stairs_screen
        cmpa #3
        bne ansi_runner_screen
        ldaa text_preview
        cmpa #'G'
        bne ansi_combat_default
        ldaa text_preview+1
        cmpa #'O'
        bne ansi_combat_default
        ldaa text_preview+3
        cmpa #'B'
        bne ansi_combat_default
        jmp ansi_combat_confirm
ansi_combat_default:
        jmp ansi_combat_screen
ansi_runner_screen:
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_runner_title
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #ansi_runner_menu1
        jsr emit_text
        ldaa #12
        ldab #1
        jsr ansi_pos
        ldx #ansi_runner_menu2
        jsr emit_text
        jmp graphics_runner_overlay
ansi_stairs_screen:
        jsr graphics_party_if_ready
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_stairs_title
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #ansi_stairs_prompt
        jsr emit_text
        bra ansi_screen_done
ansi_screen_start:
        ldx #screen_base
        ldaa #1
        staa ansi_row
ansi_screen_row:
        ldaa ansi_row
        ldab #1
        jsr ansi_pos
        ldab #40
ansi_screen_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne ansi_screen_char
        stx screen_print_ptr
        inc ansi_row
        ldaa ansi_row
        cmpa #25
        beq ansi_screen_done
        ldx screen_print_ptr
        bra ansi_screen_row
ansi_screen_done:
        tst input_context
        bne ansi_preview_done
        tst text_preview_active
        beq ansi_preview_done
        ldaa #20
        ldab #1
        jsr ansi_pos
        ldx #text_preview
        jsr emit_text
ansi_preview_done:
        tst graphics_active
        beq ansi_maze_ready
        jmp graphics_combat_pane
ansi_maze_ready:
        tst input_context
        bne ansi_check_maze_ready
        jmp ansi_location_art
ansi_check_maze_ready:
        tst maze_ready
        beq ansi_debug
ansi_maze_visible:
        ldx #maze_base
ansi_maze_begin:
        ldaa #1
        staa ansi_row
ansi_maze_row:
        ldaa ansi_row
        ldab #41
        jsr ansi_pos
        ldab #40
ansi_maze_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne ansi_maze_char
        stx maze_print_ptr
        inc ansi_row
        ldaa ansi_row
        cmpa #21
        beq ansi_debug
        tst graphics_active
        beq ansi_maze_continue
        cmpa #5
        bne ansi_maze_continue
        jmp graphics_portrait
ansi_maze_continue:
        ldx maze_print_ptr
        bra ansi_maze_row
ansi_debug:
        jsr graphics_hint_position
        ldaa input_context
        cmpa #1
        bne ansi_controls_check_runner
        ldx #ansi_stairs_controls
        bra ansi_controls_emit
ansi_controls_check_runner:
        cmpa #2
        bne ansi_controls_check_combat
        ldx #ansi_controls
        bra ansi_controls_emit
ansi_controls_check_combat:
        cmpa #3
        beq ansi_controls_combat
        cmpa #4
        bne ansi_controls_game
        ldx #ansi_confirm_controls
        bra ansi_controls_emit
ansi_controls_combat:
        ldx #ansi_combat_controls
        bra ansi_controls_emit
ansi_controls_game:
        ldx #ansi_game_controls
ansi_controls_emit:
        jsr emit_text
ansi_debug_state:
        ldaa #22
        ldab #41
        jsr ansi_pos
        ldx #ansi_debug_text
        jsr emit_text
        ldaa sid
        jsr emit_hex_byte
        ldaa #':'
        jsr outch
        ldaa proc
        jsr emit_hex_byte
        ldaa #':'
        jsr outch
        ldx pc
        stx value
        jsr emit_hex_word
        ldx #ansi_east_text
        jsr emit_text
        ldaa globals+50
        jsr ansi_number
        ldx #ansi_north_text
        jsr emit_text
        ldaa globals+48
        jsr ansi_number
        ldx #ansi_level_text
        jsr emit_text
        jsr ansi_dungeon_level
        jsr ansi_number
        ldx #ansi_heading_text
        jsr emit_text
        ldaa globals+44
        jsr ansi_number
        ldaa #23
        ldab #41
        jsr ansi_pos
        ldx #ansi_last_key
        jsr emit_text
        ldaa last_key
        cmpa #32
        bcs ansi_key_other
        cmpa #127
        bcc ansi_key_other
        bra ansi_key_emit
ansi_key_other:
        ldaa #'?'
ansi_key_emit:
        jsr outch
        ldaa input_context
        cmpa #2
        bne ansi_key_done
        ldaa last_key
        cmpa #'W'
        beq ansi_check_blocked
        cmpa #'F'
        bne ansi_key_done
ansi_check_blocked:
        ldaa globals+50
        cmpa previous_x
        bne ansi_key_done
        ldaa globals+48
        cmpa previous_y
        bne ansi_key_done
        ldx #ansi_blocked_text
        jsr emit_text
ansi_key_done:
        ldaa #24
        ldab #41
        jsr ansi_pos
        ldx #ansi_resource_text
        jsr emit_text
        ldaa #25
        ldab #41
        jsr ansi_pos
        jsr ansi_last_resource
        beq ansi_render_done
        ldaa 0,x
        cmpa #13
        bne ansi_resource_copy
        inx
        inx
ansi_resource_copy:
        ldab #39
ansi_resource_loop:
        ldaa 0,x
        cmpa #4
        beq ansi_render_done
        cmpa #13
        beq ansi_render_done
        jsr outch
        inx
        decb
        bne ansi_resource_loop
ansi_render_done:
        rts
; A=row, B=column. Preserve X, which points into a screen buffer.
ansi_pos:
        stx ansi_saved_x
        staa ansi_number_value
        stab ansi_column
        ldx #ansi_csi
        jsr emit_text
        ldaa ansi_number_value
        jsr ansi_number
        ldaa #';'
        jsr outch
        ldaa ansi_column
        jsr ansi_number
        ldaa #'H'
        jsr outch
        ldx ansi_saved_x
        rts
ansi_number:
        clrb
ansi_number_tens:
        cmpa #10
        bcs ansi_number_ones
        suba #10
        incb
        bra ansi_number_tens
ansi_number_ones:
        staa ansi_number_value
        tstb
        beq ansi_number_last
        tba
        adda #'0'
        jsr outch
ansi_number_last:
        ldaa ansi_number_value
        adda #'0'
        jmp outch
ansi_clear: .byte 27
        .ascii "[2J"
        .byte 4
ansi_csi: .byte 27
        .ascii "["
        .byte 4
ansi_erase_line: .byte 27
        .ascii "[2K"
        .byte 4
ansi_controls: .ascii "F/W forward  L/A left  R/D right"
        .byte 4
ansi_game_controls: .ascii "Prompt at left"
        .byte 4
ansi_stairs_controls: .ascii "STAIRS: Y up  N stay in maze"
        .byte 4
ansi_stairs_title: .ascii "STAIRS GOING UP"
        .byte 4
ansi_stairs_prompt: .ascii "TAKE THEM (Y/N)?"
        .byte 4
ansi_runner_title: .ascii "MAZE COMMANDS"
        .byte 4
ansi_runner_menu1: .ascii "F)ORWARD L)EFT R)IGHT K)ICK"
        .byte 4
ansi_runner_menu2: .ascii "C)AMP S)TATUS I)NSPECT Q)UICK T)IME"
        .byte 4
ansi_debug_text: .ascii "W68 "
        .byte 4
ansi_east_text: .ascii " E"
        .byte 4
ansi_north_text: .ascii " N"
        .byte 4
ansi_level_text: .ascii " L"
        .byte 4
ansi_heading_text: .ascii " H"
        .byte 4
ansi_last_key: .ascii "Last key: "
        .byte 4
ansi_blocked_text: .ascii "  BLOCKED"
        .byte 4
ansi_resource_text: .ascii "Last resource:"
        .byte 4
maze_header: .ascii "W68 MAZE\r\n"
        .byte 4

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
        jsr graphics_check_begin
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
        ldaa #1
        staa text_preview_active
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
        jsr maze_set_viewport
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
        jsr maze_draw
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
        ldaa call_sid
        jsr emit_hex_byte
        jmp resource_suffix
resource_prefix:
        stx last_resource_ptr
        tst ansi_mode
        beq resource_prefix_plain
        ldaa #25
        ldab #1
        jsr ansi_pos
        ldx #ansi_erase_line
        jsr emit_text
        ldx last_resource_ptr
        inx
        inx
resource_prefix_plain:
        jmp emit_text
resource_suffix:
        tst ansi_mode
        beq resource_suffix_plain
        ldaa #']'
        jmp outch
resource_suffix_plain:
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
resource_disk_read_text: .ascii "\r\n[RESOURCE disk.read file=SCEN.DAT block="
        .byte 4
resource_disk_directory: .ascii "\r\n[RESOURCE disk.read file=DIR.DAT block="
        .byte 4
resource_disk_messages: .ascii "\r\n[RESOURCE disk.read file=MESGS.DAT block="
        .byte 4
resource_disk_write: .ascii "\r\n[RESOURCE disk.write file=SCEN.DAT block="
        .byte 4
resource_disk_bytes: .ascii " bytes="
        .byte 4
resource_asset: .ascii "\r\n[RESOURCE asset.WIZ segment="
        .byte 4
resource_hgr: .ascii "\r\n[RESOURCE graphics.HGR dst="
        .byte 4
hgr_one_byte: .ascii "0001"
        .byte 4
hgr_two_bytes: .ascii "0002"
        .byte 4
call_regular:
        jsr ensure_segment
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
        jsr fetch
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
        jmp vm_step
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
        cpx #native_extra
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
        staa load_left
        staa overlay_size
        ldaa 1,x
        staa load_left+1
        staa overlay_size+1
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
        .word 7766,7012,5588,50,1584,7014,196
        .word 4740,3486,5736,5900,6334,5034,4952

; FMS sequential byte reads. All data remains on a private FLEX drive.
clear_file_fcb:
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
        rts
load_segment:
        jsr resource_asset_emit
        jsr clear_file_fcb
        ldaa #'W'
        staa file_fcb+4
        ldaa #'I'
        staa file_fcb+5
        ldaa #'Z'
        staa file_fcb+6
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
        staa file_fcb+3
        staa file_fcb
        ldaa #'D'
        staa file_fcb+12
        ldaa #'A'
        staa file_fcb+13
        ldaa #'T'
        staa file_fcb+14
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
        cmpa #20
        bne keyboard_check_runner
        ldaa #1
        staa input_context
        bra keyboard_context_done
keyboard_check_runner:
        cmpa #14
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
        staa last_key
        ldaa globals+50
        staa previous_x
        ldaa globals+48
        staa previous_y
        ldaa last_key
        ldx keyboard_dest
        staa 0,x
        jmp input_ack
unit_bad:
        jmp unsupported
scenario_read:
        ldab scenario_block
        ldaa scenario_block+1
        tstb
        beq scenario_check_low
        decb
        bne scenario_bad_block
        cmpa #9
        bcc scenario_check_messages
        adda #107               ; blocks 256 through 264 in SCEN.DAT
        bra scenario_select
scenario_check_low:
        cmpa #149
        bcc scenario_low_data
        cmpa #6
        bcc scenario_bad_block
        incb                   ; DIR.DAT
        bra scenario_read_only
scenario_low_data:
        suba #149               ; low byte of block - 149
        bra scenario_select
scenario_check_messages:
        cmpa #24
        bcc scenario_bad_block
        ldab #2
        suba #9                 ; low byte of block - 265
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
        jsr clear_file_fcb
        ldaa #1
        staa file_fcb+3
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
        stx file_fcb+4
        ldaa #'R'
        staa file_fcb+6
        bra scenario_name_extension
scenario_name_messages:
        ldx #0x4d45             ; ME
        stx file_fcb+4
        ldx #0x5347             ; SG
        stx file_fcb+6
        ldaa #'S'
        staa file_fcb+8
        bra scenario_name_extension
scenario_name_data:
        tst party_file
        beq scenario_name_scenario
        ldx #0x5041             ; PA
        stx file_fcb+4
        ldx #0x5254             ; RT
        stx file_fcb+6
        ldaa #'Y'
        staa file_fcb+8
        bra scenario_name_extension
scenario_name_scenario:
        ldx #0x5343             ; SC
        stx file_fcb+4
        ldx #0x454e             ; EN
        stx file_fcb+6
scenario_name_extension:
        ldaa #'D'
        staa file_fcb+12
        ldaa #'A'
        staa file_fcb+13
        ldaa #'T'
        staa file_fcb+14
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
guest_alias_gap: .space 224,0
flex_sp: .word 0
fixture_mode: .byte 0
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
maze_min_x: .byte 0
maze_max_x: .byte 81
maze_x: .word 0
maze_y: .word 0
maze_dx: .word 0
maze_dy: .word 0
maze_left: .word 0
maze_row: .byte 0
maze_col: .byte 0
maze_char: .byte 0
maze_rows: .byte 0
maze_print_ptr: .word 0
ansi_mode: .byte 0
text_preview_active: .byte 0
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
last_resource_ptr: .word 0
code_copy_src: .word 0
code_copy_dst: .word 0
code_copy_left: .word 0
apple_window_y: .byte 0
keyboard_dest: .word 0
file_fcb: .space 320,0
app_end:

; Segment 1 occupies $2700..$3451. Keep party bookkeeping in the gap before
; the demand-loaded overlay at $3500, so the main command stays below $2700.
        .org 0x3452
party_maintain:
        ldaa 0,x
        staa party_caller_sid
        ldaa 1,x
        staa party_caller_proc
        tst party_suspended
        beq party_check_training
        ldaa party_caller_sid
        cmpa #17
        beq party_maintain_done
        cmpa #1
        bne party_restore
        ldaa party_caller_proc
        cmpa #14
        beq party_maintain_done
party_restore:
        ldaa party_saved
        staa globals+4
        clr party_suspended
        rts
party_check_training:
        ldaa party_caller_sid
        cmpa #1
        bne party_check_castle
        ldaa party_caller_proc
        cmpa #14
        bne party_maintain_done
        tst globals+4
        bne party_maintain_done
        tst party_saved
        beq party_maintain_done
        ldaa #1
        staa party_suspended
        rts
party_check_castle:
        jsr party_pack
        ldx #party_buffer
        stx party_src
        ldx #party_saved
        stx party_dst
        ldab #7
party_compare:
        ldx party_src
        ldaa 0,x
        inx
        stx party_src
        ldx party_dst
        cmpa 0,x
        bne party_changed
        inx
        stx party_dst
        decb
        bne party_compare
party_maintain_done:
        rts
party_changed:
        jmp party_save
party_pack:
        ldaa globals+4
        staa party_buffer
        ldx #globals+134
        stx party_src
        ldx #party_buffer+1
        stx party_dst
        ldab #6
party_pack_loop:
        ldx party_src
        ldaa 0,x
        inx
        inx
        stx party_src
        ldx party_dst
        staa 0,x
        inx
        stx party_dst
        decb
        bne party_pack_loop
        rts

emit_hex_word:
        ldaa value
        jsr emit_hex_byte
        ldaa value+1
        jmp emit_hex_byte

; The largest overlay ends at $5355. This area holds the saved choice and
; the small FLEX write routine, clear of globals at $5400.
        .org 0x5356
party_mark_saved:
        ldx #party_buffer
        stx party_src
        ldx #party_saved
        stx party_dst
        ldab #7
party_mark_loop:
        ldx party_src
        ldaa 0,x
        inx
        stx party_src
        ldx party_dst
        staa 0,x
        inx
        stx party_dst
        decb
        bne party_mark_loop
        rts
party_save:
        ldaa #1
        staa party_file
        staa scenario_mode
        clr scenario_file
        clr scenario_skip
        clr scenario_skip+1
        clr scenario_block
        clr scenario_block+1
        ldx #party_buffer
        stx load_dest
        ldx #7
        stx load_left
        jsr scenario_prepare
        clr party_file
        bcs party_save_done
        jsr party_mark_saved
party_save_done:
        rts
resource_party_disk_write: .ascii "\r\n[RESOURCE disk.write file=PARTY.DAT block="
        .byte 4
party_buffer: .space 7,0
party_saved: .space 7,0
party_src: .word 0
party_dst: .word 0
party_caller_sid: .byte 0
party_caller_proc: .byte 0
party_suspended: .byte 0
party_file: .byte 0
combat_actor: .space 16,4
case_low_hi: .byte 0
case_high_hi: .byte 0

; Dynamic guest frames grow upward from $616E. Keep this interpreter island
; above their observed combat high-water mark and below segment 1 at $7200.
        .org 0x7000
xjp_extended:
        ; Pascal case bounds are signed little-endian words. Subtracting the
        ; lower bound yields the table slot for compact case ranges.
        ldaa pc+1
        anda #1
        beq xjp_aligned
        inc pc+1
xjp_aligned:
        jsr fetch
        staa case_low
        jsr fetch
        staa case_low_hi
        jsr fetch
        staa case_high
        jsr fetch
        staa case_high_hi
        jsr fetch
        cmpa #0xb9
        bne xjp_bad
        jsr fetch                 ; default UJP displacement
        jsr pop
        ldaa value+1
        suba case_low
        staa operand+1
        ldaa value
        sbca case_low_hi
        bne xjp_default          ; outside a compact case table
        ldaa case_high
        suba case_low
        staa compare_rhs+1
        ldaa case_high_hi
        sbca case_low_hi
        bne xjp_bad              ; tables over 256 entries are not supported
        ldaa operand+1
        cmpa compare_rhs+1
        bhi xjp_default
        tab
        jsr code_addr
        ldx address
xjp_seek:
        tstb
        beq xjp_slot
        inx
        inx
        decb
        bra xjp_seek
xjp_slot:
        stx address
        jsr back_to_pc
        jmp vm_step
xjp_default:
        ldaa pc+1
        suba #2
        staa pc+1
        ldaa pc
        sbca #0
        staa pc
        jmp vm_step
xjp_bad:
        jmp unsupported

; Acknowledge long FLEX paging and combat resolution before VM work begins.
input_ack:
        tst ansi_mode
        beq input_ack_done
        ldaa text_preview_active
        cmpa #2
        bne input_ack_context
        clr text_preview_active
input_ack_context:
        ldaa input_context
        cmpa #4
        bne input_ack_stairs
        ldaa last_key
        cmpa #13
        bne input_ack_done
        ldx #ansi_combat_loading
        bra input_ack_print
input_ack_stairs:
        cmpa #1
        bne input_ack_town
        ldaa last_key
        cmpa #'Y'
        bne input_ack_stairs_loading
        clr text_preview_active
        bra input_ack_done
input_ack_stairs_loading:
        cmpa #'N'
        bne input_ack_done
        ldx #ansi_maze_loading
        bra input_ack_print
input_ack_town:
        ldaa party_caller_sid
        cmpa #8
        bne input_ack_camp
        ldaa last_key
        cmpa #'M'
        bne input_ack_done
        ldx #ansi_camp_loading
        bra input_ack_print
input_ack_camp:
        cmpa #18
        bne input_ack_done
        ldaa last_key
        cmpa #'L'
        bne input_ack_done
        ldx #ansi_stairs_loading
input_ack_print:
        ldaa #23
        ldab #1
        jsr ansi_pos
        jsr emit_text
input_ack_done:
        jmp vm_step

ansi_combat_confirm:
        ldaa #4
        staa input_context
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #ansi_confirm_prompt
        jsr emit_text
        ldaa #12
        ldab #1
        jsr ansi_pos
        ldx #ansi_confirm_back
        jsr emit_text
        jmp graphics_party_and_done
ansi_confirm_prompt: .ascii "PRESS RETURN TO FIGHT"
        .byte 4
ansi_confirm_back: .ascii "B)ACK TO REDO OPTIONS"
        .byte 4
ansi_confirm_controls: .ascii "RETURN fight  B redo options"
        .byte 4
ansi_camp_loading: .ascii "Entering Camp; loading FLEX data..."
        .byte 4
ansi_stairs_loading: .ascii "Leaving Camp; loading FLEX data..."
        .byte 4
ansi_maze_loading: .ascii "Entering maze; loading FLEX data..."
        .byte 4
ansi_combat_loading: .ascii "Resolving combat round..."
        .byte 4

runtime_compare11:
        jsr pop
        jsr pop
        jsr pop
        clr value
        clr value+1
        jmp push_loop

; The immutable copy of segment 1 occupies $7200..$7F51. Use its remaining
; bytes for the combat view, clear of the maze grid at $8000.
        .org 0x7F52
ansi_combat_screen:
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #10
        ldab #1
        jsr ansi_pos
        ldx #combat_actor
        jsr emit_text
        ldx #graphics_base+280  ; guest action menu at graphics rows 8 and 9
        stx graphics_line_ptr
        ldaa #11
        staa graphics_line_row
        ldaa #13
        staa graphics_line_limit
        jsr graphics_render_rows
        jmp graphics_party_and_done
ansi_combat_title: .ascii "COMBAT"
        .byte 4
ansi_combat_controls: .ascii "Choose an action"
        .byte 4
combat_capture_actor:
        ldaa sid
        cmpa #12
        bne combat_capture_done
        ldx pc
        cpx #0x0828            ; CUTIL_P02 prints the acting character here
        bne combat_capture_done
        ldx vm_sp
        dex
        dex
        ldx 0,x
        ldab 0,x
        beq combat_capture_done
        cmpb #15
        bhi combat_capture_done
        stx string_ptr
        ldx #combat_actor
        stx string_dst
combat_capture_loop:
        ldx string_ptr
        inx
        stx string_ptr
        ldaa 0,x
        ldx string_dst
        staa 0,x
        inx
        stx string_dst
        decb
        bne combat_capture_loop
        ldaa #4
        staa 0,x
combat_capture_done:
        rts

; X is the destination Pascal string, A is the available length.
runtime_concat_copy:
        cmpa ab_count
        bcs concat_count
        ldaa ab_count
concat_count:
        staa ab_count
        ldab 0,x
        aba
        staa 0,x
concat_seek:
        tstb
        beq concat_ready
        inx
        decb
        bra concat_seek
concat_ready:
        stx string_dst
        ldx string_ptr
        jmp substring_copy

; Screen text ends at $87C0 and the guest operand stack starts at $8800.
        .org 0x87c0
runtime_concat:
        jsr pop                 ; maximum combined length
        ldaa value+1
        tst value
        beq concat_limit
        ldaa #255              ; Pascal strings have a one-byte length
concat_limit:
        staa string_limit
        jsr pop                 ; source string
        ldx value
        stx string_ptr
        ldaa 0,x
        staa ab_count
        jsr pop                 ; destination string
        ldx value
        ldaa string_limit
        suba 0,x
        bcc concat_append
        ldaa string_limit
        staa 0,x
        jmp vm_step
concat_append:
        jmp runtime_concat_copy

csp_ioresult:
        clr value
        clr value+1
        jmp push_loop

; Apple graphics text occupies the same 40-column pane as the maze. During an
; encounter, P31 positions the cursor and P32 draws one glyph. The 24-row
; capture uses its own buffer, so combat can leave the maze view intact.
; Reserve display code space starting at $6B00 above the guest frames. Reject
; deeper guest frames before they can overwrite this capture code and state.
        .org 0x6b00
graphics_frame_guard:
        ldaa base+1
        adda local_bytes+1
        ldaa base
        adca local_bytes
        cmpa #0x6b
        bcs graphics_frame_ok
        jmp failed
graphics_frame_ok:
        rts
maze_set_viewport:
        ldaa sid
        cmpa #20
        beq maze_viewport
        jmp portrait_select
maze_viewport:
        ldx pc
        cpx #0x04c1             ; RUNNER_P02's P26 call sets the drawing window
        bne maze_frame_done
        ldx vm_sp
        ldab #8
maze_viewport_back:
        dex
        decb
        bne maze_viewport_back
        ldaa 1,x
        staa maze_min_x
        ldaa 5,x
        staa maze_max_x
        cmpa #81
        bne maze_frame_done
        tst maze_min_x
        bne maze_frame_done
        jsr maze_clear
maze_frame_done:
        rts
graphics_check_begin:
        tst ansi_mode
        beq graphics_begin_done
        ldx string_ptr
        ldaa 0,x
        cmpa #12
        bne graphics_begin_done
        ldaa 1,x
        cmpa #'A'
        bne graphics_begin_done
        ldaa 2,x
        cmpa #'N'
        bne graphics_begin_done
        ldaa 3,x
        cmpa #' '
        bne graphics_begin_done
        ldaa 4,x
        cmpa #'E'
        bne graphics_begin_done
        ldaa #1
        staa graphics_active
        clr graphics_reward_pending
        clr graphics_enemy_group
        clr graphics_enemy_group+1
        ldx #graphics_base
graphics_begin_clear:
        ldaa #' '
        staa 0,x
        inx
        cpx #graphics_end
        bne graphics_begin_clear
        ldx #screen_base+640
graphics_begin_log_clear:
        ldaa #' '
        staa 0,x
        inx
        cpx #screen_end
        bne graphics_begin_log_clear
graphics_begin_done:
        rts

graphics_screen_state:
        tst graphics_active
        beq graphics_state_done
        ldaa input_context
        cmpa #2
        beq graphics_state_maze
        ldaa party_caller_sid
        cmpa #18
        bne graphics_state_done
graphics_state_maze:
        clr graphics_active
        ldaa #0xff
        staa portrait_id
graphics_state_done:
        rts

graphics_set_cursor:
        tst ansi_mode
        beq graphics_cursor_done
        jsr graphics_find_enemies
        ldx vm_sp
        dex
        dex
        ldaa 0,x
        bne graphics_cursor_done
        ldab 1,x
        beq graphics_cursor_done
        cmpb #25
        bcc graphics_cursor_done
        stab graphics_y
        dex
        dex
        ldaa 0,x
        bne graphics_cursor_done
        ldab 1,x
        beq graphics_cursor_done
        cmpb #41
        bcc graphics_cursor_done
        ldaa graphics_y
        staa graphics_cursor_row
        jsr graphics_position
        stx graphics_ptr
graphics_cursor_done:
        rts

; A=one-based row, B=one-based column; return address in X.
graphics_position:
        stab graphics_col
        ldx #graphics_rows
graphics_row_seek:
        deca
        beq graphics_row_found
        inx
        inx
        bra graphics_row_seek
graphics_row_found:
        ldx 0,x
        ldab graphics_col
graphics_col_seek:
        decb
        beq graphics_position_done
        inx
        bra graphics_col_seek
graphics_position_done:
        rts

graphics_clear_rect:
        tst ansi_mode
        beq graphics_rect_skip
        ldaa sid
        cmpa #20
        bne graphics_clear_combat
        ldx pc
        cpx #0x065f             ; RUNNER_P11 clears the six party rows
        bne graphics_clear_combat
        ldaa #1
        staa graphics_party_ready
        bra graphics_rect_args
graphics_clear_combat:
        tst graphics_active
        beq graphics_rect_skip
        clra
        bra graphics_rect_args
graphics_rect_skip:
        rts
graphics_rect_args:
        ldx vm_sp
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_h
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_w
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_y
        dex
        dex
        ldab 1,x
        beq graphics_rect_done
        stab graphics_x
        tsta
        beq graphics_rect_capture
        ldab #40                ; pad the guest's 38-column party field
        stab graphics_w
graphics_rect_capture:
        jsr graphics_reward_snapshot
        jsr graphics_log_snapshot
graphics_rect_row:
        ldaa graphics_y
        cmpa #25
        bcc graphics_rect_done
        ldab graphics_x
        cmpb #41
        bcc graphics_rect_done
        jsr graphics_position
        ldaa graphics_w
        staa graphics_n
graphics_rect_char:
        ldaa #' '
        staa 0,x
        inx
        dec graphics_n
        beq graphics_rect_next
        inc graphics_col
        ldaa graphics_col
        cmpa #41
        bcs graphics_rect_char
graphics_rect_next:
        inc graphics_y
        dec graphics_h
        bne graphics_rect_row
graphics_rect_done:
        rts

; P30 clears the four-line attack window before the next action. Save its
; contents as the two most recent actions before that erase happens.
graphics_log_snapshot:
        tst graphics_reward_pending
        bne graphics_log_done
        ldaa graphics_x
        cmpa #1
        bne graphics_log_done
        ldaa graphics_y
        cmpa #11
        bne graphics_log_done
        ldx #graphics_base+400
graphics_log_scan:
        ldaa 0,x
        cmpa #' '
        bne graphics_log_save
        inx
        cpx #graphics_base+560
        bne graphics_log_scan
        bra graphics_log_done
graphics_log_save:
        jsr graphics_check_announcement
        bcs graphics_log_done
        ldx #screen_base+800
        stx graphics_log_src
        ldx #screen_base+640
        stx graphics_log_dst
        ldab #160
        jsr graphics_log_copy
        ldx #graphics_base+400
        stx graphics_log_src
        ldx #screen_base+800
        stx graphics_log_dst
        ldab #160
        jsr graphics_log_copy
        ; Return from the confirmation screen leaves the log pane visible
        ; while the guest resolves the round. Update only those eight rows.
        ldaa input_context
        cmpa #4
        bne graphics_log_done
        ldaa last_key
        cmpa #13
        bne graphics_log_done
        jsr graphics_render_log
        jsr graphics_update_enemies
graphics_log_done:
        rts

; CUTIL_P37 draws the group list at this P31 call. Its LDA 2,16
; addresses the combat frame's group table, with group zero for the party.
graphics_find_enemies:
        ldaa sid
        cmpa #12
        bne graphics_enemy_found
        ldx pc
        cpx #0x1706
        bne graphics_enemy_found
        ldx lex_parent
        ldx 12,x
        ldaa 5,x
        adda #0x42              ; 30-byte frame offset plus 292-byte party group
        staa graphics_enemy_group+1
        ldaa 4,x
        adca #1
        staa graphics_enemy_group
graphics_enemy_found:
        rts

; The guest keeps defeated monster slots until the round ends. Read their
; statuses to show the remaining count and the count still able to act.
graphics_update_enemies:
        ldx graphics_enemy_group
        beq graphics_enemies_done
        stx graphics_enemy_ptr
        ldaa #1
        staa graphics_enemy_row
graphics_enemy_next:
        ldx graphics_enemy_ptr
        ldab 2,x               ; slots in this group, at most nine
        beq graphics_enemy_advance
        cmpb #10
        bcc graphics_enemy_advance
        ldaa #'0'
        staa graphics_enemy_alive
        staa graphics_enemy_able
graphics_enemy_count:
        ldaa 20,x              ; first member at +8, status at member +12
        cmpa #5
        bcc graphics_enemy_member_done
        inc graphics_enemy_alive
        tsta
        bne graphics_enemy_member_done
        inc graphics_enemy_able
graphics_enemy_member_done:
        ldaa #14               ; seven words per member
graphics_enemy_member_step:
        inx
        deca
        bne graphics_enemy_member_step
        decb
        bne graphics_enemy_count
        jsr graphics_render_enemy_counts
graphics_enemy_advance:
        ldaa graphics_enemy_ptr+1
        adda #0x24
        staa graphics_enemy_ptr+1
        ldaa graphics_enemy_ptr
        adca #1
        staa graphics_enemy_ptr
        inc graphics_enemy_row
        ldaa graphics_enemy_row
        cmpa #5
        bne graphics_enemy_next
graphics_enemies_done:
        rts

graphics_render_enemy_counts:
        ldaa graphics_enemy_row
        ldab #16               ; count after "1) " on the guest row
        jsr graphics_position
        ldaa 0,x
        cmpa #'0'
        bcs graphics_enemy_counts_done
        cmpa #'9'
        bhi graphics_enemy_counts_done
        ldaa graphics_enemy_alive
        cmpa 0,x
        beq graphics_enemy_scan_start
        staa 0,x
        ldaa graphics_enemy_row
        ldab #56
        jsr ansi_pos
        ldaa graphics_enemy_alive
        jsr outch
graphics_enemy_scan_start:
        ldaa graphics_enemy_row
        ldab #38               ; end of the 26-column guest group field
        jsr graphics_position
        ldab #78
graphics_enemy_scan:
        dex
        decb
        cmpb #56
        bls graphics_enemy_counts_done
        ldaa 1,x
        cmpa #')'
        bne graphics_enemy_scan
        ldaa graphics_enemy_able
        cmpa 0,x
        beq graphics_enemy_counts_done
        staa 0,x
        ldaa graphics_enemy_row
        jsr ansi_pos
        ldaa graphics_enemy_able
        jmp outch
graphics_enemy_counts_done:
        rts

graphics_log_copy:
graphics_log_copy_byte:
        ldx graphics_log_src
        ldaa 0,x
        inx
        stx graphics_log_src
        ldx graphics_log_dst
        staa 0,x
        inx
        stx graphics_log_dst
        decb
        bne graphics_log_copy_byte
        rts

; Save the victory lines before RUNNER clears the graphics pane. The pending
; notice is shown once at the next maze command wait.
graphics_reward_snapshot:
        ldaa graphics_x
        cmpa #13
        bne graphics_reward_done
        ldaa graphics_y
        cmpa #1
        bne graphics_reward_done
        ldaa graphics_base+12
        cmpa #'F'
        bne graphics_reward_done
        ldaa graphics_base+13
        cmpa #'O'
        bne graphics_reward_done
        ldaa graphics_base+14
        cmpa #'R'
        bne graphics_reward_done
        ldaa #1
        staa graphics_reward_pending
        ldx #graphics_base
        stx graphics_log_src
        ldx #screen_base+640
        stx graphics_log_dst
        ldab #120
        jsr graphics_log_copy
        ldx #graphics_base+400       ; four graphics message rows: gold and items
        stx graphics_log_src
        ldx #screen_base+760
        stx graphics_log_dst
        ldab #160
        jsr graphics_log_copy
graphics_reward_done:
        rts

graphics_put_glyph:
        tst graphics_active
        bne graphics_glyph_cursor
        tst graphics_party_ready
        beq graphics_glyph_skip
        ldaa graphics_cursor_row
        cmpa #17
        bcs graphics_glyph_skip
        cmpa #23
        bcs graphics_glyph_cursor
graphics_glyph_skip:
        rts
graphics_glyph_cursor:
        ldx graphics_ptr
        beq graphics_glyph_done
        ; P31 validates the position; column 41 stops a row from overflowing.
        ldaa graphics_col
        cmpa #41
        bcc graphics_glyph_done
        ldx vm_sp
        dex
        dex
        ldab 1,x
        subb #<graphics_glyph_base
        stab graphics_delta+1
        ldaa 0,x
        sbca #>graphics_glyph_base
        bcs graphics_glyph_done
        cmpa #3
        bcc graphics_glyph_done
        staa graphics_delta
        ldab graphics_delta+1
        andb #7
        bne graphics_glyph_done
        lsr graphics_delta
        ror graphics_delta+1
        lsr graphics_delta
        ror graphics_delta+1
        lsr graphics_delta
        ror graphics_delta+1
        ldaa graphics_delta
        bne graphics_glyph_done
        ldaa graphics_delta+1
        adda #32
        cmpa #127
        bcc graphics_glyph_done
        ldx graphics_ptr
        staa 0,x
        inx
        stx graphics_ptr
        inc graphics_col
graphics_glyph_done:
        rts

graphics_reward_screen:
        ldaa #5
        staa input_context
        ldaa #9
        ldab #1
        jsr ansi_pos
        ldx #graphics_reward_title
        ldaa party_caller_sid
        cmpa #19
        beq graphics_reward_rows
        ldaa #6
        staa input_context
        ldx #ansi_combat_title
        jsr emit_text
        ldaa #11
        ldab #1
        jsr ansi_pos
        ldx #text_preview
        jsr emit_text
        jmp graphics_party_and_done
graphics_reward_rows:
        jsr emit_text
        jsr graphics_render_party
        ldx #graphics_base
        stx graphics_line_ptr
        ldaa #10
        staa graphics_line_row
        ldaa #24
        staa graphics_line_limit
        jsr graphics_render_rows
        jmp ansi_screen_done

graphics_runner_overlay:
        jsr graphics_party_if_ready
        tst graphics_reward_pending
        beq graphics_runner_done
        clr graphics_reward_pending
        ldaa #13
        ldab #1
        jsr ansi_pos
        ldx #graphics_last_reward_title
        jsr emit_text
        ldx #screen_base+640
        stx graphics_line_ptr
        ldaa #14
        staa graphics_line_row
        ldaa #21
        staa graphics_line_limit
        jsr graphics_render_rows
graphics_runner_done:
        jmp ansi_screen_done
graphics_party_if_ready:
        tst graphics_party_ready
        bne graphics_render_party
        rts

graphics_party_and_done:
        jsr graphics_render_party
        ldaa #14
        ldab #1
        jsr ansi_pos
        ldx #graphics_log_title
        jsr emit_text
        jsr graphics_render_log
        jmp ansi_screen_done
graphics_render_party:
        ldaa #1
        ldab #1
        jsr ansi_pos
        ldx #graphics_party_title
        jsr emit_text
        ldx #graphics_base+640       ; original graphics rows 17..22
        stx graphics_line_ptr
        ldaa #2
        staa graphics_line_row
        ldaa #8
        staa graphics_line_limit
        jmp graphics_render_rows
graphics_render_log:
        ldx #screen_base+640
        stx graphics_line_ptr
        ldaa #15
        staa graphics_line_row
        ldaa #23
        staa graphics_line_limit
        ; Fall through to draw the eight log rows in place.
graphics_render_rows:
graphics_party_row:
        ldaa graphics_line_row
        ldab #1
        jsr ansi_pos
        ldx graphics_line_ptr
        ldab #40
graphics_party_char:
        ldaa 0,x
        jsr outch
        inx
        decb
        bne graphics_party_char
        stx graphics_line_ptr
        inc graphics_line_row
        ldaa graphics_line_row
        cmpa graphics_line_limit
        bne graphics_party_row
        rts

graphics_party_title: .ascii "PARTY"
        .byte 4
graphics_log_title: .ascii "RECENT ACTIONS"
        .byte 4
graphics_reward_title: .ascii "ENCOUNTER / REWARDS"
        .byte 4
graphics_last_reward_title: .ascii "LAST REWARD"
        .byte 4
graphics_rows:
        .word graphics_base,graphics_base+40,graphics_base+80,graphics_base+120
        .word graphics_base+160,graphics_base+200,graphics_base+240,graphics_base+280
        .word graphics_base+320,graphics_base+360,graphics_base+400,graphics_base+440
        .word graphics_base+480,graphics_base+520,graphics_base+560,graphics_base+600
        .word graphics_base+640,graphics_base+680,graphics_base+720,graphics_base+760
        .word graphics_base+800,graphics_base+840,graphics_base+880,graphics_base+920
graphics_active: .byte 0
graphics_party_ready: .byte 0
graphics_cursor_row: .byte 0
graphics_ptr: .word 0
graphics_col: .byte 0
graphics_x: .byte 0
graphics_y: .byte 0
graphics_w: .byte 0
graphics_h: .byte 0
graphics_n: .byte 0
graphics_delta: .word 0
graphics_line_ptr: .word 0
graphics_line_row: .byte 0
graphics_line_limit: .byte 0
graphics_log_src: .word 0
graphics_log_dst: .word 0
graphics_reward_pending: .byte 0
graphics_enemy_group: .word 0
graphics_enemy_ptr: .word 0
graphics_enemy_row: .byte 0
graphics_enemy_alive: .byte 0
graphics_enemy_able: .byte 0

        .include "combat-spells.inc"

; Preserve the guest's centered notice through its next ANSI prompt.
        .org 0x93e4
runtime_save_notice:
        ldx #screen_base+920    ; guest row 24, written by WIZARDRY_P16
        stx graphics_log_src
        ldx #text_preview
        stx graphics_log_dst
        ldab #40
        jsr graphics_log_copy
        ldaa #2
        staa text_preview_active
        jmp vm_step

; Spare RAM between the maze and the CPU stack. No disk payload is cached.
        .org 0x9820
runtime_string_done:
        tst ansi_mode
        beq runtime_string_continue
        ldaa sid
        cmpa #1
        bne runtime_string_continue
        ldaa proc
        cmpa #16
        bne runtime_string_continue
        jmp runtime_save_notice
runtime_string_continue:
        jmp vm_step

scenario_seek_read:
        ldx #0
        tst scenario_block
        bne scenario_seek_start
        ldaa scenario_block+1
        cmpa #0xd9
        bne scenario_seek_second
        ldx #item_page_first
        bra scenario_seek_start
scenario_seek_second:
        cmpa #0xdb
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

graphics_hint_position:
        ldaa #21
        ldab #41
        tst input_context
        beq graphics_hint_emit
        ldaa #24
        ldab #1
graphics_hint_emit:
        jmp ansi_pos

graphics_spell_clear:
        ldx #ansi_clear
        jsr emit_text
        jsr graphics_render_party
        jmp ansi_debug_state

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
        staa art_id
        staa portrait_skip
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
        ldx #resource_portrait
        stx last_resource_ptr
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
        jmp ansi_debug

resource_portrait: .ascii "\r\n[RESOURCE asset.ART portrait="
        .byte 4
portrait_id: .byte 0xff
portrait_skip: .byte 0
art_id: .byte 0

; Emit the full artwork marker at the debug cursor. Return X=0 when the
; marker is already on screen, or the usual prefix pointer for other calls.
ansi_last_resource:
        ldx last_resource_ptr
        cpx #resource_portrait
        bne ansi_resource_prefix
        ldx #resource_portrait+2
        jsr emit_text
        ldaa art_id
        jsr emit_hex_byte
        jsr resource_suffix
        ldx #0
        rts
ansi_resource_prefix:
        ldx last_resource_ptr
        rts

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
        jmp ansi_debug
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

; The Apple program offers a new game after SHOPS has finished leaving.
; At that exact READLN call, return to the FLEX command line instead.
runtime_check_leave:
        cmpa #21
        bne runtime_leave_other
        ldaa sid
        cmpa #1
        bne runtime_leave_other
        ldaa proc
        cmpa #1
        bne runtime_leave_other
        ldx pc
        cpx #0x0822
        bne runtime_leave_other
        tst ansi_mode
        beq return_to_flex
        ldx #ansi_clear
        jsr emit_text
        ldaa #1
        ldab #1
        jsr ansi_pos
return_to_flex:
        lds flex_sp
        jmp warms
runtime_leave_other:
        jmp unsupported
stack_floor:
