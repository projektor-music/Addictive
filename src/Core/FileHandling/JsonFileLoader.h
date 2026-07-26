/*
  ==============================================================================

    JsonFileLoader.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

//==============================================================================
/**
    The shared "read -> parse -> check it really is a JSON object" step behind every Manager's
    own load()/loadFromString().

    Stateless and all-static: there is nothing to construct, own, or keep alive.

    It deliberately never logs. Failure-message wording belongs to whoever owns the file
    format -- "ColorManager: ..." reads very differently from "UserSettingsManager: ..." --
    so a std::nullopt is returned bare and the caller writes its own message. Nothing here
    knows what the file was for.

    It also does not interpret content: only "this is a JSON object" is validated. Whether the
    expected keys are present is the caller's business.
*/
class JsonFileLoader
{
public:
    /**
        Reads a file and parses it.

        std::nullopt means one of three indistinguishable things: the file does not exist, it
        is empty, or its contents do not parse to a JSON object. Nothing is logged in any of
        those cases.
    */
    static std::optional<juce::var> loadObject(const juce::File& file);

    /** Same as loadObject() minus the file read. std::nullopt if the text is not a JSON object. */
    static std::optional<juce::var> parseObject(const juce::String& jsonText);
};
