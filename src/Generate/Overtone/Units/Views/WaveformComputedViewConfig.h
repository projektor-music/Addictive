/*
  ==============================================================================

    WaveformComputedViewConfig.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style data for a WaveformComputedViewComponent: how the reconstructed cycle's trace is stroked
    and how the randomization rectangle and the fixed phase line over it are drawn, and nothing else.

    Co-located with the component rather than living in Graphics/Configs/, for the same reason
    WaveformDisplayConfig is: Graphics/Configs/Components holds configs for REUSABLE widgets, and
    this one configures a view only the overtone generator's waveform display builds.

    **It holds no panel key, no padding key and no fixed size, and none of those is an omission.**
    The view is not a panel -- the host it lives inside paints the background and outline, owns the
    padding band, and hands the view the content box those leave over as its bounds. A copy of any
    of them here would be a second place the same appearance could be decided from, and the one
    that lost would lose silently.

    It carries no options-button or menu key either: the block's one control belongs to the host,
    which switches views rather than being switched by one.

    The trace key is this view's own rather than shared with the measured views the display will
    gain. All three resolve to the same accent role today, and rule 7 shares a colour key only
    between owners co-located by design -- three independent views are not that, so restyling one
    trace must not silently restyle the others.
*/
class WaveformComputedViewConfig
{
public:
    /**
        @param traceKey       Key for the reconstructed cycle's line colour.
        @param traceThickness Trace stroke width in pixels.
        @param bandOpacity    How strongly the randomization RECTANGLE is filled over the trace, as
                              a 0..1 alpha.
        @param phaseLineKey   Key for the colour of the fixed line marking where a cycle is
                              triggered from at zero randomization.
        @param phaseLineThickness That line's width in pixels.
    */
    WaveformComputedViewConfig(ConfigKeys::StateColorType traceKey,
                               float traceThickness,
                               float bandOpacity,
                               ConfigKeys::StateColorType phaseLineKey,
                               float phaseLineThickness)
        : traceKey(traceKey), traceThickness(traceThickness), bandOpacity(bandOpacity),
          phaseLineKey(phaseLineKey), phaseLineThickness(phaseLineThickness)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTraceKey()       const { return traceKey; }
    [[nodiscard]] float                      getTraceThickness() const { return traceThickness; }
    [[nodiscard]] float                      getBandOpacity()    const { return bandOpacity; }
    [[nodiscard]] ConfigKeys::StateColorType getPhaseLineKey()   const { return phaseLineKey; }
    [[nodiscard]] float                      getPhaseLineThickness() const { return phaseLineThickness; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const WaveformComputedViewConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<WaveformComputedViewConfig>& describeFields()
    {
        static const FieldTable<WaveformComputedViewConfig> table {
            Fields::member("traceKey", &WaveformComputedViewConfig::traceKey),
            Fields::member("traceThickness", &WaveformComputedViewConfig::traceThickness, FieldBounds::nonNegative()),
            Fields::member("bandOpacity", &WaveformComputedViewConfig::bandOpacity),
            Fields::member("phaseLineKey", &WaveformComputedViewConfig::phaseLineKey),
            Fields::member("phaseLineThickness", &WaveformComputedViewConfig::phaseLineThickness, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType traceKey;
    float traceThickness;
    float bandOpacity;
    ConfigKeys::StateColorType phaseLineKey;
    float phaseLineThickness;
};
