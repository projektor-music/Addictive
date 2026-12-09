/*
  ==============================================================================

    GeneratorListConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorListConfig.h"

//==============================================================================

const FieldTable<GeneratorListConfig>& GeneratorListConfig::describeFields()
{
    static const FieldTable<GeneratorListConfig> table {
        Fields::member("addSlotKey", &GeneratorListConfig::addSlotKey),
        Fields::member("generatorGap", &GeneratorListConfig::generatorGap),
        Fields::member("addSlotHeight", &GeneratorListConfig::addSlotHeight),
    };

    return table;
}

const FieldTable<GeneratorAddSlotConfig>& GeneratorAddSlotConfig::describeFields()
{
    static const FieldTable<GeneratorAddSlotConfig> table {
        Fields::member("insertSlotKey", &GeneratorAddSlotConfig::insertSlotKey),
    };

    return table;
}
