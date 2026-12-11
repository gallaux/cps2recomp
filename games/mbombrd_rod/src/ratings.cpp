// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's ratings: a score a new wrestler set while the game has been running shown
// with his own icon, Ring of Destruction's, not his template's. Duo keeps its ratings in two tables of eleven lines
// (FFA0CC and FFA124; eight bytes a line: the score in BCD, three initials, the wrestler), a wrestler by Duo's number
// only: a new wrestler's line has his template's. So each frame the tables are compared with
// copies in RAM the game does not use (so that a frame run again or a save state is the same); a line found new, one
// alone, whose wrestler is the template of a new wrestler playing, is marked his. Lines moved down by it keep their
// marks. Nothing is kept when the game is switched off (Duo's board keeps nothing: the tables are put back to its own
// at every start, 020242 from the start-up), so a mark lasts as long as its score does.
//
// On the screen, Duo's icon (one 16 x 16 object a line, in the wrestler's colour set, from its table at 275D2) of a
// marked line is made Ring of Destruction's (its table at DCE60: Saber F5AC, Black Widow F5AD, The Wraith F5AE, Victor
// Ortega F5AF), in a colour set of its own, 0A on, with Ring of Destruction's colours for it (its sets 0B-0E there).
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "roster.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    constexpr uint32_t kTables[2] = {0xFFA0CC, 0xFFA124};
    constexpr int kLines = 11, kLineSize = 8, kWrestlerAt = 7;
    constexpr uint32_t kCopies[2] = {0xFF7E00, 0xFF7E60}; // (each table's copy, 58 hex bytes)
    constexpr uint32_t kMarks[2] = {0xFF7EC0, 0xFF7ED0};  // (a line's mark: the new wrestler's number, 0 none)
    constexpr uint32_t kShown = 0xFF7EE0;                 // (a marked line's icon on the screen this frame)
    constexpr int kNew = 4;

    // Duo's icons: the wrestler's tile (its colour set his number), and where (lines 24 apart from the champion's)
    constexpr uint16_t kDuoIcons[10] = {0xABCA, 0xABCB, 0xABC9, 0xABAC, 0xABAE, 0xABAD, 0xABAF, 0xABC8, 0xABAB, 0xABAA};
    constexpr int kIconX = 328, kIconY = 80, kIconStep = 24, kShownLines = 6;
    // Ring of Destruction's
    constexpr uint16_t kRodIcons[kNew] = {0xF5AC, 0xF5AD, 0xF5AE, 0xF5AF};
    constexpr int kIconColours = 0x0A;
    constexpr uint16_t kRodIconColours[kNew][16] = {
        {0x0DDD, 0x0EEE, 0x0EDB, 0x0EB9, 0x0D96, 0x0A64, 0x0620, 0x0AEA, 0x06D6, 0x04B4, 0x0282, 0x0050, 0x0000, 0x0FF6,
         0x0ABF, 0x0567},
        {0x0DDD, 0x0ABF, 0x089D, 0x067B, 0x0459, 0x0237, 0x0123, 0x0FFF, 0x0CCB, 0x0A97, 0x0864, 0x0700, 0x0F50, 0x0C20,
         0x0ABF, 0x0777},
        {0x0DDD, 0x0222, 0x0333, 0x0575, 0x0243, 0x0000, 0x0225, 0x0446, 0x0669, 0x088B, 0x0AAD, 0x0D00, 0x0900, 0x0600,
         0x0ABF, 0x0777},
        {0x0DDD, 0x0FFD, 0x0FD9, 0x0FB7, 0x0D96, 0x0B75, 0x0952, 0x0631, 0x0FF7, 0x0FB0, 0x0F70, 0x0479, 0x0246, 0x0125,
         0x0ABF, 0x04B3},
    };

    uint32_t Line(uint32_t table, int n) {
        return table + static_cast<uint32_t>(n * kLineSize);
    }
    // A line's score and wrestler the same (its initials typed in after it is put in)
    bool Same(uint32_t a, uint32_t b) {
        for (int k = 0; k < 4; k++) {
            if (Ram8(a + k) != Ram8(b + k)) {
                return false;
            }
        }
        return Ram8(a + kWrestlerAt) == Ram8(b + kWrestlerAt);
    }
    // The new wrestler playing whose template is Duo's wrestler `templ` (0: none)
    int NewPlaying(uint8_t templ) {
        for (int slot = 0; slot < 4; slot++) {
            const int rod = RodWrestler(slot);
            if (rod >= kFirstNew && rod < kFirstNew + kNew && Ram8(kRecord + slot * kRecordSize + 3) == templ) {
                return rod;
            }
        }
        return 0;
    }
    // The mark of the line drawn at `line` with Duo's wrestler `who`'s icon (the table drawn not known: either's)
    int MarkAt(int line, int who) {
        for (int t = 1; t >= 0; t--) {
            const int mark = Ram8(kMarks[t] + line);
            if (mark >= kFirstNew && mark < kFirstNew + kNew && Ram8(Line(kTables[t], line) + kWrestlerAt) == who) {
                return mark;
            }
        }
        return 0;
    }
} // namespace

void RatingsFrame(Machine &m) {
    for (int t = 0; t < 2; t++) {
        bool changed = false;
        for (int n = 0; n < kLines * kLineSize && !changed; n++) {
            changed = Ram8(kTables[t] + n) != Ram8(kCopies[t] + n);
        }
        if (!changed) {
            continue;
        }
        uint8_t marks[kLines] = {};
        bool used[kLines] = {};
        int fresh = -1, freshCount = 0;
        for (int n = 0; n < kLines; n++) {
            int found = -1;
            for (int k = 0; k < kLines && found < 0; k++) {
                if (!used[k] && Same(Line(kTables[t], n), Line(kCopies[t], k))) {
                    found = k;
                }
            }
            if (found >= 0) {
                used[found] = true;
                marks[n] = Ram8(kMarks[t] + found);
            } else {
                fresh = n;
                freshCount++;
            }
        }
        if (freshCount == 1) {
            marks[fresh] = static_cast<uint8_t>(NewPlaying(Ram8(Line(kTables[t], fresh) + kWrestlerAt)));
        }
        for (int n = 0; n < kLines * kLineSize; n++) {
            SetRam8(kCopies[t] + n, Ram8(kTables[t] + n));
        }
        for (int n = 0; n < kLines; n++) {
            SetRam8(kMarks[t] + n, marks[n]);
        }
    }

    // (a marked line's icon on the screen: from the list of objects the game has made this frame)
    uint8_t shown = 0;
    const size_t base = (static_cast<size_t>(m.cpsA[0]) * 256) & 0x3FFFF;
    for (int k = 0; k < kEntries && base + k * 8 + 8 <= m.videoRam.size(); k++) {
        const size_t at = base + static_cast<size_t>(k) * 8;
        auto word = [&](int w) { return static_cast<uint16_t>(m.videoRam[at + 2 * w] << 8 | m.videoRam[at + 2 * w + 1]); };
        const uint16_t attr = word(3);
        if ((attr & 0xFF00) == 0xFF00) {
            break;
        }
        const int who = attr & 0x1F, x = (word(0) & 0x1FF) - kObjectX, y = (word(1) & 0x1FF) - kObjectY;
        const int line = (y - kIconY) / kIconStep;
        if (who < kFirstNew && word(2) == kDuoIcons[who] && x == kIconX && y >= kIconY && (y - kIconY) % kIconStep == 0 &&
            line < kShownLines && MarkAt(line, who)) {
            shown = 1;
        }
    }
    SetRam8(kShown, shown);
}

void RatingsObjects(uint16_t *list, int &last, uint32_t *marks) {
    if (!Ram8(kShown)) {
        return;
    }
    for (int k = 0; k <= last && k / 4 < kEntries; k += 4) {
        const uint16_t attr = list[k + 3];
        if ((attr & 0xFF00) == 0xFF00) {
            break;
        }
        const int who = attr & 0x1F, x = (list[k] & 0x1FF) - kObjectX, y = (list[k + 1] & 0x1FF) - kObjectY;
        if (who >= kFirstNew || list[k + 2] != kDuoIcons[who] || x != kIconX || y < kIconY || (y - kIconY) % kIconStep) {
            continue;
        }
        const int line = (y - kIconY) / kIconStep;
        const int mark = line < kShownLines ? MarkAt(line, who) : 0;
        if (!mark) {
            continue;
        }
        list[k + 2] = kRodIcons[mark - kFirstNew];
        list[k + 3] = static_cast<uint16_t>((attr & ~0x1F) | (kIconColours + mark - kFirstNew));
        marks[k / 4] = Video::kExtraTile | kRodIcons[mark - kFirstNew];
    }
}

void RatingsColours(native_video::PaletteUpload &upload) {
    if (!Ram8(kShown) || !(upload.pages & 1)) {
        return;
    }
    const uint16_t bright = upload.colours[0][1] & 0xF000; // (Duo's fading: its first icon's colours')
    for (int n = 0; n < kNew; n++) {
        uint16_t *c = &upload.colours[0][(kIconColours + n) * 16];
        for (int k = 0; k < 15; k++) {
            c[k] = static_cast<uint16_t>(bright | kRodIconColours[n][k]);
        }
    }
}

} // namespace cps2recomp::slammast::family
