/*
  ==============================================================================

    ModulatorRandomizer.cpp
    Created: 6 Dec 2026 9:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ModulatorRandomizer.h"

#include "Core/Curve/CurveRandomizer.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Randomization/Randomization.h"
#include "Modulation/Ahdsr/AhdsrBinding.h"

//==============================================================================

namespace
{
    /** The parameters a roll moves on `source`: an LFO's rate or an envelope's eight; none for a Mod Wheel. */
    juce::StringArray rolledParameters(const ModulationSourceId source)
    {
        if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
            return { ParameterConfigs::lfoRateID(lfo) };

        juce::StringArray ids;

        if (const int envelope = ModulationTargets::envelopeInstanceOf(source); envelope >= 0)
            for (const auto& id : AhdsrBinding::envelope(envelope).parameterIds)
                ids.add(id);
        else if (source == ModulationSourceId::AmpEnv)
            for (const auto& id : AhdsrBinding::ampEnvelope().parameterIds)
                ids.add(id);

        return ids;
    }

    /** The curve entry a roll moves on `source`: an LFO's or a Mod Wheel's; invalid for an envelope. */
    DomainStateRegistry::Handle rolledCurve(const ModulationSourceId source, const DomainStateRegistry& domainState)
    {
        if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
            return domainState.resolve(DomainStateConfigs::lfoCurveID(lfo));

        if (const int wheel = ModulationTargets::modWheelInstanceOf(source); wheel >= 0)
            return domainState.resolve(DomainStateConfigs::modWheelCurveID(wheel));

        return {};
    }
}

void ModulatorRandomizer::randomize(const ModulationSourceId source, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                                    juce::Random& random)
{
    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : rolledParameters(source))
        if (auto* parameter = apvts.getParameter(id))
            Randomization::write(*parameter, random.nextFloat());

    if (const int lfo = ModulationTargets::lfoInstanceOf(source); lfo >= 0)
        domainState.set(domainState.resolve(DomainStateConfigs::lfoDivisionID(lfo)), 0,
                        (float) random.nextInt((int) DomainStateConfigs::lfo1DivisionMax + 1));

    if (const auto curve = rolledCurve(source, domainState); curve.isValid())
        CurveRandomizer::randomize(domainState, curve, random);
}

void ModulatorRandomizer::vary(const ModulationSourceId source, const float amount, ParameterRegistry& parameters,
                               DomainStateRegistry& domainState, juce::Random& random)
{
    auto& apvts = parameters.getAudioProcessorValueTreeState();

    for (const auto& id : rolledParameters(source))
        if (auto* parameter = apvts.getParameter(id))
            Randomization::write(*parameter, Randomization::nudge(parameter->getValue(), amount, random));

    if (const auto curve = rolledCurve(source, domainState); curve.isValid())
        CurveRandomizer::vary(domainState, curve, amount, random);
}

bool ModulatorRandomizer::perform(const juce::String& id, const ModulationSourceId source, ParameterRegistry& parameters,
                                  DomainStateRegistry& domainState, juce::Random& random)
{
    if (id == Randomization::randomizeId)
    {
        randomize(source, parameters, domainState, random);
        return true;
    }

    if (const auto amount = Randomization::varyAmountOf(id))
    {
        vary(source, *amount, parameters, domainState, random);
        return true;
    }

    return false;
}
