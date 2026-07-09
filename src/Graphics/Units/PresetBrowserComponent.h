/*
  ==============================================================================

    PresetBrowserComponent.h
    Created: 30 Jun 2026 7:41:37pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/Units/PresetBrowserConfig.h"

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"

//==============================================================================
/*
*/

class PresetBrowserComponent  : public BaseComponent
{
public:
    explicit PresetBrowserComponent(ConfigKeys::PresetType type);
    ~PresetBrowserComponent() override;

    std::function<void()> onBack;
    std::function<void()> onForward;
    std::function<void()> onMenu;
    std::function<void(int)> onPresetSelected;

    void paint (juce::Graphics&) override;
    void resized() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }
    [[nodiscard]] int getFixedWidth() const override { return config.getFixedWidth(); }
    [[nodiscard]] int getFixedHeight() const override { return config.getFixedHeight(); }

private:
    const PresetBrowserConfig& config;

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
