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
#include "Core/Managers/ColourManager.h"

//==============================================================================
/*
*/
class ButtonComponent  : public juce::Component
{
public:
    ButtonComponent();
    ButtonComponent(const ColourManager::Type background,
        const ColourManager::Type backgroundHover,
        const ColourManager::Type backgroundClicked,
        const ColourManager::Type outline,
        const ColourManager::Type outlineHover,
        const ColourManager::Type outlineClicked,
        const ColourManager::Type text,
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

    ColourManager::Type getText();
    void setText(ColourManager::Type text);

private:
    ColourManager::Type background;
    ColourManager::Type backgroundHover;
    ColourManager::Type backgroundClicked;
    ColourManager::Type outline;
    ColourManager::Type outlineHover;
    ColourManager::Type outlineClicked;
    ColourManager::Type text;
    std::string label;
    float outlineWidth;
    float outlineRounding;

    juce::Colour currentBackground;
    juce::Colour currentOutline;
    bool hovering;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonComponent)
};
