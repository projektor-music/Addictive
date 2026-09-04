/*
  ==============================================================================

    EnvelopeCurve.h
    Created: 23 Aug 2026 12:06:42pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    The single bend function every envelope stage is drawn with and rendered from.

    One stage is a curve running from one level to another, and its shape is one number. This
    class owns the arithmetic that turns that number into a height, and the arithmetic that
    turns a dragged point back into that number.

    It depends on nothing -- not the DSP, not the graphics. That is the point: the code that
    produces the sound and the code that paints the graph both call in here, so the drawn line and
    the heard envelope cannot disagree. A second implementation on either side would be a defect
    even if it were correct on the day it was written.

    Units and ranges: `phase` is a stage's own progress, 0 at its start and 1 at its end -- not
    seconds, and not a position in the whole envelope. A shape is a number in [minShape, maxShape]
    where `linear` (0.5) is a straight line, lower values bulge upward and higher values sag. Every
    function here clamps both of its arguments, so no combination of finite inputs can produce a
    NaN or an infinity.

    The curve always runs 0 -> 1. A stage that falls maps that progression onto its own levels
    itself; nothing here knows a stage's direction, or its duration, or its start and end levels.
*/
class EnvelopeCurve
{
public:
    /** Nothing to construct: this type is a named scope for shared arithmetic, not an object. */
    EnvelopeCurve() = delete;

    /** The shape value that produces an exactly straight line. */
    static constexpr float linear = 0.5f;

    /**
        The shape bounds. A shape must stay strictly inside (0, 1), and these are how far in it is
        allowed to go.

        They are not taste -- they are what keeps the arithmetic total. Both endpoints of the
        formula degenerate to 0/0 at an exact 0 or 1, so clamping to these instead is what lets
        every function here promise a finite result rather than checking for one.
    */
    static constexpr float minShape = 0.001f;
    static constexpr float maxShape = 0.999f;

    /**
        The curve's height at `phase`, for shape `shape`.

        Returns exactly 0 at phase 0 and exactly 1 at phase 1, for every shape in range -- so a
        stage can never drift off its own start or end level, however the shape is set. Those two
        are exact by construction rather than to a tolerance. At `linear` the result is `phase`,
        and the curve rises monotonically for every shape in range.

        Both arguments are clamped, `phase` to [0, 1] and `shape` to [minShape, maxShape], so any
        finite input pair yields a finite result in [0, 1].

        Costs one divide. Cheap enough to call per sample per voice, which is what it is for.
    */
    [[nodiscard]] static float apply(float phase, float shape)
    {
        const float t = juce::jlimit(0.0f, 1.0f, phase);
        const float s = juce::jlimit(minShape, maxShape, shape);

        // Written as one shared term rather than as the expanded (s + t - 2*s*t) denominator,
        // which is the same value algebraically and is *not* the same value in floating point.
        // Sharing `rising` between numerator and denominator is what makes the endpoints exact:
        // at t == 1 the other denominator term is exactly zero, so the division is x/x, and at
        // t == 0 the numerator is exactly zero. Expanded, both endpoints are two independently
        // rounded expressions that merely ought to agree -- and measured over 400 shapes they
        // disagree at t == 1 for 232 of them.
        const float rising = t * (1.0f - s);
        return rising / (s * (1.0f - t) + rising);
    }

    /**
        The shape whose curve passes through (`phase`, `height`).

        The inverse of apply() in its shape argument, and the reason dragging the curve is exact
        rather than solved for: no iteration, no approximation, one divide.

        Well conditioned in this direction only. Feeding the result straight back to apply()
        reproduces the asked-for height closely, which is the round trip the graph performs; going
        the other way -- recovering an authored shape from the height it renders to -- amplifies
        rounding badly at phases near 0 or 1, where height barely moves as shape does. Do not use
        it to identify a shape from a rendered point.

        Both arguments are clamped as in apply(), and the result is clamped to
        [minShape, maxShape] -- so this always returns a shape that is legal to store, including
        for the degenerate corners where every shape passes through the asked-for point.
    */
    [[nodiscard]] static float shapeForPoint(float phase, float height)
    {
        // Deliberately apply() itself, not a copy of its arithmetic. Solving apply()'s equation
        // for its shape argument yields that same equation back with height standing where shape
        // stood, so the map is its own inverse and one implementation answers both questions.
        // Calling through is what stops the two from ever drifting apart.
        return juce::jlimit(minShape, maxShape, apply(phase, height));
    }

    /**
        The shape whose curve reaches `height` at its own midpoint, which is the only handle the
        graph offers.

        Equivalent to shapeForPoint(0.5f, height), and equal to `1 - height` for any height in
        range: the mid-handle's height *is* the parameter, inverted. That is what makes the
        drag exact.
    */
    [[nodiscard]] static float shapeForMidpointHeight(float height)
    {
        return shapeForPoint(0.5f, height);
    }
};
