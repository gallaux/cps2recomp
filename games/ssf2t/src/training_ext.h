// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Extended training features for the Street Fighter II family (training_ext.cpp).
#pragma once

#include "fight.h"
#include "game.h"
#include "machine.h"

#include <cstdint>
#include <vector>

namespace cps2recomp {

class Archive;

void RegisterTrainingExt();
void TrainingExtPlayerStep(uint32_t player);
void TrainingExtThrowTest(M68K &c);
void TrainingExtAfterDummy(Machine &machine, const fight::DummyView &view);
void TrainingExtThrowBoxes(std::vector<fight::StageBox> &boxes);
void TrainingExtHud(Machine &machine, std::vector<HudLine> &lines, std::vector<HudBox> &boxes);
void TrainingExtState(Archive &ar);

} // namespace cps2recomp
