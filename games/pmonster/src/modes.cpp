// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puchi Monster: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer is in model.cpp.
// A viewer is a game begun with a medal nobody put in, with nobody in it and its time standing still.
#include "beat.h"
#include "pmonster.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);

namespace {
    using namespace pmonster;

    constexpr int kRaceEnd = kRaceSeen + kRaceLong - 8; // (at the race's end it is over)

    int Viewed() {
        return std::clamp(beat::ViewedStage(), 0, kGameCount - 1);
    }
    bool There() {
        return Played() && Ram8(kGame) == Viewed();
    }
    // The game goes no further by itself: its time, and the runners at a place (the picture's left; under 0: where they are)
    void Stands(int x) {
        SetRam8(kTimeGone, 0);
        SetRam8(kTimeLeft, 10);
        if (Ram8(kGame) == kRace && x >= 0) {
            const uint16_t at = static_cast<uint16_t>(std::min(x, kRaceEnd) - kRaceSeen);
            SetRam16(kRaceMine, at);
            SetRam16(kRaceRival, at);
        }
    }

    bool ToStage(Machine &machine, int, int32_t &frames) {
        const bool press = (frames & 0xF) == 0;
        machine.players[0] = 0;
        if (press && machine.frame > kShowBegins) {
            machine.players[0] = Ram8(kPart) == kPartShow ? kStart : Ram8(kPart) == kPartChoice ? kPunch1 : 0;
        }
        if (There()) {
            Stands(0);
        }
        return There();
    }
    void StagePath(int stage, std::vector<beat::Description::Place> &path) {
        path = {{0, 0}};
        if (stage == kRace) {
            path.push_back({kRaceEnd, 0});
        }
    }
    void StageCamera(int &x, int &y) {
        x = Ram8(kGame) == kRace ? static_cast<int16_t>(Ram16(kRaceMine)) + kRaceSeen : 0;
        y = 0;
    }
    void View(Machine &machine, int, int x, int) {
        if (!There()) {
            return;
        }
        Stands(x);
        for (uint16_t &player : machine.players) {
            player = 0;
        }
    }
} // namespace

// Whether the player's own choices (the level, the cheats, the medals) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::Viewing();
}
// The viewers begin a game with no medal
bool FreeStart() {
    return beat::Viewing();
}
int ViewedGame() {
    return beat::Viewing() ? Viewed() : -1;
}
// The viewer's place is there
bool PlaceThere() {
    return beat::Viewing() && There();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (the board's switches: C's bits 0 and 1 on are the show's sound each time)
    if (beat::AttractMode()) {
        machine.dip[2] |= 0x03;
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
}

void RegisterModes() {
    beat::Description d;
    d.showBegun = [](const Machine &machine) { return machine.frame > kShowBegins; };
    d.canStart = [](const Machine &machine) { return machine.frame > kShowBegins && !GameOn(); };
    d.inGame = GameOn;
    d.stages = {"The race", "The tug of war", "The ball toss"};
    d.toStage = ToStage;
    d.stagePath = StagePath;
    d.stageCamera = StageCamera;
    d.view = View;
    d.oneWay = true;    // (the race is drawn as it goes by)
    d.viewLayers = 0xD; // (not the first scroll screen: the faces, the times, the button)
    DescribeModel(d);
    beat::Register(d);
}

} // namespace cps2recomp
