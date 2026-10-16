/*
  ==============================================================================

    EffectsEngine.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Timing/TempoSource.h"
#include "Effects/Engine/CableGainProcessor.h"
#include "Effects/Engine/EffectContext.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Modulation/ModulationRouter.h"

#include <atomic>
#include <functional>
#include <vector>

//==============================================================================
/**
    Renders the effects patch through a juce::AudioProcessorGraph reconciled from EffectsPatch.

    prepare(), reconcileNow() and the timer are message thread; process() is audio thread and allocates nothing.
    Every reference must outlive this object.
*/
class EffectsEngine : private juce::Timer
{
public:
    /** Starts the 30 Hz reconcile timer; every reference must outlive this object. */
    EffectsEngine(EffectsPatch& patch, ParameterRegistry& parameters, DomainStateRegistry& domainState,
                  ModulationRouter& router, const TempoSource& tempo, const std::atomic<int>& lastNote);

    /** Stops the timer before the graph goes. */
    ~EffectsEngine() override;

    /** Prepares the graph for stereo at `sampleRate`, then reconcileNow(). */
    void prepare(double sampleRate, int maximumBlockSize);

    /** Runs one chunk-aligned sub-block through the graph, in place on channels 0-1; a mono buffer is processed as dual mono. */
    void process(juce::AudioBuffer<float>& buffer);

    /** Rebuilds the graph to match the patch, synchronously. */
    void reconcileNow();

    /** The graph's total latency after the last reconcile. */
    [[nodiscard]] int getLatencySamples() const noexcept { return latencySamples; }

    /** Called on the message thread whenever a reconcile changes the latency. */
    std::function<void(int latencySamples)> onLatencyChanged;

private:
    using NodeID = juce::AudioProcessorGraph::NodeID;

    static constexpr juce::uint32 inputNodeUid = 1, outputNodeUid = 2, effectNodeBase = 100, cableNodeBase = 1000;

    /** One live cable as the audio thread needs it, rebuilt by every reconcile. */
    struct CableRuntime
    {
        ModulatedRead solo;
        int sourceSlot = -1, sourceNode = 0, destinationSlot = -1, destinationNode = 0;
        /** Owned by the graph. */
        CableGainProcessor* gain = nullptr;
    };

    /** 30 Hz: reconcileNow() when the occupied or cable entry changed version. */
    void timerCallback() override;

    /** The graph node `slot`'s effect lives at. */
    [[nodiscard]] static NodeID effectNode(int slot) noexcept { return NodeID(effectNodeBase + (juce::uint32) slot); }

    /** The graph node the cable leaving output cable slot `outputCableIndex` runs through. */
    [[nodiscard]] static NodeID cableNode(int outputCableIndex) noexcept { return NodeID(cableNodeBase + (juce::uint32) outputCableIndex); }

    /** Audio thread, before the graph runs: the first soloed cable silences every cable sharing its source or destination node. */
    void updateSoloSilencing() noexcept;

    EffectsPatch& patch;
    ParameterRegistry& parameters;
    DomainStateRegistry& domainState;
    ModulationRouter& router;
    EffectContext context;

    juce::AudioProcessorGraph graph;
    juce::MidiBuffer emptyMidi;
    /** Two channels, for a mono host buffer. */
    juce::AudioBuffer<float> stereoScratch;
    bool isPrepared = false;
    int latencySamples = 0;

    /** Read by process() under cableLock. */
    std::vector<CableRuntime> liveCables;
    /** Reconcile swaps under it; process() only try-locks, so a rebuild never blocks the audio thread. */
    juce::SpinLock cableLock;

    DomainStateRegistry::Handle occupiedHandle, cablesHandle;
    std::uint32_t seenOccupiedVersion = 0, seenCablesVersion = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectsEngine)
};
