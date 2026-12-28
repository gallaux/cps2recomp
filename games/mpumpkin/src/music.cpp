// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Magical Pumpkin: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1282;
    g.songCount = 0x0D;
    g.songEntry = 2;
    g.songs = {
        {0x06, "opening", "The opening, and the title"},
        {0x0C, "warnings", "Before a ride"},
        {0x04, "meeting", "The friends meet"},
        {0x07, "village", "The fairies' village"},
        {0x01, "toy_town", "The toy town"},
        {0x03, "dragon_comes", "The dragon comes"},
        {0x08, "dragon_road", "The dragon's road"},
        {0x09, "dragon", "The dragon"},
        {0x0B, "party", "The way home, and the party"},
    };
}

} // namespace cps2recomp
