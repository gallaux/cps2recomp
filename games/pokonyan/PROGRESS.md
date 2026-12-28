# Pokonyan! Balloon: progress

## How it is made

- **The ROM set**: `pokonyan` (CPS-1, Japan 940322). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( pokonyan )`), and so are the board's
  facts: its 68000 at 10 MHz, the CPS-B's registers, the graphics' banks, the DIP switches. The graphics PAL itself is not dumped: MAME's
  banks are taken, and no picture of the game shows a wrong tile. A horizontal picture, Capcom's sound driver (translated, not rewritten).
- **Not in the port**: the few words of the game are in Japanese, and are left so. The cabinet's moving seat has no part in the program's
  work that was found.

## What is known of the game (src/pokonyan.h has the names)

- **The show or a ride**: `FF8B49` is 1 from the coin to the end, `FF8AD4` the ride's part in fours: 0 the title goes, 4 the two get in, 8 the
  flight, C the landing and the house. A coin is `FF8B1A`, and `FF8B54` keeps a second one from being taken during the ride.
- **A flight**: the order of the places is drawn at 0282F2 to `FF8BAA`: 0 Africa, 1 America, 2 Egypt, 3 the sea, 4 the ice, 5 Europe. The next one
  begins at 028540, and the one after it is drawn in the half of the scroll map that is out of sight. `FF8B59` is how many a flight has, by
  the board's switch. A place moves a line every third frame.
- **The house**: who comes out of it is drawn at 0279E4 to `FF8BD5`.
- **The objects**: put in the list by 02932C, which ends at 029302. Their colours are 0219A6, a set for each place and one for the opening.
- **Sound**: the songs' table is at 1106 of the sound ROM: 1 the title, 2 the flight, 3 the house.

## What the port adds

Free play, straight to the title, the length of the flight, each of its places, who is in the house, the Board page, the music's names, side
art, and the toolkit's `beat/`: the stage viewer, the model viewer and attract mode.

There are no cheats: nothing can be lost in a ride. `game.cfg` has one player: online, the second machine only looks on.

## Checks

Made on Windows, with `movies/ladder.txt` (made-up play, a ride after another with free play: 40,000 frames) and `movies/versus.txt` (the same
with coins: 16,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 149 million of the 68000's blocks and 43 million of the Z80's.
- `check-release` over 40,000 frames.
- `check-rollback` (734 rollbacks), `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames,
  and the match replayed): the same.
- `--video check` over 12,000 frames of rides and 9,000 of the show: the native picture is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the rides, on the interpreter); a save state loaded in a program
  started afresh, and the title skipped or not: the same frames.
- Looked at: each place of the stage viewer, each model, flights of 3, 6 and more places, each choice of places and of the house.

## Not checked by a person

- A ride by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- macOS and Linux.
