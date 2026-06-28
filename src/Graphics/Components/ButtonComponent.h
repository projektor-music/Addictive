/*
  ==============================================================================

    ButtonComponent.h
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/Components/ButtonConfig.h"

//==============================================================================
/*
*/

class ButtonComponent  : public juce::Component
{
public:
    ButtonComponent(const ButtonConfig& config, const std::string& label);
    ~ButtonComponent() override;

    std::function<void()> onClick;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonConfig& config;
    std::string label;

    juce::Colour currentBackground;
    juce::Colour currentOutline;
    bool hovering;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonComponent)
};
