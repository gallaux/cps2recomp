// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's end of the game: a new wrestler's name in the captions where Duo writes his
// template's. Duo's ending (its main task's step 23) brings each of the winning team into the ring with his name under
// him, and the belt after the fifth match (step 20) names the team: lines of scroll screen 1, its font's tiles the
// letters' own ASCII codes, from strings in its program (2D4DB on for the ending, 9435 on for the belt; each ends at
// "@"). Each frame of those steps, a template's name found on the screen while a new wrestler plays him is written over
// with the new wrestler's, centred where the template's was. The same for a team's name on the match's end ("X & Y WIN",
// steps 13-17), and on the match's result (step 17) a new wrestler's line is Ring of Destruction's for him (PutResultLines).
// Only what is drawn: the game's own state is as it was.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "roster.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace cps2recomp::slammast::family {

namespace {
    constexpr int kColumns = 48, kRows = 28;

    // Duo's names for the four templates, as its program has them (the ending's, then the belt's), and the new
    // wrestler's in their place
    struct Caption {
        uint8_t templ;
        const char *duo[2];
        const char *own;
    };
    constexpr Caption kCaptions[] = {
        {0, {"Biff Slamkovich 'The Rocking Ruskie'", "BIFF SLAMKOVICH"}, "Saber"},
        {1, {"Gunloc", "GUNLOC"}, "Black Widow"},
        {8, {"Jumbo 'Flap' Jack", "JUMBO ?FLAP? JACK"}, "The Wraith"},
        {6, {"Alexander the Grater", "ALEXANDER THE GRATER"}, "Victor Ortega"},
    };

    // (scroll screen 1's map entry of a cell of the screen: column 0-47, row 0-27)
    uint32_t CellAt(const Machine &m, int column, int row) {
        return Scroll1At(m, column * 8, row * 8);
    }
    uint16_t Tile(const Machine &m, int column, int row, int word = 0) {
        return VideoWord(m, CellAt(m, column, row) + 2 * static_cast<uint32_t>(word));
    }

    // Where `text` is on the screen's row, as tiles (its first column; -1: not there)
    int Find(const Machine &m, int row, const char *text) {
        const int length = static_cast<int>(std::strlen(text));
        for (int column = 0; column + length <= kColumns; column++) {
            int k = 0;
            while (k < length && Tile(m, column + k, row) == static_cast<uint8_t>(text[k])) {
                k++;
            }
            if (k == length) {
                return column;
            }
        }
        return -1;
    }

    // The belt's own font: letters 8 wide and 16 high, their top halves in a row of scroll screen 1 and their bottom
    // halves in the next; A-N tiles 2F2-2FF (bottoms 390 on), O-Z 692-69D (bottoms 10 on), a space 0C0 (0D0); what else
    // ("&", two wide; quotes) kept as it is
    constexpr uint16_t kBeltSpace = 0x0C0;
    uint16_t BeltTop(char c) {
        if (c >= 'A' && c <= 'N') {
            return static_cast<uint16_t>(0x2F2 + (c - 'A'));
        }
        if (c >= 'O' && c <= 'Z') {
            return static_cast<uint16_t>(0x692 + (c - 'O'));
        }
        return kBeltSpace;
    }
    uint16_t BeltBottom(uint16_t top) {
        return static_cast<uint16_t>(top >= 0x692 ? top + 0x10 : top >= 0x2F2 ? top + 0x390 : top + 0x10);
    }
    char BeltLetter(uint16_t top) {
        if (top >= 0x2F2 && top <= 0x2FF) {
            return static_cast<char>('A' + (top - 0x2F2));
        }
        if (top >= 0x692 && top <= 0x69D) {
            return static_cast<char>('O' + (top - 0x692));
        }
        return top == kBeltSpace ? ' ' : '?';
    }

    // The belt's line naming the team (its rows `row`, `row` + 1): the template's name made the new wrestler's, the line
    // centred again where it was
    void PutBeltName(Machine &m, const char *duo, const char *own) {
        for (int row = 0; row + 1 < kRows; row++) {
            int first = -1, last = -1;
            for (int c = 0; c < kColumns; c++) {
                if (Tile(m, c, row) != 0x0020) {
                    first = first < 0 ? c : first;
                    last = c;
                }
            }
            if (first < 0) {
                continue;
            }
            struct Cell {
                uint16_t top, bottom;
                char letter;
                uint16_t attrTop = 1, attrBottom = 1; // (a letter's: colour set 1, as Duo's)
            };
            Cell line[kColumns];
            int count = 0;
            for (int c = first; c <= last; c++) {
                const uint16_t top = Tile(m, c, row);
                line[count++] = {top, Tile(m, c, row + 1), BeltLetter(top), Tile(m, c, row, 1), Tile(m, c, row + 1, 1)};
            }
            const int length = static_cast<int>(std::strlen(duo));
            int at = -1;
            for (int c = 0; c + length <= count && at < 0; c++) {
                int k = 0;
                while (k < length && (duo[k] == '?' ? line[c + k].letter == '?' : line[c + k].letter == duo[k])) {
                    k++;
                }
                at = k == length ? c : -1;
            }
            if (at < 0) {
                continue;
            }
            // (not before the line is whole: Duo writes its letters' bottom halves after their tops, and a line moved
            // between the two had the bottoms written where its letters had been)
            for (int c = 0; c < count; c++) {
                if (line[c].letter != '?' && line[c].letter != ' ' && line[c].bottom != BeltBottom(line[c].top)) {
                    return;
                }
            }
            Cell made[kColumns * 2];
            int n = 0;
            for (int c = 0; c < at; c++) {
                made[n++] = line[c];
            }
            for (const char *p = own; *p; p++) {
                const char upper = *p >= 'a' && *p <= 'z' ? static_cast<char>(*p - 'a' + 'A') : *p;
                const uint16_t top = BeltTop(upper);
                made[n++] = {top, BeltBottom(top), upper};
            }
            for (int c = at + length; c < count; c++) {
                made[n++] = line[c];
            }
            const int from = std::max(0, std::min(kColumns - n, (first + last + 1 - n) / 2));
            // (each cell with its attributes: Duo's spaces are colour set 0, its letters 1)
            for (int c = first; c <= last; c++) {
                for (int half = 0; half < 2; half++) {
                    m.PutVideoWord(CellAt(m, c, row + half), 0x0020);
                    m.PutVideoWord(CellAt(m, c, row + half) + 2, 0);
                }
            }
            for (int k = 0; k < n && from + k < kColumns; k++) {
                m.PutVideoWord(CellAt(m, from + k, row), made[k].top);
                m.PutVideoWord(CellAt(m, from + k, row) + 2, made[k].attrTop);
                m.PutVideoWord(CellAt(m, from + k, row + 1), made[k].bottom);
                m.PutVideoWord(CellAt(m, from + k, row + 1) + 2, made[k].attrBottom);
            }
            return;
        }
    }
} // namespace

namespace {
    // The match's end (its steps 13-17): "BIFF & GUNLOC" over "WIN", in Duo's big font (020xxx's lines, drawn by
    // 01DE02): a character c is two tiles across, t and t + 1, over t + 10 and t + 11, where t = 80 + (c & 7) * 2 +
    // (c & 8) * 10 + (c & 30) * 2 + (c & 40) * 4 (hex): its tiles are the character's bits moved about
    constexpr const char *kShortDuo[] = {"BIFF", "GUNLOC", "GRATER", "JUMBO"};
    constexpr uint8_t kShortTempl[] = {0, 1, 6, 8};
    constexpr const char *kShortOwn[] = {"SABER", "BLACK WIDOW", "ORTEGA", "WRAITH"};
    uint16_t BigTile(char c) {
        const unsigned u = static_cast<unsigned char>(c);
        return static_cast<uint16_t>(0x80 + (u & 7) * 2 + ((u & 8) << 4) + ((u & 0x30) << 1) + ((u & 0x40) << 2));
    }

    void PutWinName(Machine &m, const char *duo, const char *own) {
        const int length = static_cast<int>(std::strlen(duo));
        for (int row = 0; row + 1 < kRows; row++) {
            int at = -1;
            for (int c = 0; c + 2 * length <= kColumns && at < 0; c++) {
                int k = 0;
                while (k < length && Tile(m, c + 2 * k, row) == BigTile(duo[k]) &&
                       Tile(m, c + 2 * k + 1, row) == BigTile(duo[k]) + 1) {
                    k++;
                }
                at = k == length ? c : -1;
            }
            if (at < 0) {
                continue;
            }
            // (the line: from its first tile that is not a blank to its last, across gaps of a blank or two, as Duo
            // leaves either side of its "&")
            auto inked = [&](int c) { return c >= 0 && c < kColumns && Tile(m, c, row) != 0x0020; };
            int first = at, last = at + 2 * length - 1;
            while (inked(first - 1) || inked(first - 2) || inked(first - 3)) {
                first--;
            }
            while (inked(last + 1) || inked(last + 2) || inked(last + 3)) {
                last++;
            }
            struct Cell {
                uint16_t top, bottom, attrTop, attrBottom;
            };
            Cell made[kColumns * 2];
            int n = 0;
            auto cell = [&](int c) {
                return Cell{Tile(m, c, row), Tile(m, c, row + 1), Tile(m, c, row, 1), Tile(m, c, row + 1, 1)};
            };
            for (int c = first; c < at; c++) {
                made[n++] = cell(c);
            }
            const uint16_t attr = Tile(m, at, row, 1), attrBottom = Tile(m, at, row + 1, 1);
            for (const char *q = own; *q; q++) {
                const uint16_t top = BigTile(*q);
                made[n++] = {top, static_cast<uint16_t>(top + 0x10), attr, attrBottom};
                made[n++] = {static_cast<uint16_t>(top + 1), static_cast<uint16_t>(top + 0x11), attr, attrBottom};
            }
            for (int c = at + 2 * length; c <= last; c++) {
                made[n++] = cell(c);
            }
            const int from = std::max(0, std::min(kColumns - n, (first + last + 1 - n) / 2));
            for (int c = first; c <= last; c++) {
                for (int half = 0; half < 2; half++) {
                    m.PutVideoWord(CellAt(m, c, row + half), 0x0020);
                }
            }
            for (int k = 0; k < n && from + k < kColumns; k++) {
                m.PutVideoWord(CellAt(m, from + k, row), made[k].top);
                m.PutVideoWord(CellAt(m, from + k, row) + 2, made[k].attrTop);
                m.PutVideoWord(CellAt(m, from + k, row + 1), made[k].bottom);
                m.PutVideoWord(CellAt(m, from + k, row + 1) + 2, made[k].attrBottom);
            }
            return;
        }
    }
} // namespace

namespace {
    // The match's result (step 17): under the winners a line of the winner's, under the beaten one of the beaten's
    // (after a draw two of the beaten's), scroll screen 1 lines in the ASCII font, Duo's strings at 2FD7E on (ten won
    // and ten beaten, one of each a wrestler). A template's line said by a new wrestler is made Ring of Destruction's
    // line of his (its texts at B5BC4 in its program's data: 84 of 5 lines of 16 letters, 6 a wrestler; the winner's
    // the fourth fourteen, the beaten's the fifth), in Duo's capitals, in one or two lines where Duo's was. Whose line
    // it is: the team shown beaten there (src/versus.cpp's ResultTeam), or the other, the winners, above
    struct ResultLine {
        uint8_t templ;
        const char *duoWon, *duoBeaten;
        const char *won[2], *beaten[2];
    };
    constexpr ResultLine kResultLines[] = {
        {0, "YOU TWO HAVE BEEN SMOKED BY GLASTNOST!", "NYET! CHEAP FIGHT!",
         {"THERE WAS NO GLORY IN DEFEATING YOU.", nullptr}, {"I YIELD THE FIELD", "TO YOU TODAY."}},
        {1, "YOU TWO COULDN'T EVEN SURVIVE BASIC", "YOU FRAGGIN CIVIES.",
         {"NOW YOU'VE FELT THE WIDOW'S BITE!", nullptr}, {"BLAST, CAUGHT IN", "MY OWN WEB!"}},
        {8, "YOU CAN SING SOPRANO NOW.. EH?", "GASP..CHEEZBURGER!",
         {"BY KALI! YOU OFFER NO CHALLENGE!", nullptr}, {"YOUR KARMA WAS", "GREATER THAN MINE."}},
        {6, "YO BUBBA! YOU BIND`EM,I'LL GRIND`EM!", "YOO'S TWO IS ORNREY.",
         {"THE YEARS HAVE CHANGED NOTHING.", "I'M STILL THE GREATEST!"}, {"CAN THIS BE TRUE?", "HAVE I BEEN BEATEN?!"}},
    };
    constexpr int kTopRows = 16; // (a line above line 128 is the top's)
    // Duo's own line cut short (Gunloc's: "... BASIC" for "BASIC TRAINING"), whole: 45 letters, one more than fit from
    // Duo's column 4, so begun a column to the left
    constexpr const char *kCut = "YOU TWO COULDN'T EVEN SURVIVE BASIC", *kWhole = "YOU TWO COULDN'T EVEN SURVIVE BASIC TRAINING.";
    // A beaten line right of the beaten's portraits (they end at column 23, the line at 24) moved two columns right
    constexpr int kRightLine = 24, kRightMoved = 26;

    // The new wrestler of the template on the team (-1: none, or the template himself is there too)
    int NewOnTeam(int team, int templ) {
        int found = -1;
        for (int slot = 2 * team; slot < 2 * team + 2; slot++) {
            const int who = RodWrestler(slot);
            if (Ram8(kRecord + static_cast<uint32_t>(slot) * kRecordSize + 3) != templ) {
                continue;
            }
            if (who < kFirstNew) {
                return -1;
            }
            found = who;
        }
        return found;
    }

    void PutResultLines(Machine &m) {
        for (int row = 0; row < kRows; row++) {
            for (const ResultLine &line : kResultLines) {
                for (int beaten = 0; beaten < 2; beaten++) {
                    const char *duo = beaten ? line.duoBeaten : line.duoWon;
                    const int at = Find(m, row, duo);
                    if (at < 0) {
                        continue;
                    }
                    const bool top = row < kTopRows;
                    int team = beaten ? ResultTeam(top) : -1;
                    if (!beaten) {
                        const int other = ResultTeam(false);
                        team = other >= 0 ? 1 - other : -1;
                    }
                    if (team < 0 || NewOnTeam(team, line.templ) < 0) {
                        continue;
                    }
                    const uint16_t attr = Tile(m, at, row, 1);
                    for (int k = 0; k < static_cast<int>(std::strlen(duo)); k++) {
                        m.PutVideoWord(CellAt(m, at + k, row), 0x0020);
                    }
                    const char *const *own = beaten ? line.beaten : line.won;
                    for (int l = 0; l < 2 && own[l] && row + 2 * l < kRows; l++) {
                        for (int k = 0; own[l][k] && at + k < kColumns; k++) {
                            const uint32_t cell = CellAt(m, at + k, row + 2 * l);
                            m.PutVideoWord(cell, static_cast<uint8_t>(own[l][k]));
                            m.PutVideoWord(cell + 2, attr);
                        }
                    }
                }
            }
        }
        for (int row = 0; row < kRows; row++) {
            const int at = Find(m, row, kCut);
            const int length = static_cast<int>(std::strlen(kCut));
            if (at >= 0 && (at + length >= kColumns || Tile(m, at + length, row) == 0x0020)) {
                const uint16_t attr = Tile(m, at, row, 1);
                const int from = std::min(at, kColumns - static_cast<int>(std::strlen(kWhole)));
                for (int k = 0; k < length; k++) {
                    m.PutVideoWord(CellAt(m, at + k, row), 0x0020);
                }
                for (int k = 0; kWhole[k]; k++) {
                    m.PutVideoWord(CellAt(m, from + k, row), static_cast<uint8_t>(kWhole[k]));
                    m.PutVideoWord(CellAt(m, from + k, row) + 2, attr);
                }
            }
        }
        // (the beaten's lines right of their portraits: a row of the font's letters beginning at column 24, no letter
        // before it, moved; once moved it begins at 26 and is left alone)
        for (int row = 1; row < kRows; row++) {
            const uint16_t first = Tile(m, kRightLine, row);
            if (first == 0x0020 || first >= 0x80) {
                continue;
            }
            bool alone = true;
            for (int c = 0; c < kRightLine && alone; c++) { // (no letter left of it: "LOSER"'s own tiles may be)
                const uint16_t t = Tile(m, c, row);
                alone = t <= 0x0020 || t >= 0x80;
            }
            int last = kRightLine;
            for (int c = kRightLine; c < kColumns; c++) {
                const uint16_t t = Tile(m, c, row);
                if (t >= 0x80) {
                    alone = false;
                }
                if (t != 0x0020) {
                    last = c;
                }
            }
            if (!alone || last + kRightMoved - kRightLine >= kColumns) {
                continue;
            }
            for (int c = last; c >= kRightLine; c--) {
                const uint16_t t = Tile(m, c, row), a = Tile(m, c, row, 1);
                m.PutVideoWord(CellAt(m, c + kRightMoved - kRightLine, row), t);
                m.PutVideoWord(CellAt(m, c + kRightMoved - kRightLine, row) + 2, a);
            }
            for (int c = kRightLine; c < kRightMoved; c++) {
                m.PutVideoWord(CellAt(m, c, row), 0x0020);
            }
        }
    }
} // namespace

void PutCaptions(Machine &m) {
    const uint16_t step = Ram16(kStepAt);
    if (step == 17) {
        PutResultLines(m);
    }
    if (step >= 13 && step <= 17) {
        for (int slot = 0; slot < 4; slot++) {
            if (RodWrestler(slot) < 10) {
                continue;
            }
            const uint8_t templ = Ram8(kRecord + slot * kRecordSize + 3);
            for (size_t k = 0; k < sizeof kShortTempl; k++) {
                if (kShortTempl[k] == templ) {
                    PutWinName(m, kShortDuo[k], kShortOwn[k]);
                }
            }
        }
        return;
    }
    if (step != kStepBelt && step != kStepEnding) {
        return;
    }
    for (int slot = 0; slot < 4; slot++) {
        if (RodWrestler(slot) < 10) {
            continue; // (not a new wrestler)
        }
        const uint8_t templ = Ram8(kRecord + slot * kRecordSize + 3);
        for (const Caption &caption : kCaptions) {
            if (caption.templ != templ) {
                continue;
            }
            if (step == kStepBelt) {
                PutBeltName(m, caption.duo[1], caption.own);
                continue;
            }
            const char *duo = caption.duo[0];
            for (int row = 0; row < kRows; row++) {
                const int at = Find(m, row, duo);
                if (at < 0) {
                    continue;
                }
                // (his name centred where the template's was, the rest of the template's made spaces)
                const int length = static_cast<int>(std::strlen(duo)), own = static_cast<int>(std::strlen(caption.own));
                const uint16_t blank = 0x0020; // (the font's space)
                const int from = at + (length - own) / 2;
                for (int k = 0; k < length; k++) {
                    m.PutVideoWord(CellAt(m, at + k, row), blank);
                }
                for (int k = 0; k < own && from + k < kColumns; k++) {
                    m.PutVideoWord(CellAt(m, from + k, row), static_cast<uint8_t>(caption.own[k]));
                }
            }
        }
    }
}

} // namespace cps2recomp::slammast::family
