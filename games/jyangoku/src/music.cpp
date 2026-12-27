// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Jyangokushi: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x9006;
    g.songCount = 0x219;
    g.songs = {
        {0x0C, "capcom", "The maker's name"},
        {0x01, "story", "The show: the story and the title"},
        {0x02, "map", "The map: a ruler, then a province to attack"},
        {0x07, "match_army", "A match against another ruler's army"},
        {0x08, "match_general", "A match against a general"},
        {0x09, "match_people", "A match against a province's people"},
        {0x0D, "great_hand", "A great hand won"},
        {0x0A, "match_won", "A match won"},
        {0x03, "continue", "Continue?"},
        {0x04, "game_over", "The end of a game"},
        {0x0B, "ending", "The ending, and the staff"},
        {0x05, "ranking", "The ranking"},
        {0x06, "song_06", "In the sound program, but not heard in play"},
    };
}

} // namespace cps2recomp
