// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Street Fighter Alpha: what the game's CPS Changer version (games/sfzch) has and the arcade board has not, as switches: the
// dramatic battle with any two characters, or with the computer as the partner; Tokoton, its practice; and the choice of which
// opponents a one-player game meets. (The CPS Changer's own program does all of it itself: games/sfzch/src/changer.cpp.)
//
// The dramatic battle. The board's asks for Ryu and Ken (0043AC), and from there on tells the three fighters apart by who they are:
// "is it Ken" for player 2, "is it M. Bison" for the opponent; and it has one set of colours for the pair, Ryu's with Ken's first
// line in it. The Changer's program tells them by their places, and gives player 2 eight sets of its own, 18 to 1F (the stage's own
// pieces', of which this fight's stage has none). The hooks here do as it does, each at the board's test, when the pair is another
// one (AnotherPair); for Ryu and Ken in their own colours the board's code is left alone.
//
// The marks are bytes of the game's own block of variables that it clears but never uses, where the Changer's program has its own:
// so they are in the game's memory, and in its save states.
#include "alternative.h"
#include "battle.h"
#include "court.h"
#include "dramatic.h"
#include "sfa.h"

#include <utility>

namespace cps2recomp {

namespace {
    using namespace sfa;

    constexpr uint32_t kFixedRoute = 0xFFAE4F;  // byte: FF when every opponent but the last is the same one
    constexpr uint32_t kPartner = 0xFFAE50;     // byte: FF while a one-player game is to begin with the dramatic battle; 1 once won
    constexpr uint32_t kFinisher = 0xFFAE51;    // byte: in the dramatic battle, 1 when player 2 landed the last hit
    constexpr uint32_t kAnotherPair = 0xFFAE52; // byte: FF in the dramatic battle of a pair the board does not know
    constexpr uint32_t kFixedOpponent = 0xFFAE54; // byte: who that one is (kTheSame: the player's own character)
    constexpr uint8_t kTheSame = 0xFF;

    constexpr uint32_t kRoute = 0xFFAE21;       // byte: which of a character's eight lists of opponents, times eight (0040F6)
    constexpr uint32_t kRouteList = 0xFF0D2E;   // eight bytes: the list (006FDE)
    constexpr uint32_t kRouteStep = 0xFFAE12;   // word: how far along it the player is (7: the last)
    constexpr uint32_t kHumans = 0xFF81AC;      // byte: bit 0 player 1, bit 1 player 2 (kPlayersChosen)
    constexpr uint32_t kDramatic = 0xFFAE38;    // byte: FF in the dramatic battle
    constexpr uint32_t kDramaticCodes = 0xFFAE49;
    constexpr uint32_t kHiddenChoice = 0xD2;    // a player's byte: chosen with a hidden code (a gauge of one level)
    constexpr uint32_t kSide = 0xA1, kOwner = 0x28; // a record's: 1 on player 2's side; the fighter who threw it (a word)
    constexpr uint8_t kRyu = 0, kKen = 1, kAkuma = 2, kBison = 10, kDan = 12;
    constexpr uint8_t kSecondColours = 0x18, kSecondShocked = 0x1E;

    constexpr uint32_t kPalettes = 0x914000, kSecondPalettes = 0x914300, kPalette = 0x20;
    constexpr uint32_t kFacePalettes = 0x9147A0, kFaceColours = 0x1FECA0, kFaceColoursKick = 0x1FEE40;
    constexpr uint32_t kFadedObjects = 0xFFAE80, kFadedScreens = 0xFFAE84; // longs: which palettes are still to be faded in
    constexpr uint32_t kColours = 0x1E7960, kBisonColours = 0x1E8D60; // (colours.cpp)

    bool NoMode() {
        return !session::InSession() && !BattleMode() && !court::On() && !modes::AttractMode();
    }
    bool Go(M68K &c, uint32_t to) {
        c.pc = to;
        return true;
    }
    uint32_t Record(uint32_t reg) {
        return reg & 0xFFFFFF;
    }
    // M. Bison, as the dramatic battle has him: the third fighter
    bool Third(uint32_t reg) {
        return Record(reg) == Player(2);
    }
    uint32_t Owner(uint32_t reg) {
        return 0xFF0000u | Ram16(Record(reg) + kOwner);
    }
    bool TwoHumans() {
        return Ram8(kHumans) == 3;
    }
    // The dramatic battle is on with a pair the board does not know
    bool AnotherPair() {
        return Ram8(kAnotherPair) && Ram8(kDramatic);
    }
    // One player and the computer against M. Bison
    bool WithComputer() {
        return Ram8(kDramatic) && !TwoHumans() && Ram8(kPartner) == 0xFF;
    }

    // --- how it begins ---

    // 0040FA: a game begins, D0 the list of opponents drawn for it (kept at 0040F6)
    bool GameBegins(M68K &) {
        for (const uint32_t mark : {kFixedRoute, kPartner, kFinisher, kAnotherPair, kFixedOpponent}) {
            if (Ram8(mark)) {
                SetRam8(mark, 0);
            }
        }
        if (!NoMode()) {
            return false;
        }
        if (FeatureOn("dramatic_partner")) {
            SetRam8(kPartner, 0xFF);
        }
        const int route = FeatureValue("route");
        if (route >= 1 && route <= 8) {
            SetRam8(kRoute, static_cast<uint8_t>((route - 1) * 8));
        } else if (route > 8) {
            constexpr uint8_t kOnly[] = {kAkuma, kBison, kDan, kTheSame};
            SetRam8(kFixedRoute, 0xFF);
            SetRam8(kFixedOpponent, kOnly[(route - 9) & 3]);
        }
        return false;
    }

    // 0043AC: a round's set-up, asking whether it is the dramatic battle
    bool DramaticAsked(M68K &c) {
        if (Ram8(kAnotherPair) || Ram8(kPartner)) {
            // (one of ours may have gone before: the board takes its mark away for Ryu and Ken alone, the only two it has it for)
            SetRam8(kDramatic, 0);
            SetRam8(kAnotherPair, 0);
        }
        if (Ram8(kPartner) != 0xFF) {
            if (Ram8(kPartner)) {
                SetRam8(kPartner, 0);
            }
            return false;
        }
        const int human = Ram8(kHumans) == 2 ? 1 : 0;
        const uint32_t player = Player(human), partner = Player(human ^ 1);
        if (TwoHumans() || Ram8(player + kCharacter) != (human ? kKen : kRyu) || Ram8(player + kHiddenChoice) || Ram8(player + kColourChoice)) {
            SetRam8(kPartner, 0);
            return false;
        }
        SetRam8(partner + kCharacter, human ? kRyu : kKen);
        SetRam8(partner + kComputer, 1);
        SetRam8(partner + kColourChoice, 0);
        SetRam16(partner + kOpponent, static_cast<uint16_t>(Player(2)));
        return Go(c, 0x0043DE);
    }
    // 0043B4: two players are in; the board now asks for Ryu and Ken
    bool AnyTwo(M68K &c) {
        if (!dramatic::Wanted()) {
            return false;
        }
        if (Ram8(Player(0) + kCharacter) != kRyu || Ram8(Player(1) + kCharacter) != kKen || Ram8(Player(0) + kColourChoice) ||
            Ram8(Player(1) + kColourChoice)) {
            SetRam8(kAnotherPair, 0xFF);
        }
        return Go(c, 0x0043D4);
    }
    // 004416: both put in their first colours
    bool OwnColours(M68K &c) {
        return AnotherPair() && Go(c, 0x004422);
    }

    // --- the colours ---

    // 01103C (0111F4), and 01123A (0113D8) with the brightness, the words' top four bits, full: the objects' colours
    void PutColours(M68K &c, uint32_t to, uint32_t from, uint32_t sets, bool bright) {
        for (uint32_t at = 0; at < sets * kPalette; at += 2) {
            c.bus.Write16(to + at, static_cast<uint16_t>(c.bus.Read16(from + at) | (bright ? 0xF000 : 0)));
        }
    }
    bool PairColours(M68K &c, bool bright) {
        if (!AnotherPair()) {
            return false;
        }
        for (int n = 0; n < 2; n++) {
            const uint32_t set = Ram8(Player(n) + kCharacter) * 0x200u + (Ram8(Player(n) + kColourChoice) ? 0x100u : 0);
            PutColours(c, n ? kSecondPalettes : kPalettes, kColours + set, n ? 7 : 8, bright); // (1F stays the shadows')
        }
        PutColours(c, kPalettes + 8 * kPalette, kBisonColours, 8, bright);
        for (uint32_t at = 0; at < 4; at += 2) {
            SetRam16(kFadedObjects + at, bright ? 0 : 0xFFFF);
            if (bright) {
                SetRam16(kFadedScreens + at, 0);
            }
        }
        Return(c);
        return true;
    }
    // 011144 and, bright, 01133E: the colours of the panel's faces
    bool FaceColours(M68K &c, bool bright) {
        if (!AnotherPair()) {
            return false;
        }
        for (uint32_t n = 0; n < 3; n++) {
            const uint32_t player = Player(static_cast<int>(n));
            const uint32_t faces = Ram8(player + kColourChoice) ? kFaceColoursKick : kFaceColours;
            PutColours(c, kFacePalettes + n * kPalette, faces + Ram8(player + kCharacter) * kPalette, 1, bright);
        }
        Return(c);
        return true;
    }
    // A place that puts player 2 back in its colours: `set` for another pair's, then on at `to`. (Also reached for M. Bison, whose
    // colours the board's code has just put in.)
    bool SecondIn(M68K &c, uint8_t set, uint32_t to) {
        if (!AnotherPair()) {
            return false;
        }
        if (!Third(c.a[6])) {
            SetRam8(Record(c.a[6]) + kColourSet, set);
        }
        return Go(c, to);
    }
    // 03C556: a fighter's flash, D0 its line (0-7) of the fighter's own eight
    bool Flash(M68K &c) {
        const uint32_t player = Record(c.a[6]);
        if (!AnotherPair() || Third(player) || !Ram8(player + kSide)) {
            return false;
        }
        const uint8_t line = c.d[0] & 7;
        SetRam8(player + kColourSet, static_cast<uint8_t>(kSecondColours + (line == 7 ? 1 : line)));
        return Go(c, 0x03C560);
    }
    // 006DA0: the picture darkened for a super, but for who does it: the pair are left out together, player 2's colours too
    bool Darkened(M68K &c) {
        if (AnotherPair() && (Ram8(Player(0) + 0x13D) || Ram8(Player(1) + 0x13D))) {
            c.a[1] = kSecondPalettes + 7 * kPalette;
            c.d[7] = 0;
            return Go(c, 0x006DA2);
        }
        return false;
    }

    // --- the fight ---

    // 0101AA, 010556: whose a thrown thing is
    bool ThrownAt(M68K &c) {
        return AnotherPair() && Go(c, Third(Owner(c.a[6])) ? 0x0101B2 : 0x0101C4);
    }
    bool ThrownBy(M68K &c) {
        return AnotherPair() && Go(c, Third(Owner(c.a[6])) ? 0x01058A : 0x01055E);
    }
    // 010568: player 1's or player 2's (its byte +2: who threw it, by character)
    bool ThrownSide(M68K &c) {
        return AnotherPair() && Go(c, Ram8(Record(c.a[6]) + kSide) ? 0x01056E : 0x01058A);
    }
    // 00FF82: two thrown things meet; the pair's own go through each other
    bool ThrownMeet(M68K &c) {
        return AnotherPair() && Go(c, Third(Owner(c.a[6])) || Third(Owner(c.a[1])) ? 0x00FFB2 : 0x00FFF6);
    }
    // 01CDF8: where player 2 stands as a round begins, by player 1
    bool SecondStands(M68K &c) {
        return AnotherPair() && Go(c, !Third(c.a[6]) && Ram8(Record(c.a[6]) + kSide) == 1 ? 0x01CE00 : 0x01CE12);
    }

    // --- how it ends ---

    // 00FAC6 (A0) and 021164 (A6): the last hit, whose character is kept (FFAE4B). Which of the two is what the board means by it
    // where it then asks for Ryu: with another pair, the mark says.
    void Finished(uint32_t by) {
        if (AnotherPair()) {
            SetRam8(kFinisher, Record(by) == Player(1) ? 1 : 0);
        }
    }
    bool SecondFinished(M68K &c, uint32_t second, uint32_t first) {
        return AnotherPair() && Go(c, Ram8(kFinisher) ? second : first);
    }
    // 006222: the words of the winner: the board has some of the dramatic battle's own, for Ryu, Ken and M. Bison
    bool WinnersWords(M68K &c) {
        if (!AnotherPair()) {
            return false;
        }
        SetLow8(c.d[0], Ram8(0xFFAE4B) * 16u + Ram8(0xFF0D23));
        return Go(c, 0x00622A);
    }
    // 004CBE: the round's winner about to be kept, A0 player 1 and A2 player 2: the computer's partner never is
    bool RoundWinner(M68K &c) {
        if (WithComputer() && Ram8(Player(0) + kComputer)) {
            std::swap(c.a[0], c.a[2]);
        }
        return false;
    }
    // 00520A: the dramatic battle is over, A0 the winner's: M. Bison's is the end of the game (00524C); the pair then fight each
    // other (005214), or the one player goes on to the first of the opponents
    bool Over(M68K &c) {
        const uint32_t winner = Record(c.a[0]);
        if (!WithComputer()) {
            return AnotherPair() && Go(c, Third(winner) ? 0x00524C : 0x005214);
        }
        if (Third(winner)) {
            return Go(c, 0x00524C); // (and a game continued with the same character fights it again)
        }
        SetRam8(kPartner, 1);
        const int human = winner == Player(1) ? 1 : 0;
        const uint32_t other = Player(human ^ 1);
        SetRam8(0xFF818F, 1);
        SetRam8(0xFF81B6, 0);
        SetRam8(0xFF81B8, 0);
        SetRam8(kDramaticCodes, 0);
        SetRam8(winner + 0xA0, 2);
        // (as 00702E chooses the next, from the start of the list)
        const uint8_t next = Ram8(kRouteList);
        SetRam16(kRouteStep, 0);
        SetRam8(other + kCharacter, next);
        SetRam16(kStage, static_cast<uint16_t>(next * 2));
        return Go(c, 0x005246);
    }

    // --- the panel ---

    // 01890C: the pair's face, the two in turn (FF3CEE), which the board has as Ryu's and Ken's. On to the routine that draws a
    // fighter's own (016B8A: A1 where, D1 a column on, D2 its colours, A6 whose)
    bool Face(M68K &c) {
        if (!AnotherPair()) {
            return false;
        }
        const bool second = Ram8(0xFF3CEE) != 0;
        c.a[1] = 0x908190;
        c.d[1] = 0xFFFFFF80;
        SetLow16(c.d[2], second ? 0x3E : 0x3D);
        c.a[6] = 0xFF0000 | (Player(second ? 1 : 0) & 0xFFFF);
        return Go(c, 0x016B8A);
    }
    // 018936 and 018948: the pair's names, one after the other: the first by the board's own lines, which go on where it ends (A1);
    // 016C0A draws one (A0 its letters, D0 and D6 how many)
    void Name(M68K &c, int player) {
        const uint32_t names = Ram16(0xFF8190) ? 0x016DF4 : 0x016DC0; // (the region: Japan's names or the others')
        const uint32_t name = names + c.bus.Read16(names + Ram8(Player(player) + kCharacter) * 2u);
        const uint16_t letters = c.bus.Read16(name);
        SetLow16(c.d[0], letters);
        SetLow16(c.d[6], letters);
        c.a[0] = name + 2;
    }
    bool FirstName(M68K &c) {
        if (!AnotherPair()) {
            return false;
        }
        c.a[1] = 0x908020;
        Name(c, 0);
        c.Push32(0x018948);
        return Go(c, 0x016C0A);
    }
    bool SecondName(M68K &c) {
        if (!AnotherPair()) {
            return false;
        }
        Name(c, 1);
        return Go(c, 0x016C0A);
    }

    // --- the opponents ---

    // 007004: a list of opponents has been taken, A0 the player: the same one all along it but for the last
    bool ListTaken(M68K &c) {
        if (Ram8(kFixedRoute)) {
            const uint8_t only = Ram8(kFixedOpponent);
            for (uint32_t n = 0; n < 7; n++) {
                SetRam8(kRouteList + n, only == kTheSame ? Ram8(Record(c.a[0]) + kCharacter) : only);
            }
        }
        return false;
    }
    // 0070A2: whether the match is the hidden one with Akuma: the last, for who has met nobody else
    bool HiddenFight(M68K &c) {
        return Ram8(kFixedRoute) && Ram8(kFixedOpponent) == kAkuma && Ram16(kRouteStep) == 7 && !TwoHumans() && Go(c, 0x0070F2);
    }
    // 004378: the match's fighters are known: the computer in the player's own character takes the other colours
    bool OtherColours(M68K &) {
        const int human = Ram8(kHumans) == 2 ? 1 : 0;
        const uint32_t player = Player(human), computer = Player(human ^ 1);
        if (Ram8(kFixedRoute) && !TwoHumans() && Ram8(player + kCharacter) == Ram8(computer + kCharacter)) {
            SetRam8(computer + kColourChoice, Ram8(player + kColourChoice) ^ 1);
        }
        return false;
    }
} // namespace

// Tokoton is on for the fight being played (cheats.cpp holds the clock, the health and the gauges)
bool Tokoton() {
    return sfa::family::kExtras && FeatureOn("tokoton") && NoMode();
}

void RegisterExtras() {
    Game &game = TheGame();
    game.features.push_back({"dramatic_partner", modes::kModes, "Dramatic battle, one player",
                             "A one-player game with Ryu or Ken, in his own colours, begins with the two of them against M. Bison, the "
                             "computer playing the other. From the game's CPS Changer version; not with the Alpha EX patch, which has its own.",
                             kFeatureMatch | kFeatureOwn});
    game.features.push_back({"tokoton", modes::kModes, "Tokoton",
                             "Practice from the game's CPS Changer version: neither the clock nor anybody's health goes down, and the "
                             "gauges are full. A fight lasts until this is off again, or the game is reset.",
                             kFeatureMatch | kFeatureOwn});
    game.features.push_back({"route", "Game", "Opponents",
                             "Which opponents a one-player game meets: one of the eight lists each character has, of which the board draws "
                             "one, or the same opponent up to the last fight. From the game's CPS Changer version (not with the Alpha EX patch). "
                             "Taken as a game begins.",
                             kFeatureMatch | kFeatureOwn,
                             {"The board's choice", "List 1", "List 2", "List 3", "List 4", "List 5", "List 6", "List 7", "List 8",
                              "Akuma only", "M. Bison only", "Dan only", "Your own character"}});
    // Alpha EX (a patched set) has a dramatic battle of its own, for more than Ryu and Ken, made at these same places
    if (PatchedSet().rfind("sfaexu", 0) == 0) {
        return;
    }
    AddHook(HookAt(sfa::At(0x0040FA)), "GameBegins", GameBegins);
    AddHook(HookAt(sfa::At(0x0043AC)), "DramaticAsked", DramaticAsked);
    AddHook(HookAt(sfa::At(0x0043B4)), "AnyTwo", AnyTwo);
    AddHook(HookAt(sfa::At(0x004416)), "OwnColours", OwnColours);
    AddHook(HookAt(sfa::At(0x01103C)), "PairColours", [](M68K &c) { return PairColours(c, false); });
    AddHook(HookAt(sfa::At(0x01123A)), "PairColoursBright", [](M68K &c) { return PairColours(c, true); });
    AddHook(HookAt(sfa::At(0x011144)), "FaceColours", [](M68K &c) { return FaceColours(c, false); });
    AddHook(HookAt(sfa::At(0x01133E)), "FaceColoursBright", [](M68K &c) { return FaceColours(c, true); });
    AddHook(HookAt(sfa::At(0x006DA0)), "Darkened", Darkened);
    AddHook(HookAt(sfa::At(0x03C556)), "Flash", Flash);
    // (player 2's colours: after a hit, thrown, struck by lightning, getting up...)
    AddHook(HookAt(sfa::At(0x01D818)), "SecondIn1", [](M68K &c) { return SecondIn(c, kSecondColours, 0x01D826); });
    AddHook(HookAt(sfa::At(0x01DA7C)), "SecondIn2", [](M68K &c) { return SecondIn(c, kSecondShocked, 0x01DA8A); });
    AddHook(HookAt(sfa::At(0x01DAC4)), "SecondIn3", [](M68K &c) { return SecondIn(c, kSecondColours, 0x01DAD2); });
    AddHook(HookAt(sfa::At(0x01DB60)), "SecondIn4", [](M68K &c) {
        return Ram8(Record(c.a[6]) + kSide) && SecondIn(c, kSecondColours, 0x021AA4);
    });
    AddHook(HookAt(sfa::At(0x01DF46)), "SecondIn5", [](M68K &c) { return SecondIn(c, kSecondColours, 0x01DF54); });
    AddHook(HookAt(sfa::At(0x01E888)), "SecondIn6", [](M68K &c) { return SecondIn(c, kSecondColours, 0x01E896); });
    AddHook(HookAt(sfa::At(0x021634)), "SecondIn7", [](M68K &c) { return SecondIn(c, kSecondColours, 0x021642); });
    AddHook(HookAt(sfa::At(0x02DD74)), "SecondIn8", [](M68K &c) {
        if (AnotherPair() && Ram8(Record(c.a[6]) + kSide) && !Third(c.a[6])) {
            SetRam8(Record(c.a[6]) + kColourSet, kSecondColours);
        }
        return false;
    });
    AddHook(HookAt(sfa::At(0x01EE9A)), "SecondBegins", [](M68K &) {
        if (AnotherPair()) {
            SetRam8(Player(1) + kColourSet, kSecondColours);
        }
        return false;
    });
    // (the board gives the pair's effects the first line, right for its two)
    AddHook(HookAt(sfa::At(0x03935A)), "Effect1", [](M68K &c) { return AnotherPair() && Go(c, 0x03936C); });
    AddHook(HookAt(sfa::At(0x0493EE)), "Effect2", [](M68K &c) { return AnotherPair() && Go(c, 0x0493F4); });
    // (a super's trail of images: none for M. Bison, whose fight the board has it from)
    AddHook(HookAt(sfa::At(0x042D7C)), "Trail", [](M68K &c) { return AnotherPair() && Go(c, Third(c.a[6]) ? 0x042E24 : 0x042D84); });
    // "is it M. Bison": the hits kept apart for each who lands them, his coming in, his waiting for it
    AddHook(HookAt(sfa::At(0x00F4FC)), "Bison1", [](M68K &c) { return AnotherPair() && Go(c, Third(c.a[1]) ? 0x00F504 : 0x00F51A); });
    AddHook(HookAt(sfa::At(0x00F6A6)), "Bison2", [](M68K &c) { return AnotherPair() && Go(c, Third(c.a[1]) ? 0x00F6AE : 0x00F6C6); });
    AddHook(HookAt(sfa::At(0x01CD80)), "Bison3", [](M68K &c) { return AnotherPair() && Go(c, Third(c.a[6]) ? 0x01CD88 : 0x01CD92); });
    AddHook(HookAt(sfa::At(0x032AB2)), "Bison4", [](M68K &c) { return AnotherPair() && Go(c, Third(c.a[6]) ? 0x032AB8 : 0x032ABE); });
    AddHook(HookAt(sfa::At(0x01CDF8)), "SecondStands", SecondStands);
    AddHook(HookAt(sfa::At(0x00FF82)), "ThrownMeet", ThrownMeet);
    AddHook(HookAt(sfa::At(0x0101AA)), "ThrownAt", ThrownAt);
    AddHook(HookAt(sfa::At(0x010556)), "ThrownBy", ThrownBy);
    AddHook(HookAt(sfa::At(0x010568)), "ThrownSide", ThrownSide);
    AddHook(HookAt(sfa::At(0x00FAC6)), "Finished", [](M68K &c) {
        Finished(c.a[0]);
        return false;
    });
    AddHook(HookAt(sfa::At(0x021164)), "FinishedThrow", [](M68K &c) {
        Finished(c.a[6]);
        return false;
    });
    AddHook(HookAt(sfa::At(0x016CB6)), "Bonus", [](M68K &c) { return SecondFinished(c, 0x016CBC, 0x016CC0); });
    AddHook(HookAt(sfa::At(0x006914)), "Bonus2", [](M68K &c) { return SecondFinished(c, 0x00691A, 0x00691E); });
    AddHook(HookAt(sfa::At(0x006222)), "WinnersWords", WinnersWords);
    AddHook(HookAt(sfa::At(0x00520A)), "Over", Over);
    AddHook(HookAt(sfa::At(0x004CBE)), "RoundWinner", RoundWinner);
    AddHook(HookAt(sfa::At(0x01890C)), "Face", Face);
    AddHook(HookAt(sfa::At(0x018936)), "FirstName", FirstName);
    AddHook(HookAt(sfa::At(0x018948)), "SecondName", SecondName);
    // (no score for the computer's partner)
    AddHook(HookAt(sfa::At(0x018858)), "SecondScore", [](M68K &c) { return WithComputer() && Ram8(Player(1) + kComputer) && Go(c, 0x01886C); });
    AddHook(HookAt(sfa::At(0x018870)), "FirstScore", [](M68K &c) { return WithComputer() && Ram8(Player(0) + kComputer) && Go(c, 0x018884); });
    // The computer's partner: the levels the two computer players fight at, as the board's dramatic battle has them, and not
    // worked out again (01C03C); the hits counted for the player who is there
    AddHook(HookAt(sfa::At(0x01BFA0)), "PartnerLevel", [](M68K &c) { return WithComputer() && Go(c, 0x01C028); });
    AddHook(HookAt(sfa::At(0x01C03C)), "PartnerLevelKept", [](M68K &c) { return WithComputer() && Go(c, 0x01C058); });
    AddHook(HookAt(sfa::At(0x004EC6)), "PartnerHits", [](M68K &c) {
        if (WithComputer() && Ram8(Player(0) + kComputer)) {
            c.a[6] = 0xFF0000 | static_cast<uint16_t>(Player(1));
        }
        return false;
    });
    AddHook(HookAt(sfa::At(0x007004)), "ListTaken", ListTaken);
    AddHook(HookAt(sfa::At(0x006FC4)), "NotFought", [](M68K &c) { return Ram8(kFixedRoute) && Go(c, 0x006FC8); });
    AddHook(HookAt(sfa::At(0x007086)), "NotFoughtNext", [](M68K &c) { return Ram8(kFixedRoute) && Go(c, 0x00708A); });
    AddHook(HookAt(sfa::At(0x0070A2)), "HiddenFight", HiddenFight);
    AddHook(HookAt(sfa::At(0x004378)), "OtherColours", OtherColours);
}

} // namespace cps2recomp
