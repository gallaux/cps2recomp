#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2027 Tommy McLeroy. Part of cps2recomp.
"""The README's picture of every game's title screen (docs/screenshots/titles.jpg), from the title pictures its tables
of games already show, in their order. A title two games share is there once. Run it after adding a game:

  tools/make_titles.py            (needs ImageMagick's magick)
"""
import pathlib
import re
import subprocess

ROOT = pathlib.Path(__file__).resolve().parent.parent
TILE, COLUMNS = (320, 240), 7


def sheet(pictures, out, tile, columns, gap=8, back="#0B0B14"):
    """One picture of them all, `columns` to a row, the last row centred. Each is (file, width, height), drawn at that
    size in the middle of its tile."""
    tw, th = tile
    rows = -(-len(pictures) // columns)
    width, height = columns * (tw + gap) + gap, rows * (th + gap) + gap
    args = ["magick", "-size", f"{width}x{height}", f"xc:{back}"]
    for n, (file, w, h) in enumerate(pictures):
        row, col = divmod(n, columns)
        here = min(columns, len(pictures) - row * columns)
        left = (width - here * (tw + gap) + gap) // 2 + col * (tw + gap)
        args += ["(", str(file), "-alpha", "off", "-resize", f"{w}x{h}!", ")", "-geometry",
                 f"+{left + (tw - w) // 2}+{gap + row * (th + gap) + (th - h) // 2}", "-composite"]
    subprocess.run(args + ["-strip", "-quality", "88", str(out)], check=True)
    print(f"make_titles: {out}: {len(pictures)} titles, {width}x{height}")


def main():
    readme = (ROOT / "README.md").read_text()
    rows = re.findall(r'^\| <a href="games/[^"]+"><img src="([^"]+)" (?:width|height)=', readme, re.M)
    pictures = []
    for name in dict.fromkeys(rows):
        file = ROOT / name
        w, h = map(int, subprocess.run(["magick", "identify", "-format", "%w %h", str(file)], check=True,
                                       capture_output=True, text=True).stdout.split())
        # (the board's monitor is 4:3, on its side for the vertical games)
        pictures.append((file, *(TILE if w > h else (TILE[1] * 3 // 4, TILE[1]))))
    sheet(pictures, ROOT / "docs/screenshots/titles.jpg", TILE, COLUMNS)


main()
