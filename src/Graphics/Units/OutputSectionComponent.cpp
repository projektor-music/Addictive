/*
  ==============================================================================

    OutputSectionComponent.cpp
    Created: 27 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OutputSectionComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
OutputSectionComponent::OutputSectionComponent(const ConfigKeys::OutputSectionType key,
                                               ParameterRegistry& registryReference,
                                               DomainStateRegistry& domainStateReference,
                                               DomainStateWatcher& watcherReference,
                                               ModulationUiState* modulation)
    : PanelComponent(ConfigFactory::getInstance().getOutputSectionConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getOutputSectionConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    auto& apvts = registry.getAudioProcessorValueTreeState();
    auto* volume = apvts.getParameter(ParameterConfigs::oscVolumeID);

    // Dereferenced immediately below, so a missing parameter is a build-time mistake rather than a
    // runtime condition -- it fails here instead of drawing a module wired to nothing.
    jassert(volume != nullptr);

    levelLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Volume");

    // No tempo passed to either: the level is measured in decibels, and a typed note value means
    // nothing on a unit that is not a duration -- the parser refuses one regardless of the tempo.
    levelKnob = std::make_unique<KnobComponent>(config.getKnobKey(), *volume);
    levelEditable = std::make_unique<ApvtsEditableParameter>(*volume);
    levelValue = std::make_unique<TextLabelDraggableComponent>(config.getValueKey(), *levelEditable);

    // "Invert" rather than "Polarity" or a phase glyph: the word is what the toggle does, not what
    // the state is called. It was abbreviated to "Inv" while the two toggles shared a row and each
    // had half the module's 150px; stacking gave them the full width back.
    muteToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Mute");
    invertToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Invert");

    // Named here rather than looked up by string at runtime: this class is the only thing that
    // knows which value each of its controls edits.
    // The knob and its value readout take the SAME target, because they are two controls on one
    // value: a user reaching for either expects the same assignment, and a readout that could not be
    // assigned from would be an arbitrary half of a pair.
    if (modulation != nullptr)
    {
        levelKnob->wireModulation(*modulation, ModTarget::Osc1_OutputVolume);
        levelValue->wireModulation(*modulation, ModTarget::Osc1_OutputVolume);
        muteToggle->wireModulation(*modulation, ModTarget::Osc1_OutputMute);
        invertToggle->wireModulation(*modulation, ModTarget::Osc1_OutputPolarity);
    }

    addAndMakeVisible(levelLabel.get());
    addAndMakeVisible(levelKnob.get());
    addAndMakeVisible(levelValue.get());
    addAndMakeVisible(muteToggle.get());
    addAndMakeVisible(invertToggle.get());

    muteHandle = domainState.resolve(DomainStateConfigs::oscMuteID);
    polarityHandle = domainState.resolve(DomainStateConfigs::oscPolarityID);

    jassert(muteHandle.isValid() && polarityHandle.isValid());

    // set() is the only write path, here and everywhere: storage is private specifically so that
    // stays true, because one choke point is what keeps undo a later one-function change.
    muteToggle->onToggle = [this](bool on) { domainState.set(muteHandle, 0, on ? 1.0f : 0.0f); };
    invertToggle->onToggle = [this](bool on) { domainState.set(polarityHandle, 0, on ? 1.0f : 0.0f); };

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, a module
    // rebuilt over already-muted state would open showing both toggles off.
    refreshTogglesFromState();

    // Divisor 4, so roughly 15 Hz rather than 60. A toggle is not a meter: the only latency this
    // buys is between an outside write and the button lighting up, and a quarter of the version
    // reads is what the divisor saves in exchange.
    watcher.watch(this, muteHandle, 4, [this] { refreshTogglesFromState(); });
    watcher.watch(this, polarityHandle, 4, [this] { refreshTogglesFromState(); });
}

OutputSectionComponent::~OutputSectionComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

void OutputSectionComponent::refreshTogglesFromState()
{
    // Both toggles are refreshed however few entries changed. Two reads cost nothing beside the
    // repaint one of them may cause, and one function that always tells the whole truth is easier
    // to reason about than two that each tell half of it.
    muteToggle->setToggleState(domainState.get(muteHandle, 0) >= 0.5f, juce::dontSendNotification);
    invertToggle->setToggleState(domainState.get(polarityHandle, 0) >= 0.5f, juce::dontSendNotification);
}

void OutputSectionComponent::resized()
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // placed above that Y is treated by the base as sitting inside the header and is hidden,
    // silently and with no error. This panel is headerless today, so the clamp is a no-op -- it is
    // here so giving it a header later cannot quietly swallow the label.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    // The toggles come off the BOTTOM first, so they stay pinned to the module's lower edge however
    // tall the row it is given turns out to be. Two bands rather than one halved horizontally:
    // stacked, each gets the module's whole control width instead of half of it, which is what lets
    // the lower one read "Invert" rather than "Inv".
    //
    // Invert is taken first, so "Mute" ends up the upper of the two -- removeFromBottom() works upward,
    // so the first band taken is the lowest. That order matches the one they are constructed and
    // bound in, which is the only thing making a positional lookup for them mean anything.
    const auto invertArea = content.removeFromBottom(config.getToggleHeight());

    // Authored rather than left to the two 3px margins meeting, which was the only separation the
    // pair had until the developer asked for visible spacing between them.
    content.removeFromBottom(config.getToggleSpacing());

    const auto muteArea = content.removeFromBottom(config.getToggleHeight());

    // The three level rows are one group, centred in what is left. Every one of them is authored in
    // pixels, so the slack is known rather than absorbed: giving the knob the leftover instead left
    // it pinned to the top of a tall module with the readout stranded above the toggles, which is
    // what this arrangement replaced.
    const int groupHeight = config.getLabelHeight() + config.getKnobHeight() + config.getValueHeight();
    content.reduce(0, juce::jmax(0, (content.getHeight() - groupHeight) / 2));

    const auto labelArea = content.removeFromTop(config.getLabelHeight());
    const auto knobArea = content.removeFromTop(config.getKnobHeight());
    const auto valueArea = content.removeFromTop(config.getValueHeight());

    std::vector<LayoutParticipant*> labelRow { levelLabel.get() };
    std::vector<LayoutParticipant*> knobRow { levelKnob.get() };
    std::vector<LayoutParticipant*> valueRow { levelValue.get() };
    std::vector<LayoutParticipant*> muteRow { muteToggle.get() };
    std::vector<LayoutParticipant*> invertRow { invertToggle.get() };

    layoutRow(labelRow, labelArea);

    // Laid out as a COLUMN rather than a row, purely to get the knob centred horizontally.
    // layoutRow() aligns a fixed child on the cross axis only, so a row would centre the knob
    // vertically and leave it pinned to the module's left edge. In a column the cross axis is the
    // horizontal one, which is the axis that needs centring here.
    layoutRow(knobRow, knobArea, juce::FlexBox::Direction::column, juce::FlexItem::AlignSelf::center);

    // The readout and both toggles share one centred band instead of the module's full width. Three
    // controls each running the whole content width read as a stack of bars rather than as a level
    // control and its two switches; narrowed to the knob's own width they read as its column.
    layoutRow(valueRow, controlBand(valueArea));
    layoutRow(muteRow, controlBand(muteArea));
    layoutRow(invertRow, controlBand(invertArea));

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();
}

juce::Rectangle<int> OutputSectionComponent::controlBand(const juce::Rectangle<int> area) const
{
    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), config.getControlWidth()),
                                      area.getHeight());
}
