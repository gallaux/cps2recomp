// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pokonyan! Balloon: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, the flight's places,
// who lives in the house, the modes (modes.cpp, model.cpp) and the music's names (music.cpp).
#include "pokonyan.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool FreeStart();
int ViewedPlace();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace pokonyan;

    // --- "Straight to the title": the board's tests, its warning and the maker's name run unseen ---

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

    // --- free play: Start is a coin (the board, which has no Start button, begins a ride with one) ---

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        const bool free = FreeStart() || (!ChoicesLeftOut() && FeatureOn("free_play"));
        if (free && (machine.players[0] & kStart) && machine.frame > kShowBegins && !RideOn() && Ram16(kCredits) == 0 && Ram8(kCoinTaken) == 0) {
            SetRam16(kCredits, 1); // (as the board's service switch does, 02127A)
            SetRam8(kCoinTaken, 1);
        }
    }

    // --- the places of a flight, and how many there are ---

    int g_flown = 0; // how many places a longer flight has left behind

    constexpr int kLengths[] = {0, 6, 12, -1}; // (the "flight" choice: 0 as the board, -1 for ever)

    void Swap(uint32_t a, uint32_t b) {
        const uint8_t was = Ram8(a);
        SetRam8(a, Ram8(b));
        SetRam8(b, was);
    }

    bool PlacesDrawn(M68K &) {
        g_flown = 0;
        const int viewed = ViewedPlace();
        if (viewed < 0 && ChoicesLeftOut()) {
            return false;
        }
        const int wanted[] = {viewed >= 0 ? viewed + 1 : FeatureValue("place_1"), viewed >= 0 ? 0 : FeatureValue("place_2"),
                              viewed >= 0 ? 0 : FeatureValue("place_3")};
        for (uint32_t n = 0; n < 3; n++) {
            const uint8_t place = static_cast<uint8_t>(wanted[n] - 1);
            if (wanted[n] < 1 || wanted[n] > kPlaceCount || Ram8(kPlaces + n) == place) {
                continue;
            }
            // (one that comes later in the flight anyway changes places with this one's)
            for (uint32_t later = n + 1; later < 4; later++) {
                if (Ram8(kPlaces + later) == place) {
                    Swap(kPlaces + n, kPlaces + later);
                }
            }
            SetRam8(kPlaces + n, place);
        }
        return false;
    }

    // A place has begun. In a longer flight the places move up before the last one is reached, and another is drawn: one that is not
    // among the next
    bool PlaceBegun(M68K &) {
        const int wanted = ChoicesLeftOut() ? 0 : kLengths[std::clamp(FeatureValue("flight"), 0, 3)];
        const int number = Ram8(kPlaceNumber);
        if (wanted == 0 || number < 2 || number < Ram8(kPlacesFlown) || (wanted > 0 && g_flown + number >= wanted)) {
            return false;
        }
        for (uint32_t n = 0; n < 3; n++) {
            SetRam8(kPlaces + n, Ram8(kPlaces + n + 1));
        }
        uint8_t place = 0;
        do {
            const uint16_t drawn = static_cast<uint16_t>(Ram16(kRandom) * 5 + 0x3711); // (as the game draws one)
            SetRam16(kRandom, drawn);
            place = static_cast<uint8_t>((drawn >> 8) % kPlaceCount);
        } while (place == Ram8(kPlaces) || place == Ram8(kPlaces + 1) || place == Ram8(kPlaces + 2));
        SetRam8(kPlaces + 3, place);
        SetRam8(kPlaceNumber, static_cast<uint8_t>(number - 1));
        g_flown++;
        return false;
    }

    bool GuestDrawn(M68K &) {
        const int guest = ChoicesLeftOut() ? 0 : FeatureValue("guest");
        if (guest >= 1 && guest <= 4) {
            SetRam8(kGuest, static_cast<uint8_t>(guest - 1));
        }
        return false;
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x504F4B4F); // POKO
        ar.Pod(g_title);
        ar.Pod(g_flown);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    const std::vector<const char *> places = {"As it comes", "Africa", "America", "Egypt", "The sea", "The ice", "Europe"};
    game.features.push_back({"free_play", "Game", "Free play", "Start begins a ride without a coin.", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and the maker's name run unseen.", 0});
    game.features.push_back({"flight", "Game", "The flight's length",
                             "How many places a ride flies over: as many as the board is set to, or more.", 0,
                             {"As the board is set", "6 places", "12 places", "For ever"}});
    game.features.push_back({"place_1", "Game", "The first place", "Where the flight begins.", 0, places});
    game.features.push_back({"place_2", "Game", "The second place", "Where the flight goes next.", 0, places});
    game.features.push_back({"place_3", "Game", "The third place", "Where the flight goes after that, when it has three places.", 0, places});
    game.features.push_back({"guest", "Game", "In the house", "Who comes out of the house at the end of the ride.", 0,
                             {"As it comes", "Pokonyan", "The boy with glasses", "The boy with black hair", "Miki"}});
    RegisterModes();
    AddHook(kPlacesDrawn, "PlacesDrawn", PlacesDrawn);
    AddHook(kPlaceBegun, "PlaceBegun", PlaceBegun);
    AddHook(kGuestDrawn, "GuestDrawn", GuestDrawn);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
