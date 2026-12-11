// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction: Ring of Destruction's four of its own (roster.h) in Duo's game.
//
// Choosing one: at the player select, the cell of Ring of Destruction's grid he is on (src/select.cpp, which keeps this
// note: a byte a slot in work RAM Duo never uses, FF7F00, where FF0000-FF7FFF stays as the board's start clears it in
// all of Duo's runs and the watch of writes there; with the rest of the game's RAM in save states, rollback and
// replays). Duo's own cursor is put on his template, whose pick Duo makes.
//
// Being one: a slot's record still has his template's number (+03), so Duo plays him as it plays the template; this
// game gives him, from the note:
// - Ring of Destruction's number (RodWrestler): his colours (src/rod.cpp) and portrait (src/faces.cpp).
// - His body: Duo's table (044A30) gives a record at the match's start the template's width, height, weight class and
//   second size (+0FC to +102); here they become his, once Duo has put the template's there (each frame, while the
//   record is in play and still has the template's).
// - The damage he deals and takes (DamageDealt, where Duo takes damage off health: games/slammast/src/game.cpp's Damage):
//   scaled by his power, and by the hit one's toughness. The one dealing it is the one the hit wrestler is engaged with
//   (his record's +5C, a long: the other's record, at every hit in Duo's runs).
// - His walking and running speed: a record's +04 points at its wrestler's block of movement (04B7F6 + 180 hex a
//   wrestler: its first 80 hex bytes his steps walking in eight directions, x and y, 16.16; the next 80 running; jumps
//   after). His record points instead at a copy of his template's in RAM Duo never uses (FF7000 + 180 hex a slot), its
//   walking and running scaled by his speed; made again whenever Duo puts the template's own back.
#include "family.h"
#include "duo.h"
#include "game.h"
#include "machine.h"
#include "roster.h"

#include <cstdint>

namespace cps2recomp::slammast::family {

namespace {
    constexpr uint32_t kEngaged = 0x5C; // long: the record of the one he is engaged with
    constexpr uint32_t kBody = 0xFC;    // words: width, height, weight class, second size
    constexpr uint32_t kMovement = 0x04; // long: his block of movement
    constexpr uint32_t kMovements = 0x04B7F6, kMovementSize = 0x180, kSteps = 0x100; // (walking and running)

    // This game's own notes, in RAM Duo never uses
    constexpr uint32_t kJumped = 0xFF7F00;     // byte a slot: his template + 1 when he is its new wrestler (src/select.cpp)
    constexpr uint32_t kOwnMovement = 0xFF7000;  // 180 hex a slot: a new wrestler's block of movement

    // The templates' bodies, as Duo's table has them (044A30 + 32 * wrestler + 0E): width, height, weight, second size
    struct Body {
        uint8_t wrestler;
        uint16_t width, height, weight, size;
    };
    constexpr Body kTemplateBody[] = {
        {0, 0x0E, 0x48, 6, 0x28}, // Biff
        {1, 0x0E, 0x48, 6, 0x28}, // Gunloc
        {6, 0x1A, 0x50, 6, 0x2C}, // Grater
        {8, 0x16, 0x50, 8, 0x2C}, // Jumbo
    };

    uint32_t Record(int slot) {
        return kRecord + static_cast<uint32_t>(slot) * kRecordSize;
    }

    const NewWrestler *NewIn(int slot) {
        if (slot < 0 || slot >= kSlots) {
            return nullptr;
        }
        // (the note is his template + 1: a slot Duo gives another wrestler later, as a computer's partner in place of a
        // player who has left, is not taken for the new wrestler still)
        const uint8_t templ = Ram8(Record(slot) + 3);
        if (Ram8(kJumped + static_cast<uint32_t>(slot)) != templ + 1) {
            return nullptr;
        }
        for (const NewWrestler &w : kNewWrestlers) {
            if (w.templ == templ) {
                return &w;
            }
        }
        return nullptr;
    }

    int SlotOf(uint32_t record) {
        record &= 0xFFFFFF;
        if (record < kRecord || (record - kRecord) % kRecordSize != 0) {
            return -1;
        }
        const uint32_t slot = (record - kRecord) / kRecordSize;
        return slot < kSlots ? static_cast<int>(slot) : -1;
    }

    // His record's block of movement his own (kOwnMovement), when Duo has given it his template's
    void PutMovement(Machine &m, int slot, const NewWrestler &w) {
        const uint32_t record = Record(slot);
        const uint32_t templ = kMovements + w.templ * kMovementSize;
        if ((Ram32(record + kMovement) & 0xFFFFFF) != templ) {
            return;
        }
        const uint32_t own = kOwnMovement + static_cast<uint32_t>(slot) * kMovementSize;
        for (uint32_t k = 0; k < kMovementSize; k += 4) {
            uint32_t v = static_cast<uint32_t>(m.Read16(templ + k)) << 16 | m.Read16(templ + k + 2);
            if (k < kSteps) {
                v = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int64_t>(static_cast<int32_t>(v)) * w.speed / 256));
            }
            SetRam32(own + k, v);
        }
        SetRam32(record + kMovement, own);
    }

    void PutBodies(Machine &m) {
        for (int slot = 0; slot < kSlots; slot++) {
            const uint32_t record = Record(slot);
            const NewWrestler *w = NewIn(slot);
            if (!w || !(Ram8(record) & 0x80)) {
                continue;
            }
            PutMovement(m, slot, *w);
            for (const Body &b : kTemplateBody) {
                if (b.wrestler != w->templ) {
                    continue;
                }
                const uint16_t from[4] = {b.width, b.height, b.weight, b.size};
                const uint16_t to[4] = {w->width, w->height, w->weight, w->size};
                for (int k = 0; k < 4; k++) {
                    const uint32_t at = record + kBody + 2 * static_cast<uint32_t>(k);
                    if (Ram16(at) == from[k]) {
                        SetRam16(at, to[k]);
                    }
                }
            }
        }
    }
} // namespace

bool WrestlerDrawn(int slot) {
    // (his record in play, +00 bit 7; or a match on, Duo's main task's steps 12-16: a wrestler pinned, or beaten at its
    // end, has his record out of play but is drawn still)
    const uint16_t step = Ram16(kStepAt);
    return (Ram8(Record(slot)) & 0x80) || (step >= 12 && step <= 16);
}

int NewWrestlerIn(int slot) {
    const NewWrestler *w = NewIn(slot);
    if (!w || !WrestlerDrawn(slot)) {
        return -1;
    }
    return static_cast<int>(w - kNewWrestlers);
}

int RodWrestler(int slot) {
    if (const NewWrestler *w = NewIn(slot)) {
        return w->rod;
    }
    return Ram8(Record(slot) + 3);
}

void RosterFrame(Machine &machine) {
    PutBodies(machine);
}

uint16_t DamageDealt(uint32_t record, uint16_t damage) {
    const int hit = SlotOf(record);
    if (hit < 0 || damage == 0 || damage >= 0x8000) {
        return damage;
    }
    uint32_t scaled = damage;
    if (const NewWrestler *w = NewIn(hit)) {
        scaled = scaled * w->taken / 256;
    }
    if (const NewWrestler *w = NewIn(SlotOf(Ram32(record + kEngaged)))) {
        scaled = scaled * w->power / 256;
    }
    return static_cast<uint16_t>(scaled ? scaled : 1);
}

} // namespace cps2recomp::slammast::family
