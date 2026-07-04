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

#include "Graphics/Components/ButtonIconComponent.h"
#include "Graphics/Components/MenuDropdownComponent.h"

#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/*
*/

class PresetBrowserComponent  : public juce::Component
{
public:
    // registry is optional: a header-hosted PresetBrowserComponent (see HeaderComponent) has no
    // registry available to give it, since PanelComponent/HeaderComponent don't carry one.
    PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry* registry = nullptr);
    ~PresetBrowserComponent() override;

    std::function<void()> onBack;
    std::function<void()> onForward;
    std::function<void()> onMenu;
    std::function<void(int)> onPresetSelected;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const PresetBrowserConfig& config;
    ParameterRegistry* registry;   // may be null (see ctor) — unused beyond this pass, groundwork
                                    // for the future preset system.

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
