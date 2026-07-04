/*
  ==============================================================================

    ButtonTextConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Visual style data for a ButtonTextComponent.

    Holds only shared style; the button's label is a per-instance value and stays a
    constructor argument, so one ButtonTextConfig can serve many buttons with different text.
    Colour fields are StateColorType keys rather than raw ColorManager::Type values — each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that
    role's base/hover/select colours.

    @param backgroundKey   Key for the fill colour's base/hover/select states.
    @param outlineKey      Key for the outline colour's base/hover/select states.
    @param textKey         Key for the label text colour's base/hover/select states.
    @param font            Font used for the label text.
    @param outlineWidth    Outline stroke width in pixels.
    @param outlineRounding Corner radius of the rounded outline in pixels.
    @param resizes         Whether the button rescales with its parent (true) or keeps a fixed shape (false).
*/
class ButtonTextConfig
{
public:
    /**
        @param backgroundKey   Key for the fill colour's base/hover/select states.
        @param outlineKey      Key for the outline colour's base/hover/select states.
        @param textKey         Key for the label text colour's base/hover/select states.
        @param font            Font used for the label text.
        @param outlineWidth    Outline stroke width in pixels.
        @param outlineRounding Corner radius of the rounded outline in pixels.
        @param resizes         Whether the button rescales with its parent (true) or keeps a fixed shape (false).
    */
    ButtonTextConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                      ConfigKeys::StateColorType textKey, FontManager::Type font,
                      float outlineWidth, float outlineRounding, bool resizes)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), textKey(textKey), font(font),
          outlineWidth(outlineWidth), outlineRounding(outlineRounding), resizable(resizes)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTextKey()       const { return textKey; }
    [[nodiscard]] FontManager::Type  getFont()              const { return font; }
    [[nodiscard]] float getOutlineWidth()                   const { return outlineWidth; }
    [[nodiscard]] float getOutlineRounding()                const { return outlineRounding; }
    [[nodiscard]] bool  isResizable()                       const { return resizable; }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType textKey;
    FontManager::Type  font;
    float outlineWidth;
    float outlineRounding;
    bool  resizable;
};
