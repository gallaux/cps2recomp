// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magical Pumpkin: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game. The model viewer is in
// model.cpp. A viewer is a ride begun with no coin at the place chosen, run unseen up to it; the way through it goes no further than
// the viewer says.
#include "beat.h"
#include "mpumpkin.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void DescribeModel(beat::Description &d); // model.cpp
void ModelState(Archive &ar);

namespace {
    using namespace mpumpkin;

    struct Place {
        const char *name;
        uint32_t scene;
        int from, to; // the part of the way that is shown
    };
    const Place kPlacesSeen[] = {
        {"The fairies' village", kVillage, 1, 0x770},
        {"The toy town", kToyTown, 1, 0x770},
        {"The dragon's road", kDragonRoad, 0x100, 0xA00},
    };
    const Place &Viewed() {
        return kPlacesSeen[std::clamp(beat::ViewedStage(), 0, static_cast<int>(std::size(kPlacesSeen)) - 1)];
    }

    // (the game goes a pixel a frame along a place at the most, and the toolkit's fastest scroll is three: a pixel here is three there)
    constexpr int kSlower = 3;

    int g_along = 0;      // how far the viewer lets the way go
    bool g_there = false; // the place has begun to go by

    bool ToStage(Machine &machine, int, int32_t &frames) {
        if (!RideOn()) {
            g_along = Viewed().from;
        }
        machine.players[0] = machine.frame > kShowBegins && !RideOn() && (frames & 0xC) == 0 ? kStart : 0;
        return RideOn() && Ram16(kWay) >= Viewed().from && Ram16(kWay) < Viewed().to && g_there;
    }
    void StagePath(int stage, std::vector<beat::Description::Place> &path) {
        const Place &place = kPlacesSeen[std::clamp(stage, 0, static_cast<int>(std::size(kPlacesSeen)) - 1)];
        path = {{kSlower * place.from, 0}, {kSlower * place.to, 0}};
    }
    void StageCamera(int &x, int &y) {
        x = kSlower * Ram16(kWay);
        y = 0;
    }
    void View(Machine &, int, int x, int) {
        if (x >= 0) {
            g_along = std::clamp(x / kSlower, Viewed().from, Viewed().to);
        }
    }

    // A frame along a place's way: whether it stays where it is
    bool Stays() {
        if (!beat::Viewing()) {
            return false;
        }
        g_there = true;
        return Ram16(kWay) >= g_along;
    }
    template <uint32_t To>
    bool GoesTo(M68K &c) {
        if (!Stays()) {
            return false;
        }
        c.pc = To;
        return true;
    }
    bool RoadGoes(M68K &c) {
        if (!Stays()) {
            return false;
        }
        Return(c);
        return true;
    }
} // namespace

// Whether the player's own choices (where a ride begins, the place) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::Viewing();
}
// The viewers begin a ride with no coin
bool FreeStart() {
    return beat::Viewing();
}
uint32_t ViewedScene() {
    return beat::Viewing() ? Viewed().scene : 0;
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (the board's switches: B's bits 0 and 1 on are the show's sound each time, 2 and 3 on the longest way)
    if (beat::AttractMode()) {
        machine.dip[1] |= 0x03;
    }
    if (beat::Viewing()) {
        machine.dip[1] |= 0x0C;
        if (!RideOn()) {
            g_there = false;
        }
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ModelState(ar);
    ar.Pod(g_along);
    ar.Pod(g_there);
}

// The viewer's place is there
bool PlaceThere() {
    return beat::Viewing() && RideOn() && g_there;
}

void RegisterModes() {
    beat::Description d;
    d.showBegun = [](const Machine &machine) { return machine.frame > kShowBegins; };
    d.canStart = [](const Machine &machine) { return machine.frame > kShowBegins && !RideOn(); };
    d.inGame = RideOn;
    for (const Place &place : kPlacesSeen) {
        d.stages.push_back(place.name);
    }
    d.toStage = ToStage;
    d.stagePath = StagePath;
    d.stageCamera = StageCamera;
    d.view = View;
    d.oneWay = true;
    d.viewLayers = 0xD; // (not the first scroll screen: the words)
    DescribeModel(d);
    beat::Register(d);
    AddHook(kVillageGoes, "VillageGoes", GoesTo<kVillageStays>);
    AddHook(kToyTownGoes, "ToyTownGoes", GoesTo<kToyTownStays>);
    AddHook(kDragonRoadGoes, "RoadGoes", RoadGoes);
}

} // namespace cps2recomp
