/*
  ==============================================================================

    Cordic.h
    Created: 19 Dec 2025 7:50:24pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <cmath>

//==============================================================================
/**
    Sine and cosine by CORDIC rotation -- shifts and adds instead of a trig call.

    DEAD CODE. Nothing in the audio path calls this; its only remaining consumer is its own
    unit test, and it is scheduled for deletion. It is kept for now because it is the last
    in-repo evidence of a real step in the generator's design: it replaced a per-sample
    std::sin (roughly ten million calls a second for one note at 512 partials) and did win,
    but only from about 400% CPU to 300% -- a constant-factor gain where an order of magnitude
    was needed. The recurrence relation in OvertoneEngine won instead.

    cos() is incorrect in quadrants II and IV. See its own block. This is a known defect in
    code on its way out, not a subtlety to work around.

    Deliberately has no coupling to the engine at all, so that nothing else has to care how
    sine is computed. That isolation is also what makes deleting it clean.
*/
namespace Cordic
{
    /** Rotation count, which is what sets the precision. */
    constexpr int iterations = 16;

    /**
        The precomputed atan(2^-i) rotation angles, one per iteration.

        A mutable global: inline and non-const, so anything including this header can write to
        it. It cannot be constexpr because std::atan is not a constant expression. Harmless
        given that this file is going away, but it would be a real hazard if the code were
        revived.
    */
    inline std::array<float, iterations> angleTable = {
        std::atan(1.0f),
        std::atan(0.5f),
        std::atan(0.25f),
        std::atan(0.125f),
        std::atan(0.0625f),
        std::atan(0.03125f),
        std::atan(0.015625f),
        std::atan(0.0078125f),
        std::atan(0.00390625f),
        std::atan(0.001953125f),
        std::atan(0.0009765625f),
        std::atan(0.00048828125f),
        std::atan(0.000244140625f),
        std::atan(0.0001220703125f),
        std::atan(0.00006103515625f),
        std::atan(0.000030517578125f)
    };

    /**
        An angle folded into the first quadrant, plus the sign to re-apply afterwards.

        theta is in radians and always within [0, pi/2] for a valid input. sign is +1 or -1,
        and follows the *sine* sign pattern -- which is why cos() is wrong for half the
        circle.
    */
    struct ReducedAngle
    {
        float theta;
        float sign;
    };

    /**
        The cumulative scaling factor of all `iterations` rotations.

        Applied as the starting x rather than as a final divide, so the rotation loop's result
        needs no normalisation pass.
    */
    constexpr float gain = 0.607252935f;

    /** Sine of `angle` in radians. `angle` must lie in [0, 2*pi); nothing wraps it. */
    float sin(float angle);

    /**
        Cosine of `angle` in radians. `angle` must lie in [0, 2*pi); nothing wraps it.

        Returns the wrong sign for angles in quadrants II and IV. reduceAngleForCordic()
        produces one sign, and it is sine's pattern (positive in I and II, negative in III and
        IV); cosine needs positive in I and IV. Nothing in the audio path ever consumed this,
        which is why the defect went unnoticed.
    */
    float cos(float angle);

    /**
        Folds `phi` (radians) into the first quadrant plus a sign, because the rotation loop
        only converges over a limited domain.

        `phi` must lie in [0, 2*pi). The quadrant test is a plain if-chain with no wrapping, so
        a negative or out-of-range angle silently produces a theta outside [0, pi/2] and a
        meaningless result rather than an error.
    */
    ReducedAngle reduceAngleForCordic(float phi);

    /**
        The rotation loop itself. Returns {x, y}, approximately {cos, sin} of `domainAngle`.

        `domainAngle` is a reduced first-quadrant angle in radians, as produced by
        reduceAngleForCordic() -- this does not reduce, and does not converge outside that
        domain.
    */
    std::pair<float, float> core_cordic(float domainAngle);
}