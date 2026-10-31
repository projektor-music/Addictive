/*
  ==============================================================================

    GeneratorRoster.cpp
    Created: 31 Oct 2026 2:48:59pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorRoster.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Util/Constants.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

GeneratorRoster::GeneratorRoster(ModulationRouter& routerToUse, ParameterRegistry& registryToUse,
                                 DomainStateRegistry& domainStateToUse)
    : router(routerToUse), registry(registryToUse), domainState(domainStateToUse),
      rosterEntry(domainStateToUse.resolve(DomainStateConfigs::generatorRosterID)),
      cables(domainStateToUse)
{
}

std::vector<int> GeneratorRoster::getHeld() const
{
    std::vector<int> held;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (contains(generator))
            held.push_back(generator);

    return held;
}

bool GeneratorRoster::contains(const int generator) const
{
    return isHeldAudio(generator);
}

bool GeneratorRoster::isHeldAudio(const int generator) const noexcept
{
    return domainState.get(rosterEntry, generator) > 0.5f;
}

bool GeneratorRoster::canAdd() const
{
    return (int) getHeld().size() < Constants::generatorSlotCount;
}

bool GeneratorRoster::canRemove(const int generator) const
{
    return contains(generator) && getHeld().size() > 1;
}

int GeneratorRoster::add(const Type)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        if (! contains(generator))
        {
            resetGenerator(generator);
            cables.resetToDefault(generator);

            // The reset first and the hold last, so the audio thread sees a new generator whole or not at all.
            domainState.set(rosterEntry, generator, 1.0f);

            return generator;
        }
    }

    return -1;
}

void GeneratorRoster::remove(const int generator)
{
    if (! canRemove(generator))
        return;

    resetGenerator(generator);

    for (const auto target : router.getBoundTargets())
        if (ModulationTargets::generatorOf(target) == generator)
            router.removeAllAssignmentsOn(target);

    cables.clear(generator);
    domainState.set(rosterEntry, generator, 0.0f);
}

int GeneratorRoster::assignmentCount(const int generator) const
{
    int total = 0;

    for (int index = 0; index < router.getAssignmentCount(); ++index)
        if (ModulationTargets::generatorOf(ModulationTargets::baseTargetOf(router.getAssignment(index).target)) == generator)
            ++total;

    return total;
}

void GeneratorRoster::resetGenerator(const int generator)
{
    const auto scope = oscillatorScope(generator);

    registry.resetScopeToDefault(scope);
    domainState.resetScopeToDefault(scope);
}
