/*
  ==============================================================================

    PresetSerializer.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Reads and writes a plugin state tree in two container flavors that share one underlying
    ValueTree/XML representation.

    The split is by consumer, not by content -- both paths serialize the identical tree:

    - Packed binary XML (savePacked/parsePacked/loadPacked) is the real, user-facing path: what the
      processor hands the host for session save and reload, and what presets use.
    - Plain-text XML (saveXmlFile/parseXmlFile/loadXmlFile) is for test fixtures only. It is readable
      and git-diffable, so a fixture can be hand-authored, reviewed, and diffed when a test breaks.

    Keeping one representation under two containers is what makes those fixtures trustworthy: a
    fixture exercises the same tree shape the host will load, so the readable format cannot drift from
    the real one.

    Each flavour comes in two forms. The ValueTree-taking ones are the primitives; the APVTS-taking
    ones are conveniences over them for the common case of a state tree that is exactly one APVTS's.
    The tree-taking forms exist because the saved state is no longer only an APVTS -- domain state is
    attached as a child node before packing -- so something has to serialize a tree that no single
    object owns.

    Every function is static and nothing here holds state: serialization is a pure transformation of
    a tree someone else owns.

    A binary property inside the tree survives both paths without an encoder here. JUCE writes one as
    a `base64:`-prefixed XML attribute and decodes it on the way back, so a packed blob is readable in
    a fixture as base64 text and returns as binary.

    What is stored is the raw normalised parameter tree plus whatever child nodes the caller attached,
    with no whole-preset version stamp and no section structure. So a preset carries no record of the
    parameter layout it was written against, and a parameter range change silently invalidates
    existing presets rather than being detected. The domain-state node stamps its own layout version,
    which closes half of that gap and is read by nothing yet.

    Loading is failure-tolerant. The tree-taking parse functions report failure by returning an
    invalid tree; the APVTS-taking load functions swallow it and leave the state untouched, with no
    return value and no log, so through those a corrupt preset is indistinguishable from one that
    loaded.
*/
class PresetSerializer
{
public:
    /**
        Serializes `state` into a freshly allocated block, ready to hand to a host.

        An invalid tree yields an empty block rather than asserting.
    */
    static juce::MemoryBlock savePacked(const juce::ValueTree& state);

    /**
        Serializes the APVTS's current state, as above.

        Takes a non-const reference only because JUCE's copyState() is non-const; nothing about the
        APVTS is modified. Use the tree-taking overload when anything is attached to the state beyond
        the APVTS's own parameters.
    */
    static juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState& apvts);

    /**
        The tree inside a block produced by savePacked(), or an invalid tree if it does not hold one.

        `data`/`sizeInBytes` are borrowed for the duration of the call only. Check the result with
        isValid(); there is no other failure channel.
    */
    static juce::ValueTree parsePacked(const void* data, int sizeInBytes);

    /**
        Replaces the APVTS's entire state from a block produced by savePacked().

        Whole-tree replace, not a merge: parameters absent from the data revert to whatever the
        incoming tree says. No-ops if the data does not yield XML, which is indistinguishable from
        success here -- parsePacked() is the form that can tell the caller.
    */
    static void loadPacked(juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes);

    /** Writes `state` as plain-text XML, overwriting `file`. Test fixtures only. */
    static void saveXmlFile(const juce::ValueTree& state, const juce::File& file);

    /** Writes the APVTS's current state as plain-text XML, as above. Test fixtures only. */
    static void saveXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);

    /** The tree in a plain-text XML file, or an invalid tree if it does not parse. Fixtures only. */
    static juce::ValueTree parseXmlFile(const juce::File& file);

    /** Whole-tree replace from a plain-text XML file; no-ops on a parse failure. Fixtures only. */
    static void loadXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);
};
