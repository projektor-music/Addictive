/*
  ==============================================================================

    GeneratorListConfig.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/** Layout data for a GeneratorListComponent. */
class GeneratorListConfig
{
public:
    /**
        @param addSlotKey    Key for the '+' slot.
        @param generatorGap  Pixels between two generators, and above the '+' slot.
        @param addSlotHeight The '+' slot's height in pixels.
    */
    GeneratorListConfig(ConfigKeys::GeneratorAddSlotType addSlotKey, int generatorGap, int addSlotHeight)
        : addSlotKey(addSlotKey), generatorGap(generatorGap), addSlotHeight(addSlotHeight)
    {
    }

    [[nodiscard]] ConfigKeys::GeneratorAddSlotType getAddSlotKey() const { return addSlotKey; }
    [[nodiscard]] int getGeneratorGap()  const { return generatorGap; }
    [[nodiscard]] int getAddSlotHeight() const { return addSlotHeight; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const GeneratorListConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<GeneratorListConfig>& describeFields()
    {
        static const FieldTable<GeneratorListConfig> table {
            Fields::member("addSlotKey", &GeneratorListConfig::addSlotKey),
            Fields::member("generatorGap", &GeneratorListConfig::generatorGap),
            Fields::member("addSlotHeight", &GeneratorListConfig::addSlotHeight),
        };

        return table;
    }

private:
    ConfigKeys::GeneratorAddSlotType addSlotKey;
    int generatorGap;
    int addSlotHeight;
};

//==============================================================================
/** Style data for a GeneratorAddSlotComponent. */
class GeneratorAddSlotConfig
{
public:
    /** @param insertSlotKey Key for the insert slot whose dummy square and picker the slot shares, as the modulator rack's '+' does. */
    explicit GeneratorAddSlotConfig(ConfigKeys::InsertSlotType insertSlotKey)
        : insertSlotKey(insertSlotKey)
    {
    }

    [[nodiscard]] ConfigKeys::InsertSlotType getInsertSlotKey() const { return insertSlotKey; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const GeneratorAddSlotConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<GeneratorAddSlotConfig>& describeFields()
    {
        static const FieldTable<GeneratorAddSlotConfig> table {
            Fields::member("insertSlotKey", &GeneratorAddSlotConfig::insertSlotKey),
        };

        return table;
    }

private:
    ConfigKeys::InsertSlotType insertSlotKey;
};
