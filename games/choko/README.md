# Janpai Puzzle Choukou Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Janpai Puzzle Choukou; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Janpai Puzzle Choukou* (Mitchell, distributed by Capcom, 2001, CPS-2 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a puzzle of mahjong tiles, for one player. Two tiles alike go when a
line with two corners at most joins them; the tiles are in two halves that close in on one another, and a chapter is lost when they
meet, when the clock runs out or when no pair is left to take. With free play, score attack and cheats.

> **Early.** Made-up play has finished the training and the battle with the cheats, and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

> **For adults, as its board comes.** The pictures behind the tiles are of the game's heroines, who are undressed in those won. The board's
> own setting for them, *Gal mode*, is on its Board page: off, there are landscapes and warriors in their place.

**The game is in Japanese**: it came out in Japan alone, and there is no translation in it. Its lesson, before the first chapter, shows the
rules at work.

**No game files are included.** You need your own copy of the game: the arcade ROM set `choko` (CPS-2, Japan 010820),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Mitchell. *Janpai Puzzle Choukou* is a trademark of its owner.

![The title](../../docs/screenshots/choko/title.png)

![A chapter, with the tiles that can go outlined](../../docs/screenshots/choko/chapter.png)

## The controls

The stick moves the pointer; **Take** chooses a tile, then the one like it; **Let go** drops the first; **Help** presses the picture's help, which
shows a pair and can be used so many times.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-2's video, its inputs, its settings
memory and its QSound chip.

- **One player**, as the arcade game: there is no second side to take, so nothing to play online.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one credit, no continue and no cheats; the best score is kept.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story and the title, the title, how to play,
    the demonstration or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#janpai-puzzle-choukou)).
- **The ranking** is kept from one play to the next, which the board does not do.
- **Cheats**: no clock, infinite help, the tiles that can go outlined, a pointer that finds them by itself, any pair taken wherever it lies, the
  sides standing still, and one pair enough for a chapter.
- **First chapter** (the Game page): a game begins at the chapter you choose.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, the maker's name and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The choice of training or battle](../../docs/screenshots/choko/modes.png)

## The board's settings

The board's settings, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 to 8: **4** |
| Gal mode | Off, **on** |
| Continue | **Yes**, no |
| Demo sound | Off, **on** |

## What you need

- The ROM set `choko` (*Janpai Puzzle Choukou*, CPS-2, Japan 010820): `choko.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/choko/` (ignored by Git), from the repository's top:

```sh
make GAME=choko            # twice the first time
make GAME=choko explore    # finds more of the game's code by made-up play, if you want it
make GAME=choko run
make GAME=choko check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
