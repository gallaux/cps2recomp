# Street Fighter Zero (CPS Changer) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about the CPS Changer's Street Fighter Zero; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of *Street Fighter Zero* for the **CPS Changer** (Capcom, 1995), for macOS, Linux (Steam Deck
included) and Windows, made by static recompilation. The CPS Changer played Capcom's CPS-1 boards at home, and this cartridge was made for
it: [Street Fighter Alpha](../sfa/README.md)'s game on the older board, with modes and options the arcade has not.

It is played with this project's features for Street Fighter Alpha, whose sources it builds: the full **training mode**, the
**alternative modes**, **widescreen**, **custom colours**, the **hidden characters** with no code, and the rest.

> **Early.** Made-up play goes from start to ending and the code is checked frame by frame against the interpreter, but nobody has
> played it by hand from start to end yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the ROM set `sfzch` (CPS Changer, Japan 951020; the USA and Brazil
releases too, [below](#what-you-need)), from a
cartridge you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Street Fighter* is a trademark of
Capcom Co., Ltd.

![The title](../../docs/screenshots/sfzch/title.png)

![The Dramatic Battle with any two characters: Ryu and Sodom against Vega (M. Bison)](../../docs/screenshots/sfzch/dramatic.png)

![Training mode: hit boxes and the frame meter](../../docs/screenshots/sfzch/training.png)

## What this version has that the arcade's has not

Each is asked for on the cartridge by buttons held at the right time; here each is also a switch.

| | On the cartridge | Here |
| --- | --- | --- |
| Dramatic Battle with **any two characters** (the arcade's are Ryu and Ken) | A code of Start and Up at the character choice, by both players | Alternative modes, Dramatic battle |
| Dramatic Battle with **the computer** as your partner, Ryu or Ken | The light punch held as a one-player game begins | Alternative modes, Dramatic battle, one player |
| **The hidden mode** (the title turns red): every fighter on the character choice, more in the option screen | Down and two buttons held on pad 2 at the power on | Game page, Hidden mode |
| **The route**: which opponents to meet, one of eight lists or four hidden ones | In the hidden mode, the medium punch held as a one-player game begins | Game page, Choose the route |
| **Tokoton**: neither the clock nor the health goes down, and the gauges are full | "??????" rounds, in the hidden mode's options | Alternative modes, Tokoton |

What it lacks beside the arcade's: the sound is the CPS-1's (mono, with fewer voices), some frames of animation are left out, and there is no
QSound notice.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What the program
expects of the board (its video, its YM2151 and MSM6295 sound chips, the Changer's two pads) is code written for this project, not
an emulator. The routines widescreen changes are the ones rewritten for Street Fighter Alpha, checked call by call against this game's own.

- **Training mode** (hit boxes, frame data and a frame meter, input display, combo and stun readouts, a dummy that records, replays
  and guards), **survival**, **endless battle**, **ring out**, the **ball battle**, the **stage** and **model viewers**, the **colour editor**
  and **attract mode** by its parts: as [Street Fighter Alpha's](../sfa/README.md#alternative-modes).
- **[Widescreen](../sfa/README.md#widescreen)**, with invisible walls if you want the game played as on the board.
- **Custom colours**: `palettes/<Character>.txt`, or a `sfza20` changed with PalMod.
- **Hidden characters**: hold Start as you choose Ryu for Gouki (Akuma), Sagat for Vega (M. Bison), or Ken for Dan.
- Cheats: no damage (each player), one-hit knockouts, full gauges, infinite time.
- Online play and match replays, save states, rewind, run-ahead, rapid fire, speed and frame advance, as every fighting game here.
- **Custom soundtrack**: your own music in place of the game's ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#street-fighter-zero-cps-changer)).
- **The ranking** is kept from one play to the next, which the cartridge does not do.
- **Pure** plays exactly as the cartridge does. There is no free play: Start is enough. Select is the coin's key or button.
- Not here: One frame less (the game's picture is made another way on this board), and the arcade's test menu.

## The settings

The Board page has the settings of the game's option screen, each "As the board is set" unless chosen: taken as the game starts or is
reset, and the option screen can still change them.

| Setting | Choices |
| --- | --- |
| Difficulty | Easy, **Normal**, Hard 1 to 5, Expert |
| Damage level | Low, **Normal**, High, Maximum |
| Timer speed | Slow, **Normal**, Fast, Fastest |
| Game speed | Normal, Turbo 1, Turbo 2, **Free select** |
| Max round | 1, **3** or 5 rounds |
| Event | **Off**, one match |
| Automatic | Off, **Free select** |

## What you need

- The ROM set `sfzch` (*Street Fighter Zero*, CPS Changer, Japan 951020): `sfzch.zip`, or a folder with the set's files. The launcher
  checks every file by checksum and tells you which is missing or different.
  The Changer's two other releases work too, each as it plays in its region: `sfach` (*Street Fighter Alpha: Warriors' Dreams*, USA 950727, in English) and
  `sfzbch` (*Street Fighter Zero*, Brazil 950727, in Portuguese). With more than one there, the launcher has a Region list of them.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.

## Building from source

With your own ROM set in `rom/sfzch/` (ignored by Git), from the repository's top:

```sh
make GAME=sfzch            # twice the first time
make GAME=sfzch explore    # finds more of the game's code by made-up play, if you want it
make GAME=sfzch run
make GAME=sfzch check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
