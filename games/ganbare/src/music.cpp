// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Ganbare! Marine Kun: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1C82;
    g.songCount = 0x07;
    g.songEntry = 2;
    g.songs = {
        {0x01, "opening", "The opening, and the title"},
        {0x02, "how_to_play", "How to play"},
        {0x03, "sea", "The sea"},
        {0x06, "won", "A ship sunk"},
        {0x04, "crocodile", "The great crocodile"},
        {0x05, "crocodile_over", "The great crocodile gone"},
    };
}

} // namespace cps2recomp
