/*
  ==============================================================================

    ChannelStripComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ChannelStripComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/MixConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int meterHz = 30;

    /** How much of its level a meter keeps per tick, which falls about 60 dB in a second. */
    constexpr float meterDecay = 0.8f;

    /** The meter's floor: the level that draws as empty. */
    constexpr float meterFloorDb = -60.0f;

    /** Divides the watcher's tick, as a toggle's watch does. */
    constexpr int watchRateDivisor = 4;

    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

ChannelStripComponent::ChannelStripComponent(const ConfigKeys::ChannelStripType key, const int channelIndex, ParameterRegistry& registry,
                                             DomainStateRegistry& domainStateToUse, DomainStateWatcher& watcherToUse,
                                             ModulationUiState* modulation, std::function<float()> peakToUse)
    : config(ConfigFactory::getInstance().getChannelStripConfig(key)), channel(channelIndex),
      domainState(domainStateToUse), watcher(watcherToUse),
      muteHandle(domainStateToUse.resolve(MixConfigs::channelMuteID)),
      soloHandle(domainStateToUse.resolve(MixConfigs::channelSoloID)),
      peak(std::move(peakToUse))
{
    using Targets = ModulationTargets;

    ManualAnchor::set(*this, ManualAnchors::mixStrip);

    title = std::make_unique<TextLabelStaticComponent>(config.getTitleKey(), MixConfigs::channelName(channel));
    addAndMakeVisible(title.get());

    auto& apvts = registry.getAudioProcessorValueTreeState();

    const std::array<juce::String, knobCount> names { "Volume", "Pan", "Width" };
    const std::array<juce::String, knobCount> ids { MixConfigs::channelVolumeID(channel), MixConfigs::channelPanID(channel),
                                                    MixConfigs::channelWidthID(channel) };
    const std::array<int, knobCount> offsets { Targets::mixerVolumeOffset, Targets::mixerPanOffset, Targets::mixerWidthOffset };

    for (size_t index = 0; index < (size_t) knobCount; ++index)
    {
        auto* parameter = apvts.getParameter(ids[index]);
        jassert(parameter != nullptr);

        labels[index] = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), names[index]);
        knobs[index] = std::make_unique<KnobComponent>(index == 1 ? config.getPanKnobKey() : config.getKnobKey(), *parameter);
        editables[index] = std::make_unique<ApvtsEditableParameter>(*parameter);
        readouts[index] = std::make_unique<TextLabelDraggableComponent>(config.getReadoutKey(), *editables[index]);

        ManualAnchor::set(*knobs[index], ManualAnchors::mixStrip);
        ManualAnchor::set(*readouts[index], ManualAnchors::mixStrip);

        if (modulation != nullptr)
        {
            const auto target = Targets::channelTarget(channel, offsets[index]);

            knobs[index]->wireModulation(*modulation, target);
            readouts[index]->wireModulation(*modulation, target);
        }

        addAndMakeVisible(labels[index].get());
        addAndMakeVisible(knobs[index].get());
        addAndMakeVisible(readouts[index].get());
    }

    muteToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Mute");
    soloToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Solo");

    ManualAnchor::set(*muteToggle, ManualAnchors::mixStrip);
    ManualAnchor::set(*soloToggle, ManualAnchors::mixStrip);

    if (modulation != nullptr)
    {
        muteToggle->wireModulation(*modulation, Targets::channelTarget(channel, Targets::mixerMuteOffset));
        soloToggle->wireModulation(*modulation, Targets::channelTarget(channel, Targets::mixerSoloOffset));
    }

    muteToggle->onToggle = [this](const bool on) { domainState.set(muteHandle, channel, on ? 1.0f : 0.0f); };
    soloToggle->onToggle = [this](const bool on) { domainState.set(soloHandle, channel, on ? 1.0f : 0.0f); };

    addAndMakeVisible(muteToggle.get());
    addAndMakeVisible(soloToggle.get());

    refreshToggles();

    watcher.watch(this, muteHandle, watchRateDivisor, [this] { refreshToggles(); });
    watcher.watch(this, soloHandle, watchRateDivisor, [this] { refreshToggles(); });

    startTimerHz(meterHz);
}

ChannelStripComponent::~ChannelStripComponent()
{
    stopTimer();
    watcher.unwatchAll(this);
}

void ChannelStripComponent::refreshToggles()
{
    muteToggle->setToggleState(domainState.get(muteHandle, channel) >= 0.5f, juce::dontSendNotification);
    soloToggle->setToggleState(domainState.get(soloHandle, channel) >= 0.5f, juce::dontSendNotification);
}

void ChannelStripComponent::timerCallback()
{
    const float level = juce::jmax(peak ? peak() : 0.0f, meterLevel * meterDecay);

    if (! juce::exactlyEqual(level, meterLevel))
    {
        meterLevel = level;
        repaint(meterBounds());
    }
}

juce::Rectangle<int> ChannelStripComponent::meterBounds() const
{
    return getLocalBounds().reduced(config.getPadding()).removeFromRight(config.getMeterWidth());
}

void ChannelStripComponent::paint(juce::Graphics& g)
{
    g.setColour(colourOf(config.getBackgroundKey()));
    g.fillRect(getLocalBounds());

    g.setColour(colourOf(config.getOutlineKey()));
    g.drawRect(getLocalBounds());

    const auto meter = meterBounds();
    const float db = juce::Decibels::gainToDecibels(meterLevel, meterFloorDb);
    const float proportion = juce::jlimit(0.0f, 1.0f, juce::jmap(db, meterFloorDb, 0.0f, 0.0f, 1.0f));

    g.drawRect(meter);

    g.setColour(colourOf(config.getMeterKey()));
    g.fillRect(meter.reduced(1).toFloat().withTrimmedTop((float) (meter.getHeight() - 2) * (1.0f - proportion)));
}

void ChannelStripComponent::resized()
{
    auto content = getLocalBounds().reduced(config.getPadding());

    content.removeFromRight(config.getMeterWidth() + config.getMeterGap());

    title->setBounds(content.removeFromTop(config.getTitleHeight()));

    auto toggles = content.removeFromBottom(config.getToggleHeight());
    const int toggleWidth = (toggles.getWidth() - config.getPadding()) / 2;

    muteToggle->setBounds(toggles.removeFromLeft(toggleWidth));
    soloToggle->setBounds(toggles.removeFromRight(toggleWidth));

    content.removeFromBottom(config.getPadding());

    auto readoutRow = content.removeFromBottom(config.getReadoutHeight());
    auto knobRow = content.removeFromBottom(config.getKnobHeight());
    auto labelRow = content.removeFromBottom(config.getLabelHeight());

    const int pitch = readoutRow.getWidth() / knobCount;

    for (size_t index = 0; index < (size_t) knobCount; ++index)
    {
        const auto column = [&](juce::Rectangle<int>& row)
        {
            return row.removeFromLeft(pitch).withSizeKeepingCentre(config.getColumnWidth(), row.getHeight());
        };

        labels[index]->setBounds(column(labelRow));
        knobs[index]->setBounds(column(knobRow));
        readouts[index]->setBounds(column(readoutRow));
    }
}
