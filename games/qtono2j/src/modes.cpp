// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Tonosama no Yabou 2: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
#include "beat.h"
#include "qtono2j.h"
#include "state.h"

#include <cstdint>
#include <iterator>

namespace cps2recomp {

namespace {
    using namespace qtono2j;

    // --- attract mode: a part of the show that is not wanted is passed as it is about to begin ---

    constexpr uint16_t kShowParts[] = {0, kPartStory, kPartTitle, kPartDemonstration, kPartRankings, kPartWarlords}; // (by the choice)
    bool ShowGoes(M68K &) {
        const int wanted = beat::AttractMode() ? beat::AttractShow() : 0;
        const uint16_t part = Ram16(kShowPart);
        if (wanted <= 0 || wanted >= static_cast<int>(std::size(kShowParts)) || part == 0 || Ram16(kShowStep) != 0) {
            return false;
        }
        if (part != kShowParts[wanted]) {
            SetRam16(kShowPart, kShowParts[wanted]);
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
    // (the board's switches, C's: bit 5 off is the show's sound, bit 2 off free play, which score attack begins with, bit 6 off no continue)
    if (beat::AttractMode()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x20);
    }
    if (beat::ScoreAttack()) {
        machine.dip[2] &= static_cast<uint8_t>(~0x44);
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void RegisterModes() {
    beat::Description d;
    d.shows = {"The story only", "The title only", "The demonstration only", "The rankings only", "The eight warlords only"};
    d.showsWords = "What attract mode plays: everything the board does, or only one of its parts, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && !GameOn(); };
    d.credit = [] {}; // (free play is on for it)
    d.credits = [] { return GameOn() ? 0 : 1; };
    d.inGame = GameOn;
    d.score = [] {
        uint32_t score = 0;
        for (uint32_t at = 0; at < 4; at++) {
            const uint8_t digits = Ram8(kPlayer1 + kScore + at);
            score = 100 * score + 10 * (digits >> 4) + (digits & 0xF);
        }
        return score;
    };
    beat::Register(d);
    AddHook(kShowGoes, "ShowGoes", ShowGoes);
}

} // namespace cps2recomp
