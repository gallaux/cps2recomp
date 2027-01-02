# A custom soundtrack

Each game can play your own music files in place of the board's music: an arranged soundtrack, say. The sound
effects and voices stay the board's.

1. On a game's page, under Sound, **Choose…** the folder your music files are in (`.ogg`, `.flac`, `.mp3` or
   `.wav`). With none chosen, the game uses the `soundtrack` folder in its own settings folder
   (`~/Library/Application Support/<Game>/` on macOS, `~/.local/share/<Game>/` on Linux and Steam Deck,
   `%APPDATA%\<Game>\` on Windows, `user/<Game>/` beside the launcher in [portable mode](LAUNCHER.md#portable-mode)), which
   it makes. On Android, press **Add music…** there instead: the files you pick are copied into that folder.
2. Start the game. In Enhanced your music plays by itself. In Pure, or after choosing something else, set **Soundtrack** on the
   in-game menu's Sound tab to **My music**.

That is all it takes: **a folder of music plays as a playlist**, in place of all the game's music, one file after
another in their names' order (`2 ...` before `10 ...`), and from the first again after the last. Choose **My music,
shuffled** for a random order.

On Android the folder is `Android/data/io.github.tmcleroy.cps2recomp/files/CPS-2 Recomp/Games/<Game>/soundtrack/`. The
phone's file manager usually can't open it; a computer connected over USB usually can, to take files out again or to edit
`soundtrack.ini`.

If your music drowns out the voices and effects, turn down **Soundtrack volume** on the same Sound tab: it changes only
your own music (or the pack that plays), at once, and each game keeps its own.

**To replace particular songs** instead, name each file after the piece of music it replaces: `ryu.flac`,
`player_select.ogg`, `ken_ending.mp3`. **[Every game's songs](SONGS.md)** lists the names, game by game (Street
Fighter Alpha 2 has 59: each character's theme, each ending, the staff rolls, the title and the screens between
fights). The game also writes that list as `songs.txt` into the folder when it starts with your music chosen, or with nothing chosen yet in Enhanced.
Where a song changes during a fight, the second version has a name of its own: Super Street Fighter II Turbo's
faster tune, once a fighter's health is low, is `ryu_later` beside `ryu`. Once one file is
named for a song, the folder works this way: a song you have no file for plays as the board has it, and other
files are left alone.

For files with other names, loops and loudness, put `soundtrack.ini` in the folder:

```ini
volume = 80                  ; every song, in percent

[ryu]                        ; a song by its name (or its number: [01])
file = 05 Ryu's Theme.flac
loop = 0:12.5 - 2:47.25      ; the part that repeats: start - end (minutes:seconds, or seconds)
volume = 90
```

A song's file repeats whole unless it says otherwise: by `loop` in `soundtrack.ini`, `loop = no` to play it once, or the
loop tags many soundtrack packs have (`LOOPSTART`, with `LOOPEND` or `LOOPLENGTH`, in samples). The music the board
plays once (a fanfare, the versus screen, a game over) is played once. The music keeps the game's time: pausing,
the menu, slow motion, a save state and run-ahead leave it where the game is (a playlist plays on, and waits only
while the game is held). The game plays exactly the same with
or without it.

## CPS+ soundtrack packs

A CPS+ 2.0 pack (`.cpk`, made by the kits at [arcadepatches.com](https://arcadepatches.com/cps-plus-audio/)) is a whole
soundtrack for a game in one file. Put all of yours in the `soundtracks` folder beside the launcher's `launcher.ini`
(`~/Library/Application Support/CPS-2 Recomp/` on macOS, `~/.local/share/CPS-2 Recomp/` on Linux and Steam Deck,
`%APPDATA%\CPS-2 Recomp\` on Windows; a game makes the folder when it starts). Each game finds its own there: a pack says which
games it is for. A game's own `soundtrack` and `soundtracks` folders, beside its `settings.ini`, and your custom soundtrack
folder work too. On Android, use **Add music…** on the game's page.

Start the game. In Enhanced, until you choose for yourself, it plays your own music if you have any, or else its first pack;
in Pure, the board's. The in-game menu's Sound tab has one list, **Soundtrack**: **Original** (the board's music), **My music**,
**My music, shuffled**, and each pack for that game. **Soundtrack volume** is for whichever of yours plays, from 150% down to Off.

What you choose is kept, Original too. A pack chosen and then taken away leaves the game as if nothing were chosen, and plays
again when it is back. A pack that can't be played is named in the help for **Soundtrack**. Packs are off during online play, and
back after it: with a pack chosen, an online match has the board's music. Each game keeps its own choice. A save state doesn't change which soundtrack is chosen.

Settings from before the two lists were one are carried over: a pack you chose stays chosen, your own music stays on or off, and
the volume is that of the one that played.

No music is included, and this project can't help you get any: use files you made from discs you own.
