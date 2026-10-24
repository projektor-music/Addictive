/*
  ==============================================================================

    EffectUi.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Canvas/EffectUiContext.h"

#include <memory>
#include <vector>

class EffectVisualizerComponent;

//==============================================================================
/** What the effects surfaces know about each type, without an instance. Message thread. */
class EffectUi
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    EffectUi() = delete;

    /** `slot`'s Visualizer; the placeholder for a type with no Visualizer of its own yet. */
    [[nodiscard]] static std::unique_ptr<EffectVisualizerComponent> createVisualizer(int slot, EffectUiContext& context);

    /** `slot`'s pop-out editor; the generic editor for a type with no editor of its own yet. */
    [[nodiscard]] static std::unique_ptr<juce::Component> createEditor(int slot, EffectUiContext& context);

    /** The mode menu's labels in EffectConfigs' frozen order; empty for a type with no modes. */
    [[nodiscard]] static std::vector<juce::String> modeLabels(EffectType type);

    /** The option menu's title ("Tonality", "Time Mode", "Detector", "Voices", "Slope"), or "" for none. */
    [[nodiscard]] static juce::String optionTitle(EffectType type);

    /** The option menu's labels in the selected `mode`; index i is option value i, except Voices where it is i + 2 and Slope where it is FilterEffect::slopesFor(mode)[i]. */
    [[nodiscard]] static std::vector<juce::String> optionLabels(EffectType type, int mode);

    /** The option value menu index `index` stands for; the identity except for Voices. */
    [[nodiscard]] static int optionValueForIndex(EffectType type, int index);

    /** The menu index option value `value` shows at; the identity except for Voices. */
    [[nodiscard]] static int indexForOptionValue(EffectType type, int value);

    /** `parameterIndex`'s manual anchor: "{idPrefix}.{key}" once the type's manual exists, else "effectParameter". */
    [[nodiscard]] static juce::String manualAnchor(EffectType type, int parameterIndex);

    /** Whether the type has its own manual section yet; flipped as each type's manual is written. */
    [[nodiscard]] static bool hasOwnManual(EffectType type);

    /** The type's manual scope anchor: its id prefix once its manual exists, else the Effects section. */
    [[nodiscard]] static juce::String chapterAnchor(EffectType type);

    /** An EQ band's type names, in EqBandType order. */
    [[nodiscard]] static std::vector<juce::String> eqBandTypeLabels();

    /** An EQ band's slope names, in EqSlope order. */
    [[nodiscard]] static std::vector<juce::String> eqSlopeLabels();

    /** An EQ band's placement names, in EqPlacement order. */
    [[nodiscard]] static std::vector<juce::String> eqPlacementLabels();
};
