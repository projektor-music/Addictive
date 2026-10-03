/*
  ==============================================================================

    VoiceCountEditableParameter.h
    Created: 3 Oct 2026 3:02:38pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateEditableParameter.h"

//==============================================================================

/** The voice-count entry as an editable value, shown as "1 (Mono)" at one voice and as the bare count above. */
class VoiceCountEditableParameter  : public DomainStateEditableParameter
{
public:
    /** As DomainStateEditableParameter's constructor for the voice-count entry, named "Voices", with no unit. */
    VoiceCountEditableParameter(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                                DomainStateRegistry::Handle handle);

    /** "1 (Mono)" at one voice, the bare count above it. */
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;
};
