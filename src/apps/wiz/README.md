# W68 on C68

`w68.s` runs the original Wizardry Apple Pascal P-code on the Motorola 6800
under C68 FLEX. The current C68 build reaches the dungeon RUNNER command wait
from a preserved Castle state, then accepts `F` and reaches the next wait with
a changed wall view. It prints 40-column text and an ASCII maze over serial.
The plain serial build logs graphics and device calls, scenario paging, and
segment asset loads as `[RESOURCE ...]` markers with identities and arguments. See
[DUNGEON.md](DUNGEON.md) for the exact route and output files.

The original W68 port is available under the [MIT License](LICENSE). The
original Wizardry story, Pascal code, and other original game materials are
excluded.

The C68 harness, verification scripts, and Python dungeon probe live in
`tests/`. Interactive tools and the FLEX image packager live in `scripts/`.
The assembly entry point, `w68.s`, includes the implementation files in `asm/`
in the order required by the C68 memory map.

- `pcode.inc` and `pcode-frames.inc` implement the interpreter, procedure
  calls, and guest stack. `pascal-runtime.inc` handles runtime calls.
- `screen.inc`, `graphics.inc`, `maze.inc`, and `portraits.inc` draw the
  serial display. `combat-spells.inc` contains the spell picker.
- `flex.inc` and `flex-seek.inc` handle FLEX input and disk paging.
  `party.inc` persists the party, and `devices.inc` handles Wizardry device
  calls and resource reporting.

Build the sibling C68 FLEX image once, then run the checks here:

    make -C ../../os/flex2 image
    make test
    make market
    make training
    make fighter
    make dungeon
    make forward
    make encounter
    make party-test
    make ansi

`make dungeon` boots real FLEX in the C68 CPU emulator and checks all 43,618
P-code steps against the Python probe. It also compares the 24-row text screen,
20-row ASCII maze, and resource call counts. `make forward` sends `F`, checks
44,931 steps, and verifies the changed maze. The shorter targets check the
scenario prompt, Castle, Training Grounds, and fighter roster against frozen
reference traces and screens. `make probe` produces the independent Python
reference without running the C68 build.

`make encounter` replays the hall and door route through 77,354 P-code steps.
It checks the full trace against the Python interpreter and verifies that
graphics page writes are reported as resource calls instead of damaging W68.
`make hgr-store` checks that direct P-code graphics writes cannot overwrite
W68 code in the overlapping Apple II high resolution page.
The ANSI build shows enemy groups and 15×15 ASCII portraits in the upper
right during combat. The build packs the 28 numbered drawings in `assets/W68-Gallery/` into
`ART.DAT` on FLEX drive 1. W68A uses the game's portrait number for encounters
and treasure, and shows location art in town and Camp. The party stays in the
upper left, above commands and recent action messages with hit counts and damage.
The roster updates HP and status alongside those messages during the round. In
the supplied party replay, `U` returns to DAVE's options; `F` advances to
BRONN's options. After all six characters choose an action, press Return to
fight or `B` to redo the choices. The `Key` field confirms each key was
received. `S` opens a numbered list of the current character's known combat
spells with slots left, alongside their translations from the manual. Enter a
number and press Return, then follow the game's
target prompt when needed. Escape or an empty Return goes back to the action
menu. Victory shows experience and chest choices. After the chest choice,
the next maze prompt retains the experience and the game's visible gold or item
message until the next key.
The interpreter handles the signed P-code case table used when the combat
round begins.
The fixture's lone fighter reaches the combat command prompt on this route.
`make party-test` checks that both explored doors reach that prompt with the
six-character party, that three combat rounds run through the high scenario
blocks and show the reward screen, that chest gold remains visible at the next
maze prompt, that Training Grounds keeps the party assembled,
and that a restart restores it. Cross-segment calls preserve the caller's lexical frame,
which combat procedures need to read the party correctly.

To use the interactive emulator, run `make run` and let the C68 BIOS boot
FLEX automatically. Enter `1.W68A` at the FLEX prompt. `W68A.CMD` starts
with the 20-row drawing in `assets/splash.txt`. Press any key to go to the
Castle on the 80×25 ANSI display. In the dungeon it puts the
roster in the upper left, messages below it, and the maze or encounter in the
right pane. The maze roster starts on the first row and gives current/max HP
and status for each member. Press `?` for maze commands and `V` to switch between first-person
and overhead views without taking a turn. Both use the same visible squares
and can draw five squares ahead with MILWA or LOMILWA and quick plotting off.
The first-person view outlines doors ahead and marks side doors with `:`.
In the overhead view `^` marks the party, `#` marks walls, and `D` marks doors.
Both show `DARK` when darkness blocks the view. The game shows the stairs
question explicitly after leaving camp. The bottom row puts controls on the
left and the status on the right. The status shows an `@` location code in
the dungeon and the last key received over serial. Active light and party
protection appear as `LIGHT` and `PROTECT` beside the maze controls. A forward
key that leaves the party in place shows `BLOCKED`. An asterisk appears
during resource activity and clears when the next prompt is ready. To look up
your east and north coordinates, dungeon level, and heading, pass the code to
`python3 scripts/maze_position.py @6CADB7`, substituting the code on your screen.
At level zero, the Castle view shows the last key. W68A hides the terminal
cursor during play and restores it when returning to FLEX.
Maze, combat, treasure, camp, and town messages share a rolling log.
Combat choices scroll above the next character's options. When a prompt
closes, the log fills the space again. Press Return at the normal maze prompt
to clear the log. Camp and town show its latest lines below the location art.
In camp, inspect a character and choose `S` to open the numbered spell picker.
It lists known spells with slots available for camp use, with the same translations as the
combat picker. Enter a number and press Return to choose, or press Esc to cancel.
The Mage and Priest counters show remaining casts for spell levels 1 through 7.
`W68C.CMD` retains the plain serial
trace display for tests. `W68.CMD` enters the ordinary scenario prompt; the
native Apple II boot path beyond it is still separate work. The scripted
dungeon route starts with `ETDAVE` and is recorded in `DUNGEON.md`.

For a raw TCP console, run `make run-tcp` and connect a terminal in Raw mode
to `127.0.0.1:6800`, with local echo and line editing off. The emulator waits
for a client before booting. `make run-tcp TCP_PORT=6801` selects another port.
Use `make run-tcp TRACE=1` to include recent CPU instructions in
`emu_traceback.log` if the emulator exits on an error.
Wait for the FLEX prompt before entering `1.W68A`. A key during the BIOS
startup countdown opens the BIOS monitor.
From another terminal, a socat client is:

    socat STDIO,raw,echo=0,escape=0x1d TCP:127.0.0.1:6800

Press Ctrl-] to disconnect the client. The emulator pauses until a client
reconnects.

At the Edge of Town, `M` enters Camp. At Camp, `L` reaches the stairs question;
press `N` there to enter the maze. Those transitions page in code and scenario
data and can take a moment. W68A shows a loading message immediately after
each key. Return is not needed for either transition.

At the Training Grounds name prompt, type `*ROSTER` with the asterisk to list
characters. The selected party stays assembled when you return from Training
Grounds. W68A also restores that party at the Castle after an emulator restart.
The expedition position itself still starts at the Castle.
Each `make run-tcp` launch recovers every saved roster character to town,
clears poison and other status ailments, and restores full hit points. Your
selected party returns to the Castle in its saved order.

To recover HP during a session, press `A` at the Castle for the Adventurer's
Inn, choose the character by slot number, and choose `B` for a cot. Press
Return after the stay. The Temple asks for a character's name and handles
conditions such as paralysis and death. Resting at the Inn leaves poison in
place.

To skip character creation and shopping, stop the emulator and run
`python3 scripts/cheat_party.py`. It makes a backup of the current session image and
prepares DAVE, BRONN, MIRA, SHADE, LYRA, and SAGE at level 3 with equipped
starting gear, modest extra hit points, and first-level spells for casters.
It reuses DAVE if he exists, or creates him in an unused roster slot. The
script preserves unrelated characters, selects those six as the saved party,
and is safe to run again. They appear in W68A's party on the next start; their
passwords are blank. `python3 scripts/cheat_party.py --dry-run` previews the slots, and
`--disk` selects a different FLEX image.

The package uses a private two-drive image: the existing FLEX system drive
and a new drive 1 with the commands, `WIZ0.DAT` Castle state, `PARTY.DAT`
selection, all 15 original code segments, `SCEN.DAT`, and `MESGS.DAT`. Guest
scenario and party reads and writes use FLEX FMS on this private image.
Scenario reads skip whole FLEX sectors when seeking. W68 remembers the sector
positions of the two item pages most often reread during maze entry.
Each emulator check starts with a fresh
copy, so tests cannot change the original Apple II disk. `make run` selects a
versioned `build/wiz-session-*.dsk` for the current packaged build. It keeps
that session across runs. When the package changes, a new session copies the
saved `SCEN.DAT` and `PARTY.DAT` from the most recent versioned session while updating the
commands and other packaged files. Older sessions and the earlier
`build/wiz-session.dsk` remain intact. Serial letters can be typed in either
case; the guest receives uppercase keys. Before each interactive run, the
launcher rebuilds the Castle startup state from the selected roster records.
Adding, removing, or reordering members updates `PARTY.DAT` through FLEX FMS.

`make clean` removes generated build outputs and the known disposable test disks
while keeping saved session images, backups, and other disk images in `build`. Run it after
stopping the emulator, then rebuild with `make all`. The original Apple II
manual is in `W68/` alongside the source disks and extracted assets.

RAM currently places the command at `$0300`, segment 1 at `$2700`, the active
overlay at `$3500`, globals at `$5400`, immutable segment 1 code at `$7200`,
the combat pane at `$8000`, the text screen at `$8400`, the evaluation stack at
`$8800`, spell picker code at `$8900`, immutable segment 11 code at `$8C00`,
the spell catalog at `$9230`, VM frames at `$9400`, maze cells at `$9500`,
and disk seek and display routines at `$9820`.
The CPU stack starts at `$9AFF`. Segment overlays are demand loaded from FLEX files, and
returning to an evicted overlay reloads it. The implemented P-code operations
are general, while the Apple II native calls and serial graphics projection
are Wizardry specific. That gives a plausible base for a more generic
development stack later, once additional programs exercise the missing paths.
