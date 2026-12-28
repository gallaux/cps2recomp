// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pokonyan! Balloon: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer is in
// model.cpp. A viewer is a ride begun with no coin over the place chosen, run unseen up to it, with nothing in the air.
#include "beat.h"
#include "pokonyan.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);

namespace {
    using namespace pokonyan;

    int ViewedPlaceOf() {
        return std::clamp(beat::ViewedStage(), 0, kPlaceCount - 1);
    }
    bool Seen() {
        return beat::Viewing() && Flying() && static_cast<int16_t>(Ram16(kPlaceShown)) == ViewedPlaceOf();
    }

    bool ToStage(Machine &machine, int, int32_t &frames) {
        machine.players[0] = machine.frame > kShowBegins && !RideOn() && (frames & 0xC) == 0 ? kStart : 0;
        return Seen();
    }
    // (the scroll goes up from kPlaceFirst as the flight goes on, and what is seen goes up the map)
    void StagePath(int, std::vector<beat::Description::Place> &path) {
        path = {{0, kPlaceFirst + kPlaceLines}, {0, kPlaceFirst}};
    }
    void StageCamera(int &x, int &y) {
        x = 0;
        y = 2 * kPlaceFirst + kPlaceLines - Ram16(kPlaceDown);
    }
    void View(Machine &, int, int, int y) {
        if (!Seen()) {
            return;
        }
        SetRam8(kPlaceTime, 0); // (the place goes by no further by itself)
        if (y >= 0) {
            SetRam16(kPlaceDown, static_cast<uint16_t>(2 * kPlaceFirst + kPlaceLines - y));
        }
    }
} // namespace

// Whether the player's own choices (the places, the guest) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::Viewing();
}
// The viewers begin a ride with no coin
bool FreeStart() {
    return beat::Viewing();
}
int ViewedPlace() {
    return beat::Viewing() ? ViewedPlaceOf() : -1;
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (the board's switches: B's bits 0 and 1 on are the show's sound each time)
    if (beat::AttractMode()) {
        machine.dip[1] |= 0x03;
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
    d.canStart = [](const Machine &machine) { return machine.frame > kShowBegins && !RideOn(); };
    d.inGame = RideOn;
    d.stages = {"Africa", "America", "Egypt", "The sea", "The ice", "Europe"};
    d.toStage = ToStage;
    d.stagePath = StagePath;
    d.stageCamera = StageCamera;
    d.view = View;
    d.viewLayers = 0x5; // (the place alone: not the clouds, nor the words)
    DescribeModel(d);
    beat::Register(d);
}

} // namespace cps2recomp
