/*
  ==============================================================================

    PanelConfig.cpp
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#include "PanelConfig.h"

//==============================================================================

PanelConfig::PanelConfig(std::optional<HeaderConfig> headerConfig, bool isFloating,
    bool hasOutline, ColorManager::Type background, ColorManager::Type outlineMain,
    ColorManager::Type outlineAccent, ColorManager::Type selected, ColorManager::Type backgroundHover)
        : headerConfig(std::move(headerConfig)), floating(isFloating), outline(hasOutline),
          background(background), outlineMain(outlineMain), outlineAccent(outlineAccent),
          selected(selected), backgroundHover(backgroundHover)
{
}

PanelConfig::~PanelConfig()
{
}
