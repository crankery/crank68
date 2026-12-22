# Dungeon command loop

The Castle fixture bypasses the original Apple II native boot routine. The
scripted route creates fighter DAVE, adds him to the party, enters the maze,
leaves camp, declines the stairs, and reaches the RUNNER keyboard request:

    ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLN

`~` means RETURN and `^` means ESC in the scripts. `make dungeon` runs this
route on C68 FLEX and matches the independent Python probe for 43,618 P-code
instructions. `make forward` appends `F`, reaches the next request at 44,931
instructions, and verifies that the wall view changes. `make ansi` exercises
the same forward move with lowercase `w` through `W68A.CMD`, then checks the
80×25 positioned display and accepted-key indicator. It also sends a second
`w` and checks that the party advances to East 0, North 2 even though the
ASCII maze view is nearly identical. The first route uses
53 distinct P-code mnemonics across segments 1, 7, 8, 16, 17, 18, and 20,
with up to 14 active frames and eight live evaluation words.

The C68 serial stream emits a 24×40 `W68 SCREEN` at keyboard waits and a
20×40 `W68 MAZE` after the maze graphics calls. The maze projects four Apple
graphics coordinates into one text cell. It uses `|`, `-`, `/`, `\`, and `+`
for line direction and overlaps. Each line is clipped to the drawing window
set by RUNNER before projecting it onto the text grid. The interactive
`W68A.CMD` uses ANSI cursor positioning to place the maze or encounter in the
upper right and the party in the upper left. The stairs question, commands,
and game messages appear below the party. The lower right shows the last
accepted key and debug state.
Each complete resource marker updates row 25 during execution, so it remains
identifiable in the serial stream without scrolling the game view.
`W68C.CMD` retains the plain serial stream used by the trace checks.

Every observed graphics primitive (`WIZARDRY_P26`, `P27`, `P32`) and device
call (`P30`, `P31`) emits a marker with its call site and hexadecimal argument
words. FLEX scenario reads and writes identify `W68SCEN.DAT`, the absolute
scenario block, and the byte count. Directory reads use `W68DIR.DAT` for the
Apple Pascal volume directory. Overlay loads identify the `W68` segment.
The first wait emits 289 resource markers: 278 graphics, device, and disk
calls matching the probe, plus 11 segment loads. No terminal escape codes are
used. Strings are rendered through the text screen without separate markers.

Useful generated files:

- `build/dungeon-output.bin` and `build/forward-output.bin`: actual C68 serial output.
- `build/dungeon.csv` and `build/forward.csv`: actual C68 pre-instruction traces.
- `build/dungeon/` and `build/dungeon-forward/`: Python probe traces, screens,
  resource lists, serial logs, and ASCII mazes.
- `build/wiz-test.dsk`: private FLEX test image; `build/wiz-session-*.dsk` is
  the versioned persistent image selected by `make run`.

The ordinary `W68.CMD` startup still meets Apple II hardware dependent code.
The Castle fixture and its fixed RNG seed supply a deterministic path for
developing the interpreter and serial game loop. Other scenarios and commands
may exercise P-code or runtime paths that have not yet been implemented.
