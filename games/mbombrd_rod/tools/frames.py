#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Muscle Bomber Duo x Ring of Destruction's frames (docs/plans/DUO-RING.md): each wrestler's frames, as each game draws
# them, gathered from a run of its port, for pairing Duo's with Ring of Destruction's.
#
#   frames.py library duo|rod RAM OBJ OUT.json [--from F] [--ram-range LOW-HIGH]
#       A run's --ram-log (or --trace LOW-HIGH, with --ram-range) and --object-log (port/main.cpp) made into a library: for each wrestler, each frame he was
#       drawn with (the same tiles, laid out the same way: a frame and its mirror are one), its pieces placed from the
#       point on the mat under him (his anchor), in the order they are drawn (back to front), and how often it was seen.
#   frames.py guess DUO.json ROD.json WRESTLER DUO_GRAPHICS ROD_GRAPHICS OUT.txt [--least N] [--rod-wrestler R]
#       Each of Duo's frames of the wrestler paired with Ring of Destruction's frame of wrestler R (the same one unless
#       said) most like it in shape: a pairs file (frames/<name>.txt), each pair still to be looked at by a person.
#       The ten wrestlers both games have need none: Ring of Destruction draws them with Duo's own tiles, the same
#       pictures (src/rod.cpp gives them its colours). It is for its own four, on the Duo wrestler whose moves each takes.
#   frames.py merge OUT.json LIBRARY.json...
#       Libraries of one game made into one (each run's frames counted together, and what follows what).
#   frames.py pair DUO.json ROD.json WRESTLER DUO_GRAPHICS ROD_GRAPHICS OUT.txt [--rod-wrestler R] [--motion M] [--held H]
#       What guess does, for all of the wrestler's frames together: likeness in shape, and that a move of Duo's (its
#       frames as they follow each other in Duo's runs, the libraries' "follows") is drawn with Ring of Destruction frames
#       that follow each other in its own (or are a step or two apart). The pairs files are made with it (2026-12-10:
#       of each two of Duo's frames that follow each other, ~60% now have Ring of Destruction's following too, from ~14%
#       by shape alone; the share flagged by `flag` about the same).
#   frames.py apply CHOICES.txt [--library NAME=ROD_LIBRARY.json ...]
#       The review page's choices (tools/review.py, review.html) put in the pairs files, marked reviewed: pair keeps
#       them when it pairs again, flag no longer doubts them. Then export (and flag) again.
#   frames.py flag PAIRS.txt DUO_GRAPHICS ROD_GRAPHICS OUT.txt [--sheet OUT.png] [--most N]
#       The pairs most likely wrong, for a person to look at first: each pair's two frames as drawn (the Ring of
#       Destruction one mirrored and moved as the pair says) compared, and a pair flagged when they overlap little, when
#       one is much taller or wider, when one lies down and the other stands, or when their feet are far apart. Listed
#       the most drawn first; the sheet shows the first N of them, each the two shapes one over the other (Duo's red,
#       Ring of Destruction's blue, both white). A pair whose Duo frame is only a bit of the wrestler (a fragment: the rest
#       of him drawn otherwise at that moment) is flagged first; --drop-fragments comments those pairs out.
#   frames.py export OUT.inc PAIRS.txt...
#       Pairs files made into the table the game's sources draw from (src/frames.inc, read by src/swap.cpp): a pairs file
#       a new wrestler, in roster.h's order. For each of Duo's frames: its key, which way its pieces face from the key's
#       (canonical: mirrored or not) and where its top left piece is from the anchor, either way; the Ring of
#       Destruction frame paired with it, its pieces from the anchor, and the pair's mirror and offset.
#   frames.py sheet LIBRARY.json WRESTLER GRAPHICS DUMP OUT.png [--most N]
#       (DUMP rod:PROGRAM:W: Ring of Destruction's own colours for its wrestler W, PROGRAM its --dump-program FILE.extra.data)
#       A library's frames of one wrestler drawn side by side, each over a cross at its anchor, with its number: the
#       graphics from --dump-graphics (graphics.bin for Duo, graphics.bin.extra for Ring of Destruction), the colours
#       from a --dump-ram dump of that game (its .regs and .video).
#
# What each game's records say (found from runs of the ports, 2026-12-09):
# - Duo: wrestlers at FF8FFE + n*0x200, drawn with object palette n; +03 the wrestler, +26 across, +2A height, +2E depth
#   into the ring. The camera: FF8D22 across, FF8FF4 down. A piece's place: x = +26 - camera + dx; y = FF8FF4 - depth -
#   height + dy. The list the board takes was made from the state a frame before (the RAM log's, at the vertical blank).
# - Ring of Destruction: wrestlers at FF8000 and FF8400, drawn with object palettes 0 and 2; +31 the wrestler, +10 across,
#   +14 height. The camera: FF72D2 across, FF8814 down. x = +10 - camera + dx; y = -(FF8814) - height + dy (a frame before).
# A frame's place relative to its anchor is the one seen most often (the lag is not always one frame).
import argparse
import collections
import json
import os
import math
import struct
import sys


class Capture:
    def __init__(self, ram_path, obj_path, cps1, ram_range=(0xFF0000, 0xFFFFFF)):
        # (the RAM a --ram-log's, 64 KB a frame, or a --trace LOW-HIGH's: those bytes a frame)
        self.ram = open(ram_path, 'rb').read()
        self.obj = open(obj_path, 'rb').read()
        self.cps1 = cps1
        self.low, self.size = ram_range[0], ram_range[1] - ram_range[0] + 1
        self.frames = min(len(self.obj) // 8204, len(self.ram) // self.size)

    def at(self, f, a):
        o = (a & 0xFFFFFF) - self.low
        if not 0 <= o < self.size - 1:
            raise ValueError(f'{a:06X} is not in the RAM logged')
        return f * self.size + o

    def ram8(self, f, a):
        return self.ram[self.at(f, a)]

    def ram16(self, f, a, signed=True):
        o = self.at(f, a)
        v = self.ram[o] << 8 | self.ram[o + 1]
        return v - 0x10000 if signed and v & 0x8000 else v

    def entries(self, f):
        """(x, y, first tile, attributes), back to front."""
        w = struct.unpack_from('<4096H', self.obj, f * 8204)
        out = []
        for n in range(0, 4096, 4):
            x, y, t, a = w[n:n + 4]
            if self.cps1:
                if a & 0xFF00 == 0xFF00 or n >= 1024:
                    break
                out.append((x & 0x1FF, y & 0x1FF, t, a))
            else:
                if y >= 0x8000 or a >= 0xFF00:
                    break
                out.append((x & 0x3FF, y & 0x3FF, t + ((y & 0x6000) << 3), a))
        return out[::-1] if self.cps1 else out  # (a CPS-1's front entry is first)


GAMES = {
    'duo': dict(cps1=True, wrap=0x200, records=[(0xFF8FFE + n * 0x200, n) for n in range(4)], who=0x03,
                anchor=lambda c, g, r: (c.ram16(g, r + 0x26) - c.ram16(g, 0xFF8D22),
                                        c.ram16(g, 0xFF8FF4) - c.ram16(g, r + 0x2E) - c.ram16(g, r + 0x2A))),
    'rod': dict(cps1=False, wrap=0x400, records=[(0xFF8000, 0), (0xFF8400, 2)], who=0x31,
                anchor=lambda c, g, r: (c.ram16(g, r + 0x10) - c.ram16(g, 0xFF72D2),
                                        -c.ram16(g, 0xFF8814) - c.ram16(g, r + 0x14))),
}


def shape(pieces):
    """A frame's tiles and layout, wherever it is: its pieces from its top left one."""
    x0 = min(p[0] for p in pieces)
    y0 = min(p[1] for p in pieces)
    return tuple(sorted((p[0] - x0, p[1] - y0, p[2], p[3]) for p in pieces))


def wrapped(v, wrap):
    v %= wrap
    return v - wrap if v >= wrap // 2 else v


def median(values):
    """The middle of (value, how many times) pairs."""
    values = sorted(values)
    total = sum(n for _, n in values)
    run = 0
    for v, n in values:
        run += n
        if run * 2 >= total:
            return v
    return 0


def width(attr):
    return 16 * (((attr >> 8) & 0xF) + 1)


def library(args):
    game = GAMES[args.game]
    low, high = (int(v, 16) for v in args.ram_range.split('-'))
    c = Capture(args.ram, args.obj, game['cps1'], (low, high))
    # Each frame as drawn (its shape, wherever it was), and where it was from its wrestler's anchor
    seen = collections.defaultdict(lambda: {'count': 0, 'places': collections.Counter(), 'orders': collections.Counter(),
                                            'sample': None})
    # (which frame follows which, a wrestler's from one frame to the next: his moves, as pairs of frames)
    follows = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
    last = {}
    for f in range(max(args.first, 1), c.frames):
        g = f - 1  # (the list was made from the state a frame before)
        entries = c.entries(f)
        for record, palette in game['records']:
            who = c.ram8(g, record + game['who'])
            mine = [e for e in entries if e[3] & 0x1F == palette and e[2] != 0]
            if mine:
                # (what else is drawn with his colours, far from him: Ring of Destruction's portrait in the panel)
                mx = sorted(e[0] for e in mine)[len(mine) // 2]
                my = sorted(e[1] for e in mine)[len(mine) // 2]
                mine = [e for e in mine if abs(wrapped(e[0] - mx, game['wrap'])) < 144 and abs(wrapped(e[1] - my, game['wrap'])) < 160]
            if not mine or who >= 14:
                last.pop(record, None)
                continue
            ax, ay = game['anchor'](c, g, record)
            pieces = [(wrapped(e[0] - ax, game['wrap']), wrapped(e[1] - ay, game['wrap']), e[2], e[3] & ~0x1F) for e in mine]
            s = seen[(who, shape(pieces))]
            s['count'] += 1
            x0, y0 = min(p[0] for p in pieces), min(p[1] for p in pieces)
            s['places'][(x0, y0)] += 1
            # (the order the pieces are drawn in, back to front: where they overlap, which is in front)
            s['orders'][tuple((p[0] - x0, p[1] - y0, p[2], p[3]) for p in pieces)] += 1
            if s['sample'] is None:
                s['sample'] = f
            k = key(pieces)
            before = last.get(record)
            if before and before[0] == f - 1 and before[1] == who and before[2] != k:
                follows[who][before[2]][k] += 1
            last[record] = (f, who, k)
    raw = []
    for (who, frame_shape), s in seen.items():
        (x0, y0), _ = s['places'].most_common(1)[0]
        order, _ = s['orders'].most_common(1)[0]
        raw.append((who, s['count'], s['sample'], [(dx + x0, dy + y0, tile, attr) for dx, dy, tile, attr in order]))
    # The anchor put at the feet: the formulas leave the screen's own origin in it, a game's constant, taken out as the
    # middle of the frames' bottoms and of their middles across, each frame as often as it was seen
    bottom = median([(max(p[1] for p in pieces) + 16, n) for _, n, _, pieces in raw])
    middle = median([((min(p[0] for p in pieces) + max(p[0] + width(p[3]) for p in pieces)) // 2, n) for _, n, _, pieces in raw])
    # ... then a frame and its mirror made one (the way that sorts first), its pieces kept in the order they are drawn
    # in (that of the one seen most)
    merged = {}
    for who, n, sample, pieces in raw:
        pieces = [(dx - middle, dy - bottom, tile, attr) for dx, dy, tile, attr in pieces]
        flipped = [(-dx - width(attr), dy, tile, attr ^ 0x20) for dx, dy, tile, attr in pieces]
        pieces = pieces if sorted(pieces) <= sorted(flipped) else flipped
        m = merged.setdefault((who, tuple(sorted(pieces))), {'count': 0, 'sample': sample, 'most': 0, 'pieces': pieces})
        m['count'] += n
        if n > m['most']:
            m['most'], m['pieces'], m['sample'] = n, pieces, sample
    out = {'game': args.game, 'origin': [middle, bottom], 'wrestlers': {},
           'follows': {str(w): {a: dict(b) for a, b in d.items()} for w, d in follows.items()}}
    for (who, _), m in merged.items():
        out['wrestlers'].setdefault(str(who), []).append({'count': m['count'], 'sample': m['sample'],
                                                          'pieces': [list(p) for p in m['pieces']]})
    for frames in out['wrestlers'].values():
        frames.sort(key=lambda fr: -fr['count'])
        for n, fr in enumerate(frames):
            fr['id'] = n
    with open(args.out, 'w') as f:
        json.dump(out, f, indent=0)
    for who, frames in sorted(out['wrestlers'].items(), key=lambda kv: int(kv[0])):
        print(f'wrestler {who}: {len(frames)} frames, {sum(fr["count"] for fr in frames)} seen')


# A frame's key: the same in this tool and in the game's sources (src/rod.cpp), from its pieces wherever it is drawn and
# whichever way it faces. Its pieces from their top left, each (x, y, tile, attributes without the palette), and the
# same mirrored (x -> -x - width, the attributes' bit 5 changed), both sorted; the one that sorts first, its words in
# order (x and y as 16 bits), hashed (FNV-1a, 32 bits, a word at a time).
def canonical(pieces):
    def norm(ps):
        x0 = min(p[0] for p in ps)
        y0 = min(p[1] for p in ps)
        return sorted(((p[0] - x0) & 0xFFFF, (p[1] - y0) & 0xFFFF, p[2] & 0xFFFFF, p[3] & 0xFFE0) for p in ps)
    plain = norm(pieces)
    flipped = norm([(-p[0] - width(p[3]), p[1], p[2], p[3] ^ 0x20) for p in pieces])
    return (plain, False) if plain <= flipped else (flipped, True)


def key(pieces):
    h = 0x811C9DC5
    for piece in canonical(pieces)[0]:
        for word in piece:
            h = ((h ^ (word & 0xFFFFFFFF)) * 0x01000193) & 0xFFFFFFFF
    return f'{h:08x}'


class Masks:
    """Each frame's shape (where it draws a pixel), a quarter size, the anchor at a fixed place."""
    W, H, AX, AY, SCALE = 96, 96, 48, 88, 4

    def __init__(self, graphics):
        import numpy as np
        self.np = np
        self.gfx = open(graphics, 'rb').read()
        self.tiles = {}

    def tile(self, t):
        np = self.np
        if t not in self.tiles:
            raw = np.frombuffer(self.gfx[t * 128:t * 128 + 128].ljust(128, b'\0'), dtype=np.uint8).reshape(16, 2, 4)
            pens = np.zeros((16, 16), dtype=np.uint8)
            for k in range(8):
                s = 7 - k
                for half in range(2):
                    b = raw[:, half, :]
                    pens[:, half * 8 + k] = (b[:, 0] >> s & 1) | (b[:, 1] >> s & 1) << 1 | (b[:, 2] >> s & 1) << 2 | (b[:, 3] >> s & 1) << 3
            self.tiles[t] = pens != 15
        return self.tiles[t]

    def mask(self, pieces, mirror=False):
        np = self.np
        full = np.zeros((self.H * self.SCALE, self.W * self.SCALE), dtype=bool)
        ax, ay = self.AX * self.SCALE, self.AY * self.SCALE
        for dx, dy, tile, attr in pieces:
            if mirror:
                dx, attr = -dx - width(attr), attr ^ 0x20
            nx, ny = ((attr >> 8) & 0xF) + 1, ((attr >> 12) & 0xF) + 1
            fx, fy = attr & 0x20, attr & 0x40
            for cy in range(ny):
                for cx in range(nx):
                    t = (tile & ~0xF) + ((tile + cx) & 0xF) + 0x10 * cy
                    m = self.tile(t)
                    m = m[:, ::-1] if fx else m
                    m = m[::-1, :] if fy else m
                    x = ax + dx + 16 * ((nx - 1 - cx) if fx else cx)
                    y = ay + dy + 16 * ((ny - 1 - cy) if fy else cy)
                    x0, y0 = max(x, 0), max(y, 0)
                    x1, y1 = min(x + 16, full.shape[1]), min(y + 16, full.shape[0])
                    if x0 < x1 and y0 < y1:
                        full[y0:y1, x0:x1] |= m[y0 - y:y1 - y, x0 - x:x1 - x]
        return full.reshape(self.H, self.SCALE, self.W, self.SCALE).any(axis=(1, 3))


def guess(args):
    """Each of Duo's frames of a wrestler (seen at least --least times) given the Ring of Destruction frame whose shape is
    most like its own: drawn from the same anchor, either way round, moved a little."""
    import numpy as np
    duo = json.load(open(args.duo))['wrestlers'].get(str(args.wrestler), [])
    rod_wrestler = args.wrestler if args.rod_wrestler is None else args.rod_wrestler
    rod = json.load(open(args.rod))['wrestlers'].get(str(rod_wrestler), [])
    duo = [fr for fr in duo if fr['count'] >= args.least]
    rod = [fr for fr in rod if fr['count'] >= args.least]
    dm, rm = Masks(args.duo_graphics), Masks(args.rod_graphics)
    rod_masks = {}
    for mirror in (False, True):
        rod_masks[mirror] = np.stack([rm.mask(fr['pieces'], mirror) for fr in rod]).reshape(len(rod), -1).astype(np.float32)
    rod_area = rod_masks[False].sum(axis=1)
    lines = [f'# Muscle Bomber Duo x Ring of Destruction: Ring of Destruction\'s wrestler {rod_wrestler} on Duo\'s wrestler '
             f'{args.wrestler}\'s frames (games/mbombrd_rod/tools/frames.py)',
             '# duo KEY  ->  rod KEY [mirror] [dx DX] [dy DY]   (guessed: SCORE; others: KEY SCORE ...)', '']
    used = set()
    for fr in duo:
        base = dm.mask(fr['pieces'])
        best = []
        for sx in range(-2, 3):
            for sy in range(-1, 2):
                shifted = np.roll(np.roll(base, sy, axis=0), sx, axis=1).reshape(-1).astype(np.float32)
                area = shifted.sum()
                for mirror in (False, True):
                    inter = rod_masks[mirror] @ shifted
                    iou = inter / np.maximum(rod_area + area - inter, 1)
                    for i in np.argsort(-iou)[:args.candidates]:
                        best.append((float(iou[i]), int(i), mirror, sx * Masks.SCALE, sy * Masks.SCALE))
        best.sort(key=lambda b: -b[0])
        if args.candidates > 3:
            # (the best in shape that the checks find nothing wrong with, if one is near the best: doubts())
            for b in best[:args.candidates * 4]:
                if b[0] < best[0][0] - 0.12:
                    break
                # (placed as the pair will place it: Duo's moved by (sx, sy) matched it, so it is moved back)
                r = np.roll(np.roll(rm.mask(rod[b[1]]['pieces'], b[2]), -(b[4] // Masks.SCALE), axis=0),
                            -(b[3] // Masks.SCALE), axis=1)
                if not doubts(base, r)[1]:
                    best.remove(b)
                    best.insert(0, b)
                    break
        top, others, seen_ids = best[0], [], {key(rod[best[0][1]]["pieces"])}
        for b in best[1:]:
            if key(rod[b[1]]["pieces"]) not in seen_ids and len(others) < 3:
                others.append(b)
                seen_ids.add(key(rod[b[1]]["pieces"]))
        score, i, mirror, dx, dy = top
        used.add(i)
        pair = f'duo {key(fr["pieces"])}  ->  rod {key(rod[i]["pieces"])}' + (' mirror' if mirror else '') + \
            (f' dx {-dx}' if dx else '') + (f' dy {-dy}' if dy else '')
        lines.append(f'{pair}   # guessed: {score:.2f}; others: ' + ' '.join(f'{key(rod[b[1]]["pieces"])} {b[0]:.2f}' for b in others) +
                     f'; duo #{fr["id"]} x{fr["count"]}, rod #{rod[i]["id"]}')
    # The frames named, Ring of Destruction's in full (the game's sources draw them from here)
    lines += ['', '# Ring of Destruction\'s frames named above: rod KEY, then each piece x,y,tile,attributes (hex) from the anchor']
    for i in sorted(used):
        fr = rod[i]
        lines.append(f'frame {key(fr["pieces"])} ' + ' '.join(f'{dx},{dy},{tile:X},{attr:X}' for dx, dy, tile, attr in fr['pieces']))
    lines += ['', '# Duo\'s frames named above: duo KEY, then each piece the same way (where it is from the anchor)']
    for fr in duo:
        lines.append(f'duoframe {key(fr["pieces"])} ' + ' '.join(f'{dx},{dy},{tile:X},{attr:X}' for dx, dy, tile, attr in fr['pieces']))
    with open(args.out, 'w', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print(f'{len(duo)} of Duo\'s frames, {len(rod)} of Ring of Destruction\'s; {len(used)} of them named')


def pair(args):
    """Each of Duo's frames of a wrestler given a Ring of Destruction frame, all together: each its likeness in shape
    (guess's, less what doubts() finds wrong) and, for each two of Duo's frames that follow each other in its runs, how
    near their two Ring of Destruction frames are in its own runs (the same frame, one following the other, or two or
    three such steps apart): so that a move of Duo's is drawn with the frames of a move of Ring of Destruction's. Found by
    passes that give each frame the best of its candidates against the others' as they stand, from the best in shape."""
    import numpy as np
    duo_lib, rod_lib = json.load(open(args.duo)), json.load(open(args.rod))
    rod_wrestler = args.wrestler if args.rod_wrestler is None else args.rod_wrestler
    duo = [fr for fr in duo_lib['wrestlers'].get(str(args.wrestler), []) if fr['count'] >= args.least]
    rod = [fr for fr in rod_lib['wrestlers'].get(str(rod_wrestler), []) if fr['count'] >= args.least]
    duo_keys = [key(fr['pieces']) for fr in duo]
    rod_keys = [key(fr['pieces']) for fr in rod]
    duo_at, rod_at = {k: n for n, k in enumerate(duo_keys)}, {k: n for n, k in enumerate(rod_keys)}
    dm, rm = Masks(args.duo_graphics), Masks(args.rod_graphics)
    rod_masks = {m: np.stack([rm.mask(fr['pieces'], m) for fr in rod]).reshape(len(rod), -1).astype(np.float32)
                 for m in (False, True)}
    rod_area = rod_masks[False].sum(axis=1)
    s = Masks.SCALE
    # Each Duo frame's candidates: the best place and way round for each of the Ring of Destruction frames most like it
    cands = []
    for fr in duo:
        base = dm.mask(fr['pieces'])
        best = {}
        for sx in range(-2, 3):
            for sy in range(-1, 2):
                shifted = np.roll(np.roll(base, sy, axis=0), sx, axis=1).reshape(-1).astype(np.float32)
                area = shifted.sum()
                for mirror in (False, True):
                    inter = rod_masks[mirror] @ shifted
                    iou = inter / np.maximum(rod_area + area - inter, 1)
                    for i in np.argsort(-iou)[:args.candidates]:
                        if iou[i] > best.get(int(i), (-1,))[0]:
                            best[int(i)] = (float(iou[i]), mirror, sx * s, sy * s)
        top = sorted(best.items(), key=lambda kv: -kv[1][0])[:args.candidates]
        out = []
        for i, (iou, mirror, dx, dy) in top:
            r = np.roll(np.roll(rm.mask(rod[i]['pieces'], mirror), -(dy // s), axis=0), -(dx // s), axis=1)
            wrong = len(doubts(base, r)[1])
            out.append((i, iou, mirror, dx, dy, iou - args.doubt * min(wrong, 2)))
        cands.append(out)
    # How near two Ring of Destruction frames are in its runs: the same --held (a pose held), following 1, two steps 0.6,
    # three 0.3
    links = collections.defaultdict(set)
    for a, nexts in rod_lib.get('follows', {}).get(str(rod_wrestler), {}).items():
        for b in nexts:
            if a in rod_at and b in rod_at and a != b:
                links[rod_at[a]].add(rod_at[b])
                links[rod_at[b]].add(rod_at[a])
    near_cache = {}

    def near(i, j):
        if i == j:
            return args.held
        if (i, j) not in near_cache:
            seen, edge, value = {i}, {i}, 0.0
            for depth, v in ((1, 1.0), (2, 0.6), (3, 0.3)):
                edge = {n for e in edge for n in links[e]} - seen
                if j in edge:
                    value = v
                    break
                seen |= edge
            near_cache[(i, j)] = near_cache[(j, i)] = value
        return near_cache[(i, j)]
    # Duo's frames that follow each other, weighed by how often
    edges = collections.defaultdict(float)
    for a, nexts in duo_lib.get('follows', {}).get(str(args.wrestler), {}).items():
        for b, n in nexts.items():
            if a in duo_at and b in duo_at and a != b:
                edges[(duo_at[a], duo_at[b])] += math.log1p(n)
    around = collections.defaultdict(list)
    for (a, b), w in edges.items():
        around[a].append((b, w))
        around[b].append((a, w))
    weight = [math.sqrt(fr['count']) for fr in duo]
    pick = [max(range(len(c)), key=lambda k: c[k][5]) for c in cands]

    def local(a, k):
        i = cands[a][k][0]
        return weight[a] * cands[a][k][5] + args.motion * sum(w * near(i, cands[b][pick[b]][0]) for b, w in around[a])
    for _ in range(args.passes):
        changed = 0
        for a in range(len(duo)):
            k = max(range(len(cands[a])), key=lambda k: local(a, k))
            if k != pick[a]:
                pick[a], changed = k, changed + 1
        if not changed:
            break
    # How well it went: what doubts() finds wrong (by how often drawn), and how near the moves' frames are
    total = sum(fr['count'] for fr in duo)
    wrong = sum(fr['count'] for a, fr in enumerate(duo) if cands[a][pick[a]][5] < cands[a][pick[a]][1])
    together = sum(w * near(cands[a][pick[a]][0], cands[b][pick[b]][0]) for (a, b), w in edges.items())
    print(f'{args.out}: flagged {100 * wrong / max(total, 1):.1f}% of what is drawn; moves together '
          f'{100 * together / max(sum(edges.values()), 1e-9):.1f}% (of the most they could be)')
    lines = [f'# Muscle Bomber Duo x Ring of Destruction: Ring of Destruction\'s wrestler {rod_wrestler} on Duo\'s wrestler '
             f'{args.wrestler}\'s frames (games/mbombrd_rod/tools/frames.py pair)',
             '# duo KEY  ->  rod KEY [mirror] [dx DX] [dy DY]   (guessed: SCORE; others: KEY SCORE ...)', '']
    used = set()
    for a, fr in enumerate(duo):
        i, iou, mirror, dx, dy, _ = cands[a][pick[a]]
        used.add(i)
        others = [c for k, c in enumerate(cands[a]) if k != pick[a]][:3]
        p = f'duo {duo_keys[a]}  ->  rod {rod_keys[i]}' + (' mirror' if mirror else '') + \
            (f' dx {-dx}' if dx else '') + (f' dy {-dy}' if dy else '')
        lines.append(f'{p}   # guessed: {iou:.2f}; others: ' + ' '.join(f'{rod_keys[c[0]]} {c[1]:.2f}' for c in others) +
                     f'; duo #{fr["id"]} x{fr["count"]}, rod #{rod[i]["id"]}')
    # (what a person chose in the review page stays: the pairs file's reviewed lines, and their frames)
    looked = reviewed(args.out)
    if looked:
        _, old_rod, _ = read_pairs(args.out)
        all_rod = {key(fr['pieces']): fr['pieces'] for fr in rod_lib['wrestlers'].get(str(rod_wrestler), [])}
        all_rod.update(old_rod)
        lines = [looked.get(l.split()[1], l) if l.startswith('duo ') else l for l in lines]
        print(f'{args.out}: {len(looked)} reviewed pairs kept')
    lines += ['', '# Ring of Destruction\'s frames named above: rod KEY, then each piece x,y,tile,attributes (hex) from the anchor']
    named = {rod_keys[i]: rod[i]['pieces'] for i in used}
    for l in lines:
        if l.startswith('duo ') and '# reviewed' in l and l.split()[4] not in named:
            named[l.split()[4]] = all_rod[l.split()[4]]
    for k in sorted(named, key=lambda k: rod_at.get(k, 1 << 30)):
        lines.append(f'frame {k} ' + ' '.join(f'{x},{y},{t:X},{a:X}' for x, y, t, a in named[k]))
    lines += ['', '# Duo\'s frames named above: duo KEY, then each piece the same way (where it is from the anchor)']
    for a, fr in enumerate(duo):
        lines.append(f'duoframe {duo_keys[a]} ' + ' '.join(f'{x},{y},{t:X},{a_:X}' for x, y, t, a_ in fr['pieces']))
    with open(args.out, 'w', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


def read_pairs(path):
    """A pairs file: its pairs (duo key, rod key, mirror, dx, dy, how often Duo's is drawn), and both games' frames."""
    import re
    def pieces(fields):
        out = []
        for f in fields:
            x, y, t, a = f.split(',')
            out.append((int(x), int(y), int(t, 16), int(a, 16)))
        return out
    pairs, rod, duo = [], {}, {}
    for raw in open(path):
        line = raw.split('#')[0].split()
        if not line:
            continue
        if line[0] == 'frame':
            rod[line[1]] = pieces(line[2:])
        elif line[0] == 'duoframe':
            duo[line[1]] = pieces(line[2:])
        elif line[0] == 'duo':
            rest, dx, dy = line[5:], 0, 0
            for k, v in enumerate(rest):
                if v == 'dx':
                    dx = int(rest[k + 1])
                if v == 'dy':
                    dy = int(rest[k + 1])
            seen = re.search(r' x(\d+),', raw)
            pairs.append((line[1], line[4], 'mirror' in rest, dx, dy, int(seen.group(1)) if seen else 0))
    return pairs, rod, duo


def reviewed(path):
    """The pairs a person has looked at in the review page (applied by `apply`): Duo's key -> the pair's whole line."""
    out = {}
    if os.path.exists(path):
        for line in open(path):
            f = line.split()
            if f[:1] == ['duo'] and '# reviewed' in line:
                out[f[1]] = line.rstrip('\n')
    return out


def apply(args):
    """The review page's choices put in the pairs files: a pair kept (ok), another frame chosen (rod KEY ...), or none
    fits (the pair kept, for a frame to be made by hand). Each marked reviewed, which pair and flag then keep and skip."""
    libraries = dict(spec.split('=', 1) for spec in args.library)
    by_name = collections.defaultdict(list)
    for line in open(args.choices):
        f = line.split('#')[0].split()
        if len(f) >= 3:
            by_name[f[0]].append(f[1:])
    for name, choices in by_name.items():
        path = os.path.join(args.frames, f'{name}.txt')
        lines = open(path).read().split('\n')
        frames = {l.split()[1] for l in lines if l.startswith('frame ')}
        rod_pieces = {}
        if name in libraries:
            for frs in json.load(open(libraries[name]))['wrestlers'].values():
                for fr in frs:
                    rod_pieces[key(fr['pieces'])] = fr['pieces']
        at = {l.split()[1]: k for k, l in enumerate(lines) if l.startswith('duo ')}
        added, counts = [], collections.Counter()
        for c in choices:
            duo_key, what = c[0], c[1]
            if duo_key not in at:
                print(f'{name}: no pair for Duo\'s frame {duo_key}: left out')
                continue
            k = at[duo_key]
            pair, _, comment = lines[k].partition('#')
            was = pair.split()[4]
            tail = comment[comment.find('duo #'):] if 'duo #' in comment else ''
            if what == 'rod':
                rest = c[2:]
                rod_key = rest[0]
                if rod_key not in frames:
                    if rod_key not in rod_pieces:
                        print(f'{name}: Ring of Destruction\'s frame {rod_key} not in its library: {duo_key} left as it is')
                        continue
                    added.append(f'frame {rod_key} ' + ' '.join(f'{x},{y},{t_:X},{a:X}' for x, y, t_, a in rod_pieces[rod_key]))
                    frames.add(rod_key)
                pair = f'duo {duo_key}  ->  rod ' + ' '.join(rest)
                lines[k] = f'{pair}   # reviewed: chosen, was {was}; {tail}'
            elif what == 'ok':
                lines[k] = f'{pair.rstrip()}   # reviewed: right; {tail}'
            elif what == 'none':
                lines[k] = f'{pair.rstrip()}   # reviewed: none fits (to be made by hand); {tail}'
            else:
                print(f'{name}: {" ".join(c)}: not understood')
                continue
            counts[what] += 1
        if added:
            last = max(k for k, l in enumerate(lines) if l.startswith('frame '))
            lines[last + 1:last + 1] = added
        with open(path, 'w', newline='\n') as f:
            f.write('\n'.join(lines))
        print(f'{path}: {counts["ok"]} right, {counts["rod"]} changed, {counts["none"]} none fits'
              + (f'; {len(added)} frames added' if added else ''))


def doubts(d, r, least_overlap=0.5):
    """What looks wrong in a pair: Duo's frame's shape d and the paired one's r, placed as the game places it (Masks)."""
    import numpy as np

    def box(m):
        ys, xs = np.nonzero(m)
        return (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1) if len(xs) else None
    bd, br = box(d), box(r)
    if not bd or not br:
        return 0.0, ['empty']
    s = Masks.SCALE
    iou = (d & r).sum() / max((d | r).sum(), 1)
    wd, hd, wr, hr = bd[2] - bd[0], bd[3] - bd[1], br[2] - br[0], br[3] - br[1]
    why = []
    if iou < least_overlap:
        why.append(f'overlap {iou:.2f}')
    if not 0.75 <= hr / hd <= 1.33:
        why.append(f'height x{hr / hd:.2f}')
    if not 0.7 <= wr / wd <= 1.43:
        why.append(f'width x{wr / wd:.2f}')
    if (wd / hd > 1.7 and wr / hr < 1.2) or (wr / hr > 1.7 and wd / hd < 1.2):
        why.append('lying/standing')
    if abs(bd[3] - br[3]) * s > 16:
        why.append(f'feet {(br[3] - bd[3]) * s:+d} px')
    if d.sum() < 0.3 * r.sum() and hd < 0.5 * hr:
        why.insert(0, 'fragment')  # (Duo's is a bit of him, the rest drawn otherwise: a whole body is wrong there)
    return iou, why


def flag(args):
    import numpy as np
    pairs, rod, duo = read_pairs(args.pairs)
    dm, rm = Masks(args.duo_graphics), Masks(args.rod_graphics)
    s = Masks.SCALE
    flagged, looked = [], reviewed(args.pairs)
    for duo_key, rod_key, mirror, dx, dy, seen in pairs:
        if duo_key not in duo or rod_key not in rod or duo_key in looked:
            continue
        d = dm.mask(duo[duo_key])
        r = np.roll(np.roll(rm.mask(rod[rod_key], mirror), round(dy / s), axis=0), round(dx / s), axis=1)
        iou, why = doubts(d, r, args.least_overlap)
        if why == ['empty']:
            continue
        if why:
            flagged.append((seen, duo_key, rod_key, iou, why, d, r))
    flagged.sort(key=lambda f: -f[0])
    total = sum(p[5] for p in pairs)
    with open(args.out, 'w', newline='\n') as f:
        f.write(f'# {args.pairs}: {len(flagged)} of {len(pairs)} pairs flagged, drawn {sum(x[0] for x in flagged)} of '
                f'{total} times (the most drawn first)\n')
        for seen, duo_key, rod_key, iou, why, _, _ in flagged:
            f.write(f'duo {duo_key} -> rod {rod_key}  x{seen}: {", ".join(why)}\n')
    if args.drop_fragments:
        drop = {(x[1], x[2]) for x in flagged if x[4][0] == 'fragment'}
        lines = open(args.pairs).read().split('\n')
        for k, line in enumerate(lines):
            f = line.split()
            if f[:1] == ['duo'] and (f[1], f[4]) in drop:
                lines[k] = '# dropped (Duo\'s frame a fragment of him: drawn as Duo draws it): ' + line
        with open(args.pairs, 'w', newline='\n') as f:
            f.write('\n'.join(lines))
        print(f'{args.pairs}: {len(drop)} fragments dropped')
    print(f'{args.pairs}: {len(flagged)} of {len(pairs)} pairs flagged ({100 * sum(x[0] for x in flagged) / max(total, 1):.1f}% '
          'of what is drawn)')
    if args.sheet and flagged:
        from PIL import Image, ImageDraw
        shown = flagged[:args.most]
        cols, cell = 6, 2 * Masks.W
        img = Image.new('RGB', (cols * cell, ((len(shown) + cols - 1) // cols) * (cell + 24)), (24, 24, 32))
        draw = ImageDraw.Draw(img)
        for n, (seen, duo_key, rod_key, iou, why, d, r) in enumerate(shown):
            rgb = np.zeros(d.shape + (3,), dtype=np.uint8)
            rgb[d & ~r] = (220, 60, 60)
            rgb[r & ~d] = (70, 120, 240)
            rgb[d & r] = (235, 235, 235)
            tile = Image.fromarray(rgb).resize((cell, cell), Image.NEAREST)
            x, y = (n % cols) * cell, (n // cols) * (cell + 24)
            img.paste(tile, (x, y + 24))
            draw.text((x + 2, y + 1), f'{duo_key} x{seen}', fill=(230, 230, 230))
            draw.text((x + 2, y + 12), ', '.join(why)[:34], fill=(240, 200, 120))
        img.save(args.sheet)


def merge(args):
    """Libraries of one game made into one: the same frames (by key) counted together, and what follows what."""
    merged, follows, game = {}, collections.defaultdict(lambda: collections.defaultdict(collections.Counter)), None
    for path in args.libraries:
        lib = json.load(open(path))
        game = game or lib['game']
        for w, frames in lib['wrestlers'].items():
            for fr in frames:
                k = key(fr['pieces'])
                m = merged.setdefault(w, {})
                if k in m:
                    m[k]['count'] += fr['count']
                else:
                    m[k] = dict(fr)
        for w, d in lib.get('follows', {}).items():
            for a, b in d.items():
                follows[w][a].update(b)
    out = {'game': game, 'wrestlers': {}, 'follows': {w: {a: dict(b) for a, b in d.items()} for w, d in follows.items()}}
    for w, m in merged.items():
        frames = sorted(m.values(), key=lambda fr: -fr['count'])
        for n, fr in enumerate(frames):
            fr['id'] = n
        out['wrestlers'][w] = frames
    with open(args.out, 'w') as f:
        json.dump(out, f)
    print(f'{len(args.libraries)} libraries: ' + ', '.join(f'wrestler {w} {len(fr)} frames' for w, fr in sorted(out['wrestlers'].items(), key=lambda kv: int(kv[0]))))


def export(args):
    def pieces(fields):
        out = []
        for f in fields:
            x, y, t, a = f.split(',')
            out.append((int(x), int(y), int(t, 16), int(a, 16)))
        return out
    rod_frames, rod_index, pool, wrestlers, stances = [], {}, [], [], []
    pair_out = []
    for path in args.pairs:
        duo_frames, rod_here, pairs, stance = {}, {}, [], None
        for raw in open(path):
            line = raw.split('#')[0].split()
            if not line:
                continue
            if line[0] == 'frame':
                rod_here[line[1]] = pieces(line[2:])
            elif line[0] == 'duoframe':
                duo_frames[line[1]] = pieces(line[2:])
            elif line[0] == 'duo':
                rest, mirror, dx, dy = line[5:], 'mirror' in line[5:], 0, 0
                for k, v in enumerate(rest):
                    if v == 'dx':
                        dx = int(rest[k + 1])
                    if v == 'dy':
                        dy = int(rest[k + 1])
                pairs.append((line[1], line[4], mirror, dx, dy))
                if '; duo #0 ' in raw:
                    stance = line[4]  # (the frame paired with the template's most drawn: his stance)
        first = len(pair_out)
        for duo_key, rod_key, mirror, dx, dy in pairs:
            if duo_key not in duo_frames or rod_key not in rod_here:
                continue
            ps = duo_frames[duo_key]
            flipped = [(-x - width(a), y, t, a ^ 0x20) for x, y, t, a in ps]
            _, turned = canonical(ps)
            if (path, rod_key) not in rod_index:
                rod_index[(path, rod_key)] = len(rod_frames)
                rod_frames.append((len(pool), len(rod_here[rod_key])))
                pool.extend(rod_here[rod_key])
            pair_out.append((int(duo_key, 16), int(turned), min(p[0] for p in ps), min(p[1] for p in ps),
                             min(p[0] for p in flipped), rod_index[(path, rod_key)], int(mirror), dx, dy))
        pair_out[first:] = sorted(pair_out[first:])
        wrestlers.append((first, len(pair_out) - first, path))
        stances.append(rod_index.get((path, stance), 0))
    lines = ['// SPDX-License-Identifier: GPL-3.0-only', '// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.', '// Muscle Bomber Duo x Ring of Destruction: the new wrestlers\' frames (made by tools/frames.py export from',
             '// frames/*.txt; do not edit: edit the pairs files and export again)', '',
             '// Ring of Destruction\'s frames\' pieces: x, y from the anchor, tile (its graphics), attributes (no palette)',
             f'inline constexpr SwapPiece kSwapPieces[{len(pool)}] = {{']
    lines += [f'    {{{x}, {y}, 0x{t:05X}, 0x{a:04X}}},' for x, y, t, a in pool]
    lines += ['};', f'inline constexpr SwapFrame kSwapFrames[{len(rod_frames)}] = {{']
    lines += [f'    {{{a}, {n}}},' for a, n in rod_frames]
    lines += ['};', '// Duo\'s frames, by key: which way they face from the key\'s, their top left from the anchor (as',
              '// they are, and mirrored), the Ring of Destruction frame paired, its mirror and offset',
              f'inline constexpr SwapPair kSwapPairs[{len(pair_out)}] = {{']
    lines += [f'    {{0x{k:08X}, {t}, {x}, {y}, {fx}, {r}, {m}, {dx}, {dy}}},' for k, t, x, y, fx, r, m, dx, dy in pair_out]
    lines += ['};', '// Each new wrestler\'s (roster.h\'s order): his pairs, sorted by key',
              f'inline constexpr SwapWrestler kSwapWrestlers[{len(wrestlers)}] = {{']
    lines += [f'    {{{a}, {n}}}, // {path.replace(chr(92), "/").split("/")[-1]}' for a, n, path in wrestlers]
    lines += ['};', '// ... and his stance (the frame paired with his template\'s most drawn one), for where Duo draws the template',
              '// in a frame of its own (the continue screen)',
              f'inline constexpr uint16_t kSwapStance[{len(stances)}] = {{' + ', '.join(str(s) for s in stances) + '};', '']
    with open(args.out, 'w', newline='\n') as f:
        f.write('\n'.join(lines))
    print(f'{len(pair_out)} pairs, {len(rod_frames)} frames of Ring of Destruction\'s, {len(pool)} pieces')


def colour(c):
    br = 0x0F + ((c >> 12) << 1)
    return tuple(((c >> s) & 0xF) * 0x11 * br // 0x2D for s in (8, 4, 0))


def sheet(args):
    from PIL import Image, ImageDraw
    lib = json.load(open(args.library))
    gfx = open(args.graphics, 'rb').read()
    if args.dump.startswith('rod:'):
        # (Ring of Destruction's own colours for a wrestler: rod:PROGRAM:WRESTLER, its program as data, --dump-program's
        # FILE.extra.data: src/rod.cpp's kRodColours, ten palettes a wrestler)
        program, who = args.dump[4:].rsplit(':', 1)
        data = open(program, 'rb').read()
        at = 0x17CE0A + int(who) * 10 * 32
        palette = [colour(struct.unpack('>H', data[at + k * 2:at + k * 2 + 2])[0] | 0xF000) for k in range(16)]
    else:
        r = struct.unpack('<70H', open(args.dump + '.regs', 'rb').read())
        v = open(args.dump + '.video', 'rb').read()
        base = (r[5] * 256) & 0x3FC00
        palette = [colour(struct.unpack('>H', v[(base + (args.palette * 16 + k) * 2) & 0x3FFFF:][:2])[0]) for k in range(16)]
    frames = lib['wrestlers'].get(str(args.wrestler), [])[:args.most]
    cell, cols = 160, 8
    rows = (len(frames) + cols - 1) // cols
    img = Image.new('RGB', (cell * cols, cell * max(rows, 1)), (36, 36, 52))
    pix = img.load()
    draw = ImageDraw.Draw(img)
    for i, fr in enumerate(frames):
        ox, oy = (i % cols) * cell + cell // 2, (i // cols) * cell + cell - 16
        draw.line([(ox - 4, oy), (ox + 4, oy)], fill=(90, 90, 120))
        draw.line([(ox, oy - 4), (ox, oy + 4)], fill=(90, 90, 120))
        for dx, dy, tile, attr in fr['pieces']:
            nx, ny = ((attr >> 8) & 0xF) + 1, ((attr >> 12) & 0xF) + 1
            fx, fy = attr & 0x20, attr & 0x40
            for cy in range(ny):
                for cx in range(nx):
                    t = (tile & ~0xF) + ((tile + cx) & 0xF) + 0x10 * cy
                    px0 = ox + dx + 16 * ((nx - 1 - cx) if fx else cx)
                    py0 = oy + dy + 16 * ((ny - 1 - cy) if fy else cy)
                    for ly in range(16):
                        at = t * 128 + (15 - ly if fy else ly) * 8
                        row = gfx[at:at + 8]
                        if len(row) < 8:
                            continue
                        for lx in range(16):
                            k = 15 - lx if fx else lx
                            b = row[(k // 8) * 4:(k // 8) * 4 + 4]
                            s = 7 - (k % 8)
                            pen = (b[0] >> s & 1) | (b[1] >> s & 1) << 1 | (b[2] >> s & 1) << 2 | (b[3] >> s & 1) << 3
                            X, Y = px0 + lx, py0 + ly
                            if pen != 15 and (i % cols) * cell <= X < (i % cols + 1) * cell and (i // cols) * cell <= Y < (i // cols + 1) * cell:
                                pix[X, Y] = palette[pen]
        draw.text(((i % cols) * cell + 3, (i // cols) * cell + 2), f'{fr["id"]} x{fr["count"]}', fill=(220, 220, 220))
    img.save(args.out)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest='what', required=True)
    a = sub.add_parser('library')
    a.add_argument('game', choices=GAMES)
    a.add_argument('ram')
    a.add_argument('obj')
    a.add_argument('out')
    a.add_argument('--from', dest='first', type=int, default=0)
    a.add_argument('--ram-range', default='FF0000-FFFFFF', help='RAM is a --trace of LOW-HIGH, not a --ram-log')
    a.set_defaults(run=library)
    s = sub.add_parser('sheet')
    s.add_argument('library')
    s.add_argument('wrestler', type=int)
    s.add_argument('graphics')
    s.add_argument('dump')
    s.add_argument('out')
    s.add_argument('--palette', type=int, default=0, help='the dump\'s object palette to draw with')
    s.add_argument('--most', type=int, default=48)
    s.set_defaults(run=sheet)
    g = sub.add_parser('guess')
    g.add_argument('duo')
    g.add_argument('rod')
    g.add_argument('wrestler', type=int)
    g.add_argument('duo_graphics')
    g.add_argument('rod_graphics')
    g.add_argument('out')
    g.add_argument('--least', type=int, default=3, help='frames seen fewer times are left out')
    g.add_argument('--rod-wrestler', type=int, help='Ring of Destruction\'s wrestler, if not the same one (one of its own '
                   'four, 10-13, on the Duo wrestler whose moves he is given)')
    g.add_argument('--candidates', type=int, default=12, help='each way round and place, the best this many in shape '
                   'are weighed; the first with nothing wrong (doubts) within 0.12 of the best is taken (3: the best)')
    g.set_defaults(run=guess)
    pr = sub.add_parser('pair')
    pr.add_argument('duo')
    pr.add_argument('rod')
    pr.add_argument('wrestler', type=int)
    pr.add_argument('duo_graphics')
    pr.add_argument('rod_graphics')
    pr.add_argument('out')
    pr.add_argument('--least', type=int, default=3)
    pr.add_argument('--rod-wrestler', type=int)
    pr.add_argument('--candidates', type=int, default=10)
    pr.add_argument('--motion', type=float, default=1.0, help='how much moves kept together weigh against likeness')
    pr.add_argument('--passes', type=int, default=20)
    pr.add_argument('--doubt', type=float, default=0.15, help='what each thing doubts() finds wrong costs a candidate (two at most)')
    pr.add_argument('--held', type=float, default=0.2, help='what one frame held for two of Duo\'s counts as, against '
                    'one following the other (1)')
    pr.set_defaults(run=pair)
    ap_ = sub.add_parser('apply')
    ap_.add_argument('choices')
    ap_.add_argument('--frames', default='frames', help='the folder of the pairs files')
    ap_.add_argument('--library', action='append', default=[], help='NAME=ROD_LIBRARY.json, for frames newly chosen')
    ap_.set_defaults(run=apply)
    mg = sub.add_parser('merge')
    mg.add_argument('out')
    mg.add_argument('libraries', nargs='+')
    mg.set_defaults(run=merge)
    fl = sub.add_parser('flag')
    fl.add_argument('pairs')
    fl.add_argument('duo_graphics')
    fl.add_argument('rod_graphics')
    fl.add_argument('out')
    fl.add_argument('--sheet')
    fl.add_argument('--most', type=int, default=36)
    fl.add_argument('--least-overlap', type=float, default=0.5)
    fl.add_argument('--drop-fragments', action='store_true', help='comment out the pairs whose Duo frame is only a '
                    'fragment of him (the game then draws it as Duo does)')
    fl.set_defaults(run=flag)
    e = sub.add_parser('export')
    e.add_argument('out')
    e.add_argument('pairs', nargs='+')
    e.set_defaults(run=export)
    args = p.parse_args()
    args.run(args)


if __name__ == '__main__':
    sys.exit(main())
