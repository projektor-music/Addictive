/*
  ==============================================================================

    HarmonicEditorConfig.h
    Created: 26 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Interaction-tuning data for a HarmonicEditor: the zoom slider's range and default, the slope
    slider's step and default, the tolerance of the midpoint snap, and the truncation scrim's
    colour and strength.

    The scrim is the one colour here, and the exception is narrow: every widget the editor builds
    resolves its own key directly, but the wash is painted by the editor itself rather than by any
    child. It carries no fixed size: HarmonicEditor flexes on both axes by design, so there is
    deliberately nothing here for a getFixedWidth()/getFixedHeight() override to forward.

    Three values the editor uses are deliberately *not* fields here. Each is fixed by the slope
    transform or by the code consuming it rather than being an authored choice, so exposing it
    would offer an edit that cannot be honoured:

    - Slope's 0..1 domain. calculateSlopedSliderValue() interpolates on a slopeAmount defined as
      0..1, and the midpoint snap fires only at slope exactly 1.0. A different maximum would put
      the transform outside its own domain and silently disable the snap.
    - Zoom's step of 1. A zoom value *is* a harmonic column width in whole pixels, which the editor
      stores in an int, so a fractional step could not survive the cast.
    - The snap target of 0.5. At slope 1.0 the sliders display values relative to the standard
      series, so the midpoint is the one position meaning "no deviation from it"; any other target
      would snap to a position that means nothing. Only the tolerance around it is authored, and
      that is snapAmount below.
*/
class HarmonicEditorConfig
{
public:
    /**
        @param zoomMin      Narrowest harmonic column width the zoom slider allows, in pixels.
        @param zoomMax      Widest harmonic column width the zoom slider allows, in pixels.
        @param zoomDefault  Starting column width, and the zoom slider's double-click reset target.
        @param slopeStep    Slope slider resolution across its fixed 0..1 domain.
        @param slopeDefault Starting slope, and the slope slider's double-click reset target.
        @param snapAmount   Distance from 0.5, in slider display units, within which a volume snaps
                            to it. Applies only at slope exactly 1.0; holding Ctrl suspends it.
        @param scrimKey     Palette role the truncation wash is drawn in.
        @param scrimOpacity How opaque that wash is, 0..1.
    */
    HarmonicEditorConfig(int zoomMin, int zoomMax, int zoomDefault,
                         double slopeStep, double slopeDefault, float snapAmount,
                         ConfigKeys::StateColorType scrimKey, float scrimOpacity)
        : zoomMin(zoomMin), zoomMax(zoomMax), zoomDefault(zoomDefault),
          slopeStep(slopeStep), slopeDefault(slopeDefault), snapAmount(snapAmount),
          scrimKey(scrimKey), scrimOpacity(scrimOpacity)
    {
    }

    [[nodiscard]] int    getZoomMin()      const { return zoomMin; }
    [[nodiscard]] int    getZoomMax()      const { return zoomMax; }
    [[nodiscard]] int    getZoomDefault()  const { return zoomDefault; }
    [[nodiscard]] double getSlopeStep()    const { return slopeStep; }
    [[nodiscard]] double getSlopeDefault() const { return slopeDefault; }
    [[nodiscard]] float  getSnapAmount()   const { return snapAmount; }

    /** Palette role the truncation wash is drawn in. */
    [[nodiscard]] ConfigKeys::StateColorType getScrimKey() const { return scrimKey; }

    /**
        How opaque the wash is, 0..1.

        Separate from the colour so the strength is retunable without a palette edit -- the scrim
        has to read as "not sounding" while leaving the bars underneath legible enough to drag, and
        that balance is a feel judgment made by looking at it.
    */
    [[nodiscard]] float getScrimOpacity() const { return scrimOpacity; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const HarmonicEditorConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<HarmonicEditorConfig>& describeFields()
    {
        static const FieldTable<HarmonicEditorConfig> table {
            Fields::member("zoomMin", &HarmonicEditorConfig::zoomMin),
            Fields::member("zoomMax", &HarmonicEditorConfig::zoomMax),
            Fields::member("zoomDefault", &HarmonicEditorConfig::zoomDefault),
            Fields::member("slopeStep", &HarmonicEditorConfig::slopeStep),
            Fields::member("slopeDefault", &HarmonicEditorConfig::slopeDefault),
            Fields::member("snapAmount", &HarmonicEditorConfig::snapAmount),
            Fields::member("scrimKey", &HarmonicEditorConfig::scrimKey),
            Fields::member("scrimOpacity", &HarmonicEditorConfig::scrimOpacity),
        };

        return table;
    }

private:
    int    zoomMin;
    int    zoomMax;
    int    zoomDefault;
    double slopeStep;
    double slopeDefault;
    float  snapAmount;
    ConfigKeys::StateColorType scrimKey;
    float  scrimOpacity;
};
