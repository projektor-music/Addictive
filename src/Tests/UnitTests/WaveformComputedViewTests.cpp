/*
  ==============================================================================

    WaveformComputedViewTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Util/Constants.h"
#include "Generate/Overtone/Units/Views/WaveformComputedViewComponent.h"

//==============================================================================

/**
    Pins the two transforms the computed view applies to the drawn arrays before reconstructing.

    Both are the view's copy of arithmetic OvertoneEngine performs on the audio thread -- the count
    silences and the global phase rotates -- so the right answer is the engine's, independent of how
    either is written. That is what puts them under rule 1 rather than under "verified by eye": the
    picture being wrong is invisible, because a rotated trace is still a plausible trace.

    Nothing about the randomization band is asserted here. Its edges are an envelope over 33
    reconstructions, and what makes it right is that it looks symmetric around the trace and closes
    at a depth of zero -- both read off the screen.
*/
class WaveformComputedViewTests : public juce::UnitTest
{
public:
    WaveformComputedViewTests() : juce::UnitTest("WaveformComputedView", "Graphics") {}

    void runTest() override
    {
        beginTest("the count silences exactly the harmonics at or above it");
        {
            WaveformComputedViewComponent::HarmonicArray volumes{};

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                volumes[(size_t) h] = 1.0f / (float) (h + 1);

            const int count = 17;
            const auto silenced = WaveformComputedViewComponent::silencedAbove(volumes, count);

            for (int h = 0; h < count; ++h)
                expect(silenced[(size_t) h] == volumes[(size_t) h],
                       "harmonic " + juce::String(h) + " is below the count and must be untouched");

            for (int h = count; h < Constants::harmonicAmount; ++h)
                expect(silenced[(size_t) h] == 0.0f,
                       "harmonic " + juce::String(h) + " is at or above the count and must be silent");
        }

        beginTest("the whole array survives a count of every harmonic");
        {
            WaveformComputedViewComponent::HarmonicArray volumes{};

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                volumes[(size_t) h] = 0.5f;

            const auto silenced = WaveformComputedViewComponent::silencedAbove(volumes,
                                                                               Constants::harmonicAmount);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                expect(silenced[(size_t) h] == volumes[(size_t) h]);
        }

        beginTest("a rotation of zero returns its input bit for bit");
        {
            const auto phases = spreadPhases();
            const auto rotated = WaveformComputedViewComponent::rotatedBy(phases, 0.0f);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                expect(rotated[(size_t) h] == phases[(size_t) h],
                       "harmonic " + juce::String(h) + " moved at a rotation of zero");
        }

        beginTest("harmonic h moves by (h + 1) times the rotation, wrapped into one cycle");
        {
            const auto phases = spreadPhases();

            // A rotation that is not a neat fraction of a cycle, so a harmonic whose ratio was
            // dropped lands somewhere visibly different rather than back on itself.
            const float rotation = 0.137f;
            const auto rotated = WaveformComputedViewComponent::rotatedBy(phases, rotation);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                const double expected = wrapIntoCycle((double) phases[(size_t) h]
                                                      + (double) rotation * (double) (h + 1));

                expectWithinAbsoluteError((double) rotated[(size_t) h], expected, 1.0e-4,
                                          "harmonic " + juce::String(h));
            }
        }

        beginTest("a negative rotation lands inside the cycle rather than below zero");
        {
            const auto phases = spreadPhases();
            const auto rotated = WaveformComputedViewComponent::rotatedBy(phases, -0.3f);

            for (int h = 0; h < Constants::harmonicAmount; ++h)
                expect(rotated[(size_t) h] >= 0.0f && rotated[(size_t) h] < 1.0f,
                       "harmonic " + juce::String(h) + " left the 0 .. 1 cycle");
        }
    }

private:
    /** A phase array spread across the cycle, so a dropped ratio cannot pass by landing on zero. */
    static WaveformComputedViewComponent::HarmonicArray spreadPhases()
    {
        WaveformComputedViewComponent::HarmonicArray phases{};

        for (int h = 0; h < Constants::harmonicAmount; ++h)
            phases[(size_t) h] = (float) ((h * 7) % 100) / 100.0f;

        return phases;
    }

    /** The reference wrap, written in double so it cannot share a rounding error with the subject. */
    static double wrapIntoCycle(const double cycles)
    {
        const double wrapped = std::fmod(cycles, 1.0);

        return wrapped < 0.0 ? wrapped + 1.0 : wrapped;
    }
};

static WaveformComputedViewTests waveformComputedViewTests;
