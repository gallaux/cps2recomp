#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# What a computer held up, or a connection that comes and goes, costs an online match (docs/ONLINE_TESTING.md): two copies in
# the window's own loop, with SDL's dummy video and sound, at the board's pace. Three matches at once, about 35 seconds. In
# each, both must have the same state hashes, and lose no more time than said here.
#   GAME=<id> [ROM=rom/<id>] tools/check_stalls.sh
set -eu
GAME=${GAME:?which game: GAME=<id>}
ROM=${ROM:-rom/$GAME}
frames=1800
work=$PWD/work/$GAME/check/stalls
rm -rf "$work"
mkdir -p "$work"
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
pids=
trap 'for pid in $pids; do kill "$pid" 2>/dev/null || true; done' EXIT
match() { # NAME PORT MS:JITTER:LOSS [the joining side's arguments]
    local at=$work/$1 port=$2 net=$3 name=host how=--host where=$2
    shift 3
    mkdir -p "$at"
    for name in host join; do
        : > "$at/$name.ini"
        [ "$name" = join ] && { how=--join; where=127.0.0.1:$port; }
        "build/$GAME/$GAME" --rom "$ROM" --frames $frames --mute --net-service off --net-fake "$net" --settings "$at/$name.ini" \
            --eeprom "$at/$name.eeprom" --hash-log "$at/$name.hash" --tick-log "$at/$name.tick" --auto "1${#how}:0:1" "$how" "$where" \
            $([ "$name" = join ] && echo "$@") 2> "$at/$name.err" &
        pids="$pids $!"
        if [ "$name" = host ]; then
            for _ in $(seq 100); do grep -q '^online: Waiting for' "$at/host.err" && break; sleep 0.1; done
        fi
    done
}
port=$((7000 + RANDOM % 900))
match level $port 20:3:0
match uneven $((port + 1)) 110:45:0
match held $((port + 2)) 20:3:0 --net-stall 600:150:120:9
( sleep 75; for pid in $pids; do kill "$pid" 2>/dev/null || true; done ) &
limit=$!
for pid in $pids; do wait "$pid" || true; done
kill $limit 2>/dev/null && wait $limit 2>/dev/null || true
python3 - "$work" $frames <<'PY'
import itertools, pathlib, sys
work, frames = pathlib.Path(sys.argv[1]), int(sys.argv[2])
bad = False
for name, most in (("level", 60), ("uneven", 300), ("held", 800)):
    hashes = []
    for side in ("host", "join"):
        ticks = [line.split() for line in (work / name / f"{side}.tick").read_text().splitlines()]
        ran = [(float(at), int(frame)) for at, frame, did in ticks if did == "1" and int(frame) > 300]
        if not ran or ran[-1][1] < frames - 5:
            print(f"FAILED: {name}, {side}: the match did not get to its end")
            sys.exit(1)
        lost = ran[-1][0] - ran[0][0] - (ran[-1][1] - ran[0][1]) * 1000 / 59.637
        print(f"{name}, {side}: {lost:.0f} ms lost (at most {most})")
        bad |= lost > most
        hashes.append([line for line in (work / name / f"{side}.hash").read_text().splitlines()][:frames - 60])
    if len(hashes[0]) < frames - 60 or hashes[0] != hashes[1]:
        print(f"FAILED: {name}: the two games came apart")
        bad = True
said = (work / "held" / "join.err").read_text().count("held up 1")
if said < 9:
    print(f"FAILED: held: the log has {said} of the 9 times")
    bad = True
print("FAILED" if bad else "ok: neither side loses more time than it must, and the games stay the same")
sys.exit(bad)
PY
