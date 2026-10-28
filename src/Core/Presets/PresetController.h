/*
  ==============================================================================

    PresetController.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Presets/PresetLibrary.h"
#include "Core/Presets/PresetSession.h"

#include <vector>

class PresetTarget;

//==============================================================================
/** Every preset-browser action for one target; message thread; `target` and `session` must outlive it. */
class PresetController
{
public:
    /** `sessionKey` names this browser's entry in `session`. */
    PresetController(PresetTarget& target, PresetLibrary library, PresetSession& session, juce::String sessionKey);

    /** The folder this browser's files live in. */
    [[nodiscard]] const PresetLibrary& getLibrary() const noexcept;

    /** The preset this browser currently shows. */
    [[nodiscard]] PresetSession::Entry getCurrent() const;

    /** Whether the owned values differ from the session's snapshot; without one, an Init entry compares against the defaults and a file entry reads as modified. */
    [[nodiscard]] bool isModified();

    /** Reads, checks and applies `relativePath`, then records it clean; false and a warning on refusal. */
    bool load(const juce::String& relativePath);

    /** Resets the target, records "Init" clean, and logs "Init preset loaded" at Info. */
    void loadInit();

    /** load(getLibrary().step(current, direction)); false on an empty library. */
    bool step(int direction);

    /** Overwrites the current file; false, writing nothing, when no file backs the state. */
    bool save();

    /** Writes a new file named `name` in the current file's folder, or the root, and makes it current. */
    bool saveAs(const juce::String& name);

    /** Renames the current file, keeping whether it is modified; false when no file backs the state. */
    bool rename(const juce::String& newName);

    /** Trashes the current file and records "Untitled" clean with no path; false when no file backs the state. */
    bool remove();

    /** Opens the OS file browser on the current file, or on the library folder when no file backs the state. */
    void reveal() const;

private:
    /** Stores `entry` under the key and snapshots the current values as clean. */
    void markClean(PresetSession::Entry entry);

    PresetTarget& target;
    PresetLibrary library;
    PresetSession& session;
    const juce::String sessionKey;

    // Reused by isModified() so a poll allocates only when the owned value count grows.
    std::vector<float> scratch;
};
