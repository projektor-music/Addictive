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

OvertoneComponent::OvertoneComponent(ConfigKeys::PanelType key, ParameterRegistry& registry)
    : PanelComponent(key), registry(registry)
{
    harmonicEditor = std::make_unique<HarmonicEditor>(registry);
    tuningPanel = std::make_unique<TuningPanelComponent>(ConfigKeys::TuningPanel, registry);
    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningPanel.get());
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

    // The panel owns the 50/50 tuning/scale-slot split internally, so it gets the full slice --
    // TuningComponent still lands in the same top-half rect as before.
    tuningPanel->setBounds(tuningArea);
    harmonicEditor->setBounds(editorArea);
    // waveformViewer->setBounds(waveformArea);  // TODO

    // Base layout (header bounds + child-visibility pass) must run AFTER our children
    // are positioned, otherwise updateChildVisibility() hides them (they'd be at y=0).
    PanelComponent::resized();
}
