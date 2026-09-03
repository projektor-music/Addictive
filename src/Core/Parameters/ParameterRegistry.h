/*
  ==============================================================================

    ParameterRegistry.h
    Created: 29 Nov 2025 11:45:31am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ParameterConfigs.h"
#include "Core/Timing/TempoSource.h"
#include "Core/Util/Constants.h"

//==============================================================================
/**
    Wraps the plugin's single AudioProcessorValueTreeState and is the one object both the
    editor and the engines reach parameters through.

    This is an architectural boundary rather than a convenience wrapper: the editor talks to
    parameters, never to engines, and engines read parameters rather than being driven by the
    editor. Routing both sides through here is what keeps that true.

    Ownership & lifetime: the processor owns exactly one registry, and the APVTS lives inside
    it by value. Every pointer and reference vended here is owned by that APVTS and is valid
    only for as long as this object is -- callers cache them, so a registry must outlive
    anything holding one.

    Call order: the parameter layout is built in the member-initializer list, before the APVTS
    exists, so the complete parameter set has to be known at construction. Nothing can be
    registered afterwards. This is deliberate -- a host's parameter list is fixed for the
    lifetime of a plugin instance.

    Threading: the accessors read atomics and are safe to call from the audio thread once the
    object is constructed. Construction itself allocates and is not real-time safe.
*/
class ParameterRegistry
{
public:
    /**
        Constructs the APVTS with the full layout and no undo manager. Allocates.

        @param processor the processor the APVTS attaches to.
        @param tempo     read by the envelope times when a note value is typed; must outlive this
                         registry, since every one of those parameters keeps a reference to it.
    */
    ParameterRegistry(juce::AudioProcessor& processor, const TempoSource& tempo);

    /**
        As above, with the APVTS participating in an undo transaction from the start.

        Currently unused. It exists as groundwork: undo has to be wired in at construction,
        and retrofitting it later would mean changing every construction site.

        @param processor   the processor the APVTS attaches to.
        @param tempo       as above; must outlive this registry.
        @param undoManager the transaction every parameter change joins.
    */
    ParameterRegistry(juce::AudioProcessor &processor, const TempoSource& tempo, juce::UndoManager *undoManager);

    /**
        Reads a parameter's current value: a string lookup plus an atomic load.

        Fine for one-off reads such as note-on. Do not call it per sample -- resolve the ID
        once with getRawParameterPointer() and read through that instead. Dereferences the
        result of the lookup, so an unregistered name is undefined behaviour, not a null
        return.
    */
    float getParameterValue(const juce::String& parameterName) const;

    /**
        The atomic behind a parameter, so a caller can resolve the string once and read it
        every sample without touching the lookup map again.

        This is the accessor that makes per-sample parameter reads affordable. The pointer is
        owned by the APVTS and stays valid for this object's lifetime. Returns nullptr for a
        name that was never registered.

        One JUCE caveat carries through: a value read from inside a parameter-changed callback
        is not guaranteed to be up to date yet.
    */
    std::atomic<float>* getRawParameterPointer(const juce::String& parameterName) const;

    /**
        Direct access to the wrapped state tree, for the parts of JUCE's surface this class
        does not mirror -- listener registration, host gesture calls, attachment objects.

        The escape hatch, not the default route. Reaching for it means the caller needs JUCE's
        API rather than a parameter value.
    */
    juce::AudioProcessorValueTreeState& getAudioProcessorValueTreeState();

    /**
        Returns every registered parameter to the default it was declared with.

        Message thread only, and written through setValueNotifyingHost() rather than into the tree,
        so a host sees the reset as ordinary automation writes and any attached UI updates through
        the path it already listens on.

        Walks the processor's own parameter list rather than a list of IDs, so a parameter added
        later is included without this function being touched -- an init preset that silently misses
        a new parameter is exactly the failure that would go unnoticed.
    */
    void resetAllToDefault();

    /**
        The tempo source the envelope times were built against.

        Vended so a UI component that has to resolve a typed note value can reach one without
        holding a route to the processor. Valid for as long as this registry is -- it is the
        same object the constructor took, and it outlives the registry by construction.
    */
    [[nodiscard]] const TempoSource& getTempoSource() const;

private:
    // Declared before apvts so it is bound first: createParameterLayout() runs from the member
    // initializer list and is handed this by argument, not read off the object.
    const TempoSource& tempoSource;

    juce::AudioProcessorValueTreeState apvts;

    /**
        Builds the complete parameter layout, in registration order.

        Registers the five tuning parameters, then the eight belonging to the anchor amplitude
        envelope, then the oscillator's output level. Each one is given its display name and its
        presentation -- unit, printing, parsing -- here, because this is the only place that knows
        every parameter.

        A volume and a phase float per harmonic were registered here too until 2026-08-28, when both
        arrays moved to domain state -- they are modulatable-only, and 1,024 of the 1,038 parameters
        this used to register were being spent on something no host was ever going to automate.

        Runs once, from the member-initializer list, before apvts is constructed -- so it must
        not touch any other member. That is why the tempo arrives as an argument rather than
        being read off one.

        @param tempo passed through to the envelope times' attributes, which hold a reference
                     to it for as long as they exist.
    */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout(const TempoSource& tempo);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterRegistry)
};
