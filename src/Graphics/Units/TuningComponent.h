/*
  ==============================================================================

    TuningComponent.h
    Created: 25 Jun 2026 10:02:58pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Graphics/Components/DraggableTextLabel.h"

//==============================================================================
/*
*/

class TuningComponent  : public juce::Component
{
public:
    TuningComponent(ParameterRegistry& registry);
    ~TuningComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
	ParameterRegistry& registry;

    std::unique_ptr<DraggableTextLabel> Octave;
    std::unique_ptr<DraggableTextLabel> Semitone;
    std::unique_ptr<DraggableTextLabel> Cent;
    std::unique_ptr<DraggableTextLabel> coarsePitch;
    std::unique_ptr<DraggableTextLabel> FrequencyOffset;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningComponent)
};
