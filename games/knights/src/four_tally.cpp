// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Knights of the Round's fourth player (four.cpp): a stage cleared (the game task's step 10, 00C346): the points each gets for
// it, and the knights shown with them. Most of it is each player's in turn, the third last (his turn is run again as the
// fourth's); here is what compares them all, by a branch for each way three can stand, and where the four stand. The text's
// four columns are four_screen.cpp's.
#include "four.h"

#include <algorithm>

namespace cps2recomp {

namespace {
    using namespace knights;
    using namespace knights::four;

    constexpr uint32_t kClearBonus = 0xFFE84E; // long for each of the three (BCD; the fourth's: kHomeWords, by kRanges)
    constexpr uint32_t kTotals = 0xFFE7F0;     // ... the stage's points
    constexpr uint32_t kFourthTotal = kHomeWords + 8;
    constexpr uint32_t kCounted = 0xFF8A65, kMostBits = 0xFF8A66; // a bit for each: in the tally; with the most points
    constexpr uint8_t kFourthBit = 4;

    uint32_t TotalAt(int n) {
        return n < 3 ? kTotals + static_cast<uint32_t>(n) * 4 : kFourthTotal;
    }

    // 00CC74: the clear bonus, by how each stands in the stage's count (+EB): three tables of a long a stage, the most first
    // (00D052, 00D072, 00D092); two players have the last two, one the last. Four: as three, the fourth place as the third.
    bool ClearBonus(M68K &c) {
        if (!Playing4()) {
            return false;
        }
        int playing = 0;
        for (int n = 0; n < 4; n++) {
            playing += Ram8(Record(n)) & 1;
        }
        for (int n = 0; n < 4; n++) {
            uint32_t bonus = 0;
            if ((Ram8(Record(n)) & 1) != 0) {
                const uint8_t count = Ram8(Record(n) + 0xEB);
                int before = 0; // (how many counts there are above his: two alike are one)
                for (int m = 0; m < 4; m++) {
                    const uint8_t other = Ram8(Record(m) + 0xEB);
                    bool first = (Ram8(Record(m)) & 1) != 0 && other > count;
                    for (int k = 0; k < m && first; k++) {
                        first = (Ram8(Record(k)) & 1) == 0 || Ram8(Record(k) + 0xEB) != other;
                    }
                    before += first;
                }
                const int table = std::min(std::max(3 - playing, 0) + before, 2);
                const uint8_t *points = Program(0x00D052 + static_cast<uint32_t>(table) * 0x20 + Ram8(kStage) * 4u);
                bonus = static_cast<uint32_t>(points[0]) << 24 | static_cast<uint32_t>(points[1]) << 16 |
                        static_cast<uint32_t>(points[2]) << 8 | points[3];
            }
            SetRam32(n < 3 ? kClearBonus + static_cast<uint32_t>(n) * 4 : kHomeWords, bonus);
        }
        Return(c);
        return true;
    }

    // 00D212: who has the most points (all those who have as many), whose total flashes; not one alone
    bool MostPoints(M68K &c) {
        if (!Playing4()) {
            return false;
        }
        const uint8_t counted = Ram8(kCounted);
        const auto in = [&](int n) { return n < 3 ? (counted >> n & 1) != 0 : Ram8(kHomeBits + 3) != 0; };
        uint32_t most = 0;
        int players = 0;
        for (int n = 0; n < 4; n++) {
            if (in(n)) {
                players++;
                most = std::max(most, Ram32(TotalAt(n)));
            }
        }
        uint8_t bits = 0, fourth = 0;
        for (int n = 0; n < 4 && players > 1; n++) {
            if (in(n) && Ram32(TotalAt(n)) == most) {
                (n < 3 ? bits : fourth) |= static_cast<uint8_t>(n < 3 ? 1 << n : kFourthBit);
            }
        }
        SetRam8(kMostBits, bits);
        SetRam8(kHomeBits + 4, fourth);
        Return(c);
        return true;
    }
    // 00C5CC: the third's total has flashed: the fourth's
    bool Flashes(M68K &c) {
        if (g_four && Ram8(kHomeBits + 4) != 0) {
            SwapFourth();
            CallKeeping(c, 0x00D19C, [&] { c.a[0] = 0xFF000000 | kThird; });
            SwapFourth();
        }
        return false;
    }
    // 00C734: the totals counted down into the players' points: any left (the fourth's)
    bool AnyLeft(M68K &c) {
        if (!Playing4() || Ram32(kFourthTotal) == 0) {
            return false;
        }
        c.pc = 0x00C744;
        return true;
    }
    // 004A72, 004ABC: a button held, or pressed, by any of the players, to go on
    bool AnyHolds(M68K &c) {
        if (!g_four || (Ram8(kIn4) & 0x30) == 0) {
            return false;
        }
        c.pc = 0x004AB4;
        return true;
    }
    bool AnyPresses(M68K &c) {
        if (!g_four || (Ram8(kIn4) & ~Ram8(kIn4Before) & 0x30) == 0) {
            return false;
        }
        c.pc = 0x004B0A;
        return true;
    }

    // 0071C4: where each stands with his points (56, 184, 312 for three: 0071F8); 007202: the second stage's end
    bool Stands(M68K &c) {
        static bool inner = false; // (within this call only)
        if (!g_four || inner) {
            return false;
        }
        const bool points = c.pc == 0x0071C4;
        const uint32_t record = c.a[0] & 0xFFFFFF;
        const int n = g_swapped && record == kThird ? 3 : Ram8(record + kPlace);
        inner = true;
        CallKeeping(c, c.pc);
        inner = false;
        if (points) {
            SetRam16(record + kX, static_cast<uint16_t>(40 + n * 96));
        } else if (n == 3) {
            SetRam16(record + kX, 60);
            SetRam16(record + kDepth, 60);
            SetRam8(record + 0x1F, 0);
        }
        Return(c);
        return true;
    }

    // 00D95C: the ending is set up, for the three knights (each of the records one of them, whoever played): the fourth is seen no
    // more. If he has played he gives his name for the ranking with the others (step 8, by its bits: FFE85D who, FFE85F who has),
    // and then the panels' places are the game's again (the text to come goes through the map's lower half)
    constexpr int kWho = 1, kNamed = 2; // (of kHomeBits)
    bool EndingBegins(M68K &) {
        if (g_four) {
            const bool played = Ram8(kHome) != 0;
            for (const uint32_t record : {kHome, kHomeBlow, kHomeShadow}) {
                SetRam16(record, 0);
            }
            SetRam8(kHomeBits, 0);
            SetRam16(kHome + kJoins, 0);
            for (int n = 0; n < 3; n++) { // (their palettes to be given anew, each his own)
                SetRam8(Player(n) + 0x2C, 0);
            }
            SetRam8(kHomeBits + kWho, played ? kFourthBit : 0);
            SetRam8(kHomeBits + kNamed, 0);
            if (!played) {
                PutPanelsBack();
            }
        }
        return false;
    }
    bool NamesGiven(M68K &c) { // 00DAA8
        if (!g_four || Ram8(kHomeBits + kWho) == Ram8(kHomeBits + kNamed)) {
            return false;
        }
        c.pc = 0x00DB74;
        return true;
    }
    bool NamesOver(M68K &) { // 00DAB8
        if (g_four) {
            PutPanelsBack();
        }
        return false;
    }
    // 00DE2E: the cast: none of the three was the knight (D2) whose player's name is looked for
    bool WhoWas(M68K &c) {
        if (!g_four || Ram8(kHomeBits + kWho) == 0 || Ram8(kHome + kCharacter) != static_cast<uint8_t>(c.d[2])) {
            return false;
        }
        c.a[0] = 0xFF000000 | kHome;
        c.pc = 0x00DE30;
        return true;
    }
} // namespace

namespace knights::four {
void RegisterTally() {
    AddHook(0x00DAA8, "NamesGiven", NamesGiven);
    AddHook(0x00DAB8, "NamesOver", NamesOver);
    AddHook(0x00DE2E, "WhoWas", WhoWas);
    AddHook(0x00D95C, "EndingBegins", EndingBegins);
    AddHook(0x00CC74, "ClearBonus", ClearBonus);
    AddHook(0x00D212, "MostPointsTally", MostPoints);
    AddHook(0x00C5CC, "Flashes", Flashes);
    AddHook(0x00C734, "AnyLeft", AnyLeft);
    AddHook(0x004A72, "AnyHolds", AnyHolds);
    AddHook(0x004ABC, "AnyPresses", AnyPresses);
    AddHook(0x0071C4, "Stands", Stands);
    AddHook(0x007202, "StandsEnd", Stands);
}
} // namespace knights::four

} // namespace cps2recomp
