/*
  ==============================================================================

    EffectRandomizer.h
    Created: 6 Dec 2026 6:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"

//==============================================================================
/** The Randomization folder's actions on one effect instance: Randomize, Vary and Random Preset; the folder itself is Randomization's. Message thread only. */
class EffectRandomizer final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    EffectRandomizer() = delete;

    /** Runs Randomization leaf `id` on `slot`, returning false for any other id. */
    static bool perform(const juce::String& id, int slot, EffectUiContext& context, juce::Random& random);

    /** Draws every randomizable row of `slot` over its travel, then its mode and option; a Filter draws its cutoff from the half of the travel its type suits. */
    static void randomize(int slot, ParameterRegistry& parameters, EffectsPatch& patch, juce::Random& random);

    /** Moves every randomizable row of `slot` by up to `amount`, 0..1, of its travel either way, clamped; the mode and option stay. */
    static void vary(int slot, float amount, ParameterRegistry& parameters, juce::Random& random);

    /** Loads a random preset of `slot`'s type through `context`'s session under `slot`'s key; false without a session or a preset. */
    static bool loadRandomPreset(int slot, EffectUiContext& context, juce::Random& random);

    /** Whether `slot`'s type folder under PresetLibrary::userRoot() lists any preset. */
    [[nodiscard]] static bool hasPresets(int slot);

    /** Whether table row `key` may move: never mix, output, makeup, autoGain or gainScale, so a roll never jumps the effect's loudness or balance. */
    [[nodiscard]] static bool isRandomizable(const juce::String& key);
};
