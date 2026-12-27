// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Jyangokushi: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
#include "beat.h"
#include "jyangoku.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace jyangoku;

    // The parts are every other two of the numbers (between them, the picture fades), and the other ones the show's second time round
    bool IsPart(uint16_t part) {
        return part >= kPartStory && part % 4 == (part <= kPartsFirstTime ? 0 : 2);
    }

    // The show's part turns to one not wanted: to the one that is, before it has set anything up
    bool ShowTurn(M68K &) {
        struct Show {
            uint16_t part;
            uint8_t noStory;
        };
        constexpr Show kShows[] = {{}, {kPartStory, 0}, {kPartStoryAgain, 2}, {kPartDemonstration, 0}, {kPartRanking, 0}};
        const int show = beat::AttractMode() ? beat::AttractShow() : 0;
        if (show > 0 && IsPart(Ram16(kShowPart)) && Ram16(kShowFade) == 0 && Ram16(kShowStep) == 0) {
            SetRam16(kShowPart, kShows[show].part);
            SetRam8(kShowNoStory, kShows[show].noStory);
        }
        return false;
    }
} // namespace

// Whether the player's own choices (the cheats) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story and the title only", "The title only", "The demonstration only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames && (beat::AttractShow() == 0 || Ram16(kShowPart) >= kPartStory); };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {}; // (the board's free play is on for it)
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] { return Ram32(kPlayer + kScore); };
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
}

} // namespace cps2recomp
