// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Tonosama no Yabou 2 (qtono2j, CPS-1, Japan 950123): names for what is known of the game's program and memory, found by reading the
// translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::qtono2j {

// --- the show and a game ---

constexpr uint32_t kBootFrames = 430;     // the board's tests are over and the show has begun (it does at frame 420)
constexpr uint32_t kShowOn = 0xFF808E;    // byte: 1 in the show, its demonstration too; 0 in a game
constexpr uint32_t kShowPart = 0xFF8006;  // word: which part of the show, in twos, played twice over (0E on: the same again)
constexpr uint32_t kShowStep = 0xFF8008;  // word: how far the part is (0: about to begin)
enum : uint16_t { kPartMaker = 2, kPartStory = 4, kPartTitle = 6, kPartDemonstration = 8, kPartRankings = 0xA, kPartWarlords = 0xC };
constexpr uint16_t kTitleThere = 8;       // the title's step from which it is all there
constexpr uint32_t kShowGoes = 0x03BE6C;  // a frame of the show

// --- a question ---

constexpr uint32_t kPlayer1 = 0xFF8168;
constexpr uint32_t kScore = 0xC4;         // long, in decimal digits
constexpr uint32_t kButton = 0xA4;        // word: the right answer's button (10, 20, 40, 80) while a question waits
constexpr uint32_t kQuota = 0xFFB824;     // word: how many right answers the enemy still takes

// The makers' own switches for trying the game out, which the program shuts off as it starts (FFBA28 set at 0011C6). Each is a test of that
// byte, and here gone past where a cheat is on:
constexpr uint32_t kAnswerDrawn = 0x00F12E, kAnswerMarked = 0x00F140;   // an answer appears, the right one: in a colour of its own
constexpr uint32_t kSiegeBegins = 0x01740E, kSiegeShort = 0x017420;     // a siege's quota is known: one is enough
constexpr uint32_t kGeneralLost = 0x009C38, kGeneralKept = 0x009C4A;    // a mistake is about to take a general: it does not
// 00CDDC, 00CE34, 00D124, 00E5DE: a right answer is about to come off the quota (a siege's and a battle's)
constexpr uint32_t kClockGoes = 0x040DF4, kClockHeld = 0x040E18;        // a frame of the question's clock, which something may hold

// --- the map ---

// Forty provinces, records of 20 (hex) bytes: whose it is now (FF: nobody's, never fought for) and, a word, its colour on the map.
// 00F6EA: a game's map has just been made. The ROM has each one's neighbours: words, the distance of the neighbour's record from the first,
// up to one below 0
constexpr uint32_t kMapMade = 0x00F6EA, kProvinces = 0xFF4BF2, kProvinceSize = 0x20, kOwner = 2, kColour = 6, kNeighbours = 0x021680;
constexpr int kProvinceCount = 40;
constexpr uint32_t kPlayersIn = 0xFFB651, kWarlords[2] = {0xFF817E, 0xFF827E}; // bytes: who plays (bits), and each one's warlord (from 0)

// What a question is about: 0077DA draws one of the categories (and goes on at 0077FE); each has a count of the questions not asked yet,
// a word at the place its long in the ROM says
constexpr uint32_t kCategoryDrawn = 0x0077DA, kCategoryKnown = 0x0077FE, kCategory = 0xFF83D9, kCategoriesLeft = 0x0FB1E0;

inline bool GameOn() {
    return Ram8(kShowOn) == 0;
}

} // namespace cps2recomp::qtono2j
