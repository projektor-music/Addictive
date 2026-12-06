/*
  ==============================================================================

    KeyboardStripComponent.h
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <optional>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/MirroredEditableParameter.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Keyboard/KeyboardInput.h"
#include "Keyboard/KeyboardScaleComponent.h"
#include "Keyboard/KeyboardStripConfig.h"
#include "Keyboard/PianoKeysComponent.h"
#include "Keyboard/VoiceSectionComponent.h"
#include "Keyboard/WheelComponent.h"

//==============================================================================

/**
    The performance strip along the editor's bottom: a fixed wheel section, the keys taking the rest,
    and fixed voice and scale sections on the right. The side sections never scale with the window;
    only the keys' width changes.
*/
class KeyboardStripComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config; `input`, `registry`, `domainState` and `watcher` must outlive this. */
    KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input, ParameterRegistry& registry,
                           DomainStateRegistry& domainState, DomainStateWatcher& watcher);

    /** Shows whether computer-keyboard notes are on, in the voice section's toggle. */
    void setQwertyEnabled(bool enabled);

    /** Fired with the new state when the voice section's keyboard toggle is flipped. */
    std::function<void(bool)> onQwertyToggled;

    void paint(juce::Graphics& g) override;

    /**
        Takes the wheel section off the left, then the scale and voice sections off the right; the keys get what is left.

        The wheel section holds, left to right, the range labels' column, then each wheel after its gap.
        The scale and voice sections each keep the config's section gap clear of the divider between them.
    */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const KeyboardStripConfig& config;

    std::unique_ptr<PianoKeysComponent> keys;
    std::unique_ptr<KeyboardScaleComponent> scale;
    std::unique_ptr<VoiceSectionComponent> voices;

    std::unique_ptr<ApvtsEditableParameter> pitchBendEditable;
    std::unique_ptr<ApvtsEditableParameter> modWheelEditable;
    std::unique_ptr<DomainStateEditableParameter> bendUpEditable;
    std::unique_ptr<DomainStateEditableParameter> bendDownEditable;

    // The bend-down field's view of bendDownEditable, negated; declared after it, since it holds it by reference.
    std::unique_ptr<MirroredEditableParameter> bendDownMirror;
    std::unique_ptr<WheelComponent> pitchWheel;
    std::unique_ptr<WheelComponent> modWheel;
    std::unique_ptr<TextLabelDraggableComponent> bendUpLabel;
    std::unique_ptr<TextLabelDraggableComponent> bendDownLabel;

    // Each section's area from the last resized(), kept for paint()'s dividers and for the controls each section will hold.
    juce::Rectangle<int> wheelSection;
    juce::Rectangle<int> voiceSection;
    juce::Rectangle<int> scaleSection;
};
