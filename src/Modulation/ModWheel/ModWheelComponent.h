/*
  ==============================================================================

    ModWheelComponent.h
    Created: 3 Oct 2026 2:44:26pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <memory>
#include <optional>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Modulation/ModWheel/ModWheelConfig.h"
#include "Modulation/ModWheel/ModWheelCurveEditorComponent.h"

//==============================================================================

/**
    The mod wheel's card in the modulator rack: a header and the remap graph, with a marker following the wheel.

    Polls the wheel parameter, so the marker follows the strip,
    host automation and a hardware wheel alike.
*/
class ModWheelComponent  : public PanelComponent,
                           private juce::Timer
{
public:
    /** All three references must outlive this; `instance` is the 0-based Mod Wheel whose curve the card edits. */
    ModWheelComponent(ConfigKeys::ModWheelType key, int instance, ParameterRegistry& registry,
                      DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    /** The graph fills the content below the header. */
    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** How often the wheel is re-read. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    const ModWheelConfig& config;
    std::atomic<float>* wheel = nullptr;
    std::unique_ptr<ModWheelCurveEditorComponent> editor;
};
