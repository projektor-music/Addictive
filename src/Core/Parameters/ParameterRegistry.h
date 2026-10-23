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
#include "ParameterScope.h"
#include "Core/Timing/TempoSource.h"
#include "Core/Util/Constants.h"

#include <atomic>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class DomainStateRegistry;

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
        Restores every parameter in `scope` to its default, leaving every other parameter untouched.

        Uses setValueNotifyingHost(), exactly as resetAllToDefault() does, so a host's automation
        lanes and any attached UI learn about the change through the normal path.

        Message thread only, for the same reason resetAllToDefault() is.

        @param scope which component's parameters to restore.
    */
    void resetScopeToDefault(ParameterScope scope);

    /**
        Which component `parameterName` belongs to, or std::nullopt for an unknown ID.

        Exposed for the exhaustiveness test rather than for production use: nothing in the plugin
        needs to ask a parameter what it belongs to, but a test asserting that EVERY declared
        parameter has a scope needs a way to ask.
    */
    [[nodiscard]] std::optional<ParameterScope> getScope(const juce::String& parameterName) const;

    /** Every parameter ID declared with `scope`, in declaration order. Message thread. */
    [[nodiscard]] juce::StringArray getParameterIds(ParameterScope scope) const;

    /**
        The tempo source the envelope times were built against.

        Vended so a UI component that has to resolve a typed note value can reach one without
        holding a route to the processor. Valid for as long as this registry is -- it is the
        same object the constructor took, and it outlives the registry by construction.
    */
    [[nodiscard]] const TempoSource& getTempoSource() const;

    /**
        Points every delay Time parameter at its instance's time mode, so the host and the popup print it in that mode.

        Message thread, once, from the processor's constructor body; `domainState` must outlive this registry.
    */
    void bindModeSources(const DomainStateRegistry& domainState);

private:
    // Declared before apvts so it is bound first: createParameterLayout() runs from the member
    // initializer list and is handed this by argument, not read off the object.
    const TempoSource& tempoSource;

    /**
        Every parameter's scope, in registration order.

        A vector of pairs rather than a map: there are about 1,840 entries, it is walked whole on a
        reset and looked up once per test, and juce::String has no std::hash specialisation -- so a
        map would cost a custom hasher to buy nothing at this size.

        Declared BEFORE apvts, and that is a correctness requirement rather than tidiness: members
        are constructed in declaration order, so this vector exists by the time createParameterLayout()
        fills it from apvts's own initialiser. It is the one member that function may touch.
    */
    std::vector<std::pair<juce::String, ParameterScope>> parameterScopes;

    /**
        One cell per delay instance holding the address of that instance's time-mode value, so Time can print in its mode.

        Filled by bindModeSources() once the domain state exists; until then Time prints in milliseconds.
        Declared before apvts for the same reason parameterScopes is: createParameterLayout() fills it.
    */
    using ModeCell = std::shared_ptr<std::atomic<const std::atomic<float>*>>;

    /** (slot, cell) for every delay instance. */
    std::vector<std::pair<int, ModeCell>> delayTimeModeCells;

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

        Runs once, from the member-initializer list, before apvts is constructed -- so the only
        member it may touch is parameterScopes, which it fills, and which is declared ahead of apvts
        for exactly that reason. That is why the tempo arrives as an argument rather than being read
        off one.

        @param tempo passed through to the envelope times' attributes, which hold a reference
                     to it for as long as they exist.
    */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout(const TempoSource& tempo);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParameterRegistry)
};
