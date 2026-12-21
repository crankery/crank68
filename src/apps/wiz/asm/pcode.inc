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
        jmp dispatch_absolute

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
        bcs hgr_store_done
        ldx address
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx hgr_count_ptr
        jsr emit_text
        jsr resource_suffix
hgr_store_done:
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
        bcs hgr_bulk_done
        ldx copy_dst
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx copy_left
        stx value
        jsr emit_hex_word
        jsr resource_suffix
hgr_bulk_done:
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
ngi_negate:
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
        bcs csp_copy_resource_done
        ldx copy_dst
        stx value
        jsr emit_hex_word
        ldx #resource_disk_bytes
        jsr emit_text
        ldx copy_left
        stx value
        jsr emit_hex_word
        jsr resource_suffix
csp_copy_resource_done:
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
        jsr note_guest_exit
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
