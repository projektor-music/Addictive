/*
  ==============================================================================

    AhdsrGraphConfig.h
    Created: 23 Aug 2026 2:18:44pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style and interaction-tuning data for an AhdsrGraphComponent.

    Co-located with its component rather than living in Graphics/Configs/Components/, the same way
    HarmonicEditorConfig sits beside HarmonicEditor: both configure a section-specific Unit rather
    than a reusable widget, so they belong with the section that owns them.

    Carries no fixed size. The graph flexes on both axes by design, so there is deliberately
    nothing here for a getFixedWidth()/getFixedHeight() override to forward.

    Two of its numbers describe the horizontal axis and are worth telling apart, because they are
    in different units. `sustainPlateauWidth` is how wide the sustain segment is drawn, in pixels;
    sustain has no duration, so this is not a time at all and is excluded from the time axis.
    `defaultVisibleMs` is how much time the axis spans before the user zooms, in milliseconds --
    the graph has one axis model, an authored zoom, and this is where it starts.
*/
class AhdsrGraphConfig
{
public:
    /**
        @param backgroundKey       Key for the plotting area's fill colour.
        @param outlineKey          Key for the border and the sustain-plateau divider lines.
        @param curveKey            Key for the envelope line and the translucent fill beneath it.
        @param handleKey           Key for the four stage-boundary node handles.
        @param tensionHandleKey    Key for the three mid-segment curve-bend handles.
        @param fitButtonKey        Key for the fit-to-envelope action button.
        @param outlineWidth        Border stroke width in pixels.
        @param curveThickness      Envelope-line stroke width in pixels.
        @param curveFillOpacity    Opacity of the fill under the curve, 0..1.
        @param handleRadius        Node-handle radius in pixels.
        @param tensionHandleRadius Tension-handle radius in pixels; smaller, since a tension handle
                                   is a secondary control sitting on the line itself.
        @param grabRadius          Distance from a handle's centre, in pixels, within which a press
                                   grabs it. Larger than either drawn radius on purpose -- a handle
                                   that is only grabbable where it is visible is hard to hit.
        @param minTensionStageWidth The narrowest drawn stage, in pixels, whose tension handle is shown.
        @param sustainPlateauWidth Fixed pixel width of the sustain segment. NOT a duration: sustain
                                   has none, so this width is excluded from the time axis entirely.
        @param defaultVisibleMs    Time span the axis covers before the user zooms, in milliseconds.
                                   A span rather than a millisecond-per-pixel on purpose: the latter
                                   depends on the widget's width, so it would silently change meaning
                                   when the card is resized.
        @param zoomStepRatio       Multiplier applied to the visible span per wheel notch; Ctrl moves
                                   it toward 1 for finer steps.
        @param panStepFraction     How far Shift+wheel scrolls per notch, as a fraction of the
                                   visible span. A fraction rather than a millisecond count so a
                                   notch moves the same *visible distance* at every zoom level;
                                   Ctrl divides it for finer steps.
        @param minEnvelopeWidthFraction How much of the time axis the envelope must still occupy at
                                   the furthest zoom out, as a fraction, which is what bounds the
                                   wheel.
        @param fitButtonSize       Side length of the square fit-action button, in pixels.
        @param marginKey           Key for the graph's margin, or std::nullopt for none.
        @param paddingKey          Key for the graph's padding -- the inset between its border and
                                   its plotting area -- or std::nullopt for none.
    */
    AhdsrGraphConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                     ConfigKeys::StateColorType curveKey, ConfigKeys::StateColorType handleKey,
                     ConfigKeys::StateColorType tensionHandleKey, ConfigKeys::ButtonIconType fitButtonKey,
                     float outlineWidth, float curveThickness, float curveFillOpacity,
                     float handleRadius, float tensionHandleRadius, float grabRadius, float minTensionStageWidth,
                     int sustainPlateauWidth, float defaultVisibleMs, float zoomStepRatio,
                     float panStepFraction, float minEnvelopeWidthFraction, int fitButtonSize,
                     std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                     std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), curveKey(curveKey),
          handleKey(handleKey), tensionHandleKey(tensionHandleKey), fitButtonKey(fitButtonKey),
          outlineWidth(outlineWidth), curveThickness(curveThickness), curveFillOpacity(curveFillOpacity),
          handleRadius(handleRadius), tensionHandleRadius(tensionHandleRadius), grabRadius(grabRadius),
          minTensionStageWidth(minTensionStageWidth),
          sustainPlateauWidth(sustainPlateauWidth), defaultVisibleMs(defaultVisibleMs),
          zoomStepRatio(zoomStepRatio), panStepFraction(panStepFraction),
          minEnvelopeWidthFraction(minEnvelopeWidthFraction), fitButtonSize(fitButtonSize),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()    const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()       const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCurveKey()         const { return curveKey; }
    [[nodiscard]] ConfigKeys::StateColorType getHandleKey()        const { return handleKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTensionHandleKey() const { return tensionHandleKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType getFitButtonKey()     const { return fitButtonKey; }
    [[nodiscard]] float getOutlineWidth()        const { return outlineWidth; }
    [[nodiscard]] float getCurveThickness()      const { return curveThickness; }
    [[nodiscard]] float getCurveFillOpacity()    const { return curveFillOpacity; }
    [[nodiscard]] float getHandleRadius()        const { return handleRadius; }
    [[nodiscard]] float getTensionHandleRadius() const { return tensionHandleRadius; }
    [[nodiscard]] float getGrabRadius()          const { return grabRadius; }
    [[nodiscard]] float getMinTensionStageWidth() const { return minTensionStageWidth; }
    [[nodiscard]] int   getSustainPlateauWidth() const { return sustainPlateauWidth; }
    [[nodiscard]] float getDefaultVisibleMs()    const { return defaultVisibleMs; }
    [[nodiscard]] float getZoomStepRatio()       const { return zoomStepRatio; }
    [[nodiscard]] float getPanStepFraction()     const { return panStepFraction; }
    [[nodiscard]] float getMinEnvelopeWidthFraction() const { return minEnvelopeWidthFraction; }
    [[nodiscard]] int   getFitButtonSize()       const { return fitButtonSize; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const AhdsrGraphConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<AhdsrGraphConfig>& describeFields()
    {
        static const FieldTable<AhdsrGraphConfig> table {
            Fields::member("backgroundKey", &AhdsrGraphConfig::backgroundKey),
            Fields::member("outlineKey", &AhdsrGraphConfig::outlineKey),
            Fields::member("curveKey", &AhdsrGraphConfig::curveKey),
            Fields::member("handleKey", &AhdsrGraphConfig::handleKey),
            Fields::member("tensionHandleKey", &AhdsrGraphConfig::tensionHandleKey),
            Fields::member("fitButtonKey", &AhdsrGraphConfig::fitButtonKey),
            Fields::member("outlineWidth", &AhdsrGraphConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("curveThickness", &AhdsrGraphConfig::curveThickness, FieldBounds::nonNegative()),
            Fields::member("curveFillOpacity", &AhdsrGraphConfig::curveFillOpacity),
            Fields::member("handleRadius", &AhdsrGraphConfig::handleRadius, FieldBounds::nonNegative()),
            Fields::member("tensionHandleRadius", &AhdsrGraphConfig::tensionHandleRadius, FieldBounds::nonNegative()),
            Fields::member("grabRadius", &AhdsrGraphConfig::grabRadius, FieldBounds::nonNegative()),
            Fields::member("minTensionStageWidth", &AhdsrGraphConfig::minTensionStageWidth, FieldBounds::nonNegative()),
            Fields::member("sustainPlateauWidth", &AhdsrGraphConfig::sustainPlateauWidth, FieldBounds::nonNegative()),
            Fields::member("defaultVisibleMs", &AhdsrGraphConfig::defaultVisibleMs),
            Fields::member("zoomStepRatio", &AhdsrGraphConfig::zoomStepRatio),
            Fields::member("panStepFraction", &AhdsrGraphConfig::panStepFraction),
            Fields::member("minEnvelopeWidthFraction", &AhdsrGraphConfig::minEnvelopeWidthFraction, FieldBounds::nonNegative()),
            Fields::member("fitButtonSize", &AhdsrGraphConfig::fitButtonSize, FieldBounds::nonNegative()),
            Fields::member("marginKey", &AhdsrGraphConfig::marginKey),
            Fields::member("paddingKey", &AhdsrGraphConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType curveKey;
    ConfigKeys::StateColorType handleKey;
    ConfigKeys::StateColorType tensionHandleKey;
    ConfigKeys::ButtonIconType fitButtonKey;
    float outlineWidth;
    float curveThickness;
    float curveFillOpacity;
    float handleRadius;
    float tensionHandleRadius;
    float grabRadius;
    float minTensionStageWidth;
    int   sustainPlateauWidth;
    float defaultVisibleMs;
    float zoomStepRatio;
    float panStepFraction;
    float minEnvelopeWidthFraction;
    int   fitButtonSize;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
