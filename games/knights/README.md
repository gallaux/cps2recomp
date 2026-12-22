# Knights of the Round Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Knights of the Round; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Knights of the Round* (Capcom, 1991, classic CPS-1 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a beat-'em-up for up to three players, with
online play, a stage to start at, score attack, and stage and model viewers.

> **Early.** Made-up play has gone through all seven stages, the last boss, the ending and the staff, and the code is
> checked frame by frame against the interpreter, but nobody has played it from start to end by hand yet. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `knights` (World 911127), from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Knights of the Round* is a trademark of
Capcom.

![The title](../../docs/screenshots/knights/title.png)

![Stage 1](../../docs/screenshots/knights/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, the
CPS-B-21's multiplier, three players' inputs, the DIP switches, and YM2151 + OKI MSM6295 sound.

- **Three players at once**, each with a keyboard layout or a gamepad of their own, and online: Lancelot, Arthur and
  Perceval, whose armour and weapons change as they go up in level. The buttons are called what the game calls them:
  **Attack** and **Jump** (both together, the knight's great blow).
- **Play options**: free play, straight to the title, and a start at any of the seven stages (at the least level the
  game gives a knight who joins there).
- **Alternative modes**: score attack (one credit, no continue, the best score kept), a stage viewer with every part of
  the seven stages, a model viewer, and attract mode, all of it or only the title, the story, the knights, how to play,
  the demonstrations or the ranking.
- **Model viewer**: Lancelot, Arthur or Perceval by himself, at any size, on any part of a stage or on white or black,
  moved with player 1's controls or going through his actions, at any of his sixteen **levels**: his armour, his weapon
  and their colours change as you change it.
- **Custom soundtrack** ([how](../../docs/SOUNDTRACK.md); its songs are in [SONGS.md](../../docs/SONGS.md)), the
  ranking of fifty kept from one play to the next, and the board's own **DIP switches** on the Board page.
- **Cheats**: infinite health, lives and time, and enemies who fall in one hit.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed, pause and frame advance, rapid fire, run-ahead and the display options every game here has.

![Three knights at stage 4's tournament](../../docs/screenshots/knights/three-players.png)

![The model viewer: Arthur at level 10, large](../../docs/screenshots/knights/model-viewer.png)

## The board's settings

On the Board page, each "As the board is set" unless you choose. A new board has the settings in bold.

| Setting | Choices |
| --- | --- |
| Players | Two on one chute, **three with a chute each**, three on one chute |
| Enemies' attacks (how often) | 1 to 8, **4** |
| Enemies' power | 1 to 8, **4** |
| Lives | 1, **2**, 3, 4 |
| Continue | No, **yes** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `knights` (*Knights of the Round*, World 911127): `knights.zip` or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The USA and Japanese sets
  (`knightsu`, `knightsj`) are other programs to the port, though of the same date, and will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.

## How it was made

[PROGRESS.md](PROGRESS.md) has what is known of the game's program, what was checked and what is left to do.
