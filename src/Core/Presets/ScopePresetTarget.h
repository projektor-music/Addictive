/*
  ==============================================================================

    ScopePresetTarget.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Presets/PresetTarget.h"

#include <functional>

class ParameterRegistry;

//==============================================================================
/** One ParameterScope's parameters and domain-state entries, minus `excludedEntryIds`. */
class ScopePresetTarget final : public PresetTarget
{
public:
    /**
        Takes the scope's parameter IDs and handles once; both registries must outlive this.

        `onLoaded`, optional, runs in apply() directly after the domain-state read, with the loaded state.
    */
    ScopePresetTarget(ParameterRegistry& parameters, DomainStateRegistry& domainState, ParameterScope scope,
                      juce::String componentId, juce::String folderPath, juce::StringArray excludedEntryIds,
                      std::function<void(const juce::ValueTree&)> onLoaded = {},
                      std::function<juce::String(const juce::String& liveId)> toStoredId = {});

    /** The id passed at construction. */
    [[nodiscard]] juce::String getComponentId() const override;

    /** The folder passed at construction. */
    [[nodiscard]] juce::String getFolderPath() const override;

    /** A stamped PARAMETERS root with one PARAM per parameter in plain units, plus the owned domain-state entries. */
    [[nodiscard]] juce::ValueTree capture() const override;

    /** Domain state first, then each parameter, notifying the host only for a value that changed. */
    void apply(const juce::ValueTree& state) override;

    /** The whole scope, excluded entries included, so the dock's Init still clears every assignment. */
    void resetToDefault() override;

    /** Every owned parameter's normalised value, then every owned entry's values. */
    void readOwnedValues(std::vector<float>& out) const override;

    /** Every owned parameter's default, then every owned entry's defaults, in readOwnedValues() order. */
    void readDefaultValues(std::vector<float>& out) const override;

private:
    ParameterRegistry& parameters;
    DomainStateRegistry& domainState;
    const ParameterScope scope;
    const juce::String componentId, folderPath;

    // getParameterIds(scope), taken once.
    const juce::StringArray parameterIds;

    // getHandles(scope) minus the excluded IDs.
    const std::vector<DomainStateRegistry::Handle> handles;

    std::function<void(const juce::ValueTree&)> onLoaded;

    // Maps a live id to the id stored in a file, identity when empty, so generator N saves under generator 1's names.
    std::function<juce::String(const juce::String& liveId)> toStoredId;

    /** `liveId` as a preset file names it. */
    [[nodiscard]] juce::String storedId(const juce::String& liveId) const;
};
