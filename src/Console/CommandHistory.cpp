/*
  ==============================================================================

    CommandHistory.cpp
    Created: 2 Oct 2026 8:44:41pm
    Author:  Projektor

  ==============================================================================
*/

#include "CommandHistory.h"

//==============================================================================

CommandHistory::CommandHistory(juce::StringArray& storage)
    : entries(storage)
{
}

void CommandHistory::add(const juce::String& line)
{
    cursor = -1;

    if (line.trim().isEmpty() || (! entries.isEmpty() && entries[entries.size() - 1] == line))
        return;

    entries.add(line);

    if (entries.size() > capacity)
        entries.removeRange(0, entries.size() - capacity);
}

std::optional<juce::String> CommandHistory::previous(const juce::String& currentLine)
{
    if (entries.isEmpty() || cursor == 0)
        return std::nullopt;

    if (cursor < 0)
    {
        unsentLine = currentLine;
        cursor = entries.size();
    }

    return entries[--cursor];
}

std::optional<juce::String> CommandHistory::next()
{
    if (cursor < 0)
        return std::nullopt;

    if (++cursor < entries.size())
        return entries[cursor];

    cursor = -1;
    return unsentLine;
}
