/*
  ==============================================================================

    GlobalPresetTarget.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Presets/PresetTarget.h"

#include <functional>

class ParameterRegistry;
class DomainStateRegistry;
class PresetSession;

//==============================================================================
/** The whole plugin: every parameter, every domain-state entry and the session. */
class GlobalPresetTarget final : public PresetTarget
{
public:
    /**
        `onApplied` runs after every apply and reset; the processor passes its effects reconcile.

        `onLoaded`, optional, runs in apply() directly after the domain-state read, with the loaded state.
    */
    GlobalPresetTarget(ParameterRegistry& parameters, DomainStateRegistry& domainState,
                       PresetSession& session, std::function<void()> onApplied,
                       std::function<void(const juce::ValueTree&)> onLoaded = {});

    /** PresetFormat::globalComponentId. */
    [[nodiscard]] juce::String getComponentId() const override;

    /** "Global". */
    [[nodiscard]] juce::String getFolderPath() const override;

    /** Safe from any thread, because a host may call getStateInformation() off the message thread. */
    [[nodiscard]] juce::ValueTree capture() const override;

    /** Domain state first, parameters second, so a listener never sees new parameters against old domain state. */
    void apply(const juce::ValueTree& state) override;

    /** Clears the session too, so every browser falls back to Init. */
    void resetToDefault() override;

    /** Every processor parameter's normalised value, then every domain-state entry's values. */
    void readOwnedValues(std::vector<float>& out) const override;

    /** Every processor parameter's default, then every domain-state entry's defaults, in readOwnedValues() order. */
    void readDefaultValues(std::vector<float>& out) const override;

private:
    ParameterRegistry& parameters;
    DomainStateRegistry& domainState;
    PresetSession& session;
    std::function<void()> onApplied;
    std::function<void(const juce::ValueTree&)> onLoaded;
};
