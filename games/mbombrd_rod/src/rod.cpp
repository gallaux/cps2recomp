// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: what this game adds to Muscle Bomber Duo's program (Slam Masters' sources,
// games/slammast/src): Ring of Destruction's pictures in place of Duo's (docs/plans/DUO-RING.md). Ring of Destruction's
// set is the game's extra set (game.cfg's extra_set), loaded beside Duo's; its tiles are drawn for the entries
// Video::extraTiles names.
//
// Here, each frame (the rest in the files these call):
// - Before the frame is drawn (Frame): the colours of a wrestler chosen more than once (src/copies.cpp), the match's
//   colours after a skipped entrance (src/stages.cpp), the new wrestlers' bodies and moves (src/roster.cpp), the
//   player select's, the versus screen's and the panel's tiles (src/select.cpp, src/versus.cpp, src/faces.cpp), the
//   belt's and the result's art taken away (src/versus.cpp), the ratings' marks (src/ratings.cpp), the captions' and
//   the result's words (src/ending.cpp).
// - The object list the board takes (ObjectsTaken): Duo's wrestlers on Ring of Destruction's ring (src/stages.cpp), a
//   new wrestler's own frames (src/swap.cpp), the select's, the versus screen's, the belt's and the result's portraits,
//   a new wrestler's icon on the ratings.
// - The palette the board takes (PaletteTaken): each wrestler's colours Ring of Destruction's for him (both games number
//   the ten wrestlers they share alike and draw them with the same tiles: with its colours they are its wrestlers), the
//   panel's faces' colours, the select's and the versus screen's; black while a skipped entrance's steps run.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    // (Video::extraTiles: made again each time the board takes the list, and kept in a save state, as the list it marks)
    uint32_t g_extraTiles[kEntries] = {};

    // The board has taken the list
    void ObjectsTaken(uint16_t *list, int &last) {
        std::fill(std::begin(g_extraTiles), std::end(g_extraTiles), 0u); // (each below marks only its own entries)
        OnTheRing(list, last); // (Duo's wrestlers on Ring of Destruction's ring: src/stages.cpp)
        SwapFrames(list, last, g_extraTiles); // (a new wrestler's own frames: src/swap.cpp)
        ContinueFrames(list, last, g_extraTiles);
        SelectObjects(list, last, g_extraTiles); // (Ring of Destruction's player select: src/select.cpp)
        VersusObjects(list, last, g_extraTiles); // (... and its versus portraits: src/versus.cpp)
        BeltObjects(list, last, g_extraTiles); // (... and on the belt after the fifth match)
        LoserObjects(list, last, g_extraTiles); // (... and the result's beaten)
        RatingsObjects(list, last, g_extraTiles); // (a new wrestler's icon on the ratings: src/ratings.cpp)
    }

    // The board takes the palette: each wrestler's palette made Ring of Destruction's colours for him, the brightness
    // (the top four bits, which Duo fades by) kept Duo's. A wrestler on the screen twice or more has the second colours
    // the second time.
    const RomSet *g_rod = nullptr;
    void PaletteTaken(native_video::PaletteUpload &upload) {
        if (InEntrance()) { // (Duo's entrance skipped: the few frames it still takes black, src/stages.cpp)
            for (int page = 0; page < native_video::kPages; page++) {
                if (upload.pages & (1u << page)) {
                    std::fill(std::begin(upload.colours[page]), std::end(upload.colours[page]), uint16_t{0});
                }
            }
            return;
        }
        if (!g_rod) {
            return;
        }
        SelectColours(upload, g_rod->program); // (Ring of Destruction's player select: src/select.cpp)
        VersusColours(upload);
        RatingsColours(upload);
        // Each slot's wrestler, by Ring of Destruction's numbers (a new wrestler his own: src/roster.cpp), for his copy's
        // colours when he is chosen more than once (src/copies.cpp)
        int whose[kSlots];
        for (int n = 0; n < kSlots; n++) {
            whose[n] = RodWrestler(n);
            if (whose[n] >= kRodWrestlers) {
                whose[n] = -1;
            }
        }
        // The panel's faces, Ring of Destruction's portraits: their colours in each slot's colour set of scroll screen 1's,
        // 10 + n (src/faces.cpp)
        if (upload.pages & 2) {
            for (int n = 0; n < kSlots; n++) {
                int set = 0;
                bool grey = false;
                if (!FaceShown(n, set, grey)) {
                    continue;
                }
                const int copy = CopyOf(whose, n);
                if (copy == 1) {
                    set += 0x20; // (Ring of Destruction's player 2's)
                }
                const uint32_t from = RodScrollColours() + static_cast<uint32_t>(set * 32);
                if (from + 32 > g_rod->program.size()) {
                    continue;
                }
                uint16_t *colours = &upload.colours[1][(0x10 + n) * 16];
                for (int c = 0; c < 15; c++) {
                    uint16_t rod = static_cast<uint16_t>(g_rod->program[from + c * 2] << 8 | g_rod->program[from + c * 2 + 1]);
                    TurnColours(&rod, 1, whose[n], copy);
                    if (grey) { // (a pinned wrestler's: each colour's brightness in all three)
                        const unsigned level = (((rod >> 8) & 0xF) * 3 + ((rod >> 4) & 0xF) * 6 + (rod & 0xF)) / 10;
                        rod = static_cast<uint16_t>(level << 8 | level << 4 | level);
                    }
                    colours[c] = static_cast<uint16_t>((colours[c] & 0xF000) | (rod & 0x0FFF));
                }
            }
        }
        // The wrestlers' own: palette n, while he is drawn (in play, or pinned or beaten in a match: WrestlerDrawn; else
        // palette n is the screen's), and on the continue screen (the main task's step 18), which draws the beaten
        // wrestler with it, out of play
        // (not on the screens of portraits, though a wrestler can be in play there: the select (6, after the attract's
        // demo fight), the versus screen (7), the match's result (17: the winners), the belt (20); their portraits have
        // colour sets 1-16, which a wrestler's own colours (sets 0-3) had partly covered)
        const uint16_t step = Ram16(kStepAt);
        if (!(upload.pages & 1) || step == 6 || step == 7 || step == kStepResult || step == 20) {
            return;
        }
        const bool continuing = step == kStepContinue;
        for (int n = 0; n < kSlots; n++) {
            const uint32_t record = kRecord + n * kRecordSize;
            if ((!WrestlerDrawn(n) && !continuing) || whose[n] < 0) {
                continue;
            }
            const uint16_t *own = CopyColours(whose[n], CopyOf(whose, n));
            if (!own) {
                continue;
            }
            uint16_t *colours = &upload.colours[0][n * 16];
            for (int c = 0; c < 15; c++) { // (pen 15 is not drawn)
                colours[c] = static_cast<uint16_t>((colours[c] & 0xF000) | (own[c] & 0x0FFF));
            }
            // (and a new wrestler's template's pieces, src/swap.cpp: the template's colours, at the slot's brightness)
            if (NewWrestlerIn(n) >= 0) {
                const int templ = Ram8(record + 3);
                if (const uint16_t *its = CopyColours(templ, 0)) {
                    uint16_t *spare = &upload.colours[0][kTemplateColours[n] * 16];
                    for (int c = 0; c < 15; c++) {
                        spare[c] = static_cast<uint16_t>((colours[c] & 0xF000) | (its[c] & 0x0FFF));
                    }
                }
            }
        }
    }

    void (*g_gameState)(Archive &) = nullptr;
    void State(Archive &ar) {
        if (g_gameState) {
            g_gameState(ar);
        }
        ar.Mark(0x524F4421); // ROD!
        ar.Pod(g_extraTiles);
    }

    void (*g_gameFrame)(Machine &) = nullptr;
    void Frame(Machine &machine) {
        if (g_gameFrame) {
            g_gameFrame(machine);
        }
        machine.video.objectsTaken = ObjectsTaken;
        machine.video.extraTiles = g_extraTiles;
        g_rod = machine.ExtraSet();
        if (g_rod) {
            PrepareCopies(machine, g_rod->program);
        }
        EntranceColours(machine);
        RosterFrame(machine);
        PutSelect(machine);
        PutVersus(machine);
        PutFaces(machine);
        PutBelt(machine);
        PutLosers(machine);
        RatingsFrame(machine);
        PutCaptions(machine); // (a new wrestler's name and lines in the captions and on the result: src/ending.cpp)
        machine.video.paletteTaken = machine.nativeVideo.paletteTaken = PaletteTaken;
    }
} // namespace

void RegisterOwnSources() {
    Game &g = TheGame();
    // (Duo's music: its sound program's table of songs, as Cadillacs and Dinosaurs' (the same QSound driver): at 8006,
    // four bytes a song, 1F8 of them (the word at 8000); a song whose data starts with a 0 is music: 16, 1B, 20-3F)
    g.songTable = 0x8006;
    g.songCount = 0x1F8;
    g_gameFrame = g.frame;
    g.frame = Frame;
    g_gameState = g.state;
    g.state = State;
    RegisterStages(); // (last: it goes around the frame and the state)
}

} // namespace cps2recomp::slammast::family
