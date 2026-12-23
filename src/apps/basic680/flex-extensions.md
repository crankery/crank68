# C68 BASIC extensions for FLEX 2

From the FLEX `+++` prompt, enter `1.MSBASIC` on the app session disk or
`0.MSBASIC` on the packaged system disk. BASIC starts at the `OK` prompt
using the memory available to FLEX, a 72-column terminal width, and enabled
trigonometric functions. Enter `SYSTEM` to return to FLEX.

BASIC converts lowercase letters typed at the keyboard to uppercase, including
inside quotes and in responses to `INPUT`. Strings read from data files keep
their original case.

## Programs and the FLEX prompt

| Command | What it does |
| --- | --- |
| `SAVE "1.DEMO"` | Writes the current program as a numbered text listing. |
| `LOAD "1.DEMO"` | Replaces the current program with a listing from disk. A failed load preserves the current program. |
| `RUN "1.DEMO"` | Loads a listing and runs it from the first line. |
| `SYSTEM` | Closes open BASIC files and returns to the FLEX prompt. You can also use it on a numbered program line. |

Use `SAVE`, `LOAD`, and `RUN "filename"` at the `OK` prompt. They add
`.BAS` when you omit the extension. On a filename with no drive prefix, BASIC
uses FLEX's assigned working drive. Filenames follow FLEX's eight-character
name and three-character extension rules. A filename can be a quoted string
or a BASIC string expression.

```basic
10 PRINT "HELLO FROM BASIC"
SAVE "1.DEMO"
NEW
LOAD "1.DEMO"
RUN
SYSTEM
```

Back at the FLEX prompt, `LIST 1.DEMO.BAS` displays the saved program.
`LOAD` accepts CR, LF, and CRLF line endings.

When replacing an existing program, `SAVE` stages the new listing under the
same name with a `.TMP` extension and briefly keeps the old listing as
`.BAK`. It uses `.NEW` in place of `.TMP` when the destination ends in
`.TMP`, and `.OLD` in place of `.BAK` when the destination ends in `.BAK`.
An existing file with the staging or backup name blocks that step. If the
final rename fails, look for the staged listing on disk.

## Sequential text files

File numbers run from 1 through 4. Give data files the extension you want,
such as `.DAT` or `.TXT`. Use `#` before the file number in `PRINT`, `WRITE`,
`INPUT`, and `LINE INPUT`. The `#` is optional in `OPEN` and `CLOSE`.

| Command or function | What it does |
| --- | --- |
| `OPEN "I",#1,"1.SCORES.DAT"` | Opens an existing text file for input. The long form is `OPEN "1.SCORES.DAT" FOR INPUT AS #1`. |
| `OPEN "O",#1,"1.SCORES.DAT"` | Creates a new text file for output. The long form is `OPEN "1.SCORES.DAT" FOR OUTPUT AS #1`. |
| `PRINT #1, "TOTAL"; T` | Writes text using BASIC's normal `PRINT` formatting. |
| `WRITE #1, N$, S` | Writes comma-separated fields and quotes strings so `INPUT #` can read them back. |
| `INPUT #1, N$, S` | Reads sequential fields into string or numeric variables. |
| `LINE INPUT #1, A$` | Reads a whole line into a string, including any commas. |
| `EOF(1)` | Returns `-1` at end of file and `0` while input remains. |
| `CLOSE #1, #2` | Closes the listed files. Use bare `CLOSE` to close every file. |
| `KILL "1.SCORES.DAT"` | Deletes a closed file. Use this before reopening an existing data file for output. |

`NEW`, `RUN`, and `SYSTEM` close any open data files. Close a file opened for
output before opening it for input.

```basic
10 OPEN "1.SCORES.DAT" FOR OUTPUT AS #1
20 WRITE #1, "ADA", 42
30 CLOSE #1
40 OPEN "I", #2, "1.SCORES.DAT"
50 IF EOF(2) THEN 90
60 INPUT #2, N$, S
70 PRINT N$; S
80 GOTO 50
90 CLOSE
```

This program creates `1.SCORES.DAT`, reads the record back, and prints
`ADA 42`. To run it again with the same filename, enter
`KILL "1.SCORES.DAT"` before `RUN`.
