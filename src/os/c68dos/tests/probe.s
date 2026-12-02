        .include "abi.inc"
        .org dos_app_base
        ldx #open_request
        ldaa #dos_open
        swi
        bcs failure
        stab seek_handle
        stab read_handle
        stab close_handle

        ldx #seek_handle
        ldaa #dos_seek
        swi
        bcs failure
        ldx #read_handle
        ldaa #dos_read
        swi
        bcs failure
        tsta
        bne failure
        cmpb #marker_end-marker
        bne failure

        ldx #close_handle
        ldaa #dos_close
        swi
        bcs failure

        ldx #buffer
        ldab #marker_end-marker
compare:
        ldaa 0,x
        cmpa marker_end-marker,x
        bne failure
        inx
        decb
        bne compare

        ldx #output_request
        ldaa #dos_write
        swi
        bcs failure
        ldx #status_ok
        ldaa #dos_exit
        swi
        rts

failure:
        ldx #status_bad
        ldaa #dos_exit
        swi
        rts

open_request:
        .word pathname
seek_handle:
        .byte 0,0,1,0x4b,0xfc
read_handle:
        .byte 0
        .word buffer,marker_end-marker
close_handle:
        .byte 0
output_request:
        .byte 1
        .word buffer,marker_end-marker
status_ok:
        .byte 0
status_bad:
        .byte 1
pathname:
        .string "/games/probe.bin"
buffer:
        .space marker_end-marker,0
marker:
        .ascii "C68FS: seek/read past 64 KiB OK\r\n"
marker_end:
