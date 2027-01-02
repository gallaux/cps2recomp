// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// The Sound page's one Soundtrack and its volume (runtime/soundtrack_choice.h): what a settings file from when the player's
// own music and the CPS+ packs had a row each comes to, with every kind of choice in it; that a preset written down as
// Custom is not taken for a choice; a pack that is gone; and --features' older names. No game data.
// `make check-soundtrack-settings`.
#include "../recomp-common/settings.h"
#include "../runtime/soundtrack_choice.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

using namespace cps2recomp::soundtrack_choice;

int failed = 0;

void Expect(bool ok, const std::string &what) {
    printf("%s: %s\n", ok ? "ok" : "FAIL", what.c_str());
    failed += !ok;
}

std::filesystem::path TempFile() {
    return std::filesystem::temp_directory_path() / "cps2recomp-soundtrack-settings-test.ini";
}

// (a settings file with these lines under [features], read again)
recomp::Ini File(const std::string &lines) {
    std::ofstream(TempFile()) << "[features]\n" << lines;
    recomp::Ini ini(TempFile());
    ini.load();
    return ini;
}

// The rows with these recordings installed, and another feature to change
std::vector<recomp::FeatureInfo> Rows(const std::vector<int> &recordings) {
    recomp::FeatureInfo other{"free_play", "Game", "", "", recomp::kFeatureEnhanced, {}};
    recomp::FeatureInfo row{kName, "Sound", "", "", recomp::kFeatureEnhanced, {std::begin(kTitles), std::end(kTitles)},
                            {std::begin(kIds), std::end(kIds)}, {std::begin(kIds), std::end(kIds)}};
    for (const int recording : recordings) {
        row.choices.push_back("Pack");
        row.ids.push_back(PackId(static_cast<unsigned long long>(recording)));
    }
    recomp::FeatureInfo volume{kVolume, "Sound", "", "", 0, {}};
    for (const Volume &each : kVolumes) {
        volume.choices.push_back(each.title);
        volume.ids.push_back(each.id);
    }
    return {other, row, volume};
}

// What plays, as the game has it: the settings read, a pack that is gone as none chosen, and none chosen as what it comes to
std::string Plays(const recomp::Ini &ini, const std::vector<int> &recordings, bool ownMusic) {
    const std::vector<recomp::FeatureInfo> rows = Rows(recordings);
    int value = PackMissing(ini, rows[1].ids) ? +kAutomatic : recomp::FeatureValues(ini, rows)[1];
    if (value == kAutomatic) {
        value = Automatic(ownMusic, !recordings.empty());
    }
    return rows[1].ids[static_cast<size_t>(value)];
}

int Percent(const recomp::Ini &ini) {
    return VolumePercent(recomp::FeatureValues(ini, Rows({}))[2]);
}

} // namespace

int main() {
    // None chosen, by preset
    Expect(Plays(File("preset = enhanced\n"), {5, 9}, false) == "r5", "Enhanced, packs: the first pack");
    Expect(Plays(File("preset = enhanced\n"), {5, 9}, true) == "mine", "Enhanced, packs and the player's own music: their own");
    Expect(Plays(File("preset = enhanced\n"), {}, true) == "mine", "Enhanced, their own music: that");
    Expect(Plays(File("preset = enhanced\n"), {}, false) == "original", "Enhanced, neither: Original");
    Expect(Plays(File("preset = pure\n"), {5}, true) == "original", "Pure: Original");
    Expect(Plays(File(""), {5}, true) == "original", "a file that says nothing (Pure): Original");

    // Files from before. What the row said then, and what plays now with packs 5 and 9 there, without and with their own music
    struct Before {
        const char *what, *lines, *id, *alone, *withOwn;
        int percent;
    };
    const Before befores[] = {
        {"a pack chosen", "custom_soundtrack=1\ncpsplus_soundtrack_id=r9\ncpsplus_soundtrack=2\ncustom_soundtrack_volume=3\ncpsplus_volume_id=125\ncpsplus_volume=1\n",
         "r9", "r9", "r9", 125},
        {"a pack chosen, own music off", "custom_soundtrack=0\ncpsplus_soundtrack_id=r9\ncpsplus_soundtrack=2\ncpsplus_volume_id=75\n", "r9", "r9", "r9", 75},
        {"Original chosen, own music off", "custom_soundtrack=0\ncpsplus_soundtrack_id=original\ncpsplus_soundtrack=0\n", "original", "original", "original", 100},
        {"Original chosen, own music on", "custom_soundtrack=1\ncpsplus_soundtrack_id=original\ncustom_soundtrack_volume=4\ncpsplus_volume_id=150\n",
         "mine", "mine", "mine", 60},
        {"Original chosen by an older number", "custom_soundtrack=0\ncpsplus_soundtrack=0\n", "original", "original", "original", 100},
        {"own music shuffled", "custom_soundtrack=2\ncustom_soundtrack_volume=10\n", "mine-shuffled", "mine-shuffled", "mine-shuffled", 0},
        {"own music off, no pack then", "custom_soundtrack=0\ncustom_soundtrack_volume=0\n", "original", "original", "original", 100},
        {"own music on, no pack then", "custom_soundtrack=1\ncustom_soundtrack_volume=2\n", "auto", "r5", "mine", 80},
        {"a game of packs alone, Original chosen", "cpsplus_soundtrack_id=original\ncpsplus_volume_id=150\n", "original", "original", "original", 150},
        {"neither row then", "free_play=1\n", "auto", "r5", "mine", 100},
    };
    for (const Before &b : befores) {
        recomp::Ini ini = File(std::string("preset = custom\n") + b.lines);
        const bool changed = CarryOver(ini, Rows({}));
        ini.save();
        recomp::Ini again(TempFile());
        again.load();
        const std::string id = again.get("features", "soundtrack_id");
        Expect(changed && id == b.id && Plays(again, {5, 9}, false) == b.alone && Plays(again, {5, 9}, true) == b.withOwn && Percent(again) == b.percent,
               std::string(b.what) + ": " + id + ", " + std::to_string(Percent(again)) + "%");
        bool gone = true;
        for (const char *old : {"custom_soundtrack", "custom_soundtrack_volume", "cpsplus_soundtrack", "cpsplus_soundtrack_id", "cpsplus_volume", "cpsplus_volume_id"}) {
            gone = gone && again.get("features", old).empty();
        }
        Expect(gone && !CarryOver(again, Rows({})), std::string(b.what) + ": made over once");
    }
    {
        recomp::Ini ini = File("preset = enhanced\ncustom_soundtrack=0\ncpsplus_soundtrack_id=original\n");
        CarryOver(ini, Rows({}));
        Expect(Plays(ini, {5}, false) == "r5", "a preset put back over an older file: as the preset has it");
    }
    {
        // (an older build used again after: what was changed there is the latest)
        recomp::Ini ini = File("preset = custom\nsoundtrack_id=r9\nsoundtrack=\nsoundtrack_volume_id=60\nsoundtrack_volume=4\ncustom_soundtrack_volume=1\n");
        CarryOver(ini, Rows({}));
        Expect(Plays(ini, {5, 9}, true) == "r9" && Percent(ini) == 90, "only a volume changed in an older build: the pack stays");
    }

    // A game that had neither row, left on a preset and one thing changed before the update: the file has the other features as
    // that preset had them. From Pure the board's music stays; from Enhanced nothing was chosen, so a pack may start
    {
        const auto extra = [](const char *name, unsigned flags) { return recomp::FeatureInfo{name, "Game", "", "", flags, {}}; };
        const std::vector<recomp::FeatureInfo> then = {extra("free_play", recomp::kFeatureEnhanced), extra("keep_scores", recomp::kFeatureEnhanced),
                                                       extra("online_stats", recomp::kFeatureEnhanced), extra("mono_sound", 0)};
        std::vector<recomp::FeatureInfo> now = {Rows({5})[1], Rows({5})[2]};
        now.insert(now.end(), then.begin(), then.end());
        for (const char *preset : {"pure", "enhanced"}) {
            for (size_t changed = 0; changed < then.size(); changed++) {
                recomp::Ini ini = File(std::string("preset = ") + preset + "\n");
                recomp::SetFeature(ini, then, changed, recomp::FeatureValues(ini, then)[changed] ? 0 : 1);
                const bool pure = std::string(preset) == "pure";
                Expect(CarryOver(ini, now) && !CarryOver(ini, now) && Plays(ini, {5}, false) == (pure ? "original" : "r5") &&
                           Plays(ini, {5}, true) == (pure ? "original" : "mine"),
                       std::string("neither row then, ") + then[changed].name + " changed in " + preset + ": " + Plays(ini, {5}, false));
            }
        }
        recomp::Ini ini = File("preset = custom\nfree_play=1\nkeep_scores=0\n");
        CarryOver(ini, now);
        Expect(Plays(ini, {5}, false) == "original", "neither row then, as many of Enhanced's on as off: the board's music stays");
        ini = File("preset = custom\nfree_play=0\nkeep_scores=0\nonline_stats=0\ncustom_soundtrack=1\n");
        CarryOver(ini, now);
        Expect(Plays(ini, {}, true) == "mine", "own music on, the rest off: their own music still");
    }

    // Another feature changed: the presets written down as Custom, which is no choice of a soundtrack
    for (const char *preset : {"enhanced", "pure"}) {
        const bool enhanced = std::string(preset) == "enhanced";
        recomp::Ini ini = File(std::string("preset = ") + preset + "\n");
        recomp::SetFeature(ini, Rows({}), 0, enhanced ? 0 : 1); // (no pack yet: as the launcher has it too)
        Expect(ini.get("features", "preset") == "custom" && !CarryOver(ini, Rows({})) && Plays(ini, {5}, false) == (enhanced ? "r5" : "original") &&
                   Plays(ini, {5}, true) == (enhanced ? "mine" : "original"),
               std::string("another feature changed in ") + preset + ", a pack added later: " + Plays(ini, {5}, false));
    }

    // Each choice made and read back, with another pack installed before it
    for (int choice = 0; choice < kPacks + 2; choice++) {
        recomp::Ini ini = File("preset = enhanced\n");
        recomp::SetFeature(ini, Rows({5, 9}), 1, choice);
        const std::string id = Rows({5, 9})[1].ids[static_cast<size_t>(choice)];
        Expect(Plays(ini, {2, 5, 9}, true) == (choice == kAutomatic ? "mine" : id), id + " chosen, another pack added before it");
        if (choice >= kPacks) {
            Expect(Plays(ini, {2}, false) == "r2" && Plays(ini, {2}, true) == "mine" && Plays(ini, {}, false) == "original", id + " taken away: as if none were chosen");
            recomp::SetFeature(ini, Rows({2}), 0, 0);
            Expect(Plays(ini, {2, 5, 9}, true) == id, id + " back, another feature changed meanwhile: chosen still");
        }
    }

    // The volumes: every one there was, in order on the slider
    for (int percent = 0; percent <= 100; percent += 10) {
        Expect(VolumePercent((100 - percent) / 10) == percent, "own music's " + std::to_string(percent) + "%: the same number");
    }
    bool falling = true;
    for (int place = 0; place < static_cast<int>(std::size(kVolumes)); place++) {
        falling = falling && VolumePlace(VolumeAt(place)) == place && (!place || VolumePercent(VolumeAt(place)) < VolumePercent(VolumeAt(place - 1)));
    }
    Expect(falling && VolumePercent(VolumeAt(0)) == 150, "the slider from 150% down to Off");
    for (int value = 0; value < static_cast<int>(std::size(kVolumes)); value++) {
        recomp::Ini ini = File("preset = enhanced\n");
        recomp::SetFeature(ini, Rows({}), 2, value);
        Expect(Percent(ini) == kVolumes[value].percent, std::string(kVolumes[value].title) + " written and read back");
    }

    // The launcher's list: both rows each game's own, so that one game's choice is not given to the others
    {
        std::vector<recomp::FeatureInfo> list = Rows({});
        KeepPerGame(list);
        list = recomp::ParseFeatureList(recomp::FeatureListText(list));
        Expect(list.size() == 3 && !(list[0].flags & recomp::kFeatureOwn) && (list[1].flags & recomp::kFeatureOwn) && (list[2].flags & recomp::kFeatureOwn),
               "the launcher's list: the soundtrack and its volume are each game's own");
    }

    // --features' older names: NAME=text with the soundtrack at `now`
    struct Option {
        const char *name, *text;
        int now;
        const char *newName, *newText;
    };
    const Option options[] = {
        {"custom_soundtrack", "1", kAutomatic, kName, "2"},      {"custom_soundtrack", "2", kOriginal, kName, "3"},
        {"custom_soundtrack", "0", kAutomatic, kName, "0"},      {"custom_soundtrack", "0", kPacks + 1, kName, "5"},
        {"cpsplus_soundtrack", "r9", kAutomatic, kName, "r9"},   {"cpsplus_soundtrack", "2", kOriginal, kName, "5"},
        {"cpsplus_soundtrack", "original", kPacks, kName, "0"},  {"cpsplus_soundtrack", "0", kAutomatic, kName, "2"},
        {"cpsplus_soundtrack", "0", kMine, kName, "2"},          {"custom_soundtrack_volume", "3", 0, kVolume, "70"},
        {"custom_soundtrack_volume", "10", 0, kVolume, "silent"}, {"cpsplus_volume", "150", 0, kVolume, "150"},
        {"cpsplus_volume", "3", 0, kVolume, "75"},
    };
    for (const Option &o : options) {
        std::string name = o.name, text = o.text;
        Expect(OldOption(name, text, o.now) && name == o.newName && text == o.newText, std::string("--features ") + o.name + "=" + o.text + ": " + name + "=" + text);
    }
    std::string name = "soundtrack", text = "r9";
    Expect(!OldOption(name, text, 0) && name == "soundtrack" && text == "r9", "--features soundtrack=r9: as it is");

    std::filesystem::remove(TempFile());
    printf(failed ? "check-soundtrack-settings: %d FAILED\n" : "check-soundtrack-settings: all ok\n", failed);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
