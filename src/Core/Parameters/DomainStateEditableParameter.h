/*
  ==============================================================================

    DomainStateEditableParameter.h
    Created: 28 Aug 2026

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <cstdint>
#include <functional>
#include <optional>

#include "DomainStateRegistry.h"
#include "DomainStateWatcher.h"
#include "EditableParameter.h"
#include "ParameterFormats.h"

//==============================================================================
/**
    EditableParameter over one element of one domain-state entry.

    The second implementation of the interface, and the reason it exists: these values are
    modulatable-only, so there is no host parameter behind them and nothing for a popup to bind to
    otherwise. It addresses a single (handle, element) pair -- one harmonic's volume, not the array.

    **It learns about outside writes by polling, not by being told**, because that is how domain
    state notifies: it registers a DomainStateWatcher watch and turns the tick into an
    EditableParameter::Listener call. That has one consequence a subscriber can see: a watch fires
    for the whole ENTRY, so an adapter on element 7 is called when element 8 changes. Harmless for
    every consumer so far -- a listener re-reads the value it cares about and finds it unchanged --
    but it is a coarser signal than the APVTS adapter's.

    **The gesture calls do nothing, and that is settled rather than unfinished.** There is no host
    parameter to open a gesture with, and bulk state has no automation lane for one to bracket.

    Threading: message thread only. The registry is safe to read from any thread, but the watcher is
    not, and neither is a listener.

    Ownership & lifetime: holds the registry and the watcher by reference; both are owned above this
    object and outlive it. The adapter itself must outlive every listener registered on it -- in
    practice the widget it belongs to, since a widget's popup is destroyed with the widget.
*/
class DomainStateEditableParameter  : public EditableParameter
{
public:
    /**
        Binds to one element of one entry.

        @param registryToEdit The storage. Held by reference; must outlive this adapter.
        @param watcherToUse   How this adapter learns about outside writes. Held by reference; must
                              outlive this adapter.
        @param handleToEdit   The entry, resolved by the owner. Never resolved here: resolve() hashes
                              a string, and doing it per element would put 512 of them on a path that
                              runs once per editor build.
        @param elementToEdit  Which element of that entry this adapter edits.
        @param laneToEdit     Which lane of that element. Zero for an ordinary array; a strided entry
                              whose lanes mean different things -- the assignment entry's five -- is
                              what this exists for.
        @param nameToShow     What the popup shows as its title, e.g. "Harmonic 7 Volume". Passed in
                              rather than derived, because the naming rule belongs to whoever knows
                              what the array means.
        @param unitToShow     What the value is measured in. Decides both getLabel() and how
                              getTextForValue() formats, so the two cannot disagree.
        @param decimalsToShow How many decimal places that formatting uses.
    */
    DomainStateEditableParameter(DomainStateRegistry& registryToEdit, DomainStateWatcher& watcherToUse,
                                 DomainStateRegistry::Handle handleToEdit, int elementToEdit,
                                 juce::String nameToShow, ParameterFormats::Unit unitToShow,
                                 int decimalsToShow, int laneToEdit = 0);

    /**
        Narrows the range this adapter presents, without changing what the entry stores.

        Exists for a strided entry whose ONE declared range has to cover lanes that mean different
        things: the assignment entry declares a range as wide as the largest target number, because
        a target lane has to hold one -- and a depth lane's real range is -1..1. An adapter over the
        depth lane presenting the entry's declared range would offer a control that travels four
        thousand units to cross two.

        The registry still clamps every write to the ENTRY's range, which is wider, so this narrows
        the control rather than the storage.

        @param range the range to present. An empty or inverted one is ignored.
    */
    void setDisplayRange(juce::Range<float> range);

    /** Makes the range step by one and snaps written values, for an integer lane of a Float entry. */
    void setWholeNumbers(bool wholeNumbers) noexcept;

    /** Skews the presented range as juce::NormalisableRange's skew does; 1 is linear, 0.5 puts half the travel at a quarter of the range. */
    void setSkewFactor(float skew) noexcept;

    /**
        How a caller renders this adapter's value, taking it in the entry's own plain units.

        A named alias rather than the std::function spelled out at every mention, because the
        signature's own parentheses make the inline form hard to read beside a parameter list.
    */
    using TextFormatter = std::function<juce::String(float)>;

    /**
        Replaces how this adapter renders a value as text.

        Exists for an entry whose number is an INDEX rather than a quantity: the LFO's division is
        stored as 4 and has to read "1/4", and no unit formats that. Nothing else changes -- the
        value, the range and the writes are still the entry's own -- so a caller that sets one is
        overriding the display and not the meaning.

        @param formatter what to show for a value. An empty function restores the unit-driven
                         formatting.
    */
    void setTextFormatter(TextFormatter formatter);

    /** Drops this adapter's watch if one is still registered. */
    ~DomainStateEditableParameter() override;

    //==============================================================================
    /** The name this adapter was built with, truncated. @param maximumLength 0 means no limit. */
    [[nodiscard]] juce::String getName(int maximumLength) const override;

    /** The unit's suffix, which is empty for a normalised value. */
    [[nodiscard]] juce::String getLabel() const override;

    /**
        The range this adapter presents: the entry's declared one, or the narrowed override.

        Stated as the entry's declared range.

        Built per call from the registry's own bounds rather than stored: an entry declares min and
        max, not a mapping, and there is no range object here to hand out by reference. Linear, with an
        interval of one for a Kind::Int entry or under setWholeNumbers(), and none otherwise, skewed by
        setSkewFactor().
    */
    [[nodiscard]] juce::NormalisableRange<float> getNormalisableRange() const override;

    /**
        `normalised` formatted through this adapter's formatter, or through ParameterFormats when it
        has none -- which is the same route the automatable tier's text takes.

        @param normalised    The value to format, 0..1.
        @param maximumLength Ignored, as it is on the automatable tier: the formatter produces a
                             number of a known width and has nothing to trim.
    */
    [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override;

    /** Maps a plain value into 0..1 over the entry's declared range. @param plain Plain units. */
    [[nodiscard]] float convertTo0to1(float plain) const override;

    /** This element's current value, mapped to 0..1. */
    [[nodiscard]] float getValue() const override;

    /** What this element was materialised with, mapped to 0..1. */
    [[nodiscard]] float getDefaultValue() const override;

    /** The entry's ID, the same for every element of the array. */
    [[nodiscard]] juce::String getStorageId() const override;

    /** Does nothing: there is no host parameter here to open a gesture with. */
    void beginChangeGesture() override;

    /**
        Writes `normalised` back through DomainStateRegistry::set(), the one write path.

        The registry clamps to the entry's range, so an out-of-range value is stored at the bound
        rather than refused. A Kind::Int entry or a setWholeNumbers() adapter is snapped to a whole
        number first.
    */
    void setValueNotifyingHost(float normalised) override;

    /** Does nothing. @see beginChangeGesture */
    void endChangeGesture() override;

    //==============================================================================
    /** Adds `listener`, registering this adapter's watch if it is the first. */
    void addChangeListener(EditableParameter::Listener* listener) override;

    /** Removes `listener`, dropping the watch once the last one goes. */
    void removeChangeListener(EditableParameter::Listener* listener) override;

private:
    /**
        What the watch calls: announces a change unless this adapter is the one that made it.

        Self-suppression cannot work the way it does on the APVTS adapter, where the callback arrives
        inside the write and a flag covers it. Here the callback arrives on a later tick, by which
        time any flag would be clear -- so the version the write produced is remembered instead, and
        a tick still reporting that version is this adapter's own echo.
    */
    void handleEntryChanged();

    DomainStateRegistry& registry;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle handle;
    int element;

    // Zero on every adapter but one over a strided entry whose lanes differ in meaning.
    int lane = 0;

    // Unset on every adapter whose entry declares a range its lane actually wants. See
    // setDisplayRange() for the one that does not.
    std::optional<juce::Range<float>> displayRange;

    bool stepsWhole = false;

    // One on every adapter but a skewed control's.
    float skewFactor = 1.0f;

    juce::String name;
    ParameterFormats::Unit unit;
    int decimals;

    // Empty on every adapter but the one over an index entry. Checked per call rather than branched
    // on at construction, because a std::function is cheap to test and the alternative is a second
    // virtual layer for one caller.
    TextFormatter textFormatter;

    juce::ListenerList<EditableParameter::Listener> listeners;

    // The entry version this adapter's own last write produced, and whether there is one to skip.
    // Cleared as soon as it has been used, so a second tick with no further write says nothing.
    std::uint32_t versionAfterOwnWrite = 0;
    bool hasUnreportedOwnWrite = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DomainStateEditableParameter)
};
