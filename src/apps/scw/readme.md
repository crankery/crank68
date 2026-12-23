# Super Claudio World

A text-mode side-scrolling platformer for C68 FLEX. The first prototype
automatically scrolls across an original 240 × 20 tile map using 16-color ANSI
text. The scrolling viewport is 80 × 15 cells and shows map lines 5–19
(zero-based) on terminal rows 6–20.

## Run the prototype

From `src/apps/scw`, build `SCW.CMD` and a separate emulator disk with
`make session`. This uses the packaged C68 FLEX system in `../../build/system`.
If that system is missing, run `make -C ../.. system` first.

```sh
make session
(cd build && ../../../build/system/emu --throttle \
    --load ../../../build/system/mikbug2.rom@E000 \
    --sram-image scw-session.dsk --tcp-console 6800)
```

In a second terminal running xterm at 80 × 24 or larger, connect to the raw
console. The emulator's local console filters escape bytes.

```sh
(saved=$(stty -g); stty raw -echo; nc 127.0.0.1 6800; stty "$saved")
```

At the MIKBUG prompt, enter `F` to boot FLEX. At the `+++` prompt, enter
`1.SCW`. Press Space to pause or resume, `R` to restart, and `Q` to return to
FLEX. Use Ctrl-] in the terminal running the emulator to close the session.

## Scroll test

After drawing the first viewport, each update sends `ESC [ 1 SP @` (Scroll
Left) to shift the playfield one cell and paints the 15 newly exposed cells
at column 80. The command requires terminal support for Scroll Left and the
vertical scrolling region. [XTerm control sequences](https://invisible-island.net/xterm/ctlseqs/ctlseqs.html)

The map runs to its right edge and holds there. Edit `level.txt` to change the
terrain. The build accepts 20 equal-length rows from 81 to 255 columns wide.
The tile characters and their ANSI colors are defined in `build_scw.py`.
