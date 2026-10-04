/*
  ==============================================================================

    NavigationStep.h
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EditableParameter.h"
#include "Core/Util/Constants.h"

//==============================================================================
/** The arithmetic every navigation leaf shares to turn one arrow press into a value step. */
class NavigationStep
{
public:
    NavigationStep() = delete;

    /** Drag pixels one press stands for; fine divides by Constants::ctrlFineDragRatio. */
    [[nodiscard]] static float pixels(bool fine) noexcept
    {
        return (float) Constants::navigationKeyStepPixels / (fine ? (float) Constants::ctrlFineDragRatio : 1.0f);
    }

    /** Whether `range` moves in whole intervals of at least one, so a press is exactly one value. */
    [[nodiscard]] static bool isDiscrete(const juce::NormalisableRange<float>& range) noexcept
    {
        return range.interval >= 1.0f;
    }

    /** `normalised` moved `steps` whole intervals of `range`, clamped to it, as a normalised value. */
    [[nodiscard]] static float discreteStep(const juce::NormalisableRange<float>& range, float normalised, int steps)
    {
        const float plain = juce::jlimit(range.start, range.end,
                                         range.convertFrom0to1(normalised) + (float) steps * range.interval);
        return range.convertTo0to1(range.snapToLegalValue(plain));
    }

    /** Writes `normalised` to `parameter` as one complete gesture when it differs; returns whether it did. */
    static bool write(EditableParameter& parameter, float normalised)
    {
        if (juce::approximatelyEqual(parameter.getValue(), normalised))
            return false;

        parameter.beginChangeGesture();
        parameter.setValueNotifyingHost(normalised);
        parameter.endChangeGesture();
        return true;
    }
};
