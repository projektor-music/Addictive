/*
  ==============================================================================

    StateTransfer.h
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <utility>
#include <vector>

#include "Modulation/ModulationTargets.h"

class DomainStateRegistry;
class ModulationRouter;
class ParameterRegistry;

//==============================================================================
/**
    Copies one object's settings and modulation onto another object of the same type, for the copy and
    paste every card's menu offers.

    An object is described by a Layout: its parameters and domain-state values as positional lists, so
    two objects of one type match value for value, and its modulation targets as local indices, so an
    assignment moves from one object's control to the same control on the other.

    Message thread only, since it writes parameters and assignments.
*/
namespace StateTransfer
{
    /** One object's owned state, listed in an order every object of its type shares. */
    struct Layout
    {
        /** Parameters, by ID. */
        juce::StringArray parameterIds;

        /** Domain-state entries copied whole, every element and lane plus the active count. */
        juce::StringArray wholeEntryIds;

        /** Single elements of shared entries, every lane: (entry ID, element). */
        std::vector<std::pair<juce::String, int>> entryElements;

        /** The target's index within this object, or -1 for a target the object does not own; null owns none. */
        std::function<int(ModTarget)> localTargetOf;

        /** The object's target at local index `index`; the inverse of localTargetOf. */
        std::function<ModTarget(int)> targetAt;

        /** The object as a modulator, whose outgoing assignments travel with it, or None. */
        ModulationSourceId source = ModulationSourceId::None;
    };

    /** The child holding captured settings, which a caller may fill from a preset target instead. */
    inline const juce::Identifier settingsNode { "SETTINGS" };

    /** The child holding captured modulation. */
    inline const juce::Identifier modulationNode { "MODULATION" };

    /** The layout's parameters and entries as a SETTINGS tree. */
    [[nodiscard]] juce::ValueTree captureSettings(const Layout& layout, ParameterRegistry& parameters,
                                                  const DomainStateRegistry& domainState);

    /** Writes a SETTINGS tree captured from an object of the same type onto `layout`'s object. */
    void applySettings(const juce::ValueTree& settings, const Layout& layout, ParameterRegistry& parameters,
                       DomainStateRegistry& domainState);

    /** Every assignment onto the object's targets and, for a modulator, every assignment it makes, as a MODULATION tree. */
    [[nodiscard]] juce::ValueTree captureModulation(const Layout& layout, const ModulationRouter& router);

    /**
        Replaces the modulation of `layout`'s object with a MODULATION tree captured from another of its type.

        The object's own incoming assignments, and its outgoing ones when it is a modulator, are removed first;
        an assignment the full assignment list has no room for is dropped.
    */
    void applyModulation(const juce::ValueTree& modulation, const Layout& layout, ModulationRouter& router,
                         DomainStateRegistry& domainState);

    /** Generator `generator`'s targets, for its modulation; its settings travel through its preset target. */
    [[nodiscard]] Layout generatorLayout(int generator);

    /** Effect `slot`'s parameter targets, for its modulation; its settings travel through its preset target. */
    [[nodiscard]] Layout effectLayout(int slot);

    /** Insert block `block` of generator `generator`: its parameters, depths, targets, phase cycles, options and curve. */
    [[nodiscard]] Layout insertLayout(int generator, int block);

    /** LFO `instance`: its rate, curve, timing and grid, and the assignments it makes. */
    [[nodiscard]] Layout lfoLayout(int instance);

    /** Added envelope `instance`: its eight parameters and the assignments it makes. */
    [[nodiscard]] Layout envelopeLayout(int instance);
}
