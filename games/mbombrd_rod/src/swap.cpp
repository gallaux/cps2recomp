// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: a new wrestler (roster.h) drawn with his own frames. Duo draws him as his
// template, in his slot's object palette; as the board takes the object list (Video::objectsTaken, src/rod.cpp), the
// template's frame is found by its key and the Ring of Destruction frame paired with it drawn in its place, from Ring of
// Destruction's tiles (Video::extraTiles).
//
// The pairs are the files frames/<name>.txt, made into frames.inc (tools/frames.py export); a frame's key is
// frames.py's (key(): its pieces from their top left, whichever way it faces, hashed). Placing it: the template's frame
// as drawn is the paired one of the pairs file, as it is there or mirrored (which, the two keys' ways say), so where its
// anchor (the point on the mat under him) is on the screen follows from its top left piece. The Ring of Destruction
// frame's pieces are drawn from there: mirrored and moved as the pair says, then mirrored again if the template's frame
// was. A frame of the template's not in the pairs is drawn as Duo draws it (in his colours).
//
// A Ring of Destruction frame's pieces are kept in the order its port draws them most (frames.py library), so where they
// overlap the same one is in front.
//
// From the list alone, and the game's RAM (who is a new wrestler): a save state or a frame run again draws the same.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "roster.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace cps2recomp::slammast::family {

namespace {
    struct SwapPiece {
        int16_t x, y;
        uint32_t tile;
        uint16_t attr;
    };
    struct SwapFrame {
        uint16_t first, count;
    };
    struct SwapPair {
        uint32_t key;
        uint8_t turned;
        int16_t x, y, flippedX;
        uint16_t rod;
        uint8_t mirror;
        int8_t dx, dy;
    };
    struct SwapWrestler {
        uint16_t first, count;
    };
#include "frames.inc"

    constexpr int kWrap = 0x200;

    struct Entry {
        int x, y;
        uint16_t tile, attr;
    };

    int Wrapped(int v) {
        v &= kWrap - 1;
        return v >= kWrap / 2 ? v - kWrap : v;
    }

    using Norm = std::array<uint32_t, 4>;
    std::vector<Norm> Normalised(const std::vector<Entry> &es, bool flip) {
        int x0 = 0x7FFFFFFF, y0 = 0x7FFFFFFF;
        std::vector<Entry> ps = es;
        for (Entry &p : ps) {
            if (flip) {
                p.x = -p.x - ObjectWidth(p.attr);
                p.attr ^= 0x20;
            }
            x0 = std::min(x0, p.x);
            y0 = std::min(y0, p.y);
        }
        std::vector<Norm> out;
        for (const Entry &p : ps) {
            out.push_back({static_cast<uint32_t>(p.x - x0) & 0xFFFF, static_cast<uint32_t>(p.y - y0) & 0xFFFF, p.tile & 0xFFFFFu,
                           p.attr & 0xFFE0u});
        }
        std::sort(out.begin(), out.end());
        return out;
    }

    // frames.py's key(), and whether it was taken mirrored
    uint32_t Key(const std::vector<Entry> &es, bool &turned) {
        const std::vector<Norm> plain = Normalised(es, false), flipped = Normalised(es, true);
        turned = !(plain <= flipped);
        uint32_t h = 0x811C9DC5;
        for (const Norm &piece : turned ? flipped : plain) {
            for (uint32_t word : piece) {
                h = (h ^ word) * 0x01000193u;
            }
        }
        return h;
    }

    const SwapPair *Paired(int wrestler, uint32_t key) {
        const SwapWrestler &w = kSwapWrestlers[wrestler];
        const SwapPair *begin = kSwapPairs + w.first, *end = begin + w.count;
        const SwapPair *at = std::lower_bound(begin, end, key, [](const SwapPair &p, uint32_t k) { return p.key < k; });
        return at != end && at->key == key ? at : nullptr;
    }

    struct Out {
        uint16_t words[4];
        uint32_t mark;
    };
} // namespace

// The continue screen (Duo's main task's step 18): Duo draws the beaten wrestler in a frame of its own (no pair has it),
// in his slot's colours. A new wrestler is drawn there as his own: his stance (kSwapStance) standing where the template
// stood (the middle of his pieces, their foot), from Ring of Destruction's tiles.
void ContinueFrames(uint16_t *list, int &last, uint32_t *marks) {
    if (Ram16(kStepAt) != kStepContinue) {
        return;
    }
    for (int slot = 0; slot < kSlots; slot++) {
        const int who = RodWrestler(slot);
        if (who < kFirstNew || who >= kRodWrestlers) {
            continue;
        }
        const int count = std::min(last / 4 + 1, kEntries);
        int x0 = 1 << 20, x1 = -(1 << 20), y1 = -(1 << 20);
        std::vector<int> his;
        for (int n = 0; n < count && (list[n * 4 + 3] & 0xFF00) != 0xFF00; n++) {
            if ((list[n * 4 + 3] & 0x1F) != slot || list[n * 4 + 2] == 0) {
                continue;
            }
            // (across from his first piece, so that pieces either side of the list's wrap at 200 are side by side)
            const int x = his.empty() ? list[n * 4] & 0x1FF
                                      : (list[his.front() * 4] & 0x1FF) + Wrapped(list[n * 4] - list[his.front() * 4]);
            const int y = list[n * 4 + 1] & 0x1FF;
            const uint16_t attr = list[n * 4 + 3];
            x0 = std::min(x0, x);
            x1 = std::max(x1, x + ObjectWidth(attr));
            y1 = std::max(y1, y + 16 * (((attr >> 12) & 0xF) + 1));
            his.push_back(n);
        }
        if (his.empty()) {
            continue;
        }
        // (his entries out; his stance's pieces in the first one's place, front first)
        std::vector<Out> out;
        const SwapFrame &frame = kSwapFrames[kSwapStance[who - 10]];
        // (kept in his box, the continue's picture of a locker room, 16-160 across on the left, 224-368 on the right:
        // a stance wider than the template's, as Black Widow's, stood out of it)
        int middle = (x0 + x1) / 2, lo = 1 << 20, hi = -(1 << 20);
        for (int k = 0; k < frame.count; k++) {
            const SwapPiece &p = kSwapPieces[frame.first + k];
            lo = std::min(lo, static_cast<int>(p.x));
            hi = std::max(hi, p.x + ObjectWidth(p.attr));
        }
        const int boxLeft = (middle - kObjectX < 192 ? 16 : 224) + kObjectX, boxRight = boxLeft + 144;
        if (hi - lo <= boxRight - boxLeft) {
            middle = std::max(middle, boxLeft - lo);
            middle = std::min(middle, boxRight - hi);
        }
        for (int k = frame.count - 1; k >= 0; k--) {
            const SwapPiece &p = kSwapPieces[frame.first + k];
            Out o;
            o.words[0] = static_cast<uint16_t>((middle + p.x) & 0x1FF);
            o.words[1] = static_cast<uint16_t>((y1 + p.y) & 0x1FF);
            o.words[2] = static_cast<uint16_t>(p.tile & 0xFFFF);
            o.words[3] = static_cast<uint16_t>((p.attr & ~0x1F) | slot);
            o.mark = Video::kExtraTile | p.tile;
            out.push_back(o);
        }
        std::vector<Out> rebuilt;
        for (int n = 0; n < count && (list[n * 4 + 3] & 0xFF00) != 0xFF00; n++) {
            if (n == his.front()) {
                rebuilt.insert(rebuilt.end(), out.begin(), out.end());
            }
            if (std::find(his.begin(), his.end(), n) == his.end()) {
                rebuilt.push_back({{list[n * 4], list[n * 4 + 1], list[n * 4 + 2], list[n * 4 + 3]}, marks[n]});
            }
        }
        const int kept = std::min(static_cast<int>(rebuilt.size()), kEntries - 1);
        for (int n = 0; n < kept; n++) {
            for (int w = 0; w < 4; w++) {
                list[n * 4 + w] = rebuilt[static_cast<size_t>(n)].words[w];
            }
            marks[n] = rebuilt[static_cast<size_t>(n)].mark;
        }
        for (int n = kept; n < kEntries; n++) {
            marks[n] = 0;
        }
        list[kept * 4 + 3] = 0xFF00;
        last = (kept - 1) * 4;
    }
}

void SwapFrames(uint16_t *list, int &last, uint32_t *marks) {
    const int count = std::min(last / 4 + 1, kEntries);
    int newIn[kSlots];
    bool any = false;
    for (int slot = 0; slot < kSlots; slot++) {
        newIn[slot] = NewWrestlerIn(slot);
        any = any || newIn[slot] >= 0;
    }
    if (!any) {
        std::fill(marks, marks + kEntries, 0u);
        return;
    }
    // Each new wrestler's entries (his palette, a tile), and where they are from the middle of them
    std::vector<int> mine[kSlots];
    for (int n = 0; n < count; n++) {
        const uint16_t attr = list[n * 4 + 3];
        if ((attr & 0xFF00) == 0xFF00) {
            break;
        }
        const int palette = attr & 0x1F;
        if (palette < kSlots && newIn[palette] >= 0 && list[n * 4 + 2] != 0) {
            mine[palette].push_back(n);
        }
    }
    std::vector<Out> replaced[kSlots];
    std::vector<bool> gone(static_cast<size_t>(count), false);
    std::vector<int> holder(static_cast<size_t>(count), -1); // (where a new wrestler's pieces go: his front piece's place)
    for (int slot = 0; slot < kSlots; slot++) {
        if (mine[slot].empty()) {
            continue;
        }
        std::vector<int> xs, ys;
        for (int n : mine[slot]) {
            xs.push_back(list[n * 4] & 0x1FF);
            ys.push_back(list[n * 4 + 1] & 0x1FF);
        }
        std::vector<int> sx = xs, sy = ys;
        std::sort(sx.begin(), sx.end());
        std::sort(sy.begin(), sy.end());
        const int mx = sx[sx.size() / 2], my = sy[sy.size() / 2];
        std::vector<Entry> drawn;
        std::vector<int> used;
        for (size_t k = 0; k < mine[slot].size(); k++) {
            const int dx = Wrapped(xs[k] - mx), dy = Wrapped(ys[k] - my);
            if (std::abs(dx) >= 144 || std::abs(dy) >= 160) {
                continue; // (as the library leaves out what is far from him)
            }
            const int n = mine[slot][k];
            drawn.push_back({mx + dx, my + dy, list[n * 4 + 2], list[n * 4 + 3]});
            used.push_back(n);
        }
        if (drawn.empty()) {
            continue;
        }
        bool turned = false;
        const SwapPair *pair = Paired(newIn[slot], Key(drawn, turned));
        if (!pair) {
            continue;
        }
        const bool sameWay = turned == (pair->turned != 0);
        int minX = 0x7FFFFFFF, minY = 0x7FFFFFFF;
        for (const Entry &e : drawn) {
            minX = std::min(minX, e.x);
            minY = std::min(minY, e.y);
        }
        const int anchorX = minX - (sameWay ? pair->x : pair->flippedX), anchorY = minY - pair->y;
        const SwapFrame &frame = kSwapFrames[pair->rod];
        for (int k = frame.count - 1; k >= 0; k--) { // (kept back to front; a CPS-1's list has the front one first)
            const SwapPiece &p = kSwapPieces[frame.first + k];
            int x = p.x, y = p.y;
            uint16_t attr = p.attr;
            if (pair->mirror) {
                x = -x - ObjectWidth(attr);
                attr ^= 0x20;
            }
            x += pair->dx;
            y += pair->dy;
            if (!sameWay) {
                x = -x - ObjectWidth(attr);
                attr ^= 0x20;
            }
            Out o;
            o.words[0] = static_cast<uint16_t>((anchorX + x) & 0x1FF);
            o.words[1] = static_cast<uint16_t>((anchorY + y) & 0x1FF);
            o.words[2] = static_cast<uint16_t>(p.tile & 0xFFFF);
            o.words[3] = static_cast<uint16_t>((attr & ~0x1F) | slot);
            o.mark = Video::kExtraTile | p.tile;
            replaced[slot].push_back(o);
        }
        for (int n : used) {
            gone[static_cast<size_t>(n)] = true;
        }
        holder[static_cast<size_t>(*std::min_element(used.begin(), used.end()))] = slot;
    }
    // The list made again: the others' entries as they were, each new wrestler's pieces in place of his own
    std::vector<Out> out;
    for (int n = 0; n < count; n++) {
        const uint16_t attr = list[n * 4 + 3];
        if (holder[static_cast<size_t>(n)] >= 0) {
            const std::vector<Out> &pieces = replaced[holder[static_cast<size_t>(n)]];
            out.insert(out.end(), pieces.begin(), pieces.end());
            continue;
        }
        if ((attr & 0xFF00) == 0xFF00) {
            break;
        }
        if (!gone[static_cast<size_t>(n)]) {
            // (one of a new wrestler's left as Duo drew it, his template's picture: in the template's colours, not his)
            const int set = attr & 0x1F;
            const uint16_t own = set < kSlots && newIn[set] >= 0 && list[n * 4 + 2] != 0
                                     ? static_cast<uint16_t>((attr & ~0x1F) | kTemplateColours[set])
                                     : attr;
            out.push_back({{list[n * 4], list[n * 4 + 1], list[n * 4 + 2], own}, 0});
        }
    }
    const int kept = std::min(static_cast<int>(out.size()), kEntries - 1);
    for (int n = 0; n < kept; n++) {
        for (int w = 0; w < 4; w++) {
            list[n * 4 + w] = out[static_cast<size_t>(n)].words[w];
        }
        marks[n] = out[static_cast<size_t>(n)].mark;
    }
    for (int n = kept; n < kEntries; n++) {
        marks[n] = 0;
    }
    list[kept * 4 + 3] = 0xFF00; // (the list's end)
    last = (kept - 1) * 4;
}

} // namespace cps2recomp::slammast::family
