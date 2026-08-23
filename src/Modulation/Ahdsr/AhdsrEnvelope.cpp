/*
  ==============================================================================

    AhdsrEnvelope.cpp
    Created: 23 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include "AhdsrEnvelope.h"

#include <JuceHeader.h>

//==============================================================================

namespace
{
    // A stage this short or shorter is treated as instantaneous. Well below one sample at any rate
    // a host will ask for, so it can never round a real duration away.
    constexpr float instantStageMs = 1.0e-6f;
}

void AhdsrEnvelope::prepare(double newSampleRate)
{
    // Ignored rather than stored: a non-positive rate would make every increment infinite, and a
    // host briefly reporting one during setup should not be able to leave the envelope broken.
    if (newSampleRate > 0.0)
        sampleRate = newSampleRate;

    reset();
}

void AhdsrEnvelope::reset()
{
    stage = Stage::Idle;
    phase = 0.0f;
    level = 0.0f;
    releaseStartLevel = 0.0f;
}

void AhdsrEnvelope::enterStage(Stage next)
{
    stage = next;
    phase = 0.0f;
}

void AhdsrEnvelope::noteOn()
{
    // From zero every time, including a retrigger mid-note. Starting from the current level would
    // be a legato behaviour, which is a voice-allocation decision rather than an envelope one --
    // this class is deliberately not where that gets chosen.
    level = 0.0f;
    releaseStartLevel = 0.0f;
    enterStage(Stage::Attack);
}

void AhdsrEnvelope::noteOff()
{
    if (stage == Stage::Idle)
        return;

    // Whatever the level happens to be right now, not the sustain gain. A note released during
    // attack or decay has not reached sustain, and scaling release from sustain would jump the
    // output up before falling.
    releaseStartLevel = level;
    enterStage(Stage::Release);
}

float AhdsrEnvelope::phaseIncrement(float stageMs, double sampleRate)
{
    // Greater than 1 for any stage shorter than a sample, which is what completes a zero-length
    // stage on its first call rather than dividing by zero. Hold is legitimately zero by default,
    // so this is an ordinary case and not a guard against bad input.
    if (stageMs <= instantStageMs || sampleRate <= 0.0)
        return 2.0f;

    const double samples = (double) stageMs * sampleRate / 1000.0;
    return samples > 0.0 ? (float) (1.0 / samples) : 2.0f;
}

float AhdsrEnvelope::nextSample(const Settings& settings)
{
    // Read fresh every call rather than captured at note-on: a time parameter moving mid-stage
    // changes only the increment, so the phase carries on from where it is and the stage retimes
    // without a discontinuity.
    const float sustain = juce::jlimit(0.0f, 1.0f, settings.sustainGain);

    switch (stage)
    {
        case Stage::Idle:
            level = 0.0f;
            break;

        case Stage::Attack:
            phase += phaseIncrement(settings.attackMs, sampleRate);

            if (phase >= 1.0f)
            {
                // Assigned exactly, not left to the curve at phase 1: the stage is over, and the
                // level it ends on is the one the next stage starts from.
                level = 1.0f;
                enterStage(Stage::Hold);
                break;
            }

            level = EnvelopeCurve::apply(phase, settings.attackShape);
            break;

        case Stage::Hold:
            level = 1.0f;
            phase += phaseIncrement(settings.holdMs, sampleRate);

            if (phase >= 1.0f)
                enterStage(Stage::Decay);

            break;

        case Stage::Decay:
            phase += phaseIncrement(settings.decayMs, sampleRate);

            if (phase >= 1.0f)
            {
                level = sustain;
                enterStage(Stage::Sustain);
                break;
            }

            // The one expression that covers every curved stage: start + (end - start) * bend.
            // Substituting 1 and sustain here is the falling form of the same formula the graph
            // draws with, which is what keeps the two from disagreeing.
            level = 1.0f + (sustain - 1.0f) * EnvelopeCurve::apply(phase, settings.decayShape);
            break;

        case Stage::Sustain:
            // No phase and no exit of its own. Sustain is held for as long as the note is, so only
            // noteOff() leaves it -- which is why sustain is a level rather than a duration
            // everywhere in this plugin.
            level = sustain;
            break;

        case Stage::Release:
            phase += phaseIncrement(settings.releaseMs, sampleRate);

            if (phase >= 1.0f)
            {
                level = 0.0f;
                enterStage(Stage::Idle);
                break;
            }

            // Scaled from the captured level rather than from sustain, so a note released mid-attack
            // falls from where it actually was.
            level = releaseStartLevel * (1.0f - EnvelopeCurve::apply(phase, settings.releaseShape));
            break;
    }

    return level;
}
