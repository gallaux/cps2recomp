#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Muscle Bomber Duo x Ring of Destruction: a new wrestler's frames paired with his template's by their animations, so
# that a move of Duo's is drawn with a move of Ring of Destruction's, its frames in their own order (2026-12-10: frames
# paired one by one, however much moves were weighed (frames.py pair), made idle loops that jumped about and punches
# with the wrong frame at their height).
#
# Each game keeps, in a wrestler's record, the animation he is playing (the address of its script) and the step of it
# he is at; each step draws one frame and holds it for a count:
# - Duo: +12 the animation (long), +16 the step (its offset in the script, 4 a step), +18 the count left, +1C the frame
# - Ring of Destruction: +40 the animation (long), +44 the step (8 a step), +46 the count left, +4C the frame
# (both found from runs of the ports: tools/frames.py's captures, a --trace of the records and an --object-log).
#
#   anims.py extract duo|rod RAM OBJ LOW-HIGH OUT.json [--from F]
#       A capture's animations: for each wrestler, each animation's steps in order, each step's frame (frames.py's key:
#       its tiles and layout, either way round), how long it is held, and how the wrestler moves on it (across, up).
#   anims.py align DUO_ANIMS... --rod ROD_ANIMS --duo-lib DUO.json --rod-lib ROD.json WRESTLER ROD_WRESTLER
#                  DUO_GRAPHICS ROD_GRAPHICS OUT.txt [--keep PAIRS.txt]
#       Each of the template's animations given the new wrestler's that it is most like, step by step in order (its
#       frames' likeness: in shape, either way round and moved a little, and in how far they reach back, forward and up;
#       how he moves on them), Ring of Destruction's
#       steps held or skipped where the two have different numbers of them; then each of Duo's frames the Ring of
#       Destruction frame it was put with most (by how often it is drawn). A pairs file as frames.py pair writes
#       (frames/<name>.txt): reviewed pairs kept, and frames in no animation seen keep --keep's pair.
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import frames as F  # noqa: E402

LAYOUT = {
    'duo': dict(anim=0x12, step=0x16, x=0x26, h=0x2A, who=0x03),
    'rod': dict(anim=0x40, step=0x44, x=0x10, h=0x14, who=0x31),
}


def extract(args):
    G, L = F.GAMES[args.game], LAYOUT[args.game]
    low, high = (int(v, 16) for v in args.range.split('-'))
    c = F.Capture(args.ram, args.obj, G['cps1'], (low, high))

    def rd(f, a, n):
        o = c.at(f, a)
        v = int.from_bytes(c.ram[o:o + n], 'big')
        return v - (1 << (8 * n)) if n == 2 and v & 0x8000 else v

    keys = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
    held = collections.defaultdict(lambda: collections.defaultdict(list))
    move = collections.defaultdict(lambda: collections.defaultdict(list))
    seen = collections.Counter()
    last = {}
    for f in range(max(args.first, 2), c.frames):
        g = f - 1  # (the list drawn was made from the state a frame before)
        entries = c.entries(f)
        for record, palette in G['records']:
            who = rd(g, record + L['who'], 1)
            mine = [e for e in entries if e[3] & 0x1F == palette and e[2] != 0]
            if mine:
                mx = sorted(e[0] for e in mine)[len(mine) // 2]
                my = sorted(e[1] for e in mine)[len(mine) // 2]
                mine = [e for e in mine if abs(F.wrapped(e[0] - mx, G['wrap'])) < 144 and abs(F.wrapped(e[1] - my, G['wrap'])) < 160]
            if not mine or who >= 14:
                last.pop(record, None)
                continue
            anim, step = rd(g, record + L['anim'], 4), rd(g, record + L['step'], 2) & 0xFFFF
            pieces = [(F.wrapped(e[0], G['wrap']), F.wrapped(e[1], G['wrap']), e[2], e[3] & ~0x1F) for e in mine]
            ident = (who, anim)
            keys[ident][step][F.key(pieces)] += 1
            seen[ident] += 1
            x, h = rd(g, record + L['x'], 2), rd(g, record + L['h'], 2)
            b = last.get(record)
            since = f
            if b and b['f'] == f - 1 and b['ident'] == ident:
                move[ident][step].append((x - b['x'], h - b['h']))
                if b['step'] != step:
                    held[ident][b['step']].append(f - b['since'])
                else:
                    since = b['since']
            last[record] = dict(f=f, ident=ident, step=step, x=x, h=h, since=since)
    out = {}
    for (who, anim), steps in keys.items():
        if seen[(who, anim)] < 4:
            continue
        a = out.setdefault(str(who), {}).setdefault('%06X' % anim, {'seen': seen[(who, anim)], 'steps': {}})
        for step, cnt in sorted(steps.items()):
            mv, hd = move[(who, anim)][step], sorted(held[(who, anim)][step])
            a['steps'][str(step)] = {'keys': dict(cnt), 'held': hd[len(hd) // 2] if hd else None,
                                     'dx': sum(abs(d[0]) for d in mv) / len(mv) if mv else 0.0,
                                     'dh': sum(d[1] for d in mv) / len(mv) if mv else 0.0}
    json.dump(out, open(args.out, 'w'))
    for who, anims in sorted(out.items(), key=lambda kv: int(kv[0])):
        print(f'wrestler {who}: {len(anims)} animations, {sum(len(a["steps"]) for a in anims.values())} steps')


def load_anims(paths, who):
    """The animations of one wrestler from several extracts, their counts added up: anim -> [(step, Counter(key), dx,
    dh)] in the script's order."""
    steps = collections.defaultdict(lambda: collections.defaultdict(lambda: [collections.Counter(), 0.0, 0.0, 0]))
    for path in paths:
        for anim, a in json.load(open(path)).get(str(who), {}).items():
            for step, s in a['steps'].items():
                e = steps[anim][int(step)]
                n = sum(s['keys'].values())
                e[0].update(s['keys'])
                e[1] += s['dx'] * n
                e[2] += s['dh'] * n
                e[3] += n
    return {anim: [(st, e[0], e[1] / max(e[3], 1), e[2] / max(e[3], 1)) for st, e in sorted(ss.items())]
            for anim, ss in steps.items()}


def align(args):
    import numpy as np
    duo_anims = load_anims(args.duo_anims, args.wrestler)
    rod_anims = load_anims([args.rod], args.rod_wrestler)
    duo_lib = {F.key(fr['pieces']): fr for fr in json.load(open(args.duo_lib))['wrestlers'].get(str(args.wrestler), [])}
    rod_lib = {F.key(fr['pieces']): fr for fr in json.load(open(args.rod_lib))['wrestlers'].get(str(args.rod_wrestler), [])}
    # (a step's frame: the one drawn most on it that the library has)
    def frame_of(counter, lib):
        for k, _ in counter.most_common():
            if k in lib:
                return k
        return None
    duo_steps = {a: [(st, frame_of(c, duo_lib), dx, dh, sum(c.values())) for st, c, dx, dh in ss] for a, ss in duo_anims.items()}
    rod_steps = {a: [(st, frame_of(c, rod_lib), dx, dh, sum(c.values())) for st, c, dx, dh in ss] for a, ss in rod_anims.items()}
    duo_steps = {a: [s for s in ss if s[1]] for a, ss in duo_steps.items()}
    rod_steps = {a: [s for s in ss if s[1]] for a, ss in rod_steps.items() if any(s[1] for s in ss)}
    rod_steps = {a: ss for a, ss in rod_steps.items() if ss}
    dkeys = sorted({s[1] for ss in duo_steps.values() for s in ss})
    rkeys = sorted({s[1] for ss in rod_steps.values() for s in ss})
    di, ri = {k: n for n, k in enumerate(dkeys)}, {k: n for n, k in enumerate(rkeys)}
    dm, rm = F.Masks(args.duo_graphics), F.Masks(args.rod_graphics)
    rmask = {m: np.stack([rm.mask(rod_lib[k]['pieces'], m) for k in rkeys]).reshape(len(rkeys), -1).astype(np.float32)
             for m in (False, True)}
    rarea = rmask[False].sum(axis=1)
    s = F.Masks.SCALE
    # Likeness of each Duo frame with each Ring of Destruction frame (its best place and way round): iou, mirror, dx, dy
    # (and how far each reaches, in the mask's cells from its anchor: back, front, up; a punch's arm is little of its
    # shape but most of what it looks like)
    def reach(m):
        cols, rows = np.nonzero(m.any(axis=0))[0], np.nonzero(m.any(axis=1))[0]
        if not len(cols):
            return np.zeros(3, dtype=np.float32)
        return np.array([cols[0], cols[-1], rows[0]], dtype=np.float32)
    rreach = {m: np.stack([reach(rm.mask(rod_lib[k]['pieces'], m)) for k in rkeys]) for m in (False, True)}
    like = np.zeros((len(dkeys), len(rkeys)), dtype=np.float32)
    how = {}
    for a, k in enumerate(dkeys):
        base = dm.mask(duo_lib[k]['pieces'])
        dreach = reach(base)
        best = np.full(len(rkeys), -1.0, dtype=np.float32)
        arg = [None] * len(rkeys)
        for mirror in (False, True):
            across = np.abs(rreach[mirror][:, 0] - dreach[0]) + np.abs(rreach[mirror][:, 1] - dreach[1])
            reached = (args.reach * (1 - np.minimum(1, across / 12.0)) +
                       args.height * (1 - np.minimum(1, np.abs(rreach[mirror][:, 2] - dreach[2]) / 8.0)))
            top = np.full(len(rkeys), -1.0, dtype=np.float32)
            where = [None] * len(rkeys)
            for sx in range(-2, 3):
                for sy in range(-1, 2):
                    shifted = np.roll(np.roll(base, sy, axis=0), sx, axis=1).reshape(-1).astype(np.float32)
                    area = shifted.sum()
                    inter = rmask[mirror] @ shifted
                    iou = inter / np.maximum(rarea + area - inter, 1)
                    better = iou > top
                    top = np.where(better, iou, top)
                    for i in np.nonzero(better)[0]:
                        where[i] = (sx * s, sy * s)
            score = (1 - args.reach - args.height) * top + reached
            better = score > best
            best = np.where(better, score, best)
            for i in np.nonzero(better)[0]:
                arg[i] = (mirror,) + where[i]
        like[a] = best
        for i in range(len(rkeys)):
            how[(a, i)] = arg[i]

    def step_score(d, r):
        """A Duo step against a Ring of Destruction step: their frames' likeness less how differently he moves."""
        moved = 0.15 * min(1.0, abs(d[2] - r[2]) / 3.0) + 0.15 * min(1.0, abs(d[3] - r[3]) / 4.0)
        return float(like[di[d[1]], ri[r[1]]]) - moved
    stay, skip, loose = args.stay, args.skip, args.loose

    def fit(ds, rs):
        """Duo's steps put in order on Ring of Destruction's: each to one of them, the next to the same (held), the next
        or the one after (one skipped); from near its start, to near its end. (score a step, the steps' places)"""
        n, m = len(ds), len(rs)
        sc = [[step_score(d, r) for r in rs] for d in ds]
        dp = [[-1e9] * m for _ in range(n)]
        back = [[0] * m for _ in range(n)]
        for j in range(m):
            dp[0][j] = sc[0][j] - loose * j
        for i in range(1, n):
            for j in range(m):
                for prev, cost in ((j, stay), (j - 1, 0.0), (j - 2, skip)):
                    if prev >= 0 and dp[i - 1][prev] - cost + sc[i][j] > dp[i][j]:
                        dp[i][j], back[i][j] = dp[i - 1][prev] - cost + sc[i][j], prev
        end = max(range(m), key=lambda j: dp[n - 1][j] - loose * (m - 1 - j))
        total = dp[n - 1][end] - loose * (m - 1 - end)
        places = [0] * n
        places[-1] = end
        for i in range(n - 1, 0, -1):
            places[i - 1] = back[i][places[i]]
        return total / n, places
    votes = collections.defaultdict(collections.Counter)
    report = []
    for anim, ds in duo_steps.items():
        if not ds:
            continue
        best = None
        for ranim, rs in rod_steps.items():
            score, places = fit(ds, rs)
            if best is None or score > best[0]:
                best = (score, ranim, places)
        score, ranim, places = best
        rs = rod_steps[ranim]
        weight = sum(d[4] for d in ds)
        report.append((weight, anim, ranim, score, len(ds), len(rs)))
        for d, j in zip(ds, places):
            votes[d[1]][rs[j][1]] += d[4] * max(score, 0.05)
    report.sort(reverse=True)
    for weight, anim, ranim, score, n, m in report[:25]:
        print(f'  duo animation {anim} ({n} steps, drawn {weight}) -> rod {ranim} ({m} steps): {score:.2f}')
    # The pairs file, as frames.py pair writes it
    keep = {}
    if args.keep and os.path.exists(args.keep):
        for line in open(args.keep):
            if line.startswith('duo '):
                keep[line.split()[1]] = line.rstrip('\n')
    looked = F.reviewed(args.keep) if args.keep and os.path.exists(args.keep) else {}
    lines = [f'# Muscle Bomber Duo x Ring of Destruction: Ring of Destruction\'s wrestler {args.rod_wrestler} on Duo\'s wrestler '
             f'{args.wrestler}\'s frames (games/mbombrd_rod/tools/anims.py align: by their animations)',
             '# duo KEY  ->  rod KEY [mirror] [dx DX] [dy DY]   (guessed: SCORE; others: KEY SCORE ...)', '']
    named = {}
    duo_named = {}
    aligned = 0
    for k in dkeys:
        if k in looked:
            continue
        r, _ = votes[k].most_common(1)[0]
        a, i = di[k], ri[r]
        mirror, dx, dy = how[(a, i)]
        others = [o for o, _ in votes[k].most_common(4)[1:]]
        lines.append(f'duo {k}  ->  rod {r}' + (' mirror' if mirror else '') + (f' dx {-dx}' if dx else '') +
                     (f' dy {-dy}' if dy else '') + f'   # guessed: {like[a, i]:.2f}; others: ' +
                     ' '.join(f'{o} {like[a, ri[o]]:.2f}' for o in others) + f'; duo x{duo_lib[k]["count"]}, aligned')
        named[r] = rod_lib[r]['pieces']
        duo_named[k] = duo_lib[k]['pieces']
        aligned += 1
    # (reviewed pairs, and frames in no animation seen, as they were)
    old_rod, old_duo = {}, {}
    if args.keep and os.path.exists(args.keep):
        _, old_rod, old_duo = F.read_pairs(args.keep)
    kept = 0
    for k, line in keep.items():
        if k in looked or k not in di:
            lines.append(looked.get(k, line))
            rk = line.split()[4]
            if rk in old_rod:
                named.setdefault(rk, old_rod[rk])
            if k in old_duo:
                duo_named.setdefault(k, old_duo[k])
            kept += 1
    print(f'{args.out}: {aligned} frames aligned by animation, {kept} kept ({len(looked)} reviewed)')
    lines += ['', '# Ring of Destruction\'s frames named above: rod KEY, then each piece x,y,tile,attributes (hex) from the anchor']
    for k in sorted(named):
        lines.append(f'frame {k} ' + ' '.join(f'{x},{y},{t:X},{a:X}' for x, y, t, a in named[k]))
    lines += ['', '# Duo\'s frames named above: duo KEY, then each piece the same way (where it is from the anchor)']
    for k in sorted(duo_named):
        lines.append(f'duoframe {k} ' + ' '.join(f'{x},{y},{t:X},{a:X}' for x, y, t, a in duo_named[k]))
    with open(args.out, 'w', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest='command', required=True)
    e = sub.add_parser('extract')
    e.add_argument('game', choices=sorted(LAYOUT))
    e.add_argument('ram')
    e.add_argument('obj')
    e.add_argument('range')
    e.add_argument('out')
    e.add_argument('--from', dest='first', type=int, default=0)
    a = sub.add_parser('align')
    a.add_argument('duo_anims', nargs='+')
    a.add_argument('--rod', required=True)
    a.add_argument('--duo-lib', required=True)
    a.add_argument('--rod-lib', required=True)
    a.add_argument('--wrestler', type=int, required=True)
    a.add_argument('--rod-wrestler', type=int, required=True)
    a.add_argument('--duo-graphics', required=True)
    a.add_argument('--rod-graphics', required=True)
    a.add_argument('--out', required=True)
    a.add_argument('--keep')
    a.add_argument('--stay', type=float, default=0.08, help='what holding a Ring of Destruction step for two of Duo\'s costs')
    a.add_argument('--skip', type=float, default=0.06, help='what skipping one of its steps costs')
    a.add_argument('--loose', type=float, default=0.04, help='what each of its steps left out at either end costs')
    a.add_argument('--reach', type=float, default=0.35, help='how much the frames\' reach across weighs (against their shapes)')
    a.add_argument('--height', type=float, default=0.15, help='how much their tops weigh')
    args = p.parse_args()
    {'extract': extract, 'align': align}[args.command](args)


if __name__ == '__main__':
    main()
