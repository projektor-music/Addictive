/*
  ==============================================================================

    InsertParameterEditable.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"

//==============================================================================
/** A block's 0..1 parameter shown and typed in `spec`'s units. Message thread. */
class InsertParameterEditable final : public ApvtsEditableParameter
{
public:
    /** `parameter` must outlive this. */
    InsertParameterEditable(juce::RangedAudioParameter& parameter, InsertParamSpec spec);

    /** The display value of `normalised`, geometric when the spec is logarithmic. */
    [[nodiscard]] float displayValue(float normalised) const noexcept;

    /** The spec's name. @param maximumLength The longest string the caller can show; 0 means no limit. */
    [[nodiscard]] juce::String getName(int maximumLength) const override;

    /** The spec's unit, which is also what typed entry parses against. */
    [[nodiscard]] juce::String getLabel() const override;

    /** The display range, which is what typed entry clamps to. */
    [[nodiscard]] juce::NormalisableRange<float> getNormalisableRange() const override;

    /** `normalised` in the spec's units and decimals. */
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;

    /** `plain`, in the spec's units, as the stored 0..1 value. */
    [[nodiscard]] float convertTo0to1(float plain) const override;

private:
    InsertParamSpec spec;
};
