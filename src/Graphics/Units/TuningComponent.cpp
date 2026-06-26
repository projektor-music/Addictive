/*
  ==============================================================================

    TuningComponent.cpp
    Created: 25 Jun 2026 10:02:58pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningComponent.h"

//==============================================================================
TuningComponent::TuningComponent(ParameterRegistry& registry) :
	registry(registry)
{
    auto& apvts = registry.getAudioProscessorValueTreeState();

    auto makeLabel = [&](const juce::String& paramID, int decimalPlaces) -> std::unique_ptr<DraggableTextLabel>
    {
        auto* param = apvts.getParameter(paramID);
        jassert(param != nullptr);  // parameter must be registered before TuningComponent is created
        return std::make_unique<DraggableTextLabel>(
            *param, decimalPlaces,
            ColourManager::Textfield, ColourManager::Foreground_2, ColourManager::Text_main);
    };

    Octave          = makeLabel(ParameterConfigs::octaveID,          0);
    Semitone        = makeLabel(ParameterConfigs::semitoneID,        0);
    Cent            = makeLabel(ParameterConfigs::centID,            0);
    coarsePitch     = makeLabel(ParameterConfigs::coarsePitchID,     2);
    FrequencyOffset = makeLabel(ParameterConfigs::FrequencyOffsetID, 2);
}

TuningComponent::~TuningComponent()
{
}

void TuningComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("TuningComponent", getLocalBounds(),
                juce::Justification::centred, true);
}

void TuningComponent::resized()
{
}
