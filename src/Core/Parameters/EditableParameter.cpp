/*
  ==============================================================================

    EditableParameter.cpp
    Created: 28 Aug 2026 6:19:51pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EditableParameter.h"

//==============================================================================

// Both destructors are defined here rather than defaulted in the header so each class has one
// translation unit to anchor its vtable in, instead of emitting a copy in every file that includes
// the interface.
EditableParameter::Listener::~Listener() = default;

EditableParameter::~EditableParameter() = default;
