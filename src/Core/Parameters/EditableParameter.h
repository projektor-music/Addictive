/*
  ==============================================================================

    EditableParameter.h
    Created: 28 Aug 2026 6:19:51pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    One value a control can show, type into and subscribe to, whatever actually stores it.

    Extracted from what ParameterPopupComponent turned out to need: ten value operations and a
    subscription, and nothing else. Everything else a juce::RangedAudioParameter offers -- its host
    index, its automation flags, its version hint -- is host plumbing no consumer ever touched.

    **Why an interface rather than the JUCE type directly.** Not every value the plugin lets you edit
    is a host parameter. The harmonic arrays are bulk state with no automation lane, and faking a
    juce::AudioProcessorParameter for them is not merely inelegant: JUCE asserts on a parameter that
    is not attached to a processor, so the fake would have to be registered with the host anyway,
    which is the exact thing bulk state exists to avoid.

    The gesture calls survive into this interface even though only the host-parameter implementation
    can honour them. See beginChangeGesture() -- an implementation with no host to open a gesture
    with does nothing, and that is settled rather than pending.

    Threading: message thread only, in every direction. An implementation whose underlying value can
    change on another thread is the one responsible for hopping before it notifies -- a listener here
    is always called on the message thread, which is what lets a listener repaint directly.

    Ownership & lifetime: an implementation is owned by whoever binds it, and must outlive every
    listener registered on it. In practice that means outliving the widget it belongs to, since the
    popup a widget raises is destroyed with the widget.
*/
class EditableParameter
{
public:
    //==============================================================================
    /** What a subscriber implements to hear that the value changed. */
    struct Listener
    {
        virtual ~Listener();

        /**
            The value changed, however it changed -- host automation, a preset load, another control.

            Message thread. Deliberately carries no value: a subscriber reads the editable itself,
            so it cannot act on a number that a later write has already superseded.
        */
        virtual void editableValueChanged() = 0;
    };

    virtual ~EditableParameter();

    //==============================================================================
    /**
        This value's display name, truncated to `maximumLength` characters.

        @param maximumLength The longest string the caller can show.
    */
    [[nodiscard]] virtual juce::String getName(int maximumLength) const = 0;

    /** The unit this value is expressed in, as the string it is displayed with. Empty when unitless. */
    [[nodiscard]] virtual juce::String getLabel() const = 0;

    /** The unit a value field draws after the number, which a narrow field may leave out while typed entry keeps getLabel(). */
    [[nodiscard]] virtual juce::String getFieldLabel() const { return getLabel(); }

    /**
        The range this value lives in, and the mapping between it and 0..1.

        Returned **by value**, not by const reference. An implementation over a JUCE parameter has a
        range object to hand out; one over bulk state builds a range from its own bounds each call
        and has nothing to return a reference to.
    */
    [[nodiscard]] virtual juce::NormalisableRange<float> getNormalisableRange() const = 0;

    /**
        `normalised` formatted the way this value formats itself, truncated to `maximumLength`.

        The formatting belongs to the value rather than to the caller, so a number read off a control
        and a number read off the popup are the same string.

        @param normalised    The value to format, 0..1.
        @param maximumLength The longest string the caller can show; 0 means no limit.
    */
    [[nodiscard]] virtual juce::String getTextForValue(float normalised, int maximumLength) const = 0;

    /**
        `plain`, in this value's own units, mapped into 0..1.

        @param plain A value in the units getNormalisableRange() is expressed in.
    */
    [[nodiscard]] virtual float convertTo0to1(float plain) const = 0;

    /** The current value, 0..1. */
    [[nodiscard]] virtual float getValue() const = 0;

    /**
        The value this resets to, 0..1.

        Every value the plugin stores has a declared default -- a host parameter carries one and a
        domain-state entry is materialised from one -- so this is answerable by both implementations
        rather than being host plumbing. It is here because a control that resets on double-click
        cannot ask the storage directly without knowing which tier it is bound to.
    */
    [[nodiscard]] virtual float getDefaultValue() const = 0;

    /**
        The stable ID of the stored value -- a parameter ID or a domain-state entry ID -- or empty when it has none.

        Every element of one domain-state array answers the same ID, so a whole array is one manual entry.
    */
    [[nodiscard]] virtual juce::String getStorageId() const { return {}; }

    /**
        Opens a host change gesture, so a DAW recording automation sees one event rather than many.

        **Does nothing on an implementation with no host parameter behind it**, which is not a gap to
        be filled later: bulk state has no automation lane for a gesture to bracket. Callers still
        bracket their writes, so one call site serves both worlds.
    */
    virtual void beginChangeGesture() = 0;

    /**
        Writes `normalised` and tells everything that reads this value.

        @param normalised The new value, 0..1. An implementation is free to clamp; callers should
                          not rely on an out-of-range value being stored verbatim.
    */
    virtual void setValueNotifyingHost(float normalised) = 0;

    /** Closes the gesture opened by beginChangeGesture(). @see beginChangeGesture */
    virtual void endChangeGesture() = 0;

    //==============================================================================
    /**
        Registers `listener` for value changes. Message thread only.

        A write made *through this same editable* does not call its own listeners back -- the caller
        already knows what it wrote, and reseeding a field mid-commit would take the text out from
        under the user who typed it.

        @param listener Must be removed before it is destroyed.
    */
    virtual void addChangeListener(Listener* listener) = 0;

    /** Deregisters `listener`. Safe to call with one that was never added. */
    virtual void removeChangeListener(Listener* listener) = 0;
};
