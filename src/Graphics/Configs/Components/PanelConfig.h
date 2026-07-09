/*
  ==============================================================================

    PanelConfig.h
    Created: 27 Jun 2026 9:21:07am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a PanelComponent.

    A PanelConfig holds an optional header key: when present the panel builds and manages a
    HeaderComponent from that key, when std::nullopt the panel is headerless. The remaining
    fields form the panel's colour palette, shared with the widgets it hosts. Colour fields are
    StateColorType keys rather than raw ColorManager::Type values — each resolves (via
    ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's base colour.
    These are single-state roles (PanelComponent only ever reads .getBase()); hover/select on
    their StateColorConfig entries stay std::nullopt.

    Floating is NOT held here: it is runtime PanelComponent state (see PanelComponent::setFloating()).
    Whether the panel draws a border is no longer a field here: PanelComponent::paint() resolves
    outlineMainKey itself and skips the border when that colour resolves to ColorManager::Transparent
    (existence-via-transparency, same mechanism as everywhere else) — deriving that from a colour
    now requires a ConfigFactory lookup, which PanelConfig can't do without a circular include
    against ConfigFactory.h, so the check lives at the point where the component already resolves
    the colour to paint it.

    @param headerKey          Optional header key. std::nullopt for a headerless panel; otherwise the panel builds a header from it.
    @param backgroundKey      Key for the panel's background fill colour.
    @param outlineMainKey     Key for the panel's border colour (border is skipped when this resolves to ColorManager::Transparent).
    @param outlineAccentKey   Key for the accent colour used by the panel's palette and child-widget accents.
    @param selectedKey        Key for the selected-state colour passed down to child widgets.
    @param backgroundHoverKey Key for the hover background colour passed down to child widgets.
    @param resizes            Whether the panel rescales with its parent (true) or keeps a fixed shape (false).
    @param fixedWidth         Pixel width a non-resizable panel keeps — an absolute constant authored
                               against the 1300x700 default (100%) reference, never derived from the
                               window's actual size at runtime. std::nullopt (the default) for
                               resizable panels, or a fixed panel sized by its own constructor.
    @param fixedHeight        Pixel height, same rule as fixedWidth.
*/
class PanelConfig
{
public:
    /**
        @param headerKey          Optional header key. std::nullopt for a headerless panel; otherwise the panel builds a header from it.
        @param backgroundKey      Key for the panel's background fill colour.
        @param outlineMainKey     Key for the panel's border colour (border is skipped when this resolves to ColorManager::Transparent).
        @param outlineAccentKey   Key for the accent colour used by the panel's palette and child-widget accents.
        @param selectedKey        Key for the selected-state colour passed down to child widgets.
        @param backgroundHoverKey Key for the hover background colour passed down to child widgets.
        @param resizes            Whether the panel rescales with its parent (true) or keeps a fixed shape (false).
        @param fixedWidth         Pixel width a non-resizable panel keeps — an absolute constant authored
                                   against the 1300x700 default (100%) reference, never derived from the
                                   window's actual size at runtime. std::nullopt (the default) for
                                   resizable panels, or a fixed panel sized by its own constructor.
        @param fixedHeight        Pixel height, same rule as fixedWidth.
    */
    PanelConfig(const std::optional<ConfigKeys::HeaderType> headerKey,
                ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineMainKey,
                ConfigKeys::StateColorType outlineAccentKey, ConfigKeys::StateColorType selectedKey,
                ConfigKeys::StateColorType backgroundHoverKey, bool resizes,
                std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : headerKey(headerKey), backgroundKey(backgroundKey), outlineMainKey(outlineMainKey),
          outlineAccentKey(outlineAccentKey), selectedKey(selectedKey), backgroundHoverKey(backgroundHoverKey),
          resizable(resizes), fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] bool                       hasHeader()             const { return headerKey.has_value(); }
    [[nodiscard]] ConfigKeys::HeaderType     getHeaderKey()          const { return *headerKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()      const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineMainKey()     const { return outlineMainKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineAccentKey()   const { return outlineAccentKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSelectedKey()        const { return selectedKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundHoverKey() const { return backgroundHoverKey; }
    [[nodiscard]] bool                       isResizable()           const { return resizable; }
    [[nodiscard]] std::optional<int>         getFixedWidth()         const { return fixedWidth; }
    [[nodiscard]] std::optional<int>         getFixedHeight()        const { return fixedHeight; }

private:
    std::optional<ConfigKeys::HeaderType> headerKey;
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineMainKey;
    ConfigKeys::StateColorType outlineAccentKey;
    ConfigKeys::StateColorType selectedKey;
    ConfigKeys::StateColorType backgroundHoverKey;
    bool resizable;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
