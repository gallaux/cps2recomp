#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# A release's checks (docs/RELEASING.md, step 1). For every game (games/*, or GAMES="a b"), with its ROM set in rom/<id>/:
# its build, check, check-blocks and check-online. For the main games (MAIN below), and the games whose own files changed
# since the last release: also check-release over the ladder movie if there is one (40,000 frames; Puzzle Fighter's
# 66,000), check-rewrites and check-widescreen if it has them, and check-rollback. Then the repository's make check.
# FULL=1: all of that for every game, after a change to the translator or the board (machine/, runtime/, tools/recomp*),
# and a few times a year.
# A game's steps one after another (two builds of one game must never run together), JOBS games at once (3: a
# check-rewrites runs several of its own at once too; each game has its build/<id>/ and work/<id>/). Each step's
# output is in build/release-checks/; a line for each step as it ends, and at the end the ones that failed. About
# 40 minutes on a ten-core Mac (one game at a time, 73).
#   tools/release/checks.sh            JOBS=1 tools/release/checks.sh: one game at a time
#
# A step that passed before with the same inputs is skipped (said as "skipped"): the same program, compiled from the
# same files, with the same game folder, tools, found code and ROM set (tools/release/check_key.py), and the same
# step; the passes are kept in ~/.cache/cps2recomp/checks (CHECKS_CACHE), for every tree. ALL=1: FULL=1, and every step run.
# A game that is another version of one that is here (game.cfg's version_of: the Japanese programs) has only what every
# game has, changed or not; FULL=1 runs the rest too.
# A game whose build fails, or whose key cannot be made, runs every step.
# The slowest games start first (each game's last time is kept in ~/.cache/cps2recomp/check-times.txt, CHECK_TIMES;
# a game with none counts as slowest): started in their folders' order, the three Darkstalkers games' hour-long
# widescreen checks ran at the end with nothing beside them, an hour more than the checks need.
#   tools/release/checks.sh --list     only says which games have the long checks
#   FULL=1 tools/release/checks.sh      every step for every game
#   ALL=1 tools/release/checks.sh       ... passed before or not
# DROP_BUILDS=1: each game's build folders are removed as its checks end (about 150 MB a game, 13 GB for all of them, where
# the disk is small); the steps' output and the passes are kept.
#
# Every game's code must have been found first (games/<id>/entries.txt, or work/<id>/'s: make GAME=<id> explore, or
# tools/seed_entries.sh from a tree where it was): a tree without it translates from guesses, and check and
# check-blocks fail for that alone. The checks stop at once if a game has none.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
LOGS=build/release-checks
mkdir -p "$LOGS"

CACHE="${CHECKS_CACHE:-$HOME/.cache/cps2recomp/checks}"
TIMES="${CHECK_TIMES:-$HOME/.cache/cps2recomp/check-times.txt}"
[ "${ALL:-}" != 1 ] || FULL=1
MAIN="vampire_savior nwarr ssf2t hsf2 sfa2 sfa3 mvsc xmvsf puzzle_fighter progear ddsom ffight sf2hf"

# Whether a game has the long checks too: a main one, or its own files changed since the last release (its pages,
# catalog entry and .cfg files aside; the sources it shares with another game, game.cfg's sources, are its own too)
long_checks() { # game
    [ "${FULL:-}" != 1 ] || return 0
    case " $MAIN " in *" $1 "*) return 0 ;; esac
    ! grep -q '^version_of *=' "games/$1/game.cfg" || return 1
    last=$(git describe --tags --abbrev=0 --match 'v*' --exclude '*-*' HEAD^ 2>/dev/null) || return 0 # (not known: all)
    shared=$(sed -n 's/^sources *= *\([a-z0-9_]*\).*/\1/p' "games/$1/game.cfg")
    ! git diff --quiet "$last" -- "games/$1" ${shared:+"games/$shared/src"} ':(exclude)*.md' ':(exclude)*.toml' ':(exclude)*.json' ':(exclude)*.cfg'
}
key=""
step() { # game, step's name, make's arguments
    game=$1 name=$2
    shift 2
    # (the step's own key: the game's inputs, the step and its arguments)
    passed=""
    if [ -n "$key" ]; then
        passed="$CACHE/$(printf '%s %s %s\n' "$key" "$name" "$*" | shasum -a 256 | cut -c1-64)"
        if [ "${ALL:-}" != 1 ] && [ -f "$passed" ]; then
            echo "$game $name: skipped (passed $(cat "$passed") with the same inputs)"
            return
        fi
    fi
    if make GAME="$game" "$@" > "$LOGS/$game.$name.log" 2>&1; then
        echo "$game $name: passed"
        if [ -n "$passed" ]; then
            mkdir -p "$CACHE" && date '+%Y-%m-%d %H:%M' > "$passed"
        fi
    else
        echo "$game $name: FAILED ($LOGS/$game.$name.log)"
        failed=1
    fi
}

# One game's steps (the main part below runs this for each game, JOBS at once): status 1 if one failed
if [ "${1:-}" = --game ]; then
    game=$2 failed=0
    started=$(date +%s)
    # (how long the game's steps took, for the next run's order: only when it ran them, not when it skipped them all)
    trap 'took=$(($(date +%s) - started)); [ "$took" -lt 60 ] || { mkdir -p "$(dirname "$TIMES")" && echo "$game $took" >> "$TIMES"; }
        [ "${DROP_BUILDS:-}" != 1 ] || rm -rf "build/$game" "build/$game-nocode"' EXIT
    if [ ! -d "rom/$game" ]; then
        echo "$game rom: FAILED (no ROM set in rom/$game)"
        exit 1
    fi
    step "$game" build
    # (the build never skipped: its key is made from what it compiled)
    [ "$failed" = 0 ] && key=$(python3 tools/release/check_key.py "$game")
    step "$game" check check
    step "$game" blocks check-blocks
    if ! long_checks "$game"; then
        step "$game" online check-online FRAMES=3000
        exit $failed
    fi
    if [ -f "games/$game/movies/ladder.txt" ]; then
        frames=40000
        [ "$game" = puzzle_fighter ] && frames=66000
        step "$game" release check-release FRAMES=$frames
    fi
    [ -f "games/$game/check_rewrites.sh" ] && step "$game" rewrites check-rewrites
    [ -f "games/$game/check_widescreen.sh" ] && step "$game" widescreen check-widescreen
    step "$game" rollback check-rollback FRAMES=6000
    step "$game" online check-online FRAMES=3000
    exit $failed
fi

if [ "${1:-}" = --list ]; then # (the games that have the long checks)
    for cfg in games/*/game.cfg; do
        game=$(basename "$(dirname "$cfg")")
        long_checks "$game" && echo "$game"
    done
    exit 0
fi

GAMES="${GAMES:-$(cd games && for cfg in */game.cfg; do printf '%s ' "${cfg%/game.cfg}"; done)}"
unexplored=""
for game in $GAMES; do
    [ -d "rom/$game" ] && [ ! -s "work/$game/entries.txt" ] && [ ! -s "games/$game/entries.txt" ] && unexplored="$unexplored $game"
done
if [ -n "$unexplored" ]; then
    echo "error: no code found yet for:$unexplored (work/<id>/entries.txt). For each:" >&2
    echo "  make GAME=<id> explore, or tools/seed_entries.sh <a tree where it was explored>" >&2
    exit 1
fi
# (slowest first: each game's last time, a game with none first of all)
GAMES=$(for game in $GAMES; do
    t=$( [ -f "$TIMES" ] && awk -v g="$game" '$1 == g { t = $2 } END { print t }' "$TIMES")
    printf '%s %s\n' "${t:-999999}" "$game"
done | sort -rn | cut -d' ' -f2)
# (each step's line as it ends, kept for the summary: not in build/, which can be cleaned while a long run goes on)
STEPS=$(mktemp "${TMPDIR:-/tmp}/checks-steps.XXXXXX") || exit 1
trap 'rm -f "$STEPS"' EXIT
printf '%s\n' $GAMES | xargs -P "${JOBS:-3}" -n 1 "$0" --game | tee "$STEPS"
failed=$(sed -n 's/^\([^ ]*\) \([^:]*\): FAILED.*/\1:\2/p' "$STEPS" | tr '\n' ' ')
# (every game ends with its online step: one without its line was cut short, and is no pass)
for game in $GAMES; do
    grep -qE "^$game (online: |rom: FAILED)" "$STEPS" || failed="$failed$game:unfinished "
done
mkdir -p "$LOGS" && cp "$STEPS" "$LOGS/steps.txt"
skipped=$(grep -c ': skipped' "$STEPS")
[ "$skipped" -gt 0 ] && echo "$skipped steps skipped: passed before with the same inputs (ALL=1 runs them)"
if make check > "$LOGS/repository.log" 2>&1; then echo "make check: passed"; else echo "make check: FAILED"; failed="$failed check"; fi
if [ -n "$failed" ]; then
    echo "failed: $failed"
    exit 1
fi
echo "every check passed"
