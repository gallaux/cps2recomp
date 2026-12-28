# Ganbare! Marine Kun: progress

## How it is made

- **The ROM set**: `ganbare` (CPS-1, Japan 2K0411). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( ganbare )`), and so are the board's
  facts: its 68000 at 10 MHz, the CPS-B's registers, the graphics' banks, the DIP switches. A horizontal picture, Capcom's sound driver
  (translated, not rewritten).
- **The raster interrupt** (`rasters`): the CPS-B-21's counters interrupt the 68000 at level 4, which no CPS-1 game before the last ones asked
  for. The toolkit's own, written for the CPS-2, with the steps of a CPS-1's line.
- **The memory with a battery** (`timekeeper`): an M48T35 is the low byte of each word of work RAM, and its last eight bytes are a clock. The port
  keeps it in `battery.bin`; the clock is stepped by the lines of the picture, and set to the computer's time at the start. A run with
  no window, or of a movie, is a new board's.
- **The hopper** (`hopper`): how it is wired was read in the program's own routine (00B984), which turns the motor on, waits for the eye to be covered
  and to be clear again, and counts one medal; an eye covered for long is a medal that is stuck, and none for long an empty hopper. MAME
  has no hopper. **How fast a cabinet's own was is not known**: here a medal comes every ten frames.
- **Not in the port**: the few words of the game are in Japanese, and are left so. The cabinet's lamps, its door and the medal counters have
  nothing to show for them.

## What is known of the game (src/ganbare.h has the names)

`A5` is `FF8000` everywhere.

- **The show or a game**: `FF6E9A` is 4 while the ships go by, and `FFC01D` is not 0 where the show plays by itself.
- **The sea**: it is 1536 pixels round. Marine Kun is an object at `FF0A60`, his place along it `FF0A70`, and the sight stays over him.
- **The medals**: `FFC031` are the torpedoes left, 100 at the most; `FFC023` those put in and still to be counted; `FFC033` what the last ship gives.
  A torpedo is taken off at 022CDC, which goes round it in the show.
- **Whether a ship can be sunk** is drawn as the torpedo leaves (00D536): by the medals taken (`FFC1B8`), those given back (`FFC1C8`) and
  the payout rate, one of seven tables of chances is taken, and a byte for each kind of ship says yes or no.
- **The great crocodile** comes when enough has been kept back (`FFC1D8`), or by luck.
- **Paying out**: `FFC219` the step, `FFC21D` the medals still to go, `FFC223` not 0 while the hopper is emptied (player 1's Start line,
  00CB18), `FFC017` what is wrong with the hopper.
- **The objects**: put in the list by 01DFCC, which ends at 01DF5C. The animations' steps are in two shapes (src/model.cpp).
- **Sound**: the songs' table is at 1C82 of the sound ROM, songs 1 to 6.

## What the port adds

Medals from Start, a medal that never sticks, straight to the title, two cheats, the Board page, the music's names, side art, and the
toolkit's `beat/`: the stage viewer, the model viewer and attract mode.

`game.cfg` has one player: online, the second machine only looks on.

## Checks

Made on Windows, with `movies/ladder.txt` (made-up play with free play and both cheats, the great crocodile three times: 40,000 frames) and
`movies/versus.txt` (medals put in, no cheats: 16,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 166 million of the 68000's blocks and 62 million of the Z80's.
- `check-release` over 40,000 frames.
- `check-rollback` (734 rollbacks), `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames,
  and the match replayed): the same.
- `--video check` over 12,000 frames of the ladder and 9,000 of the other movie: the native picture is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the second movie, on the interpreter); a save state loaded in a
  program started afresh, and the title skipped or not: the same frames.
- The hopper: every medal owed is paid, one at a time, by the button and at the end of a game, and the program finds nothing wrong with it.
- The memory there at the next start, and the clock at the computer's time.
- Looked at: the stage viewer, each model, each cheat, attract mode.

## Not checked by a person

- A play by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- The hopper's speed, against a cabinet.
- macOS and Linux.
