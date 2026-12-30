# W68 on C68

W68 runs the original Apple II Wizardry Pascal P-code on the Motorola 6800
under C68 FLEX 2. The ANSI console shows the party and a scrolling message
log on the left, with the maze, encounters, and ASCII portraits on the right.

## Build and run

Supply your own Wizardry V2.1 Apple II disk images in 140 KiB DOS order as
`W68/disks/Boot.dsk` and `W68/disks/Scenario.dsk`. From this directory, extract
the original game files locally:

```sh
(cd W68 && python3 extract.py disks/Boot.dsk disks/Scenario.dsk)
```

The extraction creates `W68/extracted/`. Both the input disks and the extracts
are ignored by Git. The packaged FLEX disk in `build/` contains the original
game code and data alongside the W68 commands. If you want the original
Wizardry manual for reference, supply your own copy. The build works without it.

Build the C68 assembler and emulator first. Then use these commands from this directory.

```sh
make all
make run
```

The standalone Wiz targets build the shared FLEX image with the SRAM-first
layout and package it with the scenario data.

Let the C68 BIOS boot FLEX, then enter `1.W68A` at the FLEX prompt. Use an
80×25 ANSI terminal and press any key at the splash screen to enter the Castle.

### Standard FLEX image

From `src`, run `make system` to include `W68A` on the standard system
volume. The build automatically includes Wizardry when your local Scenario
disk and the extracted files above are present. Use `make system WIZARDRY=2`
to include Wizardry II with the disks described below, or
`make system WIZARDRY=0` to build an image without game data.
The standard image supports one scenario at a time. An image built with a
scenario contains the local Apple II game code and data.

Start from a fresh copy of the image and enter `W68A` at the FLEX prompt
(`1.W68A` for the SRAM system volume in the SD-first layout).

### TCP console

Run `make run-tcp`, then connect with `socat` from another terminal.

```sh
socat STDIO,raw,echo=0,escape=0x1d TCP:127.0.0.1:6800
```

The emulator waits for a client before booting. Wait for the FLEX prompt
before entering `1.W68A`. Press Ctrl-] to disconnect the client. The emulator
pauses until a client reconnects. Use `make run-tcp TCP_PORT=6801` to select
another port, or `make run-tcp TRACE=1` to include recent CPU instructions in
`emu_traceback.log` if the emulator exits on an error.

### Wizardry II

Place your own *The Knight of Diamonds* Apple II disks in 140 KiB DOS order at
`W68/disks/wizardry-ii/Boot.dsk` and `W68/disks/wizardry-ii/Scenario.dsk`.
`make wizardry-ii` packages those images directly. Run `make run-ii-tcp` for
the TCP console or `make run-ii` for the local console, then enter `1.W68A` at
the FLEX prompt.

Wizardry II keeps its roster, party, and session images in `build/ii/`. On
the first visit, use the Training Grounds roster to see who is available
and add characters at the Tavern. The development disk's roster has THUG,
HALIG, KELRACH, and FURY available. To heal the active Wizardry II roster
while the emulator is stopped, run `python3 scripts/session.py --scenario 2 --recover`.

The port has been exercised through town, dungeon floor changes, and a
complete first-floor combat encounter with spellcasting and rewards. Wizardry II
retains the original message casing and uses the shared ASCII gallery
for its first 20 portrait slots.

## Playing

- At the Edge of Town, press `M` to enter Camp. Press `L` to leave Camp and
  `N` at the stairs question to enter the maze. W68A shows a loading message
  while FLEX loads the next area.
- In the maze, press `?` for commands and `V` to switch between first-person
  and overhead views. The roster shows current and maximum HP and each
  character's status. Press Return at the normal maze prompt to clear the
  message log.
- In combat, choices such as `DAVE: FIGHT` scroll above the current options.
  Once everyone has chosen, press Return to fight or `B` to redo the choices.
- Press `S` during a character's combat turn, or while inspecting a character
  in Camp, to open the numbered spell picker. It shows known spells with
  casts remaining, their translations, and the remaining casts by level.
  Enter a number and press Return, then follow any targeting prompt.
  Press Esc to cancel.
- The bottom line shows the last key received and a `*` during disk or resource
  activity. The maze also shows active `LIGHT` and `PROTECT` effects. To decode
  a dungeon location, pass its `@` code to `python3 scripts/maze_position.py @6CADB7`.

## Party and saves

Type `*ROSTER` at the Training Grounds name prompt to list characters. W68A
keeps the party assembled when returning from Training Grounds and restores
its saved order at the Castle after a restart.

`make run` and `make run-tcp` use a persistent session image in `build/`.
When the build changes, a new session image carries forward the latest roster
and party selection, including saves from before the drive 1 files gained the
`W68` prefix. Each `make run-tcp` launch recovers saved roster characters
to town, clears status ailments, and restores full HP. During play, rest at the
Adventurer's Inn to recover HP or visit the Temple of Cant for conditions such
as paralysis and death.

To start with six equipped characters, stop the emulator and run
`python3 scripts/cheat_party.py`. The script backs up the current session,
preserves unrelated characters, and selects the prepared party for the next
start. Use `--dry-run` to preview the changes or `--disk` to select another
FLEX image.

`make clean` removes build outputs and disposable test disks while keeping saved
session images and backups. Stop the emulator before cleaning.

## Development

The [assembly entry point](w68.s) includes the interpreter and C68 integration
in [asm/](asm/). The [scripts/](scripts/) directory contains the FLEX image
packager and session tools. The [assets/](assets/) directory contains the splash,
ASCII gallery, and spell translations. The Apple II reference tools are in
[W68/](W68/).

- `make test` checks startup and the scenario prompt.
- `make ansi` checks the ANSI interface, maze display, and movement.
- `make encounter` checks the route from the Castle to a dungeon encounter.
- `make party-test` covers party management, combat, rewards, and saved sessions.
- `make test-ii` exercises Wizardry II with the THUG, HALIG, KELRACH, and FURY
  roster on the development scenario disk.

`W68A.CMD` is the interactive ANSI build. `W68C.CMD` provides the plain serial
resource trace used by the dungeon checks. See [DUNGEON.md](DUNGEON.md) for the
scripted route and reference outputs.

### Text review

After extracting the player-supplied disks, run `python3 scripts/extract_display_text.py`
to create `W68/text-review/display-strings.csv`. The inventory keeps the
original text, its source location, and suggested uppercase and proper-name
forms. Use `replacement` for edits. Original room messages appear together
with their line breaks intact. `wrap` marks prose that can be reflowed later,
while fixed layouts and diagnostics have their own labels.

Packaging lowercases combat, reward, Camp, town notice, and room prose. The
generated FLEX files preserve the original line widths, spell names, command
keys, and uppercase monster and item names. The ANSI and plain serial commands
share these packaged messages.

The review inventory stays local and is ignored by Git. To generate another
copy, pass `--output` with a new path.

## License

The original W68 port is available under the [MIT License](LICENSE). The
original Wizardry game by Andrew Greenberg and Robert Woodhead, including its
story, Pascal code, and other game materials, is excluded.
