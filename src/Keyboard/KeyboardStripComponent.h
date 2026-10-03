/*
  ==============================================================================

    KeyboardStripComponent.h
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Keyboard/KeyboardInput.h"
#include "Keyboard/KeyboardScaleComponent.h"
#include "Keyboard/KeyboardStripConfig.h"
#include "Keyboard/PianoKeysComponent.h"

//==============================================================================

/**
    The performance strip along the editor's bottom: a fixed wheel section, the keys taking the rest,
    and fixed voice and scale sections on the right. The side sections never scale with the window;
    only the keys' width changes.
*/
class KeyboardStripComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config; `input`, `domainState` and `watcher` must outlive this. */
    KeyboardStripComponent(ConfigKeys::KeyboardStripType key, KeyboardInput& input, DomainStateRegistry& domainState,
                           DomainStateWatcher& watcher);

    /** Forwards to the keys. */
    void setQwertyEnabled(bool enabled);

    void paint(juce::Graphics& g) override;

    /** Takes the wheel section off the left, then the scale and voice sections off the right; the keys get what is left. */
    void resized() override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const KeyboardStripConfig& config;

    std::unique_ptr<PianoKeysComponent> keys;
    std::unique_ptr<KeyboardScaleComponent> scale;

    // Each section's area from the last resized(), kept for paint()'s dividers and for the controls each section will hold.
    juce::Rectangle<int> wheelSection;
    juce::Rectangle<int> voiceSection;
    juce::Rectangle<int> scaleSection;
};
