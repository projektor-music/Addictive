/*
  ==============================================================================

    ChannelStripComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/InteractiveSlider/FaderComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Mix/UI/ChannelStripConfig.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/** One mixer channel's controls and meter. Message thread. */
class ChannelStripComponent final : public BaseComponent, private juce::Timer
{
public:
    /** `peak` reads this channel's level; every reference must outlive this. */
    ChannelStripComponent(ConfigKeys::ChannelStripType key, int channel, ParameterRegistry& registry,
                          DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                          ModulationUiState* modulation, std::function<float()> peak);

    /** Stops the meter timer. */
    ~ChannelStripComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    /** 30 Hz: decays the meter and repaints it. */
    void timerCallback() override;

    /** Shows the two toggles' stored state. */
    void refreshToggles();

    /** The meter's column. */
    [[nodiscard]] juce::Rectangle<int> meterBounds() const;

    /** Volume, Pan and Width, in that order. */
    static constexpr int controlCount = 3;

    /** Pan and Width, which the arrays of knobs and labels hold. */
    static constexpr int knobCount = 2;

    const ChannelStripConfig& config;
    int channel;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    DomainStateRegistry::Handle muteHandle, soloHandle;

    std::unique_ptr<TextLabelStaticComponent> title;
    std::array<std::unique_ptr<TextLabelStaticComponent>, knobCount> labels;
    std::array<std::unique_ptr<KnobComponent>, knobCount> knobs;
    std::unique_ptr<FaderComponent> fader;
    std::array<std::unique_ptr<ApvtsEditableParameter>, controlCount> editables;
    std::array<std::unique_ptr<TextLabelDraggableComponent>, controlCount> readouts;
    std::unique_ptr<ButtonTextComponent> muteToggle, soloToggle;

    std::function<float()> peak;
    float meterLevel = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStripComponent)
};
