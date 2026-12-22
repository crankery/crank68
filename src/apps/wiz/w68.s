; W68: first Apple Pascal path on C68 FLEX. Guest segments are loaded as raw
; files through FMS. All guest words are little endian; VM words here are big.
        .equ fms, 0xb406
        .equ outch, 0xad0f
        .equ pstrng, 0xad1e
        .equ warms, 0xad03
        .equ getfil, 0xad2d
        .equ seg1base, 0x2700
        .equ overlay_base, 0x3500
        .equ cutil_size, 7014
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
        ; Above W68's private stack and below the FLEX system stack.
        .equ message_base, 0x9e00
        .equ message_end, message_base+12*40
        .equ eval_area, 0x8800
        .equ eval_end, 0x8878  ; reserve 60 words for guest operands
        .equ frame_size, 14

; Keep this order. The main command is packed below $2700, and several
; helpers occupy fixed gaps between guest segments and display buffers.
        .include "asm/maze-roster.inc"
        .include "asm/bootstrap.inc"
        .include "asm/pcode.inc"
        .include "asm/pascal-runtime.inc"
        .include "asm/screen.inc"
        .include "asm/devices.inc"
        .include "asm/pcode-frames.inc"
        .include "asm/flex.inc"
        .include "asm/main-workspace.inc"

; Fixed-address helpers and the native code appended to W6820.DAT.
        .include "asm/party.inc"
        .include "asm/splash.inc"
        .include "asm/runtime-helpers.inc"
        .include "asm/graphics.inc"
        .include "asm/combat-spells.inc"
        .include "asm/maze.inc"
        .include "asm/specials-display.inc"
        .include "asm/rewards-display.inc"
        .include "asm/upper-memory.inc"
        .include "asm/camp-ui.inc"
