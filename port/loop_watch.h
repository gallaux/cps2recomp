// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace port {

// Where the window's loop spends its time in an online match. The loop also sends this player's controls, so whatever
// holds it up (the system looking through its devices as one comes or goes, a graphics driver, a busy computer) stops
// the other player's game too, once theirs has run its few frames on guesses. Each turn of the loop is timed by its
// parts; one held up longer than kHeldNs is said in the log with the part that did it, and all are counted for the
// match's report. The game's own waits for the other player are not among them: Netplay counts those.
class LoopWatch {
public:
    enum Part { Events, Game, Sound, Picture, Sleep, kParts };
    static constexpr uint64_t kHeldNs = 50000000;
    static constexpr int kMostSaid = 40; // lines a match: a computer that is always late does not fill the log

    static const char *Name(int part) {
        static const char *const names[kParts] = {"events and controllers", "the game", "sound", "the picture", "waking up"};
        return names[part];
    }

    void Turn(uint64_t now) {
        at = now;
        spent.fill(0);
    }
    // The part just done, to `now`
    void Did(Part part, uint64_t now) {
        spent[part] += now > at ? now - at : 0;
        at = now;
    }
    // Slept, wanting to wake at `due`: only what came after that is time held up
    void Slept(uint64_t due, uint64_t now) {
        spent[Sleep] += now > std::max(due, at) ? now - std::max(due, at) : 0;
        at = now;
    }
    // The turn over. The line for the log, or "" (nothing held it up, or enough has been said)
    std::string Done(uint64_t frame) {
        uint64_t all = 0;
        int worst = 0;
        for (int part = 0; part < kParts; part++) {
            all += spent[part];
            if (spent[part] > spent[worst]) worst = part;
        }
        if (all < kHeldNs) return "";
        times++;
        total += all;
        longest = std::max(longest, all);
        by[worst]++;
        if (times > kMostSaid) return "";
        char line[200];
        snprintf(line, sizeof(line), "online: this computer's game was held up %.0f ms at frame %llu, by %s (%.0f ms)%s", static_cast<double>(all) / 1e6,
                 static_cast<unsigned long long>(frame), Name(worst), static_cast<double>(spent[worst]) / 1e6,
                 times == kMostSaid ? "; no more of these are said, only counted" : "");
        return line;
    }
    void Clear() { *this = LoopWatch{}; }

    int times = 0;                   // turns held up
    uint64_t total = 0, longest = 0; // ... and for how long, ns
    std::array<int, kParts> by{};    // ... by the part that did most of it

private:
    uint64_t at = 0;
    std::array<uint64_t, kParts> spent{};
};

} // namespace port
