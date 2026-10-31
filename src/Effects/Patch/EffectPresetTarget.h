/*
  ==============================================================================

    EffectPresetTarget.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Presets/PresetTarget.h"

class EffectsPatch;
class ParameterRegistry;

//==============================================================================
/**
    One effect instance's parameters, mode, option, EQ bands and DC filter; never bypass, position or cables.

    Parameters are keyed by spec key rather than by set, so a preset loads into any instance of the same type.
*/
class EffectPresetTarget final : public PresetTarget
{
public:
    /** Bound to the instance at `slot`; the patch and both registries must outlive this. */
    EffectPresetTarget(EffectsPatch& patch, ParameterRegistry& parameters, DomainStateRegistry& domainState, int slot);

    /** "effect." followed by the type's id prefix. */
    [[nodiscard]] juce::String getComponentId() const override;

    /** "Effects/" followed by the type's display name. */
    [[nodiscard]] juce::String getFolderPath() const override;

    /** A stamped PARAMETERS root with one PARAM per spec in plain units, plus one EFFECT child. */
    [[nodiscard]] juce::ValueTree capture() const override;

    /** Parameters notify the host only for a value that changed; the rest goes through the patch's setters. */
    void apply(const juce::ValueTree& state) override;

    /** apply() of an empty tree, so every owned value takes its default. */
    void resetToDefault() override;

    /** Every spec parameter's normalised value, then mode, option, EQ lanes and DC filter. */
    void readOwnedValues(std::vector<float>& out) const override;

    /** The defaults apply() falls back to for each value readOwnedValues() reads, in the same order. */
    void readDefaultValues(std::vector<float>& out) const override;

private:
    static inline const juce::Identifier effectNodeID     { "EFFECT" };
    static inline const juce::Identifier eqBandNodeID     { "EQBAND" };
    static inline const juce::Identifier modeProperty     { "mode" };
    static inline const juce::Identifier optionProperty   { "option" };
    static inline const juce::Identifier dcFilterProperty { "dcFilter" };
    static inline const juce::Identifier preFilterProperty { "preFilter" };
    static inline const juce::Identifier postFilterProperty { "postFilter" };
    static inline const juce::Identifier bandProperty     { "band" };
    static inline const juce::Identifier laneProperties[EffectConfigs::eqBandLaneCount] { "type", "slope", "placement", "enabled" };

    EffectsPatch& patch;
    ParameterRegistry& parameters;
    DomainStateRegistry& domainState;
    const int slot;
    const EffectType type;
    DomainStateRegistry::Handle modeHandle, optionHandle, eqBandHandle, dcFilterHandle, preFilterHandle, postFilterHandle;
};
