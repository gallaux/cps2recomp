#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Plays a patched set (games/GAME/patched/SET.cfg) many ways and says how much of it the interpreter ran, on both CPUs; with
# `record`, adds the places reached that have no translation to games/GAME/patched/SET.entries.txt (and .z80), for the
# next `make`. From the repository's top, after `make GAME=GAME` with the set's files there (work/GAME/patched/SET).
#
#   explore_patched.sh GAME SET [record]     JOBS=N runs at once (4); EXTRA=FILE more runs, a line each: NAME|port arguments
set -eu
game=${1:?which game}; set=${2:?which patched set}; mode=${3:-measure}
work=work/$game/patched/$set
own=$(python3 tools/gamecfg.py rom_set "$game")
rom=$(ls "$work"/rom/*.zip | grep -v "/$own.zip$" | head -1)
[ -f "$work/program.bin" ] || { echo "no $work: build the game with the set's files there first" >&2; exit 1; }
out=$work/explore; rm -rf "$out"; mkdir -p "$out"
ladder=$(python3 tools/gamecfg.py explore_ladder_features "$game")
[ -n "$ladder" ] || ladder=$(python3 tools/gamecfg.py explore_features "$game")
movies=games/$game/movies
{
    echo "attract|--frames 15000"
    echo "testmenu|--frames 12000 --test-switch 600:12000 --auto 3:700"
    echo "testexit|--frames 12000 --test-switch 600:900 --auto 9:200"
    [ ! -f "$movies/versus.txt" ] || echo "versus|--frames 12000 --movie $movies/versus.txt --features free_play"
    [ ! -f "$movies/ladder.txt" ] || echo "ladder|--frames 40000 --movie $movies/ladder.txt --features $ladder"
    [ ! -f "$movies/coop.txt" ] || echo "coop|--frames 6200 --movie $movies/coop.txt --features $ladder"
    for seed in 5 11 23; do echo "two$seed|--frames 15000 --auto $seed:400 --features free_play"; done
    for seed in 31 47; do echo "one$seed|--frames 40000 --auto $seed:400:1 --features $ladder"; done
    [ -z "${EXTRA:-}" ] || cat "$EXTRA"
} > "$out/runs.txt"
cat > "$out/one.sh" <<'EOF'
line=$1; name=${line%%|*}; args=${line#*|}
# (a settings memory the line names is where the run starts from: a copy, as the run writes to it)
from=$(echo "$args" | sed -n 's/.*--eeprom \([^ ]*\).*/\1/p')
[ -z "$from" ] || { cp "$from" "$OUT/$name.eeprom"; args=$(echo "$args" | sed 's/--eeprom [^ ]*//'); }
[ "$MODE" != record ] || args="$args --record-entries $OUT/$name.new"
# shellcheck disable=SC2086 (the arguments are words)
"build/$GAME/$GAME" --rom "$ROM" --eeprom "$OUT/$name.eeprom" --settings "$OUT/$name.ini" --headless --cpu native --stats $args \
    > "$OUT/$name.log" 2>&1 || { echo "FAILED: $name"; tail -3 "$OUT/$name.log"; exit 1; }
z80=$(sed -n 's/^sound driver: \([0-9]*\) instructions had no translation.*/\1/p' "$OUT/$name.log")
m68k=$(sed -n 's/^\([0-9]*\) instructions had no translation and ran in the interpreter (about \(.*\) of the run)/\1 (\2)/p' "$OUT/$name.log")
printf '%-10s 68000: %s   Z80: %s\n' "$name" "$m68k" "$z80"
EOF
status=0
tr '\n' '\0' < "$out/runs.txt" | GAME=$game ROM=$rom OUT=$out MODE=$mode xargs -0 -n 1 -P "${JOBS:-4}" sh "$out/one.sh" || status=1
if [ "$mode" = record ]; then
    kept=games/$game/patched/$set.entries.txt
    for end in "" .z80; do
        # (addresses only the patched set's own runs found, and none that the build has)
        tools/merge_entries.sh "$kept$end" $(ls "$out"/*.new"$end" 2>/dev/null || true)
    done
fi
exit $status
