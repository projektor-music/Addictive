/*
  ==============================================================================

    PluginClipboard.h
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    The plugin's own clipboard: one copied item, shared by every editor in the process.

    The item is a ValueTree whose type names what kind of thing it is, so a paste target asks for
    its own kind and never receives another's. One slot rather than one per kind, because copying
    anything replaces what was copied before, as a system clipboard does. In process memory rather
    than on the system clipboard, so copying a harmonic bank never overwrites text the user copied.

    Message thread only.
*/
class PluginClipboard
{
public:
    /** The process-wide instance. */
    static PluginClipboard& getInstance();

    /** Replaces the clipboard's content with a copy of `content`, so later edits to the source do not reach it. */
    void set(const juce::ValueTree& content);

    /** A deep copy of the copied item when its type is `kind`, otherwise an invalid tree. */
    [[nodiscard]] juce::ValueTree get(const juce::Identifier& kind) const;

    /** Whether the copied item is of `kind`, which is what enables a Paste entry. */
    [[nodiscard]] bool holds(const juce::Identifier& kind) const;

private:
    PluginClipboard() = default;

    // Held as text rather than as a ValueTree, so a process-lifetime static owns nothing JUCE's leak
    // detector counts and the exit order of statics cannot report a false leak.
    juce::String kindName;
    juce::String xml;

    JUCE_DECLARE_NON_COPYABLE(PluginClipboard)
};
