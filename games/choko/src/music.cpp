// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Janpai Puzzle Choukou: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x9006;
    g.songCount = 0x9C;
    g.songs = {
        {0x09, "story", "The show: the story and the title"},
        {0x01, "chapter_begins", "A chapter's name, and its tiles dealt"},
        {0x0A, "battle_1", "The battle: a companion's first chapter"},
        {0x0E, "battle_2", "The battle: a companion's second chapter"},
        {0x15, "training_1", "How to play, and the training's even chapters"},
        {0x0F, "training_2", "The training's odd chapters"},
        {0x0B, "all_stops", "An item that stops the sides and the clock"},
        {0x07, "chapter_won", "A chapter won"},
        {0x10, "picture", "The picture after a chapter"},
        {0x03, "choice", "The choice of a companion or a chapter"},
        {0x00, "between", "Between two chapters, and after the name's entry"},
        {0x13, "sides_met", "A chapter lost: the two sides meet"},
        {0x14, "no_pair", "A chapter lost: no pair can go"},
        {0x04, "continue", "Continue?"},
        {0x02, "game_over", "The end of a game, and the name's entry"},
        {0x08, "ranking", "The staff, and the ranking"},
        {0x05, "song_05", "In the sound program, but not heard in play"},
        {0x06, "song_06", "In the sound program, but not heard in play"},
        {0x0C, "song_0c", "In the sound program, but not heard in play"},
        {0x0D, "song_0d", "In the sound program, but not heard in play"},
        {0x11, "song_11", "In the sound program, but not heard in play"},
        {0x12, "song_12", "In the sound program, but not heard in play"},
    };
}

} // namespace cps2recomp
