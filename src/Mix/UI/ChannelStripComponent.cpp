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

    /** Volume whose field shows the number alone, since that is all the column under the fader holds. */
    class VolumeReadoutParameter final : public ApvtsEditableParameter
    {
    public:
        using ApvtsEditableParameter::ApvtsEditableParameter;

        [[nodiscard]] juce::String getFieldLabel() const override { return {}; }
    };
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

    const std::array<juce::String, knobCount> names { "Pan", "Width" };
    const std::array<juce::String, controlCount> ids { MixConfigs::channelVolumeID(channel), MixConfigs::channelPanID(channel),
                                                       MixConfigs::channelWidthID(channel) };
    const std::array<int, controlCount> offsets { Targets::mixerVolumeOffset, Targets::mixerPanOffset, Targets::mixerWidthOffset };

    for (size_t index = 0; index < (size_t) controlCount; ++index)
    {
        auto* parameter = apvts.getParameter(ids[index]);
        jassert(parameter != nullptr);

        if (index == 0)
            editables[index] = std::make_unique<VolumeReadoutParameter>(*parameter);
        else
            editables[index] = std::make_unique<ApvtsEditableParameter>(*parameter);

        readouts[index] = std::make_unique<TextLabelDraggableComponent>(config.getReadoutKey(), *editables[index]);

        ManualAnchor::set(*readouts[index], ManualAnchors::mixStrip);

        const auto target = Targets::channelTarget(channel, offsets[index]);

        if (modulation != nullptr)
            readouts[index]->wireModulation(*modulation, target);

        addAndMakeVisible(readouts[index].get());

        if (index == 0)
        {
            fader = std::make_unique<FaderComponent>(config.getFaderKey(), *parameter);
            ManualAnchor::set(*fader, ManualAnchors::mixStrip);

            if (modulation != nullptr)
                fader->wireModulation(*modulation, target);

            addAndMakeVisible(fader.get());
            continue;
        }

        const size_t knob = index - 1;

        labels[knob] = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), names[knob]);
        knobs[knob] = std::make_unique<KnobComponent>(knob == 0 ? config.getPanKnobKey() : config.getKnobKey(), *parameter);

        ManualAnchor::set(*knobs[knob], ManualAnchors::mixStrip);

        if (modulation != nullptr)
            knobs[knob]->wireModulation(*modulation, target);

        addAndMakeVisible(labels[knob].get());
        addAndMakeVisible(knobs[knob].get());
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
    return getLocalBounds().reduced(config.getPadding())
                           .withTrimmedTop(config.getTitleHeight() + config.getPadding())
                           .removeFromLeft(config.getVolumeColumnWidth())
                           .removeFromRight(config.getMeterWidth())
                           .withHeight(config.getFaderHeight());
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

    title->setBounds(content.removeFromTop(config.getTitleHeight()));
    content.removeFromTop(config.getPadding());

    auto left = content.removeFromLeft(config.getVolumeColumnWidth());
    auto right = content.removeFromRight(config.getColumnWidth());

    fader->setBounds(left.removeFromTop(config.getFaderHeight()).removeFromLeft(fader->getFixedWidth().value_or(0)));
    left.removeFromTop(config.getRowGap());
    readouts[0]->setBounds(left.removeFromTop(config.getReadoutHeight()));

    muteToggle->setBounds(right.removeFromTop(config.getToggleHeight()));
    right.removeFromTop(config.getRowGap());
    soloToggle->setBounds(right.removeFromTop(config.getToggleHeight()));

    for (size_t knob = 0; knob < (size_t) knobCount; ++knob)
    {
        right.removeFromTop(config.getPadding());

        labels[knob]->setBounds(right.removeFromTop(config.getLabelHeight()));
        knobs[knob]->setBounds(right.removeFromTop(config.getKnobHeight())
                                    .withSizeKeepingCentre(knobs[knob]->getFixedWidth().value_or(0), config.getKnobHeight()));
        readouts[knob + 1]->setBounds(right.removeFromTop(config.getReadoutHeight()));
    }
}
