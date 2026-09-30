/*
  ==============================================================================

    CurveEditorConfig.h
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Style and interaction-tuning data for a CurveEditorComponent.

    Lives in Graphics/Configs/Components/ rather than beside a Unit, unlike AhdsrGraphConfig or
    HarmonicEditorConfig: it configures a reusable widget that several sections draw curves with,
    not one section's own control.

    Carries no fixed size. The editor lives in a floating window the user resizes, and being able to
    make it wider is the entire reason that window exists -- so there is deliberately nothing here
    for a getFixedWidth()/getFixedHeight() override to forward.

    Two of its numbers describe the same idea at different scales and are worth telling apart.
    `handleRadius` and `bendHandleRadius` are how large a handle is DRAWN; `grabRadius` is how far
    from one a press still counts. The third is deliberately larger than either, because a handle
    that can only be grabbed where it is visible is hard to hit.
*/
class CurveEditorConfig
{
public:
    /**
        @param backgroundKey     Key for the plotting area's fill colour.
        @param outlineKey        Key for the plotting area's border colour.
        @param gridKey           Key for the octave gridlines and the neutral-level line.
        @param curveKey          Key for the drawn curve and the translucent fill beneath it.
        @param handleKey         Key for the draggable control points.
        @param bendHandleKey     Key for the mid-segment bend handles.
        @param outlineWidth      Border stroke width in pixels.
        @param gridWidth         Gridline stroke width in pixels.
        @param curveThickness    Curve stroke width in pixels.
        @param curveFillOpacity  Opacity of the fill under the curve, 0..1.
        @param handleRadius      Control-point radius in pixels.
        @param bendHandleRadius  Bend-handle radius in pixels; smaller, since a bend handle is a
                                 secondary control sitting on the line itself.
        @param grabRadius        Distance from a handle's centre, in pixels, within which a press
                                 grabs it. Larger than either drawn radius on purpose.
        @param curveResolution   How many line segments the curve is sampled into across the whole
                                 width. A count rather than a pixel step, so the cost of a paint is
                                 the same however wide the window is dragged.
        @param snapGridKey       Key for the snap grid's lines, distinct from gridKey's reference
                                 lines.
        @param snapGridWidth     Snap-grid stroke width in pixels.
        @param snapGridOpacity   Opacity of the snap grid, 0..1.
        @param gridStripHeight   Pixel height reserved above the plotting area for the grid
                                 controls, 0 for none.
        @param divisionFieldKey  Style for the strip's two division fields. Read only when the
                                 editor was given a grid binding.
        @param snapToggleKey     Style for the strip's snap toggle, read under the same condition.
        @param marginKey         Key for the editor's margin, or std::nullopt for none.
        @param paddingKey        Key for the inset between the editor's border and its plotting
                                 area -- what stops a handle pinned to x = 0 being drawn half
                                 outside the component -- or std::nullopt for none.
        @param labelKey          Style shared by the three labels naming the strip's controls. Read
                                 under the same condition as the two keys above.
        @param labelHeight       Pixel height of the strip's descriptor band, taken off the top of
                                 the grid strip.
    */
    CurveEditorConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                      ConfigKeys::StateColorType gridKey, ConfigKeys::StateColorType curveKey,
                      ConfigKeys::StateColorType handleKey, ConfigKeys::StateColorType bendHandleKey,
                      float outlineWidth, float gridWidth, float curveThickness, float curveFillOpacity,
                      float handleRadius, float bendHandleRadius, float grabRadius, int curveResolution,
                      ConfigKeys::StateColorType snapGridKey, float snapGridWidth,
                      float snapGridOpacity, int gridStripHeight,
                      ConfigKeys::TextLabelDraggableType divisionFieldKey,
                      ConfigKeys::ButtonTextType snapToggleKey,
                      std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                      std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                      ConfigKeys::TextLabelStaticType labelKey = ConfigKeys::CurveEditorTextLabelStatic,
                      int labelHeight = 0)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), gridKey(gridKey), curveKey(curveKey),
          handleKey(handleKey), bendHandleKey(bendHandleKey), outlineWidth(outlineWidth),
          gridWidth(gridWidth), curveThickness(curveThickness), curveFillOpacity(curveFillOpacity),
          handleRadius(handleRadius), bendHandleRadius(bendHandleRadius), grabRadius(grabRadius),
          curveResolution(curveResolution), snapGridKey(snapGridKey), snapGridWidth(snapGridWidth),
          snapGridOpacity(snapGridOpacity), gridStripHeight(gridStripHeight),
          divisionFieldKey(divisionFieldKey), snapToggleKey(snapToggleKey), marginKey(marginKey),
          paddingKey(paddingKey), labelKey(labelKey), labelHeight(labelHeight)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getGridKey()       const { return gridKey; }
    [[nodiscard]] ConfigKeys::StateColorType getCurveKey()      const { return curveKey; }
    [[nodiscard]] ConfigKeys::StateColorType getHandleKey()     const { return handleKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBendHandleKey() const { return bendHandleKey; }
    [[nodiscard]] float getOutlineWidth()     const { return outlineWidth; }
    [[nodiscard]] float getGridWidth()        const { return gridWidth; }
    [[nodiscard]] float getCurveThickness()   const { return curveThickness; }
    [[nodiscard]] float getCurveFillOpacity() const { return curveFillOpacity; }
    [[nodiscard]] float getHandleRadius()     const { return handleRadius; }
    [[nodiscard]] float getBendHandleRadius() const { return bendHandleRadius; }
    [[nodiscard]] float getGrabRadius()       const { return grabRadius; }
    [[nodiscard]] int   getCurveResolution()  const { return curveResolution; }
    [[nodiscard]] ConfigKeys::StateColorType getSnapGridKey() const { return snapGridKey; }
    [[nodiscard]] float getSnapGridWidth()    const { return snapGridWidth; }
    [[nodiscard]] float getSnapGridOpacity()  const { return snapGridOpacity; }
    [[nodiscard]] int   getGridStripHeight()  const { return gridStripHeight; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getDivisionFieldKey() const { return divisionFieldKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType         getSnapToggleKey()    const { return snapToggleKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getLabelKey()         const { return labelKey; }
    [[nodiscard]] int                                getLabelHeight()      const { return labelHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked. Compares stored data, not
        rendered outcome -- two configs whose fields differ are unequal even where both resolve to
        the same appearance.
    */
    bool operator==(const CurveEditorConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<CurveEditorConfig>& describeFields()
    {
        static const FieldTable<CurveEditorConfig> table {
            Fields::member("backgroundKey", &CurveEditorConfig::backgroundKey),
            Fields::member("outlineKey", &CurveEditorConfig::outlineKey),
            Fields::member("gridKey", &CurveEditorConfig::gridKey),
            Fields::member("curveKey", &CurveEditorConfig::curveKey),
            Fields::member("handleKey", &CurveEditorConfig::handleKey),
            Fields::member("bendHandleKey", &CurveEditorConfig::bendHandleKey),
            Fields::member("outlineWidth", &CurveEditorConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("gridWidth", &CurveEditorConfig::gridWidth, FieldBounds::nonNegative()),
            Fields::member("curveThickness", &CurveEditorConfig::curveThickness, FieldBounds::nonNegative()),
            Fields::member("curveFillOpacity", &CurveEditorConfig::curveFillOpacity),
            Fields::member("handleRadius", &CurveEditorConfig::handleRadius, FieldBounds::nonNegative()),
            Fields::member("bendHandleRadius", &CurveEditorConfig::bendHandleRadius, FieldBounds::nonNegative()),
            Fields::member("grabRadius", &CurveEditorConfig::grabRadius, FieldBounds::nonNegative()),
            Fields::member("curveResolution", &CurveEditorConfig::curveResolution),
            Fields::member("snapGridKey", &CurveEditorConfig::snapGridKey),
            Fields::member("snapGridWidth", &CurveEditorConfig::snapGridWidth, FieldBounds::nonNegative()),
            Fields::member("snapGridOpacity", &CurveEditorConfig::snapGridOpacity),
            Fields::member("gridStripHeight", &CurveEditorConfig::gridStripHeight, FieldBounds::nonNegative()),
            Fields::member("divisionFieldKey", &CurveEditorConfig::divisionFieldKey),
            Fields::member("snapToggleKey", &CurveEditorConfig::snapToggleKey),
            Fields::member("marginKey", &CurveEditorConfig::marginKey),
            Fields::member("paddingKey", &CurveEditorConfig::paddingKey),
            Fields::member("labelKey", &CurveEditorConfig::labelKey),
            Fields::member("labelHeight", &CurveEditorConfig::labelHeight, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType gridKey;
    ConfigKeys::StateColorType curveKey;
    ConfigKeys::StateColorType handleKey;
    ConfigKeys::StateColorType bendHandleKey;
    float outlineWidth;
    float gridWidth;
    float curveThickness;
    float curveFillOpacity;
    float handleRadius;
    float bendHandleRadius;
    float grabRadius;
    int   curveResolution;
    ConfigKeys::StateColorType snapGridKey;
    float snapGridWidth;
    float snapGridOpacity;
    int   gridStripHeight;
    ConfigKeys::TextLabelDraggableType divisionFieldKey;
    ConfigKeys::ButtonTextType snapToggleKey;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    ConfigKeys::TextLabelStaticType labelKey;
    int labelHeight;
};
