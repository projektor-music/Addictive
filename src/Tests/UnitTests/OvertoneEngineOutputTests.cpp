/*
  ==============================================================================

    OvertoneEngineOutputTests.cpp
    Created: 30 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Generate/Overtone/OvertoneEngine.h"

//==============================================================================

/**
    Pins the output stage's clip curves, the last thing between the oscillator and the host.

    Asserted through the pure `OvertoneEngine::clipped()` rather than through a rendered block,
    because the curves are the question here and a rendered block would drag the whole voice path
    into it. Whether the stage is wired to its two toggles is the null tests' question.

    Not covered: the exclusion between the two toggles, which is the UI's and has no pointer here.
*/
class OvertoneEngineOutputTests : public juce::UnitTest
{
public:
    OvertoneEngineOutputTests() : juce::UnitTest("OvertoneEngine output stage", "Generate") {}

    void runTest() override
    {
        beginTest("hard clip bounds at full scale and leaves the inside untouched");
        {
            expectEquals(OvertoneEngine::clipped(2.0, true, false), 1.0);
            expectEquals(OvertoneEngine::clipped(-2.0, true, false), -1.0);

            // Bit-identical rather than within a tolerance: a sample inside the bound must leave
            // exactly as it arrived, or hard clip would colour a signal it never touches.
            for (const double inside : { 0.0, 0.3, -0.7, 0.999, -1.0 })
                expectEquals(OvertoneEngine::clipped(inside, true, false), inside);
        }

        beginTest("soft clip is tanh and never reaches full scale");
        {
            for (const double input : { -3.0, -0.5, 0.0, 0.25, 1.0, 2.0 })
                expectEquals(OvertoneEngine::clipped(input, false, true), std::tanh(input));

            // 10 rather than something larger: tanh rounds to exactly 1.0 in a double past about 19,
            // which would be a fact about floating point rather than about the curve.
            expect(OvertoneEngine::clipped(10.0, false, true) < 1.0, "soft clip reached full scale");
            expect(OvertoneEngine::clipped(-10.0, false, true) > -1.0, "soft clip reached negative full scale");
        }

        beginTest("hard wins when both read engaged");
        {
            for (const double input : { -2.0, -0.5, 0.5, 2.0 })
                expectEquals(OvertoneEngine::clipped(input, true, true),
                             OvertoneEngine::clipped(input, true, false));
        }

        beginTest("neither engaged returns the input bit for bit");
        {
            for (const double input : { -5.0, -1.0, -0.123, 0.0, 0.5, 1.0, 5.0 })
                expectEquals(OvertoneEngine::clipped(input, false, false), input);
        }
    }
};

static OvertoneEngineOutputTests overtoneEngineOutputTests;
