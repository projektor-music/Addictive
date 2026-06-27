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
    auto& apvts = registry.getAudioProcessorValueTreeState();

    auto makeLabel = [&](const juce::String& paramID, int decimalPlaces) -> std::unique_ptr<DraggableTextLabel>
    {
        auto* param = apvts.getParameter(paramID);
        jassert(param != nullptr);  // parameter must be registered before TuningComponent is created
        return std::make_unique<DraggableTextLabel>(
            *param, decimalPlaces,
            ColorManager::Textfield, ColorManager::Foreground_2, ColorManager::Text_main);
    };

    octave          = makeLabel(ParameterConfigs::octaveID,          0);
    semitone        = makeLabel(ParameterConfigs::semitoneID,        0);
    cent            = makeLabel(ParameterConfigs::centID,            0);
    coarsePitch     = makeLabel(ParameterConfigs::coarsePitchID,     2);
    frequencyOffset = makeLabel(ParameterConfigs::frequencyOffsetID, 0);

    addAndMakeVisible(octave.get());

    addAndMakeVisible(semitone.get());

    addAndMakeVisible(cent.get());

    addAndMakeVisible(coarsePitch.get());

    addAndMakeVisible(frequencyOffset.get());
}

TuningComponent::~TuningComponent()
{
}

void TuningComponent::paint (juce::Graphics& g)
{
    g.setColour(ColorManager::getInstance().get(ColorManager::Foreground_2));
    g.drawRect(getLocalBounds());
}

void TuningComponent::resized()
{
    constexpr int gap = 6;

    auto area = getLocalBounds().removeFromTop(getHeight() / 2).reduced(gap);

    // weights match max character widths: 4+4+4+6+6 = 24
    int totalWeight = 25;
    int availableWidth = area.getWidth() - (4 * gap); // 4 gaps between 5 labels

    int octaveW          = availableWidth * 4 / totalWeight;
    int semitoneW        = availableWidth * 4 / totalWeight;
    int centW            = availableWidth * 4 / totalWeight;
    int coarsePitchW     = availableWidth * 6 / totalWeight;
    int frequencyOffsetW = availableWidth - octaveW - semitoneW - centW - coarsePitchW;

    octave->setBounds         (area.removeFromLeft(octaveW));          area.removeFromLeft(gap);
    semitone->setBounds       (area.removeFromLeft(semitoneW));        area.removeFromLeft(gap);
    cent->setBounds           (area.removeFromLeft(centW));            area.removeFromLeft(gap);
    coarsePitch->setBounds    (area.removeFromLeft(coarsePitchW));     area.removeFromLeft(gap);
    frequencyOffset->setBounds(area);
}
