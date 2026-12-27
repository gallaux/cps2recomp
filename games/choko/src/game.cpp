// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Janpai Puzzle Choukou: what the game's own sources add to the port (see PROGRESS.md): straight to the title, the cheats, the board's
// settings (board.cpp), the modes (modes.cpp) and the music's names (music.cpp).
#include "choko.h"
#include "state.h"

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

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
    using namespace choko;

    // --- "Straight to the title": the board's tests, the maker's name and the story run unseen ---

    struct Title {
        bool skipping = false, fast = false;
    } g_title;
    constexpr uint32_t kSkipMost = 4000; // frames after which the skipping is given up

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        const bool shown = machine.frame > kBootFrames && (Ram16(kPart) != kPartStory || Ram16(kStep) >= kStepTitle);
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

    // (in a chapter alone: how to play, which comes before the first, shows each of the rules at work and waits for it)
    bool Cheat(const char *name) {
        return GameOn() && Ram16(kPart) == kPartPlay && !ChoicesLeftOut() && FeatureOn(name);
    }
    uint32_t Object(uint32_t address) {
        return 0xFF0000 | (address & 0xFFFF);
    }

    bool SecondGone(M68K &c) {
        if (!Cheat("no_clock")) {
            return false;
        }
        c.pc = kSecondNotGone;
        return true;
    }
    bool HintTaken(M68K &) {
        if (Cheat("infinite_hints")) {
            SetRam16(kHints, static_cast<uint16_t>(Ram16(kHints) + 1)); // (the one about to go)
        }
        return false;
    }
    // (some chapters begin with tiles past the picture's edges: the sides come in as far as that)
    bool AllInPicture() {
        for (const uint32_t side : kSideFirst) {
            int most = 256;
            for (uint32_t at = Ram16(side); at != 0 && most > 0; at = Ram16(Object(at) + kTileNext), most--) {
                const uint32_t tile = Object(at);
                const int middle = static_cast<int16_t>(Ram16(tile + kTileAcross)) + kTileWide / 2;
                if (Ram8(tile + kTileGone) == 0 && Ram8(tile + kTileKind) != kKindFrame && (middle < 0 || middle >= kPictureWide)) {
                    return false;
                }
            }
        }
        return true;
    }
    bool SidesMove(M68K &c) {
        if (!Cheat("sides_stay") || !AllInPicture()) {
            return false;
        }
        Return(c);
        return true;
    }
    bool AnyLeft(M68K &c) {
        if (!Cheat("one_pair") || Ram8(kTilesLeft) >= Ram8(kTilesAtFirst)) {
            return false;
        }
        c.pc = kNoneLeft;
        return true;
    }
    bool FirstChapter(M68K &) {
        if (const int chapter = GameOn() && !ChoicesLeftOut() ? FeatureValue("first_chapter") : 0) {
            const int last = Ram8(kTraining) == 0 ? kChapters : Ram8(kSetGalMode) != 0 ? kTrainingChapters : kTrainingChaptersNoGal;
            SetRam8(kChapter, static_cast<uint8_t>(std::min(chapter, last) - 1)); // (it is about to become the next one)
        }
        return false;
    }

    // "Any pair goes": two tiles alike that no line joins are said to be joined, straight from one to the other
    bool JoinKnown(M68K &c) {
        if (Cheat("any_pair")) {
            SetRam8(Object(c.a[6]) + kJoins, 1);
        }
        return false;
    }
    bool ChosenKnown(M68K &c) {
        const uint32_t pointer = Object(c.a[6]), second = Object(c.a[2]);
        if (Ram8(pointer + kJoins) == 0 && Cheat("any_pair")) {
            SetRam8(pointer + kJoins, 1);
            SetRam8(pointer + kCorners, 0);
            SetRam16(pointer + kCorner, Ram16(second + kTileColumn));
            SetRam16(pointer + kCorner + 2, Ram16(second + kTileRow));
        }
        return false;
    }

    // The tiles that can go now, by the game's own list
    std::vector<uint32_t> TilesToGo() {
        std::vector<uint32_t> tiles;
        for (int n = 0; n < std::min<int>(Ram16(kCanGo), kCanGoMost); n++) {
            const uint32_t tile = Object(Ram16(kCanGoList + 2 * static_cast<uint32_t>(n)));
            if (tile != 0xFF0000 && Ram8(tile + kTileGone) == 0) {
                tiles.push_back(tile);
            }
        }
        return tiles;
    }

    // "The tiles that can go": each with an outline, of the same colour as its like
    void MarkTiles() {
        std::vector<HudBox> boxes;
        if (Playing() && Cheat("show_pairs")) {
            constexpr uint8_t kColours[][3] = {{255, 64, 64}, {64, 255, 64}, {80, 144, 255}, {255, 240, 64}, {255, 64, 255}, {64, 255, 255}, {255, 144, 32}};
            for (const uint32_t tile : TilesToGo()) {
                const auto &colour = kColours[Ram8(tile + kTileKind) % std::size(kColours)];
                boxes.push_back({static_cast<int16_t>(Ram16(tile + kTileAcross)), static_cast<int16_t>(Ram16(tile + kTileDown)) + kTilesUnder, kTileWide,
                                 kTileTall, colour[0], colour[1], colour[2], 40});
            }
        }
        SetBoxes(std::move(boxes));
    }

    // "The pointer finds the tiles": left alone, it goes to a tile that can go, then to one like it (each in turn, if there are more)
    void MovePointer(const Machine &machine) {
        constexpr uint16_t kStick = 0x000F;
        constexpr uint32_t kFramesEach = 24, kFramesWaited = 256;
        if (!Playing() || Ram16(kPointer + kPointerDoes) != kPointerMoves || (machine.players[0] & kStick) != 0 || !Cheat("find_tiles")) {
            return;
        }
        const auto alike = [](uint32_t a, uint32_t b) { return a != b && Ram8(a + kTileKind) == Ram8(b + kTileKind); };
        const std::vector<uint32_t> all = TilesToGo();
        std::vector<uint32_t> tiles;
        if (Ram16(kPointer + kChosen) != 0) {
            const uint32_t first = Object(Ram16(kPointer + kChosenFirst));
            std::copy_if(all.begin(), all.end(), std::back_inserter(tiles), [&](uint32_t tile) { return alike(tile, first); });
            if (tiles.empty() && machine.frame % kFramesWaited == 0) { // (let go of, as 0F7E42 does for the second button)
                SetRam16(kPointer + kChosen, 0);
                SetRam16(kPointer + kChosenFirst, 0);
                SetRam8(kPointer + kChosenLate, 0);
                SetRam8(first + kTileChosen, 0);
            }
        } else {
            std::copy_if(all.begin(), all.end(), std::back_inserter(tiles), [&](uint32_t tile) {
                return std::any_of(all.begin(), all.end(), [&](uint32_t other) { return alike(tile, other); });
            });
        }
        // (none now: out of the way, for the tiles that change do not under the pointer)
        int across = kPictureWide / 2, down = kPointerLowest;
        if (!tiles.empty()) {
            const uint32_t tile = tiles[machine.frame / kFramesEach % tiles.size()];
            across = static_cast<int16_t>(Ram16(tile + kTileAcross)) + kTileWide / 2;
            down = static_cast<int16_t>(Ram16(tile + kTileDown)) + kTileTall / 2;
        }
        SetRam16(kPointer + kTileAcross, static_cast<uint16_t>(across));
        SetRam16(kPointer + kTileDown, static_cast<uint16_t>(down));
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        TitleFrame(machine);
        MovePointer(machine);
        MarkTiles();
    }

    void State(Archive &ar) {
        ModesState(ar);
        BoardState(ar);
        ar.Mark(0x43484F4B); // CHOK
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    game.pages.push_back({"Cheats", "", "For the player, in a game: none of them is on unless chosen here, and score attack leaves them out."});
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets: the board's tests, the maker's name and the story run unseen.",
                             0});
    game.features.push_back({"first_chapter", "Game", "First chapter", "The chapter a game begins at (the training has fewer: its last one, then).", 0,
                             {"As the game has it", "1", "2", "3", "4", "5", "6", "7", "8, the last"}});
    game.features.push_back({"no_clock", "Cheats", "No clock", "There is no hurry: the clock of a chapter stands still."});
    game.features.push_back({"infinite_hints", "Cheats", "Infinite help", "The help at the picture's foot never runs out."});
    game.features.push_back({"show_pairs", "Cheats", "The tiles that can go", "Every tile that can be taken now has an outline, of its like's colour."});
    game.features.push_back({"find_tiles", "Cheats", "The pointer finds the tiles", "Left alone, the pointer goes to a tile that can be taken, then to its like."});
    game.features.push_back({"any_pair", "Cheats", "Any pair goes", "Two tiles alike go wherever they lie, with no line to join them."});
    game.features.push_back({"sides_stay", "Cheats", "The sides stay apart", "The two halves of the tiles come no nearer one another, once they are all in the picture."});
    game.features.push_back({"one_pair", "Cheats", "One pair is enough", "A chapter is over at the first pair taken."});
    RegisterBoard();
    RegisterModes();
    AddHook(kSecondGone, "SecondGone", SecondGone);
    AddHook(kHintUndone, "HintUndone", HintTaken);
    AddHook(kHintShown, "HintShown", HintTaken);
    AddHook(kHintTaken, "HintTaken", HintTaken);
    AddHook(kSidesMove, "SidesMove", SidesMove);
    AddHook(kAnyLeft, "AnyLeft", AnyLeft);
    AddHook(kFirstChapter, "FirstChapter", FirstChapter);
    AddHook(kFirstChapterTaught, "FirstChapterTaught", FirstChapter);
    AddHook(kJoinKnown, "JoinKnown", JoinKnown);
    AddHook(kChosenKnown, "ChosenKnown", ChosenKnown);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
