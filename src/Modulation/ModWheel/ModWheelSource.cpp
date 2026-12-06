/*
  ==============================================================================

    ModWheelSource.cpp
    Created: 3 Oct 2026 2:37:36pm
    Author:  Projektor

  ==============================================================================
*/

#include "ModWheelSource.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

ModWheelSource::ModWheelSource(ParameterRegistry& registry, DomainStateRegistry& domainState, const int instance)
    : domainState(domainState)
{
    wheel = registry.getRawParameterPointer(ParameterConfigs::modWheelID);
    curveEntry = domainState.resolve(DomainStateConfigs::modWheelCurveID(instance));

    refreshCurveIfChanged();
}

void ModWheelSource::prepare(double)
{
    reset();
}

void ModWheelSource::reset()
{
    value = curve.valueAt(juce::jlimit(0.0f, 1.0f, wheel->load()));
}

void ModWheelSource::noteOn(int)
{
}

void ModWheelSource::noteOnContinuing(int, int)
{
}

void ModWheelSource::noteOff(int)
{
}

void ModWheelSource::advance(int, const ModulationContext&)
{
    refreshCurveIfChanged();
    value = curve.valueAt(juce::jlimit(0.0f, 1.0f, wheel->load()));
}

float ModWheelSource::valueFor(int) const noexcept
{
    return value;
}

void ModWheelSource::refreshCurveIfChanged() noexcept
{
    if (! curveEntry.isValid())
        return;

    const auto version = domainState.getVersion(curveEntry);

    // Compared for inequality only, as the LFO does: the counter wraps, and a wrap is any other change.
    if (hasLoadedCurve && version == lastCurveVersion)
        return;

    lastCurveVersion = version;
    hasLoadedCurve = true;

    curve.readFrom(domainState, curveEntry);
}
