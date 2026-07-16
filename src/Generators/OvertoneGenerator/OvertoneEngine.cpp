/*
  ==============================================================================

    OvertoneEngine.cpp
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneEngine.h"

#include <algorithm>

static int roundToInt(float value) { return static_cast<int>(std::lround(value)); }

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

double OvertoneEngine::computeTunedFrequency(int midiNote) const
{
    const double baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);

    const int   octave          = roundToInt(tuningParams.octave->load());
    const int   semitone        = roundToInt(tuningParams.semitone->load());
    const int   cent            = roundToInt(tuningParams.cent->load());
    const float coarsePitch     = tuningParams.coarsePitch->load();
    const int   frequencyOffset = roundToInt(tuningParams.frequencyOffset->load());

    const double totalSemitones = (octave * 12) + semitone + (cent / 100.0) + coarsePitch;
    const double frequencyRatio = std::pow(2.0, totalSemitones / 12.0);

    return (baseFrequency * frequencyRatio) + frequencyOffset;
}

int OvertoneEngine::computeActiveHarmonicCount(double frequency) const
{
    int count = 0;
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        if (frequency * (h + 1) < sampleRate / 2.0)
            count = h + 1;
        else
            break; // harmonicFrequency is monotonic in h -- safe to stop here
    }
    return count;
}

void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFrequency)
{
    const int newActiveHarmonicCount = computeActiveHarmonicCount(newFrequency);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = newFrequency * (h + 1);
        const double angularFrequency  = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;

        note.recurrenceCoefficients[h] = 2.0 * std::cos(angularFrequency);

        if (h >= previouslyActiveCount)
        {
            // Newly active this retune (or a brand-new note) -- no recursion running yet.
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h];
            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        // else: already running -- coefficient swap only, recursion continues untouched.
    }

    note.frequency           = newFrequency;
    note.activeHarmonicCount = newActiveHarmonicCount;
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
    note.isActive = true;
    note.noteOnSequence = nextNoteOnSequence++;

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        note.volumes[h] = registry.getParameterValue(ParameterConfigs::harmonicVolumeID(h));
        note.phases[h]  = registry.getParameterValue(ParameterConfigs::harmonicPhaseID(h));
    }

    retuneHarmonics(note, computeTunedFrequency(noteNumber));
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

        for (int h = 0; h < note.activeHarmonicCount; ++h)
        {
            const double y = note.recurrenceCoefficients[h] * note.lastSample[h] - note.secondLastSample[h];
            note.secondLastSample[h] = note.lastSample[h];
            note.lastSample[h] = y;
            noteOut += y * note.volumes[h];
        }

        output += noteOut;
    }

    return output;
}