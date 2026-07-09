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
    tuningComponent->setBounds(bounds.removeFromTop(bounds.getHeight() / 2));
    // The remaining bottom half stays reserved for the future scale/key-lock component.

    // Base layout (child-visibility pass) must run AFTER our children are positioned.
    PanelComponent::resized();
}
