// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Sound page's Soundtrack and its volume: one list of the board's music, the player's own files (port/soundtrack.h)
// and each CPS+ pack (third_party/cpsplus2_audio.h), kept in settings.ini by name:
//
//   soundtrack_id = original | auto | mine | mine-shuffled | r<recording>
//   soundtrack_volume_id = 150 ... 10 | silent
//
// auto is a player who has chosen none, which the Enhanced preset has: their own music when there is any, else the first
// pack, else the board's. The menu doesn't offer it: its row shows what it came to. Kept as a name of its own so that a
// preset written down as Custom (recomp::SetFeature) is not taken for a choice, and a pack added later still starts.
//
// Before, the player's own music and the packs had a row and a volume each: CarryOver makes those settings over.
// Nothing here reads a file but the settings, so that tools/check_soundtrack_settings.cpp can check all of it.
#pragma once

#include "../recomp-common/settings.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

namespace cps2recomp::soundtrack_choice {

inline constexpr const char *kName = "soundtrack", *kVolume = "soundtrack_volume";

// The choices every game has, in the list's order (kAutomatic is 1, what a feature on in Enhanced is there); the packs after
enum { kOriginal = 0, kAutomatic = 1, kMine = 2, kMineShuffled = 3, kPacks = 4 };
inline constexpr const char *kIds[] = {"original", "auto", "mine", "mine-shuffled"};
inline constexpr const char *kTitles[] = {"Original", "Automatic", "My music", "My music, shuffled"};

inline std::string PackId(unsigned long long recording) {
    return "r" + std::to_string(recording);
}

// The volumes, the usual one first as a feature's is; and in order of loudness, for the menu's slider. The first eleven are
// what the player's own music had before, the rest the packs'
struct Volume {
    const char *title, *id;
    int percent;
};
inline constexpr Volume kVolumes[] = {{"100%", "100", 100}, {"90%", "90", 90},    {"80%", "80", 80},    {"70%", "70", 70}, {"60%", "60", 60},
                                      {"50%", "50", 50},    {"40%", "40", 40},    {"30%", "30", 30},    {"20%", "20", 20}, {"10%", "10", 10},
                                      {"Off", "silent", 0}, {"125%", "125", 125}, {"150%", "150", 150}, {"75%", "75", 75}};
inline constexpr int kLoudestFirst[] = {12, 11, 0, 1, 2, 13, 3, 4, 5, 6, 7, 8, 9, 10};
static_assert(std::size(kLoudestFirst) == std::size(kVolumes));

inline int VolumePercent(int value) {
    return value >= 0 && value < static_cast<int>(std::size(kVolumes)) ? kVolumes[value].percent : 100;
}
inline int VolumeAt(int place) {
    return kLoudestFirst[std::clamp(place, 0, static_cast<int>(std::size(kLoudestFirst)) - 1)];
}
inline int VolumePlace(int value) {
    const auto at = std::find(std::begin(kLoudestFirst), std::end(kLoudestFirst), value);
    return at == std::end(kLoudestFirst) ? 2 : static_cast<int>(at - std::begin(kLoudestFirst));
}
inline int VolumeOfPercent(int percent) {
    const auto at = std::find_if(std::begin(kVolumes), std::end(kVolumes), [&](const Volume &v) { return v.percent == percent; });
    return at == std::end(kVolumes) ? 0 : static_cast<int>(at - std::begin(kVolumes));
}

// In the list the launcher reads, both rows are each game's own. The launcher gives a row's value to every game that has the
// same row, and it does not know the packs: one chosen in a game would be Original in all the others. (Not where the rows
// are made: the online match's menu leaves out a game's own.)
inline void KeepPerGame(std::vector<recomp::FeatureInfo> &features) {
    for (recomp::FeatureInfo &feature : features) {
        if (feature.name == kName || feature.name == kVolume) {
            feature.flags |= recomp::kFeatureOwn;
        }
    }
}

// What Automatic comes to
inline int Automatic(bool ownMusic, bool anyPack) {
    return ownMusic ? kMine : anyPack ? kPacks : kOriginal;
}

// Whether the settings name a pack that is not in `ids` now: played as with none chosen, and left in the file for when it is back
inline bool PackMissing(const recomp::Ini &ini, const std::vector<std::string> &ids) {
    const std::string id = ini.get("features", std::string(kName) + "_id");
    return !id.empty() && !recomp::SettingOff(id) && std::find(ids.begin(), ids.end(), id) == ids.end();
}

// Whether a Custom file was written down from Enhanced, as its other features tell: leaving a preset writes them all, so more of
// those Enhanced has on are on than off. (As many of each may be either preset with one changed: no, as nothing should start
// by itself for a player on Pure.)
inline bool WrittenFromEnhanced(const recomp::Ini &ini, const std::vector<recomp::FeatureInfo> &features) {
    int on = 0, off = 0;
    for (const recomp::FeatureInfo &feature : features) {
        if (feature.name == kName || !(feature.flags & recomp::kFeatureEnhanced) || (feature.flags & recomp::kFeatureSession)) {
            continue;
        }
        const std::string id = ini.get("features", feature.name + "_id"), value = id.empty() ? ini.get("features", feature.name) : id;
        if (!value.empty()) {
            (recomp::SettingOff(value) ? off : on)++;
        }
    }
    return on > off;
}

// Settings from when there were two rows made over, and the old keys emptied. Whether anything changed. (The caller saves.)
//
// What the player heard is what they get: a pack chosen is that pack (it played whatever the other row said), Original with
// their own music on is their own music, and with it off, Original. Their own music on with no pack ever offered is what
// the file has when it was only written down from Enhanced, so it is Automatic: the same with files there. The volume is the
// one of what played. A Custom file that says nothing of either (a game with neither row, where the board's music played) is
// Automatic when it was written down from Enhanced, else Original.
inline bool CarryOver(recomp::Ini &ini, const std::vector<recomp::FeatureInfo> &features) {
    const auto get = [&](const std::string &key) { return ini.get("features", key); };
    bool changed = false;
    const auto put = [&](const std::string &key, const std::string &value) {
        if (get(key) != value) {
            ini.set("features", key, value);
            changed = true;
        }
    };
    const auto isPack = [](const std::string &id) {
        return !id.empty() && !recomp::SettingOff(id) && std::find(std::begin(kIds), std::end(kIds), id) == std::end(kIds);
    };
    const std::string name = kName, volumeName = kVolume;
    const std::string mine = get("custom_soundtrack"), pack = get("cpsplus_soundtrack_id"), packNumber = get("cpsplus_soundtrack");
    const std::string mineVolume = get("custom_soundtrack_volume"), packVolume = get("cpsplus_volume_id");
    // (under a preset nothing is chosen: a launcher that no longer lists the old rows leaves them behind when it puts one back)
    if (recomp::Preset(ini) == "custom") {
        std::string chosen;
        if (isPack(pack)) {
            chosen = pack;
        } else if (!mine.empty() && !recomp::SettingOff(mine)) {
            const bool packsOffered = !pack.empty() || !packNumber.empty();
            chosen = std::atoi(mine.c_str()) >= 2 ? kIds[kMineShuffled] : packsOffered ? kIds[kMine] : kIds[kAutomatic];
        } else if (!mine.empty() || !pack.empty() || !packNumber.empty()) {
            chosen = kIds[kOriginal];
        } else if (get(name).empty() && get(name + "_id").empty()) {
            chosen = kIds[WrittenFromEnhanced(ini, features) ? kAutomatic : kOriginal];
        }
        if (!chosen.empty()) {
            const auto at = std::find(std::begin(kIds), std::end(kIds), chosen);
            put(name + "_id", chosen);
            put(name, at == std::end(kIds) ? "" : std::to_string(at - std::begin(kIds)));
        }
        if (!mineVolume.empty() || !packVolume.empty()) {
            const bool ofPack = !packVolume.empty() && (mineVolume.empty() || isPack(get(name + "_id")));
            const int value = VolumeOfPercent(ofPack ? std::atoi(packVolume.c_str()) : 100 - 10 * std::clamp(std::atoi(mineVolume.c_str()), 0, 10));
            put(volumeName + "_id", kVolumes[value].id);
            put(volumeName, std::to_string(value));
        }
    }
    for (const char *old : {"custom_soundtrack", "custom_soundtrack_volume", "cpsplus_soundtrack", "cpsplus_soundtrack_id", "cpsplus_volume",
                            "cpsplus_volume_id"}) {
        put(old, "");
    }
    return changed;
}

// --features' names from then (NAME, -NAME, NAME=N and NAME=id), as this list has them: `text` is what came after the = ("1"
// and "0" for NAME and -NAME), `now` the soundtrack before it. Whether the name was one of them.
inline bool OldOption(std::string &name, std::string &text, int now) {
    if (name == "custom_soundtrack") {
        // (a pack chosen went before it, on or off)
        const int value = recomp::SettingOff(text) ? 0 : std::max(std::atoi(text.c_str()), 1);
        text = std::to_string(now >= kPacks ? now : value >= 2 ? +kMineShuffled : value ? +kMine : +kOriginal);
        name = kName;
        return true;
    }
    if (name == "cpsplus_soundtrack") {
        const int value = std::atoi(text.c_str());
        if (text == "original" || recomp::SettingOff(text)) {
            text = std::to_string(now >= kPacks ? +kOriginal : now == kAutomatic ? +kMine : now);
        } else if (value > 0) {
            text = std::to_string(kPacks + value - 1);
        } // (r<recording>: the same id here)
        name = kName;
        return true;
    }
    if (name == "custom_soundtrack_volume") {
        text = kVolumes[std::clamp(std::atoi(text.c_str()), 0, 10)].id;
        name = kVolume;
        return true;
    }
    if (name == "cpsplus_volume") {
        static const char *const kPlaces[] = {"100", "125", "150", "75"};
        if (const int place = std::atoi(text.c_str()); place >= 0 && place < 4) {
            text = kPlaces[place];
        }
        name = kVolume;
        return true;
    }
    return false;
}

} // namespace cps2recomp::soundtrack_choice
