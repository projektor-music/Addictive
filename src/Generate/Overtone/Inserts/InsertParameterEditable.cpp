/*
  ==============================================================================

    InsertParameterEditable.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "InsertParameterEditable.h"

#include <cmath>

//==============================================================================

InsertParameterEditable::InsertParameterEditable(juce::RangedAudioParameter& parameter, InsertParamSpec specToShow)
    : ApvtsEditableParameter(parameter), spec(std::move(specToShow))
{
}

float InsertParameterEditable::displayValue(const float normalised) const noexcept
{
    return spec.logarithmic ? spec.displayMin * std::pow(spec.displayMax / spec.displayMin, normalised)
                            : spec.displayMin + normalised * (spec.displayMax - spec.displayMin);
}

juce::String InsertParameterEditable::getName(const int maximumLength) const
{
    return maximumLength > 0 ? spec.name.substring(0, maximumLength) : spec.name;
}

juce::String InsertParameterEditable::getLabel() const
{
    return ParameterFormats::label(spec.unit);
}

juce::NormalisableRange<float> InsertParameterEditable::getNormalisableRange() const
{
    return { spec.displayMin, spec.displayMax };
}

juce::String InsertParameterEditable::getTextForValue(const float normalised, int) const
{
    return ParameterFormats::format(spec.unit, (double) displayValue(normalised), spec.decimals);
}

float InsertParameterEditable::convertTo0to1(const float plain) const
{
    const float clamped = juce::jlimit(spec.displayMin, spec.displayMax, plain);

    return spec.logarithmic ? std::log(clamped / spec.displayMin) / std::log(spec.displayMax / spec.displayMin)
                            : (clamped - spec.displayMin) / (spec.displayMax - spec.displayMin);
}
