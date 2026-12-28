// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magical Pumpkin: Puroland de Daibouken (mpumpkin, CPS-1, Japan 960712): names for what is known of the game's program and memory,
// found by reading the translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::mpumpkin {

// --- the show and a ride ---

constexpr uint32_t kShowBegins = 640;      // frame: the board's tests are over, and a coin is looked for
constexpr uint32_t kTitleThere = 1190;     // frame: the title is all there, after the makers' names and Kitty in her pumpkin
constexpr uint32_t kCredits = 0xFF806D;    // byte
constexpr uint32_t kRideOn = 0xFF806F;     // byte: 55 (hex) from a ride's beginning to its end
constexpr uint32_t kSceneOver = 0xFFC350;  // byte: 55 (hex): the scene goes on to the next one

// A ride is one scene after another, each a routine that jumps to the next:
constexpr uint32_t kRideBegins = 0x00F82A; // the warnings, with which a ride begins
constexpr uint32_t kMeeting = 0x00FEFA;    // the three friends meet
constexpr uint32_t kVillage = 0x01037C;    // through the fairies' village, or
constexpr uint32_t kToyTown = 0x0109BA;    // through the toy town: by turns
constexpr uint32_t kSignpost = 0x0111A0;   // the dragon takes the heart away
constexpr uint32_t kDragonRoad = 0x0115DA; // after the dragon
constexpr uint32_t kParty = 0x0120BE;      // the party, and the end
// (A0 is the scene the friends go to from their meeting, unless the board's play time leaves it out)
constexpr uint32_t kPlaceChosen = 0x00FF78;

// --- the way through a place ---

constexpr uint32_t kWay = 0xFFC122;        // word: how far along it is
constexpr uint32_t kVillageGoes = 0x0105D8, kVillageStays = 0x010614;   // a frame along the village's
constexpr uint32_t kToyTownGoes = 0x010C16, kToyTownStays = 0x010C52;   // ...the toy town's
constexpr uint32_t kDragonRoadGoes = 0x0118DE;                          // ...the dragon's road's (a routine of its own)

// --- the objects ---

constexpr uint32_t kObjectDrawn = 0x01B1EC;  // an object is put in the list (its record A0)
constexpr uint32_t kObjectsDrawn = 0x01B1CE; // the list is about to be ended, at A6
constexpr uint32_t kObjectCount = 0xFF09B6;  // word: how many are in it
constexpr uint32_t kObjectColours = 0x90C000; // the objects' colours, 32 bytes a set

inline bool RideOn() {
    return Ram8(kRideOn) != 0;
}

} // namespace cps2recomp::mpumpkin
