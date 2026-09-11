/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/Serialization/PresetSerializer.h"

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
    ), registry(*this, tempoSource), overtoneEngine(registry, domainState)
#endif
{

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
    return 0.0;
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
    overtoneEngine.prepareToPlay(sampleRate, samplesPerBlock, Constants::maxVoices);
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

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    overtoneEngine.processBlock(buffer, midiMessages);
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
    // Same ordering as setStateInformation(), and for the same reason -- see its comment. Both
    // registries already know how to restore their own declared defaults; what only this class
    // knows is that the plugin has two halves and which order they go back in.
    domainState.resetAllToDefault();
    registry.resetAllToDefault();
}

void AddictiveAudioProcessor::resetScopeToDefaultState(const ParameterScope scope)
{
    // The same two calls in the same order as above, narrowed. Both registries already know which of
    // their own entries belong to a scope; the ordering is still this class's to state.
    domainState.resetScopeToDefault(scope);
    registry.resetScopeToDefault(scope);
}

void AddictiveAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // copyState() first, then augment. A host may call this from a thread that is neither the audio
    // nor the message thread, and JUCE's own documentation names that as the reason copyState()
    // exists -- so mutating apvts.state in place to attach the domain-state node would be a data
    // race against whatever the message thread is doing to the same tree.
    auto state = registry.getAudioProcessorValueTreeState().copyState();
    domainState.writeInto(state);

    destData = PresetSerializer::savePacked(state);
}

void AddictiveAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto state = PresetSerializer::parsePacked(data, sizeInBytes);

    if (! state.isValid())
        return;

    // Domain state first, parameters second, and the order is not arbitrary: replaceState() sends
    // the parameter changes onward immediately, so anything listening would otherwise see the new
    // parameters against the old domain state for the length of that call.
    domainState.readFrom(state);

    registry.getAudioProcessorValueTreeState().replaceState(state);
}

ParameterRegistry& AddictiveAudioProcessor::getParameterRegistry()
{
    return registry;
}

const AudioTap& AddictiveAudioProcessor::getGeneratorOutputTap() const noexcept
{
    return overtoneEngine.getOutputTap();
}

DomainStateRegistry& AddictiveAudioProcessor::getDomainStateRegistry()
{
    return domainState;
}