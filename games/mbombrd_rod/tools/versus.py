#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Muscle Bomber Duo x Ring of Destruction's versus screen (src/versus.cpp): Ring of Destruction's versus portraits
# (without their autographs), taken from its own port's versus screen, made into src/versus.inc.
#
#   versus.py OUT.inc DUMP0 ... DUMP13
#       DUMPn: a --dump-ram of Ring of Destruction's port (build/ringdest) on its versus screen, player 1 having picked
#       wrestler n (Biff 0 ... Ortega 13): its .objects, .regs and .video. His portrait is on the left: the object entries
#       in colour sets 0-3 left of x 200 (x past 512 is left of the screen's edge), from the portrait's top left (8, 48).
#       Their colours the dump's.
import struct
import sys

LEFT, TOP = 8, 48


def entries(dump):
    o = open(dump + '.objects', 'rb').read()
    out = []
    for n in range(0, len(o), 8):
        x, y, t, a = struct.unpack('>4H', o[n:n + 8])
        if y >= 0x8000 or a >= 0xFF00:
            break
        x &= 0x3FF
        x = x - 0x400 if x >= 0x200 else x
        out.append((x, y & 0x3FF, t + ((y & 0x6000) << 3), a))
    return out


def colours(dump):
    r = struct.unpack('<70H', open(dump + '.regs', 'rb').read())
    v = open(dump + '.video', 'rb').read()
    base = (r[5] * 256) & 0x3FC00
    return [[struct.unpack('>H', v[base + (p * 16 + k) * 2:][:2])[0] for k in range(16)] for p in range(32)]


def main():
    out, dumps = sys.argv[1], sys.argv[2:]
    pool, portraits, cols = [], [], []
    for dump in dumps:
        es = [e for e in entries(dump) if e[0] < 200 and 30 <= e[1] < 200]
        mine = [(x - LEFT, y - TOP, t, a) for x, y, t, a in es if (a & 0x1F) <= 3 and t]
        portraits.append((len(pool), len(mine)))
        pool += mine
        c = colours(dump)
        cols.append(c[:4])
    lines = ['// SPDX-License-Identifier: GPL-3.0-only', '// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.', '// Muscle Bomber Duo x Ring of Destruction: Ring of Destruction\'s versus portraits (made by',
             '// tools/versus.py from its port\'s versus screen; do not edit)', '',
             '// Each portrait\'s blocks: x, y from its top left, tile, attributes (the colour set 0-3 of its four)',
             f'inline constexpr VersusPiece kVersusPieces[{len(pool)}] = {{']
    lines += [f'    {{{x}, {y}, 0x{t:05X}, 0x{a:04X}}},' for x, y, t, a in pool]
    lines += ['};', 'inline constexpr VersusRange kVersusPortraits[14] = {']
    lines += [f'    {{{a}, {n}}},' for a, n in portraits]
    lines += ['};', '// The portraits\' four colour sets', 'inline constexpr uint16_t kVersusColours[14][4][16] = {']
    for c in cols:
        lines.append('    {' + ', '.join('{' + ', '.join(f'0x{v:04X}' for v in p) + '}' for p in c) + '},')
    lines += ['};', '']
    with open(out, 'w', newline='\n') as f:
        f.write('\n'.join(lines))
    print(f'{len(pool)} blocks for {len(dumps)} portraits')


if __name__ == '__main__':
    main()
