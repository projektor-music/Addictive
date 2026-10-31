/*
  ==============================================================================

    EffectsPatch.h
    Created: 16 Oct 2026 11:49:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"

#include <functional>
#include <vector>

//==============================================================================
/**
    The effects patch: which instances exist, where they sit, how they are cabled, and their set-and-forget choices.

    Message thread only; every mutator writes domain state or calls setValueNotifyingHost().
    Holds both registries by reference; they must outlive it.
    Out-of-range slots, nodes and cable indices are ignored by mutators and answer benign values from getters.
*/
class EffectsPatch
{
public:
    /** Resolves every effects entry once; both registries must outlive this object. */
    EffectsPatch(DomainStateRegistry& domainState, ParameterRegistry& parameters);

    /** Fired at the end of remove() for the removed slot; message thread. */
    std::function<void(int slot)> onInstanceRemoved;

    /** One node: a slot and a 0-based node index among that slot's inputs or its outputs. */
    struct NodeRef
    {
        int slot = -1;
        int node = 0;
        bool operator==(const NodeRef&) const = default;
    };

    /** One live cable, read out of the entry. */
    struct Cable
    {
        /** An output node. */
        NodeRef source;
        /** The source node's cable slot, 0..cablesPerNode-1. */
        int sourceCable = 0;
        /** An input node. */
        NodeRef destination;
        int destinationCable = 0;
        bool operator==(const Cable&) const = default;
    };

    /** Fired at the end of disconnect() with the cable it removed, including each one remove() drops; message thread. */
    std::function<void(const Cable& cable)> onCableDisconnected;

    /** Why a connection was or was not made. */
    enum class ConnectResult
    {
        Connected,
        InvalidNode,      // a slot is unoccupied, or a node index is out of range for its slot's type
        SameEffect,
        AlreadyConnected,
        WouldCycle,
        SourceFull,
        DestinationFull
    };

    //==============================================================================
    // Instances.

    /** Whether an instance occupies `slot`. */
    [[nodiscard]] bool isOccupied(int slot) const;

    /** Every occupied slot, ascending. */
    [[nodiscard]] std::vector<int> getOccupiedSlots() const;

    /** How many instances of `type` the patch holds. */
    [[nodiscard]] int getInstanceCount(EffectType type) const;

    /** Whether `type` is user-addable and below its instance cap. */
    [[nodiscard]] bool canAdd(EffectType type) const;

    /** Occupies the lowest free set of `type` at `position`; returns its slot, or -1 when `type` cannot be added. */
    int add(EffectType type, juce::Point<float> position);

    /** Empties `slot` and resets everything it owned; Audio In and Audio Out are ignored. */
    void remove(int slot);

    /** remove() for each slot, cables first so no cable is reset twice. */
    void removeAll(const std::vector<int>& slots);

    /** `slot`'s canvas position, in canvas units. */
    [[nodiscard]] juce::Point<float> getPosition(int slot) const;

    /** Moves `slot` to `position`, clamped to ±positionLimit on each axis. */
    void setPosition(int slot, juce::Point<float> position);

    /** Moves every occupied slot in `slots` by `delta`, each clamped as setPosition() clamps. */
    void moveBy(const std::vector<int>& slots, juce::Point<float> delta);

    /** Whether `slot` is bypassed. */
    [[nodiscard]] bool isBypassed(int slot) const;

    /** Bypasses or engages `slot`. */
    void setBypassed(int slot, bool bypassed);

    /** `slot`'s mode, whose meaning is per type (ReverbMode, DelayMode, ...). */
    [[nodiscard]] int getMode(int slot) const;

    /** Sets `slot`'s mode, clamped to the entry's 0..63. */
    void setMode(int slot, int mode);

    /** `slot`'s option, whose meaning is per type (DelayTimeMode, DetectorSource, ...). */
    [[nodiscard]] int getOption(int slot) const;

    /** Sets `slot`'s option, clamped to the entry's 0..63. */
    void setOption(int slot, int option);

    /** One EQ band lane of an EQ slot; band 0..eqBandCount-1, lane one of EffectConfigs' eqBand*Lane; 0 for a non-EQ slot. */
    [[nodiscard]] int getEqBand(int slot, int band, int lane) const;

    /** Writes one EQ band lane of an EQ slot; ignored for a non-EQ slot. */
    void setEqBand(int slot, int band, int lane, int value);

    /** Whether a distortion slot's DC Filter is on; false for a non-distortion slot. */
    [[nodiscard]] bool isDcFilterOn(int slot) const;

    /** Turns a distortion slot's DC Filter on or off; ignored for a non-distortion slot. */
    void setDcFilterOn(int slot, bool on);

    /** Whether a distortion slot's pre cuts run; false for a non-distortion slot. */
    [[nodiscard]] bool isPreFilterOn(int slot) const;

    /** Turns a distortion slot's pre cuts on or off; ignored for a non-distortion slot. */
    void setPreFilterOn(int slot, bool on);

    /** Whether a distortion slot's post cuts run; false for a non-distortion slot. */
    [[nodiscard]] bool isPostFilterOn(int slot) const;

    /** Turns a distortion slot's post cuts on or off; ignored for a non-distortion slot. */
    void setPostFilterOn(int slot, bool on);

    //==============================================================================
    // Cables.

    /** How many cables the patch holds. */
    [[nodiscard]] int getCableCount() const;

    /** Cable `index`, or a default Cable out of range; an index moves when an earlier cable is disconnected. */
    [[nodiscard]] Cable getCable(int index) const;

    /** Whether `output` can be cabled to `input`, and the first reason why not. */
    [[nodiscard]] ConnectResult canConnect(NodeRef output, NodeRef input) const;

    /** Connects `output` to `input` on the lowest free cable slot at each end; returns why not on failure. */
    ConnectResult connect(NodeRef output, NodeRef input);

    /** Removes cable `index`, closing the gap, and resets both ends' gains and the source end's mute and solo. */
    void disconnect(int index);

    /** Indices of every cable touching `node`, as an output when `isOutput`, else as an input. */
    [[nodiscard]] std::vector<int> getCablesAt(NodeRef node, bool isOutput) const;

    /** Whether cable `cableIndex` is muted. */
    [[nodiscard]] bool isMuted(int cableIndex) const;

    /** Mutes or unmutes cable `cableIndex`. */
    void setMuted(int cableIndex, bool muted);

    /** Whether cable `cableIndex` is soloed. */
    [[nodiscard]] bool isSoloed(int cableIndex) const;

    /** Solos cable `cableIndex` and clears every other solo, or clears its own when `soloed` is false. */
    void setSoloed(int cableIndex, bool soloed);

    //==============================================================================
    // The canvas view.

    /** The canvas pan, in canvas units. */
    [[nodiscard]] juce::Point<float> getViewPan() const;

    /** The canvas zoom factor. */
    [[nodiscard]] float getViewZoom() const;

    /** Sets the canvas pan and zoom; zoom is clamped to minZoom..maxZoom. */
    void setView(juce::Point<float> pan, float zoom);

    /** Every parameter ID `slot` owns, for resets: its table rows, then its input and output cable gains. */
    [[nodiscard]] static juce::StringArray parameterIdsOf(int slot);

    /** The cable-gain parameter ID at one node end; empty for an invalid slot. */
    [[nodiscard]] static juce::String cableGainParameterId(NodeRef node, bool isOutput, int cable);

private:
    /** Whether `node` names an occupied slot and one of its inputs, or its outputs when `isOutput`. */
    [[nodiscard]] bool isValidNode(NodeRef node, bool isOutput) const;

    /** The lowest cable slot no cable uses at `node`; -1 when all are taken. */
    [[nodiscard]] int lowestFreeCable(NodeRef node, bool isOutput) const;

    /** Whether following cables source to destination leads from `fromSlot` to `toSlot`. */
    [[nodiscard]] bool reaches(int fromSlot, int toSlot) const;

    /** Writes `cable` into row `index` of the cable entry. */
    void writeCable(int index, const Cable& cable);

    /** Returns parameter `id` to its default, notifying the host; a no-op for an unknown or empty ID. */
    void resetParameter(const juce::String& id) const;

    /** Resets one cable end's gain and, for an output end, that cable slot's mute and solo. */
    void resetCableEnd(NodeRef node, bool isOutput, int cable);

    /** Whether `slot` is a valid slot index. */
    [[nodiscard]] static bool isValidSlot(int slot) noexcept;

    /** Element `element` of `handle` back to its declared default, every lane. */
    void restoreDefault(DomainStateRegistry::Handle handle, int element);

    DomainStateRegistry& domainState;
    ParameterRegistry& parameters;

    DomainStateRegistry::Handle occupiedHandle, positionHandle, bypassHandle, modeHandle, optionHandle,
                                cablesHandle, muteHandle, soloHandle, eqBandHandle, viewHandle,
                                distDcFilterHandle, distPreFilterHandle, distPostFilterHandle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsPatch)
};
