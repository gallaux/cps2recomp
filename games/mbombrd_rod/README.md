# Muscle Bomber Duo x Ring of Destruction

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Muscle Bomber Duo x Ring of Destruction; the [main page](../../README.md) says how
> to download and play.

The project's own mix of two Capcom wrestling games: *Muscle Bomber Duo: Ultimate Team Battle* (1993, CPS-1) played as it
is, two wrestlers against two with up to four players, with the wrestlers, rings and look of its sequel *Ring of
Destruction: Slammasters II* (1994, CPS-2). Not a game Capcom made: a port of Muscle Bomber Duo whose pictures come from
Ring of Destruction, made by static recompilation for macOS, Linux (Steam Deck included) and Windows.

> **Early.** Matches play, here and online, and every screen of a game is Ring of Destruction's or Duo's own. The new
> wrestlers' frames were paired with their templates' by a tool and not yet all looked over by a person, nor have the
> colours of a wrestler chosen three or four times; nobody has played it through by hand.

**No game files are included.** You need your own copies of both games: the arcade ROM sets `mbombrd` (World 931206) and
`ringdest` (Europe 940902), from boards you own, side by side. This project cannot help you get them.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Muscle Bomber*, *Ring of Destruction* and
*Saturday Night Slam Masters* are trademarks of Capcom.

![The player select](../../docs/screenshots/mbombrd_rod/select.png)

![The versus screen](../../docs/screenshots/mbombrd_rod/versus.png)

![A team match](../../docs/screenshots/mbombrd_rod/play.png)

## What it is

Muscle Bomber Duo's program, translated ahead of time into C++ as in [its own port](../mbombrd/README.md), plays the game:
its moves, its computer players, its teams, up to four players, online. What is drawn is Ring of Destruction's
(Ring of Destruction's set is loaded beside Duo's, its tiles drawn where this game puts them):

- **All fourteen of Ring of Destruction's wrestlers.** Duo's ten in Ring of Destruction's colours (both games draw them
  with the same pictures). Ring of Destruction's own four, Saber, Black Widow, Wraith and Ortega, play the moves of a
  Duo wrestler (Biff's, Gunloc's, Jumbo's, Grater's), drawn with their own frames, with their own build, weight, speed,
  strength and toughness (from Ring of Destruction's), their own colours, portraits and names.
- **Ring of Destruction's rings** and arenas: each match in the ring of the other team's first wrestler. The music is
  Muscle Bomber Duo's own throughout.
  Duo's own rings are an option (Stage page).
- **Ring of Destruction's player select**: its grid of all fourteen, its portraits; **its versus portraits** on Duo's
  versus screen and the match's result; its portraits on the panel's faces.
- **A wrestler chosen more than once** (up to four of the same): Ring of Destruction's colours, then its second colours,
  then two of Duo's own sets, his skin kept.
- **Straight into the ring**: Duo's entrances before a match are left out (an option brings them back).
- From Muscle Bomber Duo's port: free play, straight to the title, cheats, the test menu, online play.

## What it is not yet

- The new wrestlers' frames are paired with their templates' by shape: most are right, some moves show the wrong pose
  (`frames/flagged/` lists the likeliest, for a person to put right). They have no moves of their own yet.
- Ring of Destruction has no pictures of a beaten wrestler: the losers on a match's result are its versus portraits.
- The new wrestlers' lines on the result are Ring of Destruction's; their voices are still their templates'.

How it was made, and what is left, is in [PROGRESS.md](PROGRESS.md) and the plan,
[docs/plans/DUO-RING.md](../../docs/plans/DUO-RING.md).
