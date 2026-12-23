#!/usr/bin/env python3
"""Exercise the memory-mapped SN76489AN and WAV output through real 6800 code."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave

emulator = Path(sys.argv[1]).resolve()


def capture(directory, revision):
    program = bytearray()

    def write(*values):
        for value in values:
            if revision == 1:
                value = int(f"{value:08b}"[::-1], 2)
            program.extend((0x86, value, 0xB7, 0xE0, 0x60))  # LDAA, STAA
            program.extend((0x01, 0x01))  # Meet the board's write spacing.

    def delay(ticks):
        program.extend((0xCE, ticks >> 8, ticks & 0xff, 0x09, 0x26, 0xFD))

    write(0x9F, 0xBF, 0xDF, 0xFF, 0x8C, 0x11, 0x92)
    delay(20000)
    write(0x9F)
    delay(16000)
    write(0xE0, 0xF0)  # Fixed-rate periodic noise.
    delay(20000)
    write(0xE4)        # Same clock, white noise.
    delay(20000)
    write(0xFF)
    delay(16000)
    program.extend((0x20, 0xFE))  # The emulator stops on a self-branch.
    (directory / "sound.bin").write_bytes(program)
    (directory / "vector.bin").write_bytes(b"\xe1\x00")
    args = [str(emulator), "--audio-wav", "sound.wav",
            "--load", "sound.bin@E100", "--load", "vector.bin@FFFE"]
    if revision == 2:
        args.extend(("--sound-board-rev", "2"))
    result = subprocess.run(args, cwd=directory, stdin=subprocess.DEVNULL, capture_output=True,
                            timeout=10)
    assert result.returncode == 0, (result.stdout, result.stderr)
    with wave.open(str(directory / "sound.wav"), "rb") as wav:
        assert (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) == (1, 2, 48000)
        return [sample for sample, in struct.iter_unpack("<h", wav.readframes(wav.getnframes()))]


with tempfile.TemporaryDirectory(prefix="crank68-sound-") as tmp:
    directory = Path(tmp)
    samples = capture(directory, 1)
    assert capture(directory, 2) == samples, "Board revisions produced different PCM"
    assert 21900 < len(samples) < 22300, f"WAV length did not track CPU cycles: {len(samples)}"
    tone = samples[1500:4500]
    crossings = [i for i in range(1, len(tone)) if tone[i-1] <= 0 < tone[i]]
    pitch = (len(crossings) - 1) * 48000 / (crossings[-1] - crossings[0])
    assert 439 < pitch < 441, f"Expected BOOP at 440 Hz, got {pitch:.2f} Hz"
    assert max(map(abs, samples[8000:8600])) < 1, "Tone did not mute"
    periodic = samples[9400:13100]
    white = samples[14500:17800]
    assert max(periodic) > 4000 and max(white) > 4000, "Noise did not reach the mixer"
    assert sum(v > 0 for v in white) > 3 * sum(v > 0 for v in periodic), "Noise mode had no effect"
    assert max(map(abs, samples[-500:])) < 1, "Noise did not mute"

print(f"SN76489AN sound smoke passed for both board revisions (BOOP: {pitch:.2f} Hz).")
