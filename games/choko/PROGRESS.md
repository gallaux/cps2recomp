# Janpai Puzzle Choukou: progress

## How it is made

- **The ROM set**: `choko` (CPS-2, Japan 010820), the only one there is. A horizontal picture, one stick and three buttons, one player. QSound
  driver 1.80 (translated, not rewritten).
- **The chips**: the graphics are on two SIMMs of four chips, in the order d, c, b, a. The two chips of samples are a byte wide each and take turns
  (`samples = a+b`).
- **Not in the port**: the game's words are in Japanese, and are left so. There are no figures that move, so it has no model viewer; the pictures
  behind the tiles have no viewer either: those of Gal mode are for adults. With one player, there is nothing to play online.

## What is known of the game (src/choko.h has the names)

`A5` is `FF8000` everywhere.

- **Settings**: a record kept twice in the settings memory (at 0 and 30), which 000400 reads and 00044E puts in the game's variables: the coin mode
  (12: free play), continue, the demo's sound, the difficulty (0 to 7) and Gal mode.
- **The show** (00236E a frame of it): the part is the word at `FF8000`: 0 the maker's name, the story and the title, 4 the title, 8 how to play,
  C the demonstration, 10 the ranking; `FF8004` is the step. `FF811D` is not 0 while the show is on.
- **A game** (`FF811D` 0): the same two words: 0 training or battle, 4 the lesson, 8 a chapter, C continue, 10 the game over and the name's entry,
  18 the staff. In 8, step 0 is the choice of a companion or a chapter, 4 the tiles dealt, 6 play, 8 a chapter won, A one lost.
- **The tiles**: objects of 90 bytes, in two lists (one a side, their firsts at `FF5A04`): `+0` and `+4` the place in the picture, `+68` and `+6A` the
  place on the board, `+6D` the kind (3F: the frame), `+6E` chosen or under the pointer, `+6F` gone, `+72` the next. Some kinds change face as the
  chapter goes, all in step, but not a tile under the pointer. The board itself is two maps of 64 by 16 bytes from `FF5204`.
- **Joining two**: 033DF8 asks whether a line with two corners at most joins A1 and A2 (`+83` of the pointer: yes); 033B9C is the same with the line's
  corners kept, for the two the player has chosen. The tiles that can go now are listed at `FF5DB8`, how many of them at `FF5DB6`.
- **The sides** come nearer by 0337A0, faster as fewer tiles are left (033DDA). In some chapters they begin past the picture's edges.
- **How a chapter ends**: `FF51F6`: 10 won, 80 the sides meet, C0 no pair can go.
- **The clock** is the word at `FF63E8`, **the help** left at `FF63C4`, the score `FF80F4` (BCD).
- **The ranking**: five entries of ten bytes from `FF501E`.
- **Sound**: 001596 plays the song in D1. The songs' table is at 9006 of the sound ROM; 05, 06, 0C, 0D, 11 and 12 were not heard in play.

## What the port adds

Straight to the title, the first chapter, the cheats, the Board page, the ranking kept, the music's names, and the toolkit's `beat/`: score attack and
attract mode by its parts. The cheats are for the chapters alone: the lesson before the first shows each rule at work and waits for it. The sides
stand still only once every tile is in the picture, or some could never be reached.

## Checks

Made on Windows, with `movies/ladder.txt` (the battle's eight chapters to the staff and the ranking, with free play and the cheats of a sure win, then
the show: 40,500 frames) and `movies/versus.txt` (the training, with free play alone: 20,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 266 million of the 68000's blocks and 141 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames, and the match
  replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the second movie, on the interpreter); a save state loaded in a program
  started afresh, and the title skipped or not: the same frames.
- The training's and the battle's whole games, each with Gal mode on and off, to their endings.
- Looked at (Gal mode off): every part of the show by itself, score attack's start, the tiles outlined, a game begun at the last chapter, the test
  menu's pages.

## Not checked by a person

The game played from start to end by hand, the sound by ear, the launcher's pages for it, and macOS and Linux.
