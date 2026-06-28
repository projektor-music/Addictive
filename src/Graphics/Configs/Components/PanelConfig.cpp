/*
  ==============================================================================

    PanelConfig.cpp
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#include "PanelConfig.h"

//==============================================================================

PanelConfig::PanelConfig(std::optional<HeaderConfig> headerConfig, bool hasOutline,
    ColorManager::Type background, ColorManager::Type outlineMain,
    ColorManager::Type outlineAccent, ColorManager::Type selected, ColorManager::Type backgroundHover, bool resizes)
        : headerConfig(std::move(headerConfig)), outline(hasOutline),
          background(background), outlineMain(outlineMain), outlineAccent(outlineAccent),
          selected(selected), backgroundHover(backgroundHover), resizable(resizes)
{
}

PanelConfig::~PanelConfig()
{
}
