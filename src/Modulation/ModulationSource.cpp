/*
  ==============================================================================

    ModulationSource.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationSource.h"

//==============================================================================

// Defined out of line so the vtable is emitted in this translation unit alone rather than in every
// one that includes the header -- the reason every polymorphic base in the project keeps its
// destructor definition.
ModulationSource::~ModulationSource() = default;

float ModulationSource::getPlayheadPosition() const noexcept
{
    return -1.0f;
}
