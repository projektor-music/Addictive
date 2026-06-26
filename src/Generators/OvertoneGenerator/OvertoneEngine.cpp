/*
  ==============================================================================

    OvertoneEngine.cpp
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneEngine.h"

OvertoneEngine::OvertoneEngine(ParameterRegistry& registry)
    : registry(registry)
{

}

OvertoneEngine::~OvertoneEngine()
{

}

void OvertoneEngine::prepareToPlay(double sampleRate, int samplesPerBlock, int maxNotes)
{
    this->sampleRate = sampleRate;
    activeNotes.reserve(maxNotes);
}

void OvertoneEngine::clear()
{
    activeNotes.clear();
}

// generates a fully mono signal, should be mapped to all channels of the output buffer
void OvertoneEngine::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    //setup midi data
    juce::MidiBuffer::Iterator midiIterator(midiMessages);

    juce::MidiMessage currentMessage;
    int currentSamplePosition = 0;

    bool hasEvent = midiIterator.getNextEvent(currentMessage, currentSamplePosition);

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        // Handle all MIDI events scheduled for this sample
        while (hasEvent && currentSamplePosition == sample)
        {
            if (currentMessage.isNoteOn())
            {
                noteOn(currentMessage.getNoteNumber(), currentMessage.getVelocity());
            }
            else if (currentMessage.isNoteOff())
            {
                noteOff(currentMessage.getNoteNumber());
            }

            hasEvent = midiIterator.getNextEvent(currentMessage,
                currentSamplePosition);
        }

        float output = readSample();

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, output);
    }
}

void OvertoneEngine::noteOn(int noteNumber, float velocity)
{
    juce::ignoreUnused(velocity);

    ActiveNote note;

    note.midiNote = noteNumber;
    note.frequency = juce::MidiMessage::getMidiNoteInHertz(noteNumber);
    note.isActive = true;

    for (int harmonicIndex = 0; harmonicIndex < Constants::harmonicAmount; ++harmonicIndex)
    {
        double harmonicFrequency = note.frequency * (harmonicIndex + 1);

        if (harmonicFrequency < sampleRate / 2.0)
        {
            note.volumes[harmonicIndex] = registry.getParameterValue(ParameterConfigs::harmonicVolumeID(harmonicIndex));
            note.phases[harmonicIndex] = registry.getParameterValue(ParameterConfigs::harmonicPhaseID(harmonicIndex));

            double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;

            note.reccuranceCoefficients[harmonicIndex] = 2.0 * std::cos(angularFrequency);

            double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[harmonicIndex];

            note.lastSample[harmonicIndex] = std::sin(phaseRadians);
            note.secondLastSample[harmonicIndex] = std::sin(phaseRadians - angularFrequency);
        }
    }

    activeNotes.push_back(note);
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
                double y = note.reccuranceCoefficients[harmonicIndex] * note.lastSample[harmonicIndex] - note.secondLastSample[harmonicIndex];

                note.secondLastSample[harmonicIndex] = note.lastSample[harmonicIndex];

                note.lastSample[harmonicIndex] = y;

                noteOut += y * note.volumes[harmonicIndex];
            }
        }

        output += noteOut;
    }

    return output;
}