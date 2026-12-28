// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The missing strip in a stage's 8-pixel plane (Zangief's fence), as in Super Turbo (games/ssf2t/src/scroll_columns.cpp says
// how it comes about): the new strip's side picked by the way the camera went (0DABBA), while the plane, its offset late
// (the row scroll's early way out, 0DB370), went the other way. The option picks it by where the plane is.
#include "hsf2.h"

#include <cstdio>
#include <cstdlib>

namespace cps2recomp {

namespace {
    constexpr uint32_t kStripPlace = 0x0DABBA;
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
    AddHook(HookAt(kStripPlace), "StripPlace", StripPlace);
    TheGame().features.push_back({"fix_missing_strip", "Advanced", "Fix the missing strip in the stage",
                                  "Fixes the board's occasional fault where a strip of the stage, such as Zangief's fence, "
                                  "shows the wrong part until the camera has moved away and back. Off: as the board does.",
                                  // (as fix_row_scroll_glitch: online the host's for both, as video RAM differs)
                                  kFeatureMatch | kFeatureOwn | kFeatureEnhanced});
}

} // namespace cps2recomp
