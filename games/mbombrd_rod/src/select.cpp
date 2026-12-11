// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's player select: Ring of Destruction's (docs/plans/DUO-RING.md), its grid of all
// fourteen wrestlers, seven by two, and its portraits, over Duo's own select, whose working is kept.
//
// Duo's select (the main task's step 6; its work area FF9FB8): a row of ten icons, each slot's cursor (+04, the icon:
// kDuoWrestler gives the wrestler; +08 the same in another numbering, kDuoTable), the slots still choosing (+0C, bit
// slot + 1) and the slots whose player still chooses his partner (+0E, the same bits: the partner's slot is the other of
// his team, slot ^ 1, whose cursor he moves). Each slot's portrait in a corner of scroll screen 2 (slots 0 and 1 on the
// left, top and bottom; 2 and 3 on the right), its name in scroll screen 1's text, the icons scroll screen 1's tiles;
// each player's cursor a box of objects (colour set slot + 1) and a label (11 + slot, 15 their shading).
//
// Here:
// - The grid's cell each slot's cursor is on is this game's own (kCell, in RAM Duo never uses): moved by its player's
//   stick (left, right, up, down), and Duo's cursor set from it each frame to the wrestler there, or a new wrestler's
//   template (roster.h), whose note (src/roster.cpp's) is set with it. Duo picks with its own code, from its cursor.
// - Drawn: Duo's icons, names and portraits taken off (scroll screens 1 and 2: put back as Duo writes them, as the
//   panel's faces are, src/faces.cpp); the grid on scroll screen 1 (Ring of Destruction's panel portraits, its colours);
//   each slot's Ring of Destruction portrait (its top 64 lines: src/select.inc, tools/select.py) and name in its font, as
//   objects from its tiles; Duo's cursor boxes and labels moved from Duo's icon to the cell.
// All from the game's RAM and registers: save states, rollback and replays have it as it was.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "roster.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace cps2recomp::slammast::family {

namespace {
    struct SelectPiece {
        int16_t x, y;
        uint32_t tile;
        uint16_t attr;
    };
    struct SelectPortrait {
        uint16_t first, count;
    };
#include "select.inc"

    constexpr uint16_t kStepTitle = 0;
    constexpr uint32_t kCursor = 0xFF9FBC, kCursorToo = 0xFF9FC0, kChoosing = 0xFF9FC4, kPartner = 0xFF9FC6;
    constexpr uint32_t kButtons = 0xFF8D48; // player n's held (+2n) and the frame before's (+2n + 1)
    constexpr uint8_t kRight = 1, kLeft = 2, kDown = 4, kUp = 8;
    constexpr uint32_t kPlayersIn = 0xFFA008; // bit n + 1: player n plays
    constexpr int kColumns = 7, kRows = 2;

    // This game's own: each slot's cell (column, row * 16), whether its cursor was moved the frame before, the step then
    constexpr uint32_t kCell = 0xFF7F10, kDriven = 0xFF7F14, kStepBefore = 0xFF7F18;
    constexpr uint32_t kNote = 0xFF7F00; // (src/roster.cpp's: a slot's wrestler is the new one of his template)

    // Duo's icons: the wrestler of each (+04; the other numbering, +08: duo.h's kDuoTable)
    constexpr uint8_t kDuoWrestler[10] = {0, 1, 7, 2, 3, 4, 5, 6, 8, 9};
    // Ring of Destruction's grid: who is in each cell (Biff 0 ... Ortega 13), as its own select has them
    constexpr uint8_t kGrid[kRows][kColumns] = {{0, 2, 4, 6, 11, 10, 8}, {1, 3, 5, 7, 13, 12, 9}};

    // Where things go on the screen (pixels)
    constexpr int kGridX = 80, kGridY = 160, kCellSize = 32;
    constexpr int kDuoIconX = 32, kDuoIconY = 184;
    constexpr int kPortraitW = 128, kPortraitH = 64;
    constexpr int kPortraitX[kSlots] = {0, 0, 384 - kPortraitW, 384 - kPortraitW};
    constexpr int kPortraitY[kSlots] = {32, 96, 32, 96}; // (under the title; the name over the portrait's foot)
    // Each slot's portrait's four colour sets (objects' sets Duo's select leaves alone), and the names' font's
    constexpr uint8_t kPortraitSets[kSlots][4] = {{16, 17, 18, 19}, {20, 21, 22, 23}, {24, 25, 26, 27}, {5, 6, 7, 8}};
    constexpr uint8_t kFontSet = 9;
    constexpr uint8_t kGridSets = 0x10; // (scroll screen 1's: 10 hex + the wrestler, as Duo's icons are)

    bool InSelect() {
        return Ram16(kStepAt) == kStepSelect;
    }

    int Template(int who) {
        return who < kFirstNew ? who : kNewWrestlers[who - kFirstNew].templ;
    }
    int NewOf(int templ) {
        for (int k = 0; k < 4; k++) {
            if (kNewWrestlers[k].templ == templ) {
                return 10 + k;
            }
        }
        return -1;
    }

    // Who slot n is on (-1: no cursor), and his cell
    int WhoAt(int slot) {
        const uint32_t s = static_cast<uint32_t>(slot);
        if (Ram16(kStepAt) == kStepSelect && Ram8(kDriven + s)) { // (moved on the grid: its cell, whatever Duo's cursor did)
            const uint8_t cell = Ram8(kCell + s);
            if ((cell & 0x0F) < kColumns && (cell >> 4) < kRows) {
                return kGrid[cell >> 4][cell & 0x0F];
            }
        }
        const uint8_t icon = Ram8(kCursor + static_cast<uint32_t>(slot));
        if (icon >= 10) {
            // (no cursor: between matches, Duo comes by its select with no one choosing and shows the players' teams
            // as they are; a human team's slot is the wrestler its record has, with its note)
            const uint8_t in = Ram8(kPlayersIn);
            const bool human = (in >> (slot + 1)) & 1 || (in >> ((slot ^ 1) + 1)) & 1;
            if (Ram16(kStepAt) != kStepSelect || Ram8(kChoosing) || Ram8(kPartner) || !human) {
                return -1;
            }
            const int held = RodWrestler(slot);
            return held >= 0 && held < kRodWrestlers ? held : -1;
        }
        const int templ = kDuoWrestler[icon];
        const int fresh = NewOf(templ);
        return Ram8(kNote + static_cast<uint32_t>(slot)) == templ + 1 && fresh >= 0 ? fresh : templ;
    }
    void CellOf(int who, int &column, int &row) {
        for (row = 0; row < kRows; row++) {
            for (column = 0; column < kColumns; column++) {
                if (kGrid[row][column] == who) {
                    return;
                }
            }
        }
        column = row = 0;
    }

    // The player who moves slot n's cursor now (-1: none)
    int Driver(int slot) {
        const uint8_t bit = static_cast<uint8_t>(1 << (slot + 1));
        if (Ram8(kChoosing) & bit) {
            return slot;
        }
        const int mate = slot ^ 1;
        const uint8_t mateBit = static_cast<uint8_t>(1 << (mate + 1));
        if ((Ram8(kPartner) & mateBit) && !(Ram8(kChoosing) & mateBit) && !(Ram8(kPlayersIn) & bit)) {
            return mate;
        }
        return -1;
    }

    // A sound asked of Duo's sound board as Duo asks (its routine at 0019C2: a pair of words put in its queue at FF8E66,
    // FF8D16 the place written last, FF8D14 the place sent last; not when it is silent, as the routine has it)
    void Sound(uint16_t command, uint16_t with) {
        if (!Ram8(0xFFCAF4) && !Ram16(kStepAt) && !Ram8(0xFFA23B) && command != 0x10) {
            return;
        }
        uint16_t at = Ram16(0xFF8D16);
        at = static_cast<uint16_t>((at & 0xFF00) | ((at + 2) & 0xFF));
        if (at == Ram16(0xFF8D14)) {
            return; // (the queue full)
        }
        SetRam16(0xFF8E66 + at, command);
        at = static_cast<uint16_t>((at & 0xFF00) | ((at + 2) & 0xFF));
        SetRam16(0xFF8E66 + at, with);
        SetRam16(0xFF8D16, at);
    }
    constexpr uint16_t kCursorSound = 0x0011; // (Duo's, as its cursor moves left or right)

    // Each slot's cursor moved on the grid, and Duo's set from it
    void MoveCursors() {
        const uint16_t step = Ram16(kStepAt);
        if (step == kStepTitle) { // (the game over, or not begun: no one is a new wrestler. Not at the select: Duo
                                  // comes by it between matches too, where no one chooses and each keeps his)
            for (int slot = 0; slot < kSlots; slot++) {
                SetRam8(kNote + static_cast<uint32_t>(slot), 0);
                SetRam8(kDriven + static_cast<uint32_t>(slot), 0);
            }
        }
        if (step != kStepSelect) {
            SetRam8(kStepBefore, static_cast<uint8_t>(step));
            return;
        }
        SetRam8(kStepBefore, kStepSelect);
        for (int slot = 0; slot < kSlots; slot++) {
            const uint32_t s = static_cast<uint32_t>(slot);
            const int player = Driver(slot);
            const uint8_t icon = Ram8(kCursor + s);
            if (player < 0 || icon >= 10) {
                SetRam8(kDriven + s, 0);
                continue;
            }
            int column = 0, row = 0;
            if (!Ram8(kDriven + s)) {
                CellOf(WhoAt(slot), column, row);
            } else {
                const uint8_t cell = Ram8(kCell + s);
                column = cell & 0x0F;
                row = cell >> 4;
                const uint32_t at = kButtons + 2 * static_cast<uint32_t>(player);
                const uint8_t pressed = static_cast<uint8_t>(Ram8(at) & ~Ram8(at + 1));
                if (pressed & kRight) {
                    column = (column + 1) % kColumns;
                }
                if (pressed & kLeft) {
                    column = (column + kColumns - 1) % kColumns;
                }
                if (pressed & (kUp | kDown)) {
                    row ^= 1;
                    if (!(pressed & (kLeft | kRight))) {
                        Sound(kCursorSound, 0); // (Duo sounds a move left or right itself; up and down are this game's)
                    }
                }
            }
            SetRam8(kCell + s, static_cast<uint8_t>(column | row << 4));
            SetRam8(kDriven + s, 1);
            const int who = kGrid[row][column];
            const int duo = kDuoIcon[Template(who)];
            SetRam8(kCursor + s, static_cast<uint8_t>(duo));
            SetRam8(kCursorToo + s, kDuoTable[duo]);
            SetRam8(kNote + s, static_cast<uint8_t>(who >= kFirstNew ? Template(who) + 1 : 0));
        }
    }

    // Scroll screens' tiles this game keeps as it wants them on the select: address -> tile, attributes, its graphics
    struct Kept {
        uint16_t tile, attr;
        bool extra;
    };
    std::unordered_map<uint32_t, Kept> g_kept;
    ScrollRegisters g_keptFor; // (the registers g_kept's places were found with)

    void Plan(const Machine &m) {
        g_kept.clear();
        g_keptFor = ScrollRegistersOf(m);
        // (Duo's names and icons, and its text under the globe, off scroll screen 1; its portraits off scroll screen 2)
        auto blank1 = [&](int x0, int x1, int y0, int y1) {
            for (int y = y0; y < y1; y += 8) {
                for (int x = x0; x < x1; x += 8) {
                    g_kept[Scroll1At(m, x, y)] = {0x0020, 0x0000, false};
                }
            }
        };
        blank1(0, 112, 80, 96);
        blank1(272, 384, 80, 96);
        blank1(0, 384, 152, 224);
        for (int y = 16; y < 176; y += 16) {
            for (int x = 0; x < 384; x += 16) {
                if (x < 96 || x >= 288) {
                    g_kept[Scroll2At(m, x, y)] = {0xA000, 0x001F, false};
                }
            }
        }
        // (the grid: each cell its wrestler's panel portrait, 4 x 4 tiles, the left four columns turned as Ring of
        // Destruction's are)
        for (int row = 0; row < kRows; row++) {
            for (int column = 0; column < kColumns; column++) {
                const int who = kGrid[row][column];
                const bool turned = column < 4;
                for (int ty = 0; ty < 4; ty++) {
                    for (int tx = 0; tx < 4; tx++) {
                        const uint16_t tile = static_cast<uint16_t>(PortraitTile(who) + ty * 0x10 + (turned ? 3 - tx : tx));
                        g_kept[Scroll1At(m, kGridX + column * kCellSize + tx * 8, kGridY + row * kCellSize + ty * 8)] = {
                            tile, static_cast<uint16_t>((kGridSets + who) | (turned ? 0x20 : 0)), true};
                    }
                }
            }
        }
    }

    void Put(Machine &m, uint32_t at, const Kept &k) {
        m.PutVideoWord(at, k.tile, k.extra);
        m.PutVideoWord(at + 2, k.attr);
    }

    // The select over: the grid's tiles blanked (as Duo's own select left those places), but the one just written
    void Leave(Machine &m, uint32_t except) {
        Plan(m);
        for (const auto &[at, k] : g_kept) {
            if (k.extra && at != except) {
                Put(m, at, {0x0020, 0x0000, false});
            }
        }
        g_kept.clear();
        SetRam8(kStepBefore, static_cast<uint8_t>(Ram16(kStepAt)));
    }

    int Wrapped(int v) {
        v &= 0x1FF;
        return v >= 0x180 ? v - 0x200 : v;
    }
    constexpr int kGlobeLights = 29; // (the globe's lights' colour set)
} // namespace

int SelectedWho(int slot) {
    return slot >= 0 && slot < kSlots ? WhoAt(slot) : -1;
}
const uint16_t *SelectSecondColours(int who, int set) {
    return kSelectSecond[who][set & 3];
}

void PutSelect(Machine &m) {
    if (!InSelect() && Ram8(kStepBefore) == kStepSelect) {
        Leave(m, 0);
    }
    MoveCursors();
    if (!InSelect()) {
        g_kept.clear();
        return;
    }
    Plan(m);
    for (const auto &[at, k] : g_kept) {
        Put(m, at, k);
    }
}

bool SelectWritten(Machine &m, uint32_t address) {
    if (!InSelect()) { // (the select is over: the next screen's own tiles, from the first written)
        if (Ram8(kStepBefore) == kStepSelect) {
            Leave(m, address & ~3u);
        }
        return false;
    }
    if (g_kept.empty() || !(g_keptFor == ScrollRegistersOf(m))) {
        Plan(m); // (a save state loaded during the select, or a frame run again: the plan from the registers)
    }
    const auto it = g_kept.find(address & ~3u);
    if (it == g_kept.end()) {
        return false;
    }
    Put(m, it->first, it->second);
    return true;
}

void SelectObjects(uint16_t *list, int &last, uint32_t *marks) {
    if (!InSelect()) {
        return;
    }
    int count = 0;
    while (count < kEntries && count <= last / 4 && (list[count * 4 + 3] & 0xFF00) != 0xFF00) {
        count++;
    }
    // (entries all 0, nothing drawn: Duo's list is full of them between matches, with no end, leaving no room for ours)
    int kept = 0;
    for (int n = 0; n < count; n++) {
        if (!list[n * 4] && !list[n * 4 + 1] && !list[n * 4 + 2] && !list[n * 4 + 3]) {
            continue;
        }
        for (int w = 0; w < 4; w++) {
            list[kept * 4 + w] = list[n * 4 + w];
        }
        marks[kept] = marks[n];
        kept++;
    }
    count = std::min(kept, kEntries - 1); // (room for the list's end)
    // Duo's cursor boxes and labels (the objects along its row of icons, but the globe's lights), each from the icon it is
    // drawn on to the cell of the slot whose cursor is there (the player's own slot, its colour set's, if two are), as
    // far into it: so too a frame where Duo has moved its cursor and this game not yet
    for (int n = 0; n < count; n++) {
        const uint16_t attr = list[n * 4 + 3];
        const int set = attr & 0x1F;
        const int x = Wrapped(list[n * 4] - kObjectX), y = Wrapped(list[n * 4 + 1] - kObjectY);
        if (set == kGlobeLights || y < kDuoIconY - 40 || y >= 224) {
            continue;
        }
        const int icon = std::clamp((x + ObjectWidth(attr) / 2 - kDuoIconX) / kCellSize, 0, 9);
        const int player = set >= 1 && set <= 4 ? set - 1 : set >= 11 && set <= 14 ? set - 11 : -1;
        int slot = -1;
        for (int s = 0; s < kSlots; s++) {
            if (Ram8(kCursor + static_cast<uint32_t>(s)) == icon && (slot < 0 || s == player)) {
                slot = s;
            }
        }
        // (none there: the list is the frame before's, Duo's cursor already moved on; the slot its player moves)
        for (int s = 0; slot < 0 && player >= 0 && s < kSlots; s++) {
            if (Driver(s) == player) {
                slot = s;
            }
        }
        for (int s = 0; slot < 0 && s < kSlots; s++) { // (a label of no player's, the partner's "COM": a slot moved)
            if (Ram8(kDriven + static_cast<uint32_t>(s)) && Driver(s) >= 0) {
                slot = s;
            }
        }
        const int who = slot >= 0 ? WhoAt(slot) : -1;
        if (who < 0) {
            continue;
        }
        int column = 0, row = 0;
        CellOf(who, column, row);
        list[n * 4] = static_cast<uint16_t>((x + kGridX + column * kCellSize - (kDuoIconX + icon * kCellSize) + kObjectX) & 0x1FF);
        list[n * 4 + 1] = static_cast<uint16_t>((y + kGridY + row * kCellSize - kDuoIconY + kObjectY) & 0x1FF);
    }
    // Each slot's portrait and name, behind the rest (a CPS-1's list has the front entry first)
    auto add = [&](int x, int y, uint32_t tile, uint16_t attr) {
        if (count >= kEntries - 1) {
            return;
        }
        list[count * 4] = static_cast<uint16_t>((x + kObjectX) & 0x1FF);
        list[count * 4 + 1] = static_cast<uint16_t>((y + kObjectY) & 0x1FF);
        list[count * 4 + 2] = static_cast<uint16_t>(tile & 0xFFFF);
        list[count * 4 + 3] = attr;
        marks[count] = Video::kExtraTile | tile;
        count++;
    };
    for (int slot = 0; slot < kSlots; slot++) {
        const int who = WhoAt(slot);
        if (who < 0) {
            continue;
        }
        const bool turned = slot >= 2; // (the right side's face left)
        const int x0 = kPortraitX[slot], y0 = kPortraitY[slot];
        const char *name = kShortNames[who];
        const int letters = static_cast<int>(std::char_traits<char>::length(name));
        const int nameX = x0 + (kPortraitW - 16 * letters) / 2;
        for (int k = 0; k < letters; k++) {
            const char c = name[k];
            if (c == ' ') {
                continue;
            }
            add(nameX + 16 * k, y0 + kPortraitH - 16, c == '.' ? 0xF40E : 0xF420 + (c - 0x40), kFontSet);
        }
        const SelectPortrait &p = kSelectPortraits[who];
        for (int k = 0; k < p.count; k++) {
            const SelectPiece &piece = kSelectPieces[p.first + k];
            uint16_t attr = static_cast<uint16_t>((piece.attr & ~0x1F) | kPortraitSets[slot][piece.attr & 3]);
            int x = piece.x;
            if (turned) {
                x = kPortraitW - x - ObjectWidth(attr);
                attr ^= 0x20;
            }
            add(x0 + x, y0 + piece.y, piece.tile, attr);
        }
    }
    list[count * 4 + 3] = 0xFF00;
    std::fill(marks + count, marks + kEntries, 0u);
    last = (count - 1) * 4;
}

void SelectColours(native_video::PaletteUpload &upload, const std::vector<uint8_t> &rod) {
    if (!InSelect()) {
        return;
    }
    if (upload.pages & 1) {
        // (Duo's fading: the belt's colours', scroll screen 2's first set, there the whole select; its cursors' are not
        // between matches)
        const uint16_t bright = upload.pages & 4 ? upload.colours[2][1] & 0xF000 : 0xF000;
        int whose[kSlots];
        for (int slot = 0; slot < kSlots; slot++) {
            whose[slot] = WhoAt(slot);
        }
        for (int slot = 0; slot < kSlots; slot++) {
            const int who = whose[slot];
            if (who < 0) {
                continue;
            }
            // (a wrestler chosen more than once: the second Ring of Destruction's player 2's colours, the third and
            // fourth the first turned as their sprites' are, src/copies.cpp)
            const int copy = CopyOf(whose, slot);
            for (int p = 0; p < 4; p++) {
                uint16_t *c = &upload.colours[0][kPortraitSets[slot][p] * 16];
                for (int k = 0; k < 15; k++) {
                    c[k] = static_cast<uint16_t>(bright | ((copy == 1 ? kSelectSecond : kSelectColours)[who][p][k] & 0x0FFF));
                }
                TurnColours(c, 15, who, copy);
            }
        }
        uint16_t *c = &upload.colours[0][kFontSet * 16];
        for (int k = 0; k < 15; k++) {
            c[k] = static_cast<uint16_t>(bright | (kSelectFontColours[k] & 0x0FFF));
        }
    }
    if (upload.pages & 2) {
        const uint16_t bright = upload.colours[1][kGridSets * 16 + 1] & 0xF000; // (Duo's first icon's)
        for (int who = 0; who < kRodWrestlers; who++) {
            const uint32_t from = RodScrollColours() + static_cast<uint32_t>(PortraitColours(who) * 32);
            if (from + 32 > rod.size()) {
                continue;
            }
            uint16_t *c = &upload.colours[1][(kGridSets + who) * 16];
            for (int k = 0; k < 15; k++) {
                const uint16_t v = static_cast<uint16_t>(rod[from + k * 2] << 8 | rod[from + k * 2 + 1]);
                c[k] = static_cast<uint16_t>(bright | (v & 0x0FFF));
            }
        }
    }
}

} // namespace cps2recomp::slammast::family
