/*
  ==============================================================================

    ApvtsEditableParameter.cpp
    Created: 28 Aug 2026 6:20:00pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ApvtsEditableParameter.h"

//==============================================================================

ApvtsEditableParameter::ApvtsEditableParameter(juce::RangedAudioParameter& parameterToEdit)
    : parameter(parameterToEdit)
{
}

ApvtsEditableParameter::~ApvtsEditableParameter()
{
    // Only ever attached while a listener was registered, so removing unconditionally would
    // deregister something that was never registered.
    if (! listeners.isEmpty())
        parameter.removeListener(this);
}

juce::String ApvtsEditableParameter::getName(const int maximumLength) const
{
    return parameter.getName(maximumLength);
}

juce::String ApvtsEditableParameter::getLabel() const
{
    return parameter.getLabel();
}

juce::NormalisableRange<float> ApvtsEditableParameter::getNormalisableRange() const
{
    return parameter.getNormalisableRange();
}

juce::String ApvtsEditableParameter::getTextForValue(const float normalised, const int maximumLength) const
{
    return parameter.getText(normalised, maximumLength);
}

float ApvtsEditableParameter::convertTo0to1(const float plain) const
{
    return parameter.convertTo0to1(plain);
}

float ApvtsEditableParameter::getValue() const
{
    return parameter.getValue();
}

float ApvtsEditableParameter::getDefaultValue() const
{
    return parameter.getDefaultValue();
}

juce::String ApvtsEditableParameter::getStorageId() const
{
    return parameter.getParameterID();
}

void ApvtsEditableParameter::beginChangeGesture()
{
    parameter.beginChangeGesture();
}

void ApvtsEditableParameter::setValueNotifyingHost(const float normalised)
{
    // The flag is raised for the duration of the write rather than around the whole gesture: a
    // gesture can stay open across many writes, and a value arriving from elsewhere during one is
    // still news to the subscribers.
    writing = true;
    parameter.setValueNotifyingHost(normalised);
    writing = false;
}

void ApvtsEditableParameter::endChangeGesture()
{
    parameter.endChangeGesture();
}

void ApvtsEditableParameter::addChangeListener(EditableParameter::Listener* listener)
{
    if (listener == nullptr)
        return;

    const bool wasUnattached = listeners.isEmpty();

    listeners.add(listener);

    if (wasUnattached)
        parameter.addListener(this);
}

void ApvtsEditableParameter::removeChangeListener(EditableParameter::Listener* listener)
{
    listeners.remove(listener);

    if (listeners.isEmpty())
        parameter.removeListener(this);
}

void ApvtsEditableParameter::parameterValueChanged(int, float)
{
    // This adapter's own write is what triggered the callback, and the caller that made it already
    // knows -- on the popup, the text it would reseed is the text the user is still looking at.
    if (writing)
        return;

    // Already where the interface promises to call from, so there is nothing to marshal. Worth the
    // branch rather than hopping unconditionally: callAsync heap-allocates per call, and a value
    // moved by another control on screen is the common case.
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        listeners.call([](EditableParameter::Listener& listener) { listener.editableValueChanged(); });
        return;
    }

    // The weak reference is what makes the hop safe: removeListener() in the destructor stops any
    // further callbacks, but cannot recall one already queued. A juce::Component::SafePointer cannot
    // stand in here -- this is not a component.
    juce::WeakReference<ApvtsEditableParameter> safeThis(this);

    juce::MessageManager::callAsync([safeThis]
    {
        if (safeThis != nullptr)
            safeThis->listeners.call([](EditableParameter::Listener& listener) { listener.editableValueChanged(); });
    });
}

void ApvtsEditableParameter::parameterGestureChanged(int, bool)
{
}
