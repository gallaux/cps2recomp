// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter II family (sf2, sf2ce, sf2hf, sf2hf_csl, sf2hf_cslr, ssf2, ssf2t):
// Training enhancements inspired by Fightcade 2's ST training mode (peon2/fbneo-training-mode) and
// sf2hf_training_standalone_v11.lua:
//   - Charge meters (per-character, reading real ROM charge thresholds so mods like CSL/CSLR match)
//   - Easy charge moves (1-frame charge for P1, P2, or Both)
//   - Throw hitboxes: Fixed (always-on ROM ground/air/command-grab boxes + range gates + throwable boxes)
//     or Flash on attempt (captures both ground and air throw attempts directly in the 68000 throw test)
//   - Native engine-level Auto-Reversal system (no IPS patch or Lua frameskip lag: uses ST's +0x169
//     reversal engine natively in PlayerStep, and ROM-verified state-machine injection on classic SF2)
//   - Crossup & safe-jump indicators, and dummy projectile spam
#include "training_ext.h"

#include "alternative.h"
#include "fight.h"
#include "session.h"
#include "ssf2t.h"
#include "state.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace cps2recomp {

int WideSide(); // widescreen.cpp

namespace {
    using namespace ssf2t;

    constexpr bool kClassic = (kPlayerSize == 0x300);
    // (kState's: kDown by itself is the stick's down here, machine.h's, which is the number of the jumping state)
    constexpr uint8_t kKnockedDown = ssf2t::kDown;
    // Super Street Fighter II and Super Turbo do a reversal by a flag (+0x169, cleared as a player's step begins: 06AE80 and 0782A2)
    // with the move's number and strength beside it (+0x16A, +0x16B); the classic games have none of it
    constexpr bool kReversalFlag = !kClassic;

    // Classic SF2HF / CSL / CSLR ROM table addresses (verified against stock sf2hf & CSL mods)
    constexpr uint32_t kHfChargeDispatch = 0x015D16; // movea.l d8(pc,d0.w),a0 -> table at 0x015D1E
    constexpr uint32_t kHfThrowTable = 0x08E85C;     // word offsets per char -> {x, y, rx, ry} entries
    // Super Turbo's (read at 0B866A; an old character's in a person's hands at 0B885C). The offsets are read as part of the code
    // (off the program counter: the deciphered program), the boxes as data
    constexpr uint32_t kStThrowTable = 0x0B868C, kStOldThrowTable = 0x0B887E;

    // --- helpers for reading ROM safely ---
    uint8_t Rom8(uint32_t at) {
        return InProgram(at) ? *Program(at) : 0;
    }
    uint16_t Rom16(uint32_t at) {
        return InProgram(at) && InProgram(at + 1) ? static_cast<uint16_t>((Program(at)[0] << 8) | Program(at)[1]) : 0;
    }
    int16_t RomS16(uint32_t at) {
        return static_cast<int16_t>(Rom16(at));
    }
    uint32_t Rom32(uint32_t at) {
        return InProgram(at) && InProgram(at + 3) ? (static_cast<uint32_t>(Rom16(at)) << 16) | Rom16(at + 2) : 0;
    }

    bool HasHfThrowTable() {
        // Verify the ROM has the sf2hf throw table (used by sf2hf, sf2hf_csl, sf2hf_cslr)
        if (!kClassic || !InProgram(kHfThrowTable + 24)) {
            return false;
        }
        // In sf2hf, entry 0 offset is 0x0018 (12 characters * 2 bytes)
        return Rom16(kHfThrowTable) == 0x0018;
    }

    // =========================================================================
    // 1. CHARGE METERS & EASY CHARGE
    // =========================================================================
    struct ChargeMove {
        const char *label;
        uint16_t stateOff;
        uint16_t cntOff;
        uint16_t tapHoldOff; // non-zero for Balrog Turn Punch hold counter
        int defaultThr;
    };

    // Classic SF2 / SF2CE / SF2HF / CSL / CSLR charge moves
    const ChargeMove *ClassicCharges(uint8_t ch, int &count) {
        static constexpr ChargeMove kHonda[] = {{"HB", 0x80, 0x81, 0, 55}, {"SUMO", 0xAA, 0xAB, 0, 55}};
        static constexpr ChargeMove kBlanka[] = {{"ROLL", 0x80, 0x81, 0, 55}, {"VROLL", 0xB0, 0xB4, 0, 55}};
        static constexpr ChargeMove kGuile[] = {{"SB", 0x80, 0x81, 0, 55}, {"FK", 0x86, 0x87, 0, 55}};
        static constexpr ChargeMove kChun[] = {{"SBK", 0x80, 0x81, 0, 55}};
        static constexpr ChargeMove kBison[] = {{"PC", 0x80, 0x81, 0, 55}, {"SK", 0x88, 0x89, 0, 55}, {"HS", 0x91, 0x92, 0, 55}};
        static constexpr ChargeMove kBalrog[] = {
            {"DS-P", 0x80, 0x81, 0, 55}, {"DS-K", 0x88, 0x89, 0, 55}, {"TAP-P", 0xB0, 0xB2, 0xB6, 1}, {"TAP-K", 0xB1, 0xB3, 0xB8, 1}};
        static constexpr ChargeMove kVega[] = {{"ROLL", 0x80, 0x81, 0, 55}, {"FBA", 0x88, 0x89, 0, 55}};
        switch (ch) {
        case 1: count = 2; return kHonda;
        case 2: count = 2; return kBlanka;
        case 3: count = 2; return kGuile;
        case 5: count = 1; return kChun;
        case 8: count = 3; return kBison;
        case 10: count = 4; return kBalrog;
        case 11: count = 2; return kVega;
        default: count = 0; return nullptr;
        }
    }

    // Super SF2 / Super Turbo charge moves (New & Old characters)
    const ChargeMove *SuperCharges(uint8_t ch, bool oldChar, int &count) {
        static constexpr ChargeMove kHondaNew[] = {{"HB", 0x88, 0x89, 0, 44}, {"SUMO", 0x90, 0x91, 0, 44}, {"SUP", 0x94, 0x95, 0, 44}};
        static constexpr ChargeMove kHondaOld[] = {{"HB", 0x80, 0x81, 0, 44}, {"SUMO", 0xAA, 0xAB, 0, 44}};
        static constexpr ChargeMove kBlanka[] = {
            {"ROLL", 0x80, 0x81, 0, 44}, {"VROLL", 0xB0, 0xB4, 0, 44}, {"RROLL", 0xB9, 0xBA, 0, 44}, {"SUP", 0xC1, 0xC2, 0, 44}};
        static constexpr ChargeMove kGuile[] = {{"SB", 0x80, 0x81, 0, 44}, {"FK", 0x86, 0x87, 0, 44}, {"SUP", 0x94, 0x95, 0, 44}};
        static constexpr ChargeMove kChun[] = {
            {"KIKO", 0x80, 0x81, 0, 44}, {"SBK", 0xBF, 0xC0, 0, 44}, {"UPK", 0xBA, 0xBB, 0, 44}, {"SUP", 0xB0, 0xB1, 0, 44}};
        static constexpr ChargeMove kBison[] = {
            {"PC", 0x80, 0x81, 0, 44}, {"SK", 0x88, 0x89, 0, 44}, {"HS", 0x91, 0x92, 0, 44}, {"DEV", 0xAC, 0xAD, 0, 44}};
        static constexpr ChargeMove kBalrog[] = {
            {"DS-P", 0x80, 0x81, 0, 44}, {"DS-K", 0x88, 0x89, 0, 44}, {"BUFF", 0xC0, 0xC1, 0, 44}, {"GND-P", 0xD6, 0xD7, 0, 44}};
        static constexpr ChargeMove kVega[] = {
            {"ROLL", 0x88, 0x89, 0, 44}, {"FBA-K", 0x8C, 0x8D, 0, 44}, {"FBA-P", 0x90, 0x91, 0, 44}, {"SCAR", 0x9D, 0x9E, 0, 44}};
        static constexpr ChargeMove kDeeJay[] = {
            {"SLASH", 0xA6, 0xA7, 0, 44}, {"SOBAT", 0x92, 0x93, 0, 44}, {"MGU", 0x96, 0x97, 0, 44}, {"JK", 0xAB, 0xAC, 0, 44}};
        switch (ch) {
        case 1:
            if (oldChar) {
                count = 2;
                return kHondaOld;
            }
            count = family::kTurbo ? 3 : 2;
            return kHondaNew;
        case 2: count = family::kTurbo ? 4 : 3; return kBlanka;
        case 3: count = family::kTurbo ? 3 : 2; return kGuile;
        case 5: count = family::kTurbo ? 4 : 2; return kChun;
        case 8: count = 4; return kBison;
        case 10: count = family::kTurbo ? 4 : 3; return kBalrog;
        case 11: count = family::kTurbo ? 4 : 3; return kVega;
        case 15: count = family::kTurbo ? 4 : 3; return kDeeJay;
        default: count = 0; return nullptr;
        }
    }

    // Cached ROM-scanned thresholds for classic SF2HF / CSL / CSLR (read once at startup; never mutates during play)
    struct ClassicThresholds {
        bool scanned = false;
        int thr[12][4] = {};
        uint16_t tapLv[7] = {0x79, 0xF1, 0x1E1, 0x3C1, 0x5A1, 0x781, 0x961};
    } g_thr;

    void ScanClassicThresholds() {
        if (g_thr.scanned || !kClassic) {
            return;
        }
        g_thr.scanned = true;
        uint32_t tbl = 0x015D1E;
        if (Rom16(kHfChargeDispatch) == 0x207B) {
            tbl = 0x015D18 + static_cast<int8_t>(Rom8(0x015D19));
        } else {
            return; // not HF/CSL dispatch; keep defaults
        }
        for (int c = 0; c < 12; c++) {
            int n = 0;
            const ChargeMove *list = ClassicCharges(static_cast<uint8_t>(c), n);
            if (!list || n == 0) {
                continue;
            }
            const uint32_t routine = Rom32(tbl + static_cast<uint32_t>(c) * 4) & 0xFFFFFF;
            if (!InProgram(routine)) {
                continue;
            }
            for (int m = 0; m < n; m++) {
                g_thr.thr[c][m] = list[m].defaultThr;
                for (uint32_t o = routine; o < routine + 0xA00 && InProgram(o + 5); o += 2) {
                    // move.b #imm, d16(a6) -> opcode 0x1D7C, high byte 0, low byte thr, disp = cntOff
                    if (Rom16(o) == 0x1D7C && Rom8(o + 2) == 0 && Rom16(o + 4) == list[m].cntOff) {
                        g_thr.thr[c][m] = Rom8(o + 3);
                        break;
                    }
                }
            }
            if (c == 10) {
                int lv = 0;
                for (uint32_t o = routine; o < routine + 0xA00 && InProgram(o + 3) && lv < 7; o += 2) {
                    if (Rom16(o) == 0x0C41) {
                        g_thr.tapLv[lv++] = Rom16(o + 2);
                    }
                }
            }
        }
    }

    void ApplyEasyCharge(int n) {
        const uint32_t player = Player(n);
        if (Ram8(player + kFighting) != 2) {
            return;
        }
        const uint8_t ch = Ram8(player + kCharacter);
        int count = 0;
        const ChargeMove *list = kClassic ? ClassicCharges(ch, count) : SuperCharges(ch, IsOld(player), count);
        for (int i = 0; i < count; i++) {
            if (list[i].tapHoldOff) {
                continue;
            }
            if (Ram8(player + list[i].stateOff) <= 2 && Ram8(player + list[i].cntOff) > 1) {
                SetRam8(player + list[i].cntOff, 1);
            }
        }
    }

    void DrawChargeMeters(std::vector<HudLine> &lines, std::vector<HudBox> &boxes) {
        ScanClassicThresholds();
        const int side = WideSide();
        for (int n = 0; n < 2; n++) {
            const uint32_t player = Player(n);
            if (Ram8(player + kFighting) != 2) {
                continue;
            }
            const uint8_t ch = Ram8(player + kCharacter);
            int count = 0;
            const ChargeMove *list = kClassic ? ClassicCharges(ch, count) : SuperCharges(ch, IsOld(player), count);
            for (int i = 0; i < count; i++) {
                const ChargeMove &m = list[i];
                const int thr = (kClassic && ch < 12 && g_thr.thr[ch][i] > 0) ? g_thr.thr[ch][i] : m.defaultThr;
                const uint8_t st = Ram8(player + m.stateOff);
                const uint8_t cnt = Ram8(player + m.cntOff);
                int prog = 0;
                bool ready = false;
                if (st == 2) {
                    prog = std::max(0, thr - static_cast<int>(cnt));
                } else if (st >= 4) {
                    prog = thr;
                    ready = true;
                }
                const int y = 52 + i * 10;
                const int bx = n == 0 ? side + 8 : side + Video::kWidth - 8 - 54;
                fight::DrawMeter(boxes, bx, y, 54, 4, prog, std::max(1, thr), ready ? 60 : 255, ready ? 235 : 150, ready ? 90 : 30, n == 1);
                char txt[32];
                if (m.tapHoldOff && ready) {
                    const uint16_t held = Ram16(player + m.tapHoldOff);
                    int lv = 0;
                    for (int k = 0; k < 7; k++) {
                        if (held >= g_thr.tapLv[k]) {
                            lv = k + 1;
                        }
                    }
                    snprintf(txt, sizeof(txt), "%s lv%d", m.label, lv);
                } else if (ready) {
                    snprintf(txt, sizeof(txt), "%s READY", m.label);
                } else {
                    snprintf(txt, sizeof(txt), "%s %d/%d", m.label, prog, thr);
                }
                const float lx = n == 0 ? 0.175f : 0.825f;
                const float ly = static_cast<float>(y - 1) / static_cast<float>(Video::kHeight);
                lines.push_back({lx, ly, n == 0 ? -1 : 1, txt, ready ? uint8_t(90) : uint8_t(255), ready ? uint8_t(245) : uint8_t(175),
                                 ready ? uint8_t(110) : uint8_t(70)});
            }
        }
    }

    // =========================================================================
    // 2. ENHANCED THROW HITBOXES (FIXED / FLASH, GROUND + AIR + COMMAND GRABS)
    // =========================================================================
    struct FlashThrow {
        int16_t x = 0, y = 0, rx = 0, ry = 0;
        int16_t ttl = 0;
        bool air = false;
    };

    // =========================================================================
    // 3. NATIVE ENGINE-LEVEL AUTO-REVERSAL SYSTEM
    // =========================================================================
    enum class RevPhase : uint8_t { Idle, Stun, StunWait, Exec };

    struct ExtState {
        FlashThrow flash[2];
        // Auto-reversal state (serialized for rollback determinism)
        RevPhase revPhase = RevPhase::Idle;
        int8_t revMoveIdx = -1; // index into current char's pool, -2 = throw, -3 = recorded, -4 = nothing
        uint8_t revStrength = 0; // 0 light, 1 med, 2 heavy
        bool revIsKd = false;
        bool revOnceDone = false;
        int16_t revExecFrames = 0;
        uint8_t prevState[2] = {};
        uint8_t prevSub[2] = {};
        uint32_t rng = 0x9E3779B9u;
        // Crossup & safe-jump tracking
        bool p1Jumping = false, p1JumpAttacked = false;
        uint8_t p2FaceAtJump = 0;
        int16_t crossupTtl = 0;
        bool p2WasKd = false;
        int16_t p1LandAt = -1;
        int16_t p2WakeAt = -1;
        int16_t safeJumpTtl = 0;
        int16_t safeJumpFrames = 0;
        int32_t frameCount = 0;
        // Projectile spam: frames until the next, and how far its motion on the stick has come (Super Street Fighter II on)
        int16_t projWait = 0;
        int16_t projStep = 0;
        uint8_t projStrength = 0;
    } g_ext;

    uint32_t NextRng() {
        g_ext.rng ^= g_ext.rng << 13;
        g_ext.rng ^= g_ext.rng >> 17;
        g_ext.rng ^= g_ext.rng << 5;
        return g_ext.rng;
    }

    // --- Classic SF2HF / CSL / CSLR special move descriptors ---
    enum class ClassicKind : uint8_t { Motion, Charge, Mash, Kikoken, Spd, Btn3, Teleport, Tap };
    struct ClassicSpecial {
        const char *name;
        ClassicKind kind;
        uint16_t off1, off2;
        uint8_t dir; // bitmask: 1=F, 2=B, 4=D, 8=U
        bool isKick; // false=punch, true=kick
        uint8_t stVal, b3Val;
        bool isBack; // for Dhalsim teleport
    };

    const ClassicSpecial *ClassicSpecials(uint8_t ch, int &count) {
        static constexpr ClassicSpecial kShoto[] = {
            {"Hadouken", ClassicKind::Motion, 0x90, 0, 1, false, 6, 0, false},
            {"Shoryuken", ClassicKind::Motion, 0xA0, 0, 5, false, 6, 0, false},
            {"Tatsumaki", ClassicKind::Motion, 0x98, 0, 2, true, 6, 0, false},
        };
        static constexpr ClassicSpecial kHonda[] = {
            {"Hundred Hand Slap", ClassicKind::Mash, 0, 0, 0, false, 0, 0, false},
            {"Sumo Headbutt", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Sumo Smash", ClassicKind::Charge, 0xAA, 0xAB, 8, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kBlanka[] = {
            {"Electric Thunder", ClassicKind::Mash, 0, 0, 0, false, 0, 0, false},
            {"Rolling Attack", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Vertical Roll", ClassicKind::Charge, 0xB0, 0xB4, 8, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kGuile[] = {
            {"Sonic Boom", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Flash Kick", ClassicKind::Charge, 0x86, 0x87, 8, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kChun[] = {
            {"Kikoken", ClassicKind::Kikoken, 0, 0, 1, false, 0, 0, false},
            {"Spinning Bird Kick", ClassicKind::Charge, 0x80, 0x81, 8, true, 0, 0, false},
            {"Lightning Legs", ClassicKind::Mash, 0, 0, 0, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kZangief[] = {
            {"Spinning Piledriver", ClassicKind::Spd, 0, 0, 0, false, 0, 0, false},
            {"Double Lariat", ClassicKind::Btn3, 0, 0, 0, false, 0, 0, false},
            {"Quick Lariat", ClassicKind::Btn3, 0, 0, 0, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kDhalsim[] = {
            {"Yoga Fire", ClassicKind::Motion, 0x90, 0, 1, false, 4, 6, false},
            {"Yoga Flame", ClassicKind::Motion, 0x98, 0, 1, false, 4, 10, false},
            {"Teleport Fwd", ClassicKind::Teleport, 0, 0, 0, false, 0, 0, false},
            {"Teleport Back", ClassicKind::Teleport, 0, 0, 0, false, 0, 0, true},
        };
        static constexpr ClassicSpecial kBison[] = {
            {"Psycho Crusher", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Scissor Kick", ClassicKind::Charge, 0x88, 0x89, 1, true, 0, 0, false},
            {"Head Stomp", ClassicKind::Charge, 0x91, 0x92, 8, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kSagat[] = {
            {"High Tiger Shot", ClassicKind::Motion, 0x90, 0, 1, false, 4, 6, false},
            {"Low Tiger Shot", ClassicKind::Motion, 0xA0, 0, 1, true, 4, 6, false},
            {"Tiger Uppercut", ClassicKind::Motion, 0x98, 0, 5, false, 4, 6, false},
            {"Tiger Knee", ClassicKind::Motion, 0xA8, 0, 9, true, 4, 6, false},
        };
        static constexpr ClassicSpecial kBalrog[] = {
            {"Dash Straight", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Dash Upper", ClassicKind::Charge, 0x88, 0x89, 1, true, 0, 0, false},
            {"Turn Punch (P)", ClassicKind::Tap, 0xB0, 0xB6, 0, false, 0, 0, false},
            {"Turn Punch (K)", ClassicKind::Tap, 0xB1, 0xB8, 0, true, 0, 0, false},
        };
        static constexpr ClassicSpecial kVega[] = {
            {"Crystal Flash", ClassicKind::Charge, 0x80, 0x81, 1, false, 0, 0, false},
            {"Flying Barcelona", ClassicKind::Charge, 0x88, 0x89, 8, true, 0, 0, false},
            {"Backflip", ClassicKind::Btn3, 0, 0, 0, false, 0, 0, false},
        };
        switch (ch) {
        case 0:
        case 4: count = 3; return kShoto;
        case 1: count = 3; return kHonda;
        case 2: count = 3; return kBlanka;
        case 3: count = 2; return kGuile;
        case 5: count = 3; return kChun;
        case 6: count = 3; return kZangief;
        case 7: count = 4; return kDhalsim;
        case 8: count = 3; return kBison;
        case 9: count = 4; return kSagat;
        case 10: count = 4; return kBalrog;
        case 11: count = 3; return kVega;
        default: count = 0; return nullptr;
        }
    }

    // --- Super Turbo (SSF2T) native reversal descriptors (using +0x169/+0x16A/+0x16B engine) ---
    struct StSpecial {
        const char *name;
        uint8_t id;
        int8_t strengthSet; // 0=none, 1=(0,1,2), 2=(0,2,4), -1=special
        bool isSuper;
    };

    const StSpecial *TurboSpecials(uint8_t ch, int &count) {
        static constexpr StSpecial kRyu[] = {
            {"Hadouken", 0x00, 2, false}, {"Shoryuken", 0x04, 2, false}, {"Tatsumaki", 0x02, 2, false},
            {"Red Hadouken", 0x06, 2, false}, {"Shinku Hadouken", 0x08, 0, true}};
        static constexpr StSpecial kHonda[] = {
            {"Headbutt", 0x00, 2, false}, {"Hundred Hand Slap", 0x02, 2, false}, {"Sumo Smash", 0x04, 2, false},
            {"Oicho Throw", 0x08, 0, false}, {"Double Headbutt", 0x06, 0, true}};
        static constexpr StSpecial kBlanka[] = {
            {"Rolling Attack", 0x00, 1, false}, {"Electric Thunder", 0x02, 1, false}, {"Vertical Roll", 0x04, 1, false},
            {"Rainbow Roll", 0x06, 1, false}, {"Ground Shave Roll", 0x08, 0, true}};
        static constexpr StSpecial kGuile[] = {
            {"Sonic Boom", 0x00, 1, false}, {"Flash Kick", 0x02, 1, false}, {"Double Somersault", 0x04, 0, true}};
        static constexpr StSpecial kKen[] = {
            {"Hadouken", 0x00, 2, false}, {"Shoryuken", 0x04, 2, false}, {"Tatsumaki", 0x02, 2, false},
            {"Crazy Kick", 0x08, 0, false}, {"Shoryureppa", 0x06, 0, true}};
        static constexpr StSpecial kChun[] = {
            {"Kikoken", 0x04, 2, false}, {"Spinning Bird Kick", 0x00, 1, false}, {"Lightning Legs", 0x02, 1, false},
            {"Up Kicks", 0x06, 2, false}, {"Senretsu Kyaku", 0x08, 0, true}};
        static constexpr StSpecial kZangief[] = {
            {"Spinning Piledriver", 0x02, 1, false}, {"Lariat", 0x00, 0, false}, {"Atomic Suplex", 0x04, 1, false},
            {"Banishing Flat", 0x0A, 1, false}, {"Final Atomic Buster", 0x08, 0, true}};
        static constexpr StSpecial kDhalsim[] = {
            {"Yoga Fire", 0x00, 2, false}, {"Yoga Flame", 0x02, 2, false}, {"Yoga Blast", 0x08, 2, false},
            {"Yoga Teleport", 0x04, 2, false}};
        static constexpr StSpecial kBison[] = {
            {"Psycho Crusher", 0x00, 1, false}, {"Scissor Kick", 0x02, 1, false}, {"Head Stomp", 0x04, 1, false},
            {"Devil Reverse", 0x06, 2, false}, {"Knee Press Nightmare", 0x08, 0, true}};
        static constexpr StSpecial kSagat[] = {
            {"High Tiger Shot", 0x00, 2, false}, {"Tiger Uppercut", 0x02, 2, false}, {"Low Tiger Shot", 0x04, 2, false},
            {"Tiger Knee", 0x06, 2, false}, {"Tiger Genocide", 0x08, 0, true}};
        static constexpr StSpecial kBalrog[] = {
            {"Dash Straight", 0x00, 1, false}, {"Dash Upper", 0x02, 1, false}, {"Buffalo Headbutt", 0x06, 1, false},
            {"Turn Punch", 0x04, 1, false}, {"Crazy Buffalo", 0x08, 0, true}};
        static constexpr StSpecial kVega[] = {
            {"Crystal Flash", 0x00, 2, false}, {"Flying Barcelona", 0x02, 2, false}, {"Scarlet Terror", 0x0C, 2, false},
            {"Backflip", 0x04, 0, false}, {"Rolling Izuna Drop", 0x0A, 0, true}};
        static constexpr StSpecial kCammy[] = {
            {"Cannon Spike", 0x00, 2, false}, {"Spiral Arrow", 0x02, 2, false}, {"Spin Knuckle", 0x04, 2, false},
            {"Hooligan", 0x08, 2, false}, {"Spin Drive Smasher", 0x06, 0, true}};
        static constexpr StSpecial kTHawk[] = {
            {"Tomahawk Buster", 0x00, 2, false}, {"Mexican Typhoon", 0x04, 2, false}, {"Double Typhoon", 0x06, 0, true}};
        static constexpr StSpecial kFeiLong[] = {
            {"Rekka Ken", 0x00, 2, false}, {"Flame Kick", 0x02, 2, false}, {"Chicken Wing", 0x06, 2, false},
            {"Rekka Sinken", 0x04, 0, true}};
        static constexpr StSpecial kDeeJay[] = {
            {"Sobat Kick", 0x00, 2, false}, {"Machine Gun Upper", 0x02, 2, false}, {"Air Slasher", 0x04, 2, false},
            {"Jackknife Max", 0x06, 2, false}, {"Sobat Carnival", 0x08, 0, true}};
        switch (ch) {
        case 0: count = 5; return kRyu;
        case 1: count = 5; return kHonda;
        case 2: count = 5; return kBlanka;
        case 3: count = 3; return kGuile;
        case 4: count = 5; return kKen;
        case 5: count = 5; return kChun;
        case 6: count = 5; return kZangief;
        case 7: count = 4; return kDhalsim;
        case 8: count = 5; return kBison;
        case 9: count = 5; return kSagat;
        case 10: count = 5; return kBalrog;
        case 11: count = 5; return kVega;
        case 12: count = 5; return kCammy;
        case 13: count = 3; return kTHawk;
        case 14: count = 4; return kFeiLong;
        case 15: count = 5; return kDeeJay;
        default: count = 0; return nullptr;
        }
    }

    // Super Street Fighter II has no supers and lacks some of Super Turbo's moves. Its numbers are jumped through a table (0717EA),
    // so only the ones its code gives (every write of +0x16A, 0718C2 to 08166C) may be asked for: a bit for each number / 2
    const StSpecial *StSpecials(uint8_t ch, int &count) {
        const StSpecial *const all = TurboSpecials(ch, count);
        if constexpr (family::kTurbo) {
            return all;
        }
        static constexpr uint8_t kThere[16] = {0xF, 0x7, 0xF, 0x3, 0xF, 0x7, 0xF, 0x7, 0xF, 0xF, 0xF, 0x1F, 0x7, 0x5, 0x3, 0x7};
        static StSpecial there[16][5]; // (the same each time: worked out from the tables above alone)
        if (all == nullptr) {
            return nullptr;
        }
        int kept = 0;
        for (int i = 0; i < count; i++) {
            if (!all[i].isSuper && ((kThere[ch] >> (all[i].id / 2)) & 1) != 0) {
                there[ch][kept++] = all[i];
            }
        }
        count = kept;
        return there[ch];
    }

    uint8_t StStrengthByte(int8_t strengthSet, uint8_t strChoice) {
        // strChoice: 0=Light, 1=Medium, 2=Heavy
        if (strengthSet == 0) {
            return 0;
        }
        if (strengthSet == 1) {
            return strChoice;
        }
        return static_cast<uint8_t>(strChoice * 2);
    }

    uint16_t ClassicButtonFor(bool isKick, uint8_t strChoice) {
        if (!isKick) {
            return strChoice == 0 ? kPunch1 : (strChoice == 1 ? kPunch2 : kPunch3);
        }
        return strChoice == 0 ? kKick1 : (strChoice == 1 ? kKick2 : kKick3);
    }

    bool RevTriggerAllows(int trig, bool isKd) {
        if (trig == 0) {
            return false;
        }
        if (trig == 2) {
            return isKd; // Wakeup only
        }
        if (trig == 3) {
            return !isKd; // Non-knockdown only
        }
        return true; // Always (1) or Once (4)
    }

    // Pick a reversal move & strength based on the user's menu choices
    void PickReversal(uint32_t p2) {
        const int moveChoice = FeatureValue("dummy_rev_move"); // 0..3 Spec 1..4, 4 Super, 5 Throw, 6 Recorded, 7 Rand Spec, 8 Rand All
        const int strOpt = FeatureValue("dummy_rev_strength"); // 0 Heavy, 1 Medium, 2 Light, 3 Random
        const bool mixNothing = FeatureOn("dummy_rev_nothing");
        const uint8_t ch = Ram8(p2 + kCharacter);

        int specCount = 0;
        if constexpr (kReversalFlag) {
            StSpecials(ch, specCount);
        } else {
            ClassicSpecials(ch, specCount);
        }

        auto pickStrength = [&]() -> uint8_t {
            if (strOpt == 0) return 2;
            if (strOpt == 1) return 1;
            if (strOpt == 2) return 0;
            return static_cast<uint8_t>(NextRng() % 3);
        };
        g_ext.revStrength = pickStrength();

        if (mixNothing && (NextRng() & 1)) {
            g_ext.revMoveIdx = -4; // Do Nothing (preserves AutoBlock)
            return;
        }

        if (moveChoice <= 3) {
            g_ext.revMoveIdx = specCount > 0 ? static_cast<int8_t>(std::min(moveChoice, specCount - 1)) : -2;
        } else if (moveChoice == 4) { // Super (or last special in classic)
            if constexpr (kReversalFlag) {
                const StSpecial *list = StSpecials(ch, specCount);
                g_ext.revMoveIdx = specCount > 0 ? static_cast<int8_t>(specCount - 1) : -2;
                for (int i = 0; i < specCount; i++) {
                    if (list[i].isSuper) {
                        g_ext.revMoveIdx = static_cast<int8_t>(i);
                        break;
                    }
                }
            } else {
                g_ext.revMoveIdx = specCount > 0 ? static_cast<int8_t>(specCount - 1) : -2;
            }
        } else if (moveChoice == 5) {
            g_ext.revMoveIdx = -2; // Throw
        } else if (moveChoice == 6) {
            g_ext.revMoveIdx = -3; // Recorded slot
        } else if (moveChoice == 7) { // Random special
            g_ext.revMoveIdx = specCount > 0 ? static_cast<int8_t>(NextRng() % static_cast<uint32_t>(specCount)) : -2;
        } else { // Random (all: specials + throw + recorded if present + nothing)
            const int extras = 1 + (session::HasRecording() ? 1 : 0) + 1; // throw + optional rec + nothing
            const int pick = static_cast<int>(NextRng() % static_cast<uint32_t>(specCount + extras));
            if (pick < specCount) {
                g_ext.revMoveIdx = static_cast<int8_t>(pick);
            } else if (pick == specCount) {
                g_ext.revMoveIdx = -2;
            } else if (session::HasRecording() && pick == specCount + 1) {
                g_ext.revMoveIdx = -3;
            } else {
                g_ext.revMoveIdx = -4;
            }
        }
    }

    // Apply classic SF2 state-machine injection + pad inputs for a reversal
    void ApplyClassicReversal(Machine &machine, uint32_t p2, int8_t idx, uint8_t str) {
        const uint8_t ch = Ram8(p2 + kCharacter);
        const bool facesRight = Ram8(p2 + kFacesRight) != 0;
        const uint16_t fwd = facesRight ? kRight : kLeft;
        const uint16_t back = facesRight ? kLeft : kRight;
        uint16_t pad = 0;

        if (idx == -2) {
            // Throw: clear prev-input so HF sees a clean rising edge on recovery
            SetRam16(p2 + family::kButtonsNow, 0);
            SetRam16(p2 + family::kButtonsBefore, 0);
            pad = static_cast<uint16_t>(fwd | kPunch3);
            machine.players[1] = static_cast<uint16_t>((machine.players[1] & ~(kLeft | kRight | kUp | kDown | kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3)) | pad);
            return;
        }
        int count = 0;
        const ClassicSpecial *list = ClassicSpecials(ch, count);
        if (!list || idx < 0 || idx >= count) {
            return;
        }
        const ClassicSpecial &sp = list[idx];
        auto addDir = [&](uint8_t d) {
            if (d & 1) pad |= fwd;
            if (d & 2) pad |= back;
            if (d & 4) pad |= kDown;
            if (d & 8) pad |= kUp;
        };

        SetRam16(p2 + family::kButtonsNow, 0);
        SetRam16(p2 + family::kButtonsBefore, 0);
        switch (sp.kind) {
        case ClassicKind::Motion:
            SetRam8(p2 + sp.off1, sp.stVal);
            SetRam8(p2 + sp.off1 + 1, 20);
            if (sp.b3Val) {
                SetRam8(p2 + sp.off1 + 3, sp.b3Val);
            }
            addDir(sp.dir);
            pad |= ClassicButtonFor(sp.isKick, str);
            break;
        case ClassicKind::Charge:
            SetRam8(p2 + sp.off1, 6);
            SetRam8(p2 + sp.off2, 10);
            addDir(sp.dir);
            pad |= ClassicButtonFor(sp.isKick, str);
            break;
        case ClassicKind::Mash: {
            static constexpr uint16_t kTOff[3] = {0x99, 0x9B, 0x9D};
            static constexpr uint16_t kCOff[3] = {0x9A, 0x9C, 0x9E};
            SetRam8(p2 + 0x96, 2);
            SetRam8(p2 + kTOff[str % 3], 15);
            SetRam8(p2 + kCOff[str % 3], 5);
            SetRam16(p2 + 0x2A8, 0);
            pad |= ClassicButtonFor(sp.isKick, str);
            break;
        }
        case ClassicKind::Kikoken:
            SetRam8(p2 + 0xB0, 10);
            SetRam8(p2 + 0xB1, 20);
            SetRam8(p2 + 0xB2, 20);
            addDir(sp.dir);
            pad |= ClassicButtonFor(false, str);
            break;
        case ClassicKind::Spd:
            SetRam8(p2 + 0x80, 8);
            SetRam8(p2 + 0x82, 10);
            pad |= ClassicButtonFor(false, str);
            break;
        case ClassicKind::Btn3:
            pad |= sp.isKick ? static_cast<uint16_t>(kKick1 | kKick2 | kKick3) : static_cast<uint16_t>(kPunch1 | kPunch2 | kPunch3);
            break;
        case ClassicKind::Teleport:
            SetRam8(p2 + 0xC8, 6);
            SetRam8(p2 + 0xC9, 20);
            SetRam8(p2 + 0xCA, static_cast<uint8_t>(((sp.isBack ? 1 : 0) + (facesRight ? 1 : 0)) & 1));
            pad |= (str == 0) ? static_cast<uint16_t>(kKick1 | kKick2 | kKick3) : static_cast<uint16_t>(kPunch1 | kPunch2 | kPunch3);
            break;
        case ClassicKind::Tap:
            SetRam8(p2 + sp.off1, 4);
            SetRam16(p2 + sp.off2, 0x80);
            break;
        }
        machine.players[1] = static_cast<uint16_t>((machine.players[1] & ~(kLeft | kRight | kUp | kDown | kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3)) | pad);
    }

    // Write Super Turbo's native reversal engine flags (+0x169/+0x16A/+0x16B) directly inside PlayerStep
    void ApplyStReversalInStep(uint32_t p2) {
        if constexpr (!kReversalFlag) {
            return;
        }
        if (g_ext.revPhase != RevPhase::Stun && g_ext.revPhase != RevPhase::Exec) {
            return;
        }
        if (g_ext.revMoveIdx < 0) {
            return;
        }
        const uint8_t ch = Ram8(p2 + kCharacter);
        int count = 0;
        const StSpecial *list = StSpecials(ch, count);
        if (!list || g_ext.revMoveIdx >= count) {
            return;
        }
        const StSpecial &sp = list[g_ext.revMoveIdx];
        const uint8_t strByte = StStrengthByte(sp.strengthSet, g_ext.revStrength);
        // Boxer uses +0x16D as reversal flag; all others use +0x169 (verified in fbneo-training-mode ssf2t.lua)
        SetRam8(p2 + (ch == 10 ? 0x16Du : 0x169u), 1);
        SetRam8(p2 + 0x16A, sp.id);
        SetRam8(p2 + 0x16B, strByte);
        if (ch == 13 && sp.id == 0x00) { // T. Hawk Tomahawk Buster strength mirror
            if (!IsOld(p2)) {
                SetRam8(p2 + 0x90, strByte);
                SetRam8(p2 + 0x8F, strByte);
            } else {
                SetRam8(p2 + 0xA2, strByte);
                SetRam8(p2 + 0xA3, strByte);
            }
        }
    }

    void ClearStReversal(uint32_t p2) {
        if constexpr (kReversalFlag) {
            const uint8_t ch = Ram8(p2 + kCharacter);
            SetRam8(p2 + (ch == 10 ? 0x16Du : 0x169u), 0);
        }
    }

    const char *CurrentReversalLabel(uint32_t p2) {
        static char buf[48];
        const int moveChoice = FeatureValue("dummy_rev_move");
        const uint8_t ch = Ram8(p2 + kCharacter);
        int count = 0;
        if (moveChoice <= 4) {
            if constexpr (kReversalFlag) {
                const StSpecial *list = StSpecials(ch, count);
                int idx = moveChoice == 4 ? count - 1 : std::min(moveChoice, count - 1);
                if (moveChoice == 4) {
                    for (int i = 0; i < count; i++) {
                        if (list[i].isSuper) {
                            idx = i;
                            break;
                        }
                    }
                }
                if (idx >= 0 && idx < count) {
                    snprintf(buf, sizeof(buf), "REV: %s", list[idx].name);
                    return buf;
                }
            } else {
                const ClassicSpecial *list = ClassicSpecials(ch, count);
                const int idx = moveChoice == 4 ? count - 1 : std::min(moveChoice, count - 1);
                if (idx >= 0 && idx < count) {
                    snprintf(buf, sizeof(buf), "REV: %s", list[idx].name);
                    return buf;
                }
            }
        } else if (moveChoice == 5) {
            return "REV: Throw";
        } else if (moveChoice == 6) {
            return "REV: Recorded slot";
        } else if (moveChoice == 7) {
            return "REV: Random special";
        } else {
            return "REV: Random (all)";
        }
        return nullptr;
    }

    // =========================================================================
    // 4. DUMMY PROJECTILE SPAM (FC2 ST "Throw Projectiles")
    // =========================================================================
    // Super Street Fighter II and Super Turbo: the move done on the stick as a player does it (the game's own reversal flag, +0x169,
    // is looked at only as a player gets up or stops reeling, so it throws nothing from standing).
    void ProjectileMotion(Machine &machine, uint32_t p2, bool charged) {
        constexpr uint16_t kStick = kLeft | kRight | kUp | kDown, kButtons = kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3;
        constexpr int kCharge = 70, kMotion = 9, kPress = 3; // (frames: the longest charge and some over; three of each direction)
        constexpr int16_t kLetGo = 24; // (the stick let go after one: forward held into the next motion's down is a dragon punch's)
        const bool right = Ram8(p2 + kFacesRight) != 0;
        const uint16_t forward = right ? kRight : kLeft, back = right ? kLeft : kRight;
        const int before = charged ? kCharge : kMotion, step = g_ext.projStep++;
        uint16_t pad = forward;
        if (step < before) {
            pad = charged ? static_cast<uint16_t>(kDown | back) : step < 3 ? kDown : step < 6 ? static_cast<uint16_t>(kDown | forward) : forward;
        } else {
            pad = static_cast<uint16_t>(forward | (g_ext.projStrength == 0 ? kPunch1 : g_ext.projStrength == 1 ? kPunch2 : kPunch3));
        }
        machine.players[1] = static_cast<uint16_t>((machine.players[1] & ~(kStick | kButtons)) | pad);
        if (g_ext.projStep >= before + kPress) {
            g_ext.projStep = 0;
            g_ext.projWait = std::max<int16_t>(g_ext.projWait, kLetGo);
        }
    }

    void ApplyProjectileSpam(Machine &machine, uint32_t p2) {
        const int mode = FeatureValue("dummy_projectile"); // 0 off, 1 when able, 2 randomly
        if (mode == 0 || !CanAct(p2) || Ram8(p2 + kInAir) != 0) {
            g_ext.projStep = 0;
            return;
        }
        // Projectile characters: Ryu(0), Guile(3), Ken(4), Chun-Li(5), Dhalsim(7), Sagat(9), Dee Jay(15)
        const uint8_t ch = Ram8(p2 + kCharacter);
        if (ch != 0 && ch != 3 && ch != 4 && ch != 5 && ch != 7 && ch != 9 && !(ch == 15 && kCharacters > 12)) {
            return;
        }
        if (!kClassic && g_ext.projStep > 0) {
            ProjectileMotion(machine, p2, ch == 3 || ch == 5 || ch == 15);
            return;
        }
        // Not while one of player 2's is out
        for (int n = 0; n < kThrownRecords; n++) {
            const uint32_t thrown = kThrown + static_cast<uint32_t>(n) * kThrownSize;
            if (Ram8(thrown) == 1 && (0xFF0000u | Ram16(thrown + kThrownOwner)) == p2) {
                return;
            }
        }
        if (g_ext.projWait > 0) {
            g_ext.projWait--;
            return;
        }
        if (mode == 2) {
            g_ext.projWait = static_cast<int16_t>(15 + (NextRng() % 45));
        }
        const uint8_t strength = static_cast<uint8_t>(mode == 2 ? (NextRng() % 3) : 2);
        if constexpr (kClassic) {
            ApplyClassicReversal(machine, p2, 0, strength); // (the first of its list is its projectile)
        } else {
            g_ext.projStrength = strength;
            ProjectileMotion(machine, p2, ch == 3 || ch == 5 || ch == 15);
        }
    }

    // =========================================================================
    // 5. CAPTURE EVERY THROW ATTEMPT (GROUND & AIR) FOR FLASH THROW BOXES
    // =========================================================================
} // namespace

// Called from court.cpp's hook at At(0x004634) (where all throw tests meet, ground and air)
void TrainingExtThrowTest(M68K &c) {
    if (!session::InSession() || FeatureValue("throw_range") != 2) {
        return;
    }
    const uint32_t actor = c.a[6] & 0xFFFFFF;
    const int n = actor == Player(0) ? 0 : actor == Player(1) ? 1 : -1;
    if (n < 0) {
        return;
    }
    const int16_t rx = static_cast<int16_t>(Ram16(actor + kThrowHalfWidth));
    const int16_t ry = static_cast<int16_t>(Ram16(actor + kThrowHalfHeight));
    if (rx > 0 && ry > 0) {
        g_ext.flash[n].x = static_cast<int16_t>(Ram16(actor + kThrowX));
        g_ext.flash[n].y = static_cast<int16_t>(Ram16(actor + kThrowY));
        g_ext.flash[n].rx = rx;
        g_ext.flash[n].ry = ry;
        g_ext.flash[n].air = (Ram8(actor + kState) == kJump || Ram8(actor + kInAir) != 0);
        g_ext.flash[n].ttl = 12; // visible flash for 12 frames
    }
}

// Called from training.cpp's PlayerStep hook (right after ST clears +0x169, before character state dispatch)
void TrainingExtPlayerStep(uint32_t player) {
    if (!session::InSession() || player != Player(1)) {
        return;
    }
    if (FeatureValue("dummy_rev_trigger") > 0) {
        ApplyStReversalInStep(player);
    }
}

// Called from training.cpp's AfterDummy (runs right after fight::Dummy has set machine.players[1])
void TrainingExtAfterDummy(Machine &machine, const fight::DummyView &view) {
    if (!session::InSession() || !view.fighting || !Ram8(Player(1) + kPerson)) {
        return;
    }
    const uint32_t p2 = Player(1);
    const int trig = FeatureValue("dummy_rev_trigger");
    if (trig == 0) {
        if (g_ext.revPhase != RevPhase::Idle) { // (just switched off: with it off nothing of the game's is written)
            ClearStReversal(p2);
        }
        g_ext.revPhase = RevPhase::Idle;
        g_ext.revMoveIdx = -1;
        g_ext.revOnceDone = false;
        ApplyProjectileSpam(machine, p2);
        return;
    }
    if (trig != 4) {
        g_ext.revOnceDone = false;
    }
    if (g_ext.revOnceDone || session::ReplayingRecording()) {
        ClearStReversal(p2);
        return;
    }

    const uint8_t st = Ram8(p2 + kState);
    const uint8_t sub = Ram8(p2 + kStateStep);
    // (after a throw the player gets up for six steps more, in a state of its own. A special move done as a reversal comes out in place of
    // them; a throw or a recording has to wait until they are over, so they are part of the knockdown still. A hit's knockdown has none)
    const bool gettingUp = st == kGettingUp && (g_ext.revPhase == RevPhase::Stun || g_ext.revPhase == RevPhase::StunWait);
    const bool inStun = (st == kReeling || st == kKnockedDown || Ram8(p2 + kHeldBy) == 0xFF || gettingUp);
    const bool curKd = (st == kKnockedDown || Ram8(p2 + kHeldBy) == 0xFF || (st == kReeling && sub >= 4));
    const bool contact = (st == kReeling && sub == 0 && (g_ext.prevState[1] != kReeling || g_ext.prevSub[1] != 0));
    g_ext.prevState[1] = st;
    g_ext.prevSub[1] = sub;

    if (inStun) {
        if (g_ext.revPhase == RevPhase::Idle || contact) {
            g_ext.revIsKd = curKd;
            if (RevTriggerAllows(trig, g_ext.revIsKd)) {
                PickReversal(p2);
                g_ext.revPhase = RevPhase::Stun;
            } else {
                g_ext.revMoveIdx = -1;
                g_ext.revPhase = RevPhase::StunWait;
            }
            g_ext.revExecFrames = 0;
        } else if (curKd && !g_ext.revIsKd) {
            g_ext.revIsKd = true;
            if (RevTriggerAllows(trig, true)) {
                if (g_ext.revPhase == RevPhase::StunWait) {
                    PickReversal(p2);
                    g_ext.revPhase = RevPhase::Stun;
                }
            } else {
                g_ext.revMoveIdx = -1;
                g_ext.revPhase = RevPhase::StunWait;
                ClearStReversal(p2);
            }
        }

        if (g_ext.revPhase == RevPhase::Stun) {
            if (g_ext.revMoveIdx == -4) {
                ClearStReversal(p2); // Do Nothing: leave AutoBlock untouched
            } else if (g_ext.revMoveIdx == -3) {
                ClearStReversal(p2); // Recorded slot: wait for recovery
            } else if (g_ext.revMoveIdx == -2) {
                ClearStReversal(p2);
                // Pause AutoBlock while waiting to throw on recovery
                machine.players[1] &= static_cast<uint16_t>(~(kLeft | kRight | kUp | kDown | kPunch1 | kPunch2 | kPunch3 | kKick1 | kKick2 | kKick3));
            } else if (!kReversalFlag) {
                ApplyClassicReversal(machine, p2, g_ext.revMoveIdx, g_ext.revStrength);
            }
        }
        return;
    }

    // Just exited stun -> transition to execution
    if (g_ext.revPhase == RevPhase::Stun) {
        if (g_ext.revMoveIdx == -4) {
            g_ext.revPhase = RevPhase::Idle;
            if (trig == 4) g_ext.revOnceDone = true;
            return;
        }
        if (g_ext.revMoveIdx == -3) {
            g_ext.revPhase = RevPhase::Idle;
            session::TriggerRecordedReversal(false);
            if (trig == 4) g_ext.revOnceDone = true;
            return;
        }
        g_ext.revPhase = RevPhase::Exec;
        g_ext.revExecFrames = 0;
    } else if (g_ext.revPhase == RevPhase::StunWait) {
        g_ext.revPhase = RevPhase::Idle;
        ClearStReversal(p2);
        return;
    }

    if (g_ext.revPhase == RevPhase::Exec) {
        const bool attacking = (st == kNormal || st == kSpecial || Ram8(p2 + kAttacking) != 0);
        const bool threw = (Ram8(Player(0) + kHeldBy) == 0xFF);
        if (attacking || threw || g_ext.revExecFrames >= 5) {
            g_ext.revPhase = RevPhase::Idle;
            g_ext.revExecFrames = 0;
            ClearStReversal(p2);
            if (trig == 4) g_ext.revOnceDone = true;
            return;
        }
        if (!kReversalFlag || g_ext.revMoveIdx == -2) {
            ApplyClassicReversal(machine, p2, g_ext.revMoveIdx, g_ext.revStrength);
        }
        g_ext.revExecFrames++;
    }
}

// Enhanced throw hitboxes: Fixed (always-on ROM boxes + air throws + command grabs + throwable) OR Flash on attempt
void TrainingExtThrowBoxes(std::vector<fight::StageBox> &boxes) {
    const int mode = FeatureValue("throw_range"); // 0 off, 1 fixed, 2 flash
    if (mode == 0) {
        return;
    }

    auto addThrowable = [&](int n) {
        const uint32_t p = Player(n);
        const uint8_t st = Ram8(p + kState);
        // Not throwable when thrown, hitstun without dizzy, invuln flags, or no hurtbox
        if (st == kKnockedDown || (st == kReeling && !Ram8(p + kStunned)) || Ram8(p + kHeldBy) == 0xFF) {
            return;
        }
        int place = static_cast<int16_t>(Ram16(p + kX));
        if constexpr (family::kTurbo) {
            if (Ram8(p + kThrowableMoved)) {
                const int moved = static_cast<int16_t>(Ram16(p + kThrowableX));
                place += Ram8(p + kFacesRight) ? moved : -moved;
            }
        }
        const int placeW = static_cast<int16_t>(Ram16(p + kThrowableHalfWidth));
        const int placeH = static_cast<int16_t>(Ram16(p + kThrowableY));
        if (placeW > 0) {
            boxes.push_back({fight::BoxKind::Throw, place, static_cast<int16_t>(Ram16(p + kY)) + placeH, placeW, 2,
                             Ram8(p + kInAir) != 0, static_cast<int8_t>(n)});
        }
    };

    if (mode == 2) {
        // Flash on attempt: draw captured ground or air throw box while ttl > 0
        for (int n = 0; n < 2; n++) {
            const FlashThrow &f = g_ext.flash[n];
            if (f.ttl <= 0) {
                continue;
            }
            const uint32_t player = Player(n);
            const int x = static_cast<int16_t>(Ram16(player + kX)) + (Ram8(player + kFacesRight) ? -f.x : f.x);
            const int y = static_cast<int16_t>(Ram16(player + kY)) + f.y;
            boxes.push_back({fight::BoxKind::Throw, x, y, f.rx, f.ry, f.air, static_cast<int8_t>(n)});
            addThrowable(1 - n);
        }
        return;
    }

    // Mode 1: Fixed (always on)
    const bool hfTbl = HasHfThrowTable();
    for (int n = 0; n < 2; n++) {
        const uint32_t player = Player(n);
        if (Ram8(player + kFighting) != 2) {
            continue;
        }
        addThrowable(n);
        const uint8_t ch = Ram8(player + kCharacter);
        const uint8_t st = Ram8(player + kState);
        const bool inJump = (st == kJump);
        const bool airborne = (static_cast<int16_t>(Ram16(player + kY)) > kGround) || (Ram8(player + kInAir) != 0);
        const int px = static_cast<int16_t>(Ram16(player + kX));
        const int py = static_cast<int16_t>(Ram16(player + kY));
        const bool right = Ram8(player + kFacesRight) != 0;

        auto pushRomEntry = [&](uint32_t tbl, int idx, bool isCmd) {
            const uint32_t entry = tbl + static_cast<uint32_t>(ch) * 2;
            if (!InProgram(entry + 1)) {
                return;
            }
            const uint8_t *const offset = family::kTurbo ? ProgramOpcodes(entry) : Program(entry);
            const uint32_t base = tbl + static_cast<uint32_t>((offset[0] << 8) | offset[1]) + static_cast<uint32_t>(idx) * 8;
            if (!InProgram(base + 7)) {
                return;
            }
            const int ox = RomS16(base), oy = RomS16(base + 2);
            const int rx = Rom16(base + 4), ry = Rom16(base + 6);
            if (rx <= 0 || ry <= 0) {
                return;
            }
            const int bx = px + (right ? -ox : ox);
            boxes.push_back({fight::BoxKind::ThrowRange, bx, py + oy, rx, ry, isCmd, static_cast<int8_t>(n)});
        };

        if (hfTbl && ch < 12) {
            if (inJump) {
                // Air throws (verified in sf2hf_training_standalone_v11.lua): Guile 2/3, Chun-Li 1, Vega 1
                if (ch == 3) {
                    pushRomEntry(kHfThrowTable, 2, false);
                    pushRomEntry(kHfThrowTable, 3, false);
                } else if (ch == 5 || ch == 11) {
                    pushRomEntry(kHfThrowTable, 1, false);
                }
            } else if (airborne) {
                // Vega Flying Barcelona air command grab (idx 2)
                if (ch == 11) {
                    pushRomEntry(kHfThrowTable, 2, true);
                }
            } else if (CanAct(player)) {
                pushRomEntry(kHfThrowTable, 0, false);
                if (ch == 6) { // Zangief Spinning Piledriver (idx 11)
                    pushRomEntry(kHfThrowTable, 11, true);
                }
            }
        } else {
            // Super Turbo: the throw on the floor from its table; and in all of these the throw last tried (+64..+6A, which the
            // game puts there as one is tried), a command throw's or one in the air among them
            const int ox = static_cast<int16_t>(Ram16(player + kThrowX));
            const int oy = static_cast<int16_t>(Ram16(player + kThrowY));
            const int rx = static_cast<int16_t>(Ram16(player + kThrowHalfWidth));
            const int ry = static_cast<int16_t>(Ram16(player + kThrowHalfHeight));
            const size_t before = boxes.size();
            if (family::kTurbo && ch < 16 && CanAct(player) && !airborne) {
                pushRomEntry(IsOld(player) ? kStOldThrowTable : kStThrowTable, 0, false);
            }
            if (rx > 0 && ry > 0 && (CanAct(player) || inJump)) {
                const int bx = px + (right ? -ox : ox);
                const bool same = boxes.size() > before && boxes.back().x == bx && boxes.back().y == py + oy &&
                                  boxes.back().halfWidth == rx && boxes.back().halfHeight == ry;
                if (!same) {
                    boxes.push_back({fight::BoxKind::ThrowRange, bx, py + oy, rx, ry, boxes.size() > before || inJump, static_cast<int8_t>(n)});
                }
            }
        }
    }
}

// Called from training.cpp's Hud() every frame during a fight
void TrainingExtHud(Machine &, std::vector<HudLine> &lines, std::vector<HudBox> &boxes) {
    g_ext.frameCount++;
    for (int n = 0; n < 2; n++) {
        if (g_ext.flash[n].ttl > 0) {
            g_ext.flash[n].ttl--;
        }
    }

    // Easy charge moves
    const int easy = FeatureValue("easy_charge"); // 0 off, 1 P1, 2 P2, 3 Both
    if (easy == 1 || easy == 3) {
        ApplyEasyCharge(0);
    }
    if (easy == 2 || easy == 3) {
        ApplyEasyCharge(1);
    }

    // Charge meters
    if (FeatureOn("charge_meter")) {
        DrawChargeMeters(lines, boxes);
    }

    // Active auto-reversal status line
    if (FeatureValue("dummy_rev_trigger") > 0) {
        if (const char *lbl = CurrentReversalLabel(Player(1))) {
            lines.push_back({0.98f, 0.90f, 1, lbl, 120, 235, 255});
        }
    }

    // Crossup & Safe-jump detection (FC2 ST training hints)
    if (FeatureOn("training_hints")) {
        const uint32_t p1 = Player(0), p2 = Player(1);
        const uint8_t s1 = Ram8(p1 + kState), s2 = Ram8(p2 + kState);
        const bool p1Air = (s1 == kJump || Ram8(p1 + kInAir) != 0);
        if (p1Air) {
            if (!g_ext.p1Jumping) {
                g_ext.p2FaceAtJump = Ram8(p2 + kFacesRight);
                g_ext.p1Jumping = true;
                g_ext.p1JumpAttacked = false;
            }
            g_ext.p1JumpAttacked = g_ext.p1JumpAttacked || Ram8(p1 + kAttacking) != 0;
            if ((s2 == kReeling || (s2 == kGuard && Ram8(p2 + kGuarded))) && Ram8(p2 + kHitStop) > 0) {
                if (Ram8(p2 + kFacesRight) != g_ext.p2FaceAtJump) {
                    g_ext.crossupTtl = 90;
                }
            }
        } else {
            if (g_ext.p1Jumping) { // (an empty jump is no safe jump)
                g_ext.p1LandAt = g_ext.p1JumpAttacked ? static_cast<int16_t>(g_ext.frameCount & 0x7FFF) : static_cast<int16_t>(-1);
                g_ext.p1Jumping = g_ext.p1JumpAttacked = false;
            }
        }
        const bool p2Kd = (s2 == kKnockedDown || Ram8(p2 + kHeldBy) == 0xFF);
        if (g_ext.p2WasKd && !p2Kd && CanAct(p2)) {
            g_ext.p2WakeAt = static_cast<int16_t>(g_ext.frameCount & 0x7FFF);
            if (g_ext.p1LandAt >= 0) {
                const int diff = (g_ext.p2WakeAt - g_ext.p1LandAt) & 0x7FFF;
                if (diff >= 0 && diff <= 6) {
                    g_ext.safeJumpTtl = 90;
                    g_ext.safeJumpFrames = static_cast<int16_t>(diff);
                }
            }
        }
        g_ext.p2WasKd = p2Kd;

        if (g_ext.crossupTtl > 0) {
            g_ext.crossupTtl--;
            lines.push_back({0.5f, 0.28f, 0, "CROSSUP!", 80, 235, 255});
        }
        if (g_ext.safeJumpTtl > 0) {
            g_ext.safeJumpTtl--;
            char txt[32];
            snprintf(txt, sizeof(txt), "SAFE JUMP (%df)", static_cast<int>(g_ext.safeJumpFrames));
            lines.push_back({0.5f, 0.34f, 0, txt, 90, 245, 120});
        }
    }
}

void TrainingExtState(Archive &ar) {
    if (ar.version != 0 && ar.version < 24) {
        g_ext = ExtState();
        return;
    }
    ar.Mark(0x54455854); // TEXT
    ar.Pod(g_ext);
}

void RegisterTrainingExt() {
    Game &game = TheGame();
    // Charge meters & easy charge & training hints on Training mode page
    game.features.push_back({"charge_meter", modes::kTraining, "Charge meters",
                             "Shows real-time charge progress bars for charge characters (reads the ROM's charge thresholds)."});
    game.features.push_back({"easy_charge", modes::kTraining, "Easy charge moves",
                             "Allows charge moves to be performed with 1 frame of charge.",
                             0, {"Off", "Player 1", "Player 2", "Both"}, {"off", "p1", "p2", "both"}});
    game.features.push_back({"training_hints", modes::kTraining, "Crossup & safe-jump info",
                             "Displays CROSSUP! when a jump-in flips the opponent's guard, and SAFE JUMP when landing within the safe-jump window."});

    // Reversals subpage under Dummy
    constexpr const char *kRevPage = "Reversals";
    game.pages.push_back({kRevPage, "Dummy", "Automatic frame-perfect reversals for player 2 (specials, throws, or recorded slot)."});
    game.features.push_back({"dummy_rev_trigger", kRevPage, "Auto-reversal",
                             "When player 2 automatically performs a frame-perfect reversal out of stun or knockdown.",
                             0, {"Off", "Always", "Wakeup only", "Non-knockdown", "Once"},
                             {"off", "always", "wakeup", "non_kd", "once"}});
    game.features.push_back({"dummy_rev_move", kRevPage, "Reversal move",
                             "Which move player 2 performs on reversal (the current character's move name is shown on the HUD).",
                             0,
                             {"Special 1", "Special 2", "Special 3", "Special 4", "Super", "Throw", "Recorded slot", "Random special",
                              "Random (all)"},
                             {"spec1", "spec2", "spec3", "spec4", "super", "throw", "recorded", "rand_spec", "rand_all"}});
    game.features.push_back({"dummy_rev_strength", kRevPage, "Reversal strength",
                             "Button strength used for the automatic reversal.",
                             0, {"Heavy", "Medium", "Light", "Random"}, {"heavy", "medium", "light", "random"}});
    game.features.push_back({"dummy_rev_nothing", kRevPage, "Mix with do nothing",
                             "Randomly mixes Do Nothing (keeping AutoBlock active) with the chosen reversal."});

    // Projectile spam on Dummy page
    game.features.push_back({"dummy_projectile", "Dummy", "Throw projectiles",
                             "For projectile characters: player 2 automatically fires projectiles when able or at random intervals.",
                             0, {"Off", "When able", "Randomly"}, {"off", "always", "random"}});

    TrainingAids({"charge_meter", "easy_charge", "training_hints", "dummy_rev_trigger", "dummy_rev_move", "dummy_rev_strength",
                  "dummy_rev_nothing", "dummy_projectile"});
}

} // namespace cps2recomp
