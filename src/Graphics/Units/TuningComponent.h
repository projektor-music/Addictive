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

#include "Graphics/Configs/Units/TuningConfig.h"

//==============================================================================
/*
*/

class TuningComponent  : public juce::Component
{
public:
    TuningComponent(const TuningConfig& config, ParameterRegistry& registry);
    ~TuningComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int defaultWidth = 200;
    static constexpr int defaultHeight = 120;

private:
    const TuningConfig& config;
	ParameterRegistry& registry;

    std::unique_ptr<DraggableTextLabel> octave;
    std::unique_ptr<DraggableTextLabel> semitone;
    std::unique_ptr<DraggableTextLabel> cent;
    std::unique_ptr<DraggableTextLabel> coarsePitch;
    std::unique_ptr<DraggableTextLabel> frequencyOffset;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningComponent)
};
