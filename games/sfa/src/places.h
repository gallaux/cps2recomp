// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The places these sources name in the game's program are Street Fighter Alpha's (sfa). The CPS Changer's Street Fighter Zero
// (games/sfzch) has the same program with its code moved, and builds these sources too: At() gives where the place named is in the
// game being built, from that game's own list (its family.h). For Alpha there is no list: a place is where it is said to be
// (runtime/places_in.h).
#pragma once

#include "family.h"
#include "places_in.h"

#include <cstdint>

namespace sfa {

// A place in the ROM, as Alpha has it
consteval uint32_t At(uint32_t place) {
    return cps2recomp::PlaceIn(family::kPlaces, place);
}

} // namespace sfa
