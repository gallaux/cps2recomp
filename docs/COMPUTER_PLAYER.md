# The computer player

How the CPU opponent decides what to do in the Vampire Savior and Street Fighter Alpha games, and how the port teaches
it to play modes the board never had. This page is the overview; each game's `PROGRESS.md` has its addresses, its
instructions and what was checked.

| Game | How its computer player works | Readable code | Plays the tag style and the ring out itself |
|---|---|---|---|
| Vampire Savior | [the design, in full](../games/vampire_savior/PROGRESS.md#the-computer-player-scripts-2026-10-25-toolsaiscriptspy-prints-them) | [`computer.cpp`](../games/vampire_savior/src/computer.cpp) | [yes](../games/vampire_savior/PROGRESS.md#the-computer-plays-the-tag-style-and-the-ring-out-itself-2026-10-26) |
| Street Fighter Alpha 2 | [what differs from Vampire Savior's](../games/sfa2/PROGRESS.md#the-computer-player-scripts-2026-10-26) | [`computer.cpp`](../games/sfa2/src/computer.cpp) | [yes](../games/sfa2/PROGRESS.md#the-computer-plays-the-tag-style-and-the-ring-out-itself-2026-10-26) |
| Street Fighter Alpha 3 | [what differs from Alpha 2's](../games/sfa3/PROGRESS.md#the-computer-player-scripts-2026-10-26) | [`computer.cpp`](../games/sfa3/src/computer.cpp) | yes (the same section) |
| Street Fighter Alpha | [what differs from Alpha 2's](../games/sfa/PROGRESS.md#the-computer-player-scripts-2026-10-27) | [`computer.cpp`](../games/sfa/src/computer.cpp) | no: tactics for the ring out were tried and made no difference |

The other versions are built from the same sources: Vampire Savior 2 and Vampire Hunter 2 from Vampire Savior's (with a
few differences, named in their `family.h`), Zero 2 and Zero 2 Alpha from Alpha 2's.
Pocket Fighter (Super Gem Fighter) has the same design; its scripts can be printed, but its code is not rewritten.

## The design

The computer player is a small interpreter in the game's program. It runs scripts from the ROM, a set for each
character, in four banks:

| Bank | What it holds | How a script is chosen |
|---|---|---|
| Plans | what to do in general | by the plan the fighter was given |
| Tactics | a short piece of play | at random from 32 slots, by the plan and the tier |
| Reactions | what to do about an attack or a projectile | at random from 32 slots, by the attack, when a chance allows it |
| Answers | what to do in a few set situations | by the game |

- **A script** is a list of instructions: wait, walk, jump, a normal, a special, a super, guard, if/else, go to a
  tactic, and what may break in. Those that move the fighter are looked at every frame until they are over; those that
  decide are done at once.
- **Each bank keeps its place**, so a plan broken off by a reaction goes on where it was.
- **The tests** of an if ask about the fight: the gap between the fighters, the level, a chance, the gauge, health, the
  other in the air, crouching, knocked down or open, an attack coming, a projectile out.
- **Difficulty** comes in two parts. The level (0 to 31) picks from tables of chances and think times: how soon and how
  often it answers. The tier (0, 20h, 40h) picks which 32 tactics it draws from.
- **It does not read the other player's controls** (checked in Vampire Savior's code). It sees an attack on the frame
  it is out, not the button.

### Reading the scripts

`tools/aiscripts.py` prints them as text, from a build's `work/<id>/`. They are the game's data: never put its output in
the repository.

```
tools/aiscripts.py sfa2 --character NAME    one character's scripts
tools/aiscripts.py sfa2 --check             decode everything and say what did not fit
tools/aiscripts.py sfa2 --against FILE      check a run's record of where the interpreter was against them
```

## Playing the port's modes

The game's scripts fight every fight as a fight. They know nothing of the team battle's tag style, nor that in a ring
out only the stage's ends count. There are two ways to teach them:

- **The coach** (`fight/battle.cpp`; [FIGHT.md](FIGHT.md), "The computer's play of the modes") works for a game whose
  computer player is not rewritten. In a ring out it takes the fighter's controls for a moment, which costs the
  fighter its own guard, and in the tag style it says when to tag.
- **The computer itself** (`battle::Description::computerPlaysModes`): the port adds tactics of its own, written in the
  game's own script instructions. The coach stands aside, and the game's reactions and guard still break in.

The second is what Vampire Savior, Alpha 2 and Alpha 3 do, with three tactics each: out of the corner, knock over, and
tag out. In `computer.cpp`:

- `kModeWords` holds the scripts. Their addresses start at `kModeScripts` (80000000h), where the board has nothing, and
  `ScriptWord` reads from one or the other.
- `ModeSituation` says which tactic the fight calls for now, if any.
- `ChooseTactic` takes that one in place of the game's, from four to nine times in ten by the difficulty. A plan's wait
  or walk can also be broken off for it.
- One more instruction asks for a tag, and three more tests ask how near each fighter is to its end and whether a tag is
  wanted. They have numbers no script of the game's uses.

What the toolkit tells the computer (`fight/battle.h`):

| Call | What it gives |
|---|---|
| `ComputerModeOf` | the mode this fighter is in: ring out, tag, or none |
| `ComputerBack` | how far its back, or the other's, is from the end behind it |
| `ComputerTagWanted` | whether its fighter wants to go off |
| `ComputerSkill` | how well it plays, 0 to 1000 |
| `ComputerAsksTag` | asks for a tag, taken once the fighter can |

### Adding a tactic for a new mode

1. Give the mode a value in `ComputerMode`, have `ComputerModeOf` return it, and add a call for each fact the computer
   needs that it cannot see.
2. Write the tactic in `kModeWords`, in that game's own words: a move word and an operation's number differ from game to
   game. Begin with the guard instruction and end with `FF02` (back to the plan). Add its place to `ModeTacticAt`.
3. If a script must ask something new, add a test, and if it must do something new, an instruction. A new instruction
   also needs its length in `Skip` (as does a test's number), which steps over the branches not taken.
4. Return the tactic from `ModeSituation` when the fight calls for it, and name it in the log.
5. Outside the mode nothing may change: `ComputerModeOf` says `kNone`, and the rewrites must still match the game's code
   (`make GAME=<id> check-rewrites`).
6. Measure it. `CPS2RECOMP_BATTLE_CPU=1` has the computer play both sides, and `CPS2RECOMP_BATTLE_LOG` prints each tactic
   taken. Run the same seeds with and without the tactic (`CPS2RECOMP_COACH=0` for neither side), and each side in turn:
   the two sides do not start even.

Measuring matters, as good ideas have failed here. Alpha's ring out tactics gained nothing. In Alpha 3 every way of
tagging tried did worse than not tagging, and the one kept is the one that lost least.

## Not covered

- **Super Turbo and Hyper Street Fighter II**: their `computer.cpp` only lets a fighter be handed to the computer in the
  middle of a round. How their computer player decides is not worked out there.
- **Puzzle Fighter** has a computer player of another kind, also readable:
  [`computer.cpp`](../games/puzzle_fighter/src/computer.cpp) and its [PROGRESS.md](../games/puzzle_fighter/PROGRESS.md).
- What is still not understood of the scripts is listed in Vampire Savior's and Alpha 2's sections, under "Not sure of".
