/*
  ==============================================================================

    PresetSerializer.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Reads and writes an AudioProcessorValueTreeState's state in two container flavors that
    share one underlying ValueTree/XML representation.

    The split is by consumer, not by content -- both paths serialize the identical
    apvts.copyState() tree:

    - Packed binary XML (savePacked/loadPacked) is the real, user-facing path: what the
      processor hands the host for session save and reload, and what presets use.
    - Plain-text XML (saveXmlFile/loadXmlFile) is for test fixtures only. It is readable and
      git-diffable, so a fixture can be hand-authored, reviewed, and diffed when a test breaks.

    Keeping one representation under two containers is what makes those fixtures trustworthy: a
    fixture exercises the same tree shape the host will load, so the readable format cannot
    drift from the real one.

    All four functions are static and nothing here holds state -- serialization is a pure
    transformation of an APVTS someone else owns.

    What is stored is the raw normalised parameter tree, with no version stamp and no section
    structure. So a preset carries no record of the layout it was written against, and a
    parameter range change silently invalidates existing presets rather than being detected.

    Loading is failure-tolerant and completely silent: unparseable input leaves the state
    untouched, with no return value and no log. A corrupt preset is indistinguishable from one
    that loaded.
*/
class PresetSerializer
{
public:
    /**
        Serializes the current state into a freshly allocated block, ready to hand to a host.

        Takes a non-const reference only because JUCE's copyState() is non-const; nothing about
        the APVTS is modified.
    */
    static juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState& apvts);

    /**
        Replaces the APVTS's entire state from a block produced by savePacked().

        `data`/`sizeInBytes` are borrowed for the duration of the call only. Whole-tree replace,
        not a merge: parameters absent from the data revert to whatever the incoming tree says.
        No-ops if the data does not yield XML.
    */
    static void loadPacked(juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes);

    /** Writes the same tree as plain-text XML, overwriting `file`. Test fixtures only. */
    static void saveXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);

    /** Whole-tree replace from a plain-text XML file; no-ops on a parse failure. Fixtures only. */
    static void loadXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);
};
