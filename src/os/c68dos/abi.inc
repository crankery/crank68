; C68 DOS v1. SWI takes A=call number, X=request in fixed RAM.
; Carry clear returns a 16-bit result in A:B. Carry set returns error in A.
; X is preserved. Multi-byte request fields are big endian.
        .equ dos_open, 1        ; path pointer
        .equ dos_read, 2        ; handle, buffer pointer, count
        .equ dos_write, 3       ; same as read
        .equ dos_seek, 4        ; handle, 32-bit absolute byte offset
        .equ dos_close, 5       ; handle
        .equ dos_exit, 6        ; status byte, returns to shell
        .equ dos_app_base, 0x0300
        .equ dos_app_limit, 0x8000   ; exclusive
