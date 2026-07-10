/*
  ==============================================================================

    TuningPanelComponent.cpp
    Created: 9 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningPanelComponent.h"

//==============================================================================

TuningPanelComponent::TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry)
    : PanelComponent(key)
{
    tuningComponent = std::make_unique<TuningComponent>(ConfigKeys::TuningComponent, registry);
    addAndMakeVisible(tuningComponent.get());

    applyFixedSizeFromConfig();
}

TuningPanelComponent::~TuningPanelComponent()
{
}

void TuningPanelComponent::resized()
{
    auto bounds = getLocalBounds();

    // Interim split (resizes plan §4.2/§4.3): anchor TuningComponent at its own authored fixed
    // size, reading it from the component itself rather than a literal, so it stays correct if
    // those constants ever change. Starve-protects via the shared step-selection helper when the
    // panel's height drops below the tuning constant -- the same mechanism layoutRow() uses for
    // its own children, applied here by hand since this is a fixed internal split, not a
    // layoutRow() row. The remainder -- whatever the panel's now-flexible height leaves over --
    // stays reserved for the future scale/key-lock component (none left over once starved).
    const auto fixedWidth = tuningComponent->getFixedWidth();
    const auto fixedHeight = tuningComponent->getFixedHeight();
    const float step = selectScaleStep(fixedWidth, fixedHeight, bounds);

    if (step >= 1.0f)
    {
        tuningComponent->setTransform(juce::AffineTransform());
        tuningComponent->setBounds(bounds.removeFromTop(*fixedHeight));
    }
    else
    {
        tuningComponent->setBounds(0, 0, *fixedWidth, *fixedHeight);
        tuningComponent->setTransform(juce::AffineTransform::scale(step));
    }

    // Base layout (child-visibility pass) must run AFTER our children are positioned.
    PanelComponent::resized();
}
