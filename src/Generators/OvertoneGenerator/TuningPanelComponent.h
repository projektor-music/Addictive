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

    // Tracks TuningComponent's own internal scale-down (resizes plan follow-up, 2026-07-12):
    // TuningComponent is fixed on both axes, so when this panel's height (its flex/cross axis in
    // OvertoneComponent's row) starves it below its authored 60px, it scale-steps down uniformly
    // -- shrinking its rendered *width* too, even though only height was actually short. Without
    // this override, the panel's own row-claimed width would stay a constant 200px regardless,
    // leaving a dead zone between TuningComponent's now-narrower footprint and wherever the next
    // row member starts. Scaling the config's authored fixedWidth by the same step lets that
    // sibling (HarmonicEditor today) absorb exactly what was freed. Approximate, not lag-free:
    // reflects this panel's *current* height, one resize pass behind the very latest during a
    // continuous live drag -- self-corrects on the next pass, no hysteresis.
    [[nodiscard]] std::optional<int> getFixedWidth() const override;

    void resized() override;

private:
    std::unique_ptr<TuningComponent> tuningComponent;

    // Used only by getFixedWidth(), ahead of the outer row ever assigning this panel a width for
    // the current pass -- so it can only react to height (this panel's own current height is
    // real, externally-established information; its own current *width* is exactly what
    // getFixedWidth() is computing, so checking width here would be circular). A height of 0
    // (no real size yet) means "no constraint known", not maximal starvation. resized() below
    // does its own, more complete both-axes check once width is also known for this pass.
    [[nodiscard]] float outerWidthClaimStep() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningPanelComponent)
};
