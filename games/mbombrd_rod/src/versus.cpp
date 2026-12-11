// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's versus screen: Duo's (the main task's step 7: each team on its side, its two
// portraits, its name), each portrait Ring of Destruction's versus portrait of the wrestler (its autograph left out: too
// much, 2026-12-10).
//
// Duo draws slot n's portrait as objects in its colour sets 4n + 1 and 4n + 2 (slots 0 and 1 the left team's, 2 and 3
// the right's, turned to face left); and so too the winners' on the match's result (step 17), side by side. Here, as
// the board takes the list (Video::objectsTaken), they are taken out and Ring of Destruction's put where they were (from
// their top left on the left, their top right on the right, turned), from Ring of Destruction's tiles, in colour sets
// 4n + 1 to 4n + 4 (src/versus.inc, tools/versus.py). The wrestler is the slot's on the select (src/select.cpp: a new
// one's too), his colours his copy's (src/copies.cpp). The belt after the fifth match and the beaten on the match's
// result are drawn the same way, below.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <unordered_map>

namespace cps2recomp::slammast::family {

namespace {
    struct VersusPiece {
        int16_t x, y;
        uint32_t tile;
        uint16_t attr;
    };
    struct VersusRange {
        uint16_t first, count;
    };
#include "versus.inc"

    constexpr int kMiddle = 192; // (the screen's, between the two teams' halves on the versus screen)
    constexpr int kPanelTop = 192; // (the line the teams' name panels start at, Duo's)

    // Each team's name (scroll screen 1, Duo's 16 x 16 font: a letter four tiles, its top left's and +1, +10, +11 hex)
    // rewritten when a team has a new wrestler, Duo's way for a pair: the first's name, then "&" and the second's. Its
    // letters: A-G from 0182, H-O 0200, P-W 01A0, X-Z 0220; space 00C0, "&" 00CC, "." 014C (found by looking)
    constexpr int kNameX[2] = {8, 216}, kLine1 = 192, kLine2 = 208, kLetters = 11;
    uint16_t Letter(char c) {
        if (c >= 'A' && c <= 'G') {
            return static_cast<uint16_t>(0x0182 + 2 * (c - 'A'));
        }
        if (c >= 'H' && c <= 'O') {
            return static_cast<uint16_t>(0x0200 + 2 * (c - 'H'));
        }
        if (c >= 'P' && c <= 'W') {
            return static_cast<uint16_t>(0x01A0 + 2 * (c - 'P'));
        }
        if (c >= 'X' && c <= 'Z') {
            return static_cast<uint16_t>(0x0220 + 2 * (c - 'X'));
        }
        return c == '&' ? 0x00CC : c == '.' ? 0x014C : 0x00C0;
    }
    struct Kept {
        uint16_t tile, attr;
    };
    std::unordered_map<uint32_t, Kept> g_kept;
    // (what g_kept was planned from: the registers, and the four wrestlers)
    ScrollRegisters g_keptFor;
    int g_keptWho[kSlots] = {};
    bool g_planned = false;
    bool PlanHolds(const Machine &m) {
        if (!g_planned || !(g_keptFor == ScrollRegistersOf(m))) {
            return false;
        }
        for (int slot = 0; slot < kSlots; slot++) {
            if (g_keptWho[slot] != SelectedWho(slot)) {
                return false;
            }
        }
        return true;
    }

    bool InVersus() {
        return Ram16(kStepAt) == kStepVersus;
    }
    // The belt after the fifth match (Duo's main task's step 20): Duo's art of the team is scroll screen 2's (rows of
    // 16 x 16 tiles, lines 48-143, columns 64-319), taken away (PutBelt) and Ring of Destruction's versus portraits of
    // the two drawn in its place (BeltObjects), meeting in the middle above the team's names. A byte of RAM the game does
    // not use says the art was there this step (so that a frame run again or a save state is the same)
    constexpr uint32_t kBeltShown = 0xFF7F1B;
    constexpr int kBeltLeft = 64, kBeltRight = 320, kBeltTop = 48, kBeltBottom = 144, kBeltMiddle = 192;
    constexpr uint16_t kBeltBlank = 0xA000; // (scroll screen 2's tile where nothing is)
    bool BeltShown() {
        return Ram16(kStepAt) == kStepBelt && Ram8(kBeltShown);
    }
    // The belt's team: the players' (bit n + 1 of FFA008 player n), the first two slots or the last two
    int BeltWho(int side) {
        const uint8_t in = Ram8(0xFFA008);
        const int first = (in & 0x6) ? 0 : 2;
        const int who = RodWrestler(first + side);
        return who >= 0 && who < kRodWrestlers ? who : -1;
    }

    // (the versus screen, or the match's result: its winners' portraits, drawn the same way)
    bool PortraitsShown() {
        return Ram16(kStepAt) == kStepVersus || Ram16(kStepAt) == kStepResult;
    }
    int Wrapped(int v) {
        v &= 0x1FF;
        return v >= 0x180 ? v - 0x200 : v;
    }

    // The tiles a team's name is made of, as they are wanted now (g_kept)
    void PlanVersus(const Machine &m) {
        g_kept.clear();
        g_planned = true;
        g_keptFor = ScrollRegistersOf(m);
        for (int slot = 0; slot < kSlots; slot++) {
            g_keptWho[slot] = SelectedWho(slot);
        }
        for (int team = 0; team < 2; team++) {
            const int first = SelectedWho(2 * team), second = SelectedWho(2 * team + 1);
            if (first < 0 || second < 0 || (first < kFirstNew && second < kFirstNew)) {
                continue; // (Duo's own name for the team)
            }
            auto line = [&](int y, const char *text) {
                for (int k = 0; k < kLetters; k++) {
                    const uint16_t tile = Letter(*text ? *text++ : ' ');
                    for (int ty = 0; ty < 2; ty++) {
                        for (int tx = 0; tx < 2; tx++) {
                            g_kept[Scroll1At(m, kNameX[team] + 16 * k + 8 * tx, y + 8 * ty)] = {
                                static_cast<uint16_t>(tile + tx + 0x10 * ty), static_cast<uint16_t>(tile == 0x00C0 ? 0 : 1)};
                        }
                    }
                }
            };
            char text[32];
            std::snprintf(text, sizeof(text), "%s", kShortNames[first]);
            line(kLine1, text);
            std::snprintf(text, sizeof(text), " & %s", kShortNames[second]);
            line(kLine2, text);
        }
    }
} // namespace

void PutVersus(Machine &m) {
    g_kept.clear();
    g_planned = false;
    if (!InVersus()) {
        return;
    }
    PlanVersus(m);
    for (const auto &[at, k] : g_kept) {
        m.PutVideoWord(at, k.tile);
        m.PutVideoWord(at + 2, k.attr);
    }
    // The teams' name panels (scroll screen 2's two bottom rows, lines 192-223) a row taller, up to line 176, behind
    // the lower portraits (which end at 184): no gap of the background between them. Each column's panel tile copied
    // into the row above, each frame (Duo draws them as the screen comes, and its own row there is the background's)
    for (int x = 0; x < 384; x += 16) {
        const uint32_t panel = Scroll2At(m, x, kPanelTop), above = Scroll2At(m, x, kPanelTop - 16);
        if (VideoWord(m, above) != VideoWord(m, panel) || VideoWord(m, above + 2) != VideoWord(m, panel + 2)) {
            m.PutVideoWord(above, VideoWord(m, panel));
            m.PutVideoWord(above + 2, VideoWord(m, panel + 2));
        }
    }
}

bool VersusWritten(Machine &m, uint32_t address) {
    if (!InVersus()) {
        return false;
    }
    if (!PlanHolds(m)) {
        PlanVersus(m); // (a frame run again, or a save state loaded, on the versus screen: the plan from the registers)
    }
    const auto it = g_kept.find(address & ~3u);
    if (it == g_kept.end()) {
        return false;
    }
    m.PutVideoWord(it->first, it->second.tile);
    m.PutVideoWord(it->first + 2, it->second.attr);
    return true;
}

void VersusObjects(uint16_t *list, int &last, uint32_t *marks) {
    if (!PortraitsShown()) {
        return;
    }
    int count = 0;
    while (count < kEntries && count <= last / 4 && (list[count * 4 + 3] & 0xFF00) != 0xFF00) {
        count++;
    }
    // (entries all 0, nothing drawn: Duo's list is full of them between matches, with no end, leaving no room for ours)
    int kept = 0;
    for (int n = 0; n < count; n++) {
        if (!list[n * 4] && !list[n * 4 + 1] && !list[n * 4 + 2] && !list[n * 4 + 3]) {
            continue;
        }
        for (int w = 0; w < 4; w++) {
            list[kept * 4 + w] = list[n * 4 + w];
        }
        marks[kept] = marks[n];
        kept++;
    }
    count = std::min(kept, kEntries - 1); // (room for the list's end)
    // Each slot's wrestler (-1: Duo's own portrait stays, none to put in its place)
    int who[kSlots];
    for (int s = 0; s < kSlots; s++) {
        who[s] = SelectedWho(s);
    }
    // Where Duo draws each slot's portrait (its box on the screen), and its entries out of the list
    int left[kSlots], top[kSlots], right[kSlots];
    bool shown[kSlots] = {};
    for (int s = 0; s < kSlots; s++) {
        left[s] = top[s] = 1 << 20;
        right[s] = -(1 << 20);
    }
    kept = 0;
    for (int n = 0; n < count; n++) {
        const uint16_t attr = list[n * 4 + 3];
        const int set = attr & 0x1F;
        const int slot = (set - 1) / 4;
        // (a slot's portrait is its colour sets 4n+1 to 4n+4: its box from the first two, which every one has; some, as
        // Scorpion's, have pieces in the other two too, which left in front of Ring of Destruction's covered it)
        if (set >= 1 && set <= 16 && list[n * 4 + 2] != 0 && who[slot] >= 0) {
            if ((set - 1) % 4 < 2) {
                const int x = Wrapped(list[n * 4] - kObjectX), y = Wrapped(list[n * 4 + 1] - kObjectY);
                left[slot] = std::min(left[slot], x);
                top[slot] = std::min(top[slot], y);
                right[slot] = std::max(right[slot], x + ObjectWidth(attr));
                shown[slot] = true;
            }
            continue;
        }
        for (int w = 0; w < 4; w++) {
            list[kept * 4 + w] = list[n * 4 + w];
        }
        marks[kept] = marks[n];
        kept++;
    }
    count = kept;
    auto add = [&](int x, int y, uint32_t tile, uint16_t attr) {
        if (count >= kEntries - 1) {
            return;
        }
        list[count * 4] = static_cast<uint16_t>((x + kObjectX) & 0x1FF);
        list[count * 4 + 1] = static_cast<uint16_t>((y + kObjectY) & 0x1FF);
        list[count * 4 + 2] = static_cast<uint16_t>(tile & 0xFFFF);
        list[count * 4 + 3] = attr;
        marks[count] = Video::kExtraTile | tile;
        count++;
    };
    // (the lower of each team in front, as Duo has them)
    constexpr int kOrder[kSlots] = {1, 3, 0, 2};
    for (int slot : kOrder) {
        if (!shown[slot]) {
            continue;
        }
        const bool turned = left[slot] + right[slot] > 384; // (on the right half: facing left)
        const VersusRange &r = kVersusPortraits[who[slot]];
        auto placed = [&](const VersusPiece &p, uint16_t &attr) {
            attr = static_cast<uint16_t>((p.attr & ~0x1F) | (4 * slot + 1 + (p.attr & 3)));
            int x = left[slot] + p.x;
            if (turned) {
                x = right[slot] - p.x - ObjectWidth(attr);
                attr ^= 0x20;
            }
            return x;
        };
        // (on the versus screen each team keeps to its own half, its colour's: Ring of Destruction's portraits are wider
        // than Duo's, and the lower two met over the middle; one is moved out until it ends there, the screen's edge
        // cutting it. The result's winners share one box across the screen: there they are as Duo places them)
        int shift = 0;
        if (Ram16(kStepAt) == kStepVersus) {
            int lo = 1 << 20, hi = -(1 << 20);
            for (int k = 0; k < r.count; k++) {
                uint16_t attr = 0;
                const int x = placed(kVersusPieces[r.first + k], attr);
                lo = std::min(lo, x);
                hi = std::max(hi, x + ObjectWidth(attr));
            }
            shift = turned ? std::max(0, kMiddle - lo) : std::min(0, kMiddle - hi);
        }
        for (int k = 0; k < r.count; k++) {
            const VersusPiece &p = kVersusPieces[r.first + k];
            uint16_t attr = 0;
            const int x = placed(p, attr) + shift;
            add(x, top[slot] + p.y, p.tile, attr);
        }
    }
    list[count * 4 + 3] = 0xFF00;
    for (int n = count; n < kEntries; n++) {
        marks[n] = 0;
    }
    last = (count - 1) * 4;
}

void PutBelt(Machine &m) {
    if (Ram16(kStepAt) != kStepBelt) {
        SetRam8(kBeltShown, 0);
        return;
    }
    for (int y = kBeltTop; y < kBeltBottom; y += 16) {
        for (int x = kBeltLeft; x < kBeltRight; x += 16) {
            const uint32_t at = Scroll2At(m, x, y);
            if (VideoWord(m, at) != kBeltBlank) {
                m.PutVideoWord(at, kBeltBlank);
                SetRam8(kBeltShown, 1);
            }
        }
    }
}

// The match's result (step 17): under the winners, Duo's art of the two beaten, scroll screen 2's at lines 144-223, in
// columns 0-95 and 96-191 (a player's team beaten) or 192-287 and 288-383 (the computer's), each in his slot's colour
// sets (4n + 1, 4n + 2); after a draw no one won, and the other team's two are beaten too, at lines 32-111. Each frame
// it is taken away and the slot noted (FF7F1C to FF7F23: each box's slot + 1, so that a frame run again or a save state
// is the same), and his
// Ring of Destruction versus portrait drawn there as objects (LoserObjects): from his head, the rest below the screen's
// bottom, cut to his box by its 16 x 16 tiles. The step begins with the ring still shown, for a second: only once
// scroll screen 2 is where the result has it (its scroll, kLoserScroll) are its tiles the result's.
namespace {
    constexpr uint32_t kLosers = 0xFF7F1C;
    constexpr int kLoserBoxes = 8, kLoserHeight = 80, kLoserWidth = 96;
    constexpr int kLoserLeft[kLoserBoxes] = {0, 96, 192, 288, 0, 96, 192, 288};
    constexpr int kLoserTop[kLoserBoxes] = {144, 144, 144, 144, 32, 32, 32, 32};
    constexpr uint16_t kLoserScroll[2] = {0xFFC0, 0x0300};
}

void PutLosers(Machine &m) {
    if (Ram16(kStepAt) != kStepResult) {
        for (int box = 0; box < kLoserBoxes; box++) {
            SetRam8(kLosers + static_cast<uint32_t>(box), 0);
        }
        return;
    }
    if (m.cpsA[8] != kLoserScroll[0] || m.cpsA[9] != kLoserScroll[1]) {
        return; // (the ring still shown)
    }
    for (int box = 0; box < kLoserBoxes; box++) {
        for (int y = kLoserTop[box]; y < kLoserTop[box] + kLoserHeight; y += 16) {
            for (int x = kLoserLeft[box]; x < kLoserLeft[box] + kLoserWidth; x += 16) {
                const uint32_t at = Scroll2At(m, x, y);
                if (VideoWord(m, at) == kBeltBlank) {
                    continue;
                }
                const int set = VideoWord(m, at + 2) & 0x1F;
                const int slot = (set - 1) / 4;
                if (set < 1 || set > 16 || SelectedWho(slot) < 0) {
                    continue; // (a wrestler with no portrait of Ring of Destruction's: Duo's stays)
                }
                SetRam8(kLosers + static_cast<uint32_t>(box), static_cast<uint8_t>(slot + 1));
                m.PutVideoWord(at, kBeltBlank);
                m.PutVideoWord(at + 2, 0);
            }
        }
    }
}

int ResultTeam(bool top) {
    if (Ram16(kStepAt) != kStepResult) {
        return -1;
    }
    for (int box = 0; box < kLoserBoxes; box++) {
        const int slot = Ram8(kLosers + static_cast<uint32_t>(box)) - 1;
        if (slot >= 0 && (kLoserTop[box] < 112) == top) {
            return slot / 2;
        }
    }
    return -1;
}

void LoserObjects(uint16_t *list, int &last, uint32_t *marks) {
    if (Ram16(kStepAt) != kStepResult) {
        return;
    }
    int count = 0;
    while (count < kEntries - 1 && count <= last / 4 && (list[count * 4 + 3] & 0xFF00) != 0xFF00) {
        count++;
    }
    for (int box = 0; box < kLoserBoxes; box++) {
        const int slot = Ram8(kLosers + static_cast<uint32_t>(box)) - 1;
        const int who = slot >= 0 ? SelectedWho(slot) : -1;
        if (who < 0) {
            continue;
        }
        const VersusRange &r = kVersusPortraits[who];
        // (his head: the middle across of the portrait's top 32 lines)
        int top = 1 << 20, lo = 1 << 20, hi = -(1 << 20);
        for (int k = 0; k < r.count; k++) {
            top = std::min(top, static_cast<int>(kVersusPieces[r.first + k].y));
        }
        for (int k = 0; k < r.count; k++) {
            const VersusPiece &p = kVersusPieces[r.first + k];
            if (p.y < top + 32) {
                lo = std::min(lo, static_cast<int>(p.x));
                hi = std::max(hi, p.x + ObjectWidth(p.attr));
            }
        }
        const int dx = kLoserLeft[box] + kLoserWidth / 2 - (lo + hi) / 2, dy = kLoserTop[box] + 4 - top;
        const bool turned = kLoserLeft[box] >= 192; // (on the right half: facing left, as on the versus screen)
        // (each piece in its 16 x 16 tiles, a tile kept if it is in the box: the tiles of a piece, n across and m down,
        // are its tile + n + 16 m, as it is turned)
        for (int k = 0; k < r.count; k++) {
            const VersusPiece &p = kVersusPieces[r.first + k];
            const int across = ((p.attr >> 8) & 0xF) + 1, down = ((p.attr >> 12) & 0xF) + 1;
            for (int j = 0; j < down; j++) {
                for (int i = 0; i < across; i++) {
                    const int x = p.x + dx + 16 * i, y = p.y + dy + 16 * j;
                    if (x < kLoserLeft[box] || x + 16 > kLoserLeft[box] + kLoserWidth || y < kLoserTop[box] ||
                        y >= kLoserTop[box] + kLoserHeight ||
                        count >= kEntries - 1) {
                        continue;
                    }
                    const int ti = (p.attr & 0x20) ? across - 1 - i : i, tj = (p.attr & 0x40) ? down - 1 - j : j;
                    // (across, the tile's number wraps in its row of 16: the hardware's)
                    const uint32_t tile = ((p.tile & ~0xFu) | ((p.tile + static_cast<uint32_t>(ti)) & 0xFu)) +
                                          16u * static_cast<uint32_t>(tj);
                    const int shown = turned ? 2 * kLoserLeft[box] + kLoserWidth - x - 16 : x;
                    list[count * 4] = static_cast<uint16_t>((shown + kObjectX) & 0x1FF);
                    list[count * 4 + 1] = static_cast<uint16_t>((y + kObjectY) & 0x1FF);
                    list[count * 4 + 2] = static_cast<uint16_t>(tile & 0xFFFF);
                    list[count * 4 + 3] =
                        static_cast<uint16_t>(((p.attr ^ (turned ? 0x20 : 0)) & 0x60) | (4 * slot + 1 + (p.attr & 3)));
                    marks[count] = Video::kExtraTile | tile;
                    count++;
                }
            }
        }
    }
    list[count * 4 + 3] = 0xFF00;
    std::fill(marks + count, marks + kEntries, 0u);
    last = (count - 1) * 4;
}

void BeltObjects(uint16_t *list, int &last, uint32_t *marks) {
    if (!BeltShown()) {
        return;
    }
    int count = 0;
    while (count < kEntries - 1 && count <= last / 4 && (list[count * 4 + 3] & 0xFF00) != 0xFF00) {
        count++;
    }
    for (int side = 0; side < 2; side++) {
        const int who = BeltWho(side);
        if (who < 0) {
            continue;
        }
        const VersusRange &r = kVersusPortraits[who];
        // (its box: the left one facing right, ending at the middle; the right one turned, from the middle)
        int hi = -(1 << 20), bottom = -(1 << 20);
        for (int k = 0; k < r.count; k++) {
            const VersusPiece &p = kVersusPieces[r.first + k];
            hi = std::max(hi, p.x + ObjectWidth(p.attr));
            bottom = std::max(bottom, p.y + 16 * (((p.attr >> 12) & 0xF) + 1));
        }
        for (int k = 0; k < r.count && count < kEntries - 1; k++) {
            const VersusPiece &p = kVersusPieces[r.first + k];
            uint16_t attr = static_cast<uint16_t>((p.attr & ~0x1F) | (4 * side + 1 + (p.attr & 3)));
            int x = kBeltMiddle - hi + p.x;
            if (side == 1) {
                x = kBeltMiddle + (hi - p.x - ObjectWidth(attr));
                attr ^= 0x20;
            }
            const int y = kBeltBottom - bottom + p.y;
            list[count * 4] = static_cast<uint16_t>((x + kObjectX) & 0x1FF);
            list[count * 4 + 1] = static_cast<uint16_t>((y + kObjectY) & 0x1FF);
            list[count * 4 + 2] = static_cast<uint16_t>(p.tile & 0xFFFF);
            list[count * 4 + 3] = attr;
            marks[count] = Video::kExtraTile | p.tile;
            count++;
        }
    }
    list[count * 4 + 3] = 0xFF00;
    std::fill(marks + count, marks + kEntries, 0u);
    last = (count - 1) * 4;
}

void VersusColours(native_video::PaletteUpload &upload) {
    if (BeltShown() && (upload.pages & 1)) {
        // (the belt's portraits' colours, at the brightness of scroll screen 2's, where Duo's art of the team is; not
        // scroll screen 3's, the emblem's, which Duo keeps at half)
        const uint16_t bright = upload.pages & 4 ? upload.colours[2][1] & 0xF000 : 0xF000;
        const int whose[kSlots] = {BeltWho(0), BeltWho(1), -1, -1};
        for (int side = 0; side < 2; side++) {
            const int who = whose[side];
            if (who < 0) {
                continue;
            }
            const int copy = CopyOf(whose, side);
            for (int p = 0; p < 4; p++) {
                uint16_t *c = &upload.colours[0][(4 * side + 1 + p) * 16];
                const uint16_t *from = copy == 1 ? SelectSecondColours(who, p) : kVersusColours[who][p];
                for (int k = 0; k < 15; k++) {
                    c[k] = static_cast<uint16_t>(bright | (from[k] & 0x0FFF));
                }
                TurnColours(c, 15, who, copy);
            }
        }
        return;
    }
    if (!PortraitsShown() || !(upload.pages & 1)) {
        return;
    }
    const uint16_t bright = upload.colours[0][31 * 16 + 1] & 0xF000; // (Duo's fading: its "VS"'s colours')
    int whose[kSlots];
    for (int slot = 0; slot < kSlots; slot++) {
        whose[slot] = SelectedWho(slot);
    }
    for (int slot = 0; slot < kSlots; slot++) {
        const int who = whose[slot];
        if (who < 0) {
            continue;
        }
        const int copy = CopyOf(whose, slot);
        for (int p = 0; p < 4; p++) {
            uint16_t *c = &upload.colours[0][(4 * slot + 1 + p) * 16];
            const uint16_t *from = copy == 1 ? SelectSecondColours(who, p) : kVersusColours[who][p];
            for (int k = 0; k < 15; k++) {
                c[k] = static_cast<uint16_t>(bright | (from[k] & 0x0FFF));
            }
            TurnColours(c, 15, who, copy);
        }
    }
}

} // namespace cps2recomp::slammast::family
