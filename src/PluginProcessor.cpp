/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/Presets/PresetFormat.h"
#include "Core/Serialization/PresetSerializer.h"

#include <cmath>
#include <optional>

//==============================================================================

AddictiveAudioProcessor::AddictiveAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    ), registry(*this, tempoSource), effectsPatch(domainState, registry), modulationRouter(registry, domainState),
      modulatorRoster(modulationRouter, registry, domainState),
      generatorRoster(modulationRouter, registry, domainState),
      generatorBank(registry, domainState, modulationRouter, generatorRoster),
      effectsEngine(effectsPatch, registry, domainState, modulationRouter, tempoSource, generatorBank.getPool().getLastTriggeredNote()),
      globalPresetTarget(registry, domainState, presetSession, [this] { reconcileEffectsIfOnMessageThread(); },
                         [this](const juce::ValueTree& state) { modulatorRoster.seedLegacyOrder(state); })
#endif
{
    // Registered here rather than in the router's own constructor, because the router holds sources
    // by reference and owns none of them -- which is what lets a test drive it with fakes.
    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        lfoOscillators[(size_t) instance] = std::make_unique<LfoOscillator>(modulationRouter, domainState, instance);
        modulationRouter.addSource(ModulationTargets::lfoSource(instance), *lfoOscillators[(size_t) instance]);
    }

    for (int instance = 0; instance < Constants::modWheelInstanceCap; ++instance)
    {
        modWheelSources[(size_t) instance] = std::make_unique<ModWheelSource>(registry, domainState, instance);
        modulationRouter.addSource(ModulationTargets::modWheelSource(instance), *modWheelSources[(size_t) instance]);
    }

    modulationRouter.addSource(ModulationSourceId::AmpEnv, generatorBank.getPool().getAmpEnvelopeSource());

    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        envelopeSources[(size_t) instance] = std::make_unique<EnvelopeSource>(modulationRouter, instance);
        modulationRouter.addSource(ModulationTargets::envelopeSource(instance), *envelopeSources[(size_t) instance]);
    }

    registry.bindModeSources(domainState);

    effectsEngine.onLatencyChanged = [this](const int latency) { setLatencySamples(latency); };

    // A reused slot must never show the removed instance's preset name.
    effectsPatch.onInstanceRemoved = [this](const int slot)
    {
        presetSession.forget(PresetSession::effectKey(slot));

        // A modulation must not outlive the effect it drives, or a later instance in the slot would inherit it.
        const int base = ModulationTargets::effectInstanceBase(slot);

        for (const auto target : modulationRouter.getBoundTargets())
            if ((int) target >= base && (int) target < base + ModulationTargets::effectInstanceStride)
                modulationRouter.removeAllAssignmentsOn(target);
    };

    // Likewise for a cable, whose cable slot a later cable reuses.
    effectsPatch.onCableDisconnected = [this](const EffectsPatch::Cable& cable)
    {
        for (const auto target : { ModulationTargets::effectCableGainTarget(cable.source.slot, true, cable.source.node, cable.sourceCable),
                                   ModulationTargets::effectCableGainTarget(cable.destination.slot, false, cable.destination.node,
                                                                            cable.destinationCable),
                                   ModulationTargets::effectCableMuteTarget(cable.source.slot, cable.sourceCable),
                                   ModulationTargets::effectCableSoloTarget(cable.source.slot, cable.sourceCable) })
            modulationRouter.removeAllAssignmentsOn(target);
    };

    pitchBendParameter = registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::pitchBendID);
    modWheelParameter = registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::modWheelID);
}

const juce::String AddictiveAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AddictiveAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool AddictiveAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool AddictiveAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double AddictiveAudioProcessor::getTailLengthSeconds() const
{
    // The reverb's longest decay.
    return 30.0;
}

int AddictiveAudioProcessor::getNumPrograms()
{
    return 1;
}

int AddictiveAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AddictiveAudioProcessor::setCurrentProgram(int index)
{
}

const juce::String AddictiveAudioProcessor::getProgramName(int index)
{
    return {};
}

void AddictiveAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
}

void AddictiveAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // The render counter restarts here, which is what makes a render reproducible: a free-running
    // modulator's phase is a function of it, so two renders of one preset have to start it at the
    // same place.
    samplesRendered = 0;

    // Before the engine's own prepare, because the engine's modulated reads point into tables this
    // call clears.
    modulationRouter.prepare(sampleRate);

    generatorBank.prepareToPlay(sampleRate, samplesPerBlock);
    busBuffer.setSize(2 * Constants::outputBusCount, Constants::modulationChunkSamples);

    effectsEngine.prepare(sampleRate, samplesPerBlock);
    subBlockMidi.ensureSize(8192);

    keyboardInput.prepare(sampleRate);

    logHistory.add(LogLevel::Info, "Prepared at " + juce::String(sampleRate, 0) + " Hz, "
                                       + juce::String(samplesPerBlock) + "-sample blocks");
}

void AddictiveAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AddictiveAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void AddictiveAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // The only place the playhead may legally be read, per its own documentation -- so the tempo is
    // cached here every block and read from the cache by whatever needs it off the audio thread.
    tempoSource.setFromPlayHead(getPlayHead());

    ModulationContext context;
    context.bpm = tempoSource.getBpmOrFallback();
    context.ppqPosition = tempoSource.getPpqPosition();
    context.isPlaying = tempoSource.isTransportPlaying();
    context.samplesElapsed = samplesRendered;

    // Once per block, and here rather than inside the engine: the transport is the processor's to
    // read, and picking up an assignment change is a per-block job rather than a per-chunk one.
    modulationRouter.beginBlock(context);

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Before the engine, so a key pressed on screen sounds in this block.
    keyboardInput.processBlock(midiMessages, buffer.getNumSamples());
    applyHostWheels(midiMessages);

    // Sub-blocks end on every modulation-chunk boundary, so the effects read each chunk's values and a
    // render does not depend on the host's buffer size.
    int stealsThisBlock = 0;
    int copiesRefusedThisBlock = 0;

    for (int start = 0; start < buffer.getNumSamples();)
    {
        const auto position = samplesRendered + start;
        const int toBoundary = Constants::modulationChunkSamples - (int) (position % Constants::modulationChunkSamples);
        const int length = juce::jmin(toBoundary, buffer.getNumSamples() - start);

        juce::AudioBuffer<float> subBlock(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, length);
        subBlockMidi.clear();
        subBlockMidi.addEvents(midiMessages, start, length, -start);

        juce::AudioBuffer<float> buses(busBuffer.getArrayOfWritePointers(), busBuffer.getNumChannels(), length);

        generatorBank.processBlock(buses, subBlockMidi);
        stealsThisBlock += generatorBank.getPool().getStealCountThisBlock();
        copiesRefusedThisBlock += generatorBank.getCopiesRefusedThisBlock();
        effectsEngine.process(buses);

        // A mono host takes the left channel.
        for (int channel = 0; channel < juce::jmin(2, subBlock.getNumChannels()); ++channel)
            subBlock.copyFrom(channel, 0, buses, channel, 0, length);

        start += length;
    }

    if (stealsThisBlock > 0)
        logHistory.addFromAudioThread(LogLevel::Info, "Voice stolen ({0} this block)", stealsThisBlock);

    if (copiesRefusedThisBlock > 0)
        logHistory.addFromAudioThread(LogLevel::Info, "Unison copies refused ({0} this block)", copiesRefusedThisBlock);

    // The whole block is silenced, so no non-finite sample reaches the host.
    bool outputIsNonFinite = false;

    for (int channel = 0; channel < buffer.getNumChannels() && ! outputIsNonFinite; ++channel)
    {
        const auto* samples = buffer.getReadPointer(channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            if (! std::isfinite(samples[sample]))
            {
                outputIsNonFinite = true;
                break;
            }
        }
    }

    if (outputIsNonFinite)
    {
        buffer.clear();

        if (! outputWasNonFinite)
            logHistory.addFromAudioThread(LogLevel::Error, "Non-finite output caught; block silenced");
    }

    outputWasNonFinite = outputIsNonFinite;

    samplesRendered += buffer.getNumSamples();
}

bool AddictiveAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AddictiveAudioProcessor::createEditor()
{
    return new AddictiveAudioProcessorEditor(*this);
}

void AddictiveAudioProcessor::resetToDefaultState()
{
    globalPresetTarget.resetToDefault();

    logHistory.add(LogLevel::Info, "Init preset loaded");
}

void AddictiveAudioProcessor::resetScopeToDefaultState(const ParameterScope scope)
{
    // The same two calls in the same order as above, narrowed. Both registries already know which of
    // their own entries belong to a scope; the ordering is still this class's to state.
    domainState.resetScopeToDefault(scope);
    registry.resetScopeToDefault(scope);
    reconcileEffectsIfOnMessageThread();
}

void AddictiveAudioProcessor::reconcileEffectsIfOnMessageThread()
{
    // A host may load state from any thread, and the graph may only be edited on the message thread;
    // off it, the engine's timer sees the entries' new versions and reconciles within a frame.
    if (juce::MessageManager::existsAndIsCurrentThread())
        effectsEngine.reconcileNow();
}

void AddictiveAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    destData = PresetSerializer::savePacked(globalPresetTarget.capture());
}

void AddictiveAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto state = PresetSerializer::parsePacked(data, sizeInBytes);

    if (! state.isValid())
    {
        logHistory.add(LogLevel::Warning, "Preset state could not be parsed; nothing was loaded");
        return;
    }

    if (const auto verdict = PresetFormat::check(state, PresetFormat::globalComponentId);
        verdict != PresetFormat::Verdict::Loadable)
    {
        logHistory.add(LogLevel::Warning, PresetFormat::describe(verdict));
        return;
    }

    globalPresetTarget.apply(state);

    logHistory.add(LogLevel::Info, "Preset state loaded (" + juce::String(sizeInBytes) + " bytes)");
}

ParameterRegistry& AddictiveAudioProcessor::getParameterRegistry()
{
    return registry;
}

const AudioTap& AddictiveAudioProcessor::getGeneratorOutputTap(const int generator) const noexcept
{
    return generatorBank.getOutputTap(generator);
}

DomainStateRegistry& AddictiveAudioProcessor::getDomainStateRegistry()
{
    return domainState;
}

PresetSession& AddictiveAudioProcessor::getPresetSession() noexcept
{
    return presetSession;
}

GlobalPresetTarget& AddictiveAudioProcessor::getGlobalPresetTarget() noexcept
{
    return globalPresetTarget;
}

EffectsPatch& AddictiveAudioProcessor::getEffectsPatch() noexcept
{
    return effectsPatch;
}

EffectsEngine& AddictiveAudioProcessor::getEffectsEngine() noexcept
{
    return effectsEngine;
}

TempoSource& AddictiveAudioProcessor::getTempoSource() noexcept
{
    return tempoSource;
}

ModulatorRoster& AddictiveAudioProcessor::getModulatorRoster() noexcept
{
    return modulatorRoster;
}

GeneratorBank& AddictiveAudioProcessor::getGeneratorBank() noexcept
{
    return generatorBank;
}

GeneratorRoster& AddictiveAudioProcessor::getGeneratorRoster() noexcept
{
    return generatorRoster;
}

const LfoOscillator& AddictiveAudioProcessor::getLfoOscillator(const int instance) const noexcept
{
    return *lfoOscillators[(size_t) instance];
}

void AddictiveAudioProcessor::applyHostWheels(const juce::MidiBuffer& midi)
{
    std::optional<float> bend;
    std::optional<float> modWheel;

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (message.isPitchWheel())
        {
            const int value = message.getPitchWheelValue();
            bend = (float) (value - 8192) / (value >= 8192 ? 8191.0f : 8192.0f);
        }
        else if (message.isControllerOfType(1))
        {
            modWheel = (float) message.getControllerValue() / 127.0f;
        }
    }

    if (bend.has_value())
        pitchBendParameter->setValueNotifyingHost(pitchBendParameter->convertTo0to1(*bend));

    if (modWheel.has_value())
        modWheelParameter->setValueNotifyingHost(modWheelParameter->convertTo0to1(*modWheel));
}

KeyboardInput& AddictiveAudioProcessor::getKeyboardInput() noexcept
{
    return keyboardInput;
}

LogHistory& AddictiveAudioProcessor::getLogHistory() noexcept
{
    return logHistory;
}

juce::StringArray& AddictiveAudioProcessor::getConsoleCommandHistory() noexcept
{
    return consoleCommandHistory;
}

ModulationRouter& AddictiveAudioProcessor::getModulationRouter()
{
    return modulationRouter;
}