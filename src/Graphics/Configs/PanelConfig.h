/*
  ==============================================================================

    PanelConfig.h
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/HeaderConfig.h"

//==============================================================================

class PanelConfig
{
public:
    PanelConfig(std::optional<HeaderConfig> headerConfig, bool isFloating,
                bool hasOutline, ColorManager::Type background, ColorManager::Type outlineMain,
                ColorManager::Type outlineAccent, ColorManager::Type selected,
                ColorManager::Type backgroundHover);
    ~PanelConfig();

    [[nodiscard]] bool                hasHeader()          const { return headerConfig.has_value(); }
    [[nodiscard]] const HeaderConfig& getHeaderConfig()    const { return *headerConfig; }
    [[nodiscard]] bool                isFloating()         const { return floating; }
    [[nodiscard]] bool                hasOutline()         const { return outline; }
    [[nodiscard]] ColorManager::Type  getBackground()      const { return background; }
    [[nodiscard]] ColorManager::Type  getOutlineMain()     const { return outlineMain; }
    [[nodiscard]] ColorManager::Type  getOutlineAccent()   const { return outlineAccent; }
    [[nodiscard]] ColorManager::Type  getSelected()        const { return selected; }
    [[nodiscard]] ColorManager::Type  getBackgroundHover() const { return backgroundHover; }

private:
    std::optional<HeaderConfig> headerConfig;
    bool floating;
    bool outline;
    ColorManager::Type background;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    ColorManager::Type selected;
    ColorManager::Type backgroundHover;
};
