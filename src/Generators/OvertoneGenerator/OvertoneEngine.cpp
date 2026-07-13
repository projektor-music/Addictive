/*
  ==============================================================================

    OvertoneEngine.cpp
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneEngine.h"

#include <algorithm>

//==============================================================================

OvertoneEngine::OvertoneEngine(ParameterRegistry& registry)
    : registry(registry)
{
    tuningParams.octave          = registry.getRawParameterPointer(ParameterConfigs::octaveID);
    tuningParams.semitone        = registry.getRawParameterPointer(ParameterConfigs::semitoneID);
    tuningParams.cent            = registry.getRawParameterPointer(ParameterConfigs::centID);
    tuningParams.coarsePitch     = registry.getRawParameterPointer(ParameterConfigs::coarsePitchID);
    tuningParams.frequencyOffset = registry.getRawParameterPointer(ParameterConfigs::frequencyOffsetID);
}

OvertoneEngine::~OvertoneEngine()
{

}

void OvertoneEngine::prepareToPlay(double sampleRate, int /*samplesPerBlock*/, int maxNotes)
{
    this->sampleRate = sampleRate;
    activeNotes.assign(maxNotes, ActiveNote{});
}

void OvertoneEngine::clear()
{
    for (auto& note : activeNotes)
        note = ActiveNote{};
}

OvertoneEngine::ActiveNote& OvertoneEngine::allocateNote(int noteNumber)
{
    juce::ignoreUnused(noteNumber);

    for (auto& note : activeNotes)
        if (!note.isActive)
            return note;

    // All voices in use: steal the oldest-triggered one.
    auto oldest = std::min_element(activeNotes.begin(), activeNotes.end(),
        [](const ActiveNote& a, const ActiveNote& b) { return a.noteOnSequence < b.noteOnSequence; });
    return *oldest;
}

// generates a fully mono signal, should be mapped to all channels of the output buffer
void OvertoneEngine::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    auto midiIterator = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        while (midiIterator != midiEnd && (*midiIterator).samplePosition == sample)
        {
            const auto currentMessage = (*midiIterator).getMessage();

            if (currentMessage.isNoteOn())
            {
                noteOn(currentMessage.getNoteNumber(), currentMessage.getVelocity());
            }
            else if (currentMessage.isNoteOff())
            {
                noteOff(currentMessage.getNoteNumber());
            }

            ++midiIterator;
        }

        float output = readSample();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, output);
    }
}

void OvertoneEngine::noteOn(int noteNumber, float velocity)
{
    juce::ignoreUnused(velocity);

    ActiveNote& note = allocateNote(noteNumber);
    note = ActiveNote{};

    note.midiNote = noteNumber;
    note.frequency = juce::MidiMessage::getMidiNoteInHertz(noteNumber);
    note.isActive = true;
    note.noteOnSequence = nextNoteOnSequence++;

    for (int harmonicIndex = 0; harmonicIndex < Constants::harmonicAmount; ++harmonicIndex)
    {
        double harmonicFrequency = note.frequency * (harmonicIndex + 1);

        if (harmonicFrequency < sampleRate / 2.0)
        {
            note.volumes[harmonicIndex] = registry.getParameterValue(ParameterConfigs::harmonicVolumeID(harmonicIndex));
            note.phases[harmonicIndex] = registry.getParameterValue(ParameterConfigs::harmonicPhaseID(harmonicIndex));

            double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;

            note.recurrenceCoefficients[harmonicIndex] = 2.0 * std::cos(angularFrequency);

            double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[harmonicIndex];

            note.lastSample[harmonicIndex] = std::sin(phaseRadians);
            note.secondLastSample[harmonicIndex] = std::sin(phaseRadians - angularFrequency);
        }
    }
}

void OvertoneEngine::noteOff(int noteNumber)
{
    for (auto& note : activeNotes)
    {
        if (note.midiNote == noteNumber)
            note.isActive = false;
    }
}

double OvertoneEngine::readSample()
{
    double output = 0.0;

    for (auto& note : activeNotes)
    {
        if (!note.isActive)
            continue;

        double noteOut = 0.0;

        for (int harmonicIndex = 0;harmonicIndex < Constants::harmonicAmount; ++harmonicIndex)
        {
            double harmonicFrequency = note.frequency * (harmonicIndex + 1);

            if (harmonicFrequency < sampleRate / 2.0)
            {
                double y = note.recurrenceCoefficients[harmonicIndex] * note.lastSample[harmonicIndex] - note.secondLastSample[harmonicIndex];

                note.secondLastSample[harmonicIndex] = note.lastSample[harmonicIndex];

                note.lastSample[harmonicIndex] = y;

                noteOut += y * note.volumes[harmonicIndex];
            }
        }

        output += noteOut;
    }

    return output;
}