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
/**
    A headerless, fixed-size panel wrapping TuningComponent in its top half, with the bottom
    half held empty for the future scale/key-lock component.

    It is a seam rather than a widget, and it exists so that a hand-written 50/50 split survives
    a layoutRow() call. Without the wrapper the two halves would be direct row members of the
    parent, and the row's own cross-axis rules -- not this class -- would decide their
    proportions. With it, the row sees one opaque, non-resizable member.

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
        Builds the wrapped TuningComponent and adopts the panel's authored fixed size.

        `registry` is forwarded to the child and must outlive this component. The fixed size is
        applied at construction, so the panel already claims its row width before any layout
        pass runs.
    */
    TuningPanelComponent(ConfigKeys::PanelType key, ParameterRegistry& registry);

    ~TuningPanelComponent() override;

    void resized() override;

private:
    std::unique_ptr<TuningComponent> tuningComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningPanelComponent)
};
