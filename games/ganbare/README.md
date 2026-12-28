# Ganbare! Marine Kun Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Ganbare! Marine Kun; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of *Ganbare! Marine Kun* (Capcom, 2000, CPS-1 board) for macOS, Linux (Steam Deck included) and Windows, made
by static recompilation. It is a medal game, one of the last made for the board: a little submarine sits at the bottom of the picture,
each medal is a torpedo, and a ship that is sunk gives back as many medals as it says.

> **Early.** Made-up play has gone through hours of it, and the code is checked frame by frame against the interpreter, but nobody has
> played it by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**: it came out in Japan alone. What it says is short, and it shows how it is played.

**No money and no prizes.** A medal here is a number on the screen: nothing is bought, and nothing is won.

**No game files are included.** You need your own copy of the game: the arcade ROM set `ganbare` (CPS-1, Japan 2K0411),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom.

![The title](../../docs/screenshots/ganbare/title.png)

![A ship in the periscope](../../docs/screenshots/ganbare/sea.png)

## The controls

The stick, left and right, is the cabinet's handle: it turns the periscope along the sea. **Fire** sends a torpedo up at the ship in its
sight. **Pay out** has the hopper give back the medals that are left. A coin is a medal, and so is Start with "Medals from Start"; player
2's coin is the 100 yen that gives several.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches, its
memory with a battery and a clock, its medal hopper and its sound chips.

- **One player.**
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none) and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds a medal for each press of Start, and a medal button that never
  "sticks": the board stops when one is held. Every other feature is a switch of its own.
  With "Medals from Start" off, Start is what it is on the board: the switch with which the hopper is emptied.
- **What the board remembers** (the medals it has counted, by which it draws whether a ship can be sunk) is kept from one play to the next, as
  the cabinet's battery does, in `battery.bin` in the game's folder. Its clock is your computer's.
- **Cheats**: infinite torpedoes; every hit sinks.
  The board counts what they win too, and gives back less for a while after: "Clear the memory" (the Board page) has it begin anew.
- **Alternative modes**, at the head of the in-game menu:
  - **Stage viewer**: the sea from end to end, with nothing on it.
  - **Model viewer**: Marine Kun, each ship and the great crocodile, at any size, each going through its animations.
  - **Attract mode**: the title and the game's own play on a loop, with its sound on.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#ganbare-marine-kun)).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and the opening run unseen.
- Your ROM set is only ever read. Settings and save states go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![A big win](../../docs/screenshots/ganbare/win.png)

![The great crocodile](../../docs/screenshots/ganbare/crocodile.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Payout rate | 55% to 90%, in steps of 5: **80%** |
| Medals won | **Kept**, to be played or paid out by the button; or paid out at once |
| Medals for 100 yen | None, 5, 6, 7, 8, **10**, 11, 12 |
| Demo sound | **Each time**, every second time, every third time, off |
| Clear the memory | **Off**; on: the board's memory begins anew when it starts |

## What you need

- The ROM set `ganbare` (*Ganbare! Marine Kun*, CPS-1, Japan 2K0411): `ganbare.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/ganbare/` (ignored by Git), from the repository's top:

```sh
make GAME=ganbare            # twice the first time
make GAME=ganbare explore    # finds more of the game's code by made-up play, if you want it
make GAME=ganbare run
make GAME=ganbare check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
