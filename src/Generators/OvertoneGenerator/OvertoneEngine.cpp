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

    const int   octave      = roundToInt(tuningParams.octave->load());
    const int   semitone    = roundToInt(tuningParams.semitone->load());
    const int   cent        = roundToInt(tuningParams.cent->load());
    const float coarsePitch = tuningParams.coarsePitch->load();

    const double totalSemitones = (octave * 12) + semitone + (cent / 100.0) + coarsePitch;
    const double frequencyRatio = std::pow(2.0, totalSemitones / 12.0);

    return baseFrequency * frequencyRatio;
}

int OvertoneEngine::computeActiveHarmonicCount(double fundamentalFrequency) const
{
    const int frequencyOffset = roundToInt(tuningParams.frequencyOffset->load());

    int count = 0;
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const double harmonicFrequency = fundamentalFrequency * (h + 1) + frequencyOffset;

        if (harmonicFrequency < sampleRate / 2.0)
            count = h + 1;
        else
            break; // still monotonic in h -- a constant additive offset doesn't change that
    }
    return count;
}

void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFundamentalFrequency)
{
    // Advance every harmonic's live phase accumulator by however long it's been since the last
    // retune, using the frequency that was ACTUALLY in effect during that interval (note.frequency
    // / note.frequencyOffsetAtLastRetune, not yet overwritten below) -- cheap arithmetic only, no
    // trig, so a currently-dormant harmonic's accumulator still tracks its true frequency path.
    const double elapsedSamples = (double) note.samplesSinceLastRetune;
    if (elapsedSamples > 0.0)
    {
        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            const double oldHarmonicFrequency = note.frequency * (h + 1) + note.frequencyOffsetAtLastRetune;
            const double oldAngularFrequency  = juce::MathConstants<double>::twoPi * oldHarmonicFrequency / sampleRate;
            note.phaseAccumulator[h] = std::fmod(note.phaseAccumulator[h] + oldAngularFrequency * elapsedSamples,
                                                  juce::MathConstants<double>::twoPi);
        }
    }

    const int frequencyOffset        = roundToInt(tuningParams.frequencyOffset->load());
    const int newActiveHarmonicCount = computeActiveHarmonicCount(newFundamentalFrequency);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = newFundamentalFrequency * (h + 1) + frequencyOffset;
        const bool isAudibleNow = ParameterConfigs::frequencyOffsetAliasingEnabled || harmonicFrequency > 0.0;

        const double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;
        const double cosNew = std::cos(angularFrequency);

        const bool wasActiveLastRetune = (h < previouslyActiveCount) && note.harmonicIsAudible[h];

        if (!isAudibleNow)
        {
            // Silenced (frequencyOffsetAliasingEnabled == false, frequency <= 0): zero state so
            // it contributes nothing -- a fixed point of the recurrence (2cos(theta)*0 - 0 == 0),
            // so this costs nothing extra in readSample() and needs no per-sample branch there.
            note.lastSample[h] = 0.0;
            note.secondLastSample[h] = 0.0;
        }
        else if (!wasActiveLastRetune)
        {
            // Newly active: read the live-tracked accumulator instead of guessing from elapsed
            // note-on time -- correct even though this harmonic may have been dormant, since it
            // was advanced above along its real frequency path.
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h] + note.phaseAccumulator[h];
            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        else
        {
            // Already running: recover this harmonic's true current amplitude/phase from its
            // existing state and the OUTGOING angle (still encoded in recurrenceCoefficients[h],
            // not yet overwritten), then rebuild secondLastSample for the new angle. lastSample
            // itself is untouched -- click-free -- and amplitude is recovered exactly, not
            // forced, so it can no longer drift.
            const double cosOld = note.recurrenceCoefficients[h] * 0.5;
            const double sinOld = std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld)); // theta in (0,pi)
            const double sinNew = std::sin(angularFrequency);

            const double x = note.lastSample[h];                              // amplitude * sin(phase)
            const double y = (x * cosOld - note.secondLastSample[h]) / sinOld; // amplitude * cos(phase)

            note.secondLastSample[h] = x * cosNew - y * sinNew;
        }

        note.recurrenceCoefficients[h] = 2.0 * cosNew;
        note.harmonicIsAudible[h] = isAudibleNow;
    }

    note.frequency                   = newFundamentalFrequency;
    note.activeHarmonicCount         = newActiveHarmonicCount;
    note.frequencyOffsetAtLastRetune = (double) frequencyOffset;
    note.samplesSinceLastRetune      = 0;
}

bool OvertoneEngine::tuningParametersChanged()
{
    const std::array<float, 5> current {
        tuningParams.octave->load(), tuningParams.semitone->load(), tuningParams.cent->load(),
        tuningParams.coarsePitch->load(), tuningParams.frequencyOffset->load()
    };

    if (current == lastSeenTuningValues)
        return false;

    lastSeenTuningValues = current;
    return true;
}

void OvertoneEngine::retuneAllActiveNotes()
{
    for (auto& note : activeNotes)
        if (note.isActive)
            retuneHarmonics(note, computeTunedFrequency(note.midiNote));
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

        switch (ParameterConfigs::pitchUpdateStrategy)
        {
            case ParameterConfigs::PitchUpdateStrategy::SampleAccurate:
                if (tuningParametersChanged())
                    retuneAllActiveNotes();
                break;

            case ParameterConfigs::PitchUpdateStrategy::Periodic:
                if (++samplesSinceLastPeriodicRetune >= ParameterConfigs::pitchRetunePeriodSamples)
                {
                    samplesSinceLastPeriodicRetune = 0;
                    if (tuningParametersChanged())
                        retuneAllActiveNotes();
                }
                break;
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
        ++note.samplesSinceLastRetune;
    }

    return output;
}