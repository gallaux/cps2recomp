// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Ganbare! Marine Kun: the model viewer (beat/beat.h, model/model.h): Marine Kun and what goes by on the sea, each going through any of
// its animations.
//
// The game's animations are steps: which frame (long), how many frames of the game it is shown (byte) and a byte with bit 15 of the two
// where a long comes after it that says which step is next (008D82); Marine Kun's have a place of their own before the frame, across and
// up (two words, 008D54). A frame is a count of tiles, 0 for one tile and 4 for several, and the tiles. In the viewer the list of
// objects has the one shown and nothing else.
#include "beat.h"
#include "ganbare.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace ganbare;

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
        int middle, feet; // how far its middle is right of its place, and its feet below it
        std::vector<uint32_t> animations; // where each begins
    };
    const Model kModels[] = {
        {"Marine Kun", 0, 24, {0x01F0B4, 0x01F0CC, 0x01F0E4, 0x01F110, 0x01F1A0, 0x01F1CC, 0x01F26E, 0x01F286, 0x01F2A8}},
        {"The ship worth 2", 0, 0, {0x01F9E6, 0x01F9DC, 0x01F9FC, 0x01FA0C, 0x01FA1C, 0x01FA32}},
        {"The ship worth 3", 0, 0, {0x01FF7A, 0x01FF70, 0x01FF9C, 0x01FFB2, 0x01FFC2}},
        {"The ship worth 4", 0, 0, {0x02053A, 0x02052A, 0x02057A, 0x020590, 0x0205A6}},
        {"The ship worth 6", 0, 0, {0x020AFE, 0x020AEE, 0x020B1A, 0x020B30, 0x020B46}},
        {"The ship worth 8", 0, 0, {0x0210AA, 0x0210A0, 0x0210C6, 0x0210D6, 0x0210EC}},
        {"The fish worth 10", 0, 0, {0x02199A, 0x0219AA, 0x0218C6, 0x021930}},
        {"The ship worth 20", 0, 0, {0x021FBA, 0x021FAA, 0x021FD0, 0x021FE6}},
        {"The great crocodile", 40, 0, {0x02BE0E, 0x02BE2A, 0x02BE5E, 0x02BE86, 0x02BEA2, 0x02BED6}},
    };
    const Model &ModelOf(int model) {
        return kModels[std::clamp(model, 0, static_cast<int>(std::size(kModels)) - 1)];
    }
    // Where a step's frame is said: Marine Kun's steps are all before the others'
    constexpr uint32_t kPlacedFrom = 0x01F0B4, kPlacedTo = 0x01F2CA;
    uint32_t FrameAt(uint32_t step) {
        return step >= kPlacedFrom && step < kPlacedTo ? step + 4 : step;
    }

    constexpr uint16_t kLast = 0x8000;
    constexpr uint16_t kOne = 0, kSome = 4; // the kinds of frame

    bool IsStep(uint32_t step) {
        if (step < kPlacedFrom || step >= 0x030000 || (step & 1) != 0) {
            return false;
        }
        const uint32_t frame = Long(FrameAt(step));
        if (frame < 0x03E000 || frame >= 0x040800 || (frame & 1) != 0) {
            return false;
        }
        return Word(frame) > 0 && Word(frame) < 64 && (Word(frame + 2) == kOne || Word(frame + 2) == kSome);
    }
    uint32_t NextOf(uint32_t step) {
        const uint32_t time = FrameAt(step) + 4;
        return (Word(time) & kLast) ? Long(time + 2) : time + 2;
    }

    // --- it is drawn ---

    uint32_t g_shown = 0; // the step the viewer shows (0: the model's first)
    constexpr int kAcross = 192, kFeet = 176;    // where it stands in the picture
    constexpr int kListLeft = 64, kListTop = 16; // (the list's places are from here)

    bool ObjectDrawn(M68K &c) {
        if (!beat::Viewing() || !GameOn()) {
            return false;
        }
        Return(c);
        return true;
    }
    // A frame is put in the list, at A4, as the game's own routine (01DFCC) does it
    void PutFrame(M68K &c, uint32_t frame, int x, int y) {
        const auto put = [&c](int across, int down, uint16_t tile, uint16_t attributes) {
            for (const uint16_t word : {static_cast<uint16_t>(across), static_cast<uint16_t>(down), tile, attributes}) {
                c.Write(c.a[4], 1, word);
                c.a[4] += 2;
            }
        };
        if (Word(frame + 2) == kOne) {
            const uint32_t place = Long(frame + 6);
            put(x + Signed(place), y + Signed(place + 2), Word(frame + 10), Word(frame + 4));
            return;
        }
        uint32_t place = Long(frame + 6), tile = frame + 10;
        for (int left = Word(frame + 4); left > 0; left--, place += 4, tile += 4) {
            x += Signed(place);
            y += Signed(place + 2);
            put(x, y, Word(tile), Word(tile + 2));
        }
    }
    // The great crocodile is two objects, its front and its rear: where the steps of each begin, and how far the rear is from the front
    constexpr uint32_t kFront = 0x02BE0E, kRear = 0x02BE86, kRearEnds = 0x02BEFE;
    constexpr int kRearRight = 96;

    // The list is about to be ended
    bool ObjectsDrawn(M68K &c) {
        if (!beat::ModelViewer() || !GameOn()) {
            return false;
        }
        const Model &model = ModelOf(beat::ViewedCharacter());
        const uint32_t step = g_shown != 0 ? g_shown : model.animations[0];
        int x = kAcross + kListLeft - model.middle, y = kFeet + kListTop - model.feet;
        if (FrameAt(step) != step) {
            x += Signed(step);
            y -= Signed(step + 2);
        }
        const bool front = step >= kFront && step < kRear, rear = step >= kRear && step < kRearEnds;
        PutFrame(c, Long(FrameAt(step)), rear ? x + kRearRight : x, y);
        if (front || rear) {
            PutFrame(c, Long(front ? kRear : kFront), front ? x + kRearRight : x, y);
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
    d.frameTime = [](uint32_t step) { return IsStep(step) ? (Word(FrameAt(step) + 4) & ~kLast) >> 8 : 0; };
    d.nextFrame = [](uint32_t step) { return IsStep(step) && IsStep(NextOf(step)) ? NextOf(step) : 0; };
    d.isFrame = IsStep;
    d.showFrame = [](uint32_t step) { g_shown = step; };
    d.characterObject = [](uint32_t, uint16_t) { return true; }; // (nothing else is drawn)
    d.standing = [](int &x, int &y) {
        x = kAcross;
        y = kFeet;
    };
    d.largeLift = 24;
    d.ready = GameOn;
    AddHook(kObjectDrawn, "ObjectDrawn", ObjectDrawn);
    AddHook(kObjectsDrawn, "ObjectsDrawn", ObjectsDrawn);
}

} // namespace cps2recomp
