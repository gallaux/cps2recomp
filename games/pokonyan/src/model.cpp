// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pokonyan! Balloon: the model viewer (beat/beat.h, model/model.h): the balloon and those in it, the ones who live in the house, and what
// flies or sails by, each going through any of its animations.
//
// The game's animations are steps of four bytes: how far the step's frame is from it (word), a byte, and how many frames it is shown,
// with bit 7 where a word comes after it that says how far the next step is. A frame is its tiles: their count, or one kind or another
// of list (029334). In the viewer the list of objects has the one shown and nothing else.
#include "beat.h"
#include "pokonyan.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace pokonyan;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    int Signed(uint32_t at) {
        return static_cast<int16_t>(Word(at));
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }

    // --- who there is to show ---

    struct Model {
        const char *name;
        int colours;                      // whose set of colours it has: a place's, or the opening's
        int feet;                         // how far its feet are below the place it is drawn from
        std::vector<uint32_t> animations; // where each begins
    };
    const Model kModels[] = {
        {"The balloon", 0, 40, {0x029C66, 0x029C78, 0x029C84, 0x029CC0, 0x029D02}},
        {"The balloon, close by", 0, 24, {0x02B8D0, 0x02B8CA, 0x02B858}},
        {"Pokonyan", 0, 0, {0x02B5BA, 0x02B5CC, 0x02BB26, 0x02AB32}},
        {"Miki", 0, 0, {0x02B6CA, 0x02BBEE, 0x02ABD4}},
        {"The boy with glasses", 0, 0, {0x02AB68}},
        {"The boy with black hair", 0, 0, {0x02AB9E}},
        {"Balloons", 0, 32, {0x02A494, 0x02A4A6, 0x02A4B8, 0x02A4CA, 0x02A4D8, 0x02A4E6}},
        {"Airship", 0, 16, {0x02A84A}},
        {"Aeroplanes", 0, 16, {0x02A854, 0x02A85A}},
        {"Flying saucer", 0, 16, {0x02A864}},
        {"Ships", 3, 16, {0x02C48A, 0x02C494}},
        {"Camels", 2, 16, {0x02BD5C}},
        {"Penguins", 4, 16, {0x02C628}},
    };
    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    constexpr uint32_t kStepSize = 4;
    constexpr uint8_t kLast = 0x80;
    constexpr uint8_t kOne = 0, kSome = 4, kBlock = 8; // the kinds of frame: one object, several, a block of tiles

    bool IsStep(uint32_t step) {
        if (step < 0x029C00 || step >= 0x02D000 || (step & 1) != 0 || Word(step) == 0 || Word(step) > 0x1000 || (Word(step) & 1) != 0) {
            return false;
        }
        const uint32_t frame = step + Word(step);
        const uint8_t count = Program(frame)[0], kind = Program(frame)[1];
        return count > 0 && (kind == kOne || (kind == kSome && Program(frame + 2)[0] <= count && Long(frame + 4) < 0x080000) || kind == kBlock);
    }
    uint32_t NextOf(uint32_t step) {
        return (Program(step + 3)[0] & kLast) ? step + kStepSize + static_cast<uint32_t>(Signed(step + kStepSize)) : step + kStepSize;
    }

    // --- it is drawn ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model's first)
    constexpr int kAcross = 192, kFeet = 176; // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    bool Shown() {
        return beat::Viewing() && Flying();
    }
    bool ObjectDrawn(M68K &c) {
        if (!Shown()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The list is about to be ended, at A4: as the game's own routine (02932C) puts an object in
    bool ObjectsDrawn(M68K &c) {
        if (!Shown() || !beat::ModelViewer()) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        for (uint32_t at = 0; at < kColoursSize; at += 2) {
            c.Write(kObjectColours + at, 1, Word(kColours + kColoursSize * static_cast<uint32_t>(model.colours) + at) | 0xF000);
        }
        const auto put = [&c](int x, int y, uint16_t tile, uint16_t attributes) {
            for (const uint16_t word : {static_cast<uint16_t>(x), static_cast<uint16_t>(y), tile, attributes}) {
                c.Write(c.a[4], 1, word);
                c.a[4] += 2;
            }
        };
        const uint32_t step = g_shown != 0 ? g_shown : model.animations[0];
        const uint32_t frame = step + Word(step);
        int x = kAcross + kListLeft, y = kFeet - model.feet + kListTop;
        switch (Program(frame)[1]) {
        case kOne: put(x + Signed(frame + 4), y - Signed(frame + 6), Word(frame + 8), Word(frame + 2)); break;
        case kSome: {
            uint32_t places = Long(frame + 4), at = frame + 8;
            for (int left = Program(frame + 2)[0], first = 1; left > 0; left--, first = 0, places += 4, at += 4) {
                x += Signed(places);
                y += first ? -Signed(places + 2) : Signed(places + 2);
                put(x, y, Word(at), Word(at + 2));
            }
            break;
        }
        case kBlock: {
            uint32_t at = frame + 12;
            x += Signed(frame + 8);
            y -= Signed(frame + 10);
            for (int row = 0; row < Word(frame + 4); row++) {
                for (int column = 0; column < Word(frame + 2); column++, at += 2) {
                    if (Word(at) != 0xFFFF) {
                        put(x + 16 * column, y + 16 * row, Word(at), Word(frame + 6));
                    }
                }
            }
            break;
        }
        default: break;
        }
        return false;
    }
} // namespace

void ModelState(Archive &ar) {
    ar.Pod(g_shown);
}

void DescribeModel(beat::Description &d) {
    for (const Model &model : kModels) {
        d.characters.push_back(model.name);
    }
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) { lists = {ModelOf(character).animations}; };
    d.frameTime = [](uint32_t step) { return IsStep(step) ? Program(step + 3)[0] & ~kLast : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) && IsStep(NextOf(step)) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kAcross;
        y = kFeet;
    };
    d.largeLift = 32;
    d.ready = Shown;
    AddHook(kObjectDrawn, "ObjectDrawn", ObjectDrawn);
    AddHook(kObjectsDrawn, "ObjectsDrawn", ObjectsDrawn);
}

} // namespace cps2recomp
