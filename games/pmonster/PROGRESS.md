# Gamushara Battle! Puchi Monster: progress

## How it is made

- **The ROM set**: `pmonster` (CPS-1, Japan 990519). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( pmonster )`), and so are the board's
  facts: its 68000 at 10 MHz, the CPS-B's registers, the DIP switches. A horizontal picture, Capcom's sound driver (translated, not
  rewritten).
- **The graphics' banks**: MAME has this board's PAL as not looked into yet. Its fuses were read for this port: they give the same banks as Ganbare!
  Marine Kun's.
- **The board's own things** are Ganbare! Marine Kun's (its PROGRESS.md has more): the raster interrupt, the memory with a battery and a clock, and
  the hopper. This program's payout routine (00CA08) is the same as that game's, so the hopper is too. MAME has the game as not working,
  for want of a hopper. **How fast a cabinet's own was is not known**: here a medal comes every ten frames.
- **The Select button** (`select`) is on the top line of the stick's byte, and the button the game is played with is where the first is.
- **Not in the port**: the few words of the game are in Japanese, and are left so. The cabinet's lamps, its door and the medal counters have
  nothing to show for them.

## What is known of the game (src/pmonster.h has the names)

`A5` is `FF8000` everywhere.

- **What is on** is `FFC013`: 10 the show, 20 the choice of a game, 30 a game, 40 the roulette, 99 an error. `FF4D40` is its step.
- **The medals**: `FFC031` those left, `FFC023` those put in and still to be counted, `FFC051` those of the game chosen now, 1 to 3.
- **The odds**: as a game is chosen (00E31E), the medals taken (`FFC160`), those given back (`FFC170`) and the payout rate give one of three
  strengths to the rival (`FFC058`), and say which of the roulette's best places it may stop at. The player can win or lose at any of them.
- **The race**: `FFA01A` and `FFA020` are how far each has run, of 968 (hex). **The tug of war**: `FFA02E` and `FFA02F` are how hard each
  pulls, `FFA028` where the rope is. **The ball toss**: `FFA05C` and `FFA05D` are the balls in. A game won sets `FFC057`.
- **The roulette**: ten places; which it stops at (`FFA0AC`) is known as the button is pressed. What each gives is at 0024BA, by the medals.
- **The objects**: 256 records of 64 bytes from `FF0A90`; put in the list by 01C374, which ends at 01C356.
- **Sound**: the songs' table is at 1C82 of the sound ROM, songs 1 to B.

## What the port adds

Medals from Start, a medal that never sticks, straight to the title, the level, three cheats, the Board page, the music's names, side art, and
the toolkit's `beat/`: the stage viewer, the model viewer and attract mode.

`game.cfg` has one player: online, the second machine only looks on.

## Checks

Made on Windows, with `movies/ladder.txt` (made-up play, 31 games and 30 roulettes, with free play, infinite medals and the rivals giving in:
40,000 frames) and `movies/versus.txt` (medals put in, no cheats: 16,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 243 million of the 68000's blocks and 62 million of the Z80's.
- `check-release` over 40,000 frames. The interpreted build and the translated one part from the 14,768th on, as Alpha's and Super Turbo's do
  ([docs/VERIFYING.md](../../docs/VERIFYING.md)): the program steps its random number in the task that has nothing else to do (00C222), so when
  an interrupt is taken, between instructions or between blocks, changes what is drawn next.
- `check-rollback` (734 rollbacks), `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames,
  and the match replayed): the same.
- `--video check` over 14,000 frames of the ladder and 9,000 of the other movie: the native picture is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the second movie, on the interpreter); a save state loaded in a
  program started afresh, and the title skipped or not: the same frames.
- The hopper: 50 medals owed in three long plays, 50 paid, one at a time, and the program finds nothing wrong with it.
- The memory there at the next start, and the clock at the computer's time.
- Looked at: each stage of the viewer, each of the 26 models, each cheat and level, the Select button, attract mode.

## Not checked by a person

- A play by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- The hopper's speed, against a cabinet.
- macOS and Linux.
