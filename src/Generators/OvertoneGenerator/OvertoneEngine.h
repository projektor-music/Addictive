/*
  ==============================================================================

    OvertoneEngine.h
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ParameterRegistry.h"

#include "Core/Util/Constants.h"

//==============================================================================
/*
*/

class OvertoneEngine
{
public:
    OvertoneEngine(ParameterRegistry& registryReference);
    ~OvertoneEngine();

	void prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes);

    void clear();

	void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    void noteOn(int noteNumber, float velocity);
    void noteOff(int noteNumber);

    double readSample();

private:
    struct ActiveNote
    {
        int midiNote = 0;
        double frequency = 0.0;
        bool isActive = false;

        std::array<float, Constants::harmonicAmount> volumes{};
        std::array<float, Constants::harmonicAmount> phases{};

        std::array<double, Constants::harmonicAmount> recurrenceCoefficients{};

        std::array<double, Constants::harmonicAmount> lastSample{};
        std::array<double, Constants::harmonicAmount> secondLastSample{};
    };

    ParameterRegistry& registry;

    std::vector<ActiveNote> activeNotes;

    double sampleRate = 44100.0;
};