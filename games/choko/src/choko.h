// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Janpai Puzzle Choukou (Mitchell, CPS-2, Japan 010820): names for what is known of the game's program and memory, found by reading
// the translated code and by watching the game run (PROGRESS.md has more). The game's base register A5 is FF8000.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp::choko {

constexpr uint32_t At(int32_t offset) {
    return 0xFF8000 + static_cast<uint32_t>(offset);
}

// --- the board's settings (000400 puts the settings memory's record in these; 001FC4 goes on, once they are read) ---

constexpr uint32_t kSettingsRead = 0x001FC4;
constexpr uint32_t kSetCoinMode = At(0xB8), kSetContinue = At(0xBA), kSetDemoSound = At(0xBE), kSetDifficulty = At(0x12E);
// Gal mode (byte: 1 on): the pictures of a companion the player chooses are behind the tiles; off, landscapes
constexpr uint32_t kSetGalMode = At(0xC2);
constexpr uint32_t kFreePlay = At(0xBC), kStartTwo = At(0xA8);
constexpr uint32_t kCoins1 = At(0x9A), kCoins2 = At(0xA2), kCoinTable = 0x000D4A; // coins to a credit and credits to a coin, a byte each
constexpr uint8_t kCoinModeFreePlay = 0x12, kCoinModeStartTwo = 0x11, kCoinModeNew = 0;

// --- the show and a game ---

constexpr uint32_t kBootFrames = 520;   // the board's tests are over: the show begins at frame 516
constexpr uint32_t kShowOn = At(0x11D); // byte: 0 while a game is on; in the show FF, and 1 or 2 while it plays by itself
// The show's part and its step (words); 00236E begins a frame of it
constexpr uint32_t kPart = At(0x00), kStep = At(0x04), kShowTurn = 0x00236E;
constexpr uint16_t kPartStory = 0x00, kPartTitle = 0x04, kPartHowTo = 0x08, kPartDemonstration = 0x0C, kPartRanking = 0x10;
constexpr uint16_t kPartPlay = 0x08, kStepPlay = 0x06; // (of a game: a chapter, and its tiles being taken)
constexpr uint16_t kStepTitle = 0x12; // (of the story: the title is shown)
constexpr uint32_t kTraining = At(0x101); // byte: 1 in the training chapters, 0 in the battle's
constexpr uint32_t kScore = At(0xF4);     // BCD long

// --- a chapter ---

// The chapter (byte, from 1; 0 how to play), and what makes it the next one: after the question whether to be told how to play, and
// after being told
constexpr uint32_t kChapter = At(-0x2E6B), kFirstChapter = 0x0068C6, kFirstChapterTaught = 0x0069B6;
constexpr int kTrainingChapters = 3, kTrainingChaptersNoGal = 5, kChapters = 8;
constexpr uint32_t kTilesLeft = At(-0x2E6A), kTilesAtFirst = At(-0x2E69); // bytes
// Whether any tile is left is asked at the first address; the second goes on as if none was
constexpr uint32_t kAnyLeft = 0x0336DA, kNoneLeft = 0x0336E2;
constexpr uint32_t kSidesMove = 0x0337A0;                            // the two halves of the tiles come nearer one another
constexpr uint32_t kSecondGone = 0x006DF6, kSecondNotGone = 0x006DFA; // a second comes off the clock (left out: goes on at the second)
constexpr uint32_t kHints = At(-0x1C3C);                             // word: the hints left
constexpr uint32_t kHintUndone = 0x0FE146, kHintShown = 0x0FE178, kHintTaken = 0x0FE1B0; // one comes off them
// The tiles: objects (their places in work RAM, as words) with their place in the picture (words, across and down) and
constexpr uint32_t kTileAcross = 0x00, kTileDown = 0x04, kTileColumn = 0x68, kTileRow = 0x6A, kTileKind = 0x6D, kTileChosen = 0x6E, kTileGone = 0x6F;
// (what kind it is may change as the chapter goes, but not while the pointer is on the tile; the frame at the sides is made of tiles of
// a kind of their own), in two lists, one for each side: the first tile's place, then each one's next, and
constexpr uint32_t kSideFirst[] = {At(-0x25FC), At(-0x25FA)}, kTileNext = 0x72;
constexpr uint8_t kKindFrame = 0x3F;
// ... those that can be taken now: how many (word), and a list of them
constexpr uint32_t kCanGo = At(-0x224A), kCanGoList = At(-0x2248);
constexpr int kTileWide = 24, kTileTall = 28, kTilesUnder = 1, kCanGoMost = 128, kPictureWide = 384, kPointerLowest = 216;
// The player's pointer: an object too, with how many tiles are chosen (word, two for each) and the first one's place in work RAM
constexpr uint32_t kPointer = At(0x1A80), kPointerDoes = 0x20, kChosen = 0x78, kChosenFirst = 0x7A, kChosenLate = 0x64;
constexpr uint16_t kPointerMoves = 0x04;
// Whether two tiles alike (A1 and A2) can be joined is known, in a byte of A6's: to say which can be taken, and when the player has
// chosen two (with the corners of the line, and how many)
constexpr uint32_t kJoins = 0x83, kCorners = 0x97, kCorner = 0x98, kJoinKnown = 0x033E9C, kChosenKnown = 0x0F79BE;

inline bool GameOn() {
    return Ram8(kShowOn) == 0;
}
inline bool Playing() {
    return GameOn() && Ram16(kPart) == kPartPlay && Ram16(kStep) == kStepPlay;
}

} // namespace cps2recomp::choko
