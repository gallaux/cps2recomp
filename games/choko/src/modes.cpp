// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Janpai Puzzle Choukou: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
#include "beat.h"
#include "choko.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace choko;

    // The show's part turns to one not wanted: to the one that is, before it has set anything up
    bool ShowTurn(M68K &) {
        constexpr uint16_t kShows[] = {0, kPartStory, kPartTitle, kPartHowTo, kPartDemonstration, kPartRanking};
        const int show = beat::AttractMode() ? beat::AttractShow() : 0;
        if (show > 0 && Ram16(kStep) == 0) {
            SetRam16(kPart, kShows[show]);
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
    d.shows = {"The story and the title only", "The title only", "How to play only", "The demonstration only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {}; // (the board's free play is on for it)
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] { return Ram32(kScore); };
    beat::Register(d);
    AddHook(kShowTurn, "ShowTurn", ShowTurn);
}

} // namespace cps2recomp
