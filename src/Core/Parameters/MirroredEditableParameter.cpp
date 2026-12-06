/*
  ==============================================================================

    MirroredEditableParameter.cpp
    Created: 6 Dec 2026 6:30:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "MirroredEditableParameter.h"

//==============================================================================

MirroredEditableParameter::MirroredEditableParameter(EditableParameter& innerToMirror)
    : inner(innerToMirror)
{
}

juce::String MirroredEditableParameter::getName(const int maximumLength) const
{
    return inner.getName(maximumLength);
}

juce::String MirroredEditableParameter::getLabel() const
{
    return inner.getLabel();
}

juce::String MirroredEditableParameter::getFieldLabel() const
{
    return inner.getFieldLabel();
}

juce::NormalisableRange<float> MirroredEditableParameter::getNormalisableRange() const
{
    const auto range = inner.getNormalisableRange();
    return { -range.end, -range.start, range.interval };
}

juce::String MirroredEditableParameter::getTextForValue(const float normalised, const int maximumLength) const
{
    const auto text = inner.getTextForValue(1.0f - normalised, maximumLength);

    // A zero stays unsigned, since "-0" reads as a value of its own.
    return text.getFloatValue() == 0.0f ? text : "-" + text;
}

float MirroredEditableParameter::convertTo0to1(const float plain) const
{
    return 1.0f - inner.convertTo0to1(-plain);
}

float MirroredEditableParameter::getValue() const
{
    return 1.0f - inner.getValue();
}

float MirroredEditableParameter::getDefaultValue() const
{
    return 1.0f - inner.getDefaultValue();
}

juce::String MirroredEditableParameter::getStorageId() const
{
    return inner.getStorageId();
}

void MirroredEditableParameter::beginChangeGesture()
{
    inner.beginChangeGesture();
}

void MirroredEditableParameter::setValueNotifyingHost(const float normalised)
{
    inner.setValueNotifyingHost(1.0f - normalised);
}

void MirroredEditableParameter::endChangeGesture()
{
    inner.endChangeGesture();
}

void MirroredEditableParameter::addChangeListener(EditableParameter::Listener* listener)
{
    inner.addChangeListener(listener);
}

void MirroredEditableParameter::removeChangeListener(EditableParameter::Listener* listener)
{
    inner.removeChangeListener(listener);
}
