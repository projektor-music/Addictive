/*
  ==============================================================================

    TuningPanelComponent.cpp
    Created: 9 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningPanelComponent.h"

#include <cmath>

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

float TuningPanelComponent::outerWidthClaimStep() const
{
    // Height only, deliberately -- height is this panel's own flex/cross axis, established
    // externally (by the outer row) before this is ever called, so it's real information to
    // react to. Width is exactly what getFixedWidth() is computing below, so checking width
    // against our own current width would be circular. A height of 0 means this panel hasn't
    // been given a real size by its parent yet (e.g. the applyFixedSizeFromConfig() call inside
    // our own constructor, or the first layoutRow() pass querying getFixedWidth() before flexbox
    // has assigned anything) -- treat that as "no constraint known yet", not as maximal
    // starvation, otherwise the very first layout pass would wrongly floor the step to 0.5.
    if (getHeight() <= 0)
        return 1.0f;

    return effectiveScaleStep(std::nullopt, tuningComponent->getFixedHeight(), getLocalBounds());
}

std::optional<int> TuningPanelComponent::getFixedWidth() const
{
    const auto configWidth = PanelComponent::getFixedWidth();
    if (!configWidth.has_value())
        return configWidth;

    return (int) std::round((float) *configWidth * outerWidthClaimStep());
}

void TuningPanelComponent::resized()
{
    auto bounds = getLocalBounds();

    // Interim split (resizes plan §4.2/§4.3): anchor TuningComponent at its own authored fixed
    // size, reading it from the component itself rather than a literal, so it stays correct if
    // those constants ever change. Starve-protects via the shared step-selection helper when
    // either of this panel's own axes leaves too little room for TuningComponent's authored size
    // -- width, if the outer row itself gave this panel less than it asked for (a narrow row, or
    // the multi-fixed-sibling contention layoutRow() accounts for), or height, if the row's cross
    // axis stretch came up short. Both axes are checked against this panel's own bounds, unlike
    // getFixedWidth()'s necessarily height-only estimate above (this method isn't computing its
    // own width, so checking it here isn't circular). Same mechanism layoutRow() uses for its own
    // children, applied here by hand since this is a fixed internal split, not a layoutRow() row.
    // The remainder -- whatever the panel's now-flexible height leaves over -- stays reserved for
    // the future scale/key-lock component (none left over once starved).
    const auto fixedWidth = tuningComponent->getFixedWidth();
    const auto fixedHeight = tuningComponent->getFixedHeight();
    const float step = effectiveScaleStep(fixedWidth, fixedHeight, bounds);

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
