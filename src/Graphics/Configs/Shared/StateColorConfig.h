/*
  ==============================================================================

    StateColorConfig.h
    Created: 3 Jul 2026 7:51:32pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <map>
#include <optional>

#include "Core/Managers/ColorManager.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    A named group of colors describing one visual role (e.g. "a button's background") across
    interaction states. base is mandatory and always present; any other state (Hover, Select, ...)
    is optional per role and silently falls back to base when not set for that role — there is no
    fallback chain between non-base states, so getHover() never falls back to getSelect() or
    vice versa, only ever straight to base.

    Adding a new interaction state to the project (a fourth possible value beyond Hover/Select) is
    a two-step, additive change confined to this file: add the enum value to State, then add its
    own get<State>() getter below (each getter is a one-line call to the private resolve()).
    Existing roles are unaffected — a role that never defines the new state simply keeps
    resolving it to base, with no change to its constructor call in ConfigFactory.cpp.

    Unlike other configs, StateColorConfig has no `resizable` field — it isn't a rendered
    element with its own bounds, just a color lookup.

    Every getter (getBase(), getHover(), getSelect()) is guaranteed to always return a real,
    usable ColorManager::Type — never a missing/sentinel value. Callers never need their own
    fallback or presence-checking logic on top of these getters; the fallback-to-base resolution
    happens entirely inside this class (see resolve()).
*/
class StateColorConfig
{
public:
    /**
        The interaction moments a role can define a distinct colour for. The resting state is
        deliberately absent: it is `base`, which is mandatory rather than optional.

        Adding a fourth state is an additive change confined to this file -- add the enumerator,
        then add its one-line get<State>() getter. Roles that never define it keep resolving it
        to base, so no existing constructor call has to change.
    */
    enum class State
    {
        Hover,
        Select,
    };

    /**
        @param base   Color for the resting/default state. Always present.
        @param states Map of any other states this role defines a color for. States left out of
                      the map resolve to base. Empty by default (single-state role).
    */
    explicit StateColorConfig(ColorManager::Type base, std::map<State, ColorManager::Type> states = {})
        : base(base), states(std::move(states))
    {
    }

    [[nodiscard]] ColorManager::Type getBase()   const { return base; }
    [[nodiscard]] ColorManager::Type getHover()  const { return resolve(State::Hover); }
    [[nodiscard]] ColorManager::Type getSelect() const { return resolve(State::Select); }

    /**
        Resolves this role's color for a given interaction state, folding in the ColorManager
        lookup so callers never need their own switch/fallback logic on top of these getters --
        std::nullopt means base; Hover/Select fall back to base the same way getHover()/
        getSelect() already do. This is the single shared implementation
        BaseInteractiveComponent and BaseInteractiveSliderComponent both call, so the real
        color-resolution logic is shared even where those two can't share one base class.

        @param state The interaction moment to resolve, or std::nullopt for the resting/base state.
    */
    [[nodiscard]] juce::Colour getColor(std::optional<State> state) const
    {
        return ColorManager::getInstance().get(state.has_value() ? resolve(*state) : base);
    }

    /**
        Equality on what this role resolves to, not on how it was written.

        The only config whose == is not `= default`, and deliberately so: a state absent from the
        map and a state set explicitly to base are the same role by this class's own contract, since
        the fallback to base *is* the design. A structural comparison would call those two unequal,
        and the map is private with no getter -- so a caller holding only the getters could never
        construct an object that compared equal to one built with an empty map.
    */
    bool operator==(const StateColorConfig& other) const
    {
        return base == other.base && getHover() == other.getHover() && getSelect() == other.getSelect();
    }

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<StateColorConfig>& describeFields()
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

private:
    /** The single fallback point: a state absent from the map resolves to base, never to another state. */
    [[nodiscard]] ColorManager::Type resolve(State state) const
    {
        const auto it = states.find(state);
        return it != states.end() ? it->second : base;
    }

    ColorManager::Type base;
    std::map<State, ColorManager::Type> states;
};

