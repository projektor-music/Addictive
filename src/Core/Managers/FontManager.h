/*
  ==============================================================================

    FontManager.h
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>
#include <memory>
#include <string>

//==============================================================================
/**
    The plugin's five font aliases, each backed by an .otf compiled into BinaryData, vended
    as ready juce::Font objects.

    Type names jobs -- Main, Header, Header_italic, Small, Icon -- not font families. Which
    physical face backs each alias is recorded in res/Fonts/FONTS.txt rather than in code,
    so swapping a face is a resource change. Nothing is read from disk: every face is
    embedded, so it resolves identically in every build config and once deployed, with no
    installation step and no missing-font fallback to reason about.

    Ownership: singleton held in a function-local static, so the reference getInstance()
    returns outlives every caller. juce::Font is a value type with a shared typeface behind
    it; get() hands back a copy.

    Not synchronized. The first get() populates the cache, so it mutates -- two threads
    calling it concurrently on a cold cache is unsafe.
*/
class FontManager
{
public:
    static FontManager& getInstance();

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    enum Type
    {
        Main,
        Header,
        Header_italic,
        Small,
        Icon,
        Mono
    };

    /** The alias names as strings, parallel to Type. Nothing in src/ reads this today. */
    const char* TypeStrings[6] = { "Main", "Header", "Header_italic", "Small", "Icon", "Mono" };

    /**
        Returns the font behind an alias.

        The first call populates all five aliases, so it is markedly more expensive than the
        rest -- creating a typeface is not free, which is why they are cached rather than
        rebuilt per use site. No explicit init call is needed or offered; laziness is the
        whole mechanism. A call after cleanup() re-populates the cache.
    */
    juce::Font get(Type type);

    /**
        Drops every cached font.

        This exists for teardown ordering rather than for memory: a singleton holding
        juce::Font objects can outlive JUCE's own graphics teardown, and calling this gives
        the host a defined point to release them instead of leaving it to static-destruction
        order. Safe to call more than once, and safe to call before anything is loaded.
    */
    void cleanup();

private:
    FontManager() = default;

    /** Builds all five typefaces from BinaryData. Assumes the cache is empty; overwrites. */
    void loadFonts();

    std::map<Type, juce::Font> fonts;

};

