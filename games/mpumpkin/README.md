# Magical Pumpkin Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Magical Pumpkin; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of *Magical Pumpkin: Puroland de Daibouken* (Capcom, 1996, CPS-1 board) for macOS, Linux (Steam Deck included)
and Windows, made by static recompilation. It was a ride for small children, with a handle and three big buttons: Hello Kitty, Keroppi and
Badtz-Maru set out in a pumpkin, and go after the dragon that took the heart away.

> **Early.** Made-up play has gone through dozens of rides, and the code is checked frame by frame against the interpreter, but nobody has
> played it by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**: it came out in Japan alone. It has few words, and pictures say what to do. A ride goes to its end however it is
played.

**No game files are included.** You need your own copy of the game: the arcade ROM set `mpumpkin` (CPS-1, Japan 960712),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom, or by Sanrio, whose characters are in the game.

![The title](../../docs/screenshots/mpumpkin/title.png)

![Through the fairies' village](../../docs/screenshots/mpumpkin/village.png)

## The controls

The stick, held left or right, turns the cabinet's handle. The three buttons are the three friends': **Kitty**, **Keroppi** and
**Badtz-Maru**. A coin begins a ride: with free play, Start does.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches, the
cabinet's handle and the sound chips.

- **One player.**
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none) and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, and a coin button that never "sticks": the board
  stops when one is held for half a second. Every other feature is a switch of its own.
- **A ride begins at**: the friends' meeting, either place on the way, the dragon's coming, its road, or the party.
- **The place on the way**: the fairies' village or the toy town, which the board has by turns.
- **Alternative modes**, at the head of the in-game menu:
  - **Stage viewer**: the village, the toy town and the dragon's road, from end to end.
  - **Model viewer**: the three friends, their pumpkin, the dragon and everybody they meet, at any size, each going through its animations.
  - **Attract mode**: the title on a loop, with its sound on.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#magical-pumpkin)).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and the opening run unseen.
- Your ROM set is only ever read. Settings and save states go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Through the toy town](../../docs/screenshots/mpumpkin/toy-town.png)

![After the dragon](../../docs/screenshots/mpumpkin/dragon.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Play time | **Standard**, 140, 130 or 115 seconds |
| Demo sound | **Each time**, every second time, every fourth time, off |
| Coins | **1** to 4 |

## What you need

- The ROM set `mpumpkin` (*Magical Pumpkin: Puroland de Daibouken*, CPS-1, Japan 960712): `mpumpkin.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/mpumpkin/` (ignored by Git), from the repository's top:

```sh
make GAME=mpumpkin            # twice the first time
make GAME=mpumpkin explore    # finds more of the game's code by made-up play, if you want it
make GAME=mpumpkin run
make GAME=mpumpkin check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
