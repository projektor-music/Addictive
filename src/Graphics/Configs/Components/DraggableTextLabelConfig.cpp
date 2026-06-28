/*
  ==============================================================================

    DraggableTextLabelConfig.cpp
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#include "DraggableTextLabelConfig.h"

//==============================================================================

DraggableTextLabelConfig::DraggableTextLabelConfig(ColorManager::Type background, ColorManager::Type outline,
    ColorManager::Type valueDisplay, bool resizes)
        : background(background), outline(outline), valueDisplay(valueDisplay), resizable(resizes)
{
}

DraggableTextLabelConfig::~DraggableTextLabelConfig()
{
}
