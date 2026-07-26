/*
  ==============================================================================

    CordicTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Core/Util/Cordic.h"

//==============================================================================

/**
    Covers Cordic::sin/cos against the standard library across a full circle.

    KNOWN RED. The sweep covers all four quadrants at a 0.001 tolerance, and Cordic::cos() returns
    the wrong sign in two of them -- so this suite fails, and has since it was written. It goes
    unnoticed because unit tests are the one suite with no wrapper script: nothing runs them unless a
    developer does so by hand.

    Resolving it means deciding about Cordic itself, which is dead code already scheduled for
    deletion -- not adjusting this test.
*/
class CordicTests : public juce::UnitTest
{
public:
    CordicTests() : juce::UnitTest("Cordic", "Core") {}

    void runTest() override
    {
        beginTest("sin/cos approximate std::sin/std::cos across [0, 2*pi)");

        constexpr float tolerance = 0.001f;
        constexpr int steps = 32;

        for (int i = 0; i < steps; ++i)
        {
            const float angle = juce::MathConstants<float>::twoPi * (float) i / (float) steps;

            expectWithinAbsoluteError(Cordic::sin(angle), std::sin(angle), tolerance,
                                       "Cordic::sin diverged from std::sin at angle " + juce::String(angle));
            expectWithinAbsoluteError(Cordic::cos(angle), std::cos(angle), tolerance,
                                       "Cordic::cos diverged from std::cos at angle " + juce::String(angle));
        }
    }
};

static CordicTests cordicTests;
