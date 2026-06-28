/*
  ==============================================================================

    OvertoneComponent.cpp
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OvertoneComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

OvertoneComponent::OvertoneComponent(const PanelConfig& config, ParameterRegistry& registry)
    : PanelComponent(config), registry(registry)
{
    harmonicEditor = std::make_unique<HarmonicEditor>(registry);
    tuningComponent = std::make_unique<TuningComponent>(
        ConfigFactory::getInstance().getTuningConfig(ConfigFactory::TuningDefault), registry);
    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningComponent.get());
}

OvertoneComponent::~OvertoneComponent()
{
}

void OvertoneComponent::paint (juce::Graphics& g)
{
    PanelComponent::paint(g); // Call the resized function of the base class to make sure it can draw the outline.
}

void OvertoneComponent::parameterChanged(const juce::String& /*parameterID*/, float /*newValue*/)
{
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop(getContentTop());   // start our content below the header strip

    auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 3);
    const int total = bounds.getWidth();

    auto tuningArea = top.removeFromLeft(total * layout.tuningWidthFraction);
    auto waveformArea = top.removeFromRight(total * layout.waveformWidthFraction);
    auto editorArea = top;

    tuningComponent->setBounds(tuningArea);
    harmonicEditor->setBounds(editorArea);
    // waveformViewer->setBounds(waveformArea);  // TODO

    // Base layout (header bounds + child-visibility pass) must run AFTER our children
    // are positioned, otherwise updateChildVisibility() hides them (they'd be at y=0).
    PanelComponent::resized();
}
