/*
  ==============================================================================

    GlobalPresetTarget.cpp

  ==============================================================================
*/

#include "GlobalPresetTarget.h"

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Presets/PresetFormat.h"
#include "Core/Presets/PresetSession.h"

//==============================================================================

GlobalPresetTarget::GlobalPresetTarget(ParameterRegistry& parametersToUse, DomainStateRegistry& domainStateToUse,
                                       PresetSession& sessionToUse, std::function<void()> onAppliedToUse,
                                       std::function<void(const juce::ValueTree&)> onLoadedToUse)
    : parameters(parametersToUse), domainState(domainStateToUse), session(sessionToUse),
      onApplied(std::move(onAppliedToUse)), onLoaded(std::move(onLoadedToUse))
{
}

juce::String GlobalPresetTarget::getComponentId() const
{
    return PresetFormat::globalComponentId;
}

juce::String GlobalPresetTarget::getFolderPath() const
{
    return "Global";
}

juce::ValueTree GlobalPresetTarget::capture() const
{
    // copyState() first, then augment. A host may call this from a thread that is neither the audio
    // nor the message thread, and JUCE's own documentation names that as the reason copyState()
    // exists -- so mutating apvts.state in place would be a data race against the message thread.
    auto state = parameters.getAudioProcessorValueTreeState().copyState();
    domainState.writeInto(state);
    session.writeInto(state);
    PresetFormat::stamp(state, PresetFormat::globalComponentId);

    return state;
}

void GlobalPresetTarget::apply(const juce::ValueTree& state)
{
    // replaceState() sends the parameter changes onward immediately, which is why domain state goes first.
    domainState.readFrom(state);

    if (onLoaded)
        onLoaded(state);

    parameters.getAudioProcessorValueTreeState().replaceState(state);
    session.readFrom(state);

    if (onApplied)
        onApplied();
}

void GlobalPresetTarget::resetToDefault()
{
    session.clear();
    domainState.resetAllToDefault();
    parameters.resetAllToDefault();

    if (onApplied)
        onApplied();
}

void GlobalPresetTarget::readOwnedValues(std::vector<float>& out) const
{
    out.clear();

    for (const auto* parameter : parameters.getAudioProcessorValueTreeState().processor.getParameters())
        if (const auto* ranged = dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            ranged == nullptr || ParameterConfigs::countsAsEdit(ranged->getParameterID()))
            out.push_back(parameter->getValue());

    for (const auto handle : domainState.getAllHandles())
        if (domainState.countsAsEdit(handle))
            domainState.appendValues(handle, out);
}

void GlobalPresetTarget::readDefaultValues(std::vector<float>& out) const
{
    out.clear();

    for (const auto* parameter : parameters.getAudioProcessorValueTreeState().processor.getParameters())
        if (const auto* ranged = dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            ranged == nullptr || ParameterConfigs::countsAsEdit(ranged->getParameterID()))
            out.push_back(parameter->getDefaultValue());

    for (const auto handle : domainState.getAllHandles())
        if (domainState.countsAsEdit(handle))
            domainState.appendDefaultValues(handle, out);
}
