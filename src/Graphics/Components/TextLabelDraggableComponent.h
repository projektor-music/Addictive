/*
  ==============================================================================

    TextLabelDraggableComponent.h
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include "Core/Util/Constants.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"

//==============================================================================
/*
*/

class TextLabelDraggableComponent  : public juce::Component
{
public:
    TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter);
    ~TextLabelDraggableComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    const TextLabelDraggableConfig& config;

    juce::RangedAudioParameter& parameter;
    float dragStartY;
    float dragStartValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelDraggableComponent)
};
