# Altair 680 BASIC / Micro-soft BASIC for 6800

This is taken from https://gitlab.com/retroabandon/altair-680-basic which was an ambitious project to restore the assembly
source from a binary of Microsoft basic for the Altair 680 computer.

I'm trying to get assembling with vasm6800_oldstyle to run on my 6800 computer.

So, we're starting with a rough disassembly file. Getting this to build to match the binaries it was made from is the first goal.

The [AM9511A performance preflight](am9511-performance.md) records chip timing
and a cycle-counting plan for possible hardware trig/math hooks in this BASIC.

## Build and run

Run `make` in this directory to build `MSBASIC.CMD`. For hardware, copy it to
a FLEX disk and run `MSBASIC` from that drive.

For the emulator, build the packaged system with `make -C ../.. system` if
needed. Then create a session image and boot it.

```sh
make session
(cd build && ../../../build/system/emu --throttle \
    --load ../../../build/system/mikbug2.rom@E000 \
    --sram-image msbasic-session.dsk --tcp-console 6800)
```

In a second terminal, connect to the emulator console.

```sh
(saved=$(stty -g); trap 'stty "$saved"' EXIT; stty raw -echo; nc 127.0.0.1 6800)
```

Press uppercase `F` at the MIKBUG prompt, enter the date if prompted, and run
`1.MSBASIC` at the FLEX prompt. The session uses drive 0 from the packaged
SRAM-first image and starts drive 1 with the local `MSBASIC.CMD`. Set
`FLEX_IMAGE=/path/to/flex2.dsk` to use another SRAM-first system image.
Stop the emulator before rerunning `make session`. It refreshes `1.MSBASIC`
in the existing image, preserves saved files, and backs up the image before
a change. To work with another session disk, set `SESSION_IMAGE=/path/to/session.dsk`.
If a new command outgrows its space on the existing disk, choose a new
session path to build a fresh image.

See the [FLEX extension reference](flex-extensions.md) for command syntax and
examples.

## Build targets

| Target | Output or check |
| --- | --- |
| `make` | `MSBASIC.CMD` and assembly output in `build/`. |
| `make session` | `build/msbasic-session.dsk`, with the local command on drive 1. |
| `make check` | Runs the BASIC file I/O tests in the emulator against a separate generated image. `make test-flex` is an alias. |
| `make verify-syntax` | Compares the syntax-only assembly with the original MITS image. |
