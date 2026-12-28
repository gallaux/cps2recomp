// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Pokonyan! Balloon: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1106;
    g.songCount = 0x4E;
    g.songEntry = 2;
    g.songs = {
        {0x01, "title", "The title"},
        {0x02, "flight", "The flight"},
        {0x03, "house", "The house"},
    };
}

} // namespace cps2recomp
