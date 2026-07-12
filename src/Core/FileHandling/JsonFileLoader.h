/*
  ==============================================================================

    JsonFileLoader.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

//==============================================================================
/*
    Shared stateless "read -> parse -> validate it's a JSON object" boilerplate used by every
    Manager's own load()/loadFromString(). Does not log -- failure-message wording stays
    Manager-specific (e.g. "ColorManager: ..." vs. "UserSettingsManager: ..."), so callers log
    their own std::nullopt case.
*/
class JsonFileLoader
{
public:
    // std::nullopt if the file doesn't exist, is empty, or doesn't parse to a JSON object.
    static std::optional<juce::var> loadObject(const juce::File& file);

    // std::nullopt if jsonText doesn't parse to a JSON object.
    static std::optional<juce::var> parseObject(const juce::String& jsonText);
};
