# Street Fighter Zero (CPS Changer): progress

## How it is made

- **The ROM set**: `sfzch` (CPS Changer, Japan 951020). The Changer's two other releases (`sfach` USA and `sfzbch` Brazil, both 950727) are the same
  program but for the region, the values of two instructions: 000F3E into FF8190 (0 Japan, 2 USA, 0A Brazil: which title, warning and names) and
  000F44 into FF8192 (0 Japan, 2 USA, 6 Brazil: which language). `other_set`, `region_at` with both, and `online_words`.
- **The board** (`board = cps1-classic changer`): a CPS-1 of before QSound, its 68000 at 12 MHz, a CPS-B-21 as it comes, YM2151 and MSM6295 sound (the
  sound driver 5.02 of June 1995, translated). It is played with two pads: 800018 has buttons 5 and 6, Select and Start; button 4 is the top line of the
  stick's byte at 800000. No coins, no DIP switches, no test menu.
- **Its sound requests** are two bytes over the two latches, 800181 the low one and 800189 the high one: a song below 0100, an effect from there on, a
  command from F000 on (F000 stops all). The custom soundtrack reads both.
- **The sources are Street Fighter Alpha's** ([games/sfa/src](../sfa/PROGRESS.md)): the two programs are one, with its code moved. They name their
  places as `At(0x...)`, and `family.h` here says where each is. Work RAM is the same, variable for variable, but for the sound queue (FF261A, two words
  a request); so are the tables from 180000 on (the colours, the animations' frames).

## What differs from Alpha's program

- Not used from Alpha's sources: the computer player's rewrites (this program's own code runs), One frame less (this board has one bank of objects), and the
  extras made for Alpha (extras.cpp: this program has them itself).
- The character choice is there twice: at 015E3C, and at 017016 for the hidden mode, with the routes after it. Both have Alpha's hooks.
- The hit's routine tests one more byte before the health goes down (Tokoton's), so 00FA2A is 00E238 here.
- The fighters' shadows are tiles B7A0 to B7CC.

## What the cartridge adds (src/changer.cpp)

- **The hidden mode**: `FF81CD`, set at 000F6E when down and buttons 1 and 3 of pad 2 are held as the power comes on.
- **Tokoton**: `FFAE55`, set as a game begins (0037C6) when the option screen's number of rounds is "??????". The clock (0041DC) and the health (00E208,
  01FDEE) stay, and 00539E fills the gauges.
- **The computer's partner**: `FFAE50`, set as a game begins with the light punch held. 003A08 makes the dramatic battle of it if the one player is Ryu or
  Ken in the punch's colours. The medium punch sets `FFAE52`: in the hidden mode, the route is asked for (017816).
- **The dramatic battle for two** asks only that both have done the code (`+66` of each below 0): 0039F4 does not look at who they are. (Alpha's, 0043AC,
  asks for Ryu and Ken.)
- **The routes**: the tables at 006A06, 64 bytes a character: eight lists of eight opponents. Which list: `FFAE21`; a hidden route takes the list of
  a character in `FFAE54` instead (`FFAE4F` set). 006874 reads them.

## Checks

Made on Windows, with `movies/ladder.txt` (Chun-Li's eight fights to her ending and the staff, with no damage and one-hit knockouts: 21,500 frames) and
`movies/versus.txt` (two players at random: 20,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 100 million of the 68000's blocks and 33 million of the Z80's.
- `check-rewrites` (`check_rewrites.sh`): the camera and the picture's edges, call by call over both movies and two made-up fights: none differs.
- `check-widescreen`: all thirteen stages at both ends; with invisible walls the memory is the board's along the ladder.
- `check-release` over 50,000 frames.
- `check-rollback` (the ball battle's too), `check-rewind`, `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000
  frames, and the match replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the second movie, on the interpreter); a save state loaded in a program
  started afresh, and the title skipped or not: the same frames.
- Ryu's and Chun-Li's whole ladders, each to its ending.
- The USA and Brazil sets: `check.sh` over the ladder (21,500 frames), `check-rollback` (6,000), `check-online` with Japan hosting the USA and
  Brazil hosting Japan; four ladders on each to the ending, in English and in Portuguese.
- Looked at: each of the cartridge's extras, training with its hit boxes, survival, endless battle, ring out, the ball battle, the stage and model
  viewers, attract mode, the hidden characters; and each of the six buttons of both pads, by the punch or kick the game reads.

## Not checked by a person

The game played from start to end by hand, the sound by ear, the launcher's pages for it, online play between two houses, and macOS and Linux.
