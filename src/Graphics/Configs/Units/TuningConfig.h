/*
  ==============================================================================

    TuningConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/Components/DraggableTextLabelConfig.h"

//==============================================================================

/**
    Visual style data for a TuningComponent.

    Embeds the DraggableTextLabelConfig shared by all of its tuning fields (the labels'
    per-instance parameter and decimalPlaces stay constructor arguments at creation).

    @param labelConfig Style shared by the five tuning fields.
    @param outline     Colour of the box the TuningComponent draws around itself.
    @param resizes     Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
*/
class TuningConfig
{
public:
    /**
        @param labelConfig Style shared by the five tuning fields.
        @param outline     Colour of the box the TuningComponent draws around itself.
        @param resizes     Whether the unit rescales with its parent (true) or keeps a fixed shape (false).
    */
    TuningConfig(DraggableTextLabelConfig labelConfig, ColorManager::Type outline, bool resizes);
    ~TuningConfig();

    [[nodiscard]] const DraggableTextLabelConfig& getDraggableTextLabelConfig() const { return labelConfig; }
    [[nodiscard]] ColorManager::Type getOutline()                               const { return outline; }
    [[nodiscard]] bool isResizable()                                            const { return resizable; }

private:
    DraggableTextLabelConfig labelConfig;
    ColorManager::Type outline;
    bool resizable;
};
