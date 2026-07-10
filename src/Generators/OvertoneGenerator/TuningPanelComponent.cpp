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
    // Interim split (resizes plan §4.2): anchor TuningComponent at its own authored fixed height,
    // reading it from the component itself rather than a literal, so it stays correct if that
    // constant ever changes. Starve-protection for when the panel's height drops below this is
    // future work (§4.3's downscale steps). The remainder -- whatever the panel's now-flexible
    // height leaves over -- stays reserved for the future scale/key-lock component.
    tuningComponent->setBounds(bounds.removeFromTop(*tuningComponent->getFixedHeight()));

    // Base layout (child-visibility pass) must run AFTER our children are positioned.
    PanelComponent::resized();
}
