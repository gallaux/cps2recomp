// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Punisher's character select (pick.cpp has how a player is made either character). The board's players' screen after
// Start shows the Punisher for player 1 and Nick Fury for player 2, each coming into his box at once. Here it waits first:
// the two pictures stay lit, each player's mark goes from one to the other with the stick, and a button takes who it is
// at; then his own entrance runs in that box, as the board has it. Two may take the same one: they share his box, side by
// side. When all who are in have chosen (or their time is up) the screen goes on for as long as the board's does.
#include "hook_calls.h"
#include "pick.h"

namespace cps2recomp {

namespace {
    using namespace punisher;

    constexpr uint16_t kTime = 10 * 60 - 1, kStay = 0xC7; // (frames: to choose in; the board's screen after)
    constexpr int kAside = 28;                            // how far each of two in a box stands from its middle
    constexpr uint32_t kText = 0x90A000;                  // (the text's map: a column 0x80, a row 4)
    constexpr uint32_t kPads = kVars - 0x24E2;            // each player's stick and buttons, and the frame before's after them
    constexpr uint8_t kRight = 0x01, kLeft = 0x02, kButtons = 0x30;
    constexpr uint16_t kMarkPalette = 0x13, kClockPalette = 0x1E;

    void Tile(int column, int row, uint16_t tile, uint16_t palette) {
        const uint32_t at = kText + static_cast<uint32_t>(column) * 0x80 + static_cast<uint32_t>(row) * 4;
        SetRam16(at, tile);
        SetRam16(at + 2, palette);
    }
    uint16_t Word(uint32_t place) {
        const uint8_t *bytes = Program(place);
        return static_cast<uint16_t>(bytes[0] << 8 | bytes[1]);
    }
    uint16_t Blank() {
        return Word(At(0x003C96) + ' ' * 2); // (the text's table of letters)
    }
    // A player's mark, in the top corner of a character's picture that is on his side: "1P" or "2P" in the big letters of the
    // screen's own words (two tiles by two each)
    void Mark(int seat, int character, bool shown) {
        const int column = 3 + character * 24 + seat * 14;
        const uint16_t letters[] = {static_cast<uint16_t>(0x0E00 + seat * 2), 0x0DAE}; // (1 or 2, P)
        for (int n = 0; n < 8; n++) {
            Tile(column + n / 2, 9 + n % 2, shown ? static_cast<uint16_t>(letters[n / 4] + n / 2 % 2 + n % 2 * 0x10) : Blank(), kMarkPalette);
        }
    }
    // The seconds left, between the pictures, in the digits of the stage's clock (its table: 0AEC9C)
    void Clock(int seconds) {
        for (int n = 0; n < 4; n++) {
            const uint16_t tile = seconds < 0 ? Blank() : Word(At(0x0AEC9C) + static_cast<uint32_t>(seconds * 8 + n * 2));
            Tile(23 + n / 2, 15 + n % 2, tile, kClockPalette);
        }
    }

    int Other(int seat) {
        return 1 - seat;
    }

    // 09C790: the players' screen is ready but for its last few words, before its first frame
    bool Begins(M68K &) {
        if (Picking()) {
            for (int seat = 0; seat < kPlayers; seat++) {
                SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(seat));
                SetRam32(Chooser(seat), 0);
            }
            SetRam8(kChoosing, 1);
            SetRam16(kChooseTime, kTime);
        }
        return false;
    }
    void Chosen(M68K &c, int seat) {
        const int who = CharacterOf(seat);
        const uint32_t record = Player(seat);
        int across = who ? 0x320 : 0x258; // (0 the left box, 1 the right: 09C770, 09C7A2)
        if (Ram8(Chooser(Other(seat))) == kChosen && CharacterOf(Other(seat)) == who) {
            SetRam8(Chooser(seat) + 2, 1); // (who was first has the character's own colours)
            across += kAside;
            SetRam8(Chooser(Other(seat)) + 1, kAside);
        }
        SetRam16(record + 0x20, static_cast<uint16_t>(across));
        SetRam8(record + 0x07, who ? 0 : 1); // (which way he faces)
        SetRam8(Chooser(seat), kChosen);
        Mark(seat, who, true);
        CallKeeping(c, At(0x005B08)); // (Start's sound)
    }
    // 09C7D0: each frame of the screen, D7 those left to it
    bool Chooses(M68K &c) {
        if (!Picking() || Ram8(kChoosing) == 0) {
            return false;
        }
        const uint16_t time = Ram16(kChooseTime);
        bool waiting = false;
        for (int seat = 0; seat < kPlayers; seat++) {
            const uint32_t chooser = Chooser(seat);
            if (Ram8(Player(seat) + kInPlay) == 0) {
                continue;
            }
            if (Ram8(chooser) == kOut) {
                SetRam8(chooser, kAt);
                if (time == 0) {
                    SetRam16(kChooseTime, kTime); // (he came in as the others were done: he has his own time)
                }
            }
            if (Ram8(chooser) == kAt) {
                const uint32_t pad = kPads + static_cast<uint32_t>(seat) * 2;
                const uint8_t pressed = static_cast<uint8_t>(Ram8(pad) & ~Ram8(pad + 1));
                const int now = CharacterOf(seat), to = (pressed & kLeft) ? 0 : (pressed & kRight) ? 1 : now;
                if (to != now) {
                    Mark(seat, now, false);
                    SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(to));
                    CallKeeping(c, At(0x005B10));
                }
                if ((pressed & kButtons) != 0 || Ram16(kChooseTime) == 0) {
                    Chosen(c, seat);
                } else {
                    Mark(seat, to, (Ram16(kChooseTime) & 0x10) != 0 || to != now);
                    waiting = true;
                }
            } else if (const uint8_t aside = Ram8(chooser + 1)) {
                SetRam8(chooser + 1, static_cast<uint8_t>(aside - 2));
                SetRam16(Player(seat) + 0x20, static_cast<uint16_t>(Ram16(Player(seat) + 0x20) - 2));
            }
        }
        if (waiting) {
            const uint16_t left = Ram16(kChooseTime);
            Clock(left / 60);
            SetRam16(kChooseTime, static_cast<uint16_t>(left - 1));
            SetLow16(c.d[7], kStay);
        } else {
            Clock(-1);
            SetRam16(kChooseTime, 0);
        }
        return false;
    }
    // 09C81E: the screen is over. Who has not chosen (he may come in later) is whoever nobody is
    bool Ends(M68K &) {
        if (Picking() && Ram8(kChoosing) != 0) {
            for (int seat = 0; seat < kPlayers; seat++) {
                if (Ram8(Chooser(seat)) != kChosen) {
                    SetRam8(kPicked + static_cast<uint32_t>(seat), static_cast<uint8_t>(1 - CharacterOf(Other(seat))));
                }
                Mark(seat, 0, false);
                Mark(seat, 1, false);
            }
            Clock(-1);
            SetRam8(kChoosing, 0);
        }
        return false;
    }
    // 024BFC: a player's part in the screen: his entrance waits till he has chosen
    bool Enters(M68K &c) {
        const int seat = Picking() && Ram8(kChoosing) != 0 ? SeatOf(c.a[6]) : -1;
        if (seat < 0 || Ram8(Chooser(seat)) == kChosen) {
            return false;
        }
        Return(c);
        return true;
    }
    // 09BF90: which screen comes after a coin: the one with the players, whatever the board's Player select says
    bool Screen(M68K &c) {
        if (!Picking()) {
            return false;
        }
        c.pc = At(0x09C22C);
        return true;
    }
} // namespace

void PickFrame(bool wanted) {
    if (Ram8(kPlayersIn) == 0 && (wanted || Picking())) { // (never on: nothing of the game's memory is touched)
        SetRam8(kPickOn, wanted ? 1 : 0);
        SetRam8(kChoosing, 0);
        for (int seat = 0; seat < kPlayers; seat++) { // (the demonstrations' players are the board's)
            SetRam8(kPicked + static_cast<uint32_t>(seat), wanted ? static_cast<uint8_t>(seat) : 0);
            SetRam32(Chooser(seat), 0);
        }
    }
}

void RegisterSelect() {
    TheGame().features.push_back({"board_character_select", "Board", "Character select",
                                  "The players choose who they are after Start: either can be the Punisher or Nick Fury, and both the "
                                  "same one, the second in other colours. Takes effect with the next game.",
                                  0});
    AddHook(HookAt(At(0x09BF90)), "SelectScreen", Screen);
    AddHook(HookAt(At(0x09C790)), "SelectBegins", Begins);
    AddHook(HookAt(At(0x09C7D0)), "SelectChooses", Chooses);
    AddHook(HookAt(At(0x09C81E)), "SelectEnds", Ends);
    AddHook(HookAt(At(0x024BFC)), "SelectEnters", Enters);
}

} // namespace cps2recomp
