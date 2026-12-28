// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magical Pumpkin: the model viewer (beat/beat.h, model/model.h): the three friends, their car, the dragon and those met on the way, each
// going through any of its animations.
//
// The game's animations are tables of steps of sixteen bytes (00D348): where the step's tiles are, two lists of boxes, and how many of
// each; how many steps a table has and how long each is shown are in the code of whoever goes through it. A tile is sixteen bytes too:
// its number, its colours, its place, its size, and which way round. In the viewer the list of objects has the one shown and nothing else.
#include "beat.h"
#include "mpumpkin.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool PlaceThere(); // modes.cpp

namespace {
    using namespace mpumpkin;

    uint16_t Word(uint32_t at) {
        const uint8_t *p = Program(at);
        return static_cast<uint16_t>(p[0] << 8 | p[1]);
    }
    uint32_t Long(uint32_t at) {
        return static_cast<uint32_t>(Word(at)) << 16 | Word(at + 2);
    }

    // --- who there is to show ---

    struct Colours {
        int set;       // the board's
        uint32_t from; // in the ROM
    };
    struct Animation {
        uint32_t steps;
        int count, time; // (frames for each; 0: held)
    };
    struct Model {
        const char *name;
        int middle, feet; // how far its middle is right of its place, and its feet below it
        std::vector<Colours> colours;
        std::vector<Animation> animations;
    };
    const Model kModels[] = {
        {"Hello Kitty", 0, 40, {{1, 0x1FC8}, {8, 0x1FC8}},
         {{0x02C66C, 2, 16}, {0x02C4EC, 1, 0}, {0x02C58C, 2, 16}, {0x02C78C, 2, 16}, {0x0236F6, 2, 16}, {0x028722, 2, 8}, {0x028674, 1, 0},
          {0x028A28, 4, 8}, {0x02CFB0, 2, 8}, {0x037082, 2, 8}}},
        {"Keroppi", 0, 40, {{2, 0x1EC8}, {17, 0x1EA8}},
         {{0x020A90, 4, 4}, {0x020BD6, 2, 8}, {0x020C90, 2, 8}, {0x02403E, 2, 16}, {0x02C9D6, 2, 8}, {0x02CAF6, 2, 12}, {0x028F38, 2, 8},
          {0x028E8A, 1, 0}, {0x02922E, 5, 8}}},
        {"Badtz-Maru", 0, 40, {{3, 0x2468}},
         {{0x020106, 4, 4}, {0x020278, 3, 8}, {0x0203A4, 2, 16}, {0x02395C, 2, 16}, {0x023B16, 2, 16}, {0x02CC70, 2, 16}, {0x02CDB0, 2, 16},
          {0x0295D4, 2, 8}, {0x029526, 1, 0}, {0x0298BA, 4, 8}}},
        {"The pumpkin car", 0, 56, {{0, 0x4B48}, {11, 0x2308}},
         {{0x01C3E6, 2, 8}, {0x01C486, 8, 8}}},
        {"The pumpkin car from above", 0, 40, {{0, 0x1828}},
         {{0x01CB92, 2, 8}}},
        {"The dragon", 0, 64, {{26, 0x4268}},
         {{0x0218FE, 2, 16}, {0x021C00, 2, 16}, {0x021D84, 2, 16}}},
        {"The dragon, close by", 0, 88, {{26, 0x1BC8}},
         {{0x0375A6, 2, 16}, {0x037696, 2, 16}}},
        {"Fairies", -4, 24, {{8, 0x19C8}, {9, 0x2588}},
         {{0x020F28, 2, 8}, {0x0210A4, 2, 8}, {0x021376, 2, 8}, {0x0214F2, 2, 8}}},
        {"The king", 0, 32, {{5, 0x19E8}},
         {{0x0241BC, 2, 16}}},
        {"The floats", 0, 56, {{16, 0x16C8}, {17, 0x1788}, {18, 0x17E8}, {19, 0x1768}, {20, 0x17A8}, {21, 0x1728}, {22, 0x17C8}, {23, 0x1748}},
         {{0x0250A0, 2, 8}, {0x0252A8, 2, 16}, {0x0254B0, 2, 12}, {0x0256B8, 2, 16}}},
        {"Ghosts", 5, 16, {{18, 0x1D88}},
         {{0x0266A2, 2, 8}, {0x026978, 2, 8}, {0x037A60, 2, 12}, {0x037DA6, 2, 12}}},
        {"Bat, spider, bee and turtle", 0, 32, {{16, 0x1CA8}, {17, 0x1CC8}, {19, 0x1D68}},
         {{0x025C66, 2, 8}, {0x0260E4, 4, 8}, {0x026302, 4, 8}, {0x027CAE, 4, 8}}},
        {"People of the village", 0, 48, {{20, 0x2508}, {22, 0x25A8}, {23, 0x2628}, {17, 0x25C8}, {9, 0x2408}},
         {{0x02EA6E, 2, 24}, {0x02EBDE, 2, 24}, {0x02E54E, 6, 16}, {0x02F33A, 2, 20}, {0x03A9D0, 2, 16}}},
        {"Animals of the village", 0, 20, {{16, 0x24E8}, {18, 0x2568}, {22, 0x2288}, {23, 0x24E8}},
         {{0x02F48E, 2, 18}, {0x02F5D4, 2, 18}, {0x02F6F2, 2, 32}, {0x02F826, 2, 18}, {0x02F944, 4, 18}, {0x02FA92, 2, 24}, {0x0321B8, 2, 22}}},
        {"Toys", 0, 32, {{8, 0x2808}, {28, 0x18A8}},
         {{0x038D34, 2, 8}, {0x0390FC, 4, 8}, {0x0392FC, 2, 24}, {0x039450, 3, 16}, {0x039570, 2, 16}, {0x03966A, 2, 16}}},
        {"Bears and dogs of the toy town", 0, 32, {{16, 0x2668}, {17, 0x2688}, {18, 0x26E8}, {19, 0x26A8}},
         {{0x032EA6, 2, 32}, {0x032C7C, 2, 24}, {0x032D5E, 2, 16}, {0x03333C, 4, 18}, {0x0335C4, 3, 8}, {0x033996, 2, 24}, {0x033BA0, 2, 32}}},
        {"The magic pumpkin", 0, 40, {{10, 0x2068}},
         {{0x03B16C, 8, 4}}},
    };
    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }

    constexpr uint32_t kStepSize = 16, kTileSize = 16;

    const Animation *AnimationOf(uint32_t step) {
        for (const Model &model : kModels) {
            for (const Animation &animation : model.animations) {
                if (step >= animation.steps && step < animation.steps + kStepSize * static_cast<uint32_t>(animation.count) &&
                    (step - animation.steps) % kStepSize == 0) {
                    return &animation;
                }
            }
        }
        return nullptr;
    }

    // --- it is drawn ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model's first)
    constexpr int kAcross = 192, kFeet = 176;    // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    bool ObjectDrawn(M68K &c) {
        if (!PlaceThere()) {
            return false;
        }
        Return(c);
        return true;
    }
    // The list is about to be ended, at A6: as the game's own routine (01B256) puts an object in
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
        const uint32_t step = g_shown != 0 ? g_shown : model.animations[0].steps;
        uint32_t tile = Long(step);
        for (int left = Program(step + 12)[0]; left > 0; left--, tile += kTileSize) {
            const uint16_t words[] = {static_cast<uint16_t>(kAcross + kListLeft - model.middle + Word(tile + 4)),
                                      static_cast<uint16_t>(kFeet + kListTop - model.feet + Word(tile + 6)), Word(tile),
                                      static_cast<uint16_t>(Word(tile + 2) | Word(tile + 12))};
            for (const uint16_t word : words) {
                c.Write(c.a[6], 1, word);
                c.a[6] += 2;
            }
            SetRam16(kObjectCount, static_cast<uint16_t>(Ram16(kObjectCount) + 1));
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
            lists.back().push_back(animation.steps);
        }
    };
    d.frameTime = [](uint32_t step) {
        const Animation *animation = AnimationOf(step);
        return animation ? animation->time : 0;
    };
    d.nextFrame = [](uint32_t step) {
        const Animation *animation = AnimationOf(step);
        if (!animation) {
            return 0u;
        }
        const uint32_t next = step + kStepSize;
        return next < animation->steps + kStepSize * static_cast<uint32_t>(animation->count) ? next : animation->steps;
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
