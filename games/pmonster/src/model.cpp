// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puchi Monster: the model viewer (beat/beat.h, model/model.h): the fox and his friends, the rivals, those who look on and what comes out
// of the roulette, each going through any of its animations.
//
// A frame is sixteen bytes: where its tiles are (long), and how many (byte 12). A tile is sixteen: its number, its attributes, how far it is
// across and down from the object's place, how many it is wide and tall less one, and more attributes. The game's animations are
// pairs of bytes: which frame of a table, and for how long (00B0AE). In the viewer the list of objects has the one shown and nothing else.
#include "beat.h"
#include "pmonster.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool PlaceThere(); // modes.cpp

namespace {
    using namespace pmonster;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }

    // --- who there is to show ---

    constexpr uint32_t kFrameSize = 16, kTileSize = 16, kPairSize = 2;

    struct Colours {
        int set; // which of the objects' sets of colours
        uint32_t from;
    };
    struct Animation {
        uint32_t frames;
        uint32_t pairs; // the game's own order and times; 0: the frames as they come
        int count, time; // (time: frames for each where they are as they come; 0: held)
    };
    struct Model {
        const char *name;
        int middle, feet; // how far its middle is right of its place, and its feet below it
        std::vector<Colours> colours;
        std::vector<Animation> animations;
    };
    const Model kModels[] = {
        {"The fox", 0, 32, {{0, 0x2522}},
         {{0x01CD1C, 0x01D1B0, 4, 0}, {0x01CD1C, 0x01D1B8, 4, 0}, {0x01CD1C, 0x01D1C0, 4, 0}, {0x01CD1C, 0x01D1C8, 2, 0},
          {0x01CD1C, 0x01D1CC, 2, 0}, {0x01CD1C, 0x01D1D0, 2, 0}, {0x01CD1C, 0x01D1AC, 2, 0}}},
        {"The fox at the rope", 16, 32, {{0, 0x2522}},
         {{0x01DEF0, 0, 4, 12}, {0x01DEF0, 0x01E2E8, 2, 0}, {0x01DEF0, 0x01E2E0, 2, 0}}},
        {"The fox with the balls", 8, 32, {{0, 0x2522}},
         {{0x01D63A, 0x01D92E, 4, 0}, {0x01D63A, 0x01D936, 2, 0}, {0x01D63A, 0x01D93A, 2, 0}, {0x01D63A, 0x01D93E, 2, 0},
          {0x01D63A, 0x01D92A, 2, 0}}},
        {"The fox, waiting", 8, 32, {{5, 0x2AC2}},
         {{0x027B48, 0x027BE8, 2, 0}}},
        {"The lion", 16, 32, {{1, 0x2542}},
         {{0x01E7B0, 0x01ED04, 4, 0}, {0x01E7B0, 0x01ED0C, 3, 0}, {0x01E7B0, 0x01ED12, 3, 0}, {0x01E7B0, 0x01ED18, 2, 0},
          {0x01E7B0, 0x01ED1C, 2, 0}, {0x01E7B0, 0x01ED20, 2, 0}, {0x01E7B0, 0x01ED00, 2, 0}}},
        {"The ogre", 16, 32, {{1, 0x2582}},
         {{0x01FDDA, 0, 3, 12}, {0x01FDDA, 0x020192, 2, 0}, {0x01FDDA, 0x02018A, 2, 0}}},
        {"The lizard", 8, 32, {{1, 0x2562}},
         {{0x01F454, 0x01F82C, 7, 0}, {0x01F454, 0x01F824, 4, 0}, {0x01F454, 0x01F83C, 7, 0}, {0x01F454, 0x01F84A, 2, 0},
          {0x01F454, 0x01F84E, 2, 0}, {0x01F454, 0x01F852, 2, 0}}},
        {"The monkey who judges", 8, 24, {{4, 0x2622}},
         {{0x020304, 0, 3, 20}, {0x0206D2, 0x020822, 2, 0}, {0x020B60, 0x020CB0, 2, 0}}},
        {"The boy", 8, 48, {{4, 0x2AA2}},
         {{0x02792A, 0x0279BA, 2, 0}}},
        {"The boy and the girl", 8, 64, {{6, 0x31E2}, {7, 0x3202}},
         {{0x0234F0, 0, 1, 0}}},
        {"The race's rival", 8, 50, {{2, 0x3262}, {3, 0x3282}},
         {{0x023276, 0, 1, 0}}},
        {"The tug of war's rival", -8, 68, {{4, 0x32A2}, {5, 0x32C2}},
         {{0x0233BC, 0, 1, 0}}},
        {"The ball toss's rival", 28, 48, {{0, 0x32E2}, {1, 0x3302}},
         {{0x023130, 0, 1, 0}}},
        {"Rabbits", 0, 16, {{5, 0x2902}},
         {{0x021864, 0x021904, 2, 0}, {0x0215AC, 0, 5, 8}, {0x0262C0, 0, 3, 8}}},
        {"Bears", 0, 24, {{5, 0x2902}},
         {{0x022056, 0x022106, 2, 0}, {0x022398, 0x022448, 2, 0}}},
        {"Little foxes", -8, 16, {{5, 0x2902}},
         {{0x022E4C, 0x022EAC, 2, 0}, {0x022E4C, 0x022EB0, 2, 0}}},
        {"The rock turtle", 0, 32, {{18, 0x2702}},
         {{0x02461E, 0x02469E, 4, 0}}},
        {"The hedgehog", -8, 32, {{18, 0x2722}},
         {{0x024802, 0x024862, 2, 0}}},
        {"The cub", 16, 32, {{18, 0x2742}},
         {{0x0249F4, 0, 2, 24}}},
        {"The three little monkeys", 0, 32, {{18, 0x2762}},
         {{0x024BF2, 0, 2, 24}}},
        {"The vulture", 6, 32, {{18, 0x2782}},
         {{0x024DDE, 0x024E6E, 2, 0}}},
        {"The dolphin", -8, 40, {{18, 0x27A2}},
         {{0x024FCE, 0x02506E, 2, 0}}},
        {"The mushroom", 4, 32, {{18, 0x27C2}},
         {{0x0251EC, 0, 3, 24}}},
        {"The little dragon", 0, 32, {{18, 0x27E2}},
         {{0x02541A, 0, 2, 24}}},
        {"The moth", 0, 32, {{18, 0x2802}},
         {{0x025636, 0x0256A6, 2, 0}}},
        {"The hippo", 8, 32, {{18, 0x2822}},
         {{0x025846, 0x0258B6, 4, 0}}},
    };
    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    // A step is where its pair is, or its frame where they are as they come
    uint32_t FirstOf(const Animation &animation) {
        return animation.pairs ? animation.pairs : animation.frames;
    }
    uint32_t SizeOf(const Animation &animation) {
        return animation.pairs ? kPairSize : kFrameSize;
    }
    const Animation *AnimationOf(uint32_t step) {
        for (const Model &model : kModels) {
            for (const Animation &animation : model.animations) {
                const uint32_t first = FirstOf(animation), size = SizeOf(animation);
                if (step >= first && step < first + size * static_cast<uint32_t>(animation.count) && (step - first) % size == 0) {
                    return &animation;
                }
            }
        }
        return nullptr;
    }
    uint32_t FrameOf(uint32_t step) {
        const Animation *animation = AnimationOf(step);
        return animation && animation->pairs ? animation->frames + kFrameSize * Program(step)[0] : step;
    }

    // --- it is drawn ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model's first)
    constexpr int kAcross = 192, kFeet = 192;    // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    bool ObjectDrawn(M68K &c) {
        if (!PlaceThere()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The list is about to be ended, at A6: as the game's own routine (01C3DE) puts an object in
    bool ObjectsDrawn(M68K &c) {
        if (!PlaceThere() || !beat::ModelViewer()) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        for (const Colours &colours : model.colours) {
            for (uint32_t at = 0; at < 32; at += 2) {
                c.Write(kObjectColours + 32 * static_cast<uint32_t>(colours.set) + at, 1, Word(colours.from + at));
            }
        }
        const uint32_t frame = FrameOf(g_shown != 0 ? g_shown : FirstOf(model.animations[0]));
        uint32_t tile = Long(frame);
        for (int left = Program(frame + 12)[0]; left > 0; left--, tile += kTileSize) {
            const uint16_t words[] = {static_cast<uint16_t>(kAcross + kListLeft - model.middle + Word(tile + 4)),
                                      static_cast<uint16_t>(kFeet + kListTop - model.feet + Word(tile + 6)), Word(tile),
                                      static_cast<uint16_t>(Word(tile + 2) | Word(tile + 12))};
            for (const uint16_t word : words) {
                c.Write(c.a[6], 1, word);
                c.a[6] += 2;
            }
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
    d.animations = [](int character, std::vector<std::vector<uint32_t>> &lists) {
        lists.emplace_back();
        for (const Animation &animation : ModelOf(character).animations) {
            lists.back().push_back(FirstOf(animation));
        }
    };
    d.frameTime = [](uint32_t step) {
        const Animation *animation = AnimationOf(step);
        return !animation ? 0 : animation->pairs ? Program(step)[1] : animation->time;
    };
    d.nextFrame = [](uint32_t step) {
        const Animation *animation = AnimationOf(step);
        if (!animation) {
            return 0u;
        }
        const uint32_t next = step + SizeOf(*animation);
        return next < FirstOf(*animation) + SizeOf(*animation) * static_cast<uint32_t>(animation->count) ? next : FirstOf(*animation);
    };
    d.isFrame = [](uint32_t step) { return AnimationOf(step) != nullptr; };
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kAcross;
        y = kFeet;
    };
    d.largeLift = 32;
    d.ready = PlaceThere;
    AddHook(kObjectDrawn, "ObjectDrawn", ObjectDrawn);
    AddHook(kObjectsDrawn, "ObjectsDrawn", ObjectsDrawn);
}

} // namespace cps2recomp
