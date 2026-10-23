/*
  ==============================================================================

    PresetLibrary.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

//==============================================================================
/** One folder of preset files; every path it takes or returns is relative to that folder and '/'-separated. */
class PresetLibrary
{
public:
    static inline const juce::String extension { ".addictive" };

    /** userDocumentsDirectory/Addictive/Presets. */
    [[nodiscard]] static juce::File userRoot();

    /** `folderPath` is a target's getFolderPath(); tests pass a temporary `root`. */
    PresetLibrary(juce::File root, const juce::String& folderPath);

    /** The folder every relative path resolves against; it may not exist yet. */
    [[nodiscard]] juce::File getFolder() const;

    /**
        Every preset file, depth first: a folder's sub-folders before its files, each sorted case-insensitively.

        Empty when the folder does not exist.
    */
    [[nodiscard]] juce::StringArray list() const;

    /** The file `relativePath` names, whether or not it exists. */
    [[nodiscard]] juce::File fileFor(const juce::String& relativePath) const;

    /** `file`'s path relative to the folder, '/'-separated. */
    [[nodiscard]] juce::String relativePathOf(const juce::File& file) const;

    /** The file name without folder or extension. */
    [[nodiscard]] static juce::String displayNameOf(const juce::String& relativePath);

    /**
        A path in `subFolder` named after `name` that no file uses yet.

        The name is trimmed and made legal with File::createLegalFileName(), an empty result becomes
        "Untitled", and a taken name gains " 2", " 3" and so on.
    */
    [[nodiscard]] juce::String uniquePath(const juce::String& subFolder, const juce::String& name) const;

    /** The sub-folder part of `relativePath`, empty at the root. */
    [[nodiscard]] static juce::String folderOf(const juce::String& relativePath);

    /**
        The path `direction` steps (+1 or -1) from `current` in list() order, wrapping at both ends.

        A `current` not in the list steps to the first entry going forward and the last going back;
        an empty library returns an empty string.
    */
    [[nodiscard]] juce::String step(const juce::String& current, int direction) const;

    /** Creates missing folders and writes PresetSerializer::savePacked(state); false on failure. */
    bool write(const juce::String& relativePath, const juce::ValueTree& state) const;

    /** PresetSerializer::parsePacked() of the file's bytes; invalid when missing or unreadable. */
    [[nodiscard]] juce::ValueTree read(const juce::String& relativePath) const;

    /** Moves the file to uniquePath(folderOf(path), newName); the new path, or empty on failure. */
    [[nodiscard]] juce::String rename(const juce::String& relativePath, const juce::String& newName) const;

    /** Moves the file to the OS trash, so a delete is recoverable; false on failure. */
    bool remove(const juce::String& relativePath) const;

    /** Opens the OS file browser on the file, or on the folder when the path is empty or missing. */
    void reveal(const juce::String& relativePath) const;

private:
    juce::File folder;
};
