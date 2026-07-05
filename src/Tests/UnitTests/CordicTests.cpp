#include <JuceHeader.h>

#include <cmath>

#include "Core/Util/Cordic.h"

//==============================================================================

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
