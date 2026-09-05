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

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
OvertoneComponent::OvertoneComponent(const ConfigKeys::OvertoneType key, ParameterRegistry& registry,
                                     DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                     const AudioTap& outputTap,
                                     FloatingLayerComponent* floatingLayer)
    : PanelComponent(ConfigFactory::getInstance().getOvertoneConfig(key).getPanelKey()),
      registry(registry),
      domainState(domainState),
      watcher(watcher),
      outputTap(outputTap),
      config(ConfigFactory::getInstance().getOvertoneConfig(key))
{
    harmonicEditor = std::make_unique<HarmonicEditor>(ConfigKeys::HarmonicEditor, domainState, watcher);
    tuningPanel = std::make_unique<TuningPanelComponent>(ConfigKeys::TuningPanel, registry,
                                                         domainState, watcher);
    waveformDisplay = std::make_unique<WaveformDisplayComponent>(ConfigKeys::WaveformDisplayComponent,
                                                                 domainState, watcher, outputTap);
    outputSection = std::make_unique<OutputSectionComponent>(ConfigKeys::OutputSectionComponent,
                                                             registry, domainState, watcher);
    effectsStrip = std::make_unique<EffectsStripComponent>(ConfigKeys::EffectsStripComponent, registry,
                                                          domainState, watcher,
                                                          HarmonicInsertTypeInfo::shipping(),
                                                          floatingLayer);

    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningPanel.get());
    addAndMakeVisible(waveformDisplay.get());
    addAndMakeVisible(outputSection.get());
    addAndMakeVisible(effectsStrip.get());
}

void OvertoneComponent::paint (juce::Graphics& g)
{
    // Overridden purely to delegate, so that "this component paints nothing of its own" is
    // stated rather than being indistinguishable from having forgotten to implement paint().
    PanelComponent::paint(g);
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();

    // Keep our content clear of the header strip the base class draws into.
    bounds.removeFromTop(getContentTop());

    // Divide-then-multiply, not (height * numerator) / denominator: the two differ by up to a pixel
    // under integer truncation, and this is the form the layout was authored and eyeballed against.
    auto top = bounds.removeFromTop((bounds.getHeight() / config.getTopRowDenominator()) * config.getTopRowNumerator());

    // No widths are computed here on purpose. The tuning panel and the output section each
    // declare a fixed width and a flexible height, so they keep their width and stretch to fill
    // the row's cross axis; HarmonicEditor and waveformDisplay declare no fixed axis and split
    // whatever remains evenly, which is layoutRow()'s only distribution -- no per-child weighting
    // mechanism exists yet.
    layoutRow({ tuningPanel.get(), harmonicEditor.get(), waveformDisplay.get(), outputSection.get() }, top);

    // Whatever the top row did not take, handed over whole rather than measured. The strip flexes
    // on both axes and derives its six slots from the width it is given, so stating a height here
    // would put two owners on the same space -- and the leftover is what the 3/5 split above
    // already decided.
    effectsStrip->setBounds(bounds);

    // Base layout (header bounds + child-visibility pass) must run AFTER our children
    // are positioned, otherwise updateChildVisibility() hides them (they'd be at y=0).
    PanelComponent::resized();
}
