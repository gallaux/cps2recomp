// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The CPS Changer's Street Fighter Zero as one of the games made from Street Fighter Alpha's program, whose sources it builds
// (games/sfa/src; places.h there): where the places those sources name are in this game, and what is its own. Its work RAM is
// Alpha's, variable for variable, but for the sound queue, and so are the tables in the last 512 KB of the program.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp {
void RegisterChanger(); // games/sfzch/src/changer.cpp
}

namespace sfa::family {

struct Place {
    uint32_t sfa, here;
};
// (each found by what the code does, in the two listings' order; 0: not made here, and the game's own code runs: the computer
// player's rewrites, what one frame less watches, and the extras this program has itself)
inline constexpr Place kPlaceList[] = {
    // places: begin
    {0x001108, 0x000F6E}, // by hand
    {0x0011F0, 0x000000}, // (not here)
    {0x0016A4, 0x000000}, // (not here)
    {0x004076, 0x003642}, // by hand
    {0x0040FA, 0x000000}, // (not here)
    {0x004378, 0x000000}, // (not here)
    {0x0043AC, 0x000000}, // (not here)
    {0x0043B4, 0x000000}, // (not here)
    {0x004416, 0x000000}, // (not here)
    {0x004B3A, 0x004200}, // by hand
    {0x004CBE, 0x000000}, // (not here)
    {0x004EC6, 0x000000}, // (not here)
    {0x00520A, 0x000000}, // (not here)
    {0x006222, 0x000000}, // (not here)
    {0x006914, 0x000000}, // (not here)
    {0x006DA0, 0x000000}, // (not here)
    {0x006FC4, 0x000000}, // (not here)
    {0x006FD0, 0x006866}, // by hand
    {0x007004, 0x000000}, // (not here)
    {0x007086, 0x000000}, // (not here)
    {0x0070A0, 0x006932}, // by hand
    {0x0070A2, 0x000000}, // (not here)
    {0x00F2FC, 0x00DB02}, // by hand
    {0x00F4FC, 0x000000}, // (not here)
    {0x00F638, 0x00DE3C}, // by hand
    {0x00F6A6, 0x000000}, // (not here)
    {0x00FA06, 0x00E20E}, // by hand
    {0x00FA20, 0x00E228}, // by hand
    {0x00FA2A, 0x00E238}, // by hand
    {0x00FAC6, 0x000000}, // (not here)
    {0x00FF82, 0x000000}, // (not here)
    {0x0101AA, 0x000000}, // (not here)
    {0x010556, 0x000000}, // (not here)
    {0x010568, 0x000000}, // (not here)
    {0x01103C, 0x000000}, // (not here)
    {0x011144, 0x000000}, // (not here)
    {0x01123A, 0x000000}, // (not here)
    {0x01133E, 0x000000}, // (not here)
    {0x015BBA, 0x013314}, // by hand
    {0x015BC4, 0x01331E}, // by hand
    {0x015BE4, 0x01333E}, // by hand
    {0x016462, 0x000000}, // (not here)
    {0x016CB6, 0x000000}, // (not here)
    {0x018858, 0x000000}, // (not here)
    {0x018870, 0x000000}, // (not here)
    {0x01890C, 0x000000}, // (not here)
    {0x018936, 0x000000}, // (not here)
    {0x018948, 0x000000}, // (not here)
    {0x018DB2, 0x016282}, // by hand
    {0x0191AC, 0x01667C}, // by hand
    {0x01A57A, 0x0191FC}, // by hand
    {0x01A5F2, 0x019274}, // by hand
    {0x01A9A8, 0x01962A}, // by hand
    {0x01AA2A, 0x019692}, // by hand
    {0x01ACEA, 0x019952}, // by hand
    {0x01AD24, 0x01998C}, // by hand
    {0x01ADA0, 0x019A08}, // by hand
    {0x01ADBC, 0x019A24}, // by hand
    {0x01AE44, 0x019AAC}, // by hand
    {0x01BFA0, 0x000000}, // (not here)
    {0x01C03C, 0x000000}, // (not here)
    {0x01CD80, 0x000000}, // (not here)
    {0x01CDF8, 0x000000}, // (not here)
    {0x01CE48, 0x01BAD0}, // by hand
    {0x01D818, 0x000000}, // (not here)
    {0x01DA7C, 0x000000}, // (not here)
    {0x01DAC4, 0x000000}, // (not here)
    {0x01DB60, 0x000000}, // (not here)
    {0x01DF46, 0x000000}, // (not here)
    {0x01E888, 0x000000}, // (not here)
    {0x01E94A, 0x01D5E8}, // by hand
    {0x01E96E, 0x01D60C}, // by hand
    {0x01EA5E, 0x01D6FC}, // by hand
    {0x01EE9A, 0x000000}, // (not here)
    {0x01EEEA, 0x01DB88}, // by hand
    {0x01EFA2, 0x01DC40}, // by hand
    {0x01FEBE, 0x01EB5C}, // by hand
    {0x01FEF2, 0x01EB90}, // by hand
    {0x01FF5A, 0x01EBF8}, // by hand
    {0x020F80, 0x01FC1E}, // by hand
    {0x020FBE, 0x01FC60}, // by hand
    {0x021032, 0x01FCD4}, // by hand
    {0x021148, 0x01FDF4}, // by hand
    {0x021164, 0x000000}, // (not here)
    {0x021634, 0x000000}, // (not here)
    {0x02191A, 0x000000}, // (not here)
    {0x021DF4, 0x021C56}, // by hand
    {0x0226B2, 0x000000}, // (not here)
    {0x0227F6, 0x000000}, // (not here)
    {0x022810, 0x000000}, // (not here)
    {0x0231C4, 0x000000}, // (not here)
    {0x02348A, 0x000000}, // (not here)
    {0x0239FC, 0x000000}, // (not here)
    {0x023A3E, 0x000000}, // (not here)
    {0x023B78, 0x000000}, // (not here)
    {0x023CC6, 0x000000}, // (not here)
    {0x023E2A, 0x000000}, // (not here)
    {0x023E5E, 0x000000}, // (not here)
    {0x023E92, 0x000000}, // (not here)
    {0x023EC6, 0x000000}, // (not here)
    {0x023EFA, 0x000000}, // (not here)
    {0x02DD74, 0x000000}, // (not here)
    {0x032AB2, 0x000000}, // (not here)
    {0x03935A, 0x000000}, // (not here)
    {0x03C556, 0x000000}, // (not here)
    {0x042D7C, 0x000000}, // (not here)
    {0x0493EE, 0x000000}, // (not here)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// What is this game's own, that the sources follow (games/sfa/family.h says what each is)
inline constexpr bool kCoins = false; // (a home cartridge: Start is enough)
inline constexpr const char *kBoardWords = "The settings of the cartridge's option screen: each as the cartridge has it unless chosen here. Taken when "
                                           "the game starts or is reset; the option screen can still change them.";
inline constexpr bool kObjectBanks = false;
inline constexpr uint32_t kSoundQueue = 0xFF261A, kSoundQueueEnd = 0xFF361A;
inline constexpr uint16_t kSoundQueueMask = 0x1FE, kSoundEntry = 4, kTuneOff = 0xF000;
inline constexpr uint32_t kSongTable = 0x1C84, kSongCount = 0x200, kSongEntry = 2;
inline constexpr bool kQSoundNotice = false;
inline constexpr const char *kColourFile = "sfza20", *kColourFileWhose = "Street Fighter Zero's (CPS Changer), 951020";
// (the hidden mode has a character choice of its own)
inline constexpr uint32_t kCodesDoneToo = 0x0177FE, kChoosingToo = 0x017DEE;
inline constexpr const char *kDramaticHelp = "Two players, whoever they choose, fight M. Bison together: the cartridge's own Dramatic "
                                             "Battle, with no code. (On the arcade board they are Ryu and Ken.)";
inline constexpr uint32_t kShadows = 0xB7A0, kShadowsEnd = 0xB7CD;
// (this program has them itself)
inline constexpr bool kExtras = false;
// (its hidden options, Tokoton, the computer's partner)
inline constexpr void (*kRegisterOwn)() = cps2recomp::RegisterChanger;

} // namespace sfa::family
