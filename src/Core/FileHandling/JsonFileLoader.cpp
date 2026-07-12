/*
  ==============================================================================

    JsonFileLoader.cpp

  ==============================================================================
*/

#include "JsonFileLoader.h"

//==============================================================================

std::optional<juce::var> JsonFileLoader::loadObject(const juce::File& file)
{
    if (!file.existsAsFile() || file.getSize() == 0)
        return std::nullopt;

    return parseObject(file.loadFileAsString());
}

std::optional<juce::var> JsonFileLoader::parseObject(const juce::String& jsonText)
{
    juce::var data = juce::JSON::parse(jsonText);

    if (!data.isObject())
        return std::nullopt;

    return data;
}
