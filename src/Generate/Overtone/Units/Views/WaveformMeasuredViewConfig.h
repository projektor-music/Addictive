/*
  ==============================================================================

    WaveformMeasuredViewConfig.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style and behaviour data for a WaveformMeasuredViewComponent: how its trace is stroked, how
    often it refreshes, how much hysteresis its trigger uses, and how long a window it opens on.

    Co-located with the component rather than living in Graphics/Configs/, for the same reason
    WaveformComputedViewConfig is: Graphics/Configs/Components holds configs for REUSABLE widgets,
    and this one configures a view only the overtone generator's waveform display builds.

    **It holds no panel key, no padding key and no fixed size**, because a view is not a panel --
    the host paints the background and outline, owns the padding band, and hands the view the
    content box those leave over as its bounds.

    **It carries behaviour as well as style, which the computed view's config does not**, and that
    is the honest split rather than an inconsistency: the computed view is driven by domain state
    and has nothing to tune, where this one has a refresh rate and a trigger to tune. Both are
    authored numbers with no other home -- a refresh rate is not a constant, since a future view may
    reasonably want a different one.

    **The hysteresis fraction lives here and not in WaveformTrigger, deliberately.** How much
    hysteresis a signal wants is a tuning decision about this view's content; the algorithm is a
    fact. Putting the number in Core/ would have made a view's judgement call look like arithmetic.

    **The window length here is only the one the view OPENS on.** The list of options a user picks
    between belongs to the host, which owns the menu -- and every one of them must stay at or under
    Constants::analysisMaxWindowMilliseconds, which is the ceiling the tap's ring was sized for.
    Exceeding it does not fail: it silently shortens the history the trigger can search.

    The trace key is this view's own rather than shared with the computed view's. Both resolve to
    the same accent role, and rule 7 shares a colour key only between owners co-located by design --
    two independently swappable views are not that.
*/
class WaveformMeasuredViewConfig
{
public:
    /**
        @param traceKey                 Key for the measured trace's line colour.
        @param traceThickness           Trace stroke width in pixels.
        @param refreshHz                How many times a second the view polls the tap and redraws.
        @param hysteresisFraction       How far below zero the signal must fall to re-arm the
                                        trigger, as a fraction of the searched history's peak.
        @param defaultWindowMilliseconds The time window the view opens on, before the user picks
                                        another. Must be at or under the analysis ceiling.
    */
    WaveformMeasuredViewConfig(ConfigKeys::StateColorType traceKey,
                               float traceThickness,
                               int refreshHz,
                               float hysteresisFraction,
                               double defaultWindowMilliseconds)
        : traceKey(traceKey), traceThickness(traceThickness), refreshHz(refreshHz),
          hysteresisFraction(hysteresisFraction), defaultWindowMilliseconds(defaultWindowMilliseconds)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTraceKey()           const { return traceKey; }
    [[nodiscard]] float                      getTraceThickness()     const { return traceThickness; }
    [[nodiscard]] int                        getRefreshHz()          const { return refreshHz; }
    [[nodiscard]] float                      getHysteresisFraction() const { return hysteresisFraction; }
    [[nodiscard]] double getDefaultWindowMilliseconds() const { return defaultWindowMilliseconds; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const WaveformMeasuredViewConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<WaveformMeasuredViewConfig>& describeFields()
    {
        static const FieldTable<WaveformMeasuredViewConfig> table {
            Fields::member("traceKey", &WaveformMeasuredViewConfig::traceKey),
            Fields::member("traceThickness", &WaveformMeasuredViewConfig::traceThickness, FieldBounds::nonNegative()),
            Fields::member("refreshHz", &WaveformMeasuredViewConfig::refreshHz),
            Fields::member("hysteresisFraction", &WaveformMeasuredViewConfig::hysteresisFraction),
            Fields::member("defaultWindowMilliseconds", &WaveformMeasuredViewConfig::defaultWindowMilliseconds),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType traceKey;
    float traceThickness;
    int refreshHz;
    float hysteresisFraction;
    double defaultWindowMilliseconds;
};
