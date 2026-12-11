# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""The review page's data: the flagged pairs of the new wrestlers, each with Duo's frame, the Ring of Destruction frame
it is drawn with now, the next best by shape, and the frames before and after it in Duo's moves.

    review.py OUT_DIR DUO_LIBRARY.json [--share 0.97]
        NAME:DUO_WRESTLER:ROD_WRESTLER:ROD_LIBRARY.json ...

Writes OUT_DIR/data.json and one sprite atlas per wrestler (OUT_DIR/atlas-NAME.png), beside the page
(tools/review.html, copied to OUT_DIR/index.html). The choices the page gives back are applied by
`frames.py apply CHOICES.txt`. Run from games/mbombrd_rod, after `make` (work/mbombrd_rod holds the graphics)."""
import argparse
import json
import os
import re
import shutil
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from frames import Masks, key, read_pairs  # noqa: E402

WORK = '../../work/mbombrd_rod'
TEMPLATES = {0: 'Biff', 1: 'Gunloc', 2: 'The Great Oni', 3: 'Titanic Tim', 4: 'El Stingray', 5: 'Haggar', 6: 'Grater',
             7: 'Rasta Mon', 8: 'Jumbo', 9: 'Scorpion'}
NAMES = {10: 'Saber', 11: 'Black Widow', 12: 'Wraith', 13: 'Ortega'}


def colour(c):
    bright = 0x0F + ((c >> 12) << 1)
    return tuple(((c >> s) & 0xF) * 0x11 * bright // 0x2D for s in (8, 4, 0))


def palette(data, wrestler):
    at = 0x17CE0A + wrestler * 320  # (Ring of Destruction's colours of a wrestler, its first set)
    return [colour(struct.unpack('>H', data[at + 2 * k:at + 2 * k + 2])[0] | 0xF000) for k in range(16)]


class Painter:
    """Frames drawn as they are on the board, in a wrestler's colours, cut to what they draw."""

    def __init__(self, graphics):
        import numpy as np
        self.np, self.gfx, self.tiles = np, open(graphics, 'rb').read(), {}

    def tile(self, t):
        np = self.np
        if t not in self.tiles:
            raw = np.frombuffer(self.gfx[t * 128:t * 128 + 128].ljust(128, b'\0'), dtype=np.uint8).reshape(16, 2, 4)
            pens = np.zeros((16, 16), dtype=np.uint8)
            for k in range(8):
                s = 7 - k
                for half in range(2):
                    b = raw[:, half, :]
                    pens[:, half * 8 + k] = (b[:, 0] >> s & 1) | (b[:, 1] >> s & 1) << 1 | (b[:, 2] >> s & 1) << 2 | \
                        (b[:, 3] >> s & 1) << 3
            self.tiles[t] = pens
        return self.tiles[t]

    def paint(self, pieces, pal):
        """An RGBA picture of the frame and where its top left is from the anchor."""
        np = self.np
        size, ax, ay = 512, 256, 384
        pens = np.full((size, size), 15, dtype=np.uint8)
        for dx, dy, tile, attr in pieces:  # (back to front: the later in front)
            nx, ny = ((attr >> 8) & 0xF) + 1, ((attr >> 12) & 0xF) + 1
            fx, fy = attr & 0x20, attr & 0x40
            for cy in range(ny):
                for cx in range(nx):
                    m = self.tile((tile & ~0xF) + ((tile + cx) & 0xF) + 0x10 * cy)
                    m = m[:, ::-1] if fx else m
                    m = m[::-1, :] if fy else m
                    x = ax + dx + 16 * ((nx - 1 - cx) if fx else cx)
                    y = ay + dy + 16 * ((ny - 1 - cy) if fy else cy)
                    if 0 <= x <= size - 16 and 0 <= y <= size - 16:
                        region = pens[y:y + 16, x:x + 16]
                        region[m != 15] = m[m != 15]
        ys, xs = np.nonzero(pens != 15)
        if not len(xs):
            return None, 0, 0
        x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
        cut = pens[y0:y1, x0:x1]
        rgba = np.zeros(cut.shape + (4,), dtype=np.uint8)
        table = np.array([pal[k] + (255,) for k in range(15)] + [(0, 0, 0, 0)], dtype=np.uint8)
        rgba[:] = table[cut]
        return rgba, int(x0 - ax), int(y0 - ay)


class Atlas:
    def __init__(self):
        self.items, self.at = [], {}

    def add(self, name, picture):
        if name not in self.at and picture[0] is not None:
            self.at[name] = len(self.items)
            self.items.append((name, picture))
        return name in self.at

    def save(self, path):
        """Packed in rows; returns each sprite's place: [x, y, w, h, left, top] (left, top: from the anchor)."""
        import numpy as np
        from PIL import Image
        wide, x, y, row, places = 2048, 0, 0, 0, {}
        for name, (rgba, left, top) in self.items:
            h, w = rgba.shape[:2]
            if x + w > wide:
                x, y, row = 0, y + row + 1, 0
            places[name] = [x, y, w, h, left, top]
            x, row = x + w + 1, max(row, h)
        sheet = np.zeros((y + row + 1, wide, 4), dtype=np.uint8)
        for name, (rgba, _, _) in self.items:
            px, py, w, h = places[name][:4]
            sheet[py:py + h, px:px + w] = rgba
        Image.fromarray(sheet, 'RGBA').save(path, optimize=True)
        return places


def candidates(dm, rm, rod_keys, rod_masks, rod_area, duo_pieces, count):
    """The Ring of Destruction frames most like Duo's in shape: each placed and turned as a pair would be."""
    np = dm.np
    base = dm.mask(duo_pieces)
    best = {}
    for sx in range(-2, 3):
        for sy in range(-1, 2):
            shifted = np.roll(np.roll(base, sy, axis=0), sx, axis=1).reshape(-1).astype(np.float32)
            area = shifted.sum()
            for mirror in (False, True):
                inter = rod_masks[mirror] @ shifted
                iou = inter / np.maximum(rod_area + area - inter, 1)
                for i in np.argsort(-iou)[:count]:
                    if iou[i] > best.get(int(i), (-1,))[0]:
                        best[int(i)] = (float(iou[i]), mirror, -sx * Masks.SCALE, -sy * Masks.SCALE)
    top = sorted(best.items(), key=lambda kv: -kv[1][0])[:count]
    return [{'rod': rod_keys[i], 'mirror': m, 'dx': dx, 'dy': dy, 'like': round(iou, 2)} for i, (iou, m, dx, dy) in top]


def main():
    import numpy as np
    ap = argparse.ArgumentParser()
    ap.add_argument('out')
    ap.add_argument('duo_library')
    ap.add_argument('wrestlers', nargs='+', help='NAME:DUO_WRESTLER:ROD_WRESTLER:ROD_LIBRARY.json')
    ap.add_argument('--share', type=float, default=0.97, help='the most drawn flagged pairs, up to this share of them')
    ap.add_argument('--candidates', type=int, default=6)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    data = open(f'{WORK}/program.bin.extra.data', 'rb').read()
    duo_lib = json.load(open(args.duo_library))
    duo_paint, rod_paint = Painter(f'{WORK}/gfx/graphics.bin'), Painter(f'{WORK}/gfx/graphics.bin.extra')
    dm, rm = Masks(f'{WORK}/gfx/graphics.bin'), Masks(f'{WORK}/gfx/graphics.bin.extra')
    out = {'wrestlers': []}
    for spec in args.wrestlers:
        name, duo_w, rod_w, rod_path = spec.split(':', 3)
        duo_w, rod_w = int(duo_w), int(rod_w)
        pairs, _, duo_frames = read_pairs(f'frames/{name}.txt')
        now = {d: {'rod': r, 'mirror': m, 'dx': dx, 'dy': dy} for d, r, m, dx, dy, _ in pairs}
        rod_lib = json.load(open(rod_path))['wrestlers'][str(rod_w)]
        rod_frames = {key(fr['pieces']): fr['pieces'] for fr in rod_lib}
        rod_keys = list(rod_frames)
        rod_masks = {m: np.stack([rm.mask(rod_frames[k], m) for k in rod_keys]).reshape(len(rod_keys), -1)
                     .astype(np.float32) for m in (False, True)}
        rod_area = rod_masks[False].sum(axis=1)
        # The flagged pairs, the most drawn first, and why
        flagged = []
        for line in open(f'frames/flagged/{name}.txt'):
            m = re.match(r'duo (\w+) -> rod (\w+)\s+x(\d+): (.*)', line.strip())
            if m and m.group(1) in now:
                flagged.append((m.group(1), int(m.group(3)), m.group(4)))
        total, kept, seen = sum(f[1] for f in flagged), [], 0
        for f in flagged:
            if seen >= args.share * total:
                break
            kept.append(f)
            seen += f[1]
        follows = duo_lib['follows'].get(str(duo_w), {})
        before = {}
        for a, nexts in follows.items():
            for b, n in nexts.items():
                before.setdefault(b, {})[a] = n
        duo_pal, rod_pal = palette(data, duo_w), palette(data, rod_w)
        atlas = Atlas()

        def duo_sprite(k):
            return atlas.add('d' + k, duo_paint.paint(duo_frames[k], duo_pal)) if k in duo_frames else False

        def rod_sprite(k):
            return atlas.add('r' + k, rod_paint.paint(rod_frames[k], rod_pal)) if k in rod_frames else False

        items = []
        for d, n, why in kept:
            if not duo_sprite(d):
                continue
            # (the next best, but no two alike: a frame's variants that differ only in a small piece look the same)
            cands, shapes = [], []
            for c in [now[d]] + candidates(dm, rm, rod_keys, rod_masks, rod_area, duo_frames[d], 120):
                if c['rod'] not in rod_frames:
                    continue
                look = np.roll(np.roll(rm.mask(rod_frames[c['rod']], c['mirror']), c['dy'] // Masks.SCALE, axis=0),
                               c['dx'] // Masks.SCALE, axis=1)
                if any((look & s).sum() >= 0.85 * (look | s).sum() for s in shapes) or not rod_sprite(c['rod']):
                    continue
                shapes.append(look)
                cands.append(c)
                if len(cands) == args.candidates:
                    break

            def around(table):
                best = sorted(table.get(d, {}).items(), key=lambda kv: -kv[1])
                for k, _ in best:
                    if k in now and duo_sprite(k) and rod_sprite(now[k]['rod']):
                        return {'duo': k, **now[k]}
                return None
            items.append({'duo': d, 'drawn': n, 'why': why, 'cands': cands, 'before': around(before),
                          'after': around(follows)})
        places = atlas.save(os.path.join(args.out, f'atlas-{name}.png'))
        out['wrestlers'].append({'name': name, 'title': NAMES.get(rod_w, name), 'template': TEMPLATES.get(duo_w, ''),
                                 'flagged': len(flagged), 'shown': len(items), 'share': round(seen / max(total, 1), 3),
                                 'atlas': f'atlas-{name}.png', 'sprites': places, 'items': items})
        print(f'{name}: {len(items)} of {len(flagged)} flagged pairs ({100 * seen / max(total, 1):.0f}% of their draws), '
              f'{len(places)} sprites')
    with open(os.path.join(args.out, 'data.json'), 'w') as f:
        json.dump(out, f, separators=(',', ':'))
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'review.html'),
                os.path.join(args.out, 'index.html'))


if __name__ == '__main__':
    main()
