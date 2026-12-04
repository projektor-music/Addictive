/*
  ==============================================================================

    HarmonicBankOperations.cpp
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicBankOperations.h"

#include "Core/Parameters/DomainStateConfigs.h"

//==============================================================================
namespace
{
    // A square's odd harmonics at 1/n peak, Gibbs overshoot included, where the default saw at
    // standardSeriesGain/n does, so switching between the two shapes does not jump in level.
    constexpr float squareSeriesGain = 1.0f;

    // The share of bins the two "random bins" operations touch.
    constexpr float randomBinShare = 1.0f / 3.0f;

    // Every phase in a square series sits on the half cycle the default saw gives its odd harmonics,
    // so a square series lines up with the saw it replaces.
    constexpr float squarePhase = 0.5f;

    using HarmonicBankOperations::Bank;
    using HarmonicBankOperations::Values;

    constexpr int binCount = Constants::harmonicAmount;

    /** The saw series value of `element` in `bank`, which is each bank's default. */
    float sawValue(const Bank bank, const int element)
    {
        return bank == Bank::Volume ? DomainStateConfigs::harmonicVolumeDefault(element)
                                    : DomainStateConfigs::harmonicPhaseDefault(element);
    }

    /** Runs `write` over the bins in [begin, end). */
    template <typename Write>
    void forRange(Values& values, const int begin, const int end, Write&& write)
    {
        for (int element = juce::jmax(0, begin); element < juce::jmin(binCount, end); ++element)
            values[(size_t) element] = write(element, values[(size_t) element]);
    }
}

//==============================================================================
float HarmonicBankOperations::squareVolume(const int element)
{
    // Element 0 is harmonic 1, so even elements are the odd harmonics a square is built from.
    return element % 2 == 0 ? squareSeriesGain / (float) (element + 1) : 0.0f;
}

bool HarmonicBankOperations::isOffered(const Operation operation, const Bank bank)
{
    switch (operation)
    {
        case Operation::ProgressiveFade:
        case Operation::RandomizeSawAll:
        case Operation::RandomizeSawLower:
        case Operation::RandomizeSawHigher:
            return bank == Bank::Volume;

        case Operation::RandomizeRandomBins:
            return bank == Bank::Phase;

        default:
            return true;
    }
}

void HarmonicBankOperations::apply(const Operation operation, const Bank bank, Values& values, const int clicked,
                                   const int soundingCount, juce::Random& random)
{
    constexpr float cleared = 0.0f;
    const auto clear = [](int, float) { return cleared; };
    const auto randomValue = [&random](int, float) { return random.nextFloat(); };

    // Twice the saw value times a uniform draw, so the bins scatter around the saw series rather
    // than around the middle of the range.
    const auto sawSkewed = [&random](const int element, float)
    {
        return juce::jmin(1.0f, random.nextFloat() * 2.0f * DomainStateConfigs::harmonicVolumeDefault(element));
    };

    switch (operation)
    {
        case Operation::ClearAll:           forRange(values, 0, binCount, clear); break;
        case Operation::ClearLower:         forRange(values, 0, clicked, clear); break;
        case Operation::ClearHigher:        forRange(values, clicked + 1, binCount, clear); break;
        case Operation::RandomizeAll:       forRange(values, 0, binCount, randomValue); break;
        case Operation::RandomizeLower:     forRange(values, 0, clicked, randomValue); break;
        case Operation::RandomizeHigher:    forRange(values, clicked + 1, binCount, randomValue); break;
        case Operation::RandomizeSawAll:    forRange(values, 0, binCount, sawSkewed); break;
        case Operation::RandomizeSawLower:  forRange(values, 0, clicked, sawSkewed); break;
        case Operation::RandomizeSawHigher: forRange(values, clicked + 1, binCount, sawSkewed); break;

        case Operation::Saw:
            forRange(values, 0, binCount, [bank](const int element, float) { return sawValue(bank, element); });
            break;

        case Operation::Square:
            forRange(values, 0, binCount, [bank](const int element, float)
            {
                return bank == Bank::Volume ? squareVolume(element) : squarePhase;
            });
            break;

        case Operation::RandomGaps:
            forRange(values, 0, binCount, [&random](int, const float value)
            {
                return random.nextFloat() < randomBinShare ? cleared : value;
            });
            break;

        case Operation::RandomizeRandomBins:
            forRange(values, 0, binCount, [&random](int, const float value)
            {
                return random.nextFloat() < randomBinShare ? random.nextFloat() : value;
            });
            break;

        case Operation::ProgressiveFade:
        {
            // A straight line from full level at the fundamental to silence at the last sounding bin.
            const int span = juce::jlimit(1, binCount, soundingCount);
            forRange(values, 0, span, [span](const int element, const float value)
            {
                return value * (1.0f - (float) element / (float) span);
            });
            break;
        }

        case Operation::OctaveUp:
        {
            // Harmonic n moves to harmonic 2n, so the spectrum keeps its shape an octave higher and
            // every odd harmonic is left empty.
            Values shifted;
            shifted.fill(cleared);

            for (int element = 0; element < binCount; ++element)
            {
                const int target = 2 * (element + 1) - 1;

                if (target < binCount)
                    shifted[(size_t) target] = values[(size_t) element];
            }

            values = shifted;
            break;
        }

        case Operation::OctaveDown:
        {
            // Harmonic 2n moves to harmonic n; the odd harmonics have nowhere to go and are lost.
            Values shifted;
            shifted.fill(cleared);

            for (int element = 0; element < binCount; ++element)
            {
                const int source = 2 * (element + 1) - 1;

                if (source < binCount)
                    shifted[(size_t) element] = values[(size_t) source];
            }

            values = shifted;
            break;
        }

        case Operation::Repeat:
        {
            const int period = juce::jlimit(1, binCount, clicked + 1);

            for (int element = period; element < binCount; ++element)
                values[(size_t) element] = values[(size_t) (element % period)];

            break;
        }

        // Element 0 is harmonic 1, so the even harmonics are the odd elements.
        case Operation::ExcludeEven:
            forRange(values, 0, binCount, [](const int element, const float value)
            {
                return element % 2 == 1 ? cleared : value;
            });
            break;

        case Operation::ExcludeOdd:
            forRange(values, 0, binCount, [](const int element, const float value)
            {
                return element % 2 == 0 ? cleared : value;
            });
            break;
    }
}
