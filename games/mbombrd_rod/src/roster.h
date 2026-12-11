// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo x Ring of Destruction's four wrestlers of Ring of Destruction's alone (docs/plans/DUO-RING.md): each
// plays a Duo wrestler's moves (his template) as his own wrestler, drawn with his own frames (frames/<name>.txt), with
// attributes of his own over his template's.
//
// The attributes are the template's in Duo, scaled by how the wrestler differs from the template's own Ring of
// Destruction counterpart there (found 2026-12-09 and agreed):
// - Duo's own per-wrestler table (044A30, 32 bytes a wrestler) gives a record its body's width (+0FC: two wrestlers' added
//   is how close they stand), height (+0FE), weight class (+100, 4-8: who can throw whom) and a second size (+102).
//   Ring of Destruction's weights (its record's +01A, 100-220) and its frames' standing silhouettes give the new ones'.
// - Damage taken: Ring of Destruction's defence table (026582: 32 levels a wrestler, of 32), the mean of each row.
// - Walking speed: how soon each closes the same gap in a two-player match of Ring of Destruction's port.
// - Power: Ring of Destruction has none of its own (each move's damage is the move's); set for balance against the
//   others (a little more for those slower or frailer than their template, less for Ortega, tougher and faster).
#pragma once

#include <cstdint>

namespace cps2recomp::slammast::family {

struct NewWrestler {
    const char *name;
    uint8_t rod;       // Ring of Destruction's number (its record's +31)
    uint8_t templ;     // the Duo wrestler whose moves he plays (Duo's record's +03)
    uint16_t width, height, weight, size; // Duo's table's four (a record's +0FC, +0FE, +100, +102)
    uint16_t taken, speed, power;         // scales of 256: damage taken, walking speed, damage dealt
};

inline constexpr NewWrestler kNewWrestlers[] = {
    // name           rod  templ  width height weight size  taken speed power
    {"Saber",         10,  0,     0x0E, 0x49,  5,     0x29, 248,  195,  269}, // (Biff: 0E 48 6 28)
    {"Black Widow",   11,  1,     0x0E, 0x46,  5,     0x27, 271,  256,  269}, // (Gunloc: 0E 48 6 28)
    {"Wraith",        12,  8,     0x16, 0x55,  8,     0x2F, 249,  189,  269}, // (Jumbo: 16 50 8 2C)
    {"Ortega",        13,  6,     0x1A, 0x52,  7,     0x2D, 237,  315,  230}, // (Grater: 1A 50 6 2C)
};

} // namespace cps2recomp::slammast::family
