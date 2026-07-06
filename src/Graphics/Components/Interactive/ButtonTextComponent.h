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

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonTextConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/*
*/

class ButtonTextComponent  : public BaseInteractiveComponent
{
public:
    ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label);
    ~ButtonTextComponent() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonTextConfig& config;
    std::string label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};
