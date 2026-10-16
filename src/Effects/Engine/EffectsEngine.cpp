/*
  ==============================================================================

    EffectsEngine.cpp
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectsEngine.h"

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Engine/EffectProcessorFactory.h"
#include "Modulation/ModulationTargets.h"

#include <set>

//==============================================================================

namespace
{
    constexpr int reconcileHz = 30;
}

EffectsEngine::EffectsEngine(EffectsPatch& patchToUse, ParameterRegistry& parametersToUse,
                             DomainStateRegistry& domainStateToUse, ModulationRouter& routerToUse,
                             const TempoSource& tempo, const std::atomic<int>& lastNote)
    : patch(patchToUse),
      parameters(parametersToUse),
      domainState(domainStateToUse),
      router(routerToUse),
      context { routerToUse, domainStateToUse, tempo, lastNote },
      occupiedHandle(domainStateToUse.resolve(EffectConfigs::occupiedID)),
      cablesHandle(domainStateToUse.resolve(EffectConfigs::cablesID))
{
    startTimerHz(reconcileHz);
}

EffectsEngine::~EffectsEngine()
{
    stopTimer();
}

void EffectsEngine::prepare(const double sampleRate, const int maximumBlockSize)
{
    graph.setPlayConfigDetails(2, 2, sampleRate, maximumBlockSize);
    graph.prepareToPlay(sampleRate, maximumBlockSize);
    stereoScratch.setSize(2, juce::jmax(1, maximumBlockSize));
    isPrepared = true;

    reconcileNow();
}

void EffectsEngine::process(juce::AudioBuffer<float>& buffer)
{
    if (! isPrepared)
        return;

    {
        const juce::SpinLock::ScopedTryLockType lock(cableLock);

        if (lock.isLocked())
            updateSoloSilencing();
    }

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() >= 2)
    {
        juce::AudioBuffer<float> stereo(buffer.getArrayOfWritePointers(), 2, numSamples);
        graph.processBlock(stereo, emptyMidi);
        return;
    }

    // A mono host buffer runs as dual mono, through a scratch sized in prepare().
    if (buffer.getNumChannels() == 1 && numSamples <= stereoScratch.getNumSamples())
    {
        juce::AudioBuffer<float> stereo(stereoScratch.getArrayOfWritePointers(), 2, numSamples);
        stereo.copyFrom(0, 0, buffer, 0, 0, numSamples);
        stereo.copyFrom(1, 0, buffer, 0, 0, numSamples);
        graph.processBlock(stereo, emptyMidi);
        buffer.copyFrom(0, 0, stereo, 0, 0, numSamples);
    }
}

void EffectsEngine::reconcileNow()
{
    using UpdateKind = juce::AudioProcessorGraph::UpdateKind;
    using IOProcessor = juce::AudioProcessorGraph::AudioGraphIOProcessor;

    const NodeID inputNode(inputNodeUid), outputNode(outputNodeUid);

    // 1. The graph's own input and output.
    if (graph.getNodeForId(inputNode) == nullptr)
        graph.addNode(std::make_unique<IOProcessor>(IOProcessor::audioInputNode), inputNode, UpdateKind::none);

    if (graph.getNodeForId(outputNode) == nullptr)
        graph.addNode(std::make_unique<IOProcessor>(IOProcessor::audioOutputNode), outputNode, UpdateKind::none);

    // 2. A node for every occupied slot and every cable, replacing a cable node built for a different cable.
    const auto occupied = patch.getOccupiedSlots();

    for (const int slot : occupied)
        if (graph.getNodeForId(effectNode(slot)) == nullptr)
            graph.addNode(EffectProcessorFactory::create(slot, context), effectNode(slot), UpdateKind::none);

    std::vector<CableRuntime> runtimes;
    std::set<juce::uint32> liveCableUids;
    runtimes.reserve((size_t) patch.getCableCount());

    for (int index = 0; index < patch.getCableCount(); ++index)
    {
        const auto cable = patch.getCable(index);
        const int outputIndex = EffectConfigs::outputCableIndex(cable.source.slot, cable.source.node, cable.sourceCable);
        const auto id = cableNode(outputIndex);

        auto* node = graph.getNodeForId(id);
        auto* gain = node != nullptr ? dynamic_cast<CableGainProcessor*>(node->getProcessor()) : nullptr;

        if (gain != nullptr && ! (gain->getCable() == cable))
        {
            graph.removeNode(id, UpdateKind::none);
            gain = nullptr;
        }

        if (gain == nullptr)
        {
            auto created = std::make_unique<CableGainProcessor>(
                cable,
                router.readFor(ModulationTargets::effectCableGainTarget(cable.source.slot, true, cable.source.node, cable.sourceCable)),
                router.readFor(ModulationTargets::effectCableGainTarget(cable.destination.slot, false, cable.destination.node, cable.destinationCable)),
                router.readFor(ModulationTargets::effectCableMuteTarget(cable.source.slot, cable.sourceCable)));

            gain = created.get();
            graph.addNode(std::move(created), id, UpdateKind::none);
        }

        liveCableUids.insert(id.uid);

        CableRuntime runtime;
        runtime.solo = router.readFor(ModulationTargets::effectCableSoloTarget(cable.source.slot, cable.sourceCable));
        runtime.sourceSlot = cable.source.slot;
        runtime.sourceNode = cable.source.node;
        runtime.destinationSlot = cable.destination.slot;
        runtime.destinationNode = cable.destination.node;
        runtime.gain = gain;
        runtimes.push_back(runtime);
    }

    // 3. Swapped in before any node is removed, so the audio thread never holds a pointer to a removed gain.
    {
        const juce::SpinLock::ScopedLockType lock(cableLock);
        liveCables.swap(runtimes);
    }

    // 4. Every node the patch no longer has.
    std::vector<NodeID> stale;

    for (auto* node : graph.getNodes())
    {
        const auto uid = node->nodeID.uid;

        if (uid >= cableNodeBase)
        {
            if (liveCableUids.count(uid) == 0)
                stale.push_back(node->nodeID);
        }
        else if (uid >= effectNodeBase)
        {
            if (! patch.isOccupied((int) (uid - effectNodeBase)))
                stale.push_back(node->nodeID);
        }
    }

    for (const auto id : stale)
        graph.removeNode(id, UpdateKind::none);

    // 5. Exactly the connections the patch describes.
    std::set<juce::AudioProcessorGraph::Connection> wanted;

    const auto connectStereo = [&wanted](const NodeID source, const int sourceChannel, const NodeID destination, const int destinationChannel)
    {
        for (int channel = 0; channel < 2; ++channel)
            wanted.insert({ { source, sourceChannel + channel }, { destination, destinationChannel + channel } });
    };

    connectStereo(inputNode, 0, effectNode(EffectConfigs::audioInSlot(0)), 0);
    connectStereo(effectNode(EffectConfigs::audioOutSlot()), 0, outputNode, 0);

    for (const auto& runtime : liveCables)
    {
        const auto id = cableNode(EffectConfigs::outputCableIndex(runtime.sourceSlot, runtime.sourceNode,
                                                                  runtime.gain->getCable().sourceCable));
        connectStereo(effectNode(runtime.sourceSlot), 0, id, 0);
        connectStereo(id, 0, effectNode(runtime.destinationSlot), 2 * runtime.destinationNode);
    }

    for (const auto& connection : graph.getConnections())
        if (wanted.count(connection) == 0)
            graph.removeConnection(connection, UpdateKind::none);

    for (const auto& connection : wanted)
        if (! graph.isConnected(connection))
            graph.addConnection(connection, UpdateKind::none);

    // 6. One rebuild for everything above.
    graph.rebuild();

    if (const int latency = graph.getLatencySamples(); latency != latencySamples)
    {
        latencySamples = latency;

        if (onLatencyChanged)
            onLatencyChanged(latencySamples);
    }

    // 7.
    seenOccupiedVersion = domainState.getVersion(occupiedHandle);
    seenCablesVersion = domainState.getVersion(cablesHandle);
}

void EffectsEngine::timerCallback()
{
    if (domainState.getVersion(occupiedHandle) != seenOccupiedVersion
        || domainState.getVersion(cablesHandle) != seenCablesVersion)
        reconcileNow();
}

void EffectsEngine::updateSoloSilencing() noexcept
{
    const CableRuntime* soloed = nullptr;

    for (const auto& runtime : liveCables)
    {
        if (runtime.solo.valueFor(ModulationRouter::voicelessIndex) > 0.5f)
        {
            soloed = &runtime;
            break;
        }
    }

    for (const auto& runtime : liveCables)
    {
        const bool sharesNode = soloed != nullptr && &runtime != soloed
                                && ((runtime.sourceSlot == soloed->sourceSlot && runtime.sourceNode == soloed->sourceNode)
                                    || (runtime.destinationSlot == soloed->destinationSlot
                                        && runtime.destinationNode == soloed->destinationNode));

        runtime.gain->setSilenced(sharesNode);
    }
}
