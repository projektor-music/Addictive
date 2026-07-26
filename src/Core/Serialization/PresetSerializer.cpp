/*
  ==============================================================================

    PresetSerializer.cpp

  ==============================================================================
*/

#include "PresetSerializer.h"

//==============================================================================

juce::MemoryBlock PresetSerializer::savePacked(juce::AudioProcessorValueTreeState& apvts)
{
    auto xml = apvts.copyState().createXml();

    juce::MemoryBlock destData;
    juce::AudioProcessor::copyXmlToBinary(*xml, destData);
    return destData;
}

void PresetSerializer::loadPacked(juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes)
{
    if (auto xml = juce::AudioProcessor::getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

void PresetSerializer::saveXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    auto xml = apvts.copyState().createXml();
    xml->writeTo(file);
}

void PresetSerializer::loadXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse(file))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
