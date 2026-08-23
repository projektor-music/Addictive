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

//==============================================================================

/**
    Style and interaction-tuning data for an AhdsrGraphComponent.

    Co-located with its component rather than living in Graphics/Configs/Components/, the same way
    HarmonicEditorConfig sits beside HarmonicEditor: both configure a section-specific Unit rather
    than a reusable widget, so they belong with the section that owns them.

    Carries no fixed size. The graph flexes on both axes by design, so there is deliberately
    nothing here for a getFixedWidth()/getFixedHeight() override to forward.

    Two of its numbers are pixel quantities that exist for reachability rather than for looks, and
    are worth telling apart. `sustainPlateauWidth` is how wide the sustain segment is drawn; sustain
    has no duration, so this is not a time at all and is excluded from the time axis.
    `minStageWidth` is the floor a stage's width is given in fit mode, so a zero-length stage still
    has something to grab.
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
        @param toggleButtonKey     Key for the absolute/fit view-mode toggle button.
        @param outlineWidth        Border stroke width in pixels.
        @param curveThickness      Envelope-line stroke width in pixels.
        @param curveFillOpacity    Opacity of the fill under the curve, 0..1.
        @param handleRadius        Node-handle radius in pixels.
        @param tensionHandleRadius Tension-handle radius in pixels; smaller, since a tension handle
                                   is a secondary control sitting on the line itself.
        @param grabRadius          Distance from a handle's centre, in pixels, within which a press
                                   grabs it. Larger than either drawn radius on purpose -- a handle
                                   that is only grabbable where it is visible is hard to hit.
        @param sustainPlateauWidth Fixed pixel width of the sustain segment. NOT a duration: sustain
                                   has none, so this width is excluded from the time axis entirely.
        @param minStageWidth       Floor on a stage's drawn width in fit mode, so a zero-length
                                   stage stays reachable. Ignored in absolute mode, where a short
                                   stage being narrow is the honesty the mode exists for.
        @param zoomStepRatio       Multiplier applied to the absolute-mode scale per wheel notch;
                                   Ctrl moves it toward 1 for finer steps.
        @param toggleButtonSize    Side length of the square view-mode toggle, in pixels.
        @param marginKey           Key for the graph's margin, or std::nullopt for none.
        @param paddingKey          Key for the graph's padding -- the inset between its border and
                                   its plotting area, which is what stops an edge handle being
                                   drawn half outside the component -- or std::nullopt for none.
    */
    AhdsrGraphConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                     ConfigKeys::StateColorType curveKey, ConfigKeys::StateColorType handleKey,
                     ConfigKeys::StateColorType tensionHandleKey, ConfigKeys::ButtonIconType toggleButtonKey,
                     float outlineWidth, float curveThickness, float curveFillOpacity,
                     float handleRadius, float tensionHandleRadius, float grabRadius,
                     int sustainPlateauWidth, int minStageWidth, float zoomStepRatio, int toggleButtonSize,
                     std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                     std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), curveKey(curveKey),
          handleKey(handleKey), tensionHandleKey(tensionHandleKey), toggleButtonKey(toggleButtonKey),
          outlineWidth(outlineWidth), curveThickness(curveThickness), curveFillOpacity(curveFillOpacity),
          handleRadius(handleRadius), tensionHandleRadius(tensionHandleRadius), grabRadius(grabRadius),
          sustainPlateauWidth(sustainPlateauWidth), minStageWidth(minStageWidth),
          zoomStepRatio(zoomStepRatio), toggleButtonSize(toggleButtonSize),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()    const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()       const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCurveKey()         const { return curveKey; }
    [[nodiscard]] ConfigKeys::StateColorType getHandleKey()        const { return handleKey; }
    [[nodiscard]] ConfigKeys::StateColorType getTensionHandleKey() const { return tensionHandleKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType getToggleButtonKey()  const { return toggleButtonKey; }
    [[nodiscard]] float getOutlineWidth()        const { return outlineWidth; }
    [[nodiscard]] float getCurveThickness()      const { return curveThickness; }
    [[nodiscard]] float getCurveFillOpacity()    const { return curveFillOpacity; }
    [[nodiscard]] float getHandleRadius()        const { return handleRadius; }
    [[nodiscard]] float getTensionHandleRadius() const { return tensionHandleRadius; }
    [[nodiscard]] float getGrabRadius()          const { return grabRadius; }
    [[nodiscard]] int   getSustainPlateauWidth() const { return sustainPlateauWidth; }
    [[nodiscard]] int   getMinStageWidth()       const { return minStageWidth; }
    [[nodiscard]] float getZoomStepRatio()       const { return zoomStepRatio; }
    [[nodiscard]] int   getToggleButtonSize()    const { return toggleButtonSize; }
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

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType curveKey;
    ConfigKeys::StateColorType handleKey;
    ConfigKeys::StateColorType tensionHandleKey;
    ConfigKeys::ButtonIconType toggleButtonKey;
    float outlineWidth;
    float curveThickness;
    float curveFillOpacity;
    float handleRadius;
    float tensionHandleRadius;
    float grabRadius;
    int   sustainPlateauWidth;
    int   minStageWidth;
    float zoomStepRatio;
    int   toggleButtonSize;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
