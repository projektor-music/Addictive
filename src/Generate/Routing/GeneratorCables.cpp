/*
  ==============================================================================

    GeneratorCables.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorCables.h"

#include <cmath>

#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"

//==============================================================================

GeneratorCables::GeneratorCables(DomainStateRegistry& domainStateToUse)
    : domainState(domainStateToUse), entry(domainStateToUse.resolve(MixConfigs::generatorCablesID))
{
}

int GeneratorCables::bitsOf(const int generator) const
{
    return (int) std::lround(domainState.get(entry, generator));
}

bool GeneratorCables::isConnected(const int generator, const int slot) const
{
    return (bitsOf(generator) & (1 << slot)) != 0;
}

void GeneratorCables::connect(const int generator, const int slot)
{
    domainState.set(entry, generator, (float) (bitsOf(generator) | (1 << slot)));
}

void GeneratorCables::disconnect(const int generator, const int slot)
{
    domainState.set(entry, generator, (float) (bitsOf(generator) & ~(1 << slot)));
}

std::vector<int> GeneratorCables::slotsOf(const int generator) const
{
    std::vector<int> slots;

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        if (isConnected(generator, slot))
            slots.push_back(slot);

    return slots;
}

std::vector<int> GeneratorCables::generatorsOn(const int slot) const
{
    std::vector<int> generators;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (isConnected(generator, slot))
            generators.push_back(generator);

    return generators;
}

void GeneratorCables::resetToDefault(const int generator)
{
    domainState.set(entry, generator, domainState.getDefault(entry, generator));
}

void GeneratorCables::clear(const int generator)
{
    domainState.set(entry, generator, 0.0f);
}
