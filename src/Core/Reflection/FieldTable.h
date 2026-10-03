/*
  ==============================================================================

    FieldTable.h
    Created: 30 Sep 2026 10:20:35pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Reflection/FieldCodec.h"

#include <functional>
#include <optional>
#include <type_traits>
#include <vector>

//==============================================================================

/** An inclusive range a numeric field's value must fall in. */
struct FieldBounds
{
    double min;
    double max;

    /** The range every size-like field takes: zero up to far more than any window. */
    [[nodiscard]] static constexpr FieldBounds nonNegative() noexcept { return { 0.0, 100000.0 }; }
};

/** One named field of `Config`: how to print it and how to write it from text. */
template <typename Config>
struct FieldDescriptor
{
    juce::String name;
    juce::String typeName;

    /** Every text parse() accepts when that set is finite, empty otherwise; what console completion offers after `=`. */
    juce::StringArray choices;

    std::function<juce::String(const Config&)> format;

    /**
        Parses `text` and, only if it is valid, stores it in the config.

        Fails with "expected <typeName>, got '<text>'" when the text does not parse, and with
        "<value> is outside <min>..<max>" when it breaks the field's bounds; the config is untouched on failure.
    */
    std::function<juce::Result(Config&, const juce::String&)> parse;
};

/** Every field of one config type, in declaration order. */
template <typename Config>
using FieldTable = std::vector<FieldDescriptor<Config>>;

/** Builders for field-table entries, and the one lookup over a table. */
class Fields
{
public:
    Fields() = delete;

    /**
        An entry reading and writing a data member directly.

        @param name    the field's name, exactly as the member is spelled.
        @param pointer the member.
        @param bounds  checked after parsing when T is arithmetic, or an optional of arithmetic holding a value;
                       ignored for every other type.
    */
    template <typename Config, typename T>
    [[nodiscard]] static FieldDescriptor<Config> member(const juce::String& name, T Config::* pointer,
                                                        std::optional<FieldBounds> bounds = std::nullopt);

    /**
        An entry for a value that is not a single data member; the template arguments are explicit.

        `get` reads the value from a config, `set` writes an already-validated value into one, and
        `bounds` behaves as it does for member().
    */
    template <typename Config, typename T>
    [[nodiscard]] static FieldDescriptor<Config> accessor(const juce::String& name,
                                                          std::function<T(const Config&)> get,
                                                          std::function<void(Config&, const T&)> set,
                                                          std::optional<FieldBounds> bounds = std::nullopt);

    /** The entry named `name`, or nullptr. */
    template <typename Config>
    [[nodiscard]] static const FieldDescriptor<Config>* find(const FieldTable<Config>& table,
                                                             const juce::String& name);

private:
    /** The number a bound is checked against, or std::nullopt when `value` is not bounded by its type. */
    template <typename T>
    [[nodiscard]] static std::optional<double> boundedNumber(const T& value);
};

template <typename Config, typename T>
FieldDescriptor<Config> Fields::member(const juce::String& name, T Config::* pointer,
                                       std::optional<FieldBounds> bounds)
{
    return accessor<Config, T>(name,
                               [pointer] (const Config& config) { return config.*pointer; },
                               [pointer] (Config& config, const T& value) { config.*pointer = value; },
                               bounds);
}

template <typename Config, typename T>
FieldDescriptor<Config> Fields::accessor(const juce::String& name,
                                         std::function<T(const Config&)> get,
                                         std::function<void(Config&, const T&)> set,
                                         std::optional<FieldBounds> bounds)
{
    FieldDescriptor<Config> descriptor;
    descriptor.name = name;
    descriptor.typeName = FieldCodec<T>::typeName();
    descriptor.choices = FieldCodec<T>::choices();

    descriptor.format = [get] (const Config& config) { return FieldCodec<T>::format(get(config)); };

    descriptor.parse = [set, bounds, typeName = descriptor.typeName] (Config& config, const juce::String& text)
    {
        const auto value = FieldCodec<T>::parse(text);

        if (! value.has_value())
            return juce::Result::fail("expected " + typeName + ", got '" + text.trim() + "'");

        if (const auto number = boundedNumber(*value); bounds.has_value() && number.has_value()
                                                       && (*number < bounds->min || *number > bounds->max))
        {
            return juce::Result::fail(FieldCodec<T>::format(*value) + " is outside "
                                      + FieldCodec<double>::format(bounds->min) + ".."
                                      + FieldCodec<double>::format(bounds->max));
        }

        set(config, *value);
        return juce::Result::ok();
    };

    return descriptor;
}

template <typename Config>
const FieldDescriptor<Config>* Fields::find(const FieldTable<Config>& table, const juce::String& name)
{
    for (const auto& descriptor : table)
        if (descriptor.name == name)
            return &descriptor;

    return nullptr;
}

template <typename T>
std::optional<double> Fields::boundedNumber(const T& value)
{
    if constexpr (std::is_arithmetic_v<T>)
    {
        return (double) value;
    }
    else if constexpr (requires { typename T::value_type; requires std::is_same_v<T, std::optional<typename T::value_type>>; })
    {
        if constexpr (std::is_arithmetic_v<typename T::value_type>)
            if (value.has_value())
                return (double) *value;

        return std::nullopt;
    }
    else
    {
        juce::ignoreUnused(value);
        return std::nullopt;
    }
}
