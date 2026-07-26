/*
  ==============================================================================

    ColorManager.h
    Created: 26 Oct 2025 7:29:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>

//==============================================================================
/**
    The plugin's colour palette -- a Type -> juce::Colour map -- and the loading half of
    the skin system.

    Type names are semantic roles (Background_1, Text_header, Selected), never literal
    colours. That is what makes skinning possible: a skin re-points a role, and every
    widget that asked for that role follows without knowing anything changed.

    Call order: the constructor populates every role with a default, so the palette is
    complete and correct before any skin is read. load()/loadFromString() are therefore
    always an override pass over a valid palette, never an initialization -- a partial or
    malformed skin degrades to "some roles overridden, the rest at their defaults" rather
    than to a broken UI.

    Ownership: singleton held in a function-local static, so the reference getInstance()
    returns outlives every caller. juce::Colour is a value type; get() hands back a copy.

    Not synchronized. get(), set() and both load functions touch colorMap without a lock,
    and get() can insert into it, so calling from two threads concurrently is unsafe.
*/
class ColorManager
{
public:
    static ColorManager& getInstance();

    ColorManager(const ColorManager&) = delete;
    ColorManager& operator=(const ColorManager&) = delete;

    /**
        The palette roles.

        Adding an enumerator means adding it in two more places: the default palette in
        ColorManager's constructor, and the colour-name map applyGraphicsObject() imports
        skins through. Neither is checkable by the compiler -- a missing default makes
        get() silently vend fully transparent, and a missing name silently drops that
        role's override from every skin file.
    */
    enum Type
    {
        Background_1,
        Background_2,
        Background_3,
        Background_popup,
        Text_header,
        Text_main,
        Text_alt,
        Foreground_1,
        Foreground_2,
        Foreground_3,
        Selected,
        Black,
        White,
        Color_1,
        Textfield,
        Transparent,       // alpha-0. Points a color field at this to mean "don't draw."
    };

    /**
        Vends a role's current colour.

        A role missing from the map is inserted as a default-constructed juce::Colour --
        fully transparent, alpha 0 -- rather than reported. Harmless while the constructor
        populates every enumerator, which is the invariant Type's own block asks callers to
        keep.
    */
    juce::Colour get(Type type);

    /** Overrides one role for the lifetime of the plugin instance. Not persisted. */
    void set(Type type, juce::Colour color);

    /**
        Applies a skin file's colour overrides on top of the current palette.

        A file that is missing, empty, or unparseable leaves the palette entirely untouched
        and returns false, logging a ColorManager:-prefixed message. Roles the file does not
        mention keep whatever they held before the call.
    */
    bool load(const juce::File& file);

    /**
        Same override pass as load(), taking the JSON as text instead of a path.

        This is the path the default skin arrives through: it is compiled into the plugin
        binary, so it resolves identically in every build config and once deployed, where a
        file path would not.
    */
    bool loadFromString(const juce::String& jsonText);

    /**
        Unimplemented. Ignores the file and returns true, so a caller cannot yet distinguish
        "skin written" from "nothing happened". Skin saving is not built.
    */
    bool save(const juce::File& file);

private:
    /** Populates colorMap with a default for every Type, so no palette lookup can miss. */
    ColorManager();

    /**
        Walks Graphics -> Colours in a parsed skin and applies each recognised role.

        Colours are RRGGBB only: a value shorter than six hex characters is skipped with a
        warning, and there is no alpha channel in the skin format. Transparent is absent
        from the name map, so a skin cannot point any role at it. Unrecognised names are
        ignored silently. Returns false only if the Graphics or Colours section is missing
        or is not an object.
    */
    bool applyGraphicsObject(const juce::var& data);

    std::map<Type, juce::Colour> colorMap;
};
