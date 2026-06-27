/*
  ==============================================================================

    OvertoneComponent.cpp
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OvertoneComponent.h"

//==============================================================================

OvertoneComponent::OvertoneComponent(const PanelConfig& config, ParameterRegistry& registry)
    : PanelComponent(config), registry(registry)
{
    harmonicEditor = std::make_unique<HarmonicEditor>(registry);
    tuningComponent = std::make_unique<TuningComponent>(registry);
    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningComponent.get());
}

OvertoneComponent::~OvertoneComponent()
{
}

void OvertoneComponent::paint (juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(config.getBackground()));

    g.setColour(ColorManager::getInstance().get(config.getOutlineMain()));
    g.drawRect(getLocalBounds(), 1);
}

void OvertoneComponent::parameterChanged(const juce::String& /*parameterID*/, float /*newValue*/)
{
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();
    auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 2);
    const int total = bounds.getWidth();

    auto tuningArea = top.removeFromLeft(total * layout.tuningWidthFraction);
    auto waveformArea = top.removeFromRight(total * layout.waveformWidthFraction);
    auto editorArea = top;

    tuningComponent->setBounds(tuningArea);
    harmonicEditor->setBounds(editorArea);
    // waveformViewer->setBounds(waveformArea);  // TODO
}
