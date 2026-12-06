/*
  ==============================================================================

    OvertoneRandomizer.cpp
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneRandomizer.h"

#include <cmath>
#include <functional>

#include "Core/Curve/CurveRandomizer.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Randomization/Randomization.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"

//==============================================================================

namespace
{
    /** Runs `write` on the parameter `id` names, skipping an id with no parameter. */
    void withParameter(ParameterRegistry& parameters, const juce::String& id, const std::function<void(juce::RangedAudioParameter&)>& write)
    {
        if (auto* parameter = parameters.getAudioProcessorValueTreeState().getParameter(id))
            write(*parameter);
    }

    /** Every parameter a roll moves on `generator`: the locked card's three, then each occupied block's reachable depths and used parameters. */
    juce::StringArray rolledParameters(const int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState)
    {
        juce::StringArray ids { ParameterConfigs::generatorID(generator, ParameterConfigs::basicsPhaseID),
                                ParameterConfigs::generatorID(generator, ParameterConfigs::basicsRandomizeID),
                                ParameterConfigs::generatorID(generator, ParameterConfigs::basicsCountID) };

        HarmonicChainState chain(domainState, parameters, generator);

        for (int block = 0; block < HarmonicChainState::slotCount; ++block)
        {
            const int occupant = chain.getOccupant(block);

            if (! HarmonicInsertTypeInfo::isInLibrary(occupant))
                continue;

            const auto description = HarmonicInsertTypeInfo::describe((HarmonicInsertTypeInfo::Type) occupant);

            if (description.targets.volume)
                ids.add(ParameterConfigs::insertDepthVolumeID(generator, block));

            if (description.targets.phase)
                ids.add(ParameterConfigs::insertDepthPhaseID(generator, block));

            if (description.targets.ratio)
                ids.add(ParameterConfigs::insertDepthRatioID(generator, block));

            for (int index = 0; index < (int) description.parameters.size(); ++index)
                ids.add(ParameterConfigs::insertParamID(generator, block, index));
        }

        return ids;
    }

    /** The curve entry of every Remap block on `generator`, the only effect a curve belongs to. */
    std::vector<DomainStateRegistry::Handle> remapCurves(const int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState)
    {
        std::vector<DomainStateRegistry::Handle> curves;
        HarmonicChainState chain(domainState, parameters, generator);

        for (int block = 0; block < HarmonicChainState::slotCount; ++block)
            if (chain.getOccupant(block) == (int) HarmonicInsertTypeInfo::Type::Remap)
                curves.push_back(domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block))));

        return curves;
    }
}

void OvertoneRandomizer::randomize(const int generator, ParameterRegistry& parameters, DomainStateRegistry& domainState, juce::Random& random)
{
    const auto volumes = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicVolumeID));
    const auto phases = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicPhaseID));

    // One slope and one gap chance per roll, so a roll reads as one tone rather than as noise.
    const float slope = juce::jmap(random.nextFloat(), slopeMin, slopeMax);
    const float gapChance = random.nextFloat() * gapChanceMax;

    for (int harmonic = 0; harmonic < Constants::harmonicAmount; ++harmonic)
    {
        float level = 1.0f;

        if (harmonic > 0)
        {
            level = std::pow((float) (harmonic + 1), -slope) * juce::jmap(random.nextFloat(), jitterFloor, 1.0f);

            if (random.nextFloat() < gapChance)
                level = 0.0f;
        }

        domainState.set(volumes, harmonic, level);
        domainState.set(phases, harmonic, random.nextFloat());
    }

    for (const auto& id : rolledParameters(generator, parameters, domainState))
        withParameter(parameters, id, [&random](juce::RangedAudioParameter& parameter) { Randomization::write(parameter, random.nextFloat()); });

    HarmonicChainState chain(domainState, parameters, generator);

    for (int block = 0; block < HarmonicChainState::slotCount; ++block)
    {
        const int occupant = chain.getOccupant(block);

        if (! HarmonicInsertTypeInfo::isInLibrary(occupant))
            continue;

        const auto description = HarmonicInsertTypeInfo::describe((HarmonicInsertTypeInfo::Type) occupant);

        if (description.optionChoices == nullptr)
            continue;

        // Lane 0 first, since the choices lane 1 offers depend on it.
        if (const auto first = description.optionChoices(0, 0); ! first.empty())
            chain.setOption(block, 0, first[(size_t) random.nextInt((int) first.size())].first);

        if (const auto second = description.optionChoices(1, chain.getOption(block, 0)); ! second.empty())
            chain.setOption(block, 1, second[(size_t) random.nextInt((int) second.size())].first);
    }

    for (const auto curve : remapCurves(generator, parameters, domainState))
        CurveRandomizer::randomize(domainState, curve, random);
}

void OvertoneRandomizer::vary(const int generator, const float amount, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                              juce::Random& random)
{
    const auto volumes = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicVolumeID));
    const auto phases = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicPhaseID));

    for (int harmonic = 0; harmonic < Constants::harmonicAmount; ++harmonic)
    {
        // In proportion to the level, so a silent harmonic stays silent rather than turning into a noise floor.
        const float level = domainState.get(volumes, harmonic);
        domainState.set(volumes, harmonic, juce::jlimit(0.0f, 1.0f, level * (1.0f + Randomization::nudge(0.0f, amount, random))));

        const float phase = Randomization::nudge(domainState.get(phases, harmonic), amount, random);
        domainState.set(phases, harmonic, phase - std::floor(phase));
    }

    for (const auto& id : rolledParameters(generator, parameters, domainState))
        withParameter(parameters, id, [amount, &random](juce::RangedAudioParameter& parameter)
        {
            Randomization::write(parameter, Randomization::nudge(parameter.getValue(), amount, random));
        });

    for (const auto curve : remapCurves(generator, parameters, domainState))
        CurveRandomizer::vary(domainState, curve, amount, random);
}

bool OvertoneRandomizer::perform(const juce::String& id, const int generator, ParameterRegistry& parameters,
                                 DomainStateRegistry& domainState, juce::Random& random)
{
    if (id == Randomization::randomizeId)
    {
        randomize(generator, parameters, domainState, random);
        return true;
    }

    if (const auto amount = Randomization::varyAmountOf(id))
    {
        vary(generator, *amount, parameters, domainState, random);
        return true;
    }

    return false;
}
