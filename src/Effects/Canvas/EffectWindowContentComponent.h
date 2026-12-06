/*
  ==============================================================================

    EffectWindowContentComponent.h
    Created: 23 Oct 2026 10:28:29pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/Window/TitleBarAccessoryProvider.h"

#include <memory>

struct EffectUiContext;
class EffectPresetTarget;
class PresetBrowserBinding;
class PresetBrowserComponent;

//==============================================================================
/** An effect editor with its instance's preset browser, which the hosting window shows in its title bar. */
class EffectWindowContentComponent final : public juce::Component, public TitleBarAccessoryProvider
{
public:
    /** Wider than this, the window's title, browser, menu and close button never overlap. Feel value. */
    static constexpr int minimumWidth = 480;

    /** Takes `editor` at its current size; builds the browser only when `context.presetSession` is set. */
    EffectWindowContentComponent(std::unique_ptr<juce::Component> editor, int slot, EffectUiContext& context);
    ~EffectWindowContentComponent() override;

    /** The preset browser, or nullptr when none was built. */
    [[nodiscard]] juce::Component* getTitleBarAccessory() override;

    /** The preset browser config's fixed width. */
    [[nodiscard]] int getTitleBarAccessoryWidth() const override;

    /** Moves the action into the preset browser's menu; false when no browser was built. */
    bool adoptWindowAction(const juce::String& label, std::function<void()> action) override;

    void resized() override;

private:
    std::unique_ptr<juce::Component> editor;
    std::unique_ptr<PresetBrowserComponent> browser;
    std::unique_ptr<EffectPresetTarget> target;

    // Declared last, so it is destroyed before the browser and target it references.
    std::unique_ptr<PresetBrowserBinding> binding;

    /** Draws for the window menu's randomization; seeded from the clock. */
    juce::Random random;
};
