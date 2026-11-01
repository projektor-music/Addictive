/*
  ==============================================================================

    HarmonicChainState.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include "HarmonicChainState.h"

#include <algorithm>
#include <array>

//==============================================================================

// The two counts describe different things -- how many parameter blocks exist, and how long the
// topology arrays are -- and are declared in separate files because the include direction between
// the two tiers is one-way. They must still agree, and nothing but this says so.
static_assert(HarmonicChainState::slotCount == ParameterConfigs::insertBlockCount,
              "the chain's slot count and the parameter tier's block count have drifted apart");
static_assert(DomainStateConfigs::chainOptionLanes == insertOptionCount,
              "the stored option lanes and the insert's option array have drifted apart");

HarmonicChainState::HarmonicChainState(DomainStateRegistry& domainStateRegistry, ParameterRegistry& parameterRegistry,
                                       const int generatorIndex)
    : generator(generatorIndex),
      domainState(domainStateRegistry),
      parameters(parameterRegistry),
      occupantHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOccupantID))),
      orderHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOrderID))),
      targetEnableHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainTargetEnableID))),
      phaseCyclesHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainPhaseCyclesID))),
      bypassHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainBypassID))),
      optionsHandle(domainStateRegistry.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOptionsID)))
{
}

int HarmonicChainState::getOccupant(const int block) const
{
    if (! isInRange(block))
        return emptyOccupant;

    return juce::roundToInt(domainState.get(occupantHandle, block));
}

void HarmonicChainState::place(const int block, const int insertType)
{
    if (! isInRange(block) || insertType == emptyOccupant)
        return;

    domainState.set(occupantHandle, block, (float) insertType);

    // A newly placed effect starts with today's wrapped phase, whatever the block's last occupant chose.
    domainState.set(phaseCyclesHandle, block, 0.0f);
}

void HarmonicChainState::place(const int block, const int insertType, const InsertDescription& description)
{
    if (! isInRange(block) || insertType == emptyOccupant)
        return;

    place(block, insertType);

    for (int index = 0; index < (int) description.parameters.size() && index < ParameterConfigs::insertParamCount; ++index)
        if (auto* parameter = parameters.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::insertParamID(generator, block, index)))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(description.parameters[(size_t) index].defaultValue));

    for (int lane = 0; lane < insertOptionCount; ++lane)
        setOption(block, lane, 0);
}

void HarmonicChainState::remove(const int block)
{
    if (! isInRange(block))
        return;

    domainState.set(occupantHandle, block, (float) emptyOccupant);

    resetParameterToDefault(ParameterConfigs::insertDepthVolumeID(generator, block));
    resetParameterToDefault(ParameterConfigs::insertDepthPhaseID(generator, block));
    resetParameterToDefault(ParameterConfigs::insertDepthRatioID(generator, block));

    for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
        resetParameterToDefault(ParameterConfigs::insertParamID(generator, block, index));

    // Back to engaged, which is what a block that has never held anything reads as. Leaving a
    // disengaged target behind would make the next effect placed here ignore that depth with no
    // visible reason why.
    for (int lane = 0; lane < targetCount; ++lane)
        domainState.set(targetEnableHandle, block, 1.0f, lane);

    domainState.set(phaseCyclesHandle, block, 0.0f);
    domainState.set(bypassHandle, block, 0.0f);

    for (int lane = 0; lane < insertOptionCount; ++lane)
        setOption(block, lane, 0);
}

bool HarmonicChainState::isPhaseCyclesOn(const int block) const
{
    if (! isInRange(block))
        return false;

    return domainState.get(phaseCyclesHandle, block) >= 0.5f;
}

void HarmonicChainState::setPhaseCyclesOn(const int block, const bool on)
{
    if (! isInRange(block))
        return;

    domainState.set(phaseCyclesHandle, block, on ? 1.0f : 0.0f);
}

bool HarmonicChainState::isBypassed(const int block) const
{
    if (! isInRange(block))
        return false;

    return domainState.get(bypassHandle, block) >= 0.5f;
}

void HarmonicChainState::setBypassed(const int block, const bool bypassed)
{
    if (! isInRange(block))
        return;

    domainState.set(bypassHandle, block, bypassed ? 1.0f : 0.0f);
}

int HarmonicChainState::getOption(const int block, const int lane) const
{
    if (! isInRange(block) || lane < 0 || lane >= insertOptionCount)
        return 0;

    return juce::roundToInt(domainState.get(optionsHandle, block, lane));
}

void HarmonicChainState::setOption(const int block, const int lane, const int value)
{
    if (! isInRange(block) || lane < 0 || lane >= insertOptionCount)
        return;

    domainState.set(optionsHandle, block, (float) value, lane);
}

InsertParams HarmonicChainState::readParams(const int block) const
{
    InsertParams params;

    if (! isInRange(block))
        return params;

    for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
        if (auto* parameter = parameters.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::insertParamID(generator, block, index)))
            params.values[(size_t) index] = parameter->convertFrom0to1(parameter->getValue());

    for (int lane = 0; lane < insertOptionCount; ++lane)
        params.options[(size_t) lane] = getOption(block, lane);

    return params;
}

bool HarmonicChainState::isTargetEnabled(const int block, const Target target) const
{
    if (! isInRange(block))
        return true;

    return domainState.get(targetEnableHandle, block, (int) target) >= 0.5f;
}

void HarmonicChainState::setTargetEnabled(const int block, const Target target, const bool enabled)
{
    if (! isInRange(block))
        return;

    domainState.set(targetEnableHandle, block, enabled ? 1.0f : 0.0f, (int) target);
}

int HarmonicChainState::getBlockAtPosition(const int position) const
{
    if (! isInRange(position))
        return position;

    return juce::roundToInt(domainState.get(orderHandle, position));
}

int HarmonicChainState::getPositionOfBlock(const int block) const
{
    for (int position = 0; position < slotCount; ++position)
        if (getBlockAtPosition(position) == block)
            return position;

    // Only reachable if the order list has stopped being a permutation, which nothing here can
    // produce. Reporting the block's own index is what the identity permutation would have said.
    return block;
}

void HarmonicChainState::moveBlockToPosition(const int block, const int position)
{
    if (! isInRange(block) || ! isInRange(position))
        return;

    const int from = getPositionOfBlock(block);

    if (from == position)
        return;

    // Read the whole list out, rotate it in plain memory, and write it back. Rotating in place
    // through the registry would publish a half-moved order to anything reading it between writes,
    // and the array is five elements long -- there is nothing to gain by being clever with it.
    std::array<int, (size_t) slotCount> order {};

    for (int index = 0; index < slotCount; ++index)
        order[(size_t) index] = getBlockAtPosition(index);

    const auto begin = order.begin();

    if (from < position)
        std::rotate(begin + from, begin + from + 1, begin + position + 1);
    else
        std::rotate(begin + position, begin + from, begin + from + 1);

    for (int index = 0; index < slotCount; ++index)
        domainState.set(orderHandle, index, (float) order[(size_t) index]);
}

bool HarmonicChainState::isInRange(const int index) noexcept
{
    return index >= 0 && index < slotCount;
}

void HarmonicChainState::resetParameterToDefault(const juce::String& parameterID) const
{
    if (auto* parameter = parameters.getAudioProcessorValueTreeState().getParameter(parameterID))
        parameter->setValueNotifyingHost(parameter->getDefaultValue());
}
