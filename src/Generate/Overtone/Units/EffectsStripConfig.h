/*
  ==============================================================================

    EffectsStripConfig.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Layout and style data for an EffectsStripComponent: the two gutter widths its slot arithmetic is
    derived from, the locked slot it builds, and the colours and dimensions of the flow path and the
    empty-slot placeholders it paints.

    Lives beside its component in Generate/Overtone/Units/, under the rule for a config whose
    component is specific to one generator -- the same reason HarmonicGlobalsConfig and
    HarmonicEditorConfig sit there.

    **The slot width is deliberately absent, and that is the central decision.** Only leftGutter and
    gutterWidth are authored; the component divides whatever is left six ways. Authoring a slot width
    instead would mean either a ragged right edge whenever the strip is not exactly the width the
    number assumed, or two owners for one number -- and the strip's whole job is to be the single
    owner of that arithmetic. It is also why the locked slot's own config declares no fixed size.

    There is no panel key and no background or outline: the strip draws no box of its own. It sits
    inside the generator's panel and holds six slots that each draw their own border, so a seventh
    border around them would be a box inside a box around boxes.

    The two path colours are what makes an empty slot read as one. A gutter carries the OUTPUT of the
    slot to its right, so it is drawn in pathInactiveKey when that slot is empty -- signal passing
    through untouched -- and in pathKey when something acts on it. The up-turn leaves the locked
    slot, which is never empty, so it is always drawn active.
*/
class EffectsStripConfig
{
public:
    /**
        @param lockedSlotKey        Key for the locked slot the strip builds as its leftmost member.
        @param leftGutter           Pixel width reserved at the left, before the first slot, for the
                                    flow's up-turn. Wider than a gutter between slots because it
                                    holds a corner rather than a straight run.
        @param gutterWidth          Pixel gap between two neighbouring slots. Five of them sit
                                    between the six slots, and each carries one arrowhead.
        @param pathThickness        Stroke width of the flow path, in pixels.
        @param pathCornerRadius     Pixel radius of the flow's up-turn. 0 gives a square corner.
        @param arrowLength          How far back from its tip an arrowhead's two strokes reach.
        @param arrowWidth           How far from the run's centre line those strokes spread.
        @param pathKey              Colour of a flow segment leaving a slot that acts on the signal.
        @param pathInactiveKey      Colour of a flow segment leaving an EMPTY slot.
        @param placeholderOutlineKey Colour of an empty slot's outline.
        @param placeholderIconKey   Colour of the plus drawn inside an empty slot.
        @param placeholderIconSize  Pixel width and height of that plus.
        @param paddingKey           Key for the strip's padding -- the band inside its own bounds
                                    that the slots and gutters are laid out within -- or nullopt.
    */
    EffectsStripConfig(ConfigKeys::HarmonicGlobalsType lockedSlotKey,
                       int leftGutter, int gutterWidth,
                       float pathThickness, int pathCornerRadius, int arrowLength, int arrowWidth,
                       ConfigKeys::StateColorType pathKey,
                       ConfigKeys::StateColorType pathInactiveKey,
                       ConfigKeys::StateColorType placeholderOutlineKey,
                       ConfigKeys::StateColorType placeholderIconKey,
                       int placeholderIconSize,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : lockedSlotKey(lockedSlotKey), leftGutter(leftGutter), gutterWidth(gutterWidth),
          pathThickness(pathThickness), pathCornerRadius(pathCornerRadius),
          arrowLength(arrowLength), arrowWidth(arrowWidth),
          pathKey(pathKey), pathInactiveKey(pathInactiveKey),
          placeholderOutlineKey(placeholderOutlineKey), placeholderIconKey(placeholderIconKey),
          placeholderIconSize(placeholderIconSize), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::HarmonicGlobalsType getLockedSlotKey() const { return lockedSlotKey; }
    [[nodiscard]] int   getLeftGutter()       const { return leftGutter; }
    [[nodiscard]] int   getGutterWidth()      const { return gutterWidth; }
    [[nodiscard]] float getPathThickness()    const { return pathThickness; }
    [[nodiscard]] int   getPathCornerRadius() const { return pathCornerRadius; }
    [[nodiscard]] int   getArrowLength()      const { return arrowLength; }
    [[nodiscard]] int   getArrowWidth()       const { return arrowWidth; }
    [[nodiscard]] ConfigKeys::StateColorType getPathKey()               const { return pathKey; }
    [[nodiscard]] ConfigKeys::StateColorType getPathInactiveKey()       const { return pathInactiveKey; }
    [[nodiscard]] ConfigKeys::StateColorType getPlaceholderOutlineKey() const { return placeholderOutlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getPlaceholderIconKey()    const { return placeholderIconKey; }
    [[nodiscard]] int getPlaceholderIconSize() const { return placeholderIconSize; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const EffectsStripConfig&) const = default;

private:
    ConfigKeys::HarmonicGlobalsType lockedSlotKey;
    int leftGutter;
    int gutterWidth;
    float pathThickness;
    int pathCornerRadius;
    int arrowLength;
    int arrowWidth;
    ConfigKeys::StateColorType pathKey;
    ConfigKeys::StateColorType pathInactiveKey;
    ConfigKeys::StateColorType placeholderOutlineKey;
    ConfigKeys::StateColorType placeholderIconKey;
    int placeholderIconSize;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
