/*
  ==============================================================================

    FaderConfig.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/** Style and layout data for a FaderComponent. */
class FaderConfig
{
public:
    /**
        @param trackKey    Key for the unfilled track.
        @param fillKey     Key for the track below the thumb.
        @param thumbKey    Key for the thumb's fill.
        @param outlineKey  Key for the thumb's outline.
        @param trackWidth  Track width in pixels.
        @param thumbHeight Thumb height in pixels; the thumb spans the content box's width.
        @param fixedWidth  Pixel width the fader keeps, or std::nullopt if that axis flexes.
        @param marginKey   Key for the fader's margin, or std::nullopt for none.
        @param paddingKey  Key for the fader's padding, or std::nullopt for none.
    */
    FaderConfig(ConfigKeys::StateColorType trackKey, ConfigKeys::StateColorType fillKey,
                ConfigKeys::StateColorType thumbKey, ConfigKeys::StateColorType outlineKey,
                int trackWidth, int thumbHeight, std::optional<int> fixedWidth,
                std::optional<ConfigKeys::EdgeType> marginKey, std::optional<ConfigKeys::EdgeType> paddingKey)
        : trackKey(trackKey), fillKey(fillKey), thumbKey(thumbKey), outlineKey(outlineKey),
          trackWidth(trackWidth), thumbHeight(thumbHeight), fixedWidth(fixedWidth),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTrackKey()   const { return trackKey; }
    [[nodiscard]] ConfigKeys::StateColorType getFillKey()    const { return fillKey; }
    [[nodiscard]] ConfigKeys::StateColorType getThumbKey()   const { return thumbKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey() const { return outlineKey; }
    [[nodiscard]] int getTrackWidth()  const { return trackWidth; }
    [[nodiscard]] int getThumbHeight() const { return thumbHeight; }
    [[nodiscard]] std::optional<int> getFixedWidth() const { return fixedWidth; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, for the round-trip tests. */
    bool operator==(const FaderConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<FaderConfig>& describeFields()
    {
        static const FieldTable<FaderConfig> table {
            Fields::member("trackKey", &FaderConfig::trackKey),
            Fields::member("fillKey", &FaderConfig::fillKey),
            Fields::member("thumbKey", &FaderConfig::thumbKey),
            Fields::member("outlineKey", &FaderConfig::outlineKey),
            Fields::member("trackWidth", &FaderConfig::trackWidth, FieldBounds::nonNegative()),
            Fields::member("thumbHeight", &FaderConfig::thumbHeight, FieldBounds::nonNegative()),
            Fields::member("fixedWidth", &FaderConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("marginKey", &FaderConfig::marginKey),
            Fields::member("paddingKey", &FaderConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType trackKey;
    ConfigKeys::StateColorType fillKey;
    ConfigKeys::StateColorType thumbKey;
    ConfigKeys::StateColorType outlineKey;
    int trackWidth;
    int thumbHeight;
    std::optional<int> fixedWidth;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
