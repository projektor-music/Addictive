/*
  ==============================================================================

    GraphicsImporter.h
    Created: 27 Oct 2025 8:27:45pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <fstream>

#include "Core/Managers/ColourManager.h"

class GraphicsImporter
{
public:
    static bool load(juce::File file);
    static bool save(const juce::String& filePath);
};
