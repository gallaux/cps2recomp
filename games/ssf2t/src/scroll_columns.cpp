// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The Street Fighter II games' missing strip: a 32-pixel strip of a stage's 8-pixel plane (the fence in front of
// Zangief's stage) that shows another part of the stage until the camera has been away and back. The board does it too;
// an option stops it (docs/ARCADE_ACCURACY.md).
//
// The plane's map in video RAM is 512 pixels round. Each time its place across passes a multiple of 32, the game draws
// the one strip coming into view, and picks the side by the way the camera last went (0x24 of the plane's record: 4
// right, 0xC left). The plane goes a little faster than the camera, by an offset the floor's row scroll routine works
// out. That routine keeps four tables, each with the camera's place it was made for, and where the next one is already
// for this place it leaves early, with the offset still the last frame's. The offset is put right a frame or more later,
// and that can move the plane a pixel against the way the camera went. If that pixel is the one over a multiple of 32,
// the strip is drawn on the wrong side; if the plane then goes on that way, the one it needed is never drawn.
//
// The option has the side picked by where the plane is: just past a multiple of 32 it went right, just short of one
// left (it moves far less than 16 a step). Only the map in video RAM differs. On in the Enhanced preset, off in Pure.
#include "ssf2t.h"

#include <cstdio>
#include <cstdlib>

namespace cps2recomp {

namespace {
    using namespace ssf2t;
    constexpr uint32_t kPlaceAcross = 0x06; // (of the plane's record, A6)
    constexpr uint8_t kRight = 0x04, kLeft = 0x0C;

    // The routine that turns the way (D0) into the new strip's place, for both ways across and up
    bool StripPlace(M68K &c) {
        const uint8_t way = c.d[0] & 0x0F;
        if (way != kRight && way != kLeft) {
            return false; // (up or down, or a plane just set up)
        }
        const uint16_t place = Ram16((c.a[6] & 0xFFFFFF) + kPlaceAcross);
        const uint8_t went = (place & 0x1F) < 16 ? kRight : kLeft;
        if (went == way) {
            return false;
        }
        const bool fixed = FeatureOn("fix_missing_strip");
        // (CPS2RECOMP_STRIP_LOG=1: each strip about to be drawn on the wrong side, for the check)
        static const bool log = getenv("CPS2RECOMP_STRIP_LOG") != nullptr;
        if (log) {
            fprintf(stderr, "strip: plane %06X at %04X went %s, the camera %s%s\n", c.a[6] & 0xFFFFFF, place,
                    went == kRight ? "right" : "left", way == kRight ? "right" : "left", fixed ? " (fixed)" : "");
        }
        if (fixed) {
            c.d[0] = (c.d[0] & ~0xFFu) | went;
        }
        return false;
    }
} // namespace

void RegisterScrollColumns() {
    AddHook(HookAt(family::kStripPlace), "StripPlace", StripPlace);
    TheGame().features.push_back({"fix_missing_strip", "Advanced", "Fix the missing strip in the stage",
                                  "Fixes the board's occasional fault where a strip of the stage, such as Zangief's fence, "
                                  "shows the wrong part until the camera has moved away and back. Off: as the board does.",
                                  // (as fix_row_scroll_glitch: online the host's for both, as video RAM differs)
                                  kFeatureMatch | kFeatureOwn | kFeatureEnhanced});
}

} // namespace cps2recomp
