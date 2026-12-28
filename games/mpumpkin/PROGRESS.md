# Magical Pumpkin: progress

## How it is made

- **The ROM set**: `mpumpkin` (CPS-1, Japan 960712). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( mpumpkin )`), and so are the board's
  facts: its 68000 at 10 MHz, the CPS-B's registers, the graphics' banks, the DIP switches. A horizontal picture, Capcom's sound driver
  (translated, not rewritten).
- **The handle** (`board = cps1-classic handle`, new for this game): two lines that go through four steps as it turns, by which the program
  counts how far and which way. MAME has it as two buttons. The stick held to a side turns it a step a frame, the fastest the program,
  which looks once a frame, can follow.
- **Not in the port**: the few words of the game are in Japanese, and are left so. The cabinet's moving seat has no part in the program's
  work that was found.

## What is known of the game (src/mpumpkin.h has the names)

- **The show or a ride**: `FF806F` is 55 (hex) from a ride's beginning to its end. A coin is `FF806D`. A coin line that stays on for 30 frames is a coin
  that is stuck: the game stops and says so until the board is reset.
- **A ride** is one scene after another, each a routine that jumps to the next: the warnings 00F82A, the friends meet 00FEFA, the fairies'
  village 01037C or the toy town 0109BA by turns, the dragon comes 0111A0, its road 0115DA, the party 0120BE.
- **The way**: `FFC122` is how far along a place the friends are.
- **The objects**: put in the list by 01B1EC, which ends at 01B1CE, `FF09B6` of them; their colours are at `90C000`.
- **Sound**: the songs' table is at 1282 of the sound ROM, songs 1 to C.

## What the port adds

Free play, a coin that never sticks, straight to the title, where a ride begins, its place on the way, the Board page, the music's names, side
art, and the toolkit's `beat/`: the stage viewer, the model viewer and attract mode.

There are no cheats: a ride cannot be lost. `game.cfg` has one player: online, the second machine only looks on.

## Checks

Made on Windows, with `movies/ladder.txt` (made-up play, a ride after another with free play: 40,000 frames) and `movies/versus.txt` (the same
with coins: 16,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 158 million of the 68000's blocks and 63 million of the Z80's.
- `check-release` over 40,000 frames.
- `check-rollback` (734 rollbacks), `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames,
  and the match replayed): the same.
- `--video check` over 22,000 frames of rides and 6,000 of the show: the native picture is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the rides, on the interpreter); a save state loaded in a program
  started afresh, and the title skipped or not: the same frames.
- Looked at: each place of the stage viewer, each model, each beginning of a ride, both places on the way, the four play times.

## Not checked by a person

- A ride by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- How far a real handle goes for a turn of the hand: the stick's speed was chosen for the port.
- macOS and Linux.
