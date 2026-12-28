// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Gamushara Battle! Puchi Monster (pmonster, CPS-1, Japan 990519): names for what is known of the game's program and memory, found by
// reading the translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::pmonster {

// --- the show and a game ---

constexpr uint32_t kShowBegins = 300;    // frame: the board's tests are over, and a medal is looked for
constexpr uint32_t kTitleThere = 2100;   // frame: the title is all there, after the maker's name, the egg and the four rivals
constexpr uint32_t kPart = 0xFFC013;     // byte: what is on
enum : uint8_t { kPartShow = 0x10, kPartChoice = 0x20, kPartGame = 0x30, kPartRoulette = 0x40 };
constexpr uint32_t kStep = 0xFF4D40;     // word: the part's own step
enum : uint16_t { kStepPlayed = 0x0402 }; // ...in a game: it is played, from the word to go to the end
constexpr uint32_t kGame = 0xFFA012;     // byte: which game
enum : uint8_t { kRace, kTug, kToss };
constexpr int kGameCount = 3;
constexpr uint32_t kGameChosen = 0x00DE92; // the choice is over, and the game is about to begin

// --- the medals ---

constexpr uint32_t kMedals = 0xFFC031;     // byte: the medals left
constexpr uint32_t kMedalsCome = 0xFFC023; // byte: medals put in that are still to be counted
constexpr uint32_t kLevel = 0xFFC051;      // byte: the medals of the game chosen now, 1 to 3: its level
constexpr int kLevels = 3;
constexpr uint32_t kMedalsTaken = 0x00E2E4;                         // a frame of the choice: another medal may go in
constexpr uint32_t kMedalGoes = 0x00E2F6, kMedalGone = 0x00E2FA;    // a medal is about to be taken off
constexpr uint32_t kRouletteStops = 0x0301E8; // which of its ten it stops at is known (D1), drawn as the button is pressed
constexpr uint32_t kRouletteMost = 2;         // the one that gives the most: 9 medals for each

// --- the three games ---

constexpr uint32_t kRaceMine = 0xFFA01A, kRaceRival = 0xFFA020; // words: how far each has run
constexpr int kRaceLong = 0x968;
constexpr int kRaceSeen = 0x100; // how far the picture's left is before the runners' place, when they are side by side
constexpr uint32_t kRivalRuns = 0x01E79E, kRivalRan = 0x01E7A2; // the rival is about to go on
constexpr uint32_t kRivalPulls = 0x00F650;                      // the tug: the rival's pull, a frame of it
constexpr uint32_t kBallIn = 0x025C44, kBallCounted = 0x025C48; // the toss: a ball is in, and D0 says whose it is (1: the rival's)
constexpr uint32_t kTimeGone = 0xFFA05A; // byte: the time played, in tenths
constexpr uint32_t kTimeLeft = 0xFFA044; // byte: the toss's time left

// --- the objects ---

constexpr uint32_t kObjectDrawn = 0x01C374;  // an object is put in the list (its record A0)
constexpr uint32_t kObjectsDrawn = 0x01C356; // the list is about to be ended, at A6
constexpr uint32_t kObjectColours = 0x90C000; // the objects' colours, 32 bytes a set

inline bool GameOn() {
    return Ram8(kPart) >= kPartChoice && Ram8(kPart) <= kPartRoulette;
}
inline bool Played() {
    return Ram8(kPart) == kPartGame && Ram16(kStep) == kStepPlayed;
}

} // namespace cps2recomp::pmonster
