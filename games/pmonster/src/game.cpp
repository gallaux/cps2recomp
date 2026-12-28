// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puchi Monster: what the game's own sources add to the port (see PROGRESS.md): medals from the Start button, a medal held for long,
// straight to the title, the level, the cheats, the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "pmonster.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool FreeStart();
int ViewedGame();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace pmonster;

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
        // Start is a medal. The board's own Start button is the one it is played with (the first), and the line that is Start on other boards
        // is the switch with which the hopper is emptied, so it is kept from it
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

    // --- the level, and the cheats ---

    bool Cheat(const char *name) {
        return !ChoicesLeftOut() && GameOn() && FeatureOn(name);
    }
    bool MedalsTaken(M68K &) {
        const int choice = ChoicesLeftOut() ? 0 : FeatureValue("level");
        const int level = choice > 0 ? std::min(choice + 1, kLevels) : 0;
        if (Ram8(kLevel) > 0 && Ram8(kLevel) < level) {
            SetRam8(kLevel, static_cast<uint8_t>(level));
        }
        return false;
    }
    bool MedalGoes(M68K &c) {
        if (!Cheat("infinite_medals")) {
            return false;
        }
        c.pc = kMedalGone;
        return true;
    }
    // (the race is not over until he is there too: he keeps just behind until the fox is)
    bool RivalRuns(M68K &c) {
        constexpr int kBehind = 0x40;
        const int mine = static_cast<int16_t>(Ram16(kRaceMine)), his = static_cast<int16_t>(Ram16(kRaceRival));
        if (mine < 0 || mine >= kRaceLong || his + kBehind < mine || !Cheat("easy_rivals")) {
            return false;
        }
        c.pc = kRivalRan;
        return true;
    }
    // (in the viewers nobody pulls: the rope, and the picture with it, stays)
    bool RivalPulls(M68K &c) {
        if (ViewedGame() < 0 && !Cheat("easy_rivals")) {
            return false;
        }
        Return(c);
        return true;
    }
    bool BallIn(M68K &c) {
        if ((c.d[0] & 0xFFFF) != 1 || !Cheat("easy_rivals")) {
            return false;
        }
        c.pc = kBallCounted;
        return true;
    }
    bool RouletteStops(M68K &c) {
        if (Cheat("best_roulette")) {
            c.d[1] = kRouletteMost;
        }
        return false;
    }

    // The game the stage viewer shows
    bool GameChosen(M68K &) {
        if (const int game = ViewedGame(); game >= 0) {
            SetRam8(kGame, static_cast<uint8_t>(game));
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x50554348); // PUCH
        ar.Pod(g_title);
        ar.Pod(g_medals);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Medals from Start", "Each press of Start is a medal: up to three for a game.", kFeatureEnhanced});
    game.features.push_back({"coin_falls", "Game", "A medal never sticks",
                             "The medal button held for long is still one medal. The board takes it for one that is stuck, "
                             "and stops until it is reset.",
                             kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and the opening run unseen.", 0});
    game.features.push_back({"level", "Game", "Level",
                             "The level of a game, by which the roulette pays more: as many medals as go in for it, or more for the first one.", 0,
                             {"By the medals", "2 at least", "3"}});
    game.features.push_back({"infinite_medals", "Cheats", "Infinite medals", "A game takes no medal: one is enough to play on."});
    game.features.push_back({"easy_rivals", "Cheats", "The rivals give in",
                             "The rival never runs past the fox, does not pull, and his balls do not count."});
    game.features.push_back({"best_roulette", "Cheats", "The roulette's most", "The roulette stops where it gives the most medals."});
    RegisterModes();
    AddHook(kMedalsTaken, "MedalsTaken", MedalsTaken);
    AddHook(kMedalGoes, "MedalGoes", MedalGoes);
    AddHook(kRivalRuns, "RivalRuns", RivalRuns);
    AddHook(kRivalPulls, "RivalPulls", RivalPulls);
    AddHook(kBallIn, "BallIn", BallIn);
    AddHook(kRouletteStops, "RouletteStops", RouletteStops);
    AddHook(kGameChosen, "GameChosen", GameChosen);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
