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

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/*
*/

class ButtonIconComponent  : public BaseInteractiveComponent
{
public:
    // icon is a single glyph from the FontManager::Icon (Phosphor) typeface's private-use-area
    // codepoints, e.g. juce::String::charToString((juce::juce_wchar) 0xE138) -- not narrow text,
    // hence juce::String here rather than ButtonTextComponent's std::string label.
    ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon);
    ~ButtonIconComponent() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonIconConfig& config;
    juce::String icon;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonIconComponent)
};
