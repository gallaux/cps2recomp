// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Tonosama no Yabou 2: what the game's own sources add to the port (see PROGRESS.md): straight to the title, the cheats, the modes
// (modes.cpp) and the music's names (music.cpp).
#include "qtono2j.h"
#include "state.h"

#include <array>
#include <vector>

namespace cps2recomp {

void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace qtono2j;

    // --- "Straight to the title": the board's tests, the maker's name and the story run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 6000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        const bool begun = machine.frame > kBootFrames;
        const bool shown = begun && Ram16(kShowPart) == kPartTitle && Ram16(kShowStep) >= kTitleThere;
        if (ChoicesLeftOut()) { // (a mode of the menu started: its start is its own, and so is running unseen)
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
            }
            if (g_title.skipping && (shown || (begun && GameOn()) || machine.testSwitch || machine.frame > kSkipMost)) {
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
    bool Go(M68K &c, uint32_t to) {
        c.pc = to;
        return true;
    }

    bool AnswerDrawn(M68K &c) {
        return Cheat("show_answer") && Go(c, kAnswerMarked);
    }
    bool SiegeBegins(M68K &c) {
        return Cheat("one_answer") && Go(c, kSiegeShort);
    }
    bool RightAnswer(M68K &) {
        if (Cheat("one_answer")) {
            SetRam16(kQuota, 1);
        }
        return false;
    }
    bool GeneralLost(M68K &c) {
        return Cheat("infinite_generals") && Go(c, kGeneralKept);
    }
    bool ClockGoes(M68K &c) {
        return Cheat("no_clock") && Go(c, kClockHeld);
    }
    // A button has been pressed (D0) for an answer that is there: the right one's in its place
    bool Answered(M68K &c) {
        if (Cheat("any_answer")) {
            c.d[0] = (c.d[0] & 0xFFFF0000) | Ram16((c.a[0] & 0xFFFFFF) + kButton);
        }
        return false;
    }

    // --- a game begun with more than the warlord's own province: the nearest ones first ---

    bool MapMade(M68K &) {
        constexpr int kProvincesWanted[] = {0, 10, 20, 30, kProvinceCount};
        const int choice = GameOn() && !ChoicesLeftOut() ? FeatureValue("start_provinces") : 0;
        if (choice <= 0) {
            return false;
        }
        std::array<std::vector<int>, kProvinceCount> neighbours;
        const uint8_t *word = Program(kNeighbours);
        for (auto &of : neighbours) {
            for (; !(word[0] & 0x80); word += 2) {
                of.push_back((word[0] << 8 | word[1]) / static_cast<int>(kProvinceSize));
            }
            word += 2;
        }
        const auto province = [](int n) { return kProvinces + static_cast<uint32_t>(n) * kProvinceSize; };
        const auto owner = [&](int n) { return province(n) + kOwner; };
        const uint8_t mine = Ram8(kWarlords[Ram8(kPlayersIn) == 2 ? 1 : 0]) & 7;
        int others = 0;
        std::vector<int> land;
        for (int n = 0; n < kProvinceCount; n++) {
            const uint8_t whose = Ram8(owner(n));
            if (whose == mine) {
                land.push_back(n);
            } else if (whose != 0xFF) {
                others++;
            }
        }
        for (size_t at = 0; at < land.size(); at++) {
            for (const int n : neighbours[static_cast<size_t>(land[at])]) {
                const uint8_t whose = Ram8(owner(n));
                if (whose == mine || whose == 0xFF) {
                    continue;
                }
                if (others <= 1 || static_cast<int>(land.size()) >= kProvincesWanted[choice]) { // (one is left to fight for)
                    return false;
                }
                SetRam8(owner(n), mine);
                SetRam16(province(n) + kColour, Ram16(province(land[0]) + kColour));
                land.push_back(n);
                others--;
            }
        }
        return false;
    }

    // --- questions about one thing alone (while there are any it has not asked) ---

    bool CategoryDrawn(M68K &c) {
        const int wanted = GameOn() && !ChoicesLeftOut() ? FeatureValue("category") : 0;
        if (wanted <= 0) {
            return false;
        }
        const uint32_t number = static_cast<uint32_t>(wanted - 1) * 4;
        const uint8_t *place = Program(kCategoriesLeft + number);
        if (Ram16(static_cast<uint32_t>(place[1] << 16 | place[2] << 8 | place[3])) == 0) {
            return false;
        }
        SetRam8(kCategory, static_cast<uint8_t>(number));
        return Go(c, kCategoryKnown);
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x51544F32); // QTO2
        ar.Pod(g_title);
    }
} // namespace

// Free play is the board's own (its switch, C's bit 2: 0 is free play): on for the menu's modes too, which begin with no coin
void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests and the story run unseen.", 0});
    game.features.push_back({"category", "Game", "Questions about",
                             "What a game's questions are about: a little of everything, as the game draws them, or one of its categories alone.", 0,
                             {"Everything", "Television and music", "Anime", "Manga", "Video games", "English", "Science and sums", "The Japanese language",
                              "The hundred poems (Hyakunin Isshu)", "History and geography", "General knowledge and exams", "Hobbies",
                              "Heroes and monsters", "Sports", "Cars and motorbikes", "Films", "Everyday life and fashion",
                              "Three hints, and what they share", "Easy ones"}});
    game.features.push_back({"start_provinces", "Game", "Provinces at the start",
                             "How much of Japan is the warlord's as a game begins: his own province, or as many more, the nearest first.", 0,
                             {"His own", "10 provinces", "20 provinces", "30 provinces", "All but one"}});
    game.features.push_back({"show_answer", "Cheats", "The right answer marked", "The right answer has a colour of its own (the makers' own aid)."});
    game.features.push_back({"any_answer", "Cheats", "Any answer is right", "Whichever answer is chosen, it is the right one."});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry to answer: the clock stands still."});
    game.features.push_back({"one_answer", "Cheats", "One right answer wins", "One right answer is all an enemy takes."});
    game.features.push_back({"infinite_generals", "Cheats", "Infinite generals", "A mistake takes no general."});
    RegisterModes();
    AddHook(kMapMade, "MapMade", MapMade);
    AddHook(kCategoryDrawn, "CategoryDrawn", CategoryDrawn);
    AddHook(kAnswerDrawn, "AnswerDrawn", AnswerDrawn);
    AddHook(kSiegeBegins, "SiegeBegins", SiegeBegins);
    AddHook(0x00CDDC, "RightAnswer1", RightAnswer);
    AddHook(0x00CE34, "RightAnswer2", RightAnswer);
    AddHook(0x00D124, "RightAnswer3", RightAnswer);
    AddHook(0x00E5DE, "RightAnswer4", RightAnswer);
    AddHook(kGeneralLost, "GeneralLost", GeneralLost);
    AddHook(kClockGoes, "ClockGoes", ClockGoes);
    AddHook(0x009982, "Answered", Answered);
    AddHook(0x00B994, "Answered2", Answered);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
