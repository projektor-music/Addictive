/*
  ==============================================================================

    EdgeConfig.h
    Created: 30 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Four per-edge integers -- top, right, bottom, left -- for anything a box measures separately on
    each of its sides.

    Deliberately NOT named for spacing. Margin and padding are its first two uses, but a per-edge
    borderWidth would want exactly this shape, and a spacing-flavored name (SpacingConfig,
    InsetConfig, PaddingConfig) would become a lie the first time that happened. The type says
    "four edges"; what those numbers mean is the owning field's job to say, not this class's.

    Values are authored in unscaled pixels, the same units as fixedWidth/fixedHeight. Applying the
    editor-wide downscale step is the reader's job -- this class stores what was authored and
    scales nothing.

    Unlike StateColorConfig, the other Shared config, there is no fallback or resolve logic. The
    constructors expand the CSS-style shorthands into four stored values once, so every getter is a
    plain read of a value that is always present.
*/
class EdgeConfig
{
public:
    /** No inset on any edge -- all four values zero. */
    EdgeConfig() = default;

    /** @param all The same inset on all four edges. */
    explicit EdgeConfig(int all)
        : top(all), right(all), bottom(all), left(all)
    {
    }

    /**
        Horizontal first, then vertical -- a deliberate divergence from CSS, whose two-value
        shorthand is vertical-then-horizontal. JUCE's width-then-height convention wins here
        instead: juce::Rectangle(x, y, w, h), and this codebase's own fixedWidth/fixedHeight
        ordering, both read horizontal first, and internal consistency beats external familiarity
        for a pair that no compiler or test can catch being written the wrong way round.

        @param horizontal Inset on the left and right edges.
        @param vertical   Inset on the top and bottom edges.
    */
    EdgeConfig(int horizontal, int vertical)
        : top(vertical), right(horizontal), bottom(vertical), left(horizontal)
    {
    }

    /**
        Clockwise from the top, matching CSS's four-value shorthand exactly -- only the two-value
        form above diverges.

        @param top    Inset on the top edge.
        @param right  Inset on the right edge.
        @param bottom Inset on the bottom edge.
        @param left   Inset on the left edge.
    */
    EdgeConfig(int top, int right, int bottom, int left)
        : top(top), right(right), bottom(bottom), left(left)
    {
    }

    [[nodiscard]] int getTop()    const { return top; }
    [[nodiscard]] int getRight()  const { return right; }
    [[nodiscard]] int getBottom() const { return bottom; }
    [[nodiscard]] int getLeft()   const { return left; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const EdgeConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<EdgeConfig>& describeFields()
    {
        static const FieldTable<EdgeConfig> table {
            Fields::member("top", &EdgeConfig::top, FieldBounds::nonNegative()),
            Fields::member("right", &EdgeConfig::right, FieldBounds::nonNegative()),
            Fields::member("bottom", &EdgeConfig::bottom, FieldBounds::nonNegative()),
            Fields::member("left", &EdgeConfig::left, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    int top    = 0;
    int right  = 0;
    int bottom = 0;
    int left   = 0;
};
