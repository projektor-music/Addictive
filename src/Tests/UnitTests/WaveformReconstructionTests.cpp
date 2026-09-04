/*
  ==============================================================================

    WaveformReconstructionTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Generate/Overtone/WaveformReconstruction.h"

//==============================================================================

/**
    Pins the reconstruction against a direct summation of sines, which is the definition it is
    supposed to be a fast implementation of.

    The reference lives here rather than in the production namespace on purpose: the whole value of
    these tests is that two independent pieces of arithmetic agree, so sharing code between them
    would defeat it. The reference is written the slow, obvious way -- one std::sin per harmonic per
    sample, in double -- and is deliberately never optimized.

    The tolerances are chosen loose enough for float accumulation over 512 partials and tight enough
    that the three failures actually worth catching cannot pass: an inverted sign, a factor of two in
    the scaling, and an off-by-one in the bin mapping. All three move a sample by an amount of the
    same order as the signal itself, which is orders of magnitude above any tolerance used here.

    Not covered, because the namespace deliberately does not know it: the harmonic ratio array, any
    normalization, and anything to do with how the cycle is drawn.
*/
class WaveformReconstructionTests : public juce::UnitTest
{
public:
    WaveformReconstructionTests() : juce::UnitTest("WaveformReconstruction", "Generate") {}

    void runTest() override
    {
        beginTest("one partial matches direct summation");
        {
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes[0] = 1.0f;

            expectMatchesDirectSum(volumes, phases, 1, 1.0e-5f);
        }

        beginTest("a partial above the first matches direct summation");
        {
            // Harmonic 7 rather than harmonic 1, so an off-by-one in the bin mapping produces a
            // visibly different frequency instead of the DC bin's silence.
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes[6] = 0.75f;
            phases[6]  = 0.125f;

            expectMatchesDirectSum(volumes, phases, 7, 1.0e-5f);
        }

        beginTest("two partials in quadrature match direct summation");
        {
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes[0] = 1.0f;
            phases[0]  = 0.0f;
            volumes[1] = 0.5f;
            phases[1]  = 0.25f;

            expectMatchesDirectSum(volumes, phases, 2, 1.0e-5f);
        }

        beginTest("the default saw matches direct summation, all 512 partials");
        {
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};

            for (int element = 0; element < Constants::harmonicAmount; ++element)
            {
                volumes[(size_t) element] = DomainStateConfigs::harmonicVolumeDefault(element);
                phases[(size_t) element]  = DomainStateConfigs::harmonicPhaseDefault(element);
            }

            // Looser than the single-partial cases because 512 float terms accumulate rounding, and
            // still three orders of magnitude below this patch's own peak of roughly 2.5.
            expectMatchesDirectSum(volumes, phases, Constants::harmonicAmount, 2.0e-3f);
        }

        beginTest("an active count of zero is silence");
        {
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes.fill(1.0f);

            // Pre-filled with a value no reconstruction could produce, so a function that wrote only
            // part of the cycle would fail here rather than passing on whatever was already there.
            WaveformReconstruction::Cycle cycle{};
            cycle.fill(99.0f);
            WaveformReconstruction::reconstruct(volumes, phases, 0, cycle);

            expectEquals(WaveformReconstruction::peakOf(cycle), 0.0f, "a silent cycle is exactly zero everywhere");
        }

        beginTest("the count bounds which harmonics are heard");
        {
            // Every element past the count is loud here, so a reconstruction that ignored the count
            // would look nothing like the single-partial reference it is compared against.
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes.fill(1.0f);

            WaveformReconstruction::Cycle bounded{};
            WaveformReconstruction::reconstruct(volumes, phases, 1, bounded);

            WaveformReconstruction::HarmonicArray onlyFirst{};
            onlyFirst[0] = 1.0f;

            WaveformReconstruction::Cycle reference{};
            WaveformReconstruction::reconstruct(onlyFirst, phases, Constants::harmonicAmount, reference);

            expectWithinAbsoluteError(largestDifference(bounded, reference), 0.0f, 1.0e-6f);
        }

        beginTest("phase zero is a sine, phase a quarter is a cosine");
        {
            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes[0] = 1.0f;

            WaveformReconstruction::Cycle sine{};
            WaveformReconstruction::reconstruct(volumes, phases, 1, sine);

            expectWithinAbsoluteError(sine[0], 0.0f, 1.0e-5f, "a sine starts at zero");
            expect(sine[1] > 0.0f, "and rises");
            expectWithinAbsoluteError(WaveformReconstruction::peakOf(sine), 1.0f, 1.0e-5f, "at the amplitude asked for");

            phases[0] = 0.25f;

            WaveformReconstruction::Cycle cosine{};
            WaveformReconstruction::reconstruct(volumes, phases, 1, cosine);

            expectWithinAbsoluteError(cosine[0], 1.0f, 1.0e-5f, "a quarter turn starts at its peak");
        }

        beginTest("the topmost partial keeps its phase");
        {
            // The case a 1024-point transform would have broken: harmonic 512 would have landed on
            // the self-conjugate bin, which can carry no imaginary part, so both phases below would
            // have produced the identical cycle.
            const int topElement = Constants::harmonicAmount - 1;

            WaveformReconstruction::HarmonicArray volumes{};
            WaveformReconstruction::HarmonicArray phases{};
            volumes[(size_t) topElement] = 1.0f;

            WaveformReconstruction::Cycle atZero{};
            WaveformReconstruction::reconstruct(volumes, phases, Constants::harmonicAmount, atZero);

            phases[(size_t) topElement] = 0.25f;

            WaveformReconstruction::Cycle atQuarter{};
            WaveformReconstruction::reconstruct(volumes, phases, Constants::harmonicAmount, atQuarter);

            // Half an amplitude, not a whole one. Harmonic 512 gets exactly four samples per cycle
            // at this transform size, so the sine hits 0, 1, 0, -1 and the cosine hits 1, 0, -1, 0
            // -- the two are as different as this partial can be, and that is a difference of
            // precisely 1.0. A reconstruction that lost the phase would give 0 here.
            expect(largestDifference(atZero, atQuarter) > 0.5f,
                   "the two phases produce visibly different cycles");

            expectMatchesDirectSum(volumes, phases, Constants::harmonicAmount, 1.0e-4f);
        }
    }

private:
    /**
        One cycle summed the slow, obvious way: harmonic e contributes
        volumes[e] * sin(2*pi * ((e + 1) * n/N + phases[e])) and nothing else.

        Independent of the production code by construction -- it shares no arithmetic with it, which
        is the only reason agreement between the two means anything.
    */
    static void sumDirectly(const WaveformReconstruction::HarmonicArray& volumes,
                            const WaveformReconstruction::HarmonicArray& phases,
                            const int activeCount,
                            WaveformReconstruction::Cycle& out)
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;
        constexpr double samples = (double) WaveformReconstruction::cycleSamples;

        for (int n = 0; n < WaveformReconstruction::cycleSamples; ++n)
        {
            double sum = 0.0;

            for (int element = 0; element < activeCount; ++element)
            {
                const double harmonic = (double) (element + 1);
                const double phase = harmonic * ((double) n / samples) + (double) phases[(size_t) element];

                sum += (double) volumes[(size_t) element] * std::sin(twoPi * phase);
            }

            out[(size_t) n] = (float) sum;
        }
    }

    /** The largest absolute sample-by-sample difference between two cycles. */
    static float largestDifference(const WaveformReconstruction::Cycle& a,
                                   const WaveformReconstruction::Cycle& b)
    {
        float largest = 0.0f;

        for (size_t n = 0; n < a.size(); ++n)
            largest = juce::jmax(largest, std::abs(a[n] - b[n]));

        return largest;
    }

    /**
        Fails unless the reconstruction of the given arrays agrees with the direct summation of them
        at every one of the cycle's samples.

        Reports the worst sample rather than the first bad one, so a failure says how far off the
        result is -- which is what separates a sign flip from an accumulation problem.
    */
    void expectMatchesDirectSum(const WaveformReconstruction::HarmonicArray& volumes,
                                const WaveformReconstruction::HarmonicArray& phases,
                                const int activeCount,
                                const float tolerance)
    {
        WaveformReconstruction::Cycle reconstructed{};
        WaveformReconstruction::reconstruct(volumes, phases, activeCount, reconstructed);

        WaveformReconstruction::Cycle summed{};
        sumDirectly(volumes, phases, activeCount, summed);

        expectWithinAbsoluteError(largestDifference(reconstructed, summed), 0.0f, tolerance);
    }
};

static WaveformReconstructionTests waveformReconstructionTests;
