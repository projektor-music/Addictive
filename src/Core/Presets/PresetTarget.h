/*
  ==============================================================================

    PresetTarget.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

//==============================================================================
/** What one preset browser captures, applies and resets; message thread unless a method says otherwise. */
class PresetTarget
{
public:
    virtual ~PresetTarget() = default;

    /** The stamp's presetComponent value, e.g. "overtone" or "effect.reverb". */
    [[nodiscard]] virtual juce::String getComponentId() const = 0;

    /** The library sub-folder, '/'-separated, e.g. "Overtone" or "Effects/Reverb". */
    [[nodiscard]] virtual juce::String getFolderPath() const = 0;

    /** A stamped tree holding exactly what this target owns. */
    [[nodiscard]] virtual juce::ValueTree capture() const = 0;

    /** Applies a tree that already passed PresetFormat::check(); anything the tree lacks goes to its default. */
    virtual void apply(const juce::ValueTree& state) = 0;

    /** Returns everything this target's Init entry covers to its default. */
    virtual void resetToDefault() = 0;

    /** Clears `out` and fills it with every owned value that counts as an edit, in a fixed order, for the modified check. */
    virtual void readOwnedValues(std::vector<float>& out) const = 0;

    /** Clears `out` and fills it with the default of every value readOwnedValues() reads, in the same order. */
    virtual void readDefaultValues(std::vector<float>& out) const = 0;
};
