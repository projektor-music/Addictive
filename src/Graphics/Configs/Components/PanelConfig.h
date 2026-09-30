/*
  ==============================================================================

    PanelConfig.h
    Created: 27 Jun 2026 9:21:07am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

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
        @param outlineWidth       Border stroke width in pixels. Unused when outlineMainKey resolves to
                                   ColorManager::Transparent, since the border is skipped entirely.
        @param fixedWidth         Pixel width the panel keeps on that axis — an absolute constant authored
                                   against the 1300x700 default (100%) reference, never derived from the
                                   window's actual size at runtime. std::nullopt (the default) means
                                   that axis flexes.
        @param fixedHeight        Pixel height, same rule as fixedWidth.
        @param paddingKey         Key for the panel's padding -- the band inside its border that its
                                   content is laid out within -- or std::nullopt for none. Only the top
                                   edge is read today, as the gap below the header strip, so this is
                                   authored on panels that have a header and left std::nullopt on those
                                   that do not.
        @param minimizeToBottom   Which edge a minimized panel keeps. Defaults to the top, which is
                                   what every panel did before 2026-09-06.
    */
    PanelConfig(const std::optional<ConfigKeys::HeaderType> headerKey,
                ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineMainKey,
                ConfigKeys::StateColorType outlineAccentKey, ConfigKeys::StateColorType selectedKey,
                ConfigKeys::StateColorType backgroundHoverKey, float outlineWidth,
                std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
                std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                bool minimizeToBottom = false)
        : headerKey(headerKey), backgroundKey(backgroundKey), outlineMainKey(outlineMainKey),
          outlineAccentKey(outlineAccentKey), selectedKey(selectedKey), backgroundHoverKey(backgroundHoverKey),
          outlineWidth(outlineWidth), fixedWidth(fixedWidth), fixedHeight(fixedHeight), paddingKey(paddingKey),
          minimizeToBottom(minimizeToBottom)
    {
    }

    [[nodiscard]] bool                       hasHeader()             const { return headerKey.has_value(); }
    [[nodiscard]] ConfigKeys::HeaderType     getHeaderKey()          const { return *headerKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()      const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineMainKey()     const { return outlineMainKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineAccentKey()   const { return outlineAccentKey; }
    [[nodiscard]] ConfigKeys::StateColorType getSelectedKey()        const { return selectedKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundHoverKey() const { return backgroundHoverKey; }
    [[nodiscard]] float                      getOutlineWidth()       const { return outlineWidth; }
    [[nodiscard]] std::optional<int>         getFixedWidth()         const { return fixedWidth; }
    [[nodiscard]] std::optional<int>         getFixedHeight()        const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Which edge a minimized panel keeps.

        false -- the default and what every panel did before 2026-09-06 -- keeps the TOP edge, so the
        panel collapses upward and its header stays where the panel's top was. true keeps the BOTTOM
        edge, which is what a dock pinned to the bottom of the window needs: its header should end up
        at the bottom, not float up to where its top used to be.

        Read in two places, and they cannot disagree because they read this same field: the panel
        honours it when nothing lays the panel out, and an owner honours it by anchoring its own
        layout to the same edge.
    */
    [[nodiscard]] bool minimizesToBottom() const { return minimizeToBottom; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const PanelConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<PanelConfig>& describeFields()
    {
        static const FieldTable<PanelConfig> table {
            Fields::member("headerKey", &PanelConfig::headerKey),
            Fields::member("backgroundKey", &PanelConfig::backgroundKey),
            Fields::member("outlineMainKey", &PanelConfig::outlineMainKey),
            Fields::member("outlineAccentKey", &PanelConfig::outlineAccentKey),
            Fields::member("selectedKey", &PanelConfig::selectedKey),
            Fields::member("backgroundHoverKey", &PanelConfig::backgroundHoverKey),
            Fields::member("outlineWidth", &PanelConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &PanelConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &PanelConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &PanelConfig::paddingKey),
            Fields::member("minimizeToBottom", &PanelConfig::minimizeToBottom),
        };

        return table;
    }

private:
    std::optional<ConfigKeys::HeaderType> headerKey;
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineMainKey;
    ConfigKeys::StateColorType outlineAccentKey;
    ConfigKeys::StateColorType selectedKey;
    ConfigKeys::StateColorType backgroundHoverKey;
    float outlineWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    bool minimizeToBottom;
};
