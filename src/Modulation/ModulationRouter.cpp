/*
  ==============================================================================

    ModulationRouter.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationRouter.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

ModulationRouter::ModulationRouter(ParameterRegistry& registryReference,
                                   DomainStateRegistry& domainStateReference)
    : registry(registryReference),
      domainState(domainStateReference)
{
    assignmentEntry = domainState.resolve(DomainStateConfigs::modAssignmentID);

    if (! assignmentEntry.isValid())
        throw std::runtime_error("ModulationRouter: the modulation assignment entry does not exist");

    stripEntry = domainState.resolve(DomainStateConfigs::modStripID);

    if (! stripEntry.isValid())
        throw std::runtime_error("ModulationRouter: the modulation strip entry does not exist");

    orderEntry = domainState.resolve(DomainStateConfigs::modulatorOrderID);
    sourceActive.fill(true);

    bindingIndexForTarget.assign((size_t) ModulationTargets::largestTargetNumber + 1, -1);

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const auto bindOwnParameter = [this, generator](const ModTarget target, const juce::String& id)
        {
            bindParameter(ModulationTargets::generatorTarget(generator, target), ParameterConfigs::generatorID(generator, id));
        };

        const auto bindOwnEntry = [this, generator](const ModTarget target, const juce::String& id, const juce::String& name)
        {
            bindEntry(ModulationTargets::generatorTarget(generator, target), DomainStateConfigs::generatorEntryID(generator, id),
                      ParameterConfigs::generatorDisplayName(generator, name));
        };

        bindOwnParameter(ModTarget::Osc1_Octave,          ParameterConfigs::octaveID);
        bindOwnParameter(ModTarget::Osc1_Semitone,        ParameterConfigs::semitoneID);
        bindOwnParameter(ModTarget::Osc1_Cent,            ParameterConfigs::centID);
        bindOwnParameter(ModTarget::Osc1_CoarsePitch,     ParameterConfigs::coarsePitchID);
        bindOwnParameter(ModTarget::Osc1_FrequencyOffset, ParameterConfigs::frequencyOffsetID);

        bindOwnParameter(ModTarget::Osc1_HarmonicPhase,     ParameterConfigs::basicsPhaseID);
        bindOwnParameter(ModTarget::Osc1_HarmonicRandomize, ParameterConfigs::basicsRandomizeID);
        bindOwnParameter(ModTarget::Osc1_HarmonicCount,     ParameterConfigs::basicsCountID);

        bindOwnParameter(ModTarget::Osc1_OutputVolume, ParameterConfigs::oscVolumeID);
        bindOwnEntry(ModTarget::Osc1_OutputMute,     DomainStateConfigs::oscMuteID,     "Mute");
        bindOwnEntry(ModTarget::Osc1_OutputPolarity, DomainStateConfigs::oscPolarityID, "Invert");
        bindOwnEntry(ModTarget::Osc1_OutputHardClip, DomainStateConfigs::oscHardClipID, "Hard Clip");
        bindOwnEntry(ModTarget::Osc1_OutputSoftClip, DomainStateConfigs::oscSoftClipID, "Soft Clip");
        bindOwnEntry(ModTarget::Osc1_OutputAmpEnv,   DomainStateConfigs::oscAmpEnvID,   "Amp Env");
    }

    bindParameter(ModTarget::AmpEnv_Attack,  ParameterConfigs::ampEnvAttackID);
    bindParameter(ModTarget::AmpEnv_Hold,    ParameterConfigs::ampEnvHoldID);
    bindParameter(ModTarget::AmpEnv_Decay,   ParameterConfigs::ampEnvDecayID);
    bindParameter(ModTarget::AmpEnv_Sustain, ParameterConfigs::ampEnvSustainID);
    bindParameter(ModTarget::AmpEnv_Release, ParameterConfigs::ampEnvReleaseID);
    bindParameter(ModTarget::AmpEnv_AttackTension,  ParameterConfigs::ampEnvAttackTensionID);
    bindParameter(ModTarget::AmpEnv_DecayTension,   ParameterConfigs::ampEnvDecayTensionID);
    bindParameter(ModTarget::AmpEnv_ReleaseTension, ParameterConfigs::ampEnvReleaseTensionID);

    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        bindParameter(ModulationTargets::lfoTarget(instance, ModulationTargets::lfoRateOffset),
                      ParameterConfigs::lfoRateID(instance));
        bindEntry(ModulationTargets::lfoTarget(instance, ModulationTargets::lfoTimebaseOffset),
                  DomainStateConfigs::lfoTimebaseID(instance), "LFO " + juce::String(instance + 1) + " Timebase");
    }

    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        using Targets = ModulationTargets;

        bindParameter(Targets::envelopeTarget(instance, Targets::envAttackOffset),  ParameterConfigs::envAttackID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envHoldOffset),    ParameterConfigs::envHoldID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envDecayOffset),   ParameterConfigs::envDecayID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envSustainOffset), ParameterConfigs::envSustainID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envReleaseOffset), ParameterConfigs::envReleaseID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envAttackTensionOffset),  ParameterConfigs::envAttackTensionID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envDecayTensionOffset),   ParameterConfigs::envDecayTensionID(instance));
        bindParameter(Targets::envelopeTarget(instance, Targets::envReleaseTensionOffset), ParameterConfigs::envReleaseTensionID(instance));
    }

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        {
            bindParameter(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthVolumeTarget(block)),
                          ParameterConfigs::insertDepthVolumeID(generator, block));
            bindParameter(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthPhaseTarget(block)),
                          ParameterConfigs::insertDepthPhaseID(generator, block));
            bindParameter(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthRatioTarget(block)),
                          ParameterConfigs::insertDepthRatioID(generator, block));

            for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
                bindParameter(ModulationTargets::generatorTarget(generator, ModulationTargets::insertParamTarget(block, index)),
                              ParameterConfigs::insertParamID(generator, block, index));
        }
    }

    for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
    {
        const auto type = EffectConfigs::typeOfSlot(slot);
        const auto& info = EffectConfigs::info(type);
        const auto instanceName = EffectConfigs::instanceName(slot);

        for (int index = 0; index < (int) EffectParameterSpecs::specsFor(type).size(); ++index)
            bindParameter(ModulationTargets::effectParamTarget(slot, index),
                          EffectParameterSpecs::parameterId(slot, index));

        // Audio In and Audio Out have nothing to bypass: each has only one side.
        if (info.inputNodes > 0 && info.outputNodes > 0)
            bindEntryElement(ModulationTargets::effectBypassTarget(slot), EffectConfigs::bypassID, slot,
                             instanceName + " Bypass");

        for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
        {
            for (int node = 0; node < info.inputNodes; ++node)
                bindParameter(ModulationTargets::effectCableGainTarget(slot, false, node, cable),
                              EffectParameterSpecs::cableGainId(slot, false, node, cable));

            for (int node = 0; node < info.outputNodes; ++node)
                bindParameter(ModulationTargets::effectCableGainTarget(slot, true, node, cable),
                              EffectParameterSpecs::cableGainId(slot, true, node, cable));

            if (info.outputNodes > 0)
            {
                const auto cableName = instanceName + " Cable " + juce::String(cable + 1);
                const int element = EffectConfigs::outputCableIndex(slot, 0, cable);

                bindEntryElement(ModulationTargets::effectCableMuteTarget(slot, cable), EffectConfigs::cableMuteID,
                                 element, cableName + " Mute");
                bindEntryElement(ModulationTargets::effectCableSoloTarget(slot, cable), EffectConfigs::cableSoloID,
                                 element, cableName + " Solo");
            }
        }
    }

    for (int source = 0; source < Constants::matrixSlotCount; ++source)
    {
        for (int other = 0; other < Constants::matrixSlotCount; ++other)
            bindParameter(ModulationTargets::modAmountTarget(source, other), MixConfigs::modAmountID(source, other));

        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            bindParameter(ModulationTargets::sendLevelTarget(source, channel), MixConfigs::sendLevelID(source, channel));
    }

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        using Targets = ModulationTargets;

        const auto name = MixConfigs::channelName(channel);

        bindParameter(Targets::channelTarget(channel, Targets::mixerVolumeOffset), MixConfigs::channelVolumeID(channel));
        bindParameter(Targets::channelTarget(channel, Targets::mixerPanOffset),    MixConfigs::channelPanID(channel));
        bindParameter(Targets::channelTarget(channel, Targets::mixerWidthOffset),  MixConfigs::channelWidthID(channel));
        bindEntryElement(Targets::channelTarget(channel, Targets::mixerMuteOffset), MixConfigs::channelMuteID, channel, name + " Mute");
        bindEntryElement(Targets::channelTarget(channel, Targets::mixerSoloOffset), MixConfigs::channelSoloID, channel, name + " Solo");
    }

    bindAmountTargets();
    bindDepthTargets();

    // Sized from the binding table, which is complete and immutable from here on. Every pointer a
    // ModulatedRead carries is taken from these, so they must never be resized again.
    resolved.assign(bindings.size() * (size_t) rowWidth, 0.0f);
    assignmentCounts = std::vector<std::atomic<int>>(bindings.size());
    published = std::vector<std::atomic<float>>(bindings.size());
    stripAmounts.assign(bindings.size(), 1.0f);
    stripBypassed.assign(bindings.size(), 0);

    for (size_t index = 0; index < bindings.size(); ++index)
    {
        assignmentCounts[index].store(0, std::memory_order_relaxed);
        published[index].store(baseValueOf(bindings[index]), std::memory_order_relaxed);
    }

    drivenBindings.reserve(bindings.size());
    drivenAmountBindings.reserve(bindings.size());
    drivenDepthBindings.reserve(bindings.size());
    writtenDepthSlots.reserve((size_t) Constants::maxModulationAssignments);
    countedBindings.reserve((size_t) Constants::maxModulationAssignments);
}

void ModulationRouter::bindAmountTargets()
{
    realBindingCount = bindings.size();
    amountBindingFor.assign(realBindingCount, -1);
    amountBases = std::vector<std::atomic<float>>(realBindingCount);

    for (size_t index = 0; index < realBindingCount; ++index)
    {
        amountBases[index].store(1.0f, std::memory_order_relaxed);

        TargetBinding binding;
        binding.base = &amountBases[index];
        binding.displayName = bindings[index].displayName + " Amount";
        binding.range = juce::NormalisableRange<float>(0.0f, 1.0f);

        amountBindingFor[index] = (int) bindings.size();
        boundTargets.push_back(ModulationTargets::amountTargetFor(boundTargets[index]));
        bindings.push_back(binding);
    }
}

void ModulationRouter::bindDepthTargets()
{
    depthBindingStart = bindings.size();

    const auto slots = realBindingCount * (size_t) ModulationTargets::routerDepthSlotsPerTarget;
    depthBindingFor.assign(slots, -1);
    depthBases = std::vector<std::atomic<float>>(slots);

    for (auto& depthBase : depthBases)
        depthBase.store(0.0f, std::memory_order_relaxed);

    for (size_t real = 0; real < realBindingCount; ++real)
    {
        for (int source = (int) ModulationSourceId::None + 1; source < ModulationTargets::sourceIdCount; ++source)
        {
            for (int occurrence = 0; occurrence < ModulationTargets::maxAssignmentsPerPair; ++occurrence)
            {
                const auto slot = depthSlotOf(real, source, occurrence);

                TargetBinding binding;
                binding.base = &depthBases[slot];
                binding.displayName = bindings[real].displayName + " Depth";
                binding.range = juce::NormalisableRange<float>(-1.0f, 1.0f);

                depthBindingFor[slot] = (int) bindings.size();
                boundTargets.push_back(ModulationTargets::depthTargetFor((ModulationSourceId) source, boundTargets[real],
                                                                         occurrence));
                bindings.push_back(binding);
            }
        }
    }
}

//==============================================================================

void ModulationRouter::bindParameter(const ModTarget target, const juce::String& parameterID)
{
    auto& apvts = registry.getAudioProcessorValueTreeState();

    auto* parameter = apvts.getParameter(parameterID);
    auto* raw = apvts.getRawParameterValue(parameterID);

    if (parameter == nullptr || raw == nullptr)
        throw std::runtime_error("ModulationRouter: target " + std::to_string((int) target)
                                 + " names parameter '" + parameterID.toStdString()
                                 + "', which does not exist");

    TargetBinding binding;
    binding.base = raw;
    binding.parameter = parameter;
    binding.displayName = parameter->getName(64);
    binding.range = parameter->getNormalisableRange();
    binding.isDomainState = false;

    bindingIndexForTarget[(size_t) target] = (int) bindings.size();
    boundTargets.push_back(target);
    bindings.push_back(binding);
}

void ModulationRouter::bindEntry(const ModTarget target, const juce::String& entryID,
                                 const juce::String& displayName)
{
    bindEntryElement(target, entryID, 0, displayName);
}

void ModulationRouter::bindEntryElement(const ModTarget target, const juce::String& entryID, const int element,
                                        const juce::String& displayName)
{
    const auto handle = domainState.resolve(entryID);

    if (! handle.isValid())
        throw std::runtime_error("ModulationRouter: target " + std::to_string((int) target)
                                 + " names domain-state entry '" + entryID.toStdString()
                                 + "', which does not exist");

    const auto range = domainState.getRange(handle);

    TargetBinding binding;
    binding.base = domainState.getRawPointer(handle, element);
    binding.entry = handle;
    binding.displayName = displayName;
    binding.range = juce::NormalisableRange<float>(range.getStart(), range.getEnd());
    binding.kind = domainState.getKind(handle);
    binding.isDomainState = true;

    bindingIndexForTarget[(size_t) target] = (int) bindings.size();
    boundTargets.push_back(target);
    bindings.push_back(binding);
}

int ModulationRouter::indexFor(const ModTarget target) const noexcept
{
    // A depth target resolves through its real target, and the depth of an amount or a depth resolves to nothing.
    if (ModulationTargets::isDepthTarget(target))
    {
        const int real = indexFor(ModulationTargets::depthBaseTargetOf(target));
        const int source = (int) ModulationTargets::depthSourceOf(target);

        if (real < 0 || (size_t) real >= realBindingCount || source >= ModulationTargets::sourceIdCount)
            return -1;

        return depthBindingFor[depthSlotOf((size_t) real, source, ModulationTargets::depthOccurrenceOf(target))];
    }

    // An amount target resolves through its base, and an amount of an amount resolves to nothing.
    if (ModulationTargets::isAmountTarget(target))
    {
        const auto base = ModulationTargets::baseTargetOf(target);

        if (ModulationTargets::isAmountTarget(base))
            return -1;

        const int real = indexFor(base);
        return real >= 0 && (size_t) real < realBindingCount ? amountBindingFor[(size_t) real] : -1;
    }

    const auto number = (size_t) target;

    if (number >= bindingIndexForTarget.size())
        return -1;

    return bindingIndexForTarget[number];
}

float ModulationRouter::playheadFor(const ModulationSourceId source) const noexcept
{
    const auto* found = sourceFor(source);
    return found != nullptr ? found->getPlayheadPosition() : -1.0f;
}

ModulationSource* ModulationRouter::sourceFor(const ModulationSourceId id) const noexcept
{
    const auto slot = (size_t) id;

    if (slot >= sources.size())
        return nullptr;

    return sources[slot];
}

float ModulationRouter::baseValueOf(const TargetBinding& binding) const noexcept
{
    return binding.base != nullptr ? binding.base->load(std::memory_order_relaxed) : 0.0f;
}

//==============================================================================

void ModulationRouter::prepare(const double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

    std::fill(resolved.begin(), resolved.end(), 0.0f);

    for (auto* source : sources)
        if (source != nullptr)
            source->prepare(sampleRate);

    // Forced stale, so the first beginBlock() after a prepare rebuilds rather than trusting a version
    // it recorded in a previous render.
    hasReadAssignments = false;
    lastTriggeredVoice = 0;
}

void ModulationRouter::addSource(const ModulationSourceId id, ModulationSource& source)
{
    const auto slot = (size_t) id;

    jassert(slot < sources.size());

    if (slot < sources.size())
        sources[slot] = &source;
}

//==============================================================================

void ModulationRouter::beginBlock(const ModulationContext& blockContext)
{
    context = blockContext;

    const auto version = domainState.getVersion(assignmentEntry);
    const auto strips = domainState.getVersion(stripEntry);
    const auto order = domainState.getVersion(orderEntry);

    // Version-gated, so a block with no assignment change costs two relaxed loads. Compared for
    // inequality only -- the counter wraps, and a wrap is indistinguishable from any other change.
    if (hasReadAssignments && version == assignmentVersion && strips == stripVersion && order == orderVersion)
        return;

    assignmentVersion = version;
    stripVersion = strips;
    orderVersion = order;
    hasReadAssignments = true;

    // The strips first, because the driven list built next skips a bypassed strip's target.
    refreshStrips();
    refreshAssignments();
}

void ModulationRouter::refreshStrips() noexcept
{
    std::fill(stripAmounts.begin(), stripAmounts.end(), 1.0f);
    std::fill(stripBypassed.begin(), stripBypassed.end(), (std::uint8_t) 0);

    const int count = juce::jlimit(0, Constants::maxModulationAssignments, domainState.getActiveCount(stripEntry));

    for (int index = 0; index < count; ++index)
    {
        const auto target = (ModTarget) (int) std::lround(
                                domainState.get(stripEntry, index, DomainStateConfigs::modStripTargetLane));
        const int binding = indexFor(target);

        if (binding < 0)
            continue;

        stripAmounts[(size_t) binding] = juce::jlimit(0.0f, 1.0f,
                                                      domainState.get(stripEntry, index,
                                                                      DomainStateConfigs::modStripAmountLane));
        stripBypassed[(size_t) binding] = domainState.get(stripEntry, index,
                                                          DomainStateConfigs::modStripBypassLane) > 0.5f ? 1 : 0;
    }

    for (size_t index = 0; index < realBindingCount; ++index)
        amountBases[index].store(stripAmounts[index], std::memory_order_relaxed);
}

void ModulationRouter::refreshAssignments()
{
    const int live = liveBuffer.load(std::memory_order_relaxed);
    const int spare = 1 - live;

    auto& buffer = assignmentBuffers[(size_t) spare];

    const int count = juce::jlimit(0, Constants::maxModulationAssignments,
                                   domainState.getActiveCount(assignmentEntry));

    for (int index = 0; index < count; ++index)
    {
        auto& assignment = buffer[(size_t) index];

        assignment.source = (ModulationSourceId) (int) std::lround(
                                domainState.get(assignmentEntry, index,
                                                DomainStateConfigs::modAssignmentSourceLane));
        assignment.target = (ModTarget) (int) std::lround(
                                domainState.get(assignmentEntry, index,
                                                DomainStateConfigs::modAssignmentTargetLane));
        assignment.depth = juce::jlimit(-1.0f, 1.0f,
                                        domainState.get(assignmentEntry, index,
                                                        DomainStateConfigs::modAssignmentDepthLane));
        assignment.bipolar = domainState.get(assignmentEntry, index,
                                             DomainStateConfigs::modAssignmentBipolarLane) > 0.5f;
        assignment.enabled = domainState.get(assignmentEntry, index,
                                             DomainStateConfigs::modAssignmentEnabledLane) > 0.5f;
    }

    // Counted here rather than stored, since a copy's occurrence follows from list order alone; at most
    // maxModulationAssignments squared comparisons, and only when the list changes.
    for (int index = 0; index < count; ++index)
    {
        auto& assignment = buffer[(size_t) index];
        assignment.occurrence = 0;

        for (int earlier = 0; earlier < index; ++earlier)
            if (buffer[(size_t) earlier].source == assignment.source && buffer[(size_t) earlier].target == assignment.target)
                ++assignment.occurrence;
    }

    assignmentCountsPerBuffer[(size_t) spare] = count;

    // Every slot the last rebuild wrote is cleared first, so a removed assignment's depth binding falls back to zero.
    for (const auto slot : writtenDepthSlots)
        depthBases[slot].store(0.0f, std::memory_order_relaxed);

    writtenDepthSlots.clear();

    for (int index = 0; index < count; ++index)
    {
        const auto& assignment = buffer[(size_t) index];
        const int binding = indexFor(assignment.target);

        if (binding >= 0 && (size_t) binding < realBindingCount
            && juce::isPositiveAndBelow((int) assignment.source, ModulationTargets::sourceIdCount)
            && juce::isPositiveAndBelow(assignment.occurrence, ModulationTargets::maxAssignmentsPerPair))
        {
            const auto slot = depthSlotOf((size_t) binding, (int) assignment.source, assignment.occurrence);

            depthBases[slot].store(assignment.depth, std::memory_order_relaxed);
            writtenDepthSlots.push_back(slot);
        }
    }

    // The per-target counts and the driven list are rebuilt here rather than per chunk, because both
    // change only when the assignment list does -- and the count is what every consumer's read
    // branches on, so recomputing it per chunk would be work nothing could observe.
    for (const int binding : countedBindings)
        assignmentCounts[(size_t) binding].store(0, std::memory_order_relaxed);

    countedBindings.clear();

    drivenBindings.clear();
    drivenAmountBindings.clear();
    drivenDepthBindings.clear();

    for (int index = 0; index < count; ++index)
    {
        const auto& assignment = buffer[(size_t) index];

        if (! assignment.enabled)
            continue;

        const int binding = indexFor(assignment.target);

        if (binding < 0 || sourceFor(assignment.source) == nullptr)
            continue;

        // A bypassed strip's target counts as undriven, so every consumer reads its base.
        if (stripBypassed[(size_t) binding] != 0)
            continue;

        if (assignmentCounts[(size_t) binding].fetch_add(1, std::memory_order_relaxed) == 0)
        {
            countedBindings.push_back(binding);

            if (isDepthBinding(binding))
                drivenDepthBindings.push_back(binding);
            else if (isAmountBinding(binding))
                drivenAmountBindings.push_back(binding);
            else
                drivenBindings.push_back(binding);
        }
    }

    refreshActiveSources(buffer, count);

    liveBuffer.store(spare, std::memory_order_release);
}

void ModulationRouter::refreshActiveSources(const std::array<Assignment, Constants::maxModulationAssignments>& buffer,
                                            const int count) noexcept
{
    sourceActive.fill(false);

    // The amp envelope is never listed, and it costs nothing to run.
    sourceActive[(size_t) ModulationSourceId::AmpEnv] = true;

    const auto activate = [this](const int source)
    {
        if (juce::isPositiveAndBelow(source, sourceSlotCount))
            sourceActive[(size_t) source] = true;
    };

    for (int index = 0; index < domainState.getActiveCount(orderEntry); ++index)
        activate((int) std::lround(domainState.get(orderEntry, index)));

    for (int index = 0; index < count; ++index)
        activate((int) buffer[(size_t) index].source);
}

void ModulationRouter::advanceChunk(const int samples)
{
    for (size_t slot = 0; slot < sources.size(); ++slot)
        if (sources[slot] != nullptr && sourceActive[slot])
            sources[slot]->advance(samples, context);

    // The host reports one bar position per BLOCK and a timeline-locked phase is read per CHUNK, so
    // the position is carried forward here rather than left at the block's start. beginBlock()
    // overwrites it with the host's own number every block, so this never accumulates drift.
    context.ppqPosition += (context.bpm / 60.0) * (double) samples / sampleRate;
    context.samplesElapsed += samples;

    if (drivenBindings.empty() && drivenAmountBindings.empty() && drivenDepthBindings.empty())
        return;

    for (const int binding : drivenDepthBindings)
        seedRow(binding);

    for (const int binding : drivenAmountBindings)
        seedRow(binding);

    for (const int binding : drivenBindings)
        seedRow(binding);

    // Depths and amounts first, because every real assignment is scaled by both resolved values.
    accumulate(Pass::Depths);
    finaliseRows(drivenDepthBindings);

    accumulate(Pass::Amounts);
    finaliseRows(drivenAmountBindings);

    accumulate(Pass::Reals);
    finaliseRows(drivenBindings);
}

void ModulationRouter::seedRow(const int binding) noexcept
{
    // Seeded with the base in NORMALISED space rather than zeroed, because an assignment's depth is
    // an offset from where the user left the control, not a replacement for it. Seeding also means
    // nothing has to clear a row that stopped being driven: a row is only read while its count is
    // above zero, and that count went to zero in the same rebuild that dropped it from this list.
    const float seed = bindings[(size_t) binding].range.convertTo0to1(baseValueOf(bindings[(size_t) binding]));

    float* row = &resolved[(size_t) binding * (size_t) rowWidth];

    std::fill(row, row + rowWidth, seed);
}

void ModulationRouter::accumulate(const Pass pass) noexcept
{
    const int live = liveBuffer.load(std::memory_order_acquire);
    const auto& buffer = assignmentBuffers[(size_t) live];
    const int count = assignmentCountsPerBuffer[(size_t) live];

    for (int index = 0; index < count; ++index)
    {
        const auto& assignment = buffer[(size_t) index];

        if (! assignment.enabled)
            continue;

        const int binding = indexFor(assignment.target);

        if (binding < 0)
            continue;

        const auto kind = isDepthBinding(binding) ? Pass::Depths
                        : isAmountBinding(binding) ? Pass::Amounts
                                                   : Pass::Reals;

        if (kind != pass)
            continue;

        if (stripBypassed[(size_t) binding] != 0)
            continue;

        auto* source = sourceFor(assignment.source);

        if (source == nullptr)
            continue;

        float* row = &resolved[(size_t) binding * (size_t) rowWidth];

        const auto depthOf = [&](const int voice)
        {
            return pass == Pass::Reals ? depthFor(binding, assignment.source, assignment.occurrence, voice, assignment.depth)
                                       : assignment.depth;
        };

        if (source->isPerVoice())
        {
            for (int voice = 0; voice < Constants::maxVoices; ++voice)
            {
                // A bipolar source is read as -0.5 .. +0.5 rather than as -1 .. +1, so a depth of
                // one fills the target's whole range in either polarity instead of filling it at a
                // half. Shaped once per voice rather than per use, so unipolar and bipolar still
                // differ in one expression and nowhere else.
                const float shaped = assignment.bipolar ? source->valueFor(voice) - 0.5f
                                                        : source->valueFor(voice);

                // Depth times amount first, so an amount of exactly one leaves every product bit-identical to the
                // unscaled one.
                row[voice] += (depthOf(voice) * amountFor(binding, voice)) * shaped;
            }

            continue;
        }

        const float value = source->valueFor(0);
        const float shaped = assignment.bipolar ? value - 0.5f : value;

        for (int voice = 0; voice < Constants::maxVoices; ++voice)
            row[voice] += (depthOf(voice) * amountFor(binding, voice)) * shaped;
    }
}

void ModulationRouter::finaliseRows(const std::vector<int>& driven) noexcept
{
    for (const int binding : driven)
    {
        const auto& target = bindings[(size_t) binding];

        float* row = &resolved[(size_t) binding * (size_t) rowWidth];

        for (int voice = 0; voice < Constants::maxVoices; ++voice)
        {
            // Clamped ONCE, after every assignment has been summed: clamping per assignment would
            // make two half-depth modulators reach a different place than one at full depth.
            const float plain = target.range.convertFrom0to1(juce::jlimit(0.0f, 1.0f, row[voice]));

            // A discrete target has no meaning between its steps, so it is quantised on read rather
            // than left to whatever the consumer's own cast does. A Bool is a two-step enum, which
            // puts its boundary at exactly 0.5.
            row[voice] = target.isDomainState && target.kind != DomainStateRegistry::Kind::Float
                             ? std::round(plain)
                             : plain;
        }

        row[voicelessIndex] = row[lastTriggeredVoice];

        published[(size_t) binding].store(row[voicelessIndex], std::memory_order_relaxed);
    }
}

float ModulationRouter::amountFor(const int binding, const int voice) const noexcept
{
    // An amount or depth strip's own amount is a plain value, since neither has an amount target.
    if (isAmountBinding(binding) || isDepthBinding(binding))
        return stripAmounts[(size_t) binding];

    const int amount = amountBindingFor[(size_t) binding];

    if (amount >= 0 && assignmentCounts[(size_t) amount].load(std::memory_order_relaxed) > 0)
        return resolved[(size_t) amount * (size_t) rowWidth + (size_t) voice];

    return stripAmounts[(size_t) binding];
}

float ModulationRouter::depthFor(const int binding, const ModulationSourceId source, const int occurrence,
                                 const int voice, const float plain) const noexcept
{
    if (! juce::isPositiveAndBelow((int) source, ModulationTargets::sourceIdCount)
        || ! juce::isPositiveAndBelow(occurrence, ModulationTargets::maxAssignmentsPerPair))
        return plain;

    const int depth = depthBindingFor[depthSlotOf((size_t) binding, (int) source, occurrence)];

    if (depth >= 0 && assignmentCounts[(size_t) depth].load(std::memory_order_relaxed) > 0)
        return resolved[(size_t) depth * (size_t) rowWidth + (size_t) voice];

    return plain;
}

void ModulationRouter::noteOn(const int voice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
        lastTriggeredVoice = voice;

    for (auto* source : sources)
        if (source != nullptr)
            source->noteOn(voice);
}

void ModulationRouter::noteOnContinuing(const int voice, const int fromVoice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
        lastTriggeredVoice = voice;

    for (auto* source : sources)
        if (source != nullptr)
            source->noteOnContinuing(voice, fromVoice);
}

void ModulationRouter::noteOff(const int voice)
{
    for (auto* source : sources)
        if (source != nullptr)
            source->noteOff(voice);
}

ModulatedRead ModulationRouter::readFor(const ModTarget target) const noexcept
{
    const int binding = indexFor(target);

    if (binding < 0)
        return {};

    ModulatedRead read;
    read.base = bindings[(size_t) binding].base;
    read.resolved = &resolved[(size_t) binding * (size_t) rowWidth];
    read.assignments = &assignmentCounts[(size_t) binding];

    return read;
}

//==============================================================================

int ModulationRouter::getAssignmentCount() const
{
    return juce::jlimit(0, Constants::maxModulationAssignments,
                        domainState.getActiveCount(assignmentEntry));
}

int ModulationRouter::findAssignment(const ModulationSourceId source, const ModTarget target) const
{
    return findAssignment(source, target, 0);
}

int ModulationRouter::findAssignment(const ModulationSourceId source, const ModTarget target, const int occurrence) const
{
    const int count = getAssignmentCount();
    int seen = 0;

    for (int index = 0; index < count; ++index)
    {
        const auto storedSource = (int) std::lround(
                                      domainState.get(assignmentEntry, index,
                                                      DomainStateConfigs::modAssignmentSourceLane));
        const auto storedTarget = (int) std::lround(
                                      domainState.get(assignmentEntry, index,
                                                      DomainStateConfigs::modAssignmentTargetLane));

        if (storedSource == (int) source && storedTarget == (int) target && seen++ == occurrence)
            return index;
    }

    return -1;
}

int ModulationRouter::occurrenceOf(const int index) const
{
    if (! juce::isPositiveAndBelow(index, getAssignmentCount()))
        return -1;

    const auto info = getAssignment(index);
    int occurrence = 0;

    for (int earlier = 0; earlier < index; ++earlier)
    {
        const auto other = getAssignment(earlier);

        if (other.source == info.source && other.target == info.target)
            ++occurrence;
    }

    return occurrence;
}

int ModulationRouter::countAssignments(const ModulationSourceId source, const ModTarget target) const
{
    int total = 0;

    for (int index = 0; index < getAssignmentCount(); ++index)
    {
        const auto info = getAssignment(index);

        if (info.source == source && info.target == target)
            ++total;
    }

    return total;
}

juce::String ModulationRouter::targetName(const ModTarget target) const
{
    const int index = indexFor(target);

    if (index < 0)
        return {};

    return bindings[(size_t) index].displayName;
}

ModulationRouter::AssignmentInfo ModulationRouter::getAssignment(const int index) const
{
    AssignmentInfo info;

    if (! juce::isPositiveAndBelow(index, getAssignmentCount()))
        return info;

    info.source = (ModulationSourceId) (int) std::lround(
                      domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentSourceLane));
    info.target = (ModTarget) (int) std::lround(
                      domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentTargetLane));
    info.depth = domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentDepthLane);
    info.bipolar = domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentBipolarLane) > 0.5f;
    info.enabled = domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentEnabledLane) > 0.5f;

    return info;
}

int ModulationRouter::assign(const ModulationSourceId source, const ModTarget target,
                             const float depth, const bool bipolar)
{
    const int existing = findAssignment(source, target);

    if (existing >= 0)
    {
        writeAssignment(existing, source, target, depth, bipolar, true);

        return existing;
    }

    return appendAssignment(source, target, depth, bipolar);
}

int ModulationRouter::addAssignment(const ModulationSourceId source, const ModTarget target,
                                    const float depth, const bool bipolar)
{
    if (countAssignments(source, target) >= ModulationTargets::maxAssignmentsPerPair)
        return -1;

    return appendAssignment(source, target, depth, bipolar);
}

void ModulationRouter::setAssignmentBipolar(const int index, const bool bipolar)
{
    if (! juce::isPositiveAndBelow(index, getAssignmentCount()))
        return;

    const auto info = getAssignment(index);
    writeAssignment(index, info.source, info.target, info.depth, bipolar, info.enabled);
}

int ModulationRouter::appendAssignment(const ModulationSourceId source, const ModTarget target,
                                       const float depth, const bool bipolar)
{
    const int count = getAssignmentCount();

    if (count >= Constants::maxModulationAssignments)
        return -1;

    // The strip first, so the audio thread never sees an assignment whose strip is still being written.
    if (findStrip(target) < 0)
        appendStrip(target);

    // The lanes first and the count LAST, deliberately: the audio thread reads only as far as the
    // count, so a new assignment becomes visible whole or not at all rather than half-written.
    writeAssignment(count, source, target, depth, bipolar, true);
    domainState.setActiveCount(assignmentEntry, count + 1);

    return count;
}

void ModulationRouter::removeAssignment(const int index)
{
    if (! juce::isPositiveAndBelow(index, getAssignmentCount()))
        return;

    const auto removed = getAssignment(index);
    const auto target = removed.target;
    const int occurrence = occurrenceOf(index);

    removeAssignmentRaw(index);
    pruneStripIfUnassigned(target);

    if (! isRealTarget(target))
        return;

    // An amount with nothing left to scale is routing that does nothing, so it goes with the strip it scaled.
    if (! hasAssignments(target))
        removeAllAssignmentsOn(ModulationTargets::amountTargetFor(target));

    // Likewise a depth with no assignment left to scale; the later copies' depths then move down one,
    // following their copies, so nothing ends up driving the wrong one.
    removeAllAssignmentsOn(ModulationTargets::depthTargetFor(removed.source, target, occurrence));

    for (int later = occurrence + 1; later < ModulationTargets::maxAssignmentsPerPair; ++later)
        retarget(ModulationTargets::depthTargetFor(removed.source, target, later),
                 ModulationTargets::depthTargetFor(removed.source, target, later - 1));
}

void ModulationRouter::retarget(const ModTarget from, const ModTarget to)
{
    for (int index = 0; index < getAssignmentCount(); ++index)
    {
        const auto info = getAssignment(index);

        if (info.target == from)
            writeAssignment(index, info.source, to, info.depth, info.bipolar, info.enabled);
    }

    const int element = findStrip(from);

    if (element >= 0)
        domainState.set(stripEntry, element, (float) (int) to, DomainStateConfigs::modStripTargetLane);
}

void ModulationRouter::removeAssignmentRaw(const int index)
{
    const int count = getAssignmentCount();

    if (! juce::isPositiveAndBelow(index, count))
        return;

    // The count FIRST this time, for the mirror of the reason above: dropping it before the shuffle
    // means the audio thread never walks a list mid-shuffle, only a shorter one it has already seen.
    domainState.setActiveCount(assignmentEntry, count - 1);

    for (int slot = index; slot + 1 < count; ++slot)
        for (int lane = 0; lane < DomainStateConfigs::modAssignmentLaneCount; ++lane)
            domainState.set(assignmentEntry, slot,
                            domainState.get(assignmentEntry, slot + 1, lane), lane);

    // The vacated tail is cleared rather than left, so a later assign() writing into it cannot
    // resurrect half of a removed one if a lane write is ever added without this loop being updated.
    for (int lane = 0; lane < DomainStateConfigs::modAssignmentLaneCount; ++lane)
        domainState.set(assignmentEntry, count - 1, 0.0f, lane);
}

void ModulationRouter::removeAllAssignmentsOn(const ModTarget target)
{
    std::vector<ModulationSourceId> sources;

    for (int index = getAssignmentCount() - 1; index >= 0; --index)
    {
        if (getAssignment(index).target == target)
        {
            sources.push_back(getAssignment(index).source);
            removeAssignmentRaw(index);
        }
    }

    pruneStripIfUnassigned(target);

    // The same cascade removeAssignment() runs; it ends after one level, because an amount or depth target is not real.
    if (! isRealTarget(target))
        return;

    if (! hasAssignments(target))
        removeAllAssignmentsOn(ModulationTargets::amountTargetFor(target));

    removeDepthAssignments(target, sources);
}

void ModulationRouter::removeDepthAssignments(const ModTarget target, const std::vector<ModulationSourceId>& sources)
{
    for (const auto source : sources)
        for (int occurrence = 0; occurrence < ModulationTargets::maxAssignmentsPerPair; ++occurrence)
            removeAllAssignmentsOn(ModulationTargets::depthTargetFor(source, target, occurrence));
}

std::vector<ModulationRouter::OrderedStrip> ModulationRouter::orderedStrips(
    const std::vector<ModulationSourceId>& barOrder) const
{
    const auto rankOf = [&barOrder](const ModulationSourceId source)
    {
        const auto found = std::find(barOrder.begin(), barOrder.end(), source);

        return found != barOrder.end() ? (int) (found - barOrder.begin()) : (int) barOrder.size() + (int) source;
    };

    std::vector<OrderedStrip> strips;
    const int stripCount = juce::jlimit(0, Constants::maxModulationAssignments, domainState.getActiveCount(stripEntry));
    const int count = getAssignmentCount();

    for (int element = 0; element < stripCount; ++element)
    {
        OrderedStrip strip;
        strip.target = (ModTarget) (int) std::lround(domainState.get(stripEntry, element,
                                                                     DomainStateConfigs::modStripTargetLane));
        strip.stripElement = element;

        for (int index = 0; index < count; ++index)
            if (getAssignment(index).target == strip.target)
                strip.assignmentIndices.push_back(index);

        std::sort(strip.assignmentIndices.begin(), strip.assignmentIndices.end(), [&](const int a, const int b)
        {
            return std::make_pair(rankOf(getAssignment(a).source), a) < std::make_pair(rankOf(getAssignment(b).source), b);
        });

        strips.push_back(std::move(strip));
    }

    return strips;
}

void ModulationRouter::addStrip(const ModTarget target)
{
    if (findStrip(target) < 0)
        appendStrip(target);
}

void ModulationRouter::ensureStripsForAssignments()
{
    for (int index = 0; index < getAssignmentCount(); ++index)
        addStrip(getAssignment(index).target);
}

bool ModulationRouter::hasAssignments(const ModTarget target) const
{
    const int count = getAssignmentCount();

    for (int index = 0; index < count; ++index)
        if ((int) std::lround(domainState.get(assignmentEntry, index, DomainStateConfigs::modAssignmentTargetLane))
                == (int) target)
            return true;

    return false;
}

int ModulationRouter::findStrip(const ModTarget target) const
{
    const int count = juce::jlimit(0, Constants::maxModulationAssignments, domainState.getActiveCount(stripEntry));

    for (int index = 0; index < count; ++index)
        if ((int) std::lround(domainState.get(stripEntry, index, DomainStateConfigs::modStripTargetLane))
                == (int) target)
            return index;

    return -1;
}

ModulationRouter::StripInfo ModulationRouter::getStrip(const ModTarget target) const
{
    StripInfo info;
    info.target = target;

    const int element = findStrip(target);

    if (element < 0)
        return info;

    info.amount = juce::jlimit(0.0f, 1.0f, domainState.get(stripEntry, element, DomainStateConfigs::modStripAmountLane));
    info.bypassed = domainState.get(stripEntry, element, DomainStateConfigs::modStripBypassLane) > 0.5f;

    return info;
}

void ModulationRouter::setStripAmount(const ModTarget target, const float amount)
{
    if (! hasAssignments(target))
        return;

    if (findStrip(target) < 0)
        appendStrip(target);

    const int element = findStrip(target);

    if (element >= 0)
        domainState.set(stripEntry, element, juce::jlimit(0.0f, 1.0f, amount), DomainStateConfigs::modStripAmountLane);
}

void ModulationRouter::setStripBypassed(const ModTarget target, const bool bypassed)
{
    if (! hasAssignments(target))
        return;

    if (findStrip(target) < 0)
        appendStrip(target);

    const int element = findStrip(target);

    if (element >= 0)
        domainState.set(stripEntry, element, bypassed ? 1.0f : 0.0f, DomainStateConfigs::modStripBypassLane);
}

void ModulationRouter::appendStrip(const ModTarget target)
{
    const int count = juce::jlimit(0, Constants::maxModulationAssignments, domainState.getActiveCount(stripEntry));

    if (count >= Constants::maxModulationAssignments)
        return;

    // The lanes first and the count last, for the reason assign() gives.
    domainState.set(stripEntry, count, (float) (int) target, DomainStateConfigs::modStripTargetLane);
    domainState.set(stripEntry, count, 1.0f, DomainStateConfigs::modStripAmountLane);
    domainState.set(stripEntry, count, 0.0f, DomainStateConfigs::modStripBypassLane);
    domainState.setActiveCount(stripEntry, count + 1);
}

void ModulationRouter::removeStripAt(const int index)
{
    const int count = juce::jlimit(0, Constants::maxModulationAssignments, domainState.getActiveCount(stripEntry));

    if (! juce::isPositiveAndBelow(index, count))
        return;

    // The count first, for the reason removeAssignmentRaw() gives.
    domainState.setActiveCount(stripEntry, count - 1);

    for (int slot = index; slot + 1 < count; ++slot)
        for (int lane = 0; lane < DomainStateConfigs::modStripLaneCount; ++lane)
            domainState.set(stripEntry, slot, domainState.get(stripEntry, slot + 1, lane), lane);

    for (int lane = 0; lane < DomainStateConfigs::modStripLaneCount; ++lane)
        domainState.set(stripEntry, count - 1, 0.0f, lane);
}

void ModulationRouter::pruneStripIfUnassigned(const ModTarget target)
{
    if (hasAssignments(target))
        return;

    const int element = findStrip(target);

    if (element >= 0)
        removeStripAt(element);
}

void ModulationRouter::writeAssignment(const int index, const ModulationSourceId source,
                                       const ModTarget target, const float depth,
                                       const bool bipolar, const bool enabled)
{
    domainState.set(assignmentEntry, index, (float) (int) source,
                    DomainStateConfigs::modAssignmentSourceLane);
    domainState.set(assignmentEntry, index, (float) (int) target,
                    DomainStateConfigs::modAssignmentTargetLane);
    domainState.set(assignmentEntry, index, juce::jlimit(-1.0f, 1.0f, depth),
                    DomainStateConfigs::modAssignmentDepthLane);
    domainState.set(assignmentEntry, index, bipolar ? 1.0f : 0.0f,
                    DomainStateConfigs::modAssignmentBipolarLane);
    domainState.set(assignmentEntry, index, enabled ? 1.0f : 0.0f,
                    DomainStateConfigs::modAssignmentEnabledLane);
}

juce::String ModulationRouter::nativeDepthText(const ModTarget target, const float depth) const
{
    const int index = indexFor(target);

    if (index < 0)
        return {};

    const auto& binding = bindings[(size_t) index];

    const float baseNorm = juce::jlimit(0.0f, 1.0f, binding.range.convertTo0to1(baseValueOf(binding)));
    const float reachNorm = juce::jlimit(0.0f, 1.0f, baseNorm + depth);

    const float span = binding.range.convertFrom0to1(reachNorm) - binding.range.convertFrom0to1(baseNorm);

    if (binding.parameter == nullptr)
        return juce::String(span, 2);

    // The sign is restored around the parameter's own text, because a formatter renders a VALUE and
    // a span of minus two semitones would otherwise print as the text for plus two.
    const auto magnitude = binding.parameter->getText(binding.range.convertTo0to1(std::abs(span)), 0);

    return (span < 0.0f ? "-" : "") + magnitude + " " + binding.parameter->getLabel();
}

float ModulationRouter::baseNormalised(const ModTarget target) const noexcept
{
    const int binding = indexFor(target);

    if (binding < 0)
        return 0.0f;

    return juce::jlimit(0.0f, 1.0f,
                        bindings[(size_t) binding].range.convertTo0to1(baseValueOf(bindings[(size_t) binding])));
}

float ModulationRouter::publishedNormalised(const ModTarget target) const noexcept
{
    const int binding = indexFor(target);

    if (binding < 0)
        return 0.0f;

    return juce::jlimit(0.0f, 1.0f,
                        bindings[(size_t) binding].range.convertTo0to1(publishedValue(target)));
}

float ModulationRouter::publishedValue(const ModTarget target) const noexcept
{
    const int binding = indexFor(target);

    if (binding < 0)
        return 0.0f;

    if (assignmentCounts[(size_t) binding].load(std::memory_order_relaxed) == 0)
        return baseValueOf(bindings[(size_t) binding]);

    return published[(size_t) binding].load(std::memory_order_relaxed);
}
