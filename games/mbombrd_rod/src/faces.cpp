// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's panel: Duo's own (its four slots, bars, names, scores), each slot's face
// Ring of Destruction's portrait of that wrestler (docs/plans/DUO-RING.md).
//
// A new wrestler's (roster.h) name is put in place of his template's, in Duo's own font (PutName).
//
// Duo's panel is scroll screen 1 (8-pixel tiles): slot n's face is 4 x 4 tiles at the picture's columns 12n to 12n+3,
// lines 8 to 39 (rows 1-4), in colour set 10 hex + n of the scroll screens' colours; the first team's two (slots 0 and 1) turned
// to face right. Ring of Destruction's portraits are the same size, 4 x 4 tiles of its scroll screen 1 (kPortrait: the
// top left tile; a row of them 10 hex on), facing left, turned for its first player; their colours its scroll screens'
// colour set at 18798E, kPortraitColours (the second player's 20 hex on).
//
// The face shown is the one Duo shows (its own three: neutral, shouting, hurt; and a pinned wrestler's), as Ring of
// Destruction draws it. While a match is on (Duo's main task's steps 12-16: InMatch), the slots' face tiles are this game's own: Ring of
// Destruction's (Machine::PutVideoWord, drawn from its graphics), put back at once whenever Duo's code writes them
// (Machine::videoWritten), and its colours in his slot's colour set (PaletteTaken, src/rod.cpp). They follow from the
// game's state alone (its records, its scroll screen's registers): a save state or a frame run again has them as they were.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    constexpr int kSlotColumns = 12, kFaceRow = 1, kFaceTiles = 4;
    constexpr uint16_t kFaceColours = 0x10;
    // Ring of Destruction's portraits (its scroll screen 1's tiles), each wrestler's top left tile, neutral (Biff 0 ...
    // Scorpion 9, Saber 10, Black Widow 11, Wraith 12, Ortega 13). Found from its panel in its attract show's matches
    // (the face it shows most there is one of three: the neutral one, and 40 and 80 hex on, or Biff's and Gunloc's 8 on);
    // Scorpion's, not in the attract show, is the place left in the block of Jumbo's, Titan's and Haggar's (drawn and seen)
    constexpr uint16_t kPortrait[kRodWrestlers] = {0x0F40, 0x0F44, 0x0E0C, 0x0CC8, 0x0E00, 0x0CCC, 0x0E04,
                                                0x0E08, 0x0CC4, 0x0CC0, 0x1348, 0x134C, 0x1344, 0x1340};
    // ... their colours: its scroll screens' colour set at 18798E, this one (the first player's; the second's 20 hex on).
    // (09F72A: the same numbers, its player select's icons')
    constexpr uint8_t kPortraitColours[kRodWrestlers] = {0x16, 0x10, 0x18, 0x14, 0x17, 0x11, 0x13, 0x15, 0x12, 0x19, 0x1D, 0x1C, 0x1B, 0x1A};
    constexpr uint32_t kRodScrollColours = 0x18798E;

    // Each portrait's other faces, from its neutral one: shouting and hurt. Most wrestlers' are 80 and 40 hex on (the
    // faces stacked down the graphics); Biff's and Gunloc's 40 hex and 8 on (beside each other). Seen drawn, each one.
    constexpr uint16_t kShouting[kRodWrestlers] = {0x40, 0x40, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};
    constexpr uint16_t kHurt[kRodWrestlers] = {0x08, 0x08, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40};

    // Duo's own face for a wrestler is his record's +80: 0 neutral, 4 shouting (an attack), 2 hurt; and a wrestler out
    // (pinned: his record no longer in play, +00 bit 7, while the others' are) has a face of his own, which here is
    // Ring of Destruction's hurt one, grey (PaletteTaken)
    constexpr uint32_t kFace = 0x80;
    enum Look { kNeutral, kShouts, kHurts, kOut };

    bool InMatch() {
        // (the screens with Duo's panel: the match's, 12-16; not its result, the continue, the game over, the select or
        // the versus screen, where Duo's records can still be in play)
        const uint16_t step = Ram16(kStepAt);
        if (step < 12 || step > 16) {
            return false;
        }
        for (int slot = 0; slot < kSlots; slot++) {
            if (Ram8(kRecord + slot * kRecordSize) & 0x80) {
                return true;
            }
        }
        return false;
    }
    // The wrestler of slot n (-1: none to show) and how he looks
    int Wrestler(int slot, Look &look) {
        if (!InMatch()) {
            return -1;
        }
        const uint32_t record = kRecord + slot * kRecordSize;
        const int who = RodWrestler(slot); // (a new wrestler's own: src/roster.cpp)
        if (who >= kRodWrestlers) {
            return -1;
        }
        const uint8_t face = Ram8(record + kFace);
        look = !(Ram8(record) & 0x80) ? kOut : face == 4 ? kShouts : face == 2 ? kHurts : kNeutral;
        return who;
    }
    uint16_t Portrait(int who, Look look) {
        return static_cast<uint16_t>(kPortrait[who] + (look == kShouts ? kShouting[who] : look == kNeutral ? 0 : kHurt[who]));
    }

    // Where a face's tile (row, column: 0-3) is in video RAM: scroll screen 1's map, as its registers place it
    uint32_t TileAt(const Machine &m, int slot, int row, int column) {
        return Scroll1At(m, (slot * kSlotColumns + column) * 8, (kFaceRow + row) * 8);
    }

    // Slot n's face made Ring of Destruction's portrait of its wrestler
    void PutFace(Machine &m, int slot, int who, Look look) {
        const bool turned = slot < 2; // (the first team's face right)
        const uint16_t portrait = Portrait(who, look);
        for (int row = 0; row < kFaceTiles; row++) {
            for (int column = 0; column < kFaceTiles; column++) {
                const uint32_t at = TileAt(m, slot, row, column);
                const uint16_t tile = static_cast<uint16_t>(portrait + row * 0x10 + (turned ? kFaceTiles - 1 - column : column));
                m.PutVideoWord(at, tile, true);
                m.PutVideoWord(at + 2, static_cast<uint16_t>((kFaceColours + slot) | (turned ? 0x20 : 0)));
            }
        }
    }

    // A new wrestler's name (roster.h) in place of his template's: Duo's panel writes slot n's name on its row 4, columns
    // 12n + 5 to 12n + 11 (seven letters), in its own font, whose tiles are the letters' ASCII codes, colour set 1
    constexpr int kNameRow = 3, kNameColumn = 5, kNameLetters = 7; // (TileAt's: from the faces' first row)
    constexpr uint16_t kNameColours = 0x01;
    constexpr const char *kNames[] = {"SABER", "B.WIDOW", "WRAITH", "ORTEGA"}; // (roster.h's order)

    // Slot n's new wrestler's name (-1: none)
    int NameOf(int slot) {
        Look look = kNeutral;
        const int who = Wrestler(slot, look);
        return who >= kFirstNew ? who - kFirstNew : -1;
    }
    void PutName(Machine &m, int slot, int name) {
        const char *text = kNames[name];
        for (int k = 0; k < kNameLetters; k++) {
            const char c = *text ? *text++ : ' ';
            const uint32_t at = TileAt(m, slot, kNameRow, kNameColumn + k);
            m.PutVideoWord(at, static_cast<uint16_t>(static_cast<unsigned char>(c)));
            m.PutVideoWord(at + 2, kNameColours);
        }
    }

    // The faces' tiles lie between these, as the registers (g_boundsFor) place them
    uint32_t g_low = 1, g_high = 0;
    ScrollRegisters g_boundsFor;
    void Bounds(const Machine &m) {
        g_boundsFor = ScrollRegistersOf(m);
        g_low = 0xFFFFFFFF;
        g_high = 0;
        for (int slot = 0; slot < kSlots; slot++) {
            for (int row = 0; row < kFaceTiles; row++) {
                for (int column = 0; column < kFaceTiles; column++) {
                    const uint32_t at = TileAt(m, slot, row, column);
                    g_low = std::min(g_low, at);
                    g_high = std::max(g_high, at + 3);
                }
            }
            for (int k = 0; k < kNameLetters; k++) {
                const uint32_t at = TileAt(m, slot, kNameRow, kNameColumn + k);
                g_low = std::min(g_low, at);
                g_high = std::max(g_high, at + 3);
            }
        }
    }

    void Written(Machine &m, uint32_t address) {
        if (SelectWritten(m, address) || VersusWritten(m, address)) { // (src/select.cpp, src/versus.cpp)
            return;
        }
        if (!(g_boundsFor == ScrollRegistersOf(m))) {
            Bounds(m); // (a save state loaded, or a frame run again)
        }
        if (address < g_low || address > g_high) {
            return;
        }
        for (int slot = 0; slot < kSlots; slot++) {
            const int name = NameOf(slot);
            if (name >= 0) {
                for (int k = 0; k < kNameLetters; k++) {
                    if ((address & ~3u) == TileAt(m, slot, kNameRow, kNameColumn + k)) {
                        PutName(m, slot, name);
                        return;
                    }
                }
            }
            Look look = kNeutral;
            const int who = Wrestler(slot, look);
            if (who < 0) {
                continue;
            }
            for (int row = 0; row < kFaceTiles; row++) {
                for (int column = 0; column < kFaceTiles; column++) {
                    if ((address & ~3u) == TileAt(m, slot, row, column)) {
                        PutFace(m, slot, who, look);
                        return;
                    }
                }
            }
        }
    }
} // namespace

bool FaceShown(int slot, int &colours, bool &grey) {
    Look look = kNeutral;
    const int who = Wrestler(slot, look);
    if (who < 0) {
        return false;
    }
    colours = kPortraitColours[who];
    grey = look == kOut;
    return true;
}

uint16_t PortraitTile(int who) {
    return who >= 0 && who < kRodWrestlers ? kPortrait[who] : 0;
}
int PortraitColours(int who) {
    return who >= 0 && who < kRodWrestlers ? kPortraitColours[who] : 0;
}

uint32_t RodScrollColours() {
    return kRodScrollColours;
}

void PutFaces(Machine &m) {
    m.videoWritten = Written;
    Bounds(m);
    for (int slot = 0; slot < kSlots; slot++) {
        Look look = kNeutral;
        const int who = Wrestler(slot, look);
        if (who >= 0) {
            PutFace(m, slot, who, look);
        }
        const int name = NameOf(slot);
        if (name >= 0) {
            PutName(m, slot, name);
        }
    }
}

} // namespace cps2recomp::slammast::family
