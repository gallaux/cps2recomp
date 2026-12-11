// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction (Muscle Bomber Duo's program) as one of the games made from Slam Masters' program, whose sources it builds (games/slammast/src; places.h
// there): where the places those sources name are in this game.
#pragma once

#include <array>
#include <cstdint>

#include <vector>

namespace cps2recomp {
class Machine;
namespace native_video {
struct PaletteUpload;
}
}

namespace cps2recomp::slammast::family {

struct Place {
    uint32_t slammast, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x010F38, 0x00F5A0}, // the attract show puts up the title: the first step of the object that draws the logo by hand
    {0x04B9AA, 0x04B2C4}, // an instruction, 5 on alike
    {0x04DB00, 0x04D33E}, // an instruction, 8 on alike
    {0x04E868, 0x04DF28}, // an instruction, 4 on alike
    {0xFF8D6D, 0xFF8D53}, // a variable the code names so (6/6)
    {0xFF90DA, 0xFF8FFE}, // a variable the code names so (59/59)
    {0xFFA0C4, 0xFFA008}, // a variable the code names so (77/78)
    {0xFFA0C8, 0xFFA00C}, // a variable the code names so (22/22)
    {0xFFA0CB, 0xFFA00F}, // a variable the code names so (2/2)
    {0xFFA2A5, 0xFFA239}, // a variable the code names so (3/3)
    {0xFFCB40, 0xFFCAD4}, // a variable the code names so (42/42)
    {0xFFCB58, 0xFFCAEC}, // a variable the code names so (22/22)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// What this game's own sources add: Ring of Destruction's pictures (src/)
void RegisterOwnSources();
void RegisterStages(); // (src/stages.cpp: a Ring of Destruction ring behind the match)
void EntranceColours(Machine &machine); // (the match's colours, after a skipped entrance)
bool InEntrance();     // (... and Duo's entrance being skipped: the steps before the match, shown black)
// ... and Duo's wrestlers drawn on its mat: the object list as the board takes it (Video::objectsTaken)
void OnTheRing(uint16_t *list, int last);
// (src/faces.cpp) The panel's faces Ring of Destruction's portraits: put in (each frame), and whether slot n's is, with the
// colour set of Ring of Destruction's scroll screens' colours (at RodScrollColours()) that it is drawn with
void PutFaces(Machine &machine);
bool FaceShown(int slot, int &colours, bool &grey);
uint32_t RodScrollColours();
// (src/ending.cpp) The captions' and the result's words: a new wrestler's name and lines where Duo writes his template's
void PutCaptions(Machine &machine);
void PutBelt(Machine &machine); // (the belt's art taken away, its portraits drawn: src/versus.cpp)
void BeltObjects(uint16_t *list, int &last, uint32_t *marks);
void PutLosers(Machine &machine); // (the result's beaten, Ring of Destruction's portraits: src/versus.cpp)
void LoserObjects(uint16_t *list, int &last, uint32_t *marks);
int ResultTeam(bool top); // (the team, 0 or 1, of the result's beaten shown at its top or its bottom; -1: none)
void RatingsFrame(Machine &machine); // (a new wrestler's icon on the ratings: src/ratings.cpp)
void RatingsObjects(uint16_t *list, int &last, uint32_t *marks);
void RatingsColours(native_video::PaletteUpload &upload);
// (src/roster.cpp) Ring of Destruction's four of its own (roster.h): each slot's wrestler as Ring of Destruction numbers
// them (a new one's when his player chose him), kept up each frame, and the damage he deals and takes
int RodWrestler(int slot);
void RosterFrame(Machine &machine);
uint16_t DamageDealt(uint32_t record, uint16_t damage);
bool WrestlerDrawn(int slot); // (a wrestler of the slot is on the screen: in play, or a match is on)
int NewWrestlerIn(int slot); // (his place in roster.h's kNewWrestlers, or -1: none, or not in play)
// (src/faces.cpp) A wrestler's panel portrait's top left tile, neutral, and its colour set (Ring of Destruction's)
uint16_t PortraitTile(int who);
int PortraitColours(int who);
// (src/select.cpp) Ring of Destruction's player select over Duo's: each frame, its tiles as Duo writes over them, its
// objects in the list the board takes (with their Video::extraTiles marks), its colours (from its program)
void PutSelect(Machine &machine);
bool SelectWritten(Machine &machine, uint32_t address);
void SelectObjects(uint16_t *list, int &last, uint32_t *marks);
void SelectColours(native_video::PaletteUpload &upload, const std::vector<uint8_t> &rod);
int SelectedWho(int slot); // (the wrestler slot n chose, or is on: Ring of Destruction's number, -1 none)
const uint16_t *SelectSecondColours(int who, int set); // (his portrait's second colours, its colour set 0-3)
// (src/versus.cpp) Ring of Destruction's versus portraits on Duo's versus screen
void VersusObjects(uint16_t *list, int &last, uint32_t *marks);
void VersusColours(native_video::PaletteUpload &upload);
void PutVersus(Machine &machine);                    // (... and a team's name with a new wrestler)
bool VersusWritten(Machine &machine, uint32_t address);
// (src/copies.cpp) A wrestler chosen more than once: the copy slot n is (0-3) among the four slots' wrestlers (Ring of
// Destruction's numbers, -1 none), his sprite's colours for it, and his pictures' colours turned to go with them
void PrepareCopies(Machine &machine, const std::vector<uint8_t> &rod);
int CopyOf(const int who[4], int slot);
const uint16_t *CopyColours(int who, int copy);
void TurnColours(uint16_t *colours, int count, int who, int copy);
// (src/swap.cpp) A new wrestler's frames his own, in the list the board takes; `marks` the list's Video::extraTiles
// A new wrestler's pieces that are his template's still (a frame of the template's no pair has, what it draws away
// from him) are drawn in a colour set of their own for his slot, with the template's colours (PaletteTaken): sets no
// match of Duo's draws with (over 15,000 frames of matches), and below 19, which the ring's code takes for Duo's stage
inline constexpr int kTemplateColours[4] = {0x11, 0x14, 0x15, 0x17};
void SwapFrames(uint16_t *list, int &last, uint32_t *marks);
void ContinueFrames(uint16_t *list, int &last, uint32_t *marks); // (... and on the continue screen, his stance)

} // namespace cps2recomp::slammast::family
