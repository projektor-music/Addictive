/*
  ==============================================================================

    DraggableTextLabel.h
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include "Core/Util/Constants.h"

//==============================================================================
/*
*/

class DraggableTextLabel  : public juce::Component
{
public:
    DraggableTextLabel(juce::RangedAudioParameter& parameter, int decimalPlaces, ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay);
    ~DraggableTextLabel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;

    int decimalPlaces;
    float dragStartY;

    juce::RangedAudioParameter& parameter;
    float dragStartValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DraggableTextLabel)
};
