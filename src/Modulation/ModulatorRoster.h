/*
  ==============================================================================

    ModulatorRoster.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================
/**
    Which modulators the patch holds: the one writer of the order entry, and the one place a modulator is added or removed.

    Threading: message thread only, except seedLegacyOrder(), which runs wherever a load runs.

    Ownership & lifetime: holds all three references, which must outlive it.
*/
class ModulatorRoster
{
public:
    enum class Type { Lfo, Envelope, ModWheel };

    /** Resolves the order entry; all three references must outlive this. */
    ModulatorRoster(ModulationRouter& router, ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** The modulators held, in creation order. */
    [[nodiscard]] std::vector<ModulationSourceId> getOrder() const;

    /** Whether `source` is held; the amp envelope always is. */
    [[nodiscard]] bool contains(ModulationSourceId source) const;

    /** How many of `type` are held. */
    [[nodiscard]] int countOf(Type type) const;

    /** Whether another `type` fits under its cap. */
    [[nodiscard]] bool canAdd(Type type) const;

    /** Adds `type` at its lowest free number with default settings; None at its cap. */
    ModulationSourceId add(Type type);

    /** Removes `source` and every assignment from it or onto its own values; the amp envelope is refused. */
    void remove(ModulationSourceId source);

    /** How many assignments remove() would take with it. */
    [[nodiscard]] int assignmentCount(ModulationSourceId source) const;

    /** Removes every assignment from, or onto the values of, a modulator not held. */
    void dropOrphans();

    /** Lists LFO 1 and the wheel when `state` was saved before the order entry existed. */
    void seedLegacyOrder(const juce::ValueTree& state);

    /** The order entry, for a surface watching it. */
    [[nodiscard]] DomainStateRegistry::Handle getOrderHandle() const noexcept { return orderEntry; }

    /** What `source` is called on a card. */
    [[nodiscard]] static juce::String nameOf(ModulationSourceId source);

    /** Which type `source` is; only meaningful for a listable source. */
    [[nodiscard]] static Type typeOf(ModulationSourceId source);

private:
    /** Every value `source` owns as a modulation target. */
    [[nodiscard]] static std::vector<ModTarget> ownTargets(ModulationSourceId source);

    /** Returns `source`'s parameters and entries to their defaults, leaving the wheel's own position alone. */
    void resetInstance(ModulationSourceId source);

    /** Removes every assignment from `source` and onto ownTargets(`source`). */
    void clearAssignments(ModulationSourceId source);

    ModulationRouter& router;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle orderEntry;
};
