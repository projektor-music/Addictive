/*
  ==============================================================================

    SpectrumMeasuredViewConfig.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

#include "Core/Managers/FontManager.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style and behaviour data for a SpectrumMeasuredViewComponent: how its trace and grid are drawn,
    what its axes span, and how its smoothing behaves.

    Co-located with the component, like every other view config: Graphics/Configs/Components holds
    configs for REUSABLE widgets, and this one configures a view only the overtone generator's
    waveform display builds.

    **The two smoothing time constants are here from the start, deliberately.** The developer's
    stated intent is to decide later, once there is something to play with, whether they become
    menu-selectable options -- *"maybe multiple smoothing options in the menu, we will decide that
    later once I have a design to play with."* Authoring them on the config now means promoting them
    is a config change rather than a refactor.

    **They are milliseconds, not per-frame fractions.** A fraction that looks right at 30 Hz is
    twice as fast at 60, so a refresh-rate change would silently alter the feel. The analyser
    converts them against the frame interval.

    **The frequency range is authored and FIXED, and that is the view's whole argument.** 20 Hz to
    22.5 kHz is a standard full-range axis, chosen so the spectrum can be read against another scope
    later in the signal chain -- comparability is what makes this a measurement instrument rather
    than a picture of the generator's data. **An axis that changed width with the host's sample rate
    would not be comparable**, so below a 45 kHz rate the top of the axis is simply unreachable and
    reads empty. That is stated rather than hidden, because it otherwise looks like a bug.

    **It carries no scale-mode field**, because the view has no scale modes: its vertical axis is dB
    against a fixed floor, which is what a spectrum analyser shows. It carries no time-base field
    either -- the window is the transform's own length.

    The trace and grid keys are this view's own rather than shared with the waveform views'. Rule 7
    shares a colour key only between owners co-located by design, and three views the user switches
    between are not that.
*/
class SpectrumMeasuredViewConfig
{
public:
    /**
        @param traceKey            Key for the spectrum curve's line colour.
        @param traceThickness      Trace stroke width in pixels.
        @param gridKey             Key for the frequency and decibel gridlines' colour.
        @param gridThickness       Gridline stroke width in pixels.
        @param axisTextKey         Key for the frequency labels' text colour.
        @param axisFont            Font alias the frequency labels are drawn in.
        @param axisTextHeight      Frequency label text height, in pixels.
        @param refreshHz           How many times a second the view polls the tap and redraws.
        @param attackMilliseconds  Smoothing time constant used when a bin rises.
        @param decayMilliseconds   Smoothing time constant used when a bin falls.
        @param floorDb             The bottom of the vertical axis, in dB. Negative.
        @param minFrequencyHz      The left edge of the frequency axis.
        @param maxFrequencyHz      The right edge. Fixed regardless of sample rate, by design.
        @param decibelGridInterval Spacing between horizontal gridlines, in dB.
    */
    SpectrumMeasuredViewConfig(ConfigKeys::StateColorType traceKey,
                               float traceThickness,
                               ConfigKeys::StateColorType gridKey,
                               float gridThickness,
                               ConfigKeys::StateColorType axisTextKey,
                               FontManager::Type axisFont,
                               int axisTextHeight,
                               int refreshHz,
                               double attackMilliseconds,
                               double decayMilliseconds,
                               float floorDb,
                               double minFrequencyHz,
                               double maxFrequencyHz,
                               float decibelGridInterval)
        : traceKey(traceKey), traceThickness(traceThickness),
          gridKey(gridKey), gridThickness(gridThickness),
          axisTextKey(axisTextKey), axisFont(axisFont), axisTextHeight(axisTextHeight),
          refreshHz(refreshHz),
          attackMilliseconds(attackMilliseconds), decayMilliseconds(decayMilliseconds),
          floorDb(floorDb), minFrequencyHz(minFrequencyHz), maxFrequencyHz(maxFrequencyHz),
          decibelGridInterval(decibelGridInterval)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getTraceKey()       const { return traceKey; }
    [[nodiscard]] float                      getTraceThickness() const { return traceThickness; }
    [[nodiscard]] ConfigKeys::StateColorType getGridKey()        const { return gridKey; }
    [[nodiscard]] float                      getGridThickness()  const { return gridThickness; }
    [[nodiscard]] ConfigKeys::StateColorType getAxisTextKey()    const { return axisTextKey; }
    [[nodiscard]] FontManager::Type          getAxisFont()       const { return axisFont; }
    [[nodiscard]] int                        getAxisTextHeight() const { return axisTextHeight; }
    [[nodiscard]] int                        getRefreshHz()      const { return refreshHz; }
    [[nodiscard]] double getAttackMilliseconds()  const { return attackMilliseconds; }
    [[nodiscard]] double getDecayMilliseconds()   const { return decayMilliseconds; }
    [[nodiscard]] float  getFloorDb()             const { return floorDb; }
    [[nodiscard]] double getMinFrequencyHz()      const { return minFrequencyHz; }
    [[nodiscard]] double getMaxFrequencyHz()      const { return maxFrequencyHz; }
    [[nodiscard]] float  getDecibelGridInterval() const { return decibelGridInterval; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const SpectrumMeasuredViewConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<SpectrumMeasuredViewConfig>& describeFields()
    {
        static const FieldTable<SpectrumMeasuredViewConfig> table {
            Fields::member("traceKey", &SpectrumMeasuredViewConfig::traceKey),
            Fields::member("traceThickness", &SpectrumMeasuredViewConfig::traceThickness, FieldBounds::nonNegative()),
            Fields::member("gridKey", &SpectrumMeasuredViewConfig::gridKey),
            Fields::member("gridThickness", &SpectrumMeasuredViewConfig::gridThickness, FieldBounds::nonNegative()),
            Fields::member("axisTextKey", &SpectrumMeasuredViewConfig::axisTextKey),
            Fields::member("axisFont", &SpectrumMeasuredViewConfig::axisFont),
            Fields::member("axisTextHeight", &SpectrumMeasuredViewConfig::axisTextHeight, FieldBounds::nonNegative()),
            Fields::member("refreshHz", &SpectrumMeasuredViewConfig::refreshHz),
            Fields::member("attackMilliseconds", &SpectrumMeasuredViewConfig::attackMilliseconds),
            Fields::member("decayMilliseconds", &SpectrumMeasuredViewConfig::decayMilliseconds),
            Fields::member("floorDb", &SpectrumMeasuredViewConfig::floorDb),
            Fields::member("minFrequencyHz", &SpectrumMeasuredViewConfig::minFrequencyHz),
            Fields::member("maxFrequencyHz", &SpectrumMeasuredViewConfig::maxFrequencyHz),
            Fields::member("decibelGridInterval", &SpectrumMeasuredViewConfig::decibelGridInterval),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType traceKey;
    float traceThickness;
    ConfigKeys::StateColorType gridKey;
    float gridThickness;
    ConfigKeys::StateColorType axisTextKey;
    FontManager::Type axisFont;
    int axisTextHeight;
    int refreshHz;
    double attackMilliseconds;
    double decayMilliseconds;
    float floorDb;
    double minFrequencyHz;
    double maxFrequencyHz;
    float decibelGridInterval;
};
