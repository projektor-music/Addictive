/*
  ==============================================================================

    HarmonicEditorParameterSpaceTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"

//==============================================================================

/**
    Holds the rule the harmonic bank's typed entry depends on: a bar's displayed value and its
    parameter's value are two different spaces, and the parameter is the stable one.

    This exists because the failure it guards is invisible at the default slope. Typed entry writes
    the parameter directly, deliberately skipping the slope conversion the drag path goes through --
    so a future change that routed typing through the slider instead would look perfectly correct at
    slope 0, where the two spaces coincide, and be wrong everywhere else. Nothing else in the suite
    would notice.

    It needs no popup, no UI event and no processor: the two conversions are static and pure, which
    is what makes the invariant testable at all. The middle test is the load-bearing one -- it fails
    if the transform is ever made a no-op, which is the shape "typed entry stopped needing a
    parameter space" would take.

    Not covered: that the popup actually writes the parameter rather than the slider. That is a
    wiring fact about HarmonicEditor, checked by reading it and by the manual pass, not something a
    pure function can assert.
*/
class HarmonicEditorParameterSpaceTests : public juce::UnitTest
{
public:
    HarmonicEditorParameterSpaceTests() : juce::UnitTest("HarmonicEditorParameterSpace", "Graphics") {}

    void runTest() override
    {
        beginTest("the two conversions round-trip at every slope");
        {
            for (const double slope : { 0.0, 0.5, 1.0 })
            {
                for (const int harmonic : { 0, 1, 6, 63, Constants::harmonicAmount - 1 })
                {
                    for (const double value : { 0.1, 0.25, 0.5, 0.8 })
                    {
                        // snapToHalf off throughout: the midpoint snap deliberately collapses a band
                        // of values onto 0.5, and no inverse can undo that. Round-tripping with it
                        // on would be testing the snap, not the transform.
                        const float displayed = HarmonicEditor::calculateSlopedSliderValue(value, harmonic, slope, snapAmount, false);
                        const float back = HarmonicEditor::calculateInverseSlopedSliderValue(displayed, harmonic, slope, snapAmount, false);

                        expectWithinAbsoluteError(back, (float) value, 1.0e-4f,
                                                  "slope " + juce::String(slope) + ", harmonic " + juce::String(harmonic));
                    }
                }
            }
        }

        beginTest("at slope 0 the two spaces are the same space");
        {
            // Which is exactly why a bug here would be invisible by default: at the slope the plugin
            // opens on, writing the slider and writing the parameter do the same thing.
            for (const int harmonic : { 0, 6, 63 })
            {
                const float displayed = HarmonicEditor::calculateSlopedSliderValue(0.3, harmonic, 0.0, snapAmount, false);
                expectWithinAbsoluteError(displayed, 0.3f, 1.0e-4f);
            }
        }

        beginTest("at slope 1 the two spaces genuinely differ");
        {
            // The assertion the whole suite exists for. If the transform is ever made a no-op, this
            // is what fails -- and it is the only thing that would.
            //
            // Harmonic 0 is excluded on purpose: the standard series is 0.67/(index+1), so the
            // fundamental's own default is its reference and the transform is near-identity there.
            for (const int harmonic : { 1, 6, 63 })
            {
                const float displayed = HarmonicEditor::calculateSlopedSliderValue(0.3, harmonic, 1.0, snapAmount, false);

                expect(std::abs(displayed - 0.3f) > 1.0e-3f,
                       "slope 1 left harmonic " + juce::String(harmonic) + " untransformed");
            }
        }

        beginTest("a harmonic at its own default reads as the midpoint at slope 1");
        {
            // The property the display transform is FOR: at slope 1 a correct sawtooth reads as a
            // flat row of half-height bars, so "no deviation from the standard series" is 0.5.
            for (const int harmonic : { 0, 1, 6, 63 })
            {
                const float displayed = HarmonicEditor::calculateSlopedSliderValue(
                    DomainStateConfigs::harmonicVolumeDefault(harmonic), harmonic, 1.0, snapAmount, false);

                expectWithinAbsoluteError(displayed, 0.5f, 1.0e-3f,
                                          "harmonic " + juce::String(harmonic) + " did not read as the midpoint");
            }
        }

        beginTest("moving the slope moves the display and never the parameter");
        {
            // Stated as a property of the functions rather than of a live editor: the parameter value
            // is an *input* to the display conversion and an *output* of the inverse. Nothing in
            // either direction can write it, which is the structural reason a slope change cannot.
            const double parameterValue = 0.42;

            float previous = -1.0f;
            int distinctDisplays = 0;

            for (const double slope : { 0.0, 0.25, 0.5, 0.75, 1.0 })
            {
                const float displayed = HarmonicEditor::calculateSlopedSliderValue(parameterValue, 6, slope, snapAmount, false);

                if (std::abs(displayed - previous) > 1.0e-4f)
                    ++distinctDisplays;

                previous = displayed;

                // The round trip still lands on the same parameter value at every slope, which is
                // the invariant typed entry leans on.
                const float back = HarmonicEditor::calculateInverseSlopedSliderValue(displayed, 6, slope, snapAmount, false);
                expectWithinAbsoluteError(back, (float) parameterValue, 1.0e-4f);
            }

            expect(distinctDisplays > 1, "the display did not move with the slope at all");
        }
    }

private:
    // The bank's own snap distance. Every case here passes snapToHalf false, so this only ever
    // reaches the transform as an ignored argument -- stated once rather than repeated as a literal.
    static constexpr float snapAmount = 0.01f;
};

static HarmonicEditorParameterSpaceTests harmonicEditorParameterSpaceTests;
