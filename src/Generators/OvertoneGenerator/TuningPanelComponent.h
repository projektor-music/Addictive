/*
  ==============================================================================

    TuningPanelComponent.h
    Created: 9 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Units/TuningComponent.h"

#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/*
    Headerless, fixed-size PanelComponent wrapping TuningComponent (top half) plus a reserved
    slot for the future scale/key-lock component (bottom half). Exists so the 50/50 split stays
    an internal, hand-written concern while the panel participates in OvertoneComponent's
    layoutRow() call as one opaque, non-resizable row member -- without this wrapper,
    layoutRow()'s default cross-axis centering would silently change the split. See
    docs/plans/2026-07-06_resizes-implementation.md Chapter 2.
*/

class TuningPanelComponent  : public PanelComponent
{
public:
    TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry);
    ~TuningPanelComponent() override;

    void resized() override;

private:
    std::unique_ptr<TuningComponent> tuningComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningPanelComponent)
};
