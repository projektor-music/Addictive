/*
  ==============================================================================

    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generators/OvertoneGenerator/OvertoneEngine.h"
#include "Core/Parameters/ParameterRegistry.h"

//==============================================================================
/**
    The plugin itself: owns the parameter registry, the audio engine, and the plugin's state.

    Ownership runs one way and is fixed at construction. The registry is built first and the engine
    holds a reference to it, so the declaration order of those two members is load-bearing --
    reversing it would hand the engine a registry that does not exist yet.

    Everything the editor and the engine share, they share through the registry rather than through
    each other. The editor is created on demand and may not exist; nothing here assumes it does.

    Threading: prepareToPlay() and processBlock() belong to the host's audio thread, and the state
    functions to whatever thread the host calls them on -- which is not guaranteed to be either.
*/
class AddictiveAudioProcessor : public juce::AudioProcessor
{
public:
    /**
        Builds the bus layout, then the parameter registry, then the engine on top of it.

        Allocates heavily -- the registry constructs over a thousand parameters here. Does not size
        the engine's voice pool; prepareToPlay() does that, so the processor cannot render until the
        host has called it.
    */
    AddictiveAudioProcessor();

    ~AddictiveAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    /**
        The registry every parameter read goes through.

        Owned by this processor and valid only for as long as it is. Callers cache references and raw
        atomic pointers out of it, so nothing holding one may outlive the processor.
    */
    ParameterRegistry& getParameterRegistry();

private:
    // Polyphony ceiling, passed to the engine as its fixed pool size. Hardcoded here rather than
    // being a shared constant or a user setting, so it is neither configurable nor visible to
    // anything that might want to display it.
    int maxNotes = 32;

    ParameterRegistry registry;
    OvertoneEngine overtoneEngine;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessor)
};