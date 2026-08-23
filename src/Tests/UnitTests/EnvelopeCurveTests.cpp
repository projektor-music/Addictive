/*
  ==============================================================================

    EnvelopeCurveTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Modulation/EnvelopeCurve.h"

//==============================================================================

/**
    Covers the four properties the bend function was chosen for, plus the totality its callers
    rely on.

    The endpoint tests assert *exact* equality on purpose, and that is the point of them rather
    than an oversight. Those two values are structural -- at phase 1 the division is a value by
    itself, at phase 0 the numerator is a literal zero -- so any rounding at all would mean the
    formulation had been rewritten into one that only approximates its own endpoints, which is
    exactly the regression worth catching. Everything else compares within a tolerance.

    Not covered, because the namespace deliberately does not know it: how a falling stage maps
    this 0 -> 1 progression onto its own levels. That belongs to the caller.
*/
class EnvelopeCurveTests : public juce::UnitTest
{
public:
    EnvelopeCurveTests() : juce::UnitTest("EnvelopeCurve", "Modulation") {}

    void runTest() override
    {
        beginTest("both endpoints are exact, for every shape in range");
        {
            for (int i = 0; i <= shapeSteps; ++i)
            {
                const float shape = shapeAt(i);
                expect(EnvelopeCurve::apply(0.0f, shape) == 0.0f);
                expect(EnvelopeCurve::apply(1.0f, shape) == 1.0f);
            }
        }

        beginTest("the linear shape is a straight line");
        {
            for (int i = 0; i <= phaseSteps; ++i)
            {
                const float phase = phaseAt(i);
                expectWithinAbsoluteError(EnvelopeCurve::apply(phase, EnvelopeCurve::linear), phase, 1.0e-6f);
            }
        }

        beginTest("the curve never falls, for every shape in range");
        {
            for (int i = 0; i <= shapeSteps; ++i)
            {
                const float shape = shapeAt(i);
                float previous = -1.0f;

                for (int j = 0; j <= phaseSteps; ++j)
                {
                    const float height = EnvelopeCurve::apply(phaseAt(j), shape);
                    expect(height >= previous);
                    previous = height;
                }
            }
        }

        beginTest("the midpoint height is the shape, inverted");
        {
            for (int i = 0; i <= shapeSteps; ++i)
            {
                const float shape = shapeAt(i);
                expectWithinAbsoluteError(EnvelopeCurve::apply(0.5f, shape), 1.0f - shape, 1.0e-6f);

                // The same identity from the other direction: the drag the graph actually offers.
                expectWithinAbsoluteError(EnvelopeCurve::shapeForMidpointHeight(1.0f - shape), shape, 1.0e-6f);
            }
        }

        beginTest("a dragged point is reported back as a curve that passes through it");
        {
            // This direction, and deliberately not its mirror. In exact arithmetic the map is its
            // own inverse both ways round, but in floats only one way is well conditioned:
            // recovering a *shape* from a height is ill conditioned at extreme phases, because
            // there the height barely moves as the shape does, so rounding is amplified back out
            // (measured worst error 0.165, against 8e-6 for the direction below). The direction
            // tested here is the one the graph performs -- drop a handle, store a shape, redraw --
            // so it is the one that has to hold.
            int saturated = 0;

            for (int i = 1; i < phaseSteps; ++i)
            {
                const float phase = phaseAt(i);

                for (int j = 1; j < phaseSteps; ++j)
                {
                    const float height = phaseAt(j);
                    const float shape = EnvelopeCurve::shapeForPoint(phase, height);

                    expect(shape >= EnvelopeCurve::minShape && shape <= EnvelopeCurve::maxShape);

                    // A point that needs a shape beyond the clamp cannot be honoured, and landing
                    // exactly on a bound is what that looks like from outside. The curve then
                    // passes as close as a legal shape allows, which is the intended behaviour
                    // rather than a round-trip failure -- so it is counted, not asserted on.
                    if (shape == EnvelopeCurve::minShape || shape == EnvelopeCurve::maxShape)
                    {
                        ++saturated;
                        continue;
                    }

                    expectWithinAbsoluteError(EnvelopeCurve::apply(phase, shape), height, 1.0e-4f);
                }
            }

            // Guards the skip above: if a change made most points unreachable, every assertion
            // would be skipped and the test would still pass green.
            expect(saturated * 100 < phaseSteps * phaseSteps);
        }

        beginTest("out-of-range arguments clamp rather than producing NaN or infinity");
        {
            const float wild[] = { -1.0e9f, -5.0f, -1.0f, -0.001f, 0.0f, 1.0f, 1.001f, 5.0f, 1.0e9f };

            for (const float phase : wild)
            {
                for (const float other : wild)
                {
                    const float height = EnvelopeCurve::apply(phase, other);
                    expect(std::isfinite(height));
                    expect(height >= 0.0f && height <= 1.0f);

                    // The degenerate corners live here: at phase 0 or 1 every shape passes through
                    // the point, and the unclamped arithmetic would be 0/0 rather than an answer.
                    const float shape = EnvelopeCurve::shapeForPoint(phase, other);
                    expect(std::isfinite(shape));
                    expect(shape >= EnvelopeCurve::minShape && shape <= EnvelopeCurve::maxShape);
                }
            }
        }
    }

private:
    // Sweep counts, not a range: both sweeps walk their whole interval inclusive of its ends.
    static constexpr int shapeSteps = 200;
    static constexpr int phaseSteps = 200;

    /** Shape `index` of a sweep spanning the full legal shape range, ends included. */
    static float shapeAt(int index)
    {
        const float proportion = (float) index / (float) shapeSteps;
        return EnvelopeCurve::minShape + proportion * (EnvelopeCurve::maxShape - EnvelopeCurve::minShape);
    }

    /** Phase `index` of a sweep spanning 0 to 1, ends included. */
    static float phaseAt(int index)
    {
        return (float) index / (float) phaseSteps;
    }
};

static EnvelopeCurveTests envelopeCurveTests;
