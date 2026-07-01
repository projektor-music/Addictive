/*
  ==============================================================================

    TextLabelStaticComponent.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelStaticConfig.h"

//==============================================================================
/*
*/

class TextLabelStaticComponent  : public juce::Component
{
public:
    // A non-interactive text label (e.g. a field descriptor). The text is per-instance content
    // and is supplied at construction; setText updates it later. Styling comes from the config key.
    TextLabelStaticComponent(ConfigKeys::TextLabelStaticType key, juce::String text);
    ~TextLabelStaticComponent() override;

    void setText(const juce::String& newText);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    const TextLabelStaticConfig& config;
    juce::String text;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelStaticComponent)
};
