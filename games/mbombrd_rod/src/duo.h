// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: Muscle Bomber Duo's places that the game's own sources share (its RAM, its
// scroll screens' maps, its object list), and the names its screens give the fourteen wrestlers.
#pragma once

#include "game.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::slammast::family {

// The wrestlers' records: four, +00 bit 7 set while he is in play, the wrestler at +03 (Biff 0, Gunloc 1, Oni 2, Titan
// 3, Stingray 4, Haggar 5, Grater 6, Rasta 7, Jumbo 8, Scorpion 9)
inline constexpr uint32_t kRecord = 0xFF8FFE, kRecordSize = 0x200;
inline constexpr int kSlots = 4;
// Ring of Destruction's wrestlers: Duo's ten, then Saber 10, Black Widow 11, Wraith 12, Ortega 13 (roster.h)
inline constexpr int kRodWrestlers = 14, kFirstNew = 10;

// The main task's step (a word), and the steps the sources look for
inline constexpr uint32_t kStepAt = 0xFFCAD4;
inline constexpr uint16_t kStepSelect = 6, kStepVersus = 7, kStepResult = 17, kStepContinue = 18, kStepBelt = 20,
                          kStepEnding = 23;

// A CPS-1's object list: 256 entries of four words, x and y on the screen less these
inline constexpr int kEntries = 0x100;
inline constexpr int kObjectX = 64, kObjectY = 16;
// An entry's width in pixels (its block's columns, attributes bits 8-11)
inline int ObjectWidth(uint16_t attr) {
    return 16 * (((attr >> 8) & 0xF) + 1);
}

// Duo's icons in its numbering, by wrestler: its table's other number (9BA0), and the icon's
inline constexpr uint8_t kDuoTable[10] = {1, 2, 8, 3, 4, 5, 6, 7, 0, 9};
inline constexpr uint8_t kDuoIcon[10] = {0, 1, 3, 4, 5, 6, 7, 2, 8, 9};

// The short names the select and the versus screen show (Ring of Destruction's numbering)
inline constexpr const char *kShortNames[kRodWrestlers] = {"BIFF",  "GUNLOC", "ONI",      "TITAN", "STINGRAY",
                                                           "HAGGAR", "GRATER", "RASTA",   "JUMBO", "SCORPION",
                                                           "SABER", "B.WIDOW", "WRAITH", "ORTEGA"};

// Where a point of the screen (x, y in pixels) is in scroll screen 1's map (8 x 8 tiles) and scroll screen 2's (16 x
// 16), as their registers place them: the map entry's address (its tile word; its attributes the word after)
inline uint32_t Scroll1At(const Machine &m, int x, int y) {
    const uint32_t base = (static_cast<uint32_t>(m.cpsA[1]) * 256) & ~0x3FFFu & 0x3FFFF;
    const uint32_t column = (((x + m.cpsA[6] + 64) & 0x1FF) / 8) & 63;
    const uint32_t row = (((y + m.cpsA[7] + 16) & 0x1FF) / 8) & 63;
    return 0x900000 + base + ((row & 0x1F) + (column << 5) + ((row & 0x20) << 6)) * 4;
}
inline uint32_t Scroll2At(const Machine &m, int x, int y) {
    const uint32_t base = (static_cast<uint32_t>(m.cpsA[2]) * 256) & ~0x3FFFu & 0x3FFFF;
    const uint32_t column = (((x + m.cpsA[8] + 64) & 0x3FF) / 16) & 63;
    const uint32_t row = (((y + m.cpsA[9] + 16) & 0x3FF) / 16) & 63;
    return 0x900000 + base + ((row & 0x0F) + (column << 4) + ((row & 0x30) << 6)) * 4;
}
// The registers those places follow: what is planned from them holds while they are the same
struct ScrollRegisters {
    uint16_t at[6] = {};
    bool operator==(const ScrollRegisters &) const = default;
};
inline ScrollRegisters ScrollRegistersOf(const Machine &m) {
    return {{m.cpsA[1], m.cpsA[2], m.cpsA[6], m.cpsA[7], m.cpsA[8], m.cpsA[9]}};
}
// A word of video RAM (900000-92FFFF)
inline uint16_t VideoWord(const Machine &m, uint32_t address) {
    const size_t i = address - 0x900000;
    return static_cast<uint16_t>(m.videoRam[i] << 8 | m.videoRam[i + 1]);
}

} // namespace cps2recomp::slammast::family
