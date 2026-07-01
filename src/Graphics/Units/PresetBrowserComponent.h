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

#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/*
*/

class PresetBrowserComponent  : public juce::Component
{
public:
    PresetBrowserComponent(ConfigKeys::PresetType type, ParameterRegistry& registry);
    ~PresetBrowserComponent() override;

    std::function<void()> onBack;
    std::function<void()> onForward;
    std::function<void()> onMenu;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
