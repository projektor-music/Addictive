/*
  ==============================================================================

    VerticalBoxSliderConfig.cpp
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#include "VerticalBoxSliderConfig.h"

//==============================================================================

VerticalBoxSliderConfig::VerticalBoxSliderConfig(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay,
    bool modulatable, bool reverseValue, int dragSensitivity, bool resizes)
        : background(background), outline(outline), valueDisplay(valueDisplay),
          modulatable(modulatable), reverseValue(reverseValue), dragSensitivity(dragSensitivity), resizable(resizes)
{
}

VerticalBoxSliderConfig::~VerticalBoxSliderConfig()
{
}
