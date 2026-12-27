# Jyangokushi Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Jyangokushi; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Jyangokushi: Haoh no Saihai* (Capcom, 1999, CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: the China of the Three Kingdoms, won a province at a time at
mahjong. One player takes the side of one of four rulers, chooses which province to attack, and plays its general for it, two at a
table. With free play, score attack and cheats.

> **Early.** Made-up play has united China under each of the four rulers with the cheats, and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**: it came out in Japan alone, and there is no translation in it. It is riichi mahjong, for those who know how
to play it: the game doesn't teach it.

**No game files are included.** You need your own copy of the game: the arcade ROM set `jyangoku` (CPS-2, Japan 990527),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Jyangokushi* is a trademark of its owner.

![The title](../../docs/screenshots/jyangoku/title.png)

![The four rulers](../../docs/screenshots/jyangoku/rulers.png)

![A match, with the opponent's tiles shown](../../docs/screenshots/jyangoku/match.png)

## The controls

The stick chooses a tile, a ruler or a province; **Shot 1** puts the tile down and says yes; **Shot 2** opens what the hand allows (a win, riichi,
chii, pon, kan), which the game also offers by itself.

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
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story and the title, the title, the demonstration
    or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#jyangokushi)).
- **The ranking** is kept from one play to the next, which the board does not do.
- **Cheats**: the opponent's tiles shown, no clock, whose side the luck is on (the game itself puts useful tiles first in the wall, more or less
  often), a ready hand dealt, the winning tile drawn next, an opponent that never wins, one win enough for a match, infinite points, and any
  province open to attack.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its notices and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The map](../../docs/screenshots/jyangoku/map.png)

## The board's settings

The board's settings, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 to 5: **3** |
| Clock (how fast a turn's goes) | 1 to 5: **3** |
| Continue | **Yes**, no |
| Demo sound | Off, **on**, low |

## What you need

- The ROM set `jyangoku` (*Jyangokushi: Haoh no Saihai*, CPS-2, Japan 990527): `jyangoku.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/jyangoku/` (ignored by Git), from the repository's top:

```sh
make GAME=jyangoku            # twice the first time
make GAME=jyangoku explore    # finds more of the game's code by made-up play, if you want it
make GAME=jyangoku run
make GAME=jyangoku check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
