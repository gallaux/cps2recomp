#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Check a patched set's translated code (tools/recomp_patched.py) against the interpreter run the same way, block by block:
# every frame's state (--hash-log) must be the same. Run from the repository, with the game built:
#   tools/check_patched.sh GAME SET
# JOBS: copies at once (4). EXTRA: a file of more runs, a line each: NAME|the port's arguments (a settings memory named
# there is copied, and never written to).
set -e
game=$1 set=$2
[ -n "$set" ] || { echo "usage: tools/check_patched.sh GAME SET" >&2; exit 2; }
work=work/$game/patched/$set
own=$(python3 tools/gamecfg.py rom_set "$game")
rom=$(ls "$work"/rom/*.zip | grep -v "/$own.zip$" | head -1)
out=$work/check; rm -rf "$out"; mkdir -p "$out"
ladder=$(python3 tools/gamecfg.py explore_ladder_features "$game")
[ -n "$ladder" ] || ladder=$(python3 tools/gamecfg.py explore_features "$game")
movies=games/$game/movies
{
    echo "attract|--frames 8000"
    echo "testmenu|--frames 5000 --test-switch 600:5000 --auto 3:700"
    [ ! -f "$movies/versus.txt" ] || echo "versus|--frames 8000 --movie $movies/versus.txt --features free_play"
    [ ! -f "$movies/ladder.txt" ] || echo "ladder|--frames 15000 --movie $movies/ladder.txt --features $ladder"
    echo "two|--frames 10000 --auto 78:400 --features free_play"
    echo "one|--frames 15000 --auto 53:400:1 --features $ladder"
    [ -z "${EXTRA:-}" ] || cat "$EXTRA"
} > "$out/runs.txt"
cat > "$out/one.sh" <<'EOF'
line=$1; name=${line%%|*}; args=${line#*|}
from=$(echo "$args" | sed -n 's/.*--eeprom \([^ ]*\).*/\1/p'); args=$(echo "$args" | sed 's/--eeprom [^ ]*//')
for cpu in native blocks; do
    own=$OUT/$name.$cpu
    [ -z "$from" ] || cp "$from" "$own.eeprom"
    # shellcheck disable=SC2086 (the arguments are words)
    "build/$GAME/$GAME" --rom "$ROM" --eeprom "$own.eeprom" --settings "$own.ini" --headless --cpu $cpu --sound z80 --hash-log "$own.txt" $args \
        > "$own.log" 2>&1 || { echo "FAILED: $name ($cpu)"; tail -3 "$own.log"; exit 1; }
done
if cmp -s "$OUT/$name.native.txt" "$OUT/$name.blocks.txt"; then
    echo "same: $name, $(wc -l < "$OUT/$name.native.txt" | tr -d ' ') frames"
else
    echo "DIFFERENT: $name, from frame $(diff "$OUT/$name.native.txt" "$OUT/$name.blocks.txt" | sed -n 's/^< \([0-9]*\) .*/\1/p' | head -1)"; exit 1
fi
EOF
tr '\n' '\0' < "$out/runs.txt" | GAME=$game ROM=$rom OUT=$out xargs -0 -n 1 -P "${JOBS:-4}" sh "$out/one.sh"
