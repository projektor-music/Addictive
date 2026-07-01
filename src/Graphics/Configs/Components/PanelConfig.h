/*
  ==============================================================================

    PanelConfig.h
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a PanelComponent.

    A PanelConfig holds an optional header key: when present the panel builds and manages a
    HeaderComponent from that key, when std::nullopt the panel is headerless. The remaining
    fields form the panel's colour palette, shared with the widgets it hosts.

    Floating is NOT held here: it is runtime PanelComponent state (see PanelComponent::setFloating()).
    hasOutline stays because it drives the panel's own border; the panel forwards it to the
    header so the header can drop its top line and avoid a doubled edge.

    @param headerKey       Optional header key. std::nullopt for a headerless panel; otherwise the panel builds a header from it.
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
        @param headerKey       Optional header key. std::nullopt for a headerless panel; otherwise the panel builds a header from it.
        @param hasOutline      When true, the panel draws a 1px border in outlineMain around its bounds.
        @param background      Panel background fill colour.
        @param outlineMain     Panel border colour (drawn when hasOutline is true).
        @param outlineAccent   Accent colour for the panel's palette and child-widget accents.
        @param selected        Selected-state colour passed down to child widgets.
        @param backgroundHover Hover background colour passed down to child widgets.
        @param resizes         Whether the panel rescales with its parent (true) or keeps a fixed shape (false).
    */
    PanelConfig(std::optional<ConfigKeys::HeaderType> headerKey, bool hasOutline,
                ColorManager::Type background, ColorManager::Type outlineMain,
                ColorManager::Type outlineAccent, ColorManager::Type selected,
                ColorManager::Type backgroundHover, bool resizes)
        : headerKey(headerKey), outline(hasOutline),
          background(background), outlineMain(outlineMain), outlineAccent(outlineAccent),
          selected(selected), backgroundHover(backgroundHover), resizable(resizes)
    {
    }

    [[nodiscard]] bool                    hasHeader()          const { return headerKey.has_value(); }
    [[nodiscard]] ConfigKeys::HeaderType  getHeaderKey()       const { return *headerKey; }
    [[nodiscard]] bool                    hasOutline()         const { return outline; }
    [[nodiscard]] ColorManager::Type      getBackground()      const { return background; }
    [[nodiscard]] ColorManager::Type      getOutlineMain()     const { return outlineMain; }
    [[nodiscard]] ColorManager::Type      getOutlineAccent()   const { return outlineAccent; }
    [[nodiscard]] ColorManager::Type      getSelected()        const { return selected; }
    [[nodiscard]] ColorManager::Type      getBackgroundHover() const { return backgroundHover; }
    [[nodiscard]] bool                    isResizable()        const { return resizable; }

private:
    std::optional<ConfigKeys::HeaderType> headerKey;
    bool outline;
    ColorManager::Type background;
    ColorManager::Type outlineMain;
    ColorManager::Type outlineAccent;
    ColorManager::Type selected;
    ColorManager::Type backgroundHover;
    bool resizable;
};
