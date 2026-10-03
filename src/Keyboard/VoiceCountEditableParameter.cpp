/*
  ==============================================================================

    VoiceCountEditableParameter.cpp
    Created: 3 Oct 2026 3:02:38pm
    Author:  Projektor

  ==============================================================================
*/

#include "VoiceCountEditableParameter.h"

//==============================================================================

VoiceCountEditableParameter::VoiceCountEditableParameter(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                                                         DomainStateRegistry::Handle handle)
    : DomainStateEditableParameter(registry, watcher, handle, 0, "Voices", ParameterFormats::Unit::Normalised, 0)
{
}

juce::String VoiceCountEditableParameter::getTextForValue(float normalised, int maximumLength) const
{
    const int count = juce::roundToInt(getNormalisableRange().convertFrom0to1(normalised));
    const juce::String text = count == 1 ? juce::String("1 (Mono)") : juce::String(count);

    return maximumLength > 0 ? text.substring(0, maximumLength) : text;
}
