// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Ganbare! Marine Kun: what the game's own sources add to the port (see PROGRESS.md): medals from the Start button, a medal held for
// long, straight to the title, the cheats, the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "ganbare.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool FreeStart();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace ganbare;

    // --- "Straight to the title": the board's tests, the maker's name and the opening run unseen ---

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
            if (g_title.skipping && (machine.frame >= kTitleThere || (machine.frame > kShowBegins && GameOn()) || machine.testSwitch)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- the medals ---

    struct Medals {
        bool startWas = false;
        int held[2] = {}; // for how many frames each slot has been held
    } g_medals;

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        // Start is a medal. The board has no Start button: its line is the switch with which the hopper is emptied, so it is kept from it
        const bool start = (machine.players[0] & kStart) != 0;
        const bool free = (FreeStart() || (!ChoicesLeftOut() && FeatureOn("free_play"))) && !machine.testSwitch;
        if (free && start && !g_medals.startWas && machine.frame > kShowBegins) {
            SetRam8(kMedalsCome, static_cast<uint8_t>(Ram8(kMedalsCome) + 1));
        }
        if (free) {
            machine.players[0] &= static_cast<uint16_t>(~kStart);
        }
        g_medals.startWas = start;
        // A medal key held is one medal: the board takes a medal that does not fall through for one that is stuck, and stops
        constexpr int kFallsThrough = 20;
        for (int slot = 0; slot < 2; slot++) {
            int &held = g_medals.held[slot];
            held = (machine.players[slot] & kCoin) ? std::min(held + 1, kFallsThrough + 1) : 0;
            if (held > kFallsThrough && FeatureOn("coin_falls")) {
                machine.players[slot] &= static_cast<uint16_t>(~kCoin);
            }
        }
    }

    // --- the cheats ---

    bool Cheat(const char *name) {
        return !ChoicesLeftOut() && FeatureOn(name);
    }
    bool TorpedoGoes(M68K &c) {
        if (!Cheat("infinite_torpedoes")) {
            return false;
        }
        c.pc = kTorpedoGone;
        return true;
    }
    bool ChancesDrawn(M68K &c) {
        if (Cheat("every_hit")) {
            for (uint32_t kind = 0; kind < kChanceCount; kind++) {
                SetRam8((c.a[4] & 0xFFFFFF) + kChances + kind, 0xFF);
            }
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x4D41524E); // MARN
        ar.Pod(g_title);
        ar.Pod(g_medals);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Medals from Start", "Each press of Start is a medal: a torpedo to fire.", kFeatureEnhanced});
    game.features.push_back({"coin_falls", "Game", "A medal never sticks",
                             "The medal button held for long is still one medal. The board takes it for one that is stuck, "
                             "and stops until it is reset.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and the opening run unseen.", 0});
    game.features.push_back({"infinite_torpedoes", "Cheats", "Infinite torpedoes", "A torpedo fired takes no medal."});
    game.features.push_back({"every_hit", "Cheats", "Every hit sinks",
                             "A ship that is hit always sinks. The board draws whether it can, by how many medals it has given back."});
    RegisterModes();
    AddHook(kTorpedoGoes, "TorpedoGoes", TorpedoGoes);
    AddHook(kChancesDrawn, "ChancesDrawn", ChancesDrawn);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
