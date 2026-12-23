# Cribbage for Crank68 FLEX

Play six-card, two-player cribbage against the computer in an 80×25 ANSI terminal. The board has two lanes and a 60-hole loop. Complete two laps and peg out at 121. The `@` marks your current score and the `o` marks your previous score.

- Press Enter or Space to cut for the first deal. The low card deals. After a game, the loser deals first.
- Press 1–6 to mark or unmark two discards, then Enter to put them in the dealer's crib.
- Press 1–4 to play a card during pegging. The game calls Go when a player is blocked and leads the next count automatically.
- Press Enter or Space to advance through the show. The non-dealer counts first, then the dealer, then the crib. Press N after the game to play again, or Q at any prompt to return to FLEX.

The game scores heels, fifteens, pairs, runs, go, 31, last card, flushes and nobs. Scoring is automatic, and play stops as soon as a player reaches 121. The cards use ASCII suit letters and `T` for ten. [Hoyle Classic Card Games rules](https://oldgamesdownload.com/wp-content/uploads/manuals/hoyle-classic-card-games-dos-manual-en-4lk.pdf#page=31) · [American Cribbage Congress rules](https://www.cribbage.org/NewSite/rules/rulebook_2025.pdf)

The computer considers all 15 discards. It averages the kept hand over every unseen starter and adds or subtracts an estimate of the crib's value based on its two discards. For pegging, it samples possible opponent holdings from the unseen cards, using cards played and Go calls to rule out impossible holdings. It solves each sampled pegging tree to the end with alpha-beta minimax. The computer averages the resulting scores and gives reaching 121 priority.

## Build and run

Run `make` to build `CRIB.CMD`. Copy it to your FLEX disk and run `CRIB`.

To try it on the emulator, use the packaged system in `../../build/system`. If needed, build that first with `make -C ../.. system`.

```sh
make session
(cd build && ../../../build/system/emu --throttle \
    --load ../../../build/system/mikbug2.rom@E000 \
    --sram-image crib-session.dsk --tcp-console 6800)
```

In a second terminal, connect to the emulator's raw console.

```sh
(saved=$(stty -g); stty raw -echo; nc 127.0.0.1 6800; stty "$saved")
```

Press uppercase F at the MIKBUG `*` prompt, then enter `1.CRIB` at the FLEX `+++` prompt. Press Ctrl-] in the emulator terminal to stop it.

Run `make check` to compare the assembled scoring and minimax routines with reference implementations on the Crank68 emulator core and play through two scripted games.
