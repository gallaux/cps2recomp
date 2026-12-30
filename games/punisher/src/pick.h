// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's character select (pick.cpp has how it is made): what its sources share.
#pragma once

#include "lift.h"
#include "punisher.h"

#include <cstdint>

namespace cps2recomp::punisher {

// The select's own memory, in work RAM the program names nothing in (FF1900-FF4DFF; the board's test clears it as the
// rest), so that a save state has it
constexpr uint32_t kPickOn = 0xFF2010;    // byte: players choose who they are (changed only between games)
constexpr uint32_t kPicked = 0xFF2012;    // byte for each seat: who he is, 0 the Punisher, 1 Nick Fury
constexpr uint32_t kChoosing = 0xFF2015;  // byte: the players' screen is waiting for them to choose (select.cpp)
constexpr uint32_t kChooseTime = 0xFF2016; // word: frames left to
constexpr uint32_t kTwinOpen = 0xFF2018;  // byte: the seat whose sprites are being drawn, and 1 (pick.cpp, Drawn)
constexpr uint32_t kTwins = 0xFF2200;     // a second one of the same character: his palettes, for each seat (pick.cpp)
// The select, for each seat: byte 0 what he does, 1 how far he has still to step aside for a twin, 2 whether he is
// the second one of his character
constexpr uint32_t kChooses = 0xFF2100;
enum Choice { kOut, kAt, kChosen };
constexpr uint32_t Chooser(int seat) {
    return kChooses + static_cast<uint32_t>(seat) * 4;
}

inline bool Picking() {
    return Ram8(kPickOn) != 0;
}
inline int CharacterOf(int seat) {
    return Ram8(kPicked + static_cast<uint32_t>(seat)) & 1;
}
// What keeps each player's way in and out of the game (his continue, his joining in): a record for each seat, +2 the seat
constexpr uint32_t kSeats = kVars - 0xB2A, kSeatSize = 0xC0;
// The seat of a player's record, or of his seat's (-1: none's)
inline int SeatOf(uint32_t record) {
    record &= 0xFFFFFF;
    for (int seat = 0; seat < kPlayers; seat++) {
        if (record == Player(seat) || record == kSeats + static_cast<uint32_t>(seat) * kSeatSize) {
            return seat;
        }
    }
    return -1;
}

// The tile the second Nick Fury has in place of one of Nick Fury's (belt.cpp: most are the same)
uint16_t SecondsTile(uint16_t tile);

} // namespace cps2recomp::punisher
