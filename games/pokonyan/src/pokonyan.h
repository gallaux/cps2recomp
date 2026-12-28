// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pokonyan! Balloon (pokonyan, CPS-1, Japan 940322): names for what is known of the game's program and memory, found by reading the
// translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::pokonyan {

// --- the show and a ride ---

constexpr uint32_t kShowBegins = 700;       // frame: the board's tests are over, and a coin is looked for
constexpr uint32_t kTitleThere = 1190;      // frame: the title is all there, after the maker's name and the globe
constexpr uint32_t kCredits = 0xFF8B1A;     // word
constexpr uint32_t kCoinTaken = 0xFF8B54;   // byte: 1 from a coin to the end of its ride (no other is taken)
constexpr uint32_t kRideOn = 0xFF8B49;      // byte: 1 from the coin to the end
constexpr uint32_t kRidePart = 0xFF8AD4;    // word, in fours: 0 begins, 4 the two get in, 8 the flight, C the landing and the end
enum : uint16_t { kPartFlight = 8 };

// --- a flight ---

// A flight goes over three of six places (two or three by the board's switch): their numbers in the order they come, and one more.
// 0282F2: the order has been drawn. 028540: the next place has begun, and the one after it is drawn in the other half of the screen's map
constexpr uint32_t kPlaces = 0xFF8BAA, kPlacesDrawn = 0x0282F2, kPlaceBegun = 0x028540;
constexpr uint32_t kPlaceNumber = 0xFF8BB0; // byte: which of them the flight is over, from 1
constexpr uint32_t kPlacesFlown = 0xFF8B59; // byte: how many a flight has
constexpr uint32_t kPlaceShown = 0xFF8BAE;  // word: the place below (its colours, its things)
constexpr uint32_t kPlaceTime = 0xFF8BB2;   // byte: the frames since the place last moved a line (it does every third)
constexpr uint32_t kPlaceDown = 0xFF8AFC;   // word: the place's scroll, from D0 on for 1B0 lines
constexpr int kPlaceFirst = 0xD0, kPlaceLines = 0x1B0;
constexpr int kPlaceCount = 6;
constexpr uint32_t kRandom = 0xFFA222;      // word: the game's made-up numbers, each from the one before (028976)

// Who lives in the house at the end (from 0), just drawn at 0279E4
constexpr uint32_t kGuest = 0xFF8BD5, kGuestDrawn = 0x0279E4;

// --- the objects ---

constexpr uint32_t kObjectDrawn = 0x02932C; // an object is put in the list (its record A6)
constexpr uint32_t kObjectsDrawn = 0x029302; // the list is about to be ended, at A4
constexpr uint32_t kColours = 0x0219A6, kColoursSize = 0x400; // the objects' colours, a set for each place and one for the opening
constexpr uint32_t kObjectColours = 0x914000;                 // ...where the board has them

inline bool RideOn() {
    return Ram8(kRideOn) != 0;
}
inline bool Flying() {
    return RideOn() && Ram16(kRidePart) == kPartFlight;
}

} // namespace cps2recomp::pokonyan
