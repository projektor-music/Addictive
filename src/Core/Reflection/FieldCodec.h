/*
  ==============================================================================

    FieldCodec.h
    Created: 30 Sep 2026 10:20:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Reflection/EnumNames.h"

#include <array>
#include <cctype>
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

//==============================================================================

/**
    Converts one field type to and from text.

    Every specialisation provides:
        static juce::String typeName();
        static juce::String format(const T& value);
        static std::optional<T> parse(const juce::String& text);   // std::nullopt when the text is not a T
        static juce::StringArray choices();                         // every accepted text when the set is finite, empty otherwise

    parse() trims surrounding whitespace first, and format() then parse() gives back the same value
    exactly, which is what lets a skin or a console write a value back unchanged. There is no primary
    definition, so a config field of an unsupported type fails to compile.
*/
template <typename T>
struct FieldCodec;

/** The shared std::to_chars / std::from_chars pair every numeric codec is built on. */
struct NumberCodec
{
    NumberCodec() = delete;

    // Apple's libc++ has no floating-point std::from_chars, and its to_chars needs macOS 13.3.
#if defined(__cpp_lib_to_chars) && ! defined(__APPLE__)
    static constexpr bool floatCharconv = true;
#else
    static constexpr bool floatCharconv = false;
#endif

    /** `value` in its shortest form that reads back exactly; without floatCharconv, a float's shortest %g form that does. */
    template <typename Number>
    [[nodiscard]] static juce::String format(Number value)
    {
        if constexpr (std::is_floating_point_v<Number> && ! floatCharconv)
        {
            return formatThroughStream(value);
        }
        else
        {
            std::array<char, 64> buffer {};
            const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
            return juce::String(buffer.data(), (size_t) (result.ptr - buffer.data()));
        }
    }

    /** The number spelled by the whole of `text`, trimmed, or std::nullopt. */
    template <typename Number>
    [[nodiscard]] static std::optional<Number> parse(const juce::String& text)
    {
        const auto trimmed = text.trim().toStdString();

        if (trimmed.empty())
            return std::nullopt;

        if constexpr (std::is_floating_point_v<Number> && ! floatCharconv)
        {
            return parseThroughStream<Number>(trimmed);
        }
        else
        {
            Number value {};
            const auto* end = trimmed.data() + trimmed.size();
            const auto result = std::from_chars(trimmed.data(), end, value);

            if (result.ec != std::errc() || result.ptr != end)
                return std::nullopt;

            return value;
        }
    }

    /** format()'s floating-point path without floatCharconv: the fewest %g digits that parseThroughStream reads back exactly. */
    template <typename Number>
    [[nodiscard]] static juce::String formatThroughStream(Number value)
    {
        std::ostringstream stream;
        stream.imbue(std::locale::classic());

        for (int digits = 1; digits <= std::numeric_limits<Number>::max_digits10; ++digits)
        {
            stream.str({});
            stream << std::setprecision(digits) << value;

            if (parseThroughStream<Number>(stream.str()) == value)
                break;
        }

        return juce::String(stream.str());
    }

    /** parse()'s floating-point path without floatCharconv, refusing a leading plus sign as std::from_chars does. */
    template <typename Number>
    [[nodiscard]] static std::optional<Number> parseThroughStream(const std::string& text)
    {
        if (text.empty() || text.front() == '+' || std::isspace((unsigned char) text.front()))
            return std::nullopt;

        std::istringstream stream(text);
        stream.imbue(std::locale::classic());

        Number value {};
        stream >> value;

        if (stream.fail() || stream.peek() != std::char_traits<char>::eof())
            return std::nullopt;

        return value;
    }
};

/** Whole numbers, e.g. `-3`. */
template <>
struct FieldCodec<int>
{
    static juce::String typeName() { return "int"; }
    static juce::String format(const int& value) { return NumberCodec::format(value); }
    static std::optional<int> parse(const juce::String& text) { return NumberCodec::parse<int>(text); }
    static juce::StringArray choices() { return {}; }
};

/** Single-precision numbers in their shortest exact form, e.g. `0.1`. */
template <>
struct FieldCodec<float>
{
    static juce::String typeName() { return "float"; }
    static juce::String format(const float& value) { return NumberCodec::format(value); }
    static std::optional<float> parse(const juce::String& text) { return NumberCodec::parse<float>(text); }
    static juce::StringArray choices() { return {}; }
};

/** Double-precision numbers in their shortest exact form. */
template <>
struct FieldCodec<double>
{
    static juce::String typeName() { return "double"; }
    static juce::String format(const double& value) { return NumberCodec::format(value); }
    static std::optional<double> parse(const juce::String& text) { return NumberCodec::parse<double>(text); }
    static juce::StringArray choices() { return {}; }
};

/** `true` or `false`, nothing else. */
template <>
struct FieldCodec<bool>
{
    static juce::String typeName() { return "bool"; }
    static juce::String format(const bool& value) { return value ? "true" : "false"; }
    static juce::StringArray choices() { return { "true", "false" }; }

    static std::optional<bool> parse(const juce::String& text)
    {
        const auto trimmed = text.trim();

        if (trimmed == "true")
            return true;

        if (trimmed == "false")
            return false;

        return std::nullopt;
    }
};

/** Text, printed in double quotes and read with or without one surrounding pair. */
template <>
struct FieldCodec<juce::String>
{
    static juce::String typeName() { return "string"; }
    static juce::String format(const juce::String& value) { return "\"" + value + "\""; }
    static juce::StringArray choices() { return {}; }

    static std::optional<juce::String> parse(const juce::String& text)
    {
        const auto trimmed = text.trim();

        if (trimmed.length() >= 2 && trimmed.startsWithChar('"') && trimmed.endsWithChar('"'))
            return trimmed.substring(1, trimmed.length() - 1);

        return trimmed;
    }
};

/** `RRGGBB`, or `AARRGGBB` when not opaque, uppercase; read with an optional leading `#`. */
template <>
struct FieldCodec<juce::Colour>
{
    static juce::String typeName() { return "colour"; }
    static juce::StringArray choices() { return {}; }

    static juce::String format(const juce::Colour& value)
    {
        if (value.isOpaque())
            return juce::String::toHexString(value.getARGB() & 0x00FFFFFFu).paddedLeft('0', 6).toUpperCase();

        return juce::String::toHexString(value.getARGB()).paddedLeft('0', 8).toUpperCase();
    }

    static std::optional<juce::Colour> parse(const juce::String& text)
    {
        auto digits = text.trim();

        if (digits.startsWithChar('#'))
            digits = digits.substring(1);

        if ((digits.length() != 6 && digits.length() != 8) || ! digits.containsOnly("0123456789abcdefABCDEF"))
            return std::nullopt;

        const auto argb = (juce::uint32) digits.getHexValue32();
        return juce::Colour(digits.length() == 6 ? (argb | 0xFF000000u) : argb);
    }
};

/** A juce::Justification constant's name, or its integer flags when no name matches exactly. */
template <>
struct FieldCodec<juce::Justification>
{
    static juce::String typeName() { return "justification"; }

    static juce::StringArray choices()
    {
        juce::StringArray texts;

        for (const auto& entry : names())
            texts.add(entry.first);

        return texts;
    }

    static juce::String format(const juce::Justification& value)
    {
        for (const auto& [name, flags] : names())
            if (value.getFlags() == flags)
                return name;

        return juce::String(value.getFlags());
    }

    static std::optional<juce::Justification> parse(const juce::String& text)
    {
        const auto trimmed = text.trim();

        for (const auto& [name, flags] : names())
            if (trimmed == name)
                return juce::Justification(flags);

        if (const auto flags = NumberCodec::parse<int>(trimmed))
            return juce::Justification(*flags);

        return std::nullopt;
    }

private:
    /** Every named constant, spelled as juce::Justification spells it. */
    static const std::vector<std::pair<const char*, int>>& names()
    {
        static const std::vector<std::pair<const char*, int>> table {
            { "left",                  juce::Justification::left },
            { "right",                 juce::Justification::right },
            { "horizontallyCentred",   juce::Justification::horizontallyCentred },
            { "top",                   juce::Justification::top },
            { "bottom",                juce::Justification::bottom },
            { "verticallyCentred",     juce::Justification::verticallyCentred },
            { "horizontallyJustified", juce::Justification::horizontallyJustified },
            { "centred",               juce::Justification::centred },
            { "centredLeft",           juce::Justification::centredLeft },
            { "centredRight",          juce::Justification::centredRight },
            { "centredTop",            juce::Justification::centredTop },
            { "centredBottom",         juce::Justification::centredBottom },
            { "topLeft",               juce::Justification::topLeft },
            { "topRight",              juce::Justification::topRight },
            { "bottomLeft",            juce::Justification::bottomLeft },
            { "bottomRight",           juce::Justification::bottomRight },
        };

        return table;
    }
};

/** `[a, b, c]`; read with or without the brackets, and `[]` is empty. */
template <>
struct FieldCodec<std::vector<double>>
{
    static juce::String typeName() { return "list of numbers"; }
    static juce::StringArray choices() { return {}; }

    static juce::String format(const std::vector<double>& value)
    {
        juce::StringArray items;

        for (const auto number : value)
            items.add(FieldCodec<double>::format(number));

        return "[" + items.joinIntoString(", ") + "]";
    }

    static std::optional<std::vector<double>> parse(const juce::String& text)
    {
        auto inner = text.trim();
        const bool opens = inner.startsWithChar('[');
        const bool closes = inner.endsWithChar(']');

        if (opens != closes)
            return std::nullopt;

        if (opens)
            inner = inner.substring(1, inner.length() - 1).trim();

        std::vector<double> values;

        if (inner.isEmpty())
            return values;

        for (const auto& item : juce::StringArray::fromTokens(inner, ",", ""))
        {
            const auto number = FieldCodec<double>::parse(item);

            if (! number.has_value())
                return std::nullopt;

            values.push_back(*number);
        }

        return values;
    }
};

/** Any enum with a generated name table, spelled as in its declaration. */
template <ReflectedEnum Enum>
struct FieldCodec<Enum>
{
    static juce::String typeName() { return EnumNames::typeName<Enum>(); }
    static juce::String format(const Enum& value) { return EnumNames::toString(value); }
    static std::optional<Enum> parse(const juce::String& text) { return EnumNames::fromString<Enum>(text.trim()); }
    static juce::StringArray choices() { return EnumNames::allNames<Enum>(); }
};

/** `none`, or the inner type's text. */
template <typename T>
struct FieldCodec<std::optional<T>>
{
    static juce::String typeName() { return FieldCodec<T>::typeName() + " or none"; }

    static juce::StringArray choices()
    {
        auto texts = FieldCodec<T>::choices();
        texts.add("none");
        return texts;
    }

    static juce::String format(const std::optional<T>& value)
    {
        return value.has_value() ? FieldCodec<T>::format(*value) : juce::String("none");
    }

    static std::optional<std::optional<T>> parse(const juce::String& text)
    {
        if (text.trim() == "none")
            return std::optional<std::optional<T>>(std::in_place);

        if (auto inner = FieldCodec<T>::parse(text))
            return std::optional<T>(std::move(*inner));

        return std::nullopt;
    }
};
