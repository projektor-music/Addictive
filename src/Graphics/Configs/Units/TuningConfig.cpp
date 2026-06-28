/*
  ==============================================================================

    TuningConfig.cpp
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#include "TuningConfig.h"

//==============================================================================

TuningConfig::TuningConfig(DraggableTextLabelConfig labelConfig, ColorManager::Type outline, bool resizes)
    : labelConfig(std::move(labelConfig)), outline(outline), resizable(resizes)
{
}

TuningConfig::~TuningConfig()
{
}
