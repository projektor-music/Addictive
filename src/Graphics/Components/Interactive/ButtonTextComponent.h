/*
  ==============================================================================

    ButtonTextComponent.h
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonTextConfig.h"

//==============================================================================
/*
*/

class ButtonTextComponent  : public juce::Component
{
public:
    ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label);
    ~ButtonTextComponent() override;

    std::function<void()> onClick;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonTextConfig& config;
    std::string label;

    bool hovering = false;
    bool pressed = false;

    enum class State { Base, Hover, Select };
    [[nodiscard]] State currentState() const { return pressed ? State::Select : (hovering ? State::Hover : State::Base); }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};
