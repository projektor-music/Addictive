/*
  ==============================================================================

    Randomization.h
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <optional>

#include "Graphics/Components/Interactive/MenuNode.h"

class PresetSession;
class PresetTarget;

//==============================================================================
/** The Randomization folder every rolling component shows, and the small actions its leaves share. Message thread only. */
class Randomization final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    Randomization() = delete;

    /** The folder's leaf ids; a Vary leaf is varyIdPrefix followed by its percent. */
    static inline const juce::String randomizeId { "random.randomize" };
    static inline const juce::String varyIdPrefix { "random.vary." };
    static inline const juce::String randomPresetId { "random.preset" };

    /** Vary's amounts, in percent of a control's travel. */
    static constexpr std::array<int, 3> varyPercents { 10, 25, 50 };

    /** Whether a folder offers Random Preset at all, and if so whether its folder holds a preset. */
    enum class Presets { None, Empty, Available };

    /** "Randomization": Randomize, a "Vary" folder of varyPercents, and Random Preset unless `presets` is None, enabled only when Available; every leaf keeps the menu open. */
    [[nodiscard]] static MenuNode folder(Presets presets);

    /** A Vary leaf's amount, 0..1, or nullopt for any other id. */
    [[nodiscard]] static std::optional<float> varyAmountOf(const juce::String& id);

    /** Whether `folderPath` under PresetLibrary::userRoot() lists any preset. */
    [[nodiscard]] static bool hasPresets(const juce::String& folderPath);

    /** Loads a random preset of `target`'s folder through `session` under `sessionKey`; false when the folder is empty. */
    static bool loadRandomPreset(PresetTarget& target, PresetSession& session, const juce::String& sessionKey, juce::Random& random);

    /** Writes `normalised`, clamped to 0..1, to `parameter` as one host gesture. */
    static void write(juce::RangedAudioParameter& parameter, float normalised);

    /** `value` moved by up to `amount` either way, drawn from `random`. */
    [[nodiscard]] static float nudge(float value, float amount, juce::Random& random);
};
