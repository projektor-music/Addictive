/*
  ==============================================================================

    ModWheelCurveEditorComponent.h
    Created: 3 Oct 2026 2:44:27pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Components/CurveEditorComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/** The mod wheel's remap graph: a plain curve editor that also draws where the wheel currently sits on the curve. */
class ModWheelCurveEditorComponent  : public CurveEditorComponent
{
public:
    /** As CurveEditorComponent's constructor with no grid; `markerKey` colours the marker. */
    ModWheelCurveEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                                 DomainStateWatcher& watcher, DomainStateRegistry::Handle curveEntry,
                                 ConfigKeys::StateColorType markerKey, float markerDiameter);

    /** Moves the marker to wheel position `position`, 0..1, repainting only when it moved. */
    void setMarkerPosition(float position);

    /** The curve, then a filled circle at (position, curve value at position) over it. */
    void paint(juce::Graphics& g) override;

private:
    ConfigKeys::StateColorType markerKey;
    float markerDiameter;
    float markerPosition = 0.0f;
};
