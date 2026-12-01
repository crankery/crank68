; Read-only C68FS v1 on the original C68 $E002 SRAM latch. The DOS owns that
; window while running. All code, descriptor state and user buffers are fixed.
    .include "../../../os/c68dos/abi.inc"
    .section ".bios","acr"
    .global cfs_mount, cfs_lookup, cfs_inode, cfs_read_file, cfs_clear_pos
    .global fs_type, fs_size, fs_pos, fs_buffer, fs_count, fs_done

; Map raw logical sector A:B (0..4095), return its first byte in X.
; One 4 KiB SRAM bank holds sixteen 256-byte logical sectors. Divide
; the sector number by sixteen with four shifts to get the latch value.
; The original low nibble selects $C000, $C100, ... $CF00. X points into
; that live bank, so the next latch write can change what X points at.
cfs_raw:
    staa fs_word
    tba
    anda #15
    oraa #0xc0
    staa fs_window
    clr fs_window+1
    ldaa fs_word
    lsra
    rorb
    lsra
    rorb
    lsra
    rorb
    lsra
    rorb
    stab sram_page_low
    ldx fs_window
    rts

; A:B = a file/index sector. Validate it belongs to the data area.
; Raw mapping serves metadata too. This stricter entry is for a pointer
; taken from an inode or index sector. The first-data bound also rejects
; zero pointers. The upper bound keeps bad metadata from wrapping the
; 8-bit bank latch. This checks bounds, while the host checker checks
; bitmap ownership and consistency across the whole volume.
cfs_data:
    cmpa fs_first
    blo cfs_bad
    bhi cfs_data_check_end
    cmpb fs_first+1
    blo cfs_bad
cfs_data_check_end:
    cmpa fs_total
    blo cfs_data_map
    bhi cfs_bad
    cmpb fs_total+1
    bhs cfs_bad
cfs_data_map:
    bsr cfs_raw
    clc
    rts
cfs_bad:
    ldaa #6
    sec
    rts

; Probe sector 1 before looking at any executable. Accept C68F version 1
; and geometry that fits the 4096-sector board. The superblock stores the
; table and data offsets, but recompute both from the counts before using
; them. The caller chooses the boot fallback if carry is set.
cfs_mount:
    clra
    ldab #1
    bsr cfs_raw
    ldaa 0,x
    cmpa #'C'
    bne cfs_bad
    ldaa 1,x
    cmpa #'6'
    bne cfs_bad
    ldaa 2,x
    cmpa #'8'
    bne cfs_bad
    ldaa 3,x
    cmpa #'F'
    bne cfs_bad
    ldaa 4,x
    bne cfs_bad
    ldaa 5,x
    cmpa #1
    bne cfs_bad
    ldaa 6,x
    ldab 7,x
    staa fs_total
    stab fs_total+1
    cmpa #0x10
    blo cfs_mount_size_ok
    bhi cfs_bad
    tstb
    bne cfs_bad
cfs_mount_size_ok:
    ldaa 8,x
    ldab 9,x
    staa fs_inodes
    stab fs_inodes+1
    oraa fs_inodes+1
    beq cfs_bad
    ldaa 10,x
    bne cfs_bad
    ldab #3
    ldaa fs_total
    cmpa #8
    blo cfs_mount_table
    bhi cfs_mount_second_bitmap
    tst fs_total+1
    beq cfs_mount_table
cfs_mount_second_bitmap:
    incb
cfs_mount_table:
    cmpb 11,x
    bne cfs_bad
    stab fs_table
    ldaa 14,x
    bne cfs_bad
    ldaa 15,x
    cmpa #1
    bne cfs_bad
    ; The inode table ends after ceil(inode_count / 8) sectors.
    ldaa fs_inodes
    ldab fs_inodes+1
    subb #1
    sbca #0
    lsra
    rorb
    lsra
    rorb
    lsra
    rorb
    addb fs_table
    adca #0
    addb #1
    adca #0
    cmpa 12,x
    bne cfs_mount_bad
    cmpb 13,x
    bne cfs_mount_bad
    staa fs_first
    stab fs_first+1
    cmpa fs_total
    blo cfs_mount_ok
    bhi cfs_mount_bad
    cmpb fs_total+1
    bhs cfs_mount_bad
cfs_mount_ok:
    clc
    rts
cfs_mount_bad:
    jmp cfs_bad

; Load an inode's type, length and six block pointers from number A:B.
; Inodes are numbered starting at one. Eight 32-byte records fit in a
; sector, so split (inode - 1) into a sector offset and a slot. Copy the
; type, length and pointers into fixed RAM before another sector is
; mapped. The cached inode belongs to the current operation.
cfs_inode:
    staa fs_word
    stab fs_word+1
    oraa fs_word+1
    beq cfs_mount_bad
    ldaa fs_word
    cmpa fs_inodes
    bhi cfs_mount_bad
    blo cfs_inode_valid
    cmpb fs_inodes+1
    bhi cfs_mount_bad
cfs_inode_valid:
    subb #1
    sbca #0
    psha
    pshb
    tba
    anda #7
    asla
    asla
    asla
    asla
    asla
    staa fs_slot
    pulb
    pula
    lsra
    rorb
    lsra
    rorb
    lsra
    rorb
    addb fs_table
    adca #0
    jsr cfs_raw
    ldaa fs_slot
    staa fs_window+1
    ldx fs_window
    ldaa 0,x
    staa fs_type
    cmpa #1
    beq cfs_inode_live
    cmpa #2
    bne cfs_inode_bad
cfs_inode_live:
    ldaa 4,x
    ldab 5,x
    staa fs_size
    stab fs_size+1
    tsta
    bne cfs_inode_bad
    cmpb #0x10
    bhs cfs_inode_bad
    ldaa 6,x
    ldab 7,x
    staa fs_size+2
    stab fs_size+3
    ldaa 8,x
    ldab 9,x
    staa fs_direct
    stab fs_direct+1
    ldaa 10,x
    ldab 11,x
    staa fs_direct+2
    stab fs_direct+3
    ldaa 12,x
    ldab 13,x
    staa fs_direct+4
    stab fs_direct+5
    ldaa 14,x
    ldab 15,x
    staa fs_direct+6
    stab fs_direct+7
    ldaa 16,x
    ldab 17,x
    staa fs_single
    stab fs_single+1
    ldaa 18,x
    ldab 19,x
    staa fs_double
    stab fs_double+1
    clc
    rts
cfs_inode_bad:
    jmp cfs_bad

; Read a word from slot B in index sector X. A:B is the resulting pointer.
; Each index sector contains 128 big-endian words. Double the slot
; number to get the byte offset. Fetch the word before switching banks.
cfs_index:
    aslb
    stab fs_window+1
    ldx fs_window
    ldaa 0,x
    ldab 1,x
    rts

; Map file position fs_pos, which the caller has already checked against EOF.
; For a position proven below EOF, the middle two bytes of the 32-bit
; position are the block number and the last byte is the in-block
; offset. There is no division by a payload length and no chain to walk.
cfs_map:
    ldaa fs_pos+1
    ldab fs_pos+2
    tsta
    bne cfs_map_indirect
    cmpb #4
    bhs cfs_map_indirect
    aslb
    addb #<fs_direct
    adca #>fs_direct
    staa fs_word
    stab fs_word+1
    ldx fs_word
    ldaa 0,x
    ldab 1,x
    bra cfs_map_data
; Blocks 0 through 3 use the four inode pointers. After subtracting
; four, indexes 0 through 127 select a word in the single-indirect sector.
cfs_map_indirect:
    subb #4
    sbca #0
    tsta
    bne cfs_map_double
    cmpb #128
    bhs cfs_map_double
    stab fs_slot
    ldaa fs_single
    ldab fs_single+1
    jsr cfs_data
    bcs cfs_map_done
    ldab fs_slot
    bsr cfs_index
    bra cfs_map_data
; After subtracting the single-indirect span, use block >> 7 for the
; root slot and block & 127 for the leaf slot. Save the low byte across
; the bank switches. A failure before PULB must unwind that saved byte
; and preserve the error return.
cfs_map_double:
    subb #128
    sbca #0
    pshb
    aslb
    rola
    staa fs_slot
    ldaa fs_double
    ldab fs_double+1
    jsr cfs_data
    bcs cfs_map_pop_error
    ldab fs_slot
    bsr cfs_index
    jsr cfs_data
    bcs cfs_map_pop_error
    pulb
    andb #127
    bsr cfs_index
; All three paths converge with the absolute data-sector number in A:B.
; Map it and put the original file offset's low byte into the window
; pointer. The block number and physical sector number are separate.
cfs_map_data:
    jsr cfs_data
    bcs cfs_map_done
    ldaa fs_pos+3
    staa fs_window+1
    ldx fs_window
    clc
cfs_map_done:
    rts
cfs_map_pop_error:
    pulb
    sec
    rts

cfs_clear_pos:
    clr fs_pos
    clr fs_pos+1
    clr fs_pos+2
    clr fs_pos+3
    rts

; Compare the four-byte fs_pos to fs_size. Carry set iff position < size.
cfs_before_eof:
    ldaa fs_pos
    cmpa fs_size
    bne cfs_before_eof_done
    ldaa fs_pos+1
    cmpa fs_size+1
    bne cfs_before_eof_done
    ldaa fs_pos+2
    cmpa fs_size+2
    bne cfs_before_eof_done
    ldaa fs_pos+3
    cmpa fs_size+3
cfs_before_eof_done:
    rts

; X = NUL-terminated path, rooted at inode 1. Return inode in A:B and load it.
; All paths start at inode 1. For each component, require a directory,
; scan its records for an exact match, then load the child inode. Dot
; entries are ordinary on-disk records, so traversal needs no parent
; stack. Repeated slashes are skipped and a trailing slash requires a
; directory.
cfs_lookup:
    stx fs_path
    clra
    ldab #1
cfs_lookup_load:
    staa fs_found
    stab fs_found+1
    jsr cfs_inode
    bcs cfs_lookup_done
    ldx fs_path
    ldaa 0,x
    beq cfs_lookup_found
    ldaa fs_type
    cmpa #2
    bne cfs_lookup_type
cfs_lookup_skip_slash:
    ldaa 0,x
    cmpa #'/'
    bne cfs_lookup_component
    inx
    bra cfs_lookup_skip_slash
cfs_lookup_component:
    tsta
    beq cfs_lookup_found
    stx fs_component
    clrb
cfs_lookup_component_end:
    ldaa 0,x
    beq cfs_lookup_scanned
    cmpa #'/'
    beq cfs_lookup_scanned
    incb
    cmpb #30
    bhi cfs_lookup_missing
    inx
    bra cfs_lookup_component_end
cfs_lookup_scanned:
    stx fs_path
    stab fs_name_len
    jsr cfs_find
    bcc cfs_lookup_load
cfs_lookup_done:
    rts
cfs_lookup_found:
    ldaa fs_found
    ldab fs_found+1
    clc
    rts
cfs_lookup_type:
    ldaa #3
    sec
    rts
cfs_lookup_missing:
    ldaa #2
    sec
    rts

; Directory entries are 32 bytes: an inode word and a 30-byte name.
; Skip unused entries with inode zero. Compare the name case-sensitively;
; a short component must also match the name's terminating zero.
cfs_find:
    ldaa fs_size+3
    bita #31
    bne cfs_find_bad
    jsr cfs_clear_pos
cfs_find_next_entry:
    jsr cfs_before_eof
    bcc cfs_find_missing
    jsr cfs_map
    bcs cfs_find_return
    stx fs_entry
    ldaa 0,x
    oraa 1,x
    beq cfs_find_advance
    inx
    inx
    stx fs_name
    ldx fs_component
    stx fs_compare
    ldab fs_name_len
cfs_find_compare:
    ldx fs_compare
    ldaa 0,x
    inx
    stx fs_compare
    ldx fs_name
    cmpa 0,x
    bne cfs_find_advance
    inx
    stx fs_name
    decb
    bne cfs_find_compare
    ldaa fs_name_len
    cmpa #30
    beq cfs_find_found
    tst 0,x
    bne cfs_find_advance
cfs_find_found:
    ldx fs_entry
    ldaa 0,x
    ldab 1,x
    clc
    rts
cfs_find_advance:
    ldaa fs_pos+3
    adda #32
    staa fs_pos+3
    bcc cfs_find_next_entry
    inc fs_pos+2
    bne cfs_find_next_entry
    inc fs_pos+1
    bra cfs_find_next_entry
cfs_find_missing:
    ldaa #2
    sec
cfs_find_return:
    rts
cfs_find_bad:
    jmp cfs_bad

; Read up to fs_count bytes at fs_pos into fs_buffer, advance both pointers,
; and return transferred bytes in A:B. A read past EOF succeeds with zero.
; This primitive also loads executables for the shell. It consumes
; fs_count, advances fs_pos and fs_buffer, and leaves the transferred
; count in fs_done even on a mapping error. The DOS wrapper decides
; whether to report that error or return an already-copied prefix.
cfs_read_file:
    clr fs_done
    clr fs_done+1
cfs_read_file_chunk:
    ldaa fs_count
    oraa fs_count+1
    beq cfs_read_file_finish
    jsr cfs_before_eof
    bcc cfs_read_file_finish
    jsr cfs_map
    bcs cfs_read_file_error
cfs_read_file_byte:
    ldaa 0,x
    inx
    stx fs_source
    ldx fs_buffer
    staa 0,x
    inx
    stx fs_buffer
    ldaa fs_count+1
    bne cfs_read_file_dec_low
    dec fs_count
cfs_read_file_dec_low:
    dec fs_count+1
    inc fs_done+1
    bne cfs_read_file_advance
    inc fs_done
cfs_read_file_advance:
    inc fs_pos+3
    bne cfs_read_file_same_sector
    inc fs_pos+2
    bne cfs_read_file_chunk
    inc fs_pos+1
    bra cfs_read_file_chunk
; The SRAM pointer remains usable until the low position byte wraps.
; Check the request length and EOF before copying the next byte. On a
; wrap, map the next logical file block instead of following the
; previous physical sector.
cfs_read_file_same_sector:
    ldaa fs_count
    oraa fs_count+1
    beq cfs_read_file_finish
    jsr cfs_before_eof
    bcc cfs_read_file_finish
    ldx fs_source
    bra cfs_read_file_byte
cfs_read_file_finish:
    ldaa fs_done
    ldab fs_done+1
    clc
cfs_read_file_error:
    rts

    .section ".c68dos","aw",@nobits
; Fixed-RAM workspace shared by the mount, pathname and read routines.
; fs_total through fs_first are geometry. fs_type through fs_double
; cache one inode. fs_pos is a four-byte offset; fs_buffer, fs_count,
; and fs_done describe a transfer. The rest is scratch and temporary
; pointers. An SRAM-window pointer is only live for its current bank.
fs_word:       .space 2
fs_window:     .space 2
fs_slot:       .space 1
fs_total:      .space 2
fs_inodes:     .space 2
fs_table:      .space 1
fs_first:      .space 2
fs_type:       .space 1
fs_size:       .space 4
fs_direct:     .space 8
fs_single:     .space 2
fs_double:     .space 2
fs_pos:        .space 4
fs_buffer:     .space 2
fs_count:      .space 2
fs_done:       .space 2
fs_path:       .space 2
fs_found:      .space 2
fs_component:  .space 2
fs_name_len:   .space 1
fs_entry:      .space 2
fs_name:       .space 2
fs_compare:    .space 2
fs_source:     .space 2
