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
    layoutRow() call as one opaque, non-resizable row member -- without this wrapper, the two
    halves would become siblings in OvertoneComponent's own row and its layout rules, not this
    class's hand-written split, would decide their proportions.

    getFixedWidth()/getFixedHeight() are NOT overridden here (unlike an earlier version of this
    class) -- PanelComponent's own default (forwarding config.getFixedWidth()/getFixedHeight()
    verbatim) is exactly right. This panel's row-claimed size is a plain authored constant;
    whatever global downscale step OvertoneComponent's own layoutRow() call applies to it as a
    whole (see BaseComponent::layoutRow()) automatically scales this panel's entire rendered
    subtree, TuningComponent included, since a component's transform applies to everything painted
    inside it. resized() below positions TuningComponent using this panel's own *logical*
    (unscaled) bounds -- the same coordinate space layoutRow() always hands a fixed child -- so no
    starvation/step logic is needed here at all.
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
