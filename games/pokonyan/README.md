# Pokonyan! Balloon Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Pokonyan! Balloon; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of *Pokonyan! Balloon* (Capcom, 1994, CPS-1 board) for macOS, Linux (Steam Deck included) and Windows, made
by static recompilation. It was a ride for small children, with a picture to steer by: Pokonyan turns into a balloon, takes Miki up, and
flies her over three places of the world, throwing flowers and spinning on the way, until they come home.

> **Early.** Made-up play has gone through dozens of rides, and the code is checked frame by frame against the interpreter, but nobody has
> played it by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**: it came out in Japan alone. There is hardly a word in it but the title. Nothing can go wrong in a ride, and
there is no score: it is for looking at.

**No game files are included.** You need your own copy of the game: the arcade ROM set `pokonyan` (CPS-1, Japan 940322),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom, or by the makers of *Pokonyan!*.

![The title](../../docs/screenshots/pokonyan/title.png)

![Over America](../../docs/screenshots/pokonyan/flight.png)

## The controls

The stick, left and right, in place of the cabinet's handle; **Rolling** spins the balloon, and **Flowers** throws some. A coin begins a
ride: with free play, Start does.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **One player.**
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none) and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play. Every other feature is a switch of its own.
- **The flight's length**: as many places as the board is set to, 6, 12, or for ever.
- **The first, second and third place**: Africa, America, Egypt, the sea, the ice, Europe, or as they come.
- **In the house**: who comes out of it at the end of the ride.
- **Alternative modes**, at the head of the in-game menu:
  - **Stage viewer**: each of the six places from end to end, with nothing in the air.
  - **Model viewer**: the balloon, Pokonyan, Miki, the two boys and what flies and sails by, at any size, each going through its animations.
  - **Attract mode**: the title on a loop, with its sound on.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#pokonyan-balloon)).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and the maker's name run unseen.
- Your ROM set is only ever read. Settings and save states go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Over Europe](../../docs/screenshots/pokonyan/europe.png)

![Everybody comes out of the house](../../docs/screenshots/pokonyan/house.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Places | Two, **three** |
| Demo sound | **Each time**, every second time, every fourth time, off |
| Coins | **1** to 4 |

## What you need

- The ROM set `pokonyan` (*Pokonyan! Balloon*, CPS-1, Japan 940322): `pokonyan.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/pokonyan/` (ignored by Git), from the repository's top:

```sh
make GAME=pokonyan            # twice the first time
make GAME=pokonyan explore    # finds more of the game's code by made-up play, if you want it
make GAME=pokonyan run
make GAME=pokonyan check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
