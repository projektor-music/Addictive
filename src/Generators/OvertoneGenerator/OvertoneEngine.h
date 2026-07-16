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

        int activeHarmonicCount = 0;
        std::uint64_t noteOnSequence = 0;
        std::uint64_t samplesSinceLastRetune = 0;
        double frequencyOffsetAtLastRetune = 0.0;

        std::array<float, Constants::harmonicAmount> volumes{};
        std::array<float, Constants::harmonicAmount> phases{};

        std::array<double, Constants::harmonicAmount> recurrenceCoefficients{};

        std::array<double, Constants::harmonicAmount> lastSample{};
        std::array<double, Constants::harmonicAmount> secondLastSample{};

        std::array<bool, Constants::harmonicAmount> harmonicIsAudible{};
        std::array<double, Constants::harmonicAmount> phaseAccumulator{};
    };

    ActiveNote& allocateNote(int noteNumber);

    double computeTunedFrequency(int midiNote) const;
    int computeActiveHarmonicCount(double frequency) const;
    void retuneHarmonics(ActiveNote& note, double newFrequency);

    bool tuningParametersChanged();
    void retuneAllActiveNotes();

    struct TuningParameterPointers
    {
        std::atomic<float>* octave = nullptr;
        std::atomic<float>* semitone = nullptr;
        std::atomic<float>* cent = nullptr;
        std::atomic<float>* coarsePitch = nullptr;
        std::atomic<float>* frequencyOffset = nullptr;
    };
    TuningParameterPointers tuningParams;

    std::array<float, 5> lastSeenTuningValues { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    int samplesSinceLastPeriodicRetune = 0;

    ParameterRegistry& registry;

    std::vector<ActiveNote> activeNotes;

    std::uint64_t nextNoteOnSequence = 0;

    double sampleRate = 44100.0;
};