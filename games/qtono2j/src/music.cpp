// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Quiz Tonosama no Yabou 2: the custom soundtrack's songs (docs/SOUNDTRACK.md).
#include "game.h"

namespace cps2recomp {

void RegisterMusic() {
    Game &g = TheGame();
    g.songTable = 0x13C4;
    g.songCount = 0x21;
    g.songEntry = 2;
    g.songs = {
        {0x19, "choice", "The choice of a warlord"},
        {0x01, "map_nobunaga", "The map: Oda Nobunaga"},
        {0x02, "map_ieyasu", "The map: Tokugawa Ieyasu"},
        {0x03, "map_shingen", "The map: Takeda Shingen"},
        {0x04, "map_kenshin", "The map: Uesugi Kenshin"},
        {0x05, "map_motonari", "The map: Mori Motonari"},
        {0x06, "map_motochika", "The map: Chosokabe Motochika"},
        {0x08, "map_masamune", "The map: Date Masamune"},
        {0x07, "map_yoshihisa", "The map: Shimazu Yoshihisa"},
        {0x15, "siege", "A castle to attack"},
        {0x16, "siege_strong", "A great warlord's castle to attack"},
        {0x09, "questions_1", "A siege: the first questions"},
        {0x0A, "questions_2", "A siege: from the fourth question"},
        {0x0B, "questions_3", "A siege: from the seventh question"},
        {0x0C, "questions_strong_1", "A great warlord's siege: the first questions"},
        {0x0D, "questions_strong_2", "A great warlord's siege: from the fourth question"},
        {0x0E, "questions_strong_3", "A great warlord's siege: from the seventh question"},
        {0x1A, "won", "A fight won"},
        {0x12, "continue", "Continue?"},
        {0x17, "battle", "A battle is told"},
        {0x0F, "battle_1", "A battle: the first questions"},
        {0x10, "battle_2", "A battle: from the fifth question"},
        {0x11, "battle_3", "A battle: from the eighth question"},
        {0x14, "battle_next", "A battle: the next of the enemy"},
        {0x18, "event", "An event"},
        {0x13, "ending", "The ending"},
        {0x20, "staff", "The staff"},
    };
}

} // namespace cps2recomp
