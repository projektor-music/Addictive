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

    // Anchor TuningComponent at its own authored fixed size, reading it from the component itself
    // rather than a literal, so it stays correct if those constants ever change. The remainder --
    // whatever's left of this panel's own logical bounds -- stays reserved for the future
    // scale/key-lock component.
    tuningComponent->setBounds(bounds.removeFromTop(*tuningComponent->getFixedHeight()));

    // Base layout (child-visibility pass) must run AFTER our children are positioned.
    PanelComponent::resized();
}
