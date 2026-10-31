/*
  ==============================================================================

    TuningPanelComponent.h
    Created: 9 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Units/MusicalScaleComponent.h"
#include "Graphics/Units/TuningComponent.h"

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/**
    A headerless, fixed-size panel holding the oscillator's two pitch units, stacked and
    top-anchored: the musical scale unit above, the tuning unit below it, and whatever height is
    left over kept empty.

    It is a seam rather than a widget, and it exists so that a hand-written stack survives a
    layoutRow() call. Without the wrapper the two units would be direct row members of the parent,
    and the row's own cross-axis rules -- not this class -- would decide their proportions. With it,
    the row sees one opaque, non-resizable member.

    **Scale sits ABOVE tuning, which inverts what this panel held until 2026-09-05.** The lower half
    was reserved empty for exactly this unit; filling it moved the tuning unit down into the reserved
    slot rather than putting the new one there. The developer asked for that order, and the stack
    reads bottom-up as the pitch pipeline: the tuning unit's offsets are applied to a played note
    BEFORE the scale unit's correction snaps it.

    Both units keep their own authored sizes at every panel height -- neither stretches to fill --
    so the panel's leftover height is a known empty band beneath the pair rather than something one
    of them silently absorbs.

    It is invisible by palette, not by special-casing: its colour roles all point at the
    palette's transparent role, which means "do not draw". No painting code knows this panel is
    invisible.

    Do not add getFixedWidth()/getFixedHeight() overrides. The base class's default -- forwarding
    the config's values verbatim -- is correct, and an earlier version of this class overrode
    them to propagate its own scale step outward, which is exactly what made two scale factors
    compound into one far smaller one. Its row-claimed size must stay a plain authored constant:
    a JUCE transform applies to everything painted inside a component, so whatever downscale the
    parent applies to this panel already cascades to TuningComponent for free. That is why
    resized() can position its child in this panel's own logical, unscaled bounds and needs no
    starvation or step logic at all.
*/
class TuningPanelComponent  : public PanelComponent
{
public:
    /**
        Builds both units and adopts the panel's authored fixed size.

        All three references are forwarded to the children and must outlive this component. The
        fixed size is applied at construction, so the panel already claims its row width before any
        layout pass runs.

        @param key             Which PanelConfig this panel is drawn and sized from.
        @param registry        Forwarded to the tuning unit, whose five fields are host parameters.
        @param domainState     Forwarded to the scale unit, whose four values are domain state.
        @param watcher         Forwarded to the scale unit, which polls rather than listening.
    */
    TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry,
                         DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                         ModulationUiState* modulation = nullptr, int generator = 0);

    void resized() override;

    /**
        The Y, in this panel's own coordinates, below which it lays out nothing.

        Its two units are fixed-height and top-anchored, so whatever height is left below the pair
        stays empty -- a known band rather than slack one unit silently absorbs. This reports where
        that band starts, and it equals the panel's own height exactly when there is none, which is
        what the minimum window height produces.

        Exists because OvertoneComponent draws the generator's exit arrow up through that band and
        must not guess at it. A parent measuring the panel's children itself would be a second owner
        of a layout this panel already decided.

        Answers 0 before the panel has been laid out.
    */
    [[nodiscard]] int getContentBottom() const;

private:
    // Built in stacking order, which is also the order resized() places them in. A test reaching
    // them goes by type rather than by index, so this order is a readability choice rather than a
    // contract anything depends on.
    std::unique_ptr<MusicalScaleComponent> musicalScaleComponent;
    std::unique_ptr<TuningComponent> tuningComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningPanelComponent)
};
