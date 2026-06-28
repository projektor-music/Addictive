/*
  ==============================================================================

    DraggableTextLabelConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

//==============================================================================

/**
    Visual style data for a DraggableTextLabel.

    Holds only shared style; the bound parameter and decimalPlaces are per-instance and
    stay constructor arguments, so one config can serve many labels.

    @param background   Background fill colour of the field.
    @param outline      Outline colour around the field.
    @param valueDisplay Colour of the displayed value text.
    @param resizes      Whether the label rescales with its parent (true) or keeps a fixed shape (false).
*/
class DraggableTextLabelConfig
{
public:
    /**
        @param background   Background fill colour of the field.
        @param outline      Outline colour around the field.
        @param valueDisplay Colour of the displayed value text.
        @param resizes      Whether the label rescales with its parent (true) or keeps a fixed shape (false).
    */
    DraggableTextLabelConfig(ColorManager::Type background, ColorManager::Type outline,
                             ColorManager::Type valueDisplay, bool resizes);
    ~DraggableTextLabelConfig();

    [[nodiscard]] ColorManager::Type getBackground()   const { return background; }
    [[nodiscard]] ColorManager::Type getOutline()      const { return outline; }
    [[nodiscard]] ColorManager::Type getValueDisplay() const { return valueDisplay; }
    [[nodiscard]] bool isResizable()                   const { return resizable; }

private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;
    bool resizable;
};
