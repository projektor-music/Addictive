/*
  ==============================================================================

    MirroredEditableParameter.h
    Created: 6 Dec 2026 6:30:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "EditableParameter.h"

//==============================================================================
/**
    EditableParameter presenting another one negated: its range runs from minus the inner end to minus
    the inner start, its value is one minus the inner's, and its text carries a minus sign.

    Exists for a quantity stored positive but read as a direction, the pitch bend's downward range, so
    any widget shows it negative and drags it the other way without the storage changing.

    Threading and listeners are the inner parameter's, since every call forwards. Holds `inner` by
    reference; it must outlive this adapter.
*/
class MirroredEditableParameter final : public EditableParameter
{
public:
    /** Mirrors `innerToMirror`, held by reference. */
    explicit MirroredEditableParameter(EditableParameter& innerToMirror);

    /** The inner parameter's name. */
    [[nodiscard]] juce::String getName(int maximumLength) const override;

    /** The inner parameter's unit. */
    [[nodiscard]] juce::String getLabel() const override;

    /** The inner parameter's field unit. */
    [[nodiscard]] juce::String getFieldLabel() const override;

    /** The inner range negated: -end to -start, with the inner interval. */
    [[nodiscard]] juce::NormalisableRange<float> getNormalisableRange() const override;

    /** The inner text at the mirrored value, with a minus sign unless it reads zero. */
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;

    /** One minus the inner position of `-plain`. */
    [[nodiscard]] float convertTo0to1(float plain) const override;

    /** One minus the inner value. */
    [[nodiscard]] float getValue() const override;

    /** One minus the inner default. */
    [[nodiscard]] float getDefaultValue() const override;

    /** The inner parameter's storage ID. */
    [[nodiscard]] juce::String getStorageId() const override;

    /** Opens the inner parameter's gesture. */
    void beginChangeGesture() override;

    /** Writes one minus `normalised` to the inner parameter. */
    void setValueNotifyingHost(float normalised) override;

    /** Closes the inner parameter's gesture. */
    void endChangeGesture() override;

    /** Adds `listener` to the inner parameter. */
    void addChangeListener(EditableParameter::Listener* listener) override;

    /** Removes `listener` from the inner parameter. */
    void removeChangeListener(EditableParameter::Listener* listener) override;

private:
    EditableParameter& inner;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MirroredEditableParameter)
};
