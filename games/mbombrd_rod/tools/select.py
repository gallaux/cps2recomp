#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Muscle Bomber Duo x Ring of Destruction's player select (src/select.cpp): Ring of Destruction's big portraits, taken
# from its own port's player select, made into src/select.inc.
#
#   select.py OUT.inc DUMP0 ... DUMP13 [--second SECOND0 ... SECOND13]
#       DUMPn: a --dump-ram of Ring of Destruction's port (build/ringdest) with player 1's cursor on wrestler n (Biff 0 ...
#       Ortega 13), its .objects, .regs and .video. Its portrait is the object entries left of x 200 between lines 50
#       and 190 (not the font's letters, 0F400-0F45F; not the light on the globe, 0AE11 and 0D87E): blocks of tiles in
#       object colour sets 0-3, whose colours are the dump's. Kept: their top 64 lines (head and chest: four players'
#       portraits and the grid share Duo's screen), from the portrait's top left (8, 64).
#       SECONDn: the same with player 2 on wrestler n too: his portrait's colours (object colour sets 16-19), the second
#       colours, for a wrestler chosen twice.
import struct
import sys

TOP, LEFT, HEIGHT = 64, 8, 64


def portrait(dump):
    o = open(dump + '.objects', 'rb').read()
    pieces = []
    for n in range(0, len(o), 8):
        x, y, t, a = struct.unpack('>4H', o[n:n + 8])
        if y >= 0x8000 or a >= 0xFF00:
            break
        x, tile = x & 0x3FF, t + ((y & 0x6000) << 3)
        y &= 0x3FF
        if x >= 200 or not 50 <= y < 190 or 0xF400 <= tile < 0xF460 or tile in (0xAE11, 0xD87E):
            continue
        ny = ((a >> 12) & 0xF) + 1
        keep = min(ny, (TOP + HEIGHT - y + 15) // 16)  # (rows of tiles still above the line)
        if keep <= 0 or (a & 0x1F) > 3:
            continue
        if keep < ny:
            if a & 0x40:  # (turned upside down: the rows shown last are the tile's first)
                tile += 0x10 * (ny - keep)
            a = (a & ~0xF000) | ((keep - 1) << 12)
        pieces.append((x - LEFT, y - TOP, tile, a))
    r = struct.unpack('<70H', open(dump + '.regs', 'rb').read())
    v = open(dump + '.video', 'rb').read()
    base = (r[5] * 256) & 0x3FC00
    colours = [[struct.unpack('>H', v[base + (p * 16 + k) * 2:][:2])[0] for k in range(16)] for p in range(20)]
    return pieces, colours


def main():
    out, args = sys.argv[1], sys.argv[2:]
    dumps, seconds = (args[:args.index('--second')], args[args.index('--second') + 1:]) if '--second' in args else (args, [])
    lines = ['// SPDX-License-Identifier: GPL-3.0-only', '// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.', '// Muscle Bomber Duo x Ring of Destruction: Ring of Destruction\'s player select portraits (made by',
             '// tools/select.py from its port\'s player select; do not edit)', '']
    pool, index, colours, font = [], [], [], None
    for dump in dumps:
        pieces, c = portrait(dump)
        index.append((len(pool), len(pieces)))
        pool.extend(pieces)
        colours.append(c[:4])
        font = font or c[9]
    lines.append('// Each portrait\'s blocks: x, y from its top left, tile, attributes (the colour set 0-3 of its four)')
    lines.append(f'inline constexpr SelectPiece kSelectPieces[{len(pool)}] = {{')
    lines += [f'    {{{x}, {y}, 0x{t:05X}, 0x{a:04X}}},' for x, y, t, a in pool]
    lines += ['};', 'inline constexpr SelectPortrait kSelectPortraits[14] = {']
    lines += [f'    {{{a}, {n}}},' for a, n in index]
    lines += ['};', '// ... their four colour sets', 'inline constexpr uint16_t kSelectColours[14][4][16] = {']
    for c in colours:
        lines.append('    {' + ', '.join('{' + ', '.join(f'0x{v:04X}' for v in p) + '}' for p in c) + '},')
    if seconds:
        lines += ['};', '// ... and the second colours (player 2\'s, the same wrestler as player 1\'s)',
                  'inline constexpr uint16_t kSelectSecond[14][4][16] = {']
        for dump in seconds:
            c = portrait(dump)[1][16:20]
            lines.append('    {' + ', '.join('{' + ', '.join(f'0x{v:04X}' for v in p) + '}' for p in c) + '},')
    lines += ['};', '// The colours of its font (the names), its object colour set 9',
              'inline constexpr uint16_t kSelectFontColours[16] = {' + ', '.join(f'0x{v:04X}' for v in font) + '};', '']
    with open(out, 'w', newline='\n') as f:
        f.write('\n'.join(lines))
    print(f'{len(pool)} blocks for {len(dumps)} portraits')


if __name__ == '__main__':
    main()
