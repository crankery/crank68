# CHESS68

Play either color against a small chess engine on C68 FLEX. The game uses an 80×25
ANSI terminal and the standard 16-color palette. Each board square is five
characters wide and three tall, with a centered piece. White pieces use
uppercase letters and Black pieces use lowercase.
The right panel shows recent moves, game messages, and the input prompt.

## Play

Run `CHESS` from the FLEX prompt, or `1.CHESS` if you use the session disk below.

- Enter the source and destination squares, for example `e2e4`.
- Castle by entering the king's move, for example `e1g1` as White or `e8g8` as Black.
- Add `q`, `r`, `b`, or `n` to choose a promotion, for example `e7e8n`.
  With four characters the pawn becomes a queen. The computer always promotes to a queen.
- Enter `f` to start a new game on the opposite side. Your pieces go at the bottom.
  The computer opens when you play Black. Square names stay the same.
- Enter `n` for a new game with the same color or `q` to return to FLEX.
- Enter `2`, `3`, or `4` at your move prompt to set the search depth in plies.
  A ply is one move by one side. The default is `2`.
- Enter `l` for Little Brother mode. It searches two plies and sometimes takes
  the next lower-scoring legal move. You can change levels during a game.

The game enforces check and supports castling and en passant. It ends
automatically at checkmate or stalemate. Repetition, move-count draws, and
insufficient-material draws are left to the player to recognize.

The engine is original Motorola 6800 assembly. It searches two to four plies
with alpha-beta pruning, using material and a small preference for the center.
After the computer moves, the sidebar shows how many positions its search visited.
The design follows the scale of late-1970s hobbyist chess programs
such as [Microchess](https://www.computerhistory.org/chess/early-microcomputer-chess/).

## Build and run in the emulator

`make` builds `CHESS.CMD`. With the packaged Crank68 FLEX system in
`../../build/system`, run the following to create a separate session disk and
boot the emulator. If the packaged system is missing, build it with
`make -C ../.. system` first.

```sh
make session
(cd build && ../../../build/system/emu --throttle \
    --load ../../../build/system/mikbug2.rom@E000 \
    --sram-image chess-session.dsk --tcp-console 6800)
```

In a second terminal set to 80×25 or larger, connect to the raw console.
The emulator's local console filters escape bytes.

```sh
(saved=$(stty -g); stty raw -echo; nc 127.0.0.1 6800; stty "$saved")
```

At the MIKBUG `*` prompt, press uppercase `F`. At the FLEX `+++` prompt, enter
`1.CHESS`. Enter `q` in the game to restore the previous terminal screen and
return to FLEX. To stop the emulator, press Ctrl-] in the terminal running it.

## Verify the engine

`make check` runs the assembled engine on Crank68's 6800 emulator core. It
compares legal move counts through three plies with published reference
positions and checks that undo restores each position. It also compares the
three search depths and Little Brother's weaker choice against exhaustive
search. [Perft reference counts](https://www.chessprogramming.org/Perft_Results)
