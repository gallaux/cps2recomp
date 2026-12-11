// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: the colours of a wrestler chosen more than once. Duo lets all four players
// take the same one, and has four sets of colours for each (decided 2026-12-10):
// - His first copy (the lowest slot with him) Ring of Destruction's colours; the second its second colours (its own
//   player 2's: the sprites' second palette, the portraits' and panel faces' player 2 sets).
// - The third and fourth Duo's own colours for him (his costume's: the pens that are skin in Ring of Destruction's
//   first colours keep them, so every copy's skin, and fair hair, is the same) (Duo's loader, 009AD0: a bank of 400 hex for each of its four
//   copies, the pointers at 182850 + 4 * (copy + 2), a wrestler's row 32 bytes each, from the table at 9B1A), the two of
//   its four most unlike Ring of Destruction's two and each other; or, when none is unlike enough (and for the four
//   Duo has not), Ring of Destruction's first colours turned round the colour wheel (a third and two thirds of the way).
// - Their portraits and faces (Ring of Destruction's pictures, whose pens are not the sprite's) coloured to match the
//   sprite: each of their pens takes, from the sprite's pen nearest it in Ring of Destruction's first colours, the colour
//   the copy gives that pen (its own shading kept), where the copy changes it (his costume and hair; not his skin).
// The turn, where it is made, turns the pens Ring of Destruction's own second colours change from its first.
// A slot's copy is counted over all four slots' wrestlers, in play or not, so it holds through the match.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace cps2recomp::slammast::family {

namespace {
    constexpr int kCopies = 4, kPens = 15;
    constexpr uint32_t kRodColours = 0x17CE0A; // (src/rod.cpp's: ten sets a wrestler, the first two his own)
    constexpr int kRodPalettes = 10;
    constexpr uint32_t kDuoBanks = 0x182850, kDuoRows = 0x9B1A;
    constexpr double kUnlike = 3.0; // (a set's colours this far from another's, on average, of 45: unlike it)

    bool g_ready = false;
    uint16_t g_sprite[kRodWrestlers][kCopies][16];

    struct Hsv {
        double h, s, v;
    };
    Hsv ToHsv(uint16_t c) {
        const double r = ((c >> 8) & 0xF) / 15.0, g = ((c >> 4) & 0xF) / 15.0, b = (c & 0xF) / 15.0;
        const double hi = std::fmax(r, std::fmax(g, b)), lo = std::fmin(r, std::fmin(g, b)), d = hi - lo;
        double h = 0;
        if (d > 0) {
            h = hi == r ? std::fmod((g - b) / d, 6.0) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4;
            h *= 60;
            if (h < 0) {
                h += 360;
            }
        }
        return {h, hi > 0 ? d / hi : 0, hi};
    }
    uint16_t FromHsv(Hsv x, uint16_t top) {
        const double c = x.v * x.s, hh = std::fmod(x.h, 360.0) / 60, m = x.v - c;
        const double k = c * (1 - std::fabs(std::fmod(hh, 2.0) - 1));
        double r = 0, g = 0, b = 0;
        switch (static_cast<int>(hh)) {
        case 0: r = c, g = k; break;
        case 1: r = k, g = c; break;
        case 2: g = c, b = k; break;
        case 3: g = k, b = c; break;
        case 4: r = k, b = c; break;
        default: r = c, b = k; break;
        }
        auto q = [&](double v) { return static_cast<uint16_t>(std::lround((v + m) * 15)); };
        return static_cast<uint16_t>(top | q(r) << 8 | q(g) << 4 | q(b));
    }
    uint16_t Turned(uint16_t c, double turn) {
        Hsv x = ToHsv(c);
        if (turn == 0 || x.s < 0.15) {
            return c;
        }
        x.h = std::fmod(x.h + turn + 360, 360.0);
        return FromHsv(x, static_cast<uint16_t>(c & 0xF000));
    }
    double Distance(const uint16_t *a, const uint16_t *b) {
        double sum = 0;
        for (int k = 1; k < kPens; k++) {
            for (int s = 0; s <= 8; s += 4) {
                sum += std::abs(((a[k] >> s) & 0xF) - ((b[k] >> s) & 0xF));
            }
        }
        return sum / (kPens - 1);
    }
    // A skin pen (a reddish orange to a fair yellow, neither grey nor a full colour, not dark): kept in every copy
    bool Skin(uint16_t c) {
        const Hsv x = ToHsv(c);
        return (x.h <= 50 || x.h >= 345) && x.s >= 0.12 && x.s <= 0.85 && x.v >= 0.3;
    }
    // A pen a copy's colours give another colour: its hue moved well round (both coloured), or a grey made a colour or
    // a colour grey; not a shade of the same (Duo's skin is not quite Ring of Destruction's)
    bool Recoloured(uint16_t from, uint16_t to) {
        const Hsv a = ToHsv(from), b = ToHsv(to);
        if (a.s >= 0.3 && b.s >= 0.3) {
            const double d = std::fabs(std::fmod(a.h - b.h + 540, 360.0) - 180);
            return d > 40;
        }
        return std::fabs(a.s - b.s) > 0.4;
    }
    // A pen his second colours change (his costume, his hair)
    bool Changes(const uint16_t *first, const uint16_t *second, int k) {
        return (first[k] & 0x0FFF) != (second[k] & 0x0FFF);
    }
} // namespace

void PrepareCopies(Machine &m, const std::vector<uint8_t> &rod) {
    if (g_ready || rod.empty()) {
        return;
    }
    for (int who = 0; who < kRodWrestlers; who++) {
        for (int copy = 0; copy < 2; copy++) {
            const uint32_t at = kRodColours + static_cast<uint32_t>((who * kRodPalettes + copy) * 32);
            for (int k = 0; k < 16; k++) {
                g_sprite[who][copy][k] = at + 32 <= rod.size() ? static_cast<uint16_t>(rod[at + k * 2] << 8 | rod[at + k * 2 + 1]) : 0;
            }
        }
        // Duo's four sets for him (the ten it has), the two most unlike the sets taken so far
        uint16_t duo[kCopies][16] = {};
        const int duos = who < kFirstNew ? kCopies : 0;
        bool used[kCopies] = {};
        if (duos) {
            const uint16_t row = static_cast<uint16_t>(m.Read16(kDuoRows + (kDuoTable[kDuoIcon[who]] & ~1u)) >>
                                                       ((kDuoTable[kDuoIcon[who]] & 1) ? 0 : 8) & 0xFF);
            for (int d = 0; d < kCopies; d++) {
                const uint32_t bank = static_cast<uint32_t>(m.Read16(kDuoBanks + 4 * (d + 2))) << 16 |
                                      m.Read16(kDuoBanks + 4 * (d + 2) + 2);
                for (int k = 0; k < 16; k++) {
                    duo[d][k] = m.Read16(bank + 32u * row + 2u * static_cast<uint32_t>(k));
                }
            }
        }
        // (a Duo set as used: Ring of Destruction's skin, Duo's costume)
        const uint16_t *first = g_sprite[who][0];
        for (int d = 0; d < duos; d++) {
            for (int k = 0; k < 16; k++) {
                if (Skin(first[k])) {
                    duo[d][k] = first[k];
                }
            }
        }
        for (int copy = 2; copy < kCopies; copy++) {
            int best = -1;
            double far = 0;
            for (int d = 0; d < duos; d++) {
                if (used[d]) {
                    continue;
                }
                double nearest = 1e9;
                for (int c = 0; c < copy; c++) {
                    nearest = std::fmin(nearest, Distance(duo[d], g_sprite[who][c]));
                }
                if (nearest > far) {
                    far = nearest;
                    best = d;
                }
            }
            if (best >= 0 && far >= kUnlike) {
                used[best] = true;
                for (int k = 0; k < 16; k++) {
                    g_sprite[who][copy][k] = duo[best][k];
                }
            } else {
                // (none of Duo's unlike enough: the pens his second colours change, his skin's aside, turned round the
                // colour wheel, a third of the way for the third copy, two thirds for the fourth)
                const double turn = copy == 2 ? 120 : 240;
                for (int k = 0; k < 16; k++) {
                    g_sprite[who][copy][k] = Changes(first, g_sprite[who][1], k) && !Skin(first[k]) ? Turned(first[k], turn)
                                                                                                   : first[k];
                }
            }
        }
    }
    g_ready = true;
}

int CopyOf(const int who[4], int slot) {
    int copy = 0;
    for (int s = 0; s < slot; s++) {
        copy += who[s] >= 0 && who[s] == who[slot];
    }
    return copy < kCopies ? copy : kCopies - 1;
}

const uint16_t *CopyColours(int who, int copy) {
    return g_ready && who >= 0 && who < kRodWrestlers ? g_sprite[who][copy & 3] : nullptr;
}

void TurnColours(uint16_t *colours, int count, int who, int copy) {
    if (!g_ready || who < 0 || who >= kRodWrestlers || copy < 2) {
        return;
    }
    // Each of the picture's pens given the sprite's colouring: the pen of the sprite's first colours nearest it (if
    // near), and, where his copy's sprite colours change that pen, the copy's colour for it, with the picture's own
    // shading kept (its difference from the sprite's pen)
    const uint16_t *first = g_sprite[who][0], *own = g_sprite[who][copy & 3];
    for (int k = 0; k < count; k++) {
        int best = -1, near = 1 << 30;
        for (int j = 1; j < kPens; j++) {
            int d = 0;
            for (int s = 0; s <= 8; s += 4) {
                d += std::abs(((colours[k] >> s) & 0xF) - ((first[j] >> s) & 0xF));
            }
            if (d < near) {
                near = d;
                best = j;
            }
        }
        if (best < 0 || near > 6 || !Recoloured(first[best], own[best])) {
            continue; // (no pen like it, or one his copy keeps the colour of: skin, a shade of it)
        }
        // (the copy's colour, at the picture's pen's own brightness: its shading kept)
        const Hsv mine = ToHsv(colours[k]), theirs = ToHsv(own[best]);
        colours[k] = FromHsv({theirs.h, theirs.s, mine.v}, static_cast<uint16_t>(colours[k] & 0xF000));
    }
}

} // namespace cps2recomp::slammast::family
