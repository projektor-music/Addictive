/*
  ==============================================================================

    ModTargetPath.h
    Created: 29 Oct 2026 9:09:52pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================

/** One live effects cable: its name and its four modulatable values. */
struct LiveCable
{
    /** "<source instance> > <destination instance>". */
    juce::String name;
    ModTarget sourceGain = ModTarget::None;
    ModTarget destinationGain = ModTarget::None;
    ModTarget mute = ModTarget::None;
    ModTarget solo = ModTarget::None;
};

/** Where a modulation target sits in the plugin, for the add-parameter menu and a card's name. */
class ModTargetPath final
{
public:
    /** Nothing to construct: this type is a named scope for shared functions, not an object. */
    ModTargetPath() = delete;

    /** One level of a path; `onLabel` is false for a grouping folder a card name skips. */
    struct Level
    {
        juce::String text;
        bool onLabel = true;

        bool operator==(const Level&) const = default;
    };

    /** The five top folders, in menu order: Generate, Mix, Effect, Assign, Modulation. */
    [[nodiscard]] static const juce::StringArray& topFolders();

    /** `target`'s levels, top folder first and its own name last; a cable target missing from `cables` sits under its instance with the router's name. */
    [[nodiscard]] static std::vector<Level> of(ModTarget target, const ModulationUiState& state,
                                               const std::vector<LiveCable>& cables);

    /** `target`'s card name: its on-label levels below the top folder, one per line, and an Assign target's base name lines plus its leaf. */
    [[nodiscard]] static juce::String cardLabel(ModTarget target, const ModulationUiState& state,
                                                const std::vector<LiveCable>& cables);

    /** The effect slot whose numbers hold `target`, or -1 for a target outside the effect family. */
    [[nodiscard]] static int effectSlotOf(ModTarget target);

private:
    /** `name` without `parent + " "` at its front, or `name` unchanged. */
    [[nodiscard]] static juce::String stripParent(const juce::String& name, const juce::String& parent);
};
