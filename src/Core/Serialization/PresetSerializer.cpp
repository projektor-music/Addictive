/*
  ==============================================================================

    PresetSerializer.cpp

  ==============================================================================
*/

#include "PresetSerializer.h"

//==============================================================================

juce::MemoryBlock PresetSerializer::savePacked(const juce::ValueTree& state)
{
    juce::MemoryBlock destData;

    // createXml() returns nullptr for an invalid tree, and copyXmlToBinary takes a reference -- so
    // the check is what keeps a caller's empty tree from being a null dereference here.
    if (auto xml = state.createXml())
        juce::AudioProcessor::copyXmlToBinary(*xml, destData);

    return destData;
}

juce::MemoryBlock PresetSerializer::savePacked(juce::AudioProcessorValueTreeState& apvts)
{
    return savePacked(apvts.copyState());
}

juce::ValueTree PresetSerializer::parsePacked(const void* data, int sizeInBytes)
{
    if (auto xml = juce::AudioProcessor::getXmlFromBinary(data, sizeInBytes))
        return juce::ValueTree::fromXml(*xml);

    return {};
}

void PresetSerializer::loadPacked(juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes)
{
    auto state = parsePacked(data, sizeInBytes);

    if (state.isValid())
        apvts.replaceState(state);
}

void PresetSerializer::saveXmlFile(const juce::ValueTree& state, const juce::File& file)
{
    if (auto xml = state.createXml())
        xml->writeTo(file);
}

void PresetSerializer::saveXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    saveXmlFile(apvts.copyState(), file);
}

juce::ValueTree PresetSerializer::parseXmlFile(const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse(file))
        return juce::ValueTree::fromXml(*xml);

    return {};
}

void PresetSerializer::loadXmlFile(juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    auto state = parseXmlFile(file);

    if (state.isValid())
        apvts.replaceState(state);
}
