// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Street Fighter Alpha as the first of the games made from its program, whose sources the CPS Changer's Street Fighter Zero builds
// too (games/sfa/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace sfa::family {

struct Place {
    uint32_t sfa, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// What is this game's own, that the sources follow:
// - coins, and the board's own free play (src/coins.cpp)
inline constexpr bool kCoins = true;
// - what the Board page says (src/board.cpp)
inline constexpr const char *kBoardWords = "The board's own settings, as its test menu has them (Configuration): each as the board is set "
                                           "unless chosen here. Taken when the game starts or is reset.";
// - the picture held back a frame in a second bank of objects (src/early_picture.cpp)
inline constexpr bool kObjectBanks = true;
// - the sound queue: a ring from the first address, the word at the second the place of the next, how far that goes, a request's size,
//   and what asks for the music to stop
inline constexpr uint32_t kSoundQueue = 0xFF263E, kSoundQueueEnd = 0xFF363E;
inline constexpr uint16_t kSoundQueueMask = 0xFF0, kSoundEntry = 0x10, kTuneOff = 0xFF05;
// - the sound program's table of songs, how many it has, and an entry's size; and whether the QSound notice is among them
inline constexpr uint32_t kSongTable = 0x9006, kSongCount = 0x300, kSongEntry = 4;
inline constexpr bool kQSoundNotice = true;
// - the program file with the characters' colours, and whose it is (src/colours.cpp)
inline constexpr const char *kColourFile = "sfz.06", *kColourFileWhose = "Street Fighter Alpha's, 950727";
// - a second copy of the character choice, and in it 018DB2 (src/dramatic.cpp) and 0191AC (src/choosing.cpp); none: 0
inline constexpr uint32_t kCodesDoneToo = 0, kChoosingToo = 0;
// - the dramatic battle's two (src/dramatic.cpp)
inline constexpr const char *kDramaticHelp = "Two players, whoever they choose, fight M. Bison together: the board's dramatic battle, "
                                             "with no code. (The board has it for Ryu and Ken alone; its CPS Changer version for any two.)";
// - the tiles of the fighters' shadows (src/sfa.h, IsShadow)
inline constexpr uint32_t kShadows = 0x1B7A0, kShadowsEnd = 0x1B7B0;
// - what the CPS Changer's version added, as switches of this one (src/extras.cpp)
inline constexpr bool kExtras = true;
// - what its own sources add (none)
inline constexpr void (*kRegisterOwn)() = nullptr;

} // namespace sfa::family
