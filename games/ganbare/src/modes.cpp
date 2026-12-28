// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Ganbare! Marine Kun: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer is in
// model.cpp. A viewer is a game begun with a medal nobody put in, with nothing on the sea.
#include "beat.h"
#include "ganbare.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);

namespace {
    using namespace ganbare;

    bool ToStage(Machine &machine, int, int32_t &frames) {
        machine.players[0] = machine.frame > kShowBegins && !GameOn() && (frames & 0x3F) == 0 ? kStart : 0;
        return machine.frame > kShowBegins && GameOn();
    }
    void View(Machine &machine, int, int x, int) {
        SetRam32(kMarineAt, static_cast<uint32_t>(std::clamp(x, 0, kSeaWide - 1)) << 16);
        SetRam32(kMarineSpeed, 0);
        SetRam8(kMedals, 10); // (the game goes on)
        for (uint16_t &player : machine.players) {
            player = 0;
        }
    }
} // namespace

// Whether the player's own choices (the cheats, the medals) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::Viewing();
}
// The viewers begin a game with no medal
bool FreeStart() {
    return beat::Viewing();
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
    d.stages = {"The sea"};
    d.toStage = ToStage;
    d.stagePath = [](int, std::vector<beat::Description::Place> &path) { path = {{0, 0}, {kSeaWide - 1, 0}}; };
    d.stageCamera = [](int &x, int &y) {
        x = Ram16(kMarineAt);
        y = 0;
    };
    d.view = View;
    DescribeModel(d);
    beat::Register(d);
}

} // namespace cps2recomp
