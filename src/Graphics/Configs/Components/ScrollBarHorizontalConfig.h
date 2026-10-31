/*
  ==============================================================================

    ScrollBarHorizontalConfig.h
    Created: 23 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a ScrollBarHorizontalComponent.

    The two thickness numbers exist because the bar is drawn thinner than the area it can be
    grabbed in, and that gap is the whole point rather than an accident. `barThickness` is what the
    user sees; the component's own height is whatever its owner gives it, and every pixel of that is
    a hit target. A scrollbar wide enough to be pleasant to look at and one wide enough to be
    pleasant to grab are different sizes, which is the same split `AhdsrGraphConfig::grabRadius`
    makes for the envelope graph's handles.

    Colour fields are StateColorType keys rather than raw ColorManager::Type values -- each resolves
    (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base/hover/select colours, so the thumb's hover and drag states come from the role rather than
    from arithmetic here.
*/
class ScrollBarHorizontalConfig
{
public:
    /**
        @param trackKey      Key for the groove the thumb slides along.
        @param thumbKey      Key for the thumb itself. Its hover state is used while the pointer is
                             inside the component, and its select state while a drag is in progress.
        @param barThickness  DRAWN height of the track and thumb in pixels. Not the component's
                             height -- the component is as tall as its owner makes it, and the extra
                             is invisible grab area.
        @param cornerRadius  Corner radius of both the track and the thumb, in pixels.
        @param minThumbWidth Floor on the thumb's drawn width. Without it, zooming far enough in
                             makes the thumb narrower than a pointer can land on, so the control
                             disappears exactly when it becomes most useful.
        @param fixedWidth    Pixel width the bar keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight   Pixel height, same rule as fixedWidth.
        @param marginKey     Key for the bar's margin, or std::nullopt for none.
        @param paddingKey    Key for the bar's padding, or std::nullopt for none.
        @param zoomHandleWidth Pixel width of the zoom handle at each end of the thumb, or 0 for a
                             bar that only scrolls.
    */
    ScrollBarHorizontalConfig(ConfigKeys::StateColorType trackKey, ConfigKeys::StateColorType thumbKey,
                              float barThickness, float cornerRadius, float minThumbWidth,
                              std::optional<int> fixedWidth = std::nullopt,
                              std::optional<int> fixedHeight = std::nullopt,
                              std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                              std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                              float zoomHandleWidth = 0.0f)
        : trackKey(trackKey), thumbKey(thumbKey),
          barThickness(barThickness), cornerRadius(cornerRadius), minThumbWidth(minThumbWidth),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), paddingKey(paddingKey), zoomHandleWidth(zoomHandleWidth)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTrackKey() const { return trackKey; }
    [[nodiscard]] ConfigKeys::StateColorType getThumbKey() const { return thumbKey; }
    [[nodiscard]] float getBarThickness()  const { return barThickness; }
    [[nodiscard]] float getCornerRadius()  const { return cornerRadius; }
    [[nodiscard]] float getMinThumbWidth() const { return minThumbWidth; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }
    [[nodiscard]] float getZoomHandleWidth() const { return zoomHandleWidth; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const ScrollBarHorizontalConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<ScrollBarHorizontalConfig>& describeFields()
    {
        static const FieldTable<ScrollBarHorizontalConfig> table {
            Fields::member("trackKey", &ScrollBarHorizontalConfig::trackKey),
            Fields::member("thumbKey", &ScrollBarHorizontalConfig::thumbKey),
            Fields::member("barThickness", &ScrollBarHorizontalConfig::barThickness, FieldBounds::nonNegative()),
            Fields::member("cornerRadius", &ScrollBarHorizontalConfig::cornerRadius, FieldBounds::nonNegative()),
            Fields::member("minThumbWidth", &ScrollBarHorizontalConfig::minThumbWidth, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &ScrollBarHorizontalConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &ScrollBarHorizontalConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &ScrollBarHorizontalConfig::marginKey),
            Fields::member("paddingKey", &ScrollBarHorizontalConfig::paddingKey),
            Fields::member("zoomHandleWidth", &ScrollBarHorizontalConfig::zoomHandleWidth, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType trackKey;
    ConfigKeys::StateColorType thumbKey;
    float barThickness;
    float cornerRadius;
    float minThumbWidth;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    float zoomHandleWidth;
};
