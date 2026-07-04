/*
  ==============================================================================

    ButtonIconComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"

//==============================================================================
/*
*/

class ButtonIconComponent  : public juce::Component
{
public:
    // icon is a single glyph from the FontManager::Icon (Phosphor) typeface's private-use-area
    // codepoints, e.g. juce::String::charToString((juce::juce_wchar) 0xE138) -- not narrow text,
    // hence juce::String here rather than ButtonTextComponent's std::string label.
    ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon);
    ~ButtonIconComponent() override;

    std::function<void()> onClick;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonIconConfig& config;
    juce::String icon;

    bool hovering = false;
    bool pressed = false;

    enum class State { Base, Hover, Select };
    [[nodiscard]] State currentState() const { return pressed ? State::Select : (hovering ? State::Hover : State::Base); }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonIconComponent)
};
