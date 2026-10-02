/*
  ==============================================================================

    CommandHistory.h
    Created: 2 Oct 2026 8:44:41pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>

//==============================================================================

/**
    Up/Down browsing over the lines a console has run, stored outside it so a rebuilt console keeps them.

    Message thread only.
*/
class CommandHistory
{
public:
    /** @param storage the processor's list, which must outlive this object. */
    explicit CommandHistory(juce::StringArray& storage);

    /** Records a run line, skipping an empty line and a repeat of the newest; keeps the newest `capacity` lines and stops browsing. */
    void add(const juce::String& line);

    /**
        The line before the one shown, or std::nullopt when already at the oldest.

        The first call of a browse remembers `currentLine`, the unsent text next() returns to.
    */
    [[nodiscard]] std::optional<juce::String> previous(const juce::String& currentLine);

    /** The line after the one shown, the remembered unsent text past the newest, or std::nullopt when not browsing. */
    [[nodiscard]] std::optional<juce::String> next();

    /** How many lines are kept. */
    static constexpr int capacity = 100;

private:
    juce::StringArray& entries;

    // Index into entries of the line shown, or -1 when not browsing.
    int cursor = -1;

    juce::String unsentLine;
};
