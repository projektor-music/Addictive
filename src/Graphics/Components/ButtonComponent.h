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

//==============================================================================
/*
*/

class ButtonComponent  : public juce::Component
{
public:
    ButtonComponent();
    ButtonComponent(const ColorManager::Type background,
        const ColorManager::Type backgroundHover,
        const ColorManager::Type backgroundClicked,
        const ColorManager::Type outline,
        const ColorManager::Type outlineHover,
        const ColorManager::Type outlineClicked,
        const ColorManager::Type text,
        const std::string& label,
        float outlineWidth,
        float outlineRounding);
    ~ButtonComponent() override;

    std::function<void()> onClick;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;

    ColorManager::Type getText();
    void setText(ColorManager::Type text);

private:
    ColorManager::Type background;
    ColorManager::Type backgroundHover;
    ColorManager::Type backgroundClicked;
    ColorManager::Type outline;
    ColorManager::Type outlineHover;
    ColorManager::Type outlineClicked;
    ColorManager::Type text;
    std::string label;
    float outlineWidth;
    float outlineRounding;

    juce::Colour currentBackground;
    juce::Colour currentOutline;
    bool hovering;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonComponent)
};
