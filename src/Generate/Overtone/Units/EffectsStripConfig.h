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
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Layout and style data for an EffectsStripComponent: the gutter width its slot arithmetic is
    derived from, the locked slot it builds, and the colours and dimensions of the flow path and the
    two kinds of slot it builds.

    Lives beside its component in Generate/Overtone/Units/, under the rule for a config whose
    component is specific to one generator -- the same reason HarmonicGlobalsConfig and
    HarmonicEditorConfig sit there.

    **The INSERT slot width is deliberately absent, and that is the central decision.** Only
    gutterWidth is authored; the component gives the locked slot its own fixed width and divides
    whatever is left five ways. Authoring an insert slot width instead would mean either a ragged
    right edge whenever the strip is not exactly the width the number assumed, or two owners for one
    number -- and the strip's whole job is to be the single owner of that arithmetic.

    **The locked slot's width is the exception, and it is not authored here either.** It comes from
    that slot's own panel config, because the number's real job is to line the slot up with the
    tuning column directly above it -- so it belongs to the slot, and the strip reads it back through
    getFixedWidth(). A copy here would be a second owner of a number whose whole point is agreement.

    There is no leftGutter. One existed until 2026-09-06, reserving space at the left for the flow's
    up-turn; the arrow moved out of the strip entirely, and a field reserving space for something
    that is no longer drawn here is worse than no field, because the next reader will preserve it.

    There is no panel key and no background or outline: the strip draws no box of its own. It sits
    inside the generator's panel and holds six slots that each draw their own border, so a seventh
    border around them would be a box inside a box around boxes.

    The two path colours are what makes an empty slot read as one. A gutter carries the OUTPUT of the
    slot to its right, so it is drawn in pathInactiveKey when that slot is empty -- signal passing
    through untouched -- and in pathKey when something acts on it. Two colours is the whole reason
    the flow lives here: it expresses occupancy. The generator's exit arrow expresses nothing, which
    is why it is drawn by OvertoneComponent instead.
*/
class EffectsStripConfig
{
public:
    /**
        @param lockedSlotKey        Key for the locked slot the strip builds as its leftmost member.
        @param insertSlotKey        Key SHARED by all five insert slots. One key, because the five
                                    differ only in which block each shows, which is content.
        @param gutterWidth          Pixel gap between two neighbouring slots. Five of them sit
                                    between the six slots, and each carries one arrowhead.
        @param pathThickness        Stroke width of the flow path, in pixels.
        @param pathCornerRadius     Pixel radius of a corner in the flow. Unused since the up-turn
                                    left the strip, and kept because the flow is expected to grow
                                    corners again once a slot can branch.
        @param arrowLength          How far back from its tip an arrowhead's two strokes reach.
        @param arrowWidth           How far from the run's centre line those strokes spread.
        @param pathKey              Colour of a flow segment leaving a slot that acts on the signal.
        @param pathInactiveKey      Colour of a flow segment leaving an EMPTY slot.
        @param paddingKey           Key for the strip's padding -- the band inside its own bounds
                                    that the slots and gutters are laid out within -- or nullopt.
    */
    EffectsStripConfig(ConfigKeys::HarmonicGlobalsType lockedSlotKey,
                       ConfigKeys::InsertSlotType insertSlotKey,
                       int gutterWidth,
                       float pathThickness, int pathCornerRadius, int arrowLength, int arrowWidth,
                       ConfigKeys::StateColorType pathKey,
                       ConfigKeys::StateColorType pathInactiveKey,
                       std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : lockedSlotKey(lockedSlotKey), insertSlotKey(insertSlotKey),
          gutterWidth(gutterWidth),
          pathThickness(pathThickness), pathCornerRadius(pathCornerRadius),
          arrowLength(arrowLength), arrowWidth(arrowWidth),
          pathKey(pathKey), pathInactiveKey(pathInactiveKey),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::HarmonicGlobalsType getLockedSlotKey() const { return lockedSlotKey; }
    [[nodiscard]] ConfigKeys::InsertSlotType      getInsertSlotKey() const { return insertSlotKey; }
    [[nodiscard]] int   getGutterWidth()      const { return gutterWidth; }
    [[nodiscard]] float getPathThickness()    const { return pathThickness; }
    [[nodiscard]] int   getPathCornerRadius() const { return pathCornerRadius; }
    [[nodiscard]] int   getArrowLength()      const { return arrowLength; }
    [[nodiscard]] int   getArrowWidth()       const { return arrowWidth; }
    [[nodiscard]] ConfigKeys::StateColorType getPathKey()               const { return pathKey; }
    [[nodiscard]] ConfigKeys::StateColorType getPathInactiveKey()       const { return pathInactiveKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const EffectsStripConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<EffectsStripConfig>& describeFields()
    {
        static const FieldTable<EffectsStripConfig> table {
            Fields::member("lockedSlotKey", &EffectsStripConfig::lockedSlotKey),
            Fields::member("insertSlotKey", &EffectsStripConfig::insertSlotKey),
            Fields::member("gutterWidth", &EffectsStripConfig::gutterWidth, FieldBounds::nonNegative()),
            Fields::member("pathThickness", &EffectsStripConfig::pathThickness, FieldBounds::nonNegative()),
            Fields::member("pathCornerRadius", &EffectsStripConfig::pathCornerRadius, FieldBounds::nonNegative()),
            Fields::member("arrowLength", &EffectsStripConfig::arrowLength),
            Fields::member("arrowWidth", &EffectsStripConfig::arrowWidth, FieldBounds::nonNegative()),
            Fields::member("pathKey", &EffectsStripConfig::pathKey),
            Fields::member("pathInactiveKey", &EffectsStripConfig::pathInactiveKey),
            Fields::member("paddingKey", &EffectsStripConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::HarmonicGlobalsType lockedSlotKey;
    ConfigKeys::InsertSlotType insertSlotKey;
    int gutterWidth;
    float pathThickness;
    int pathCornerRadius;
    int arrowLength;
    int arrowWidth;
    ConfigKeys::StateColorType pathKey;
    ConfigKeys::StateColorType pathInactiveKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
