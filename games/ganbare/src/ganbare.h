// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Ganbare! Marine Kun (ganbare, CPS-1, Japan 2K0411): names for what is known of the game's program and memory, found by reading the
// translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::ganbare {

// --- the show and a game ---

constexpr uint32_t kShowBegins = 230;    // frame: the board's tests are over, and a medal is looked for
constexpr uint32_t kTitleThere = 1290;   // frame: the title is all there, after the maker's name and Marine Kun's first shots
constexpr uint32_t kPart = 0xFF6E9A;     // word: 4 while the ships go by; the show has 0 for its title, and what follows it
constexpr uint32_t kShowPlays = 0xFFC01D; // byte: not 0 in the show's own play
enum : uint16_t { kPartPlayed = 4 };

// --- the medals ---

constexpr uint32_t kMedals = 0xFFC031;   // byte: the torpedoes left, a medal each (100 at the most)
constexpr uint32_t kMedalsCome = 0xFFC023; // byte: medals put in that are still to be counted
constexpr uint32_t kTorpedoGoes = 0x022CDC, kTorpedoGone = 0x022CE0; // a torpedo is about to be taken off
// Whether a torpedo can sink a ship is drawn as it leaves, for each of the seven kinds, by how much the game has given back so far:
// seven bytes of the torpedo's record (A4), not 0 for those it can
constexpr uint32_t kChancesDrawn = 0x00D594, kChances = 0x60;
constexpr uint32_t kChanceCount = 7;

// --- the sea ---

// Marine Kun stays in the middle of the picture, and the sea goes by: it is as wide as four pictures, and comes round again
constexpr uint32_t kMarineAt = 0xFF0A70;    // long: where he is along it, in 65,536ths
constexpr uint32_t kMarineSpeed = 0xFF0A78; // long: how fast he goes
constexpr int kSeaWide = 0x600;

// --- the objects ---

constexpr uint32_t kObjectDrawn = 0x01DFCC;  // an object is put in the list (its record A6)
constexpr uint32_t kObjectsDrawn = 0x01DF5C; // the list is about to be ended, at A4

inline bool GameOn() {
    return Ram16(kPart) == kPartPlayed && Ram8(kShowPlays) == 0;
}

} // namespace cps2recomp::ganbare
