/*
  ==============================================================================

    SkinManager.h
    Created: 30 Sep 2026 10:38:38pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <map>

//==============================================================================

/**
    Loads and saves skins: files holding the palette and config values that differ from the built-in defaults.

    The defaults are a snapshot of every ConfigRegistry path, taken after the embedded Default.json has been
    applied and before any user skin. A load always resets to that snapshot first, so a value the file does
    not mention goes back to its default instead of keeping the previous skin's.

    Every value goes through ConfigRegistry::set(), so a skin file is validated by the same codecs as a
    console write. Rejected entries are reported, never fatal.

    The skins folder holds a reference Default.json with every default value, installed when missing and never overwritten.

    Singleton, message thread only.
*/
class SkinManager
{
public:
    static SkinManager& getInstance();

    /** The name skin.load treats as the built-in defaults, and the reference file's name without ".json". */
    static constexpr const char* defaultSkinName = "Default";

    SkinManager(const SkinManager&) = delete;
    SkinManager& operator=(const SkinManager&) = delete;

    /** What a load did. */
    struct LoadResult
    {
        /** False when the file was missing or not a JSON object; nothing changed in that case. */
        bool readable = false;

        /** How many values were written. */
        int appliedCount = 0;

        /** One "<Colours or Configs path>: <reason>" line per refused entry. */
        juce::StringArray rejected;
    };

    /**
        The first call per process applies Default.json, captures the defaults, installs the reference skin, and loads `activeName`
        from `skinsFolder` if it is not empty; every later call does nothing.

        An unreadable active skin broadcasts a Warning and clears the active name. Called by every editor's
        constructor, so a second editor does not reset what the first one edited.
    */
    void initialiseOnce(const juce::File& skinsFolder, const juce::String& activeName);

    /** Snapshots every path's current value as the defaults. */
    void captureDefaults();

    /** Writes every path whose value differs from its captured default back to that default. */
    void resetToDefaults();

    /**
        Resets to the defaults, then applies `file`, and makes its name the active skin.

        An unreadable file changes nothing, including the active name.
    */
    LoadResult load(const juce::File& file);

    /** Applies a skin object on top of the current values, without resetting first. */
    LoadResult applyJson(const juce::var& skin);

    /**
        Writes buildDiff() to `file`, creating its folder, and makes its name the active skin.

        @returns whether the write succeeded.
    */
    bool save(const juce::File& file);

    /** The skin object holding every value that differs from its default. */
    [[nodiscard]] juce::var buildDiff() const;

    /** The skin object holding every value at its captured default; what the reference file holds. */
    [[nodiscard]] juce::var buildDefaults() const;

    /**
        Writes buildDefaults() to `file`, creating its folder, unless `file` already exists; never changes the active skin.

        @returns whether `file` exists afterwards.
    */
    bool installReferenceSkin(const juce::File& file);

    /** How many values differ from their defaults. */
    [[nodiscard]] int countChangedValues() const;

    [[nodiscard]] juce::String getActiveSkinName() const { return activeSkinName; }

    /** Names the active skin without loading anything; empty means the built-in defaults. */
    void setActiveSkinName(const juce::String& name);

    /** Every "*.json" in `skinsFolder`, without the extension, sorted. */
    [[nodiscard]] static juce::StringArray listSkinNames(const juce::File& skinsFolder);

private:
    SkinManager() = default;

    /** The skin object over every captured path: each current value that differs when `changedOnly`, else every default. */
    [[nodiscard]] juce::var buildSkin(bool changedOnly) const;

    /** Parses and writes one skin entry, counting it or recording why it was refused under `label`. */
    static void applyEntry(LoadResult& result, const juce::String& label, const juce::String& path,
                           const juce::var& value);

    // Dot-path -> the formatted value it had when the defaults were captured.
    std::map<juce::String, juce::String> defaults;

    juce::String activeSkinName;
    bool initialised = false;
};
