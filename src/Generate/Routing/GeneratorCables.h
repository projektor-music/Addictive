/*
  ==============================================================================

    GeneratorCables.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"

//==============================================================================
/** The cables from generators to matrix slots: the one writer of mix_generator_cables. Message thread. */
class GeneratorCables
{
public:
    /** `domainState` must outlive this. */
    explicit GeneratorCables(DomainStateRegistry& domainState);

    /** Whether `generator` feeds `slot`. */
    [[nodiscard]] bool isConnected(int generator, int slot) const;

    /** Adds the cable; a cable already there stays as it is. */
    void connect(int generator, int slot);

    /** Removes the cable, if there is one. */
    void disconnect(int generator, int slot);

    /** Every slot `generator` feeds, ascending. */
    [[nodiscard]] std::vector<int> slotsOf(int generator) const;

    /** Every generator feeding `slot`, ascending. */
    [[nodiscard]] std::vector<int> generatorsOn(int slot) const;

    /** `generator` back to its one default cable. */
    void resetToDefault(int generator);

    /** Removes every cable of `generator`. */
    void clear(int generator);

    /** The cable entry, for a surface watching it. */
    [[nodiscard]] DomainStateRegistry::Handle getHandle() const noexcept { return entry; }

private:
    /** `generator`'s cable bits. */
    [[nodiscard]] int bitsOf(int generator) const;

    DomainStateRegistry& domainState;
    DomainStateRegistry::Handle entry;
};
