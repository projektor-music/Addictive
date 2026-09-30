/*
  ==============================================================================

    UserFolders.h
    Created: 30 Sep 2026 10:38:38pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/** Where the plugin keeps files the user makes and may want to find, share or hand-edit. */
class UserFolders
{
public:
    UserFolders() = delete;

    /** Documents/Addictive. */
    [[nodiscard]] static juce::File root()  { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Addictive"); }

    /** Documents/Addictive/Skins. */
    [[nodiscard]] static juce::File skins() { return root().getChildFile("Skins"); }

    /** Documents/Addictive/Logs. */
    [[nodiscard]] static juce::File logs()  { return root().getChildFile("Logs"); }
};
