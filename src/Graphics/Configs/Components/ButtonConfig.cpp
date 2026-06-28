/*
  ==============================================================================

    ButtonConfig.cpp
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#include "ButtonConfig.h"

//==============================================================================

ButtonConfig::ButtonConfig(ColorManager::Type background, ColorManager::Type backgroundHover, ColorManager::Type backgroundClicked,
    ColorManager::Type outline, ColorManager::Type outlineHover, ColorManager::Type outlineClicked,
    ColorManager::Type text, float outlineWidth, float outlineRounding, bool resizes)
        : background(background), backgroundHover(backgroundHover), backgroundClicked(backgroundClicked),
          outline(outline), outlineHover(outlineHover), outlineClicked(outlineClicked),
          text(text), outlineWidth(outlineWidth), outlineRounding(outlineRounding), resizable(resizes)
{
}

ButtonConfig::~ButtonConfig()
{
}
