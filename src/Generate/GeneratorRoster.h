/*
  ==============================================================================

    GeneratorRoster.h
    Created: 31 Oct 2026 2:48:59pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Routing/GeneratorCables.h"

#include "Modulation/ModulationRouter.h"

//==============================================================================
/** Which generators the patch holds: the one writer of generator_roster. Message thread, except `isHeldAudio()`. */
class GeneratorRoster
{
public:
    enum class Type { Overtone };

    /** All three references must outlive this. */
    GeneratorRoster(ModulationRouter& router, ParameterRegistry& registry, DomainStateRegistry& domainState);

    /** The 0-based generators held, ascending. */
    [[nodiscard]] std::vector<int> getHeld() const;

    /** Whether `generator` is held. */
    [[nodiscard]] bool contains(int generator) const;

    /** Whether `generator` is held, safe on the audio thread. */
    [[nodiscard]] bool isHeldAudio(int generator) const noexcept;

    /** Whether another generator fits. */
    [[nodiscard]] bool canAdd() const;

    /** Whether `generator` may go: it is held and is not the last. */
    [[nodiscard]] bool canRemove(int generator) const;

    /** Adds `type` at the lowest free slot with default settings; -1 at the cap. */
    int add(Type type);

    /** Resets `generator`, drops every assignment onto its values, and clears its hold; refused when `canRemove()` is false. */
    void remove(int generator);

    /** How many assignments remove() would take with it. */
    [[nodiscard]] int assignmentCount(int generator) const;

    /** The generators' cables into the matrix slots. */
    [[nodiscard]] GeneratorCables& getCables() noexcept { return cables; }

    /** The roster entry, for a surface watching it. */
    [[nodiscard]] DomainStateRegistry::Handle getHandle() const noexcept { return rosterEntry; }

private:
    /** Returns every parameter and entry of `generator`'s scope to its default. */
    void resetGenerator(int generator);

    ModulationRouter& router;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle rosterEntry;
    GeneratorCables cables;
};
