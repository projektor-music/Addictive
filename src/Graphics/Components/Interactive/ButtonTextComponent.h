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
/**
    A clickable button with a text label.

    Style is shared and comes from the config key; the label is per-instance content and is passed
    in, so one config styles every button of a kind. Click handling and hover/press colouring come
    from the interactive base -- assign its onClick.
*/
class ButtonTextComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s style config and takes `label` as this instance's text.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label);

    ~ButtonTextComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const ButtonTextConfig& config;
    std::string label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonTextComponent)
};
