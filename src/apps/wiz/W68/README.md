# W68 • Apple Pascal on the Motorola 6800

This is a private Python reference project for a future C68 port. It includes the two supplied Wizardry V2.1 disks. Python 3.9+ and the standard library suffice. Run from this directory.

    python3 verify.py
    python3 w68.py disks/Scenario.dsk --castle

At the Market, type E then Return, then T and Return. The Training Grounds should appear. The console reads lines. Empty input sends Return. Use ~ for embedded Return and ^ for Escape. Use throwaway character passwords as input and traces are visible. Disk writes affect only the running process.

To reproduce a complete character roll and list the roster, run

    python3 w68.py disks/Scenario.dsk --castle --keys 'ETDAVE~Y~~AA++++++++^AY*ROSTER~'

Expected result is DAVE LEVEL 1 HUMAN FIGHTER (OK). The seed is fixed. The Castle entry supplies synthetic globals and jumps into the original main dispatcher. The ordinary entry runs the scenario prompt until a native Apple II disk routine is requested. Neither path emulates a complete Apple II. Combat and exploration remain unverified. There is no 6800 assembly implementation in this snapshot.

## Give this to Cortex

Open this folder alongside the C68 sources. The first task is in PORT-6800.md. Start with the 54-step prompt trace. The disk images, generated game extracts and reference material are included for local use. Keep them private. The .gitignore excludes those files from ordinary commits.

## Contents

| File | Purpose |
|---|---|
| w68.py | Reference executor, frame model, memory, terminal, native and OS hooks |
| wizdis.py | Code directory parser and instruction decoder shared by the executor |
| trace.py | Generate or compare pre-instruction CSV traces |
| verify.py and smoke.py | Reproducibility checks and eight end-to-end tests |
| wizdisk.py and extract.py | Pascal filesystem and V2.1 segment extraction |
| extracted/ | Original game files, one binary per segment, procedures.csv and strings.txt |
| reference/ | Frozen CSV traces, expected screens, manifest and full Wizardry.lst |
| wizart.py and wiztitle.py | Standalone portrait and title tools, independent of interpreter |
| slimepets.py and art/ | PETSCII-inspired test artwork and decoded previews |

## Useful commands

    python3 trace.py prompt
    python3 trace.py prompt --compare build/prompt.csv --strict
    python3 wizdis.py extracted/WIZARDRY.CODE -s 17 -p 10
    python3 w68.py disks/Scenario.dsk --keys '~' --trace 2>boot.log
    python3 wizdisk.py -l disks/*.dsk
    python3 wizart.py disks/Scenario.dsk 17 --mode ansi
    python3 wizart.py disks/Scenario.dsk --mode colour --extract pictures
    python3 wiztitle.py disks/Boot.dsk

Use a new directory for PNG exports. wiztitle.py writes Wizardry-Title.png in the current directory. extract.py regenerates extracted/ in the current directory. verify.py performs regeneration in a temporary folder. Run tests without Python optimization. Use only trusted disk images.
