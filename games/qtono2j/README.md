# Quiz Tonosama no Yabou 2 Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Quiz Tonosama no Yabou 2; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Quiz Tonosama no Yabou 2: Zenkoku-ban* (Capcom, 1995, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one of eight warlords sets out to take the whole of Japan, province by
province, and every castle falls to right answers. With a choice of what the questions are about, a start with much of the country already
taken, score attack, free play and cheats.

> **Early.** Made-up play has gone through whole games to the ending with the cheats, and the code is checked frame by frame
> against the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**, its questions too: it came out in Japan alone, and there is no translation in it. Its questions are of 1994.

**No game files are included.** You need your own copy of the game: the arcade ROM set `qtono2j` (CPS-1, Japan 950123),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom.

![The title](../../docs/screenshots/qtono2j/title.png)

![Japan, and whose each province is](../../docs/screenshots/qtono2j/map.png)

![A question, with the right answer marked](../../docs/screenshots/qtono2j/question.png)

## The controls

Four buttons and no stick, as the arcade's: **Answer 1** to **Answer 4**, from the top. They choose the warlord and the
province to attack, too.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Questions about**: a little of everything, as the game draws them, or one thing alone: television and music, anime, manga, video games,
  English, science and sums, the Japanese language, the hundred poems, history and geography, general knowledge and exams, hobbies, heroes
  and monsters, sports, cars and motorbikes, films, everyday life and fashion, the puzzles of three hints, or the easy ones.
- **Provinces at the start**: a new game begins with 10, 20 or 30 provinces taken, or all but one, the nearest to the warlord's own first.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the start, no continue and no cheats; the best score is kept.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, the title, the demonstration, the
    rankings or the eight warlords.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#quiz-tonosama-no-yabou-2)).
- **The two rankings** are kept from one play to the next, which the board does not do.
- **Cheats**: the right answer marked, any answer is right, no clock, one right answer wins, infinite generals. Most are the makers' own aids,
  which the program has and shuts off.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![A battle](../../docs/screenshots/qtono2j/battle.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 0 (easiest) to 7: **3** |
| Generals (the mistakes a player starts with) | 1 to 5: **3** |
| Continues | Off, **on** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `qtono2j` (*Quiz Tonosama no Yabou 2: Zenkoku-ban*, CPS-1, Japan 950123): `qtono2j.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/qtono2j/` (ignored by Git), from the repository's top:

```sh
make GAME=qtono2j            # twice the first time
make GAME=qtono2j explore    # finds more of the game's code by made-up play, if you want it
make GAME=qtono2j run
make GAME=qtono2j check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
