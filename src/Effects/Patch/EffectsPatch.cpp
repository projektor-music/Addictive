/*
  ==============================================================================

    EffectsPatch.cpp
    Created: 16 Oct 2026 11:49:05pm
    Author:  Projektor

  ==============================================================================
*/

#include "EffectsPatch.h"

#include "Core/Parameters/EffectParameterSpecs.h"

#include <algorithm>
#include <array>
#include <cmath>

//==============================================================================

namespace
{
    /** A stored whole number back as an int, rounded so float storage can never truncate it down. */
    int toInt(const float value) noexcept
    {
        return (int) std::lround(value);
    }
}

EffectsPatch::EffectsPatch(DomainStateRegistry& domainStateToUse, ParameterRegistry& parametersToUse)
    : domainState(domainStateToUse),
      parameters(parametersToUse),
      occupiedHandle(domainState.resolve(EffectConfigs::occupiedID)),
      positionHandle(domainState.resolve(EffectConfigs::positionID)),
      bypassHandle(domainState.resolve(EffectConfigs::bypassID)),
      modeHandle(domainState.resolve(EffectConfigs::modeID)),
      optionHandle(domainState.resolve(EffectConfigs::optionID)),
      cablesHandle(domainState.resolve(EffectConfigs::cablesID)),
      muteHandle(domainState.resolve(EffectConfigs::cableMuteID)),
      soloHandle(domainState.resolve(EffectConfigs::cableSoloID)),
      eqBandHandle(domainState.resolve(EffectConfigs::eqBandID)),
      viewHandle(domainState.resolve(EffectConfigs::viewID)),
      distDcFilterHandle(domainState.resolve(EffectConfigs::distDcFilterID)),
      distPreFilterHandle(domainState.resolve(EffectConfigs::distPreFilterID)),
      distPostFilterHandle(domainState.resolve(EffectConfigs::distPostFilterID))
{
}

//==============================================================================
bool EffectsPatch::isValidSlot(const int slot) noexcept
{
    return slot >= 0 && slot < EffectConfigs::slotCount;
}

bool EffectsPatch::isOccupied(const int slot) const
{
    return isValidSlot(slot) && domainState.get(occupiedHandle, slot) > 0.5f;
}

std::vector<int> EffectsPatch::getOccupiedSlots() const
{
    std::vector<int> slots;

    for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
        if (isOccupied(slot))
            slots.push_back(slot);

    return slots;
}

int EffectsPatch::getInstanceCount(const EffectType type) const
{
    int count = 0;

    for (int set = 0; set < EffectConfigs::info(type).instanceCap; ++set)
        if (isOccupied(EffectConfigs::slotOf(type, set)))
            ++count;

    return count;
}

bool EffectsPatch::canAdd(const EffectType type) const
{
    if (type == EffectType::None)
        return false;

    const auto& info = EffectConfigs::info(type);
    return info.userAddable && getInstanceCount(type) < info.instanceCap;
}

int EffectsPatch::add(const EffectType type, const juce::Point<float> position)
{
    if (! canAdd(type))
        return -1;

    for (int set = 0; set < EffectConfigs::info(type).instanceCap; ++set)
    {
        const int slot = EffectConfigs::slotOf(type, set);

        if (isOccupied(slot))
            continue;

        restoreDefault(modeHandle, slot);
        restoreDefault(optionHandle, slot);
        restoreDefault(bypassHandle, slot);

        if (type == EffectType::Eq)
            for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
                restoreDefault(eqBandHandle, set * EffectConfigs::eqBandCount + band);

        if (type == EffectType::Distortion)
        {
            restoreDefault(distDcFilterHandle, set);
            restoreDefault(distPreFilterHandle, set);
            restoreDefault(distPostFilterHandle, set);
        }

        setPosition(slot, position);
        domainState.set(occupiedHandle, slot, 1.0f);
        return slot;
    }

    return -1;
}

void EffectsPatch::remove(const int slot)
{
    const auto type = EffectConfigs::typeOfSlot(slot);

    if (type == EffectType::None || ! EffectConfigs::info(type).userAddable || ! isOccupied(slot))
        return;

    // From the end, because each disconnect closes the gap behind the index it removes.
    for (int index = getCableCount() - 1; index >= 0; --index)
    {
        const auto cable = getCable(index);

        if (cable.source.slot == slot || cable.destination.slot == slot)
            disconnect(index);
    }

    for (const auto& id : parameterIdsOf(slot))
        resetParameter(id);

    restoreDefault(modeHandle, slot);
    restoreDefault(optionHandle, slot);
    restoreDefault(bypassHandle, slot);
    restoreDefault(positionHandle, slot);

    if (type == EffectType::Eq)
        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
            restoreDefault(eqBandHandle, EffectConfigs::setOfSlot(slot) * EffectConfigs::eqBandCount + band);

    if (type == EffectType::Distortion)
    {
        restoreDefault(distDcFilterHandle, EffectConfigs::setOfSlot(slot));
        restoreDefault(distPreFilterHandle, EffectConfigs::setOfSlot(slot));
        restoreDefault(distPostFilterHandle, EffectConfigs::setOfSlot(slot));
    }

    domainState.set(occupiedHandle, slot, 0.0f);

    if (onInstanceRemoved)
        onInstanceRemoved(slot);
}

void EffectsPatch::removeAll(const std::vector<int>& slots)
{
    // Every cable touching the selection goes first, so a cable between two selected instances is
    // disconnected once rather than looked for again by the second remove().
    const auto willRemove = [this, &slots](const int slot) {
        const auto type = EffectConfigs::typeOfSlot(slot);
        return type != EffectType::None && EffectConfigs::info(type).userAddable && isOccupied(slot)
               && std::find(slots.begin(), slots.end(), slot) != slots.end();
    };

    for (int index = getCableCount() - 1; index >= 0; --index)
    {
        const auto cable = getCable(index);

        if (willRemove(cable.source.slot) || willRemove(cable.destination.slot))
            disconnect(index);
    }

    for (const int slot : slots)
        remove(slot);
}

juce::Point<float> EffectsPatch::getPosition(const int slot) const
{
    if (! isValidSlot(slot))
        return {};

    return { domainState.get(positionHandle, slot, 0), domainState.get(positionHandle, slot, 1) };
}

void EffectsPatch::setPosition(const int slot, const juce::Point<float> position)
{
    if (! isValidSlot(slot))
        return;

    constexpr float limit = EffectConfigs::positionLimit;
    domainState.set(positionHandle, slot, juce::jlimit(-limit, limit, position.x), 0);
    domainState.set(positionHandle, slot, juce::jlimit(-limit, limit, position.y), 1);
}

void EffectsPatch::moveBy(const std::vector<int>& slots, const juce::Point<float> delta)
{
    for (const int slot : slots)
        if (isOccupied(slot))
            setPosition(slot, getPosition(slot) + delta);
}

bool EffectsPatch::isBypassed(const int slot) const
{
    return isValidSlot(slot) && domainState.get(bypassHandle, slot) > 0.5f;
}

void EffectsPatch::setBypassed(const int slot, const bool bypassed)
{
    if (isValidSlot(slot))
        domainState.set(bypassHandle, slot, bypassed ? 1.0f : 0.0f);
}

int EffectsPatch::getMode(const int slot) const
{
    return isValidSlot(slot) ? toInt(domainState.get(modeHandle, slot)) : 0;
}

void EffectsPatch::setMode(const int slot, const int mode)
{
    if (isValidSlot(slot))
        domainState.set(modeHandle, slot, (float) mode);
}

int EffectsPatch::getOption(const int slot) const
{
    return isValidSlot(slot) ? toInt(domainState.get(optionHandle, slot)) : 0;
}

void EffectsPatch::setOption(const int slot, const int option)
{
    if (isValidSlot(slot))
        domainState.set(optionHandle, slot, (float) option);
}

int EffectsPatch::getEqBand(const int slot, const int band, const int lane) const
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Eq || band < 0 || band >= EffectConfigs::eqBandCount
        || lane < 0 || lane >= EffectConfigs::eqBandLaneCount)
        return 0;

    return toInt(domainState.get(eqBandHandle, EffectConfigs::setOfSlot(slot) * EffectConfigs::eqBandCount + band, lane));
}

void EffectsPatch::setEqBand(const int slot, const int band, const int lane, const int value)
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Eq || band < 0 || band >= EffectConfigs::eqBandCount
        || lane < 0 || lane >= EffectConfigs::eqBandLaneCount)
        return;

    domainState.set(eqBandHandle, EffectConfigs::setOfSlot(slot) * EffectConfigs::eqBandCount + band,
                    (float) value, lane);
}

bool EffectsPatch::isDcFilterOn(const int slot) const
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return false;

    return domainState.get(distDcFilterHandle, EffectConfigs::setOfSlot(slot)) > 0.5f;
}

void EffectsPatch::setDcFilterOn(const int slot, const bool on)
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return;

    domainState.set(distDcFilterHandle, EffectConfigs::setOfSlot(slot), on ? 1.0f : 0.0f);
}

bool EffectsPatch::isPreFilterOn(const int slot) const
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return false;

    return domainState.get(distPreFilterHandle, EffectConfigs::setOfSlot(slot)) > 0.5f;
}

void EffectsPatch::setPreFilterOn(const int slot, const bool on)
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return;

    domainState.set(distPreFilterHandle, EffectConfigs::setOfSlot(slot), on ? 1.0f : 0.0f);
}

bool EffectsPatch::isPostFilterOn(const int slot) const
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return false;

    return domainState.get(distPostFilterHandle, EffectConfigs::setOfSlot(slot)) > 0.5f;
}

void EffectsPatch::setPostFilterOn(const int slot, const bool on)
{
    if (EffectConfigs::typeOfSlot(slot) != EffectType::Distortion)
        return;

    domainState.set(distPostFilterHandle, EffectConfigs::setOfSlot(slot), on ? 1.0f : 0.0f);
}

//==============================================================================
int EffectsPatch::getCableCount() const
{
    return domainState.getActiveCount(cablesHandle);
}

EffectsPatch::Cable EffectsPatch::getCable(const int index) const
{
    if (index < 0 || index >= getCableCount())
        return {};

    const auto lane = [this, index](const int laneIndex) { return toInt(domainState.get(cablesHandle, index, laneIndex)); };

    return { { lane(EffectConfigs::cableSourceSlotLane), lane(EffectConfigs::cableSourceNodeLane) },
             lane(EffectConfigs::cableSourceCableLane),
             { lane(EffectConfigs::cableDestSlotLane), lane(EffectConfigs::cableDestNodeLane) },
             lane(EffectConfigs::cableDestCableLane) };
}

EffectsPatch::ConnectResult EffectsPatch::canConnect(const NodeRef output, const NodeRef input) const
{
    if (! isValidNode(output, true) || ! isValidNode(input, false))
        return ConnectResult::InvalidNode;

    if (output.slot == input.slot)
        return ConnectResult::SameEffect;

    for (int index = 0; index < getCableCount(); ++index)
    {
        const auto cable = getCable(index);

        if (cable.source == output && cable.destination == input)
            return ConnectResult::AlreadyConnected;
    }

    if (reaches(input.slot, output.slot))
        return ConnectResult::WouldCycle;

    if (lowestFreeCable(output, true) < 0)
        return ConnectResult::SourceFull;

    if (lowestFreeCable(input, false) < 0)
        return ConnectResult::DestinationFull;

    return ConnectResult::Connected;
}

EffectsPatch::ConnectResult EffectsPatch::connect(const NodeRef output, const NodeRef input)
{
    const auto result = canConnect(output, input);

    if (result != ConnectResult::Connected)
        return result;

    const int count = getCableCount();

    if (count >= EffectConfigs::maxCables)
        return ConnectResult::SourceFull;

    writeCable(count, { output, lowestFreeCable(output, true), input, lowestFreeCable(input, false) });
    domainState.setActiveCount(cablesHandle, count + 1);
    return ConnectResult::Connected;
}

void EffectsPatch::disconnect(const int index)
{
    const int count = getCableCount();

    if (index < 0 || index >= count)
        return;

    const auto removed = getCable(index);

    for (int row = index; row < count - 1; ++row)
        writeCable(row, getCable(row + 1));

    domainState.setActiveCount(cablesHandle, count - 1);

    resetCableEnd(removed.source, true, removed.sourceCable);
    resetCableEnd(removed.destination, false, removed.destinationCable);

    if (onCableDisconnected)
        onCableDisconnected(removed);
}

std::vector<int> EffectsPatch::getCablesAt(const NodeRef node, const bool isOutput) const
{
    std::vector<int> indices;

    for (int index = 0; index < getCableCount(); ++index)
    {
        const auto cable = getCable(index);

        if ((isOutput ? cable.source : cable.destination) == node)
            indices.push_back(index);
    }

    return indices;
}

bool EffectsPatch::isMuted(const int cableIndex) const
{
    if (cableIndex < 0 || cableIndex >= getCableCount())
        return false;

    const auto cable = getCable(cableIndex);
    return domainState.get(muteHandle, EffectConfigs::outputCableIndex(cable.source.slot, cable.source.node, cable.sourceCable)) > 0.5f;
}

void EffectsPatch::setMuted(const int cableIndex, const bool muted)
{
    if (cableIndex < 0 || cableIndex >= getCableCount())
        return;

    const auto cable = getCable(cableIndex);
    domainState.set(muteHandle, EffectConfigs::outputCableIndex(cable.source.slot, cable.source.node, cable.sourceCable),
                    muted ? 1.0f : 0.0f);
}

bool EffectsPatch::isSoloed(const int cableIndex) const
{
    if (cableIndex < 0 || cableIndex >= getCableCount())
        return false;

    const auto cable = getCable(cableIndex);
    return domainState.get(soloHandle, EffectConfigs::outputCableIndex(cable.source.slot, cable.source.node, cable.sourceCable)) > 0.5f;
}

void EffectsPatch::setSoloed(const int cableIndex, const bool soloed)
{
    if (cableIndex < 0 || cableIndex >= getCableCount())
        return;

    if (soloed)
        for (int element = 0; element < domainState.getElementCount(soloHandle); ++element)
            if (domainState.get(soloHandle, element) > 0.5f)
                domainState.set(soloHandle, element, 0.0f);

    const auto cable = getCable(cableIndex);
    domainState.set(soloHandle, EffectConfigs::outputCableIndex(cable.source.slot, cable.source.node, cable.sourceCable),
                    soloed ? 1.0f : 0.0f);
}

//==============================================================================
juce::Point<float> EffectsPatch::getViewPan() const
{
    return { domainState.get(viewHandle, 0, EffectConfigs::viewPanXLane),
             domainState.get(viewHandle, 0, EffectConfigs::viewPanYLane) };
}

float EffectsPatch::getViewZoom() const
{
    return domainState.get(viewHandle, 0, EffectConfigs::viewZoomLane);
}

void EffectsPatch::setView(const juce::Point<float> pan, const float zoom)
{
    domainState.set(viewHandle, 0, pan.x, EffectConfigs::viewPanXLane);
    domainState.set(viewHandle, 0, pan.y, EffectConfigs::viewPanYLane);
    domainState.set(viewHandle, 0, juce::jlimit(EffectConfigs::minZoom, EffectConfigs::maxZoom, zoom),
                    EffectConfigs::viewZoomLane);
}

juce::StringArray EffectsPatch::parameterIdsOf(const int slot)
{
    const auto type = EffectConfigs::typeOfSlot(slot);

    if (type == EffectType::None)
        return {};

    juce::StringArray ids;

    for (int index = 0; index < (int) EffectParameterSpecs::specsFor(type).size(); ++index)
        ids.add(EffectParameterSpecs::parameterId(slot, index));

    const auto& info = EffectConfigs::info(type);

    for (int node = 0; node < info.inputNodes; ++node)
        for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
            ids.add(EffectParameterSpecs::cableGainId(slot, false, node, cable));

    for (int node = 0; node < info.outputNodes; ++node)
        for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
            ids.add(EffectParameterSpecs::cableGainId(slot, true, node, cable));

    return ids;
}

juce::String EffectsPatch::cableGainParameterId(const NodeRef node, const bool isOutput, const int cable)
{
    if (EffectConfigs::typeOfSlot(node.slot) == EffectType::None)
        return {};

    return EffectParameterSpecs::cableGainId(node.slot, isOutput, node.node, cable);
}

//==============================================================================
bool EffectsPatch::isValidNode(const NodeRef node, const bool isOutput) const
{
    if (! isOccupied(node.slot))
        return false;

    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(node.slot));
    return node.node >= 0 && node.node < (isOutput ? info.outputNodes : info.inputNodes);
}

int EffectsPatch::lowestFreeCable(const NodeRef node, const bool isOutput) const
{
    std::array<bool, EffectConfigs::cablesPerNode> used {};

    for (int index = 0; index < getCableCount(); ++index)
    {
        const auto cable = getCable(index);
        const int slotIndex = isOutput ? cable.sourceCable : cable.destinationCable;

        if ((isOutput ? cable.source : cable.destination) == node && slotIndex >= 0 && slotIndex < (int) used.size())
            used[(size_t) slotIndex] = true;
    }

    for (int cable = 0; cable < (int) used.size(); ++cable)
        if (! used[(size_t) cable])
            return cable;

    return -1;
}

bool EffectsPatch::reaches(const int fromSlot, const int toSlot) const
{
    std::vector<bool> visited ((size_t) EffectConfigs::slotCount, false);
    std::vector<int> pending { fromSlot };

    while (! pending.empty())
    {
        const int slot = pending.back();
        pending.pop_back();

        if (slot == toSlot)
            return true;

        if (! isValidSlot(slot) || visited[(size_t) slot])
            continue;

        visited[(size_t) slot] = true;

        for (int index = 0; index < getCableCount(); ++index)
        {
            const auto cable = getCable(index);

            if (cable.source.slot == slot)
                pending.push_back(cable.destination.slot);
        }
    }

    return false;
}

void EffectsPatch::writeCable(const int index, const Cable& cable)
{
    domainState.set(cablesHandle, index, (float) cable.source.slot, EffectConfigs::cableSourceSlotLane);
    domainState.set(cablesHandle, index, (float) cable.source.node, EffectConfigs::cableSourceNodeLane);
    domainState.set(cablesHandle, index, (float) cable.sourceCable, EffectConfigs::cableSourceCableLane);
    domainState.set(cablesHandle, index, (float) cable.destination.slot, EffectConfigs::cableDestSlotLane);
    domainState.set(cablesHandle, index, (float) cable.destination.node, EffectConfigs::cableDestNodeLane);
    domainState.set(cablesHandle, index, (float) cable.destinationCable, EffectConfigs::cableDestCableLane);
}

void EffectsPatch::resetParameter(const juce::String& id) const
{
    if (id.isEmpty())
        return;

    if (auto* parameter = parameters.getAudioProcessorValueTreeState().getParameter(id))
        parameter->setValueNotifyingHost(parameter->getDefaultValue());
}

void EffectsPatch::resetCableEnd(const NodeRef node, const bool isOutput, const int cable)
{
    resetParameter(cableGainParameterId(node, isOutput, cable));

    if (! isOutput || ! isValidSlot(node.slot))
        return;

    const int element = EffectConfigs::outputCableIndex(node.slot, node.node, cable);
    domainState.set(muteHandle, element, 0.0f);
    domainState.set(soloHandle, element, 0.0f);
}

void EffectsPatch::restoreDefault(const DomainStateRegistry::Handle handle, const int element)
{
    for (int lane = 0; lane < domainState.getStride(handle); ++lane)
        domainState.set(handle, element, domainState.getDefault(handle, element, lane), lane);
}
