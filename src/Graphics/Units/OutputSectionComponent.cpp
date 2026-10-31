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
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
OutputSectionComponent::OutputSectionComponent(const ConfigKeys::OutputSectionType key,
                                               ParameterRegistry& registryReference,
                                               DomainStateRegistry& domainStateReference,
                                               DomainStateWatcher& watcherReference,
                                               ModulationUiState* modulation,
                                               const int generator)
    : PanelComponent(ConfigFactory::getInstance().getOutputSectionConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getOutputSectionConfig(key)),
      registry(registryReference),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    ManualAnchor::set(*this, ManualAnchors::output);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Output");

    auto& apvts = registry.getAudioProcessorValueTreeState();
    auto* volume = apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::oscVolumeID));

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
    // the state is called.
    muteToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Mute");
    invertToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Invert");
    ampEnvToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Amp Env");

    clipPanel = std::make_unique<PanelComponent>(config.getClipPanelKey());
    hardClipToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Hard Clip");
    softClipToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Soft Clip");
    ManualAnchor::set(*ampEnvToggle, DomainStateConfigs::oscAmpEnvID);
    ManualAnchor::set(*muteToggle, DomainStateConfigs::oscMuteID);
    ManualAnchor::set(*invertToggle, DomainStateConfigs::oscPolarityID);
    ManualAnchor::set(*hardClipToggle, DomainStateConfigs::oscHardClipID);
    ManualAnchor::set(*softClipToggle, DomainStateConfigs::oscSoftClipID);

    // Named here rather than looked up by string at runtime: this class is the only thing that
    // knows which value each of its controls edits.
    // The knob and its value readout take the SAME target, because they are two controls on one
    // value: a user reaching for either expects the same assignment, and a readout that could not be
    // assigned from would be an arbitrary half of a pair.
    if (modulation != nullptr)
    {
        levelKnob->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputVolume));
        levelValue->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputVolume));
        ampEnvToggle->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputAmpEnv));
        muteToggle->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputMute));
        invertToggle->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputPolarity));
        hardClipToggle->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputHardClip));
        softClipToggle->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputSoftClip));
    }

    addAndMakeVisible(levelLabel.get());
    addAndMakeVisible(levelKnob.get());
    addAndMakeVisible(levelValue.get());
    addAndMakeVisible(ampEnvToggle.get());
    addAndMakeVisible(muteToggle.get());
    addAndMakeVisible(invertToggle.get());
    addAndMakeVisible(clipPanel.get());
    clipPanel->addAndMakeVisible(hardClipToggle.get());
    clipPanel->addAndMakeVisible(softClipToggle.get());

    ampEnvHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::oscAmpEnvID));
    muteHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::oscMuteID));
    polarityHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::oscPolarityID));
    hardClipHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::oscHardClipID));
    softClipHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::oscSoftClipID));

    jassert(ampEnvHandle.isValid() && muteHandle.isValid() && polarityHandle.isValid()
                && hardClipHandle.isValid() && softClipHandle.isValid());

    // set() is the only write path, here and everywhere: storage is private specifically so that
    // stays true, because one choke point is what keeps undo a later one-function change.
    ampEnvToggle->onToggle = [this](bool on) { domainState.set(ampEnvHandle, 0, on ? 1.0f : 0.0f); };
    muteToggle->onToggle = [this](bool on) { domainState.set(muteHandle, 0, on ? 1.0f : 0.0f); };
    invertToggle->onToggle = [this](bool on) { domainState.set(polarityHandle, 0, on ? 1.0f : 0.0f); };

    // Turning one on turns the other off, and turning one off leaves the other alone: the pair is
    // exclusive rather than a three-way switch, so both off stays a state the user can reach.
    hardClipToggle->onToggle = [this](const bool on)
    {
        domainState.set(hardClipHandle, 0, on ? 1.0f : 0.0f);

        if (on)
            domainState.set(softClipHandle, 0, 0.0f);
    };

    softClipToggle->onToggle = [this](const bool on)
    {
        domainState.set(softClipHandle, 0, on ? 1.0f : 0.0f);

        if (on)
            domainState.set(hardClipHandle, 0, 0.0f);
    };

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, a module
    // rebuilt over already-muted state would open showing both toggles off.
    refreshTogglesFromState();

    // Divisor 4, so roughly 15 Hz rather than 60. A toggle is not a meter: the only latency this
    // buys is between an outside write and the button lighting up, and a quarter of the version
    // reads is what the divisor saves in exchange.
    watcher.watch(this, ampEnvHandle, 4, [this] { refreshTogglesFromState(); });
    watcher.watch(this, muteHandle, 4, [this] { refreshTogglesFromState(); });
    watcher.watch(this, polarityHandle, 4, [this] { refreshTogglesFromState(); });
    watcher.watch(this, hardClipHandle, 4, [this] { refreshTogglesFromState(); });
    watcher.watch(this, softClipHandle, 4, [this] { refreshTogglesFromState(); });
}

OutputSectionComponent::~OutputSectionComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

void OutputSectionComponent::refreshTogglesFromState()
{
    // Every toggle is refreshed however few entries changed. The reads cost nothing beside the
    // repaint one of them may cause, and one function that always tells the whole truth is easier
    // to reason about than several that each tell part of it. It is also what shows the clip
    // exclusion when one toggle's click switches the other off.
    ampEnvToggle->setToggleState(domainState.get(ampEnvHandle, 0) >= 0.5f, juce::dontSendNotification);
    muteToggle->setToggleState(domainState.get(muteHandle, 0) >= 0.5f, juce::dontSendNotification);
    invertToggle->setToggleState(domainState.get(polarityHandle, 0) >= 0.5f, juce::dontSendNotification);
    hardClipToggle->setToggleState(domainState.get(hardClipHandle, 0) >= 0.5f, juce::dontSendNotification);
    softClipToggle->setToggleState(domainState.get(softClipHandle, 0) >= 0.5f, juce::dontSendNotification);
}

void OutputSectionComponent::resized()
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // placed above that Y is treated by the base as sitting inside the header and is hidden,
    // silently and with no error. This panel is headerless today, so the clamp is a no-op -- it is
    // here so giving it a header later cannot quietly swallow the label.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    // The clip panel comes off the bottom first, so it is the module's lowest band and the row above
    // it keeps its own height however tall the module turns out to be.
    const auto clipArea = content.removeFromBottom(config.getClipToggleHeight()
                                                   + clipPanel->getTotalPaddingHeight());

    // Authored rather than left to the margins meeting, which was the only separation the toggles
    // had until the developer asked for visible spacing between them.
    content.removeFromBottom(config.getToggleSpacing());

    // Side by side, each toggle a full control width -- half of one left "Invert" too narrow to read.
    // Mute is the left half, matching the order they are constructed and bound in.
    auto switchRow = switchBand(content.removeFromBottom(config.getToggleHeight()), 0);
    const auto muteArea = switchRow.removeFromLeft(switchRow.getWidth() / 2);
    const auto invertArea = switchRow;

    // Its own row above the pair, as wide as the two of them: it answers a different question.
    content.removeFromBottom(config.getToggleSpacing());
    const auto ampEnvArea = switchBand(content.removeFromBottom(config.getToggleHeight()), 0);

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
    std::vector<LayoutParticipant*> ampEnvRow { ampEnvToggle.get() };
    std::vector<LayoutParticipant*> muteRow { muteToggle.get() };
    std::vector<LayoutParticipant*> invertRow { invertToggle.get() };
    std::vector<LayoutParticipant*> hardRow { hardClipToggle.get() };
    std::vector<LayoutParticipant*> softRow { softClipToggle.get() };

    layoutRow(labelRow, labelArea);

    // Laid out as a COLUMN rather than a row, purely to get the knob centred horizontally.
    // layoutRow() aligns a fixed child on the cross axis only, so a row would centre the knob
    // vertically and leave it pinned to the module's left edge. In a column the cross axis is the
    // horizontal one, which is the axis that needs centring here.
    layoutRow(knobRow, knobArea, juce::FlexBox::Direction::column, juce::FlexItem::AlignSelf::center);

    // The readout keeps one centred band instead of the module's full width, and the two switch rows
    // take twice it. Controls each running the whole content width read as a stack of bars rather than
    // as a level control and its switches; narrowed to the knob's own width they read as its column.
    layoutRow(valueRow, controlBand(valueArea));
    layoutRow(ampEnvRow, ampEnvArea);
    layoutRow(muteRow, muteArea);
    layoutRow(invertRow, invertArea);

    // Widened by its own padding, so the two columns inside it come out the same size as the two
    // switches above.
    clipPanel->setBounds(switchBand(clipArea, clipPanel->getTotalPaddingWidth()));

    // The panel's own content box, in the panel's own coordinates: its two children are its, not
    // this module's, so they are laid out against it rather than against the band above.
    auto clipContent = clipPanel->getContentBounds();

    const auto hardArea = clipContent.removeFromLeft(clipContent.getWidth() / 2);
    const auto softArea = clipContent;

    layoutRow(hardRow, hardArea);
    layoutRow(softRow, softArea);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();
}

juce::Rectangle<int> OutputSectionComponent::switchBand(const juce::Rectangle<int> area, const int extraWidth) const
{
    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), config.getControlWidth() * 2 + extraWidth),
                                      area.getHeight());
}

juce::Rectangle<int> OutputSectionComponent::controlBand(const juce::Rectangle<int> area) const
{
    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), config.getControlWidth()),
                                      area.getHeight());
}
