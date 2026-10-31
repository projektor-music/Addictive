/*
  ==============================================================================

    TuningPanelComponent.cpp
    Created: 9 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningPanelComponent.h"

//==============================================================================

TuningPanelComponent::TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry,
                                           DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                           ModulationUiState* modulation, const int generator)
    : PanelComponent(key)
{
    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Tuning");

    musicalScaleComponent = std::make_unique<MusicalScaleComponent>(ConfigKeys::MusicalScaleComponent,
                                                                    domainState, watcher);
    tuningComponent = std::make_unique<TuningComponent>(ConfigKeys::TuningComponent, registry, modulation, generator);

    addAndMakeVisible(musicalScaleComponent.get());
    addAndMakeVisible(tuningComponent.get());

    applyFixedSizeFromConfig();
}

int TuningPanelComponent::getContentBottom() const
{
    // The lower of the two units, named rather than scanned: resized() places the scale above the
    // tuning unit, so the tuning unit's bottom IS the bottom of everything laid out here. A scan
    // over getChildren() would also pick up the header strip and would keep answering plausibly
    // after the stacking order changed.
    return tuningComponent != nullptr ? tuningComponent->getBottom() : 0;
}

void TuningPanelComponent::resized()
{
    auto bounds = getLocalBounds();

    // Scale ABOVE tuning, each at its own authored fixed size read from the component itself rather
    // than from a literal, so retuning either config moves this layout with it. The order is the
    // developer's, and it inverts what this panel held until 2026-09-05: tuning was at the top and
    // the lower half was reserved, so filling the reserved slot moved tuning down into it. Read
    // bottom-up the stack is the pitch pipeline -- tuning's offsets reach a played note before the
    // scale correction snaps it.
    //
    // Neither unit stretches. Whatever height is left below the pair stays empty, which is what
    // makes the panel's slack a known band rather than something one unit silently absorbs.
    musicalScaleComponent->setBounds(bounds.removeFromTop(*musicalScaleComponent->getFixedHeight()));
    tuningComponent->setBounds(bounds.removeFromTop(*tuningComponent->getFixedHeight()));

    // Base layout (child-visibility pass) must run AFTER our children are positioned.
    PanelComponent::resized();
}
