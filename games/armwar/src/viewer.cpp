// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Armored Warriors: the stage viewer (the toolkit's beat/beat.h). A stage is a part of one of the seven (armwar.h,
// kStage: A5+1D0 the stage, 1D1 its part): the viewer begins a game at it, unseen, and then has the camera.
//
// The camera is a record at FF858A (kCamera): its place across at +14, up and down at +18. Each frame (015F2A, or
// 018D46) the part's own routine moves it (017A4C: after the players, kept between the limits across at +0E and +0A,
// 017872), then the scroll screens' new columns and rows are drawn from where it is (015F42). While viewing, the
// viewer's place is put in between the two (CameraSet), and the limits taken round it: the part's script moves them
// as its waves come and go. How far a part goes is where its limits begin, from a table by stage and part (FBD16, read
// at 003B78: left, top, right, bottom, then where the camera begins). A part whose right limit is 7FFF (it moves by
// itself) or not past its left (it goes up and down) is left to the game's camera.
//
// The game draws a scroll screen's columns and rows one at a time as its camera crosses them, and none on the left in
// a part it never scrolls back in (+25); its camera's height is its own, and can jump. While viewing, the screen is
// drawn whole each frame (015ED0, as a part begins). Some parts' maps end within the picture at the top or bottom,
// under the panels in play: black there.
//
// The players are not pushed along by the camera's edges (017602-017824: they would walk out at the part's end), and
// the part's end (00CE9A, its script's or its last wave's) does not move the game on. They are kept out of harm and
// the clock still; the viewer shows no objects, so nobody is seen. Stage 1's first part (0) is the landing, a scripted
// opening that always goes on to the town: not one of the viewer's.
#include "armwar.h"
#include "beat.h"
#include "hook_calls.h"

namespace cps2recomp {

namespace {
    using namespace armwar;

    constexpr uint32_t kCamera = 0xFF858A, kCameraX = kCamera + 0x14, kNoBack = 0x25, kLeft = 0x0E, kRight = 0x0A;
    constexpr uint32_t kLimits = 0x0FBD16; // (a long for each stage: a long for each part, at its words)

    struct Part {
        const char *name;
        uint8_t stage, part;
    };
    constexpr Part kParts[] = {
        {"Stage 1 (1)", 0, 1}, {"Stage 1 (2)", 0, 2}, {"Stage 2 (1)", 1, 0}, {"Stage 2 (2)", 1, 1},
        {"Stage 2 (3)", 1, 2}, {"Stage 3 (1)", 2, 0}, {"Stage 3 (2)", 2, 1}, {"Stage 3 (3)", 2, 2}, {"Stage 4 (1)", 3, 0},
        {"Stage 4 (2)", 3, 1}, {"Stage 4 (3)", 3, 2}, {"Stage 5 (1)", 4, 0}, {"Stage 5 (2)", 4, 1}, {"Stage 6 (1)", 5, 0},
        {"Stage 6 (2)", 5, 1}, {"Stage 6 (3)", 5, 2}, {"Stage 6 (4)", 5, 3}, {"Stage 7", 6, 0},
    };
    constexpr int kBootFrames = 420;

    int32_t g_x = -1;    // where the viewer has the camera (-1: not viewing, or the game's own camera)
    bool g_viewing = false;
    int32_t g_there = 0; // frames the game has been at the wanted part with the camera still
    uint16_t g_lastX = 0;

    uint16_t Word(uint32_t address) {
        const uint8_t *p = Program(address);
        return static_cast<uint16_t>((p[0] << 8) | p[1]);
    }
    uint32_t Long(uint32_t address) {
        return (static_cast<uint32_t>(Word(address)) << 16) | Word(address + 2);
    }
    // The part's limits across
    void Limits(int n, int &left, int &right) {
        const uint32_t part = Long(Long(kLimits + kParts[n].stage * 4) + kParts[n].part * 4);
        left = Word(part);
        right = Word(part + 4);
    }
    bool OwnCamera(int n) {
        int left, right;
        Limits(n, left, right);
        return right == 0x7FFF || right <= left;
    }

    // 015F2E and 018D4A: the camera's frame, after its part's routine has moved it (017A4C) and before the scroll
    // screens' new columns and rows are drawn from where it is (015F42): put where the viewer has it. A part the game
    // never scrolls back in has +25 set, and its left columns are not drawn (015F7C): while viewing they are.
    bool CameraSet(M68K &c) {
        if (g_x < 0 || !beat::StageViewer() || (c.a[0] & 0xFFFFFF) != kCamera) {
            return false;
        }
        SetRam16(kCameraX, static_cast<uint16_t>(g_x));
        SetRam8(kCamera + kNoBack, 0);
        // (and its limits, which the part's script moves as its waves come and go, round it)
        if (static_cast<int16_t>(Ram16(kCamera + kLeft)) > g_x) {
            SetRam16(kCamera + kLeft, static_cast<uint16_t>(g_x));
        }
        if (static_cast<int16_t>(Ram16(kCamera + kRight)) < g_x) {
            SetRam16(kCamera + kRight, static_cast<uint16_t>(g_x));
        }
        CallKeeping(c, 0x015ED0);
        return false;
    }

    // 017602-017824: each player kept in the picture across (four, +14) and up and down (four, +1C), pushed by the
    // camera's edges. While viewing they are left where they are: pushed along, a player would walk out of the part
    // at its end, and the game would go on to the next.
    bool PlayerKept(M68K &c) {
        if (g_x < 0 || !beat::StageViewer()) {
            return false;
        }
        Return(c);
        return true;
    }

    // 00CE9A: the part is over (its script's end, or its last wave beaten): on to the next part (the game's mode 0E)
    // or stage (10). While viewing the part goes on: some end by themselves, after a while or when the camera gets to
    // their end.
    bool PartOver(M68K &c) {
        if (!g_viewing || !beat::StageViewer()) {
            return false;
        }
        Return(c);
        return true;
    }

    bool ToStage(Machine &machine, int stage, int32_t &frames) {
        const Part &part = kParts[stage];
        if (Ram8(kGameOn) == 0) {
            g_there = 0;
            if (machine.frame > kBootFrames && Ram8(kCredits) == 0 && frames < 3000) {
                SetRam8(kCredits, 1);
            }
            machine.players[0] = (frames & 4) ? kStart : 0;
            return false;
        }
        if ((Ram8(Player(0) + kInPlay) & 1) == 0) {
            machine.players[0] = (frames & 4) ? kPunch1 : 0; // (the mech chosen: the first offered)
            return false;
        }
        machine.players[0] = 0;
        if (Ram8(kStage) != part.stage || Ram8(kStage + 1) != part.part) {
            g_there = 0;
            return false;
        }
        // (there once the part's opening is over: the camera still a while)
        const uint16_t x = Ram16(kCameraX);
        g_there = x == g_lastX ? g_there + 1 : 0;
        g_lastX = x;
        return g_there > 120;
    }

    void View(Machine &, int, int x, int) {
        g_x = x;
        g_viewing = true;
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if ((Ram8(p + kInPlay) & 1) != 0 && static_cast<int16_t>(Ram16(p + kHealth)) > 0) {
                SetRam16(p + kHealth, Ram16(p + kHealthMost));
            }
        }
        SetRam8(kClockFrames, 0);
    }
} // namespace

// The stage and part a game the viewer begins starts at (false: not the viewer's)
bool ViewerPart(uint8_t &stage, uint8_t &part) {
    if (!beat::Viewing()) {
        return false;
    }
    stage = kParts[beat::ViewedStage()].stage;
    part = kParts[beat::ViewedStage()].part;
    return true;
}

void ViewerFrame(Machine &) {
    if (!beat::StageViewer() || beat::Starting()) {
        g_x = -1;
        g_viewing = false;
    }
}

void DescribeViewer(beat::Description &d) {
    for (const Part &part : kParts) {
        d.stages.push_back(part.name);
    }
    d.toStage = ToStage;
    d.stagePath = [](int stage, std::vector<beat::Description::Place> &path) {
        if (!OwnCamera(stage)) {
            int left, right;
            Limits(stage, left, right);
            path = {{left, -1}, {right, -1}};
        }
    };
    d.stageCamera = [](int &x, int &y) {
        x = Ram16(kCameraX);
        y = -1;
    };
    d.view = View;
    d.viewLayers = 0xD; // (not the first scroll screen: the panel)
    AddHook(0x015F2E, "CameraSet", CameraSet);
    AddHook(0x018D4A, "CameraSetToo", CameraSet);
    AddHook(0x00CE9A, "PartOver", PartOver);
    // (each its own line: the build finds the hooks in the sources by their addresses)
    AddHook(0x017602, "PlayerKept", PlayerKept);
    AddHook(0x017650, "PlayerKept", PlayerKept);
    AddHook(0x01769E, "PlayerKept", PlayerKept);
    AddHook(0x0176EC, "PlayerKept", PlayerKept);
    AddHook(0x01773A, "PlayerKept", PlayerKept);
    AddHook(0x017788, "PlayerKept", PlayerKept);
    AddHook(0x0177D6, "PlayerKept", PlayerKept);
    AddHook(0x017824, "PlayerKept", PlayerKept);
}

} // namespace cps2recomp
