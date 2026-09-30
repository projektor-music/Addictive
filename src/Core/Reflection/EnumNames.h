/*
  ==============================================================================

    EnumNames.h
    Created: 30 Sep 2026 10:16:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

//==============================================================================


#include <JuceHeader.h>

#include <optional>
#include <type_traits>

/** One enumerator and its source spelling. */
template <typename Enum>
struct EnumName
{
    Enum value;
    const char* name;
};

/**
    The name table of one reflected enum: a `typeName` and an `entries` array in declaration order.

    Specialised only by the generated header included below, and deliberately given no primary
    definition, so asking for the names of an enum the script does not read fails to compile.
*/
template <typename Enum>
struct EnumNameTable;

#include "Core/Reflection/Generated/EnumNames.generated.h"

/** An enum the generated header has a name table for. */
template <typename T>
concept ReflectedEnum = std::is_enum_v<T> && requires { EnumNameTable<T>::entries; };

/** Name ↔ value lookups over the generated tables. Names are exact and case-sensitive. */
class EnumNames
{
public:
    EnumNames() = delete;

    /** `value`'s source spelling, or an empty string for a value outside the table. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::String toString(Enum value);

    /** The enumerator spelled `name`, or std::nullopt. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static std::optional<Enum> fromString(const juce::String& name);

    /** Every enumerator's name, in declaration order. */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::StringArray allNames();

    /** The table's `typeName`, e.g. "EdgeType". */
    template <ReflectedEnum Enum>
    [[nodiscard]] static juce::String typeName();
};

template <ReflectedEnum Enum>
juce::String EnumNames::toString(Enum value)
{
    for (const auto& entry : EnumNameTable<Enum>::entries)
        if (entry.value == value)
            return entry.name;

    return {};
}

template <ReflectedEnum Enum>
std::optional<Enum> EnumNames::fromString(const juce::String& name)
{
    for (const auto& entry : EnumNameTable<Enum>::entries)
        if (name == entry.name)
            return entry.value;

    return std::nullopt;
}

template <ReflectedEnum Enum>
juce::StringArray EnumNames::allNames()
{
    juce::StringArray names;

    for (const auto& entry : EnumNameTable<Enum>::entries)
        names.add(entry.name);

    return names;
}

template <ReflectedEnum Enum>
juce::String EnumNames::typeName()
{
    return EnumNameTable<Enum>::typeName;
}
