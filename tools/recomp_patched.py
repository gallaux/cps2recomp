#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""Translates what a game's patched sets change (games/<id>/patched/*.cfg), beside the game's own program.

  recomp_patched.py GAME --dump PORT --rom ROM --sets FOLDER   write each set's deciphered program (work/GAME/patched/NAME/)
                                                               from the sets found below FOLDER; exits with 10 if any is new
  recomp_patched.py GAME --missing WORK                        say which latest releases have no translation there
  recomp_patched.py GAME                                       translate those: work/GAME/gen/patched_*.cpp

The game's translation stays as it is for every set. For a patched one there is, besides it (runtime/native.h, PatchedCode):

  blocks   the code the patch adds where the game's own set has none, cut into blocks as recomp.py does
  tails    the rest of a block of the game's own, translated from the patched program: from the first instruction the
           patch changed in it, and from each place inside it that the patch's code goes or comes back to

A block of the game's looks at the time where it starts and nowhere else, and that stays so with a patched set: a tail has no
look at the time. So the set runs as --cpu blocks has it, which is what it is checked against.

A CPS+ set's second program ROM (program.bin.window) is all code the patch adds, at the places the 68000 sees it: A00000 on.

What is reached by computed jumps is found by runs, as the game's own code is (tools/explore_patched.sh), and kept in
games/GAME/patched/NAME.entries.txt (and .z80 beside it): addresses only.
"""

import argparse
import os
import re
import subprocess
import sys
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gamecfg  # noqa: E402
import m68k  # noqa: E402
import recomp  # noqa: E402


def read_entries(path):
    if not os.path.exists(path):
        return []
    lines = (line.split("#")[0].strip() for line in open(path))
    return [int(line, 16) for line in lines if line]


def write_if_changed(path, text):
    if not os.path.exists(path) or open(path).read() != text:
        with open(path, "w") as f:
            f.write(text)


def configs(game):
    folder = os.path.join(gamecfg.ROOT, "games", game, "patched")
    return [(os.path.basename(path)[:-len(".cfg")], gamecfg.read(path)) for path in gamecfg.patched_files(folder)]


def parent(game, rom):
    """The game's own set as a .zip, which is how a split set's other files are looked for beside it: a folder of files
    packed (not compressed) once"""
    if os.path.isfile(rom):
        return rom
    path = os.path.join("work", game, "patched", gamecfg.load(game)["rom_set"] + ".zip")
    if not os.path.exists(path):
        with zipfile.ZipFile(path + ".part", "w") as z:
            for name in sorted(os.listdir(rom)):
                if os.path.isfile(os.path.join(rom, name)):
                    z.write(os.path.join(rom, name), name)
        os.replace(path + ".part", path)
    return path


def dump(game, port, rom, folder):
    """Each set's deciphered program, as the port writes it, for the sets whose files are below the folder"""
    zips = {}
    os.makedirs(os.path.join("work", game, "patched"), exist_ok=True)
    for where, _, names in os.walk(folder):
        for name in names:
            if name.endswith(".zip"):
                zips.setdefault(name[:-len(".zip")], []).append(os.path.join(where, name))
    fresh = False
    for name, cfg in configs(game):
        want = {word.lower() for word in re.findall(r":([0-9a-fA-F]{8})", cfg["program"])}
        place = os.path.join("work", game, "patched", name)
        note = os.path.join(place, "made_from.txt")
        plus = cfg.get("board", "").startswith("cpsplus")
        if os.path.exists(note) and open(note).read() == cfg["program"] and \
                (not plus or os.path.exists(os.path.join(place, "program.bin.window"))):
            continue
        stock = {word.lower() for word in re.findall(r":([0-9a-fA-F]{8})", gamecfg.load(game)["program"])}
        found = None
        for path in sorted(p for n in [cfg["rom_set"]] + cfg.get("also_named", "").split() for p in zips.get(n, [])):
            try:
                there = {"%08x" % one.CRC for one in zipfile.ZipFile(path).infolist()}
            except zipfile.BadZipFile:
                continue
            if want <= there | stock:
                found = path
                break
        if not found:
            if not gamecfg.older_release(name + ".cfg"):
                print("recomp_patched: %s: not found below %s: it plays in part on the interpreter" % (name, folder))
            continue
        # (the set, and the game's own beside it by its name, where a split set's other files are looked for)
        roms = os.path.join(place, "rom")
        os.makedirs(roms, exist_ok=True)
        for link, target in ((cfg["rom_set"] + ".zip", found), (gamecfg.load(game)["rom_set"] + ".zip", parent(game, rom))):
            link = os.path.join(roms, link)
            if os.path.islink(link):
                os.remove(link)
            os.symlink(os.path.abspath(target), link)
        program = os.path.join(place, "program.bin")
        done = subprocess.run([port, "--headless", "--rom", os.path.join(roms, cfg["rom_set"] + ".zip"), "--dump-program", program],
                              capture_output=True, text=True)
        if done.returncode or not os.path.exists(program + ".crc"):
            sys.exit("recomp_patched: %s: the port did not write its program:\n%s" % (name, done.stderr[-2000:]))
        write_if_changed(note, cfg["program"])
        print("recomp_patched: %s: from %s" % (name, found))
        fresh = True
    return fresh


class Stock:
    """The game's own translation, as recomp.py left it in gen/"""
    def __init__(self, work):
        gen = os.path.join(work, "gen")
        self.mem = open(os.path.join(work, "program.bin"), "rb").read()
        self.starts, self.covered = {}, set()
        for line in open(os.path.join(gen, "blocks.txt")):
            start, end = (int(word, 16) for word in line.split())
            self.starts[start] = end
            self.covered.update(range(start, end, 2))
        self.patches = {int(word, 16) for word in open(os.path.join(gen, "patches.txt")).read().split()}
        watches = os.path.join(gen, "video_watches.txt")
        self.watches = {int(word, 16) for word in open(watches).read().split()} if os.path.exists(watches) else set()

    def inside(self, addr):
        return addr in self.covered and addr not in self.starts


def program_of(path):
    """(a patched set's program as the 68000 sees it, where in that there is any: [(start, end)]). A CPS+'s plain program is at
    A00000, and past its 4 MB at E00000 and 500000 (machine/romset.h, PlusWindowAt, has the same)"""
    mem = open(path, "rb").read()
    regions = [(0, len(mem))]
    if os.path.exists(path + ".window"):
        window = open(path + ".window", "rb").read()
        whole = bytearray(0x1000000)
        whole[:len(mem)] = mem
        for at, start, end in ((0xA00000, 0, 0x400000), (0xE00000, 0x400000, 0x5F0000), (0x500000, 0x600000, 0x700000)):
            part = window[start:end]
            if part:
                whole[at:at + len(part)] = part
                regions.append((at, at + len(part)))
        mem = bytes(whole)
    return mem, regions


def find(stock, mem, entries, regions):
    """(tails: {address: its instructions}, the new code's instructions, its block starts, its call targets)"""
    limit = len(mem) - 16
    tails, insns, starts, calls = {}, {}, set(), set()
    work = []

    def reach(addr):
        if addr & 1 or addr in stock.starts or not any(start <= addr < end - 16 for start, end in regions):
            return
        if stock.inside(addr):
            if addr not in tails:
                tails[addr] = None
                work.append(addr)
        elif addr not in starts:
            starts.add(addr)
            work.append(addr)

    # (the first instruction in each block of the game's that any patched set changes: its translation hands over there,
    # whichever set is played, so a set that leaves the block alone has the rest of it here too)
    for start, end in stock.starts.items():
        addr = start
        while addr < end:
            length = m68k.decode(stock.mem, addr).length
            if addr in stock.patches or stock.mem[addr:addr + length] != mem[addr:addr + length]:
                # (a block that starts with it hands over too, once it has looked at the time)
                if addr not in tails:
                    tails[addr] = None
                    work.append(addr)
                break
            addr += length
    for entry in entries:
        reach(entry)
    seen_tables = set()
    while True:
        while work:
            head = work.pop()
            tail = head in tails
            own = []
            addr = head
            while tail or addr not in insns:
                insn = m68k.decode(mem, addr)
                own.append(insn)
                if not tail:
                    insns[addr] = insn
                nxt = addr + insn.length
                if insn.flow in ("cond", "dbcc", "branch", "call"):
                    reach(insn.target)
                    if insn.flow == "call" and insn.target not in stock.covered and insn.target < limit:
                        calls.add(insn.target)
                if insn.flow in ("call", "calli", "end"):
                    reach(nxt)
                if insn.flow not in ("next", "cond", "dbcc") or nxt >= limit:
                    break
                if not stock.inside(nxt) if tail else nxt in stock.covered:
                    reach(nxt)
                    break
                addr = nxt
            if tail:
                tails[head] = own
        every = dict(insns)
        for own in tails.values():
            every.update((insn.addr, insn) for insn in own)
        fresh = [t for t in recomp.find_tables(mem, every, limit) if t not in seen_tables]
        if not fresh:
            return tails, insns, starts, calls
        for target in fresh:
            seen_tables.add(target)
            reach(target)


def translate(stock, name, mem, regions, entries, out):
    space = "patched_" + re.sub(r"\W", "_", name)
    tails, insns, starts, calls = find(stock, mem, entries, regions)
    blocks = recomp.make_blocks(insns, starts)
    routines = recomp.make_routines(blocks, sorted(calls & set(blocks)), sorted(starts))
    head = ["// Generated by cps2recomp/tools/recomp_patched.py from a patched set's program. Not for the repository.",
            '#include "native.h"', "", "using namespace cps2recomp;", "using namespace cps2recomp::native;", "",
            "namespace %s {" % space, ""]
    declared = ["void fn_%06X(M68K &c);" % one for one, _ in routines] + ["void tail_%06X(M68K &c);" % one for one in sorted(tails)]
    files, current = [], []
    for one, members in routines:
        # (a hook may be at any block of these: the game's sources' for this set)
        recomp.emit_routine(current, one, members, blocks, mem, set(members), stock.watches, True)
        if len(current) > recomp.FILE_LINES:
            files.append(current)
            current = []
    for one in sorted(tails):
        block = recomp.Block(one)
        block.insns = tails[one]
        block.end = block.insns[-1].addr + block.insns[-1].length
        block.routine = one
        recomp.emit_routine(current, one, [one], {one: block}, mem, (), stock.watches, True, tail=True)
        if len(current) > recomp.FILE_LINES:
            files.append(current)
            current = []
    files.append(current)
    # (none of a kind: an entry nothing looks at, as C++ has no empty array)
    current += ["extern const NativeEntry kEntries[], kTails[];", "extern const NativeRange kRanges[];", "const NativeEntry kEntries[] = {"]
    current += ["    {0x%X, fn_%06X}," % (a, blocks[a].routine) for a in sorted(blocks)] + ["    {0, nullptr}};", "const NativeRange kRanges[] = {"]
    current += ["    {0x%X, 0x%X}," % (a, blocks[a].end) for a in sorted(blocks)] + ["    {0, 0}};", "const NativeEntry kTails[] = {"]
    current += ["    {0x%X, tail_%06X}," % (a, a) for a in sorted(tails)] + ["    {0, nullptr}};"]
    written = []
    for n, lines in enumerate(files):
        written.append("%s_%03d.cpp" % (space, n))
        write_if_changed(os.path.join(out, written[-1]), "\n".join(head + declared + [""] + lines + ["", "} // namespace " + space]) + "\n")
    by_interp = sum(1 for i in insns.values() if i.interp and not recomp.directly(i, mem, i.addr + i.length))
    print("recomp_patched: %s: %d instructions the patch adds, in %d blocks; %d places inside the game's own blocks; %d left to the interpreter"
          % (name, len(insns), len(blocks), len(tails), by_interp))
    return space, len(blocks), len(tails), written


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("game")
    ap.add_argument("--dump", default=None, help="the port, to write the sets' deciphered programs with")
    ap.add_argument("--rom", default=None, help="the game's own set")
    ap.add_argument("--sets", default=None, help="a folder with the patched sets, anywhere below it")
    ap.add_argument("--missing", default=None, help="the game's work folder: say which sets are not translated there")
    args = ap.parse_args()
    if args.missing:
        table = os.path.join(args.missing, "gen", "patched_table.cpp")
        there = open(table).read() if os.path.exists(table) else ""
        for name, _ in configs(args.game):
            if not gamecfg.older_release(name + ".cfg") and '"%s"' % name not in there:
                print("warning: %s: the patched set %s is not translated (its files are not here): it will run in part on the interpreter"
                      % (args.game, name))
        return
    work = os.path.join("work", args.game)
    if args.dump:
        sys.exit(10 if dump(args.game, args.dump, args.rom, args.sets) else 0)
    gen = os.path.join(work, "gen")
    stock = Stock(work)
    rows, written, spaces, crcs = [], ["patched_table.cpp"], [], set()
    for name, cfg in configs(args.game):
        program = os.path.join(work, "patched", name, "program.bin")
        note = os.path.join(work, "patched", name, "made_from.txt")
        if not os.path.exists(note) or open(note).read() != cfg["program"]:
            continue
        kept = os.path.join(gamecfg.ROOT, "games", args.game, "patched", name + ".entries.txt")
        space, blocks, tails, files = translate(stock, name, *program_of(program), read_entries(kept), gen)
        written += files
        sound = "nullptr"
        if cfg.get("sound_program"):
            entries = os.path.join(work, "patched", name, "entries.txt.z80")
            write_if_changed(entries, "".join("%04X\n" % e for e in sorted(set(
                read_entries(os.path.join(work, "entries.txt.z80")) + read_entries(kept + ".z80")))))
            command = [sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "recompz80.py"), "--program",
                       program + ".z80", "--entries", entries, "--out", gen, "--patched", name]
            if os.path.exists(program + ".z80ops"):
                command += ["--opcodes", program + ".z80ops"]
            subprocess.run(command, check=True)
            written.append(space + "_z80.cpp")
            sound = "&%s::kSound" % space
        crc = open(program + ".crc").read().strip()
        if int(crc, 16) == 0 or crc in crcs:
            sys.exit("recomp_patched: %s: its program's checksum %s is no way to tell it from the other sets" % (name, crc))
        crcs.add(crc)
        spaces.append("namespace %s {\nextern const cps2recomp::NativeEntry kEntries[], kTails[];\nextern const cps2recomp::NativeRange kRanges[];\n%s}"
                      % (space, "extern const cps2recomp::Z80Code kSound;\n" if cfg.get("sound_program") else ""))
        rows.append('    {0x%su, "%s", {%s::kEntries, %d, %s::kRanges, %d, nullptr, 0}, %s::kTails, %d, %s},'
                    % (crc, name, space, blocks, space, blocks, space, tails, sound))
    if rows:
        write_if_changed(os.path.join(gen, "patched_table.cpp"), "\n".join(
            ["// Generated by cps2recomp/tools/recomp_patched.py", '#include "native.h"', '#include "native_z80.h"', ""] + spaces +
            ["", "namespace cps2recomp {", "static const PatchedCode kSets[] = {"] + rows +
            ["};", "const PatchedCodeList kPatchedCode = {kSets, %d};" % len(rows), "} // namespace cps2recomp"]) + "\n")
    for name in os.listdir(gen):
        if name.startswith("patched_") and name.endswith(".cpp") and (not rows or name not in written):
            os.remove(os.path.join(gen, name))


if __name__ == "__main__":
    main()
