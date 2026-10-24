/*
  ==============================================================================

    UserSettingsManager.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

//==============================================================================
/**
    Owns user-scoped preferences -- settings that belong to the person rather than to a sound
    -- and persists them as a small JSON file.

    The dividing line is personal versus musical, and it is what separates this class from the
    preset system: oversamplingFactor is a machine/CPU preference, so a preset must not carry
    it even though a sound can be deliberately authored around one setting. Anything the user
    would expect to survive *changing presets* belongs here; everything else goes through
    PresetSerializer.

    One getter/setter pair per field rather than a bulk struct, so adding a preference is a
    local edit whether there are three of them or thirty.

    This is a store, not an actor. It owns and vends values; deciding to *apply* one is the
    caller's job -- the persisted editor size is restored by the editor's own constructor, not
    from here.

    Every field has a real default, never a sentinel, so the object is fully usable before any
    file is read and load() is always an override pass over valid state.

    Ownership: singleton held in a function-local static, so the reference getInstance()
    returns outlives every caller.

    Not synchronized. Nothing here locks, so concurrent access from two threads is unsafe.
*/
class UserSettingsManager
{
public:
    static UserSettingsManager& getInstance();

    /** A separate instance that is never loaded or written, holding every field's built-in default. */
    static const UserSettingsManager& getDefaults();

    UserSettingsManager(const UserSettingsManager&) = delete;
    UserSettingsManager& operator=(const UserSettingsManager&) = delete;

    /** The oversampling multiplier, as a bare integer. Unvalidated: any int is accepted. */
    int getOversamplingFactor() const;

    /** Stores the oversampling multiplier. No range check, and nothing is written to disk. */
    void setOversamplingFactor(int value);

    /** The distortion's own oversampling multiplier: 1, 2, 4, 8 or 16, default 4; read when a distortion prepares. */
    int getDistortionOversamplingFactor() const;

    /** Stores the distortion's multiplier; a value outside 1, 2, 4, 8, 16 stores 4. Nothing is written to disk. */
    void setDistortionOversamplingFactor(int value);

    /** Persisted editor width in pixels. Defaults to the 1300x700 reference width. */
    int getEditorWidth() const;

    /** Stores the editor width in pixels. Not clamped, and nothing is written to disk. */
    void setEditorWidth(int value);

    /** Persisted editor height in pixels. Defaults to the 1300x700 reference height. */
    int getEditorHeight() const;

    /** Stores the editor height in pixels. Not clamped, and nothing is written to disk. */
    void setEditorHeight(int value);

    /** The active skin's name without ".json", or empty for the built-in defaults. */
    [[nodiscard]] juce::String getActiveSkin() const;

    /** Stores the active skin's name; nothing is written to disk. */
    void setActiveSkin(const juce::String& name);

    /** Whether the console was open when last left; restored by the next editor. Defaults to false. */
    [[nodiscard]] bool isConsoleOpen() const;

    /** Stores whether the console is open; nothing is written to disk. */
    void setConsoleOpen(bool open);

    /** Whether the console lives in its own OS window rather than the editor. Defaults to true. */
    [[nodiscard]] bool isConsoleInOsWindow() const;

    /** Stores which host the console lives in; nothing is written to disk. */
    void setConsoleInOsWindow(bool inOsWindow);

    /** Whether the computer keyboard plays the keys in this wrapper; defaults to true standalone and false in a plugin. */
    [[nodiscard]] bool isQwertyNotesEnabled(bool standalone) const;

    /** Stores the computer-keyboard flag for one wrapper; nothing is written to disk. */
    void setQwertyNotesEnabled(bool standalone, bool enabled);

    /** Whether keyboard navigation mode is on in this wrapper; defaults to false in both. */
    [[nodiscard]] bool isKeyboardNavigationEnabled(bool standalone) const;

    /** Stores the keyboard-navigation flag for one wrapper; nothing is written to disk. */
    void setKeyboardNavigationEnabled(bool standalone, bool enabled);

    /** The manual's expertise level as 0 Beginner, 1 Advanced, 2 Expert; defaults to 0. */
    [[nodiscard]] int getManualLevel() const;

    /** Stores the manual level, clamped to 0..2; nothing is written to disk. */
    void setManualLevel(int level);

    /** Whether the manual viewer lives in its own OS window rather than the editor; defaults to false. */
    [[nodiscard]] bool isManualViewerInOsWindow() const;

    /** Stores which host the manual viewer lives in; nothing is written to disk. */
    void setManualViewerInOsWindow(bool inOsWindow);

    /**
        Overlays a settings file's values onto the current ones.

        A file that is absent, empty, or unparseable is not an error condition: it logs,
        returns false, and leaves every field exactly as it was -- deliberately
        indistinguishable from a fresh install that has never saved. A *partial* file behaves
        the same way key by key, overriding only what it actually contains.
    */
    bool load(const juce::File& file);

    /**
        Writes all fields as JSON, creating the parent directory if it does not exist.

        Creating the directory is done here rather than being required of the caller, because
        a fresh install has no settings folder yet. Returns whether the write succeeded. The
        file carries no version stamp, so an older build reading a newer file silently takes
        only the keys it recognises.
    */
    bool save(const juce::File& file) const;

private:
    UserSettingsManager() = default;

    int oversamplingFactor = 1;
    int distortionOversamplingFactor = 4;
    int editorWidth = Constants::width;
    int editorHeight = Constants::height;
    juce::String activeSkin;
    bool consoleOpen = false;
    bool consoleInOsWindow = true;
    bool qwertyNotesStandalone = true;
    bool qwertyNotesPlugin = false;
    bool keyboardNavigationStandalone = false;
    bool keyboardNavigationPlugin = false;
    int manualLevel = 0;
    bool manualViewerInOsWindow = false;
};
