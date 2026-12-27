// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Jyangokushi (CPS-2, Japan 990527): names for what is known of the game's program and memory, found by reading the
// translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::jyangoku {

constexpr uint32_t At(int32_t offset) {
    return 0xFF8000 + static_cast<uint32_t>(offset);
}

// --- the board's settings (001914 puts the settings memory's record in these; 0010CA goes on, once they are read) ---

constexpr uint32_t kSettingsRead = 0x0010CA;
constexpr uint32_t kSetCoinMode = At(0x97), kSetContinue = At(0x98), kSetDemoSound = At(0x99), kSetDifficulty = At(0xA0), kSetTimer = At(0xA2);
constexpr uint32_t kFreePlay = At(0x9C), kStartTwo = At(0x9D);
constexpr uint32_t kCoins1 = At(0x72), kCoins2 = At(0x7A), kCoinTable = 0x0024E0; // coins to a credit and credits to a coin, a byte each
constexpr uint8_t kCoinModeFreePlay = 0x12, kCoinModeStartTwo = 0x11, kCoinModeNew = 0;

// --- the show and a game ---

constexpr uint32_t kBootFrames = 500; // the board's tests are over: the show begins at frame 495
constexpr uint32_t kGame = At(0xA8);  // byte: 1 while a game is on (not while it asks whether to continue)
// The show's part (word; between two of them, one that fades the picture out), its steps, and its story left out (byte: every other
// time); 003C4A begins a frame of it
constexpr uint32_t kShowPart = At(0x00), kShowFade = At(0x04), kShowStep = At(0x08), kShowNoStory = At(-0x7205), kShowTurn = 0x003C4A;
constexpr uint16_t kPartStory = 0x10, kPartDemonstration = 0x14, kPartRanking = 0x18, kPartStoryAgain = 0x26,
                   kPartsFirstTime = 0x1C; // (the last number of the first time round)
constexpr uint16_t kStepTitle = 0x12, kStepTitleAlone = 0x18; // (the title is shown, after its story and without it)

// --- the players: a person, and the board's own; records of 800h bytes (A6 in their code) ---

constexpr uint32_t kPlayer = At(0x400), kOpponent = At(0xC00);
constexpr uint32_t kMay = 0xB2;       // byte: what may be done with a tile (bit 0 win, 1 riichi, 2 chii, 3 pon, 4 kan)
constexpr uint32_t kWin = 0xF8;       // BCD long: what a win takes from the other
constexpr uint32_t kPoints = 0x110;   // BCD long
constexpr uint32_t kLuck = 0x116;     // byte, 0 to 1F: how often a tile that goes with the hand is put first in the wall
constexpr uint32_t kScore = 0x124;    // BCD long
constexpr uint32_t kComes = 0x148;    // byte: below 0, the next tile drawn is one that wins
constexpr uint32_t kWaits = 0x390;    // eight bytes: the tiles that win, when one more is all that is wanted
constexpr uint8_t kLuckMost = 0x1F;

// --- where the program is changed ---

// The seconds of a turn (byte) and what is left of one, in frames (byte), and what counts them down: in a hand, and on the map (which
// ruler to play, which province to attack)
constexpr uint32_t kClockFrames = At(0x17), kTurnTicks = 0x017A8A, kRulerTicks = 0x009B6E, kProvinceTicks = 0x009E06;
// The board's own player looks at what it may do: with the tile put down, and with the one it drew
constexpr uint32_t kOpponentClaims = 0x016776, kOpponentDraws = 0x016B84;
constexpr uint32_t kTileDrawn = 0x0180A8;     // A6 is about to draw
// A0 has won the hand, A1 has lost it: and the match, if it has no more points than that takes (at the second address it goes on)
constexpr uint32_t kHandWon = 0x005CD8, kMatchGoesOn = 0x005D20;
constexpr uint32_t kPointsTaken = 0x006B0A, kPointsLeft = 0x006B14; // a part of the win comes off A4's points (left out: goes on at the second)
constexpr uint32_t kRiichiPaid = 0x01B576;    // A6 puts down the 1000 points of a riichi
// A tile of a hand is put in the picture: D1 is the tile, with bit 8 if it is seen from behind, and bit 10 if it lies down
constexpr uint32_t kTileShown = 0x0144D6, kTileFromBehind = 0x100, kTileLies = 0x400;
// The wall, a byte a tile (1 to 9 the characters, A to 12 the bamboos, 13 to 1B the circles, 1C to 22 the winds and dragons), made and
// not yet dealt from: the player who begins is dealt four, the other four, three times over, then one each and one more
constexpr uint32_t kDeal = 0x017F90, kWall = At(0x3280);
constexpr int kWallTiles = 126;       // (the ten after them are the bonus tiles')
constexpr uint32_t kRound = At(0x140), kRoundToo = At(0x141); // bytes: the player begins when their sum is even
// The provinces, records of 16 bytes: whose it is (byte: 0 not the player's), not to be reached (byte), to be attacked (byte); 009CC2
// comes once those next to the player's are marked
constexpr uint32_t kProvince = At(0x43D0), kProvinceSize = 16, kProvinceTaken = 0xA, kProvinceFar = 0xC, kProvinceOpen = 0xD;
constexpr uint32_t kProvincesMarked = 0x009CC2;
constexpr int kProvinces = 36;

inline bool GameOn() {
    return Ram8(kGame) != 0;
}

} // namespace cps2recomp::jyangoku
