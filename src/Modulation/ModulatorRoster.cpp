/*
  ==============================================================================

    ModulatorRoster.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulatorRoster.h"

#include <algorithm>
#include <cmath>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Modulation/Ahdsr/AhdsrBinding.h"

//==============================================================================

ModulatorRoster::ModulatorRoster(ModulationRouter& routerToUse, ParameterRegistry& registryToUse,
                                 DomainStateRegistry& domainStateToUse)
    : router(routerToUse), registry(registryToUse), domainState(domainStateToUse),
      orderEntry(domainStateToUse.resolve(DomainStateConfigs::modulatorOrderID))
{
}

std::vector<ModulationSourceId> ModulatorRoster::getOrder() const
{
    std::vector<ModulationSourceId> order;

    for (int index = 0; index < domainState.getActiveCount(orderEntry); ++index)
        order.push_back((ModulationSourceId) (int) std::lround(domainState.get(orderEntry, index)));

    return order;
}

bool ModulatorRoster::contains(const ModulationSourceId source) const
{
    if (source == ModulationSourceId::AmpEnv)
        return true;

    const auto order = getOrder();

    return std::find(order.begin(), order.end(), source) != order.end();
}

int ModulatorRoster::countOf(const Type type) const
{
    const auto order = getOrder();

    return (int) std::count_if(order.begin(), order.end(), [type](const ModulationSourceId source)
    {
        return typeOf(source) == type;
    });
}

bool ModulatorRoster::canAdd(const Type type) const
{
    return countOf(type) < (type == Type::ModWheel ? Constants::modWheelInstanceCap : Constants::modulatorInstanceCap);
}

ModulationSourceId ModulatorRoster::add(const Type type)
{
    if (! canAdd(type))
        return ModulationSourceId::None;

    auto source = ModulationSourceId::None;
    const int cap = type == Type::ModWheel ? Constants::modWheelInstanceCap : Constants::modulatorInstanceCap;

    // Walked downward, so the last free instance kept is the lowest.
    for (int instance = cap - 1; instance >= 0; --instance)
        if (const auto candidate = type == Type::Lfo        ? ModulationTargets::lfoSource(instance)
                                 : type == Type::Envelope   ? ModulationTargets::envelopeSource(instance)
                                                            : ModulationTargets::modWheelSource(instance);
            ! contains(candidate))
            source = candidate;

    resetInstance(source);

    // The element first and the count last, so the audio thread sees a new modulator whole or not at all.
    const int count = domainState.getActiveCount(orderEntry);

    domainState.set(orderEntry, count, (float) (int) source);
    domainState.setActiveCount(orderEntry, count + 1);

    return source;
}

void ModulatorRoster::remove(const ModulationSourceId source)
{
    if (source == ModulationSourceId::AmpEnv)
        return;

    const auto order = getOrder();
    const auto found = std::find(order.begin(), order.end(), source);

    if (found == order.end())
        return;

    clearAssignments(source);

    // The count first, so the audio thread only ever walks a shorter list rather than one mid-shuffle.
    const int count = (int) order.size();

    domainState.setActiveCount(orderEntry, count - 1);

    for (int slot = (int) (found - order.begin()); slot + 1 < count; ++slot)
        domainState.set(orderEntry, slot, (float) (int) order[(size_t) slot + 1]);

    domainState.set(orderEntry, count - 1, 0.0f);
}

int ModulatorRoster::assignmentCount(const ModulationSourceId source) const
{
    const auto own = ownTargets(source);
    int total = 0;

    for (int index = 0; index < router.getAssignmentCount(); ++index)
    {
        const auto info = router.getAssignment(index);
        const auto base = ModulationTargets::baseTargetOf(info.target);

        if (info.source == source || std::find(own.begin(), own.end(), base) != own.end())
            ++total;
    }

    return total;
}

void ModulatorRoster::dropOrphans()
{
    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
        for (const auto source : { ModulationTargets::lfoSource(instance), ModulationTargets::envelopeSource(instance) })
            if (! contains(source))
                clearAssignments(source);

    for (int instance = 0; instance < Constants::modWheelInstanceCap; ++instance)
        if (const auto wheel = ModulationTargets::modWheelSource(instance); ! contains(wheel))
            clearAssignments(wheel);
}

void ModulatorRoster::seedLegacyOrder(const juce::ValueTree& state)
{
    if (domainState.hasEntryIn(state, orderEntry))
        return;

    domainState.set(orderEntry, 0, (float) (int) ModulationSourceId::Lfo1);
    domainState.set(orderEntry, 1, (float) (int) ModulationSourceId::ModWheel);
    domainState.setActiveCount(orderEntry, 2);
}

juce::String ModulatorRoster::nameOf(const ModulationSourceId source)
{
    if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
        return "LFO " + juce::String(lfo + 1);

    if (const int envelope = ModulationTargets::envelopeInstanceOf(source); envelope >= 0)
        return "Env " + juce::String(envelope + 1);

    return "Mod Wheel " + juce::String(ModulationTargets::modWheelInstanceOf(source) + 1);
}

ModulatorRoster::Type ModulatorRoster::typeOf(const ModulationSourceId source)
{
    if (ModulationTargets::lfoInstanceOf(source) >= 0)
        return Type::Lfo;

    return ModulationTargets::envelopeInstanceOf(source) >= 0 ? Type::Envelope : Type::ModWheel;
}

std::vector<ModTarget> ModulatorRoster::ownTargets(const ModulationSourceId source)
{
    std::vector<ModTarget> targets;

    if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
    {
        targets.push_back(ModulationTargets::lfoTarget(lfo, ModulationTargets::lfoRateOffset));
        targets.push_back(ModulationTargets::lfoTarget(lfo, ModulationTargets::lfoTimebaseOffset));
    }

    if (const int envelope = ModulationTargets::envelopeInstanceOf(source); envelope >= 0)
        for (int offset = 0; offset < ModulationTargets::envOffsetCount; ++offset)
            targets.push_back(ModulationTargets::envelopeTarget(envelope, offset));

    return targets;
}

void ModulatorRoster::resetInstance(const ModulationSourceId source)
{
    auto& apvts = registry.getAudioProcessorValueTreeState();

    const auto resetParameter = [&apvts](const juce::String& id)
    {
        if (auto* parameter = apvts.getParameter(id))
            parameter->setValueNotifyingHost(parameter->getDefaultValue());
    };

    if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
    {
        resetParameter(ParameterConfigs::lfoRateID(lfo));

        for (const auto& id : { DomainStateConfigs::lfoCurveID(lfo), DomainStateConfigs::lfoTimebaseID(lfo),
                                DomainStateConfigs::lfoTriggerID(lfo), DomainStateConfigs::lfoDivisionID(lfo),
                                DomainStateConfigs::lfoGridXID(lfo), DomainStateConfigs::lfoGridYID(lfo),
                                DomainStateConfigs::lfoSnapID(lfo) })
            domainState.resetToDefault(domainState.resolve(id));
    }
    else if (const int envelope = ModulationTargets::envelopeInstanceOf(source); envelope >= 0)
    {
        for (const auto& id : AhdsrBinding::envelope(envelope).parameterIds)
            resetParameter(id);
    }
    else
    {
        domainState.resetToDefault(domainState.resolve(DomainStateConfigs::modWheelCurveID(ModulationTargets::modWheelInstanceOf(source))));
    }
}

void ModulatorRoster::clearAssignments(const ModulationSourceId source)
{
    const auto firstFrom = [this, source]
    {
        for (int index = 0; index < router.getAssignmentCount(); ++index)
            if (router.getAssignment(index).source == source)
                return index;

        return -1;
    };

    // Searched afresh each time, because removeAssignment()'s cascade can move every later index.
    for (int index = firstFrom(); index >= 0; index = firstFrom())
        router.removeAssignment(index);

    for (const auto target : ownTargets(source))
        router.removeAllAssignmentsOn(target);
}
