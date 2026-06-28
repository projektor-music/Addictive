/*
  ==============================================================================

    PanelConfig.h
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/Components/HeaderConfig.h"

//==============================================================================

/**
    Visual style data for a PanelComponent.

    A PanelConfig owns an optional HeaderConfig: when present the panel builds and
    manages a HeaderComponent from it, when std::nullopt the panel is headerless.
    The remaining fields form the panel's colour palette, shared with the widgets
    it hosts.

    Floating is NOT held here: it is runtime PanelComponent state (see
    PanelComponent::setFloating()). hasOutline stays because it drives the panel's
    own border; the panel forwards it to the header so the header can drop its top
    line and avoid a doubled edge.

    @param headerConfig    Optional header style. std::nullopt for a headerless panel; otherwise the panel renders a header from it.
    @param hasOutline      When true, the panel draws a 1px border in outlineMain around its bounds.
    @param background      Panel background fill colour.
    @param outlineMain     Panel border colour (drawn when hasOutline is true).
    @param outlineAccent   Accent colour for the panel's palette and child-widget accents.
    @param selected        Selected-state colour passed down to child widgets.
    @param backgroundHover Hover background colour passed down to child widgets.
    @param resizes         Whether the panel rescales with its parent (true) or keeps a fixed shape (false).
*/
class PanelConfig
{
public:
    /**
        @param headerConfig    Optional header style. std::nullopt for a headerless panel; otherwise the panel renders a header from it.
        @param hasOutline      When true, the panel draws a 1px border in outlineMain around its bounds.
        @param background      Panel background fill colour.
        @param outlineMain     Panel border colour (drawn when hasOutline is true).
        @param outlineAccent   Accent colour for the panel's palette and child-widget accents.
        @param selected        Selected-state colour passed down to child widgets.
        @param backgroundHover Hover background colour passed down to child widgets.
        @param resizes         Whether the panel rescales with its parent (true) or keeps a fixed shape (false).
    */
    PanelConfig(std::optional<HeaderConfig> headerConfig, bool hasOutline,
                ColorManager::Type background, ColorManager::Type outlineMain,
                ColorManager::Type outlineAccent, ColorManager::Type selected,
                ColorManager::Type backgroundHover, bool resizes);
    ~PanelConfig();

    [[nodiscard]] bool                hasHeader()          const { return headerConfig.has_value(); }
    [[nodiscard]] const HeaderConfig& getHeaderConfig()    const { return *headerConfig; }
    [[nodiscard]] bool                hasOutline()         const { return outline; }
    [[nodiscard]] ColorManager::Type  getBackground()      const { return background; }
    [[nodiscard]] ColorManager::Type  getOutlineMain()     const { return outlineMain; }
    [[nodiscard]] ColorManager::Type  getOutlineAccent()   const { return outlineAccent; }
    [[nodiscard]] ColorManager::Type  getSelected()        const { return selected; }
    [[nodiscard]] ColorManager::Type  getBackgroundHover() const { return backgroundHover; }
    [[nodiscard]] bool                isResizable()        const { return resizable; }


private:
    std::optional<HeaderConfig> headerConfig;
    bool outline;
    ColorManager::Type background;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    ColorManager::Type selected;
    ColorManager::Type backgroundHover;
    bool resizable;
};
