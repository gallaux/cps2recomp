// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Puchi Monster: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x1C82;
    g.songCount = 0x0C;
    g.songEntry = 2;
    g.songs = {
        {0x01, "opening", "The opening, and the title"},
        {0x02, "choice", "The choice of a game"},
        {0x03, "race", "The race"},
        {0x04, "tug_of_war", "The tug of war"},
        {0x05, "ball_toss", "The ball toss"},
        {0x06, "lost", "A game lost"},
        {0x07, "won", "A game won"},
        {0x09, "roulette", "The roulette"},
        {0x0A, "roulette_stops", "The roulette stops"},
        {0x0B, "medals", "The medals it gives"},
        {0x08, "rankings", "The rankings"},
    };
}

} // namespace cps2recomp
