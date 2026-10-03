/*
  ==============================================================================

    WheelConfig.h
    Created: 3 Oct 2026 2:16:10pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/** Style for a WheelComponent: its slot, thumb and outline colours and the thumb's size. */
class WheelConfig
{
public:
    /**
        @param trackKey     Key for the slot the thumb travels in.
        @param thumbKey     Key for the thumb; Hover on hover, Select while dragged.
        @param outlineKey   Key for the slot's outline.
        @param thumbHeight  The thumb's height in pixels.
        @param outlineWidth The slot outline's width.
        @param cornerRadius The slot's and thumb's corner radius.
    */
    WheelConfig(ConfigKeys::StateColorType trackKey, ConfigKeys::StateColorType thumbKey,
                ConfigKeys::StateColorType outlineKey, int thumbHeight, float outlineWidth, float cornerRadius)
        : trackKey(trackKey), thumbKey(thumbKey), outlineKey(outlineKey), thumbHeight(thumbHeight),
          outlineWidth(outlineWidth), cornerRadius(cornerRadius)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTrackKey()   const { return trackKey; }
    [[nodiscard]] ConfigKeys::StateColorType getThumbKey()   const { return thumbKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey() const { return outlineKey; }
    [[nodiscard]] int   getThumbHeight()  const { return thumbHeight; }
    [[nodiscard]] float getOutlineWidth() const { return outlineWidth; }
    [[nodiscard]] float getCornerRadius() const { return cornerRadius; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const WheelConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<WheelConfig>& describeFields()
    {
        static const FieldTable<WheelConfig> table {
            Fields::member("trackKey", &WheelConfig::trackKey),
            Fields::member("thumbKey", &WheelConfig::thumbKey),
            Fields::member("outlineKey", &WheelConfig::outlineKey),
            Fields::member("thumbHeight", &WheelConfig::thumbHeight, FieldBounds::nonNegative()),
            Fields::member("outlineWidth", &WheelConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("cornerRadius", &WheelConfig::cornerRadius, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType trackKey;
    ConfigKeys::StateColorType thumbKey;
    ConfigKeys::StateColorType outlineKey;
    int thumbHeight;
    float outlineWidth;
    float cornerRadius;
};
