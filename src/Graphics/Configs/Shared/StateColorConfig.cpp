/*
  ==============================================================================

    StateColorConfig.cpp
    Created: 9 Dec 2026 9:31:41am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "StateColorConfig.h"

//==============================================================================

const FieldTable<StateColorConfig>& StateColorConfig::describeFields()
{
    static const FieldTable<StateColorConfig> table {
        Fields::member("base", &StateColorConfig::base),
        Fields::accessor<StateColorConfig, ColorManager::Type>(
            "hover",
            [] (const StateColorConfig& config) { return config.resolve(State::Hover); },
            [] (StateColorConfig& config, const ColorManager::Type& type) { config.states[State::Hover] = type; }),
        Fields::accessor<StateColorConfig, ColorManager::Type>(
            "select",
            [] (const StateColorConfig& config) { return config.resolve(State::Select); },
            [] (StateColorConfig& config, const ColorManager::Type& type) { config.states[State::Select] = type; }),
    };

    return table;
}
