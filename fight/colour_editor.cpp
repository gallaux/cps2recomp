// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The colour editor (colours.h), a mode of the menu's "Alternative modes" page: the game's model viewer with a panel of its
// own (model/model_panel.h), worked with player 1's controls. neogecomp's (its runtime/colour_editor.cpp), on this port's
// colours, files and viewer. The panel has three pages: the character and how it is shown, its colours, and what is done to
// a whole set.
//
// A colour is found by pointing at it on the character, and changed with its shades, so that a jacket goes from red to blue
// with its folds as they were; the character's other palettes that have the same colours go with it. What a change would
// reach blinks on the character when it is chosen.
//
// A change is written where the game reads the character's colours (colours.cpp, which keeps them in the ROM image), and
// into the palettes the board is showing, so that it is seen at once. The character's colours that are not the game's are
// written to its file in the palettes folder a little after the last change, and when the editor ends.
//
// A game whose viewer is its own (Puzzle Fighter's) has fewer rows, and its panel at the right.
#include "colours.h"
#include "machine.h"

#include "../model/model.h"
#include "../model/model_panel.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace cps2recomp::colours {

namespace {
    using model::Panel;

    constexpr const char *kPage = "Colour editor";
    // The viewer's choices the editor has rows for
    constexpr const char *kCharacterChoice = "model_character", *kBackgroundChoice = "model_background";
    // The editor's own "Animation" choice (the viewer's is left as it was): standing, the game's idle, unless chosen
    constexpr const char *kAnimation = "colours_animation";

    constexpr int kInRow = kColoursInPalette, kSeen = kInRow - 1; // (the 16th colour of a palette is never seen)
    constexpr int kEntries = kMostPalettes * kInRow;
    using Set = std::array<uint16_t, kEntries>;
    using Entries = std::bitset<kEntries>;

    enum Page { kFighter, kColours, kSet, kHidden, kPages };
    enum FighterRow { kCharacter, kButton, kBackground, kSize, kMoves, kFrame, kSpeed };
    enum ColourRow { kPart, kColour, kScope, kHue, kSaturation, kBrightness, kRed, kGreen, kBlue, kLock, kPutBack, kColourRows };
    enum SetRow { kPreset, kSavePreset, kDeletePreset, kRandom, kUndo, kRedo, kCopy, kPaste, kResetSet, kPicture, kSetRows };
    enum Scope { kOne, kShades, kWholePart, kEverything, kScopes };
    constexpr const char *kScopeNames[kScopes] = {"This color", "Its shades", "Whole part", "Everything"};

    constexpr int kSaveAfter = 45, kBlinkFor = 40, kBlinkEvery = 5, kAskFor = 120, kSaidFor = 150, kHintFor = 240; // (frames)
    constexpr int kHeldFirst = 20, kHeldEvery = 8, kFasterAfter = 90, kFasterEvery = 3; // (a direction held, as the viewer's)
    constexpr int kTapFor = 15; // (a button let go within was a tap, not held)
    constexpr size_t kMostUndo = 200;
    constexpr float kGrey = 0.14f, kDark = 0.10f; // (a colour with less saturation or brightness than these has no hue to go by)
    constexpr float kNear = 32;                   // (degrees of hue, from one shade to the next)

    // A colour's red, green and blue (0 to 15), and back
    int Level(uint16_t c, int part) {
        return (c >> (8 - 4 * part)) & 15;
    }
    uint16_t Word(int red, int green, int blue) {
        return static_cast<uint16_t>(red << 8 | green << 4 | blue);
    }
    std::string Text(uint16_t c) {
        char text[8];
        snprintf(text, sizeof(text), "#%02X%02X%02X", Level(c, 0) * 0x11, Level(c, 1) * 0x11, Level(c, 2) * 0x11);
        return text;
    }

    struct Hsv {
        float h = 0, s = 0, v = 0; // (0 to 360, 0 to 1, 0 to 1)
    };
    Hsv ToHsv(const float (&c)[3]) {
        const float high = std::max({c[0], c[1], c[2]}), low = std::min({c[0], c[1], c[2]}), span = high - low;
        Hsv out;
        out.v = high;
        out.s = high > 0 ? span / high : 0;
        if (span > 0) {
            out.h = 60 * (high == c[0] ? (c[1] - c[2]) / span : high == c[1] ? 2 + (c[2] - c[0]) / span : 4 + (c[0] - c[1]) / span);
            out.h += out.h < 0 ? 360 : 0;
        }
        return out;
    }
    Hsv ToHsv(uint16_t c) {
        const float rgb[3] = {Level(c, 0) / 15.0f, Level(c, 1) / 15.0f, Level(c, 2) / 15.0f};
        return ToHsv(rgb);
    }
    uint16_t ToWord(const Hsv &c) {
        const float h = std::fmod(c.h + 720, 360.0f) / 60;
        const auto part = [&](float n) {
            const float k = std::fmod(n + h, 6.0f);
            return static_cast<int>((c.v - c.v * c.s * std::clamp(std::min(k, 4 - k), 0.0f, 1.0f)) * 15 + 0.5f);
        };
        return Word(part(5), part(3), part(1));
    }
    float Apart(float a, float b) {
        const float d = std::fabs(std::fmod(a - b + 540, 360.0f) - 180);
        return d;
    }
    uint32_t Shown(uint16_t c) { // (red in the low byte)
        return 0xFF000000u | static_cast<uint32_t>(Level(c, 2) * 0x11) << 16 | static_cast<uint32_t>(Level(c, 1) * 0x11) << 8 |
               static_cast<uint32_t>(Level(c, 0) * 0x11);
    }

    struct Before {
        int set;
        Set colours;
    };
    // What a row of sliders is changing: the colours as they were when it began, so that going back and forth loses nothing
    struct Change {
        bool on = false;
        bool levels = false; // (red, green and blue, not hue and the rest)
        Set from{};
        Hsv first, now;      // (the colour chosen's)
        int add[3] = {};
    };
    struct State {
        bool on = false;
        int character = -1, set = 0; // (the character's number; -1: not yet known)
        int part = 0, colour = 0, scope = kShades;
        Entries locked;
        int page = kColours, row[kPages] = {0, kColour, 0, 0};
        Change change;
        std::vector<Before> undo, redo;
        int copied = -1;
        std::vector<std::string> presets;
        int preset = 0; // (0: none; the character's own sets, then the saved ones)
        Set beforePreset{};
        int deleteFor = 0;
        int unsaved = -1; // frames since a change not yet written (-1: none)
        int blink = 0;
        bool compare = false;
        int wanted = -1;  // a part chosen whose animation is still to be asked for (Description::animationForLine)
        std::string said;
        int saidFor = 0;
        Set shown{}; // (what the picture has now)
        // The controls: a frame ago (what is held as it begins is let go first), the direction held and for how long
        uint32_t before = ~0u, way = 0;
        int wayFor = 0;
        int compareFor = 0;
        bool playing = false;
        // A colour being pointed at on the character: where in the picture, and what was chosen before; and whether the
        // view was moved while its button was held (a press of it that moved nothing undoes)
        bool picking = false, moving = false, moved = false;
        int pickX = 0, pickY = 0, pickPart = 0, pickColour = 0;
        int hintFor = 0;
        std::vector<Panel::Row> rows; // (as the panel has them)
    } g;

    // The viewer is the toolkit's (model/model.h), not the game's own
    bool Viewer() {
        return model::On();
    }
    int Sets() {
        return static_cast<int>(TheDescription().setNames.size());
    }
    std::string SetName(int set) {
        return TheDescription().setNames[static_cast<size_t>(set)];
    }
    int Parts() { // (the palettes of the character's sets)
        const Description &d = TheDescription();
        return d.palettesOf && g.character >= 0 ? std::clamp(d.palettesOf(g.character), 1, d.palettesInSet) : d.palettesInSet;
    }
    std::string PartName(int part) {
        const auto &names = TheDescription().lineNames;
        return part < static_cast<int>(names.size()) ? names[static_cast<size_t>(part)] : part ? "Effect" : "Body";
    }
    size_t At() {
        return static_cast<size_t>(g.part * kInRow + g.colour);
    }
    Set Take(int set, uint16_t (*colour)(int, int, int, int)) {
        Set out{};
        for (int e = 0; e < Parts() * kInRow; e++) {
            out[static_cast<size_t>(e)] = colour(g.character, set, e / kInRow, e % kInRow);
        }
        return out;
    }
    Set GameSet(int set) {
        return Take(set, GameColour);
    }
    Set Now() {
        return Take(g.set, Colour);
    }

    // Palettes that have the same colours as `row`, at the same places or others: a character's poses are often drawn in a
    // second palette nearly the first's, and what is changed in one is wanted in all
    bool Alike(const Set &game, int row, int other) {
        int same = 0;
        for (int n = 0; n < kSeen; n++) {
            const uint16_t *from = &game[static_cast<size_t>(row) * kInRow];
            same += std::find(from, from + kSeen, game[static_cast<size_t>(other * kInRow + n)]) != from + kSeen;
        }
        return same >= 6;
    }
    // Whether colour b, the next after a, is a shade darker of the same
    bool Darker(const Hsv &a, const Hsv &b) {
        if (b.v > a.v + 0.02f) {
            return false;
        }
        const bool greyA = a.s < kGrey, greyB = b.s < kGrey;
        if (b.v < 0.28f) { // (a shadow, whose hue says little)
            return !greyA || greyB || b.v < kDark || Apart(a.h, b.h) < 60;
        }
        return greyA == greyB && (greyA || Apart(a.h, b.h) <= kNear);
    }
    // Which of a palette's colours are shades of one thing, a number each. The artists put them one after another, from the
    // lightest down or the darkest up, at the same places in every set: so where most of the sets go on to the next shade,
    // it goes on
    std::array<int, kInRow> Ramps(int row) {
        std::array<int, kInRow> ramp{};
        const int sets = std::min(Sets(), 4);
        std::array<Set, 4> all;
        for (int n = 0; n < sets; n++) {
            all[static_cast<size_t>(n)] = GameSet(n);
        }
        int way = 0; // (1: getting darker; -1: lighter; 0: not known yet)
        for (int n = 1; n < kInRow; n++) {
            int darker = 0, lighter = 0; // (twice each set's word, and once more for the first set's, which decides a tie)
            for (int set = 0; set < sets; set++) {
                const uint16_t *at = &all[static_cast<size_t>(set)][static_cast<size_t>(row * kInRow + n)];
                const Hsv last = ToHsv(at[-1]), here = ToHsv(at[0]);
                darker += Darker(last, here) ? (set ? 2 : 3) : 0;
                lighter += Darker(here, last) ? (set ? 2 : 3) : 0;
            }
            const bool down = darker > sets && way >= 0, up = lighter > sets && way <= 0;
            way = down && up ? way : down ? 1 : up ? -1 : 0;
            ramp[static_cast<size_t>(n)] = ramp[static_cast<size_t>(n) - 1] + (down || up ? 0 : 1);
        }
        return ramp;
    }
    // Every entry a change is made to, going by the game's own colours, so that it is the same whatever has been changed
    Entries Reach(int scope) {
        Entries out;
        const Set game = GameSet(g.set);
        const int row = g.part;
        const size_t at = At();
        const std::array<int, kInRow> ramp = Ramps(row);
        for (int n = 0; n < kSeen; n++) {
            const size_t e = static_cast<size_t>(row * kInRow + n);
            out[e] = scope >= kWholePart || e == at || (scope == kShades && ramp[static_cast<size_t>(n)] == ramp[static_cast<size_t>(g.colour)]);
        }
        const Entries here = out;
        for (int part = 0; part < Parts(); part++) {
            if (part == row || (scope != kEverything && !Alike(game, row, part))) {
                continue;
            }
            for (int n = 0; n < kSeen; n++) {
                const size_t e = static_cast<size_t>(part * kInRow + n);
                bool same = scope == kEverything;
                for (int m = 0; m < kSeen && !same; m++) {
                    const size_t from = static_cast<size_t>(row * kInRow + m);
                    same = here[from] && game[from] == game[e];
                }
                out[e] = out[e] || same;
            }
        }
        return out;
    }
    Entries Changed() {
        return Reach(g.scope) & ~g.locked;
    }

    void Say(std::string words) {
        g.said = std::move(words);
        g.saidFor = kSaidFor;
    }
    void Write(int set, const Set &colours) {
        for (int e = 0; e < Parts() * kInRow; e++) {
            SetColour(g.character, set, e / kInRow, e % kInRow, colours[static_cast<size_t>(e)]);
        }
        g.unsaved = 0;
    }
    void Put(const Set &colours) {
        Write(g.set, colours);
        g.blink = 0;
    }
    void Remember() {
        g.undo.push_back({g.set, Now()});
        if (g.undo.size() > kMostUndo) {
            g.undo.erase(g.undo.begin());
        }
        g.redo.clear();
    }
    // Something else is chosen: the next slider begins from the colours as they are
    void Settle() {
        g.change = Change();
    }
    void Took() {
        Settle();
        g.blink = kBlinkFor;
        g.deleteFor = 0;
    }
    void TakePart(int part, bool show) {
        g.part = part;
        if (show) {
            g.wanted = part;
        }
        Took();
    }

    // The colours with a slider's change made to them
    void MakeChange() {
        const Change &c = g.change;
        Set out = c.from;
        const Entries to = Changed();
        for (size_t e = 0; e < out.size(); e++) {
            if (!to[e]) {
                continue;
            }
            if (c.levels) {
                out[e] = Word(std::clamp(Level(c.from[e], 0) + c.add[0], 0, 15), std::clamp(Level(c.from[e], 1) + c.add[1], 0, 15),
                              std::clamp(Level(c.from[e], 2) + c.add[2], 0, 15));
                continue;
            }
            // (its shades keep their places by it: their hue as far from its own, their saturation and brightness in proportion)
            Hsv v = ToHsv(c.from[e]);
            if (e == At()) {
                v = c.now;
            } else {
                const bool wasGrey = v.s < 0.02f;
                v.h = wasGrey ? c.now.h : v.h + c.now.h - c.first.h;
                v.s = std::clamp(c.first.s > 0.05f ? v.s * c.now.s / c.first.s : v.s + c.now.s - c.first.s, 0.0f, 1.0f);
                v.v = std::clamp(c.first.v > 0.05f ? v.v * c.now.v / c.first.v : v.v + c.now.v - c.first.v, 0.0f, 1.0f);
            }
            out[e] = ToWord(v);
        }
        Put(out);
    }
    void Slide(int row, int by) {
        const bool levels = row >= kRed;
        if (g.locked[At()]) {
            Say("LOCKED: UNLOCK IT TO CHANGE IT");
            return;
        }
        if (!g.change.on || g.change.levels != levels) {
            // (a colour gone grey or black keeps the hue it had)
            const Hsv last = g.change.now;
            const bool had = g.change.on && !g.change.levels;
            Remember();
            g.change = Change();
            g.change.on = true;
            g.change.levels = levels;
            g.change.from = Now();
            g.change.first = g.change.now = ToHsv(g.change.from[At()]);
            if (had && g.change.first.s < 0.02f) {
                g.change.first.h = g.change.now.h = last.h;
            }
        }
        Hsv &now = g.change.now;
        switch (row) {
        case kHue: now.h = std::fmod(now.h + 5.0f * static_cast<float>(by) + 360, 360.0f); break;
        case kSaturation: now.s = std::clamp(now.s + 0.04f * static_cast<float>(by), 0.0f, 1.0f); break;
        case kBrightness: now.v = std::clamp(now.v + 0.04f * static_cast<float>(by), 0.0f, 1.0f); break;
        default: {
            const int part = row - kRed, from = Level(g.change.from[At()], part);
            g.change.add[part] = std::clamp(from + g.change.add[part] + by, 0, 15) - from;
        }
        }
        MakeChange();
    }

    void SetButton(int set) {
        g.set = set;
        g.preset = 0;
        Settle();
        g.blink = 0;
    }
    void Swap(std::vector<Before> &from, std::vector<Before> &to, const char *none, const char *done) {
        if (from.empty()) {
            Say(none);
            return;
        }
        const Before last = from.back();
        from.pop_back();
        SetButton(last.set);
        to.push_back({g.set, Now()});
        Put(last.colours);
        Say(done);
    }

    // The colours to choose from on the Preset row: the character's own buttons as the game has them, then those saved
    std::vector<std::string> Sources() {
        std::vector<std::string> list;
        for (int n = 0; n < Sets(); n++) {
            list.push_back(std::string("Game's ") + SetName(n));
        }
        list.insert(list.end(), g.presets.begin(), g.presets.end());
        return list;
    }
    void StepPreset(int by) {
        const std::vector<std::string> list = Sources();
        const int count = static_cast<int>(list.size()) + 1;
        if (!g.preset) {
            g.beforePreset = Now();
            Remember();
        }
        g.preset = ((g.preset + by) % count + count) % count;
        Settle();
        Set out = g.beforePreset;
        if (g.preset > Sets()) {
            // (what the file has "-" for, and the 16th colours, stay the set's)
            uint16_t read[kMostPalettes][kInRow];
            std::copy(out.begin(), out.end(), &read[0][0]);
            if (ReadSavedSet(g.character, list[static_cast<size_t>(g.preset) - 1], read)) {
                for (int e = 0; e < kEntries; e++) {
                    out[static_cast<size_t>(e)] = e % kInRow < kSeen ? read[e / kInRow][e % kInRow] : out[static_cast<size_t>(e)];
                }
            } else {
                Say("CANNOT READ IT");
            }
        } else if (g.preset) {
            out = GameSet(g.preset - 1);
        }
        Put(out);
        if (!g.preset && !g.undo.empty()) {
            g.undo.pop_back(); // (back to what it was: nothing done)
        }
    }

    // A scheme of its own: each thing's shades sent to another hue together, and the same colours in the other palettes to
    // the same ones. What is white or grey stays so
    void Randomise() {
        static std::mt19937 random{std::random_device{}()};
        const auto between = [&](float low, float high) { return std::uniform_real_distribution<float>(low, high)(random); };
        Remember();
        Settle();
        const Set game = GameSet(g.set);
        struct Thing {
            float turn, saturation, brightness;
        };
        std::map<uint16_t, Thing> known; // (by the game's colour)
        Set out = Now();
        for (int part = 0; part < Parts(); part++) {
            const std::array<int, kInRow> ramp = Ramps(part);
            Thing thing{};
            for (int n = 0; n < kSeen; n++) {
                const size_t e = static_cast<size_t>(part * kInRow + n), at = static_cast<size_t>(n);
                const Hsv own = ToHsv(game[e]);
                if (n == 0 || ramp[at] != ramp[at - 1]) {
                    const auto same = known.find(game[e]);
                    thing = same != known.end() ? same->second : Thing{between(0, 360), between(0.6f, 1.25f), between(0.8f, 1.2f)};
                }
                known.emplace(game[e], thing);
                if (!g.locked[e]) {
                    out[e] = ToWord({own.h + thing.turn, std::min(own.s * thing.saturation, 1.0f), std::min(own.v * thing.brightness, 1.0f)});
                }
            }
        }
        Put(out);
        Say("RANDOM COLORS: UNDO PUTS THE LAST ONES BACK");
    }
    void PutBackGames(const Entries &which) {
        Remember();
        Settle();
        const Set game = GameSet(g.set);
        Set out = Now();
        for (size_t e = 0; e < out.size(); e++) {
            out[e] = which[e] ? game[e] : out[e];
        }
        Put(out);
    }
    void WriteFile() {
        if (g.unsaved < 0 || g.character < 0) {
            return;
        }
        g.unsaved = -1;
        if (!SaveColours(g.character)) {
            Say("NOT SAVED: CANNOT WRITE TO THE PALETTES FOLDER");
        }
    }
    void Undo() {
        Swap(g.undo, g.redo, "NOTHING TO UNDO", "UNDONE");
    }
    // Another character: what is kept from one to the next is where the panel is, and the colour copied
    void TakeCharacter(Machine &machine, int character) {
        WriteFile();
        State next;
        next.on = true;
        next.page = g.page;
        std::copy(std::begin(g.row), std::end(g.row), next.row);
        next.scope = g.scope;
        next.copied = g.copied;
        next.set = g.set;
        next.before = g.before;
        next.hintFor = g.hintFor;
        next.character = character;
        next.presets = SavedSets(character);
        g = std::move(next);
        model::Mark(false);
        if (Viewer()) {
            model::Play(machine, false);
        }
    }
    void End() {
        if (g.on) {
            WriteFile();
            g = State();
            model::Mark(false);
            model::SetPanel({});
        }
    }

    // --- What the player does ---
    const Feature *FindFeature(const char *name) {
        for (const Feature &feature : TheGame().features) {
            if (std::string(feature.name) == name) {
                return &feature;
            }
        }
        return nullptr;
    }
    void StepChoice(const char *name, int by) {
        const Feature *feature = FindFeature(name);
        const int count = feature ? std::max(static_cast<int>(feature->choices.size()), 1) : 1;
        SetFeatureValue(name, (std::clamp(FeatureValue(name), 0, count - 1) + by + count) % count);
    }
    std::string ChoiceName(const char *name) {
        const Feature *feature = FindFeature(name);
        const int value = FeatureValue(name);
        return feature && value >= 0 && value < static_cast<int>(feature->choices.size()) ? feature->choices[static_cast<size_t>(value)] : "";
    }
    // The Fighter page's rows: the viewer's, or those a game's own has
    std::vector<FighterRow> FighterRows() {
        return Viewer() ? std::vector<FighterRow>{kCharacter, kButton, kBackground, kSize, kMoves, kFrame, kSpeed} :
                          std::vector<FighterRow>{kCharacter, kButton, kBackground, kMoves};
    }
    int ViewerRow(FighterRow row) {
        switch (row) {
        case kCharacter: return model::kRowCharacter;
        case kBackground: return model::kRowBackground;
        case kSize: return model::kRowSize;
        case kMoves: return model::kRowAnimation;
        case kFrame: return model::kRowFrame;
        case kSpeed: return model::kRowSpeed;
        default: return -1;
        }
    }
    void StepFighter(Machine &machine, FighterRow row, int by) {
        if (row == kButton) {
            SetButton((g.set + by + Sets()) % Sets());
        } else if (Viewer()) {
            model::ChangeRow(ViewerRow(row), by);
        } else if (row == kMoves) {
            SetFeatureValue(kAnimation, TheDescription().animationStep(machine, FeatureValue(kAnimation), by));
        } else {
            StepChoice(row == kCharacter ? kCharacterChoice : kBackgroundChoice, by);
        }
    }

    bool Act();
    void Across(Machine &machine, int by, bool again) {
        if (g.page == kFighter) {
            const std::vector<FighterRow> rows = FighterRows();
            StepFighter(machine, rows[static_cast<size_t>(std::min(g.row[kFighter], static_cast<int>(rows.size()) - 1))], by);
        } else if (g.page == kColours) {
            const int row = g.row[kColours];
            switch (row) {
            case kPart: TakePart((g.part + by + Parts()) % Parts(), true); break;
            case kColour:
                g.colour = (g.colour + by + kSeen) % kSeen;
                Took();
                break;
            case kScope:
                g.scope = (g.scope + by + kScopes) % kScopes;
                Took();
                break;
            case kLock:
                if (!again) {
                    Act();
                }
                break;
            case kPutBack: break;
            default: Slide(row, by); break;
            }
        } else if (g.page == kSet && g.row[kSet] == kPreset) {
            StepPreset(by);
        }
    }

    // The first button on a row of the Colours or the Set page: false, the row has nothing for it to do (a colour is then
    // pointed at on the character)
    bool Act() {
        if (g.page == kColours) {
            const Entries reach = Reach(g.scope);
            if (g.row[kColours] == kLock) {
                g.locked = g.locked[At()] ? g.locked & ~reach : g.locked | reach;
                Settle();
                return true;
            }
            if (g.row[kColours] == kPutBack) {
                PutBackGames(reach & ~g.locked);
                return true;
            }
            return false;
        }
        const int asked = g.deleteFor;
        g.deleteFor = 0;
        switch (g.row[kSet]) {
        case kPreset: break;
        case kSavePreset: {
            std::string name;
            const bool saved = SaveSet(g.character, g.set, name);
            g.presets = SavedSets(g.character);
            Say(saved ? "SAVED AS PRESET: " + name : "NOT SAVED");
            break;
        }
        case kDeletePreset: {
            const int which = g.preset - Sets() - 1;
            if (which < 0) {
                Say("CHOOSE A SAVED PRESET ON THE PRESET ROW FIRST");
            } else if (!asked) {
                g.deleteFor = kAskFor;
                Say("DELETE " + g.presets[static_cast<size_t>(which)] + "? AGAIN TO DELETE");
            } else {
                const std::string name = g.presets[static_cast<size_t>(which)];
                Say(RemoveSavedSet(g.character, name) ? "DELETED: " + name : "NOT DELETED");
                g.presets = SavedSets(g.character);
                g.preset = 0; // (its colours stay on the character)
            }
            break;
        }
        case kRandom: Randomise(); break;
        case kUndo: Undo(); break;
        case kRedo: Swap(g.redo, g.undo, "NOTHING TO REDO", "DONE AGAIN"); break;
        case kCopy:
            g.copied = Now()[At()];
            Say("COPIED " + Text(static_cast<uint16_t>(g.copied)));
            break;
        case kPaste:
            if (g.copied < 0) {
                Say("COPY A COLOR FIRST");
            } else if (g.locked[At()]) {
                Say("LOCKED: UNLOCK IT TO CHANGE IT");
            } else {
                Remember();
                g.change = Change();
                g.change.from = Now();
                g.change.first = ToHsv(g.change.from[At()]);
                g.change.now = ToHsv(static_cast<uint16_t>(g.copied));
                MakeChange();
                Settle();
            }
            break;
        case kResetSet:
            PutBackGames(Entries().set());
            Say("THE GAME'S COLORS");
            break;
        case kPicture:
            if (Viewer()) {
                model::SavePicture();
            }
            break;
        default: break;
        }
        if (g.row[kSet] != kPreset && g.row[kSet] != kSavePreset && g.row[kSet] != kPicture && g.row[kSet] != kDeletePreset) {
            g.preset = 0;
        }
        return true;
    }

    // One direction at a time: at a press, and again while held, faster after a while. Whether it is time for it
    bool Repeats(uint32_t stick) {
        const bool one = stick == kUp || stick == kDown || stick == kLeft || stick == kRight;
        g.wayFor = one && stick == g.way ? g.wayFor + 1 : 0;
        const bool fresh = one && stick != g.way;
        g.way = stick;
        const int every = g.wayFor >= kFasterAfter ? kFasterEvery : kHeldEvery;
        return fresh || (one && g.wayFor >= kHeldFirst && (g.wayFor - kHeldFirst) % every == 0);
    }
    void StopPicking() {
        g.picking = false;
        model::Mark(false);
    }
    // A colour pointed at on the character: the mark moved, and what is under it chosen as it goes
    void SteerPick(Machine &machine, uint32_t stick, uint32_t pressed) {
        const model::Buttons &buttons = model::PanelButtons();
        if (pressed & (buttons.pause.bit | buttons.move.bit)) {
            StopPicking();
            if (pressed & buttons.move.bit) {
                g.part = g.pickPart;
                g.colour = g.pickColour;
                Took();
            }
            return;
        }
        g.wayFor = stick ? g.wayFor + 1 : 0;
        // (a pixel at a press, then slowly, then faster)
        const int by = g.wayFor == 1 ? 1 : g.wayFor < 12 ? 0 : g.wayFor < 40 ? 1 : 3;
        g.pickX = std::clamp(g.pickX + (stick & kRight ? by : stick & kLeft ? -by : 0), 0, machine.PictureWidth() - 1);
        g.pickY = std::clamp(g.pickY + (stick & kDown ? by : stick & kUp ? -by : 0), 0, Video::kHeight - 1);
        model::Mark(true, g.pickX, g.pickY);
        const int entry = model::EntryAt(machine, g.pickX, g.pickY);
        if (entry < 0 || entry >= Parts() * kInRow || entry % kInRow >= kSeen || entry == static_cast<int>(At())) {
            return;
        }
        // (a palette the game has put something else in, a costume's say, is not the set's: the board's is not what was shown)
        int lines = 0;
        const uint32_t first = TheDescription().showSet(machine, g.character, g.set, lines);
        if (!first || entry / kInRow >= lines ||
            (machine.Read16(first + static_cast<uint32_t>(entry) * 2) & 0x0FFF) != g.shown[static_cast<size_t>(entry)]) {
            return;
        }
        g.colour = entry % kInRow;
        TakePart(entry / kInRow, false);
    }
    void NextPage(int by) {
        g.page = (g.page + by + kPages) % kPages;
        g.preset = 0;
        g.hintFor = kHintFor;
    }

    void Steer(Machine &machine, uint32_t held) {
        const model::Buttons &buttons = model::PanelButtons();
        const uint32_t pressed = held & ~g.before, let = g.before & ~held;
        g.before = held;
        if ((pressed & kStart) && Viewer()) {
            g.playing = !g.playing;
            model::Play(machine, g.playing);
            g.hintFor = kHintFor;
            g.compare = false;
            StopPicking();
        }
        if (g.playing) {
            return;
        }
        const uint32_t stick = held & (kUp | kDown | kLeft | kRight);
        // (the third button held shows the game's own; tapped, for a game with no fourth, it is the page's)
        g.compare = (held & buttons.centre.bit) != 0;
        const bool tapped = !buttons.hide.bit && (let & buttons.centre.bit) && g.compareFor > 0 && g.compareFor <= kTapFor;
        g.compareFor = g.compare ? g.compareFor + 1 : 0;
        if (g.picking) {
            SteerPick(machine, stick, pressed);
            return;
        }
        if (pressed & buttons.move.bit) {
            g.moving = true;
            g.moved = false;
        }
        if (g.moving && (held & buttons.move.bit)) {
            g.moved = g.moved || stick;
            if (Viewer()) {
                model::MoveView(stick);
            }
            g.way = stick;
            g.wayFor = 0;
            return;
        }
        if (std::exchange(g.moving, false) && !g.moved) {
            Undo(); // (let go of, having moved nothing)
        }
        if ((pressed & buttons.hide.bit) || tapped) {
            NextPage(1);
        }
        if (pressed & buttons.pause.bit) {
            if (g.page == kColours || g.page == kSet) {
                if (!Act() && Viewer()) {
                    // (held still, and the mark put on the character's middle)
                    g.picking = true;
                    model::Pause(model::Paused() || model::HasAnimation());
                    g.pickPart = g.part;
                    g.pickColour = g.colour;
                    model::Middle(g.pickX, g.pickY);
                    g.pickX = std::clamp(g.pickX, 0, machine.PictureWidth() - 1);
                    g.pickY = std::clamp(g.pickY, 0, Video::kHeight - 1);
                    model::Mark(true, g.pickX, g.pickY);
                    g.wayFor = 0;
                    return;
                }
            } else if (Viewer() && model::HasAnimation()) {
                model::Pause(!model::Paused());
            }
        }
        const bool again = stick && stick == g.way;
        if (!Repeats(stick)) {
            return;
        }
        const int across = stick == kRight ? 1 : stick == kLeft ? -1 : 0, down = stick == kDown ? 1 : stick == kUp ? -1 : 0;
        if (g.page == kHidden) {
            if (Viewer()) {
                model::ChangeRow(across ? (model::Paused() ? model::kRowFrame : model::kRowAnimation) : model::kRowSize, across ? across : -down);
            }
        } else if (down) {
            const int rows = static_cast<int>(g.rows.size());
            for (int n = 0; n < rows; n++) { // (past the rows with nothing to change just now)
                g.row[g.page] = (g.row[g.page] + down + rows) % rows;
                if (!g.rows[static_cast<size_t>(g.row[g.page])].dim) {
                    break;
                }
            }
            g.deleteFor = 0;
        } else {
            Across(machine, across, again);
        }
    }

    // --- What is shown ---
    // The player's set made the one being edited, and its palettes put where the board shows them from
    void ShowColours(Machine &machine) {
        g.shown = g.compare ? GameSet(g.set) : Now();
        if (g.blink > 0 && !g.compare && g.page == kColours && g.blink / kBlinkEvery % 2) {
            // (what a change would reach, seen on the character)
            const Entries reach = Changed();
            for (size_t e = 0; e < g.shown.size(); e++) {
                if (reach[e]) {
                    const uint16_t c = g.shown[e];
                    g.shown[e] = 2 * Level(c, 0) + 3 * Level(c, 1) + Level(c, 2) > 45 ? Word(0, 0, 0) : Word(15, 15, 15);
                }
            }
        }
        int lines = 0;
        const uint32_t first = TheDescription().showSet(machine, g.character, g.set, lines);
        for (int e = 0; first && e < std::min(lines, Parts()) * kInRow; e++) {
            const uint32_t at = first + static_cast<uint32_t>(e) * 2;
            machine.Write16(at, static_cast<uint16_t>((machine.Read16(at) & 0xF000) | g.shown[static_cast<size_t>(e)])); // (the brightness kept)
        }
    }

    void FillFighter(Panel &p) {
        Panel viewer;
        if (Viewer()) {
            model::FillRows(viewer);
            p.times = viewer.times;
            p.frame = viewer.frame;
            p.paused = viewer.paused;
        }
        for (const FighterRow row : FighterRows()) {
            if (row == kButton) {
                p.rows.push_back({"Colors", SetName(g.set), false, false, g.set != 0});
            } else if (Viewer()) {
                p.rows.push_back(viewer.rows[static_cast<size_t>(ViewerRow(row))]);
            } else if (row == kMoves) {
                const auto &names = TheDescription().animationNames();
                const int choice = std::clamp(FeatureValue(kAnimation), 0, static_cast<int>(names.size()) - 1);
                p.rows.push_back({"Animation", choice ? names[static_cast<size_t>(choice)] : "Standing", false, true, choice != 0});
            } else {
                p.rows.push_back({row == kCharacter ? "Character" : "Background", ChoiceName(row == kCharacter ? kCharacterChoice : kBackgroundChoice)});
            }
        }
    }
    void Fill(Panel &p) {
        p.tabs = {"Fighter", "Colors", "Set"};
        p.tab = g.page;
        p.chosen = g.row[g.page];
        const Set &now = Now();
        const Set game = GameSet(g.set);
        const std::string button = SetName(g.set);
        const Entries reach = Reach(g.scope);
        if (g.page == kFighter) {
            FillFighter(p);
            return;
        }
        if (g.page == kSet) {
            const std::vector<std::string> list = Sources();
            p.rows.resize(kSetRows);
            p.rows[kPreset] = {"Preset", g.preset ? list[static_cast<size_t>(g.preset) - 1] : "-", false, false, g.preset != 0};
            p.rows[kSavePreset] = {"Save as a preset", ""};
            p.rows[kDeletePreset] = {"Delete preset", "", g.preset <= Sets()};
            p.rows[kRandom] = {"Random colors", "", false, true};
            p.rows[kUndo] = {"Undo", "", g.undo.empty()};
            p.rows[kRedo] = {"Redo", "", g.redo.empty()};
            p.rows[kCopy] = {"Copy the color", "", false, true};
            p.rows[kPaste] = {"Paste the color", "", g.copied < 0};
            p.rows[kResetSet] = {"Reset set", "", now == game, true};
            p.rows[kPicture] = {"Save picture", "", !Viewer()};
            p.rows[kCopy].chip = Shown(now[At()]);
            p.rows[kPaste].chip = g.copied >= 0 ? Shown(static_cast<uint16_t>(g.copied)) : 0;
            return;
        }
        const uint16_t colour = now[At()];
        const bool sliding = g.change.on && !g.change.levels;
        const Hsv hsv = sliding ? g.change.now : ToHsv(colour);
        p.rows.resize(kColourRows);
        p.rows[kPart] = {"Part", PartName(g.part) + "  " + std::to_string(g.part + 1) + "/" +
                                     std::to_string(Parts())};
        p.rows[kColour] = {"Color", std::to_string(g.colour + 1) + "/" + std::to_string(kSeen)};
        p.rows[kScope] = {"Change", kScopeNames[g.scope]};
        const auto percent = [](float v) { return std::to_string(static_cast<int>(v * 100 + 0.5f)); };
        p.rows[kHue] = {"Hue", std::to_string(static_cast<int>(hsv.h + 0.5f) % 360), false, true};
        p.rows[kSaturation] = {"Saturation", percent(hsv.s)};
        p.rows[kBrightness] = {"Brightness", percent(hsv.v)};
        p.rows[kRed] = {"Red", std::to_string(Level(colour, 0))};
        p.rows[kGreen] = {"Green", std::to_string(Level(colour, 1))};
        p.rows[kBlue] = {"Blue", std::to_string(Level(colour, 2))};
        // (each slider's bar: the colour as it would be all the way along)
        constexpr int kCells = 24;
        for (int cell = 0; cell < kCells; cell++) {
            const float along = static_cast<float>(cell) / (kCells - 1);
            const int level = static_cast<int>(along * 15 + 0.5f);
            p.rows[kHue].bar.push_back(Shown(ToWord({along * 359, std::max(hsv.s, 0.6f), std::max(hsv.v, 0.7f)})));
            p.rows[kSaturation].bar.push_back(Shown(ToWord({hsv.h, along, std::max(hsv.v, 0.3f)})));
            p.rows[kBrightness].bar.push_back(Shown(ToWord({hsv.h, hsv.s, along})));
            p.rows[kRed].bar.push_back(Shown(Word(level, Level(colour, 1), Level(colour, 2))));
            p.rows[kGreen].bar.push_back(Shown(Word(Level(colour, 0), level, Level(colour, 2))));
            p.rows[kBlue].bar.push_back(Shown(Word(Level(colour, 0), Level(colour, 1), level)));
        }
        p.rows[kHue].at = hsv.h / 360;
        p.rows[kSaturation].at = hsv.s;
        p.rows[kBrightness].at = hsv.v;
        for (int n = 0; n < 3; n++) {
            p.rows[static_cast<size_t>(kRed + n)].at = static_cast<float>(Level(colour, n)) / 15;
        }
        p.rows[kLock] = {"Locked", g.locked[At()] ? "Yes" : "No", false, true, g.locked[At()]};
        p.rows[kPutBack] = {"Game's color back", "", ((reach & ~g.locked).none())};
        // The part's colours, and the one chosen beside the game's
        p.swatchesAfter = kColour;
        for (int n = 0; n < kSeen; n++) {
            const size_t e = static_cast<size_t>(g.part * kInRow + n);
            p.swatches.push_back({Shown(now[e]), reach[e], g.locked[e]});
        }
        p.swatch = g.colour;
        p.was = Shown(game[At()]);
        p.now = Shown(colour);
        p.colour = Text(colour);
    }

    void MakePanel() {
        const model::Buttons &buttons = model::PanelButtons();
        const std::string page = buttons.hide.bit ? buttons.hide.name : buttons.centre.name;
        Panel p;
        p.shown = !g.playing && g.page != kHidden;
        p.right = !Viewer();
        p.note = g.saidFor > 0 ? g.said : Viewer() ? model::Note(!p.shown && !g.playing) : std::string();
        if (g.playing) {
            if (g.hintFor) {
                p.hints = {{"START", "Back to the editor"}};
            }
        } else if (!p.shown) {
            if (g.hintFor) {
                p.hints = {{page, "Fighter"}};
                if (Viewer()) {
                    p.hints.push_back({"<>", model::Paused() ? "Frame" : "Animation"});
                    p.hints.push_back({"^v", "Size"});
                    p.hints.push_back({buttons.pause.name, model::Paused() ? "Play" : "Pause"});
                }
            }
        } else {
            Fill(p);
            const int rows = static_cast<int>(p.rows.size());
            p.chosen = g.row[g.page] = std::clamp(g.row[g.page], 0, rows - 1);
            if (g.picking) {
                p.hints = {{"STICK", "Point at a color"}, {buttons.pause.name, "Take it"}, {buttons.move.name, "Back"}};
            } else {
                const bool acts = g.page == kSet || (g.page == kColours && (g.row[kColours] == kLock || g.row[kColours] == kPutBack));
                if (Viewer() || acts) {
                    p.hints.push_back({buttons.pause.name, acts ? "Do it" : g.page == kColours ? "Pick" : model::Paused() ? "Play" : "Pause"});
                }
                p.hints.push_back({buttons.move.name, "Undo"});
                p.hints.push_back({page, "Page"});
                p.hints.push_back({buttons.centre.name + (buttons.hide.bit ? "" : " held"), "Original"});
                if (Viewer()) {
                    p.hints.push_back({buttons.move.name + "+stick", "Move"});
                    p.hints.push_back({"START", "Play"});
                }
            }
        }
        g.rows = p.rows;
        model::SetPanel(std::move(p));
    }

    // --- The menu's commands ---
    void Start(Machine &machine) {
        End();
        // (the colours made are the files': they are used in play only with the feature on)
        if (!FeatureOn("custom_colours")) {
            SetFeature("custom_colours", true);
        }
        SetFeatureForNow(kAnimation, 0);
        g.on = true;
        g.hintFor = kHintFor;
        TheDescription().startViewer(machine);
    }
    void ResetSet(Machine &) {
        if (g.on && g.character >= 0) {
            PutBackGames(Entries().set());
        }
    }
    void RandomSet(Machine &) {
        if (g.on && g.character >= 0) {
            Randomise();
        }
    }
    void ResetCharacter(Machine &) {
        if (!g.on || g.character < 0) {
            return;
        }
        // (each set changed can be undone)
        const int set = g.set;
        for (int n = 0; n < Sets(); n++) {
            SetButton(n);
            if (Now() != GameSet(n)) {
                PutBackGames(Entries().set());
            }
        }
        SetButton(set);
    }
} // namespace

const char *EditorAnimation() {
    return g.on ? kAnimation : nullptr;
}
void EndEditor() {
    End();
}

// Before every frame (BeforeFrame): the editor ends with the viewer (the menu's Reset, another mode, a state
// loaded), and keeps Custom colours on while it runs (switched off, the files' colours would be put back under it)
void EditorCheck() {
    if (g.on && !TheDescription().viewerOn()) {
        End();
    } else if (g.on && !FeatureOn("custom_colours")) {
        SetFeature("custom_colours", true);
    }
}
// Before the files are read again: what was changed is written first, and the next slider begins from what they have
void EditorBeforeReload() {
    WriteFile();
    Settle();
}

void EditorBeforeFrame(Machine &machine) {
    if (!g.on) {
        return;
    }
    if (const int character = TheDescription().viewerCharacter(); character != g.character) {
        TakeCharacter(machine, character);
    }
    const uint32_t held = machine.players[0];
    if (!g.playing) {
        machine.players[0] = 0;
    }
    if (RunningAhead()) { // (a frame run ahead, and taken back: as the frame before it)
        machine.players[0] &= static_cast<uint16_t>(~kStart);
        ShowColours(machine);
        return;
    }
    Steer(machine, held);
    machine.players[0] = g.playing ? static_cast<uint16_t>(machine.players[0] & ~kStart) : 0;
    // The animation that shows the part chosen (the game may take a moment to find out: asked each frame)
    if (g.wanted >= 0) {
        const int animation = TheDescription().animationForLine ? TheDescription().animationForLine(machine, g.wanted) : -1;
        if (animation >= 0) {
            SetFeatureForNow(kAnimation, animation);
            if (Viewer()) {
                model::Pause(false);
            }
        }
        if (animation != -2) {
            g.wanted = -1;
        }
    }
    if (g.unsaved >= 0 && ++g.unsaved > kSaveAfter) {
        WriteFile();
    }
    g.deleteFor = std::max(g.deleteFor - 1, 0);
    ShowColours(machine);
    g.blink = std::max(g.blink - 1, 0);
    g.hintFor = std::max(g.hintFor - 1, 0);
    MakePanel();
    g.saidFor = std::max(g.saidFor - 1, 0);
}

void RegisterEditor() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "Alternative modes",
                          "Point at a color on the character, and slide it and its shades to another."});
    game.commands.push_back({"colours_edit", kPage, "Start",
                             "The model viewer's character with a panel to change its colors, worked with player 1's controls. "
                             "What you make is saved as you go and used in every fight (Display, Custom colours).",
                             Start});
    std::vector<const char *> names = TheDescription().animationNames();
    names[0] = "Standing";
    game.features.push_back({kAnimation, kPage, "Animation", "What the character does in the editor. The panel has this row too.",
                             kFeatureSession, std::move(names)});
    game.commands.push_back({"colours_reset_set", kPage, "Game's colours for this set",
                             "While editing: every colour of the set being edited back to the game's.", ResetSet});
    game.commands.push_back({"colours_random", kPage, "Random colours for this set",
                             "While editing: new colors for the set being edited, each thing's shades together.", RandomSet});
    game.commands.push_back({"colours_reset_character", kPage, "Game's colours for this character",
                             "While editing: every set of the character being edited back to the game's colours.", ResetCharacter});
}

} // namespace cps2recomp::colours
