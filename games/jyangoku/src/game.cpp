// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Jyangokushi: what the game's own sources add to the port (see PROGRESS.md): straight to the title, the cheats, the board's settings
// (board.cpp), the modes (modes.cpp) and the music's names (music.cpp).
#include "jyangoku.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);

namespace {
    using namespace jyangoku;

    // --- "Straight to the title": the board's tests, its notices and the story run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 4000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        const bool shown = machine.frame > kBootFrames && Ram16(kShowPart) == kPartStory && Ram16(kShowStep) >= kStepTitle;
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (shown || (machine.frame > kBootFrames && GameOn()) || machine.testSwitch || machine.frame > kSkipMost)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // --- the cheats ---

    bool Cheat(const char *name) {
        return GameOn() && !ChoicesLeftOut() && FeatureOn(name);
    }
    uint32_t Record(uint32_t address) {
        return address & 0xFFFFFF;
    }

    bool ClockTicks(M68K &) {
        if (Cheat("no_clock")) {
            SetRam8(kClockFrames, 60);
        }
        return false;
    }
    bool OpponentLooks(M68K &c) {
        const uint32_t may = Record(c.a[6]) + kMay;
        if (Record(c.a[6]) == kOpponent && Cheat("opponent_never_wins")) {
            SetRam8(may, Ram8(may) & ~1);
        }
        return false;
    }
    bool TileDrawn(M68K &c) {
        const uint32_t who = Record(c.a[6]);
        if (const int luck = GameOn() && !ChoicesLeftOut() ? FeatureValue("the_luck") : 0) {
            SetRam8(who + kLuck, (who == kPlayer) == (luck == 1) ? kLuckMost : 0);
        }
        if (who == kPlayer && Cheat("winning_tile") && (Ram32(who + kWaits) | Ram32(who + kWaits + 4)) != 0) {
            SetRam8(who + kComes, 0xFF);
        }
        return false;
    }
    bool HandWon(M68K &c) {
        const uint32_t winner = Record(c.a[0]), points = Ram32(Record(c.a[1]) + kPoints);
        if (winner == kPlayer && Cheat("one_win") && Ram32(winner + kWin) < points) {
            SetRam32(winner + kWin, points);
        }
        if (winner == kOpponent && Cheat("infinite_points")) {
            c.pc = kMatchGoesOn;
            return true;
        }
        return false;
    }
    bool PointsTaken(M68K &c) {
        if (Record(c.a[4]) != kPlayer || !Cheat("infinite_points")) {
            return false;
        }
        c.pc = kPointsLeft;
        return true;
    }
    bool RiichiPaid(M68K &c) {
        if (Record(c.a[6]) != kPlayer || !Cheat("infinite_points")) {
            return false;
        }
        Return(c);
        return true;
    }
    bool TileShown(M68K &c) {
        if (Record(c.a[6]) == kOpponent && (c.d[1] & kTileFromBehind) != 0 && Cheat("show_tiles")) {
            c.d[1] = (c.d[1] & ~kTileFromBehind) | kTileLies;
        }
        return false;
    }

    // "A ready hand": the thirteen tiles the player is about to be dealt are changed for a hand one tile from winning, three runs, a
    // pair and two tiles in a row, each taken from where it is in the wall (what the first tiles are says which)
    bool Deal(M68K &) {
        if (!Cheat("ready_hand")) {
            return false;
        }
        constexpr int kHand = 13;
        int place[kHand + 1];
        const int first = ((Ram8(kRound) + Ram8(kRoundToo)) & 1) == 0 ? 0 : 1;
        for (int n = 0; n < kHand - 1; n++) {
            place[n] = n / 4 * 8 + first * 4 + n % 4;
        }
        place[kHand - 1] = 24 + first;
        place[kHand] = 26;
        const auto tile = [](int at) { return Ram8(kWall + static_cast<uint32_t>(at)); };
        int filled = 0;
        // (the tile put in the hand's next place, if there is one left that is not in the hand already)
        const auto put = [&](int wanted) {
            for (int at = 0; at < kWallTiles; at++) {
                if (tile(at) != wanted || std::find(place, place + filled, at) != place + filled) {
                    continue;
                }
                const uint32_t to = kWall + static_cast<uint32_t>(place[filled++]);
                const uint8_t was = Ram8(to);
                SetRam8(to, static_cast<uint8_t>(wanted));
                SetRam8(kWall + static_cast<uint32_t>(at), was);
                return;
            }
        };
        int seed[5];
        for (int n = 0; n < 5; n++) {
            seed[n] = tile(40 + n);
        }
        // (each group in a suit of its own turn, among its numbers 2 to 8: so that no tile is wanted five times)
        const auto start = [&](int n, int most) { return 9 * ((seed[0] + n) % 3) + 2 + seed[n] % (most - 1); };
        for (int n = 0; n < 3; n++) {
            const int run = start(n, 6);
            put(run), put(run + 1), put(run + 2);
        }
        const int pair = start(3, 8), two = start(4, 6);
        put(pair), put(pair), put(two), put(two + 1);
        if (first == 0 && Cheat("winning_tile")) {
            put(two + 2); // (the player who begins has one tile more, which is not drawn as the others are)
        }
        return false;
    }
    bool ProvincesMarked(M68K &) {
        if (Cheat("any_province")) {
            for (int n = 0; n < kProvinces; n++) {
                const uint32_t province = kProvince + kProvinceSize * static_cast<uint32_t>(n);
                if (Ram8(province + kProvinceTaken) == 0) {
                    SetRam8(province + kProvinceFar, 0);
                    SetRam8(province + kProvinceOpen, 1);
                }
            }
        }
        return false;
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        BoardState(ar);
        ar.Mark(0x4A59414E); // JYAN
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests, its notices and the story run unseen.",
                             0});
    game.features.push_back({"show_tiles", "Cheats", "The opponent's tiles shown", "The opponent's hand is face up."});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry: the clock stands still, in a hand and on the map."});
    game.features.push_back({"the_luck", "Cheats", "Luck", "Who draws the tiles that go with the hand: the game itself decides how often, by its "
                                                           "difficulty and how the match goes.", 0,
                             {"As the game has it", "Yours", "The opponent's"}});
    game.features.push_back({"ready_hand", "Cheats", "A ready hand", "You are dealt a hand that wants one more tile to win."});
    game.features.push_back({"winning_tile", "Cheats", "The winning tile comes", "With one tile left to find, the next one you draw is it."});
    game.features.push_back({"opponent_never_wins", "Cheats", "The opponent never wins", "The opponent lets every winning tile go by."});
    game.features.push_back({"one_win", "Cheats", "One win is enough", "A hand won takes all the opponent has left."});
    game.features.push_back({"infinite_points", "Cheats", "Infinite points", "A hand lost, or a riichi, costs you nothing."});
    game.features.push_back({"any_province", "Cheats", "Attack anywhere", "Any province can be attacked, not only those next to yours."});
    RegisterBoard();
    RegisterModes();
    AddHook(kTurnTicks, "TurnTicks", ClockTicks);
    AddHook(kRulerTicks, "RulerTicks", ClockTicks);
    AddHook(kProvinceTicks, "ProvinceTicks", ClockTicks);
    AddHook(kOpponentClaims, "OpponentClaims", OpponentLooks);
    AddHook(kOpponentDraws, "OpponentDraws", OpponentLooks);
    AddHook(kTileDrawn, "TileDrawn", TileDrawn);
    AddHook(kHandWon, "HandWon", HandWon);
    AddHook(kPointsTaken, "PointsTaken", PointsTaken);
    AddHook(kRiichiPaid, "RiichiPaid", RiichiPaid);
    AddHook(kDeal, "Deal", Deal);
    AddHook(kTileShown, "TileShown", TileShown);
    AddHook(kProvincesMarked, "ProvincesMarked", ProvincesMarked);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
