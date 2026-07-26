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
    harmonicEditor = std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, registry);
    tuningPanel = std::make_unique<TuningPanelComponent>(ConfigKeys::TuningPanel, registry);
    waveformDisplayPanel = std::make_unique<PanelComponent>(ConfigKeys::WaveformDisplayPanel);
    outputSectionPanel = std::make_unique<PanelComponent>(ConfigKeys::OutputSectionPanel);
    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningPanel.get());
    addAndMakeVisible(waveformDisplayPanel.get());
    addAndMakeVisible(outputSectionPanel.get());
}

OvertoneComponent::~OvertoneComponent()
{
}

void OvertoneComponent::paint (juce::Graphics& g)
{
    // Overridden purely to delegate, so that "this component paints nothing of its own" is
    // stated rather than being indistinguishable from having forgotten to implement paint().
    PanelComponent::paint(g);
}

void OvertoneComponent::parameterChanged(const juce::String& /*parameterID*/, float /*newValue*/)
{
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();

    // Keep our content clear of the header strip the base class draws into.
    bounds.removeFromTop(getContentTop());

    auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 3);

    // No widths are computed here on purpose. The tuning panel and outputSectionPanel each
    // declare a fixed width and a flexible height, so they keep their width and stretch to fill
    // the row's cross axis; HarmonicEditor and waveformDisplayPanel declare no fixed axis and
    // split whatever remains evenly, which is layoutRow()'s only distribution -- no per-child
    // weighting mechanism exists yet.
    layoutRow({ tuningPanel.get(), harmonicEditor.get(), waveformDisplayPanel.get(), outputSectionPanel.get() }, top);

    // Base layout (header bounds + child-visibility pass) must run AFTER our children
    // are positioned, otherwise updateChildVisibility() hides them (they'd be at y=0).
    PanelComponent::resized();
}
