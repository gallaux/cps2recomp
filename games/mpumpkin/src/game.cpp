// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magical Pumpkin: what the game's own sources add to the port (see PROGRESS.md): free play, a coin held for long, straight to the
// title, where a ride begins and which place it goes through, the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "mpumpkin.h"
#include "state.h"

#include <algorithm>
#include <iterator>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool FreeStart();
uint32_t ViewedScene();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace mpumpkin;

    // --- "Straight to the title": the board's tests, the makers' names and the opening run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;

    void TitleFrame(Machine &machine) {
        if (ChoicesLeftOut()) { // (a mode of the menu started: its start is its own, and so is running unseen)
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (machine.frame >= kTitleThere || RideOn() || machine.testSwitch)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- the coins ---

    int g_coinHeld = 0; // for how many frames the coin has been held

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        // Free play: Start is a coin (the board, which has no Start button, begins a ride with one)
        const bool free = FreeStart() || (!ChoicesLeftOut() && FeatureOn("free_play"));
        if (free && (machine.players[0] & kStart) && machine.frame > kShowBegins && !RideOn() && Ram8(kCredits) == 0) {
            SetRam8(kCredits, 1);
        }
        // A coin key held is one coin: the board takes a coin that does not fall through (30 frames) for one that is stuck, and stops
        constexpr int kFallsThrough = 20;
        g_coinHeld = (machine.players[0] & kCoin) ? std::min(g_coinHeld + 1, kFallsThrough + 1) : 0;
        if (g_coinHeld > kFallsThrough && FeatureOn("coin_falls")) {
            machine.players[0] &= static_cast<uint16_t>(~kCoin);
        }
    }

    // --- where a ride begins, and the place it goes through ---

    bool RideBegins(M68K &c) {
        constexpr uint32_t kScenes[] = {0, kMeeting, kVillage, kToyTown, kSignpost, kDragonRoad, kParty};
        const uint32_t viewed = ViewedScene();
        const int wanted = ChoicesLeftOut() ? 0 : std::clamp(FeatureValue("start_at"), 0, static_cast<int>(std::size(kScenes)) - 1);
        const uint32_t scene = viewed ? viewed : kScenes[wanted];
        if (scene == 0) {
            return false;
        }
        c.pc = scene;
        return true;
    }
    bool PlaceChosen(M68K &c) {
        const int wanted = ChoicesLeftOut() ? 0 : FeatureValue("place");
        const uint32_t chosen = c.a[0] & 0xFFFFFF;
        if (wanted > 0 && (chosen == kVillage || chosen == kToyTown)) {
            c.a[0] = wanted == 1 ? kVillage : kToyTown;
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x4D50554D); // MPUM
        ar.Pod(g_title);
        ar.Pod(g_coinHeld);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start begins a ride without a coin.", kFeatureEnhanced});
    game.features.push_back({"coin_falls", "Game", "A coin never sticks",
                             "The coin button held for long is still one coin. The board takes it for a coin that is stuck, "
                             "and stops until it is reset.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and the opening run unseen.", 0});
    game.features.push_back({"start_at", "Game", "A ride begins at", "Where a new ride begins.", 0,
                             {"The beginning", "The friends meet", "The fairies' village", "The toy town", "The dragon comes", "The dragon's road",
                              "The party"}});
    game.features.push_back({"place", "Game", "The place on the way", "Which place the friends go through first: the board has them by turns.", 0,
                             {"By turns", "The fairies' village", "The toy town"}});
    RegisterModes();
    AddHook(kRideBegins, "RideBegins", RideBegins);
    AddHook(kPlaceChosen, "PlaceChosen", PlaceChosen);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
