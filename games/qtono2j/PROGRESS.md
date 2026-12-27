# Quiz Tonosama no Yabou 2: progress

## How it is made

- **The ROM set**: `qtono2j` (CPS-1, Japan 950123). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( qtono2j )`), and so are the board's
  facts: its 68000 at 12 MHz, the CPS-B's registers, the graphics PAL's banks, the DIP switches. A horizontal picture, Capcom's sound driver
  (translated, not rewritten).
- **Not in the port**: the game's words are in Japanese, and are left so.

## What is known of the game (src/qtono2j.h has the names)

`A5` is `FF8000` everywhere. The program runs up to 16 tasks, and a task gives way to the others with 001102.

- **Settings**: the DIP switches are copied, inverted, to `FF8084` to `FF8086`; the difficulty is `FF8092`.
- **The show or a game**: `FF808E` is 1 in the show. The show's part is `FF8006` (2 the maker, 4 the story, 6 the title, 8 the demonstration,
  A the rankings, C the warlords, then the same again) and its step `FF8008`; 03BE6C goes from part to part.
- **A game's phase** is `FF8000`: 4 the choice of a warlord, 8 the map, C a castle, 10 its questions, 12 to 16 a battle and what is told before it, 18 the staff.
- **The map**: forty provinces, records of 32 bytes from `FF4BF2`: the number, the strength, whose it is now, whose it was, and its colour. The
  neighbours' lists are at 021680, and each warlord's Japan (who holds what as his game begins) by the table at 00F618. Four to six
  provinces, by the warlord, are never fought for. When no other lord is left the ending comes.
- **The players**: records of 100 bytes at `FF8168` and `FF8268`: `+3C` the generals left, `+16` the warlord, `+C4` the score (decimal digits).
- **The questions**: 6,152 in 19 categories (0FB1BA: how many of each); the last, of 14, is the demonstration's. 0077DA draws the category, 00784C the
  part of it, 007956 the question, and a mark is kept for each one asked. The clock is `FFBA38`, stepped at 040DF4.
- **The makers' own aids** (any answer is right, the right one marked, one is enough, no general lost) are in the program, shut off by a
  byte of the release (`FFBA28`). The cheats do what those do.
- **The rankings**: two of five entries, at `FF50FE` and `FF519E`.
- **Sound**: requests go through 003ADA. The songs' table is at 13C4 of the sound ROM, songs 0 to 20.

## What the port adds

Straight to the title, what the questions are about, the provinces at the start, the cheats, the Board page, the music's names, the rankings
kept, side art, and the toolkit's `beat/`: score attack and attract mode by its parts.

There is no model viewer and no stage viewer: the picture is a frame round the questions, and its figures are small and stand still.

## Checks

Made on Windows, with `movies/ladder.txt` (one player from his own province to the ending and the staff, then a second game, with free play,
any answer right and one right answer to win: 97,000 frames) and `movies/versus.txt` (two players at random, no cheats: 20,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 437 million of the 68000's blocks and 619 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames, and the match
  replayed): the same.
- `--video check` over 30,000 frames of the ladder, the two-player movie and 20,000 frames of the show: the native picture is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the two-player movie, on the interpreter); a save state loaded in a
  program started afresh, and the title skipped or not: the same frames.
- The rankings of a session there in the next; score attack's best score kept.
- Looked at: each of the 18 categories' questions, each start with more provinces, two of them played to the ending, every part of the show by
  itself, the right answer's mark, each cheat.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- macOS and Linux.
