# FT

A falling tetronimo game for Crank68 FLEX 2. The 10 × 20 playfield and next-piece
preview fit on an 80 × 25 ANSI terminal. Each block is two spaces wide and one
character tall. I is blue, O yellow, T magenta, J cyan, L white, S green, and Z
red.

Move and rotate the falling piece to fill rows. Completed rows disappear and
the blocks above them fall together. The game ends when the next piece cannot
enter the playfield.

The sidebar shows score, total lines cleared, and level. A clear of one, two,
three, or four rows is worth 40, 100, 300, or 1,200 base points, respectively.
Space adds one base point for every row the piece drops, even without a clear.
Multiply the combined base points by the current level plus one. The game
starts at level 0 and advances every 10 lines, after scoring the piece that
crosses the threshold.

Gravity starts at roughly one row per 0.55 seconds at 1 MHz. It speeds up with
each level through level 8, when the game falls one row per input-poll loop.
Terminal drawing also affects the time between rows.

The SN76489AN noise channel clicks on a successful rotation, thuds on landing,
and plays a rising sound on row clears. Tone channel 3 adds a falling bloop to
each thud. Hard drops get a stronger thud and a deeper bloop.
The Korobushka arrangement in `korob_duet.py` loops on the first two tone
channels. The final two bass bars repeat on their own before the melody
returns. The tune starts at about 80 BPM and speeds up a little each level,
reaching about 100 BPM at level 8. Pressing R starts the tune over.
Game over and Q mute it.

The dancer in the right panel uses the supplied `DANCE10.BIN` at its native
10 × 10 cells. Frames 0–15 follow the music. A line clear starts the jump
through frames 16–31, and game over holds the upright pose from frame 17.
FT draws the dancer during its input wait and sends fewer updates on slow
serial terminals.

| Key | Action |
| --- | --- |
| Left / Right or A / D | Move a column |
| Up or W | Rotate clockwise |
| Down or S | Move down a row |
| Space | Drop and lock the piece |
| R | Restart |
| Q | Return to FLEX |

## Build and run

From `src/apps/ft`, run `make` to assemble `FT.CMD`. On Crank68 hardware,
copy the command to a FLEX disk and run `FT` from that drive. The sound writes
target the BOOP board at `$E060`. Build with `SOUND_BOARD_REV=2` for a revision 2
board. Revision 1 is the default.

The build converts `korob_duet.py` to PSG packets in `build/duet.inc`. Run
`python3 korob_duet.py` to generate the standalone ASM and WAV preview.

For the emulator, `make session` creates a separate SRAM image with FT on
drive 1. It uses the standard SRAM-first system image in `../../build/system`.
If the packaged system is missing, run `make -C ../.. system` first.

```sh
make session
make -C ../../emu
(cd build && ../../../emu/build/bin/emu --audio \
    --load ../../../build/system/mikbug2.rom@E000 \
    --sram-image ft-session.dsk --tcp-console 6800)
```

On macOS, `--audio` plays sound through the emulator host and enables the 1 MHz
throttle. For silent play, use `--throttle` instead. Match the emulator's
`--sound-board-rev` to the FT build and boot firmware.

Connect an ANSI terminal to the raw TCP console. In a second terminal, run

```sh
(saved=$(stty -g); trap 'stty "$saved"' EXIT; stty raw -echo; nc 127.0.0.1 6800)
```

At the MIKBUG prompt, enter `F` to boot FLEX. Supply the date if prompted, then
enter `1.FT` at the `+++` prompt.
