/*
  ==============================================================================

    PresetSerializer.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
    Reads and writes an AudioProcessorValueTreeState's state as either of two
    container flavors, sharing the same underlying ValueTree/XML representation:

    - Packed binary XML (savePacked/loadPacked) — real, user-facing persistence:
      what PluginProcessor::getStateInformation/setStateInformation hand to the
      host for session save/reload, and what factory/user-saved presets use.
    - Plain-text XML (saveXmlFile/loadXmlFile) — test fixtures only. Readable
      and git-diffable, so a developer can hand-author or review them.
*/
class PresetSerializer
{
public:
    static juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState& apvts);
    static void loadPacked(juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes);

    static void saveXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);
    static void loadXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file);
};
