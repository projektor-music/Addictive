/*
  ==============================================================================

    WaveformDisplayConfig.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Style data for a WaveformDisplayComponent: the panel it is drawn as, and how its trace is
    stroked.

    Co-located with the component rather than living in Graphics/Configs/, and that placement is the
    rule rather than a convenience: Graphics/Configs/Components holds configs for REUSABLE widgets,
    and this one configures a section-specific Unit that only the overtone generator builds. It
    follows OutputSectionConfig, HarmonicEditorConfig and OvertoneConfig, which sit beside their own
    components for the same reason.

    Holds the panel key as a CHILD KEY, the way OutputSectionConfig does, so the component takes one
    key rather than two: WaveformDisplayComponent derives PanelComponent and passes getPanelKey()
    straight up to its base.

    **The background, the outline and the padding are all reached through that panel key rather than
    restated here, and the omission is deliberate.** PanelComponent already resolves all three from
    the PanelConfig and paints the first two itself, so a second copy on this config would be a
    second place the same appearance could be decided from -- and the one that lost would lose
    silently, since nothing would read it. Only the trace, which PanelComponent knows nothing about,
    is described here.

    No fixed-size fields, for the same reason: the block flexes on both axes, that comes from the
    PanelConfig panelKey resolves, and PanelComponent already forwards it.
*/
class WaveformDisplayConfig
{
public:
    /**
        @param panelKey       Key for the PanelConfig this component is drawn as, passed up to
                              PanelComponent. Its background, outline, padding and per-axis
                              flexibility are all this block's, reached through here.
        @param traceKey       Key for the reconstructed cycle's line colour.
        @param traceThickness Trace stroke width in pixels.
    */
    WaveformDisplayConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::StateColorType traceKey,
                          float traceThickness)
        : panelKey(panelKey), traceKey(traceKey), traceThickness(traceThickness)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType      getPanelKey()       const { return panelKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTraceKey()       const { return traceKey; }
    [[nodiscard]] float                      getTraceThickness() const { return traceThickness; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const WaveformDisplayConfig&) const = default;

private:
    ConfigKeys::PanelType      panelKey;
    ConfigKeys::StateColorType traceKey;
    float traceThickness;
};
