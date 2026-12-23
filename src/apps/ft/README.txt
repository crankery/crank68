DANCER / C68
Run python3 dance.py in a 25-row or taller ANSI terminal. Ctrl-C exits.
For the rightmost 25 columns on an 80x25 screen use python3 dance.py 56 1.
The demo uses the alternate screen. The frames() and ansi() functions
can also be used without the standalone terminal setup.

Use DANCE.ASM or DANCE.BIN. Both contain the same 8170 bytes.
DSEQ (offset 0) has 32 pose indices. Advance once every four 60 Hz ticks.
DFRM (offset 32) has 26 poses of 313 bytes each. For (x,y) in 0..24
read byte 32 + 313 * index + floor((25*y+x)/2) from the binary.
Even cell offsets use the high nibble. Odd ones use the low nibble.
Each row starts on the opposite nibble from the previous row.
Ignore the last low nibble. Colour 0 erases to black.
Set background SGR to 40..47 or 100..107. Draw ASCII 32 only.
Disable wrap when painting the bottom right corner of the terminal.

One loop is eight beats at 112.5 BPM. Start with the first note of
the 4 MHz Korobeiniki duet. Advance from the music clock even if the
display falls behind. The MP4 has eight loops and the GIF has one.
The GIF palette approximates the terminal. Actual colours depend on
your terminal profile. Use distinguishable black and bright black.

The Python renderer averages about 22 kB/s for ANSI at 15 fps.
Use local video RAM or a fast terminal for the full animation.
At 9600 baud use a terminal-side player with a small pose command.
This package is sprite data and a Python demo, with no FLEX driver.
To rebuild the two data files run python3 dance.py build.
