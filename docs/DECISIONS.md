# Decisions
## 1. C and a PC port, no stage editor; own work under MIT; Enhanced only by the user's choice   2026-12-23, by the user
The wording is in CLAUDE.md, "Decided by the user".
## 2. First-day tools come from ../dkc2, not from the public repository                     2026-12-24, by the lead
Because: they are the same scripts, already adapted to HiROM with 4 MiB, on the same computer. The jump into a level (LEVEL in random_input.lua) was taken out: its addresses are DKC2's.
## 3. The entire game in C, and a PC port like Umihara Kawase's                              2026-12-24, by the user
Said after the verdict of phase 1. No system comes before the others. What 1. says stays: no stage editor, Enhanced features only after the user has picked them.
## 4. A group of agents works on it                                                          2026-12-24, by the user
"swarm it", without a number. Up to eight at the same time (the number in README.md), fewer while the DKC2 session needs the computer: 9 GB of memory and six places for the emulator are shared.
## 5. A translated program in which readable C replaces routine after routine                  2026-12-24, by the lead
Question: recompiler or hand-written C (kit/3-pc-program.md)? Decided: both, the way of ../dkc2, with its recompiler and runtime. Because: the user wants all of the game in C *and* a PC port; the runtime matched this game in the first
runs (attract, random play, four levels). Would change it: nothing seen so far.
## 6. A Fable agent for the hardest problem                                                  2026-12-24, by the user
The lead chose the problem: every indirect way to code (docs/dispatch.md), because names, C and coverage all depend on it. The other agents run on the usual model.
## 7. The program goes on emulating the sound CPU; its program in C stands beside it          2026-12-24, by the lead
Question: the sound CPU's driver is now in readable C (c/spc_*.c) and does the same as the original (tools/spccheck.py). Should the PC program use it? Decided: no, not in parity mode. Because: the C knows ticks, not cycles; its answers to the main
processor would come earlier than the original's, and the lockstep with Mesen2 would be lost. Would change it: a feature the user picks that needs it.
## 8. Fable agents for what nobody has yet                                                   2026-12-24, by the user
"let them finish, spin up any needed Fable agents to work on all we have left". The lead: three at once, so that there are eight with the five that run: frames (the screens' code that was left as the original's), play (levels from start to goal), frontend (window, saved states). When places
become free: assets (formats), release (packages, make test). Not started, because they are the user's: the choice of Enhanced features, publishing.
## 9. Enhanced: the whole list of ../dkc2, taken from it now                                   2026-12-25, by the user
The user's pick for this game is the list of ../dkc2/docs/DECISIONS.md 6: fast forward while a key is held, retry, rumble, separate volumes of music and effects, no sprite limit,
less button delay, wide view; and the comforts: screenshots, the TV looks, saving by itself, the window's place, frame pacing, the player's files beside the program.
The user accepts ../dkc2/docs/DECISIONS.md 7 (the sound chip's timing rests partly on remembered knowledge) for this game, too.
Where a feature cannot work in this game, that is said with the evidence instead of building half of it. Nothing may have an effect in parity mode.
How it is taken: from dkc2's published state (its build/good), written down in docs/FROM_DKC2.md (file, date, taken as it is or changed and why). A shared file is taken as it is;
what this game needs differently lies in pc/src/game_*.c behind pc/src/game_port.h, and where dkc2's file has its own game written into it the change goes to dkc2
(build/handoff/for_dkc2.md) so that both files become the same file. Order, each piece published before the next: 1 the front end and what does not depend on the game;
2 the sound chip as the board's MERGED line says, then the two volumes; 3 the first start from the player's ROM; 4 Windows build and packages; 5 retry and rumble; 6 the wide view.
After each piece: lockstep with Mesen2 over all levels, `make test`, the piece's own test taken from dkc2 and adapted, ../dakotas-picks/tools/dkc_cascade.sh.
Added 2026-12-25 17:00, by the user, for the wide view (piece 6, taken from ../dkc2 when it is there): a toggle that zooms out from the game's own zoom, so that the wider and taller view shows more of the level and the Kongs are smaller relative to the screen. And a fault seen in play in dkc2's wide view, to be looked for here too once it is taken: the parallax background snaps around. Both are relayed to dkc2 (wide view's lead) on the board.

## 10. What "finished" is, and binary packages — 2026-12-25 evening, by the user
- Finished is the board's list ("When a game is finished"): the owed runs pass; the front end with all seven Enhanced features, the wide view included, and the comforts; the first start takes
  the data from the player's ROM, later starts need none; packages for Linux and Windows; the user has played it. What is not on that list does not hold the game back and is written down as later:
  levels 48 and 109 played to the goal by the tests, Kong states and object types that never ran, macOS, stretches of code nobody reaches.
- **Binary packages are allowed.** The repository is public and the user says bundling the built program is fine. The game's data still comes from the player's ROM at the first start and is in
  no package; an audit looks through each package for it (docs/packages.md). This replaces what docs/packages.md said before (no binary because the program holds the translated code).
- Not waiting for a sister any more: a thing that is finished somewhere is taken from where it is, checked against this ROM, and its lead is told on the board; of two versions the better or more
  developed wins, a hybrid where each is better at something.
