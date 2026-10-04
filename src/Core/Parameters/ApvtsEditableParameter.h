/*
  ==============================================================================

    ApvtsEditableParameter.h
    Created: 28 Aug 2026 6:20:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>

#include "EditableParameter.h"

//==============================================================================
/**
    EditableParameter over a real host parameter: every operation forwards straight to it.

    The adapter that costs nothing conceptually -- a juce::RangedAudioParameter already answers all
    ten operations, under different names. What it adds is the two things a raw parameter cannot do
    on its own: the hop off the audio thread, and the suppression of a write's own echo.

    **The thread hop lives here rather than in the subscriber.** JUCE calls a parameter listener on
    whichever thread wrote, which for host automation is the audio thread; the interface promises its
    own listeners the message thread. Putting the hop in the one place that knows the underlying
    threading is what lets every subscriber be written as ordinary message-thread code. A change that
    already arrives on the message thread -- another control on screen moving the same value -- is
    passed straight on instead, so the common case costs no allocation and no frame of delay.

    The JUCE listener is attached **only while something is subscribed here**. A bank of adapters
    built for typed entry alone would otherwise marshal a message-thread call per automation tick per
    adapter, for nobody -- and juce::MessageManager::callAsync heap-allocates, on the audio thread.

    Threading: message thread only, except the JUCE callback it hides.

    Ownership & lifetime: holds the parameter by reference, which outlives it trivially -- parameters
    live for the plugin instance. The adapter itself must outlive every listener registered on it.
*/
class ApvtsEditableParameter  : public EditableParameter,
                                private juce::AudioProcessorParameter::Listener
{
public:
    /**
        Binds to `parameterToEdit`, which is held by reference and must outlive this adapter.

        Attaches nothing yet: the JUCE listener goes on at the first addChangeListener() call.
    */
    explicit ApvtsEditableParameter(juce::RangedAudioParameter& parameterToEdit);

    /** Detaches from the parameter if anything was still subscribed. */
    ~ApvtsEditableParameter() override;

    /** The parameter this adapter wraps, for a caller that genuinely needs the JUCE type. */
    [[nodiscard]] juce::RangedAudioParameter& getParameter() const { return parameter; }

    //==============================================================================
    // Every operation below forwards to the parameter's own equivalent, under whichever name JUCE
    // gave it. @see EditableParameter for what each one means to a caller.

    /** The parameter's name. @param maximumLength Passed straight through as JUCE's truncation length. */
    [[nodiscard]] juce::String getName(int maximumLength) const override;

    /** The parameter's unit string. */
    [[nodiscard]] juce::String getLabel() const override;

    /** The parameter's own range, copied out. */
    [[nodiscard]] juce::NormalisableRange<float> getNormalisableRange() const override;

    /**
        The parameter's own formatting of `normalised`.

        @param normalised    The value to format, 0..1.
        @param maximumLength JUCE's truncation length; 0 means no limit.
    */
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;

    /** The parameter's own plain-to-normalised mapping. @param plain A value in the parameter's units. */
    [[nodiscard]] float convertTo0to1(float plain) const override;

    /** The parameter's current normalised value. */
    [[nodiscard]] float getValue() const override;

    /** The parameter's own declared default, normalised. */
    [[nodiscard]] float getDefaultValue() const override;

    /** The parameter's ID. */
    [[nodiscard]] juce::String getStorageId() const override;

    /** Opens a host change gesture on the parameter. */
    void beginChangeGesture() override;

    /** Writes through the parameter, without calling this adapter's own listeners back. */
    void setValueNotifyingHost(float normalised) override;

    /** Closes the gesture on the parameter. */
    void endChangeGesture() override;

    //==============================================================================
    // Qualified because this class has two bases that answer to `Listener`: the interface's nested
    // one, and juce::AudioProcessorParameter::Listener's own injected name.
    /** Adds `listener`, attaching to the parameter if this is the first one. */
    void addChangeListener(EditableParameter::Listener* listener) override;

    /** Removes `listener`, detaching from the parameter once the last one goes. */
    void removeChangeListener(EditableParameter::Listener* listener) override;

private:
    /**
        Announces a JUCE parameter change, marshalling it onto the message thread if it is not
        already there.

        Called by JUCE on **whatever thread changed the parameter**, including the audio thread.
    */
    void parameterValueChanged(int parameterIndex, float newValue) override;

    /** Required by the interface; this adapter carries no gesture state, so there is nothing to do. */
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    juce::RangedAudioParameter& parameter;

    juce::ListenerList<EditableParameter::Listener> listeners;

    // True while this adapter is the one writing, so the callback that write triggers is dropped
    // rather than echoed back to the caller that made it. Atomic because JUCE may raise the
    // callback on the audio thread while the message thread is still inside the write.
    std::atomic<bool> writing { false };

    JUCE_DECLARE_WEAK_REFERENCEABLE (ApvtsEditableParameter)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ApvtsEditableParameter)
};
