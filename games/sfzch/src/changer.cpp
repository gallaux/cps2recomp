// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Street Fighter Zero for the CPS Changer: what the cartridge has and the arcade board has not, each asked for there by buttons held at
// the right time, as switches of the menu. The game does the rest itself.
//
// - The hidden mode: down and two buttons held on pad 2 as the power comes on (000F6E) set kHidden. The option screen then has
//   more, "??????" among the rounds (Tokoton) and more speeds, and the character choice is another (017016), with every fighter on it.
// - Tokoton: a game begun with that number of rounds sets kTokoton: neither the clock (0041DC) nor the health (00E208, 01FDEE) goes
//   down, and the gauges are kept full (00539E).
// - The computer's partner: the light punch held as a one-player game begins (0037AC) sets kPartner; if the player is Ryu or Ken
//   in the punch's colours, the round's set-up (003A08) then makes a dramatic battle, the other of the two played by the computer.
// - The route: the medium punch held there sets kRoutes, and in the hidden mode a one-player game asks, after the choice of a
//   character, which opponents to meet (017816): one of eight lists, or of four hidden ones.
#include "alternative.h"
#include "battle.h"
#include "court.h"
#include "game.h"
#include "lift.h"
#include "session.h"

namespace cps2recomp {

namespace {
    constexpr uint32_t kHidden = 0xFF81CD;       // byte: 1 the hidden options
    constexpr uint32_t kHiddenKnown = 0x000F96;  // whether the buttons were held is known
    constexpr uint32_t kPartner = 0xFFAE50, kRoutes = 0xFFAE52, kTokoton = 0xFFAE55; // bytes: FF when asked for
    constexpr uint32_t kGameAsked = 0x0037D0;    // a game begins, the three above set

    bool HiddenKnown(M68K &) {
        if (FeatureOn("hidden_options") || FeatureOn("choose_route")) {
            SetRam8(kHidden, 1);
        }
        return false;
    }
    bool GameAsked(M68K &) {
        // (not for the toolkit's modes: those make their own matches)
        if (session::InSession() || BattleMode() || court::On() || modes::AttractMode()) {
            return false;
        }
        if (FeatureOn("tokoton")) {
            SetRam8(kTokoton, 0xFF);
        }
        if (FeatureOn("dramatic_partner")) {
            SetRam8(kPartner, 0xFF);
        }
        if (FeatureOn("choose_route")) {
            SetRam8(kHidden, 1);
            SetRam8(kRoutes, 0xFF);
        }
        return false;
    }
} // namespace

void RegisterChanger() {
    Game &game = TheGame();
    game.features.push_back({"dramatic_partner", modes::kModes, "Dramatic battle, one player",
                             "A one-player game with Ryu or Ken, in his own colours: the two of them fight M. Bison, the computer playing the other. "
                             "The cartridge's own, with no button held.",
                             kFeatureMatch | kFeatureOwn});
    game.features.push_back({"tokoton", modes::kModes, "Tokoton",
                             "The cartridge's hidden practice: neither the clock nor the health goes down, and the gauges are full. For the "
                             "games begun with it on.",
                             kFeatureMatch | kFeatureOwn});
    game.features.push_back({"hidden_options", "Game", "Hidden mode",
                             "The cartridge's hidden mode, with no button held as it is switched on: the title is red, the character choice has every "
                             "fighter on it, and the option screen has more. From the next reset.",
                             kFeatureMatch});
    game.features.push_back({"choose_route", "Game", "Choose the route",
                             "A one-player game asks which opponents to meet, one of eight lists or four hidden ones, after the choice of a "
                             "character. With the cartridge's hidden mode, which it switches on.",
                             kFeatureMatch});
    AddHook(kHiddenKnown, "HiddenKnown", HiddenKnown);
    AddHook(kGameAsked, "GameAsked", GameAsked);
}

} // namespace cps2recomp
