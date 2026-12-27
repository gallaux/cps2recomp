# Jyangokushi: progress

## How it is made

- **The ROM set**: `jyangoku` (CPS-2, Japan 990527), the only one there is. A horizontal picture, one stick and two buttons, one player. QSound
  driver 1.80 (translated, not rewritten).
- **The chips**: the graphics are on two SIMMs of four chips, in the order d, c, b, a (the test menu's letters and the rulers' colours say so: the
  title looks right with others). The two chips of samples are a byte wide each and take turns: next to one another their bytes are the smooth
  sound, by themselves they are nearly alike.
- **In the toolkit**: `samples = a+b`, for sample chips that take turns.
- **Not in the port**: the game's words are in Japanese, and are left so. There is one table to play at and there are no figures that move, so it
  has no stage viewer and no model viewer. With one player, there is nothing to play online.

## What is known of the game (src/jyangoku.h has the names)

`A5` is `FF8000` everywhere. The program runs up to 16 tasks (records of 20 bytes at `FF025C`): 0012F4 begins one, 001362 lets the others run for so
many frames, 001316 ends one. It could also be played on a mahjong panel, which it asks for at `FF80E9`.

- **Settings**: a record kept twice in the settings memory (at 0 and 30). 001914 puts it in the game's variables as the board starts: the coin mode
  (12: free play), continue, the demo's sound (0 off, 1 on, 2 low), the difficulty and the clock's speed (0 to 4).
- **The show** (003C4A a frame of it): the part is the word at `FF8000`: 8 and C the maker's name, 10 the story and the title, 14 the demonstration,
  18 the ranking, and from 1E on the same again with a shorter 26 (the title without its story); the numbers between are fades. `FF8008` is the
  step.
- **A game** (`FF80A8`): what it is doing is the word at `FF8004`: 2 the choice of a ruler, 4 the map and the matches, 6 continue, 8 the game over, A the
  ending. In 4, `FF8008` is 2 the map, 4 the two generals, 6 a hand, 8 what comes after the match.
- **The players**: records of 800 bytes at `FF8400` (the person) and `FF8C00` (the board's own): `+110` the points and `+124` the score (BCD), `+116` the
  luck, `+200` the hand (four bytes a tile, the first its number), `+240` the hand in order, `+280` the tiles put down, `+B2` what may be done with a
  tile, `+390` the tiles that win.
- **The wall**: 136 bytes at `FFB280`, made by 017E0A from one of sixteen shuffles in the ROM with the suits changed round; `FFB390` is how many have been
  drawn. 01806E draws a tile. Before that, 0180A8 may change it for another of the wall's: for one that goes with the hand, as often as the
  player's luck says (32 bits for each of its 32 steps at 00AD4E), or for one that wins, when `+148` is below 0.
- **A match** ends when a hand costs a player all the points left (005CD8), a drawn hand's penalty of 1500 too.
- **The map**: 36 provinces, records of 16 bytes at `FFC3D0` (`+A` whose, `+D` open to attack); 192 generals, records of 8 bytes at `FFC610`.
- **The ranking**: five entries of 16 bytes from `FFCC40`.
- **Sound**: music is asked for through 0039C2, by a place in the list at 003A24. The songs' table is at 9006 of the sound ROM: thirteen songs, of which 06
  was not heard in play.

## What the port adds

Straight to the title, the cheats, the Board page, the ranking kept, the music's names, and the toolkit's `beat/`: score attack and attract mode by its
parts. The cheats of the draw use what the game has for its own player (0180A8). A ready hand is made of the wall's own tiles, changed round
before they are dealt, so there are never five of one.

## Checks

Made on Windows, with `movies/ladder.txt` (one ruler's whole game to the ending, with free play and the cheats of a sure win: 47,500 frames) and
`movies/versus.txt` (a game at random, no cheats: 20,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 305 million of the 68000's blocks and 160 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames, and the match
  replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the second movie, on the interpreter); a save state loaded in a program
  started afresh, and the title skipped or not: the same frames.
- The other three rulers' whole games, each to its ending.
- Looked at: every part of the show by itself, score attack's start, the opponent's tiles face up, the whole map open, the test menu.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- macOS and Linux.
