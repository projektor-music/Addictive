/*
  ==============================================================================

    MenuItemComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuItemConfig.h"

//==============================================================================
/*
*/

class MenuItemComponent  : public juce::Component
{
public:
    // One row inside an opened MenuDropdownComponent. label and index are per-instance content
    // supplied at construction — a MenuItemConfig styles every row built from the same key.
    MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index);
    ~MenuItemComponent() override;

    std::function<void()> onClick;

    [[nodiscard]] int getIndex() const { return index; }

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const MenuItemConfig& config;
    juce::String label;
    int index;

    bool hovering = false;
    bool pressed = false;

    enum class State { Base, Hover, Select };
    [[nodiscard]] State currentState() const { return pressed ? State::Select : (hovering ? State::Hover : State::Base); }
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuItemComponent)
};
