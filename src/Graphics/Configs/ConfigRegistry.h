/*
  ==============================================================================

    ConfigRegistry.h
    Created: 30 Sep 2026 10:31:52pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>
#include <vector>

//==============================================================================

class ConfigFactory;

/** A parsed address: a palette path leaves `field` empty. */
struct ConfigPath
{
    juce::String family;
    juce::String key;
    juce::String field;

    /** "Family.Key.field", or "Family.Key" for a palette path. */
    [[nodiscard]] juce::String toString() const;
};

/** The result of parsing a path: exactly one of the two is set. */
struct ConfigPathParse
{
    std::optional<ConfigPath> path;
    juce::String error;
};

/** The result of a write: on failure `error` says why and nothing changed. */
struct ConfigSetOutcome
{
    bool ok = false;
    juce::String error;
    juce::String oldValue;
    juce::String newValue;
};

/** What a partial path can become, one level deep. */
struct ConfigPathCompletion
{
    /** Full paths, without the "config." prefix, whose last segment starts with the partial's last segment. */
    juce::StringArray candidates;

    /** Whether the candidates are complete paths rather than a family or a key still needing a segment. */
    bool leaf = false;
};

/** One addressable family: a config type over its ConfigKeys enum, or the palette. */
class ConfigFamily
{
public:
    virtual ~ConfigFamily() = default;

    /** The config type's name without "Config", or "Color" for the palette. */
    [[nodiscard]] virtual juce::String getName() const = 0;

    /** Every key's name, in enum declaration order. */
    [[nodiscard]] virtual juce::StringArray getKeyNames() const = 0;

    /** Every field's name in table order; empty for the palette, whose keys are its values. */
    [[nodiscard]] virtual juce::StringArray getFieldNames() const = 0;

    /** The field's codec type name; `field` is ignored by the palette. */
    [[nodiscard]] virtual juce::String getTypeName(const juce::String& field) const = 0;

    /** The field's finite set of accepted texts, or empty; `field` is ignored by the palette. */
    [[nodiscard]] virtual juce::StringArray getValueChoices(const juce::String& field) const = 0;

    /** The formatted value, or std::nullopt for an unknown key or field. */
    [[nodiscard]] virtual std::optional<juce::String> getValue(const juce::String& key,
                                                               const juce::String& field) const = 0;

    /** Validates and writes one value through the owning manager's own setter. */
    virtual ConfigSetOutcome setValue(const juce::String& key, const juce::String& field,
                                      const juce::String& text) = 0;
};

/**
    Resolves dot-paths against every config family and the palette.

    Holds no values of its own: every read and write goes to ConfigFactory or ColorManager, so a write
    restyles every component using that key, in every open instance. It does not log and does not
    repaint; callers decide both.

    Singleton, message thread only, like the two managers it reads.
*/
class ConfigRegistry
{
public:
    static ConfigRegistry& getInstance();

    ConfigRegistry(const ConfigRegistry&) = delete;
    ConfigRegistry& operator=(const ConfigRegistry&) = delete;

    /**
        Parses "Family.Key.field", or "Color.Name" for the palette, naming the first segment that is wrong.

        Errors: "unknown family 'X'", "unknown key 'Y' in Header", "unknown field 'z' in Header",
        "Header paths are Header.<Key>.<field>", "Color paths are Color.<Name>".
    */
    [[nodiscard]] ConfigPathParse parsePath(const juce::String& text) const;

    /** The value at `path`, formatted, or std::nullopt when the path names nothing. */
    [[nodiscard]] std::optional<juce::String> get(const ConfigPath& path) const;

    /** Validates `text` as the field's type and bounds and writes it; nothing changes on failure. */
    ConfigSetOutcome set(const ConfigPath& path, const juce::String& text);

    /** The codec type name of the field at `path`, or an empty string when the path names nothing. */
    [[nodiscard]] juce::String getTypeName(const ConfigPath& path) const;

    /** The finite set of texts a write to `path` accepts, or empty when the set is open or the path names nothing. */
    [[nodiscard]] juce::StringArray getValueChoices(const ConfigPath& path) const;

    /** Every addressable path, family by family in registration order. */
    [[nodiscard]] juce::StringArray getAllPaths() const;

    /** Completes the last segment of `partialPath`, given that every earlier segment names something real. */
    [[nodiscard]] ConfigPathCompletion complete(const juce::String& partialPath) const;

    /** The family named `name`, or nullptr. */
    [[nodiscard]] const ConfigFamily* findFamily(const juce::String& name) const;

private:
    /** Registers every family below, the palette last. */
    ConfigRegistry();

    /** The mutable family named `name`, or nullptr. */
    [[nodiscard]] ConfigFamily* findMutableFamily(const juce::String& name);

    /** Registers one config family over its factory getter and setter. */
    template <typename Config, typename Key>
    void addFamily(const juce::String& name, const Config& (ConfigFactory::*getter)(Key),
                   void (ConfigFactory::*setter)(Key, const Config&));

    std::vector<std::unique_ptr<ConfigFamily>> families;
};
