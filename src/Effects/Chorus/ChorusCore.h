/*
  ==============================================================================

    ChorusCore.h
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/OnePoleTpt.h"
#include "Effects/Dsp/SvfCore.h"

#include <array>

//==============================================================================
/** The chorus's voices, delay line, drift and wet filters, free of any processor. Audio-thread safe after prepare(). */
class ChorusCore
{
public:
    static constexpr int maxVoices = 8;
    static constexpr double maxDelaySeconds = 0.1;

    /** What the chorus is set to; the fractions are 0..1. */
    struct Settings
    {
        ChorusMode mode = ChorusMode::Classic;
        /** Multi only, 2..8. */
        int voices = 4;
        float rateHz = 0.6f, depth = 0.5f, drift = 0.2f, delayMs = 12.0f, feedback = 0.0f;
        float spread = 0.8f, character = 0.5f, lowCutHz = 150.0f, highCutHz = 16000.0f, mix = 0.5f;
    };

    /** Allocates the delay line and seeds each voice's drift from `seed`. Message thread. */
    void prepare(double sampleRate, int maximumBlockSize, juce::uint32 seed);

    /** Zeroes the line, the LFO phases, the filters and the drift, restoring the seeds prepare() set. */
    void reset() noexcept;

    /** Processes `numSamples` of `left` and `right` in place, ramping from the previous settings to `settings`. */
    void process(float* left, float* right, int numSamples, const Settings& settings) noexcept;

    /** Voice `voice`'s delay in ms at LFO phase `phase` (0..1), ignoring drift: what the Visualizer draws. */
    [[nodiscard]] static float voiceDelayMs(const Settings& settings, int voice, float phase) noexcept;

    /** Voice `voice`'s pan, -1..1. */
    [[nodiscard]] static float voicePan(const Settings& settings, int voice) noexcept;

    /** How many voices `settings.mode` runs. */
    [[nodiscard]] static int voiceCount(const Settings& settings) noexcept;

private:
    /** Voice `voice`'s LFO in -1..1 at master phase `phase`, with `fastPhase` the Ensemble's 6.7x component. */
    [[nodiscard]] static float lfo(const Settings& settings, int voice, float phase, float fastPhase) noexcept;

    /** Voice `voice`'s delay in ms for an LFO value `value` in -1..1. */
    [[nodiscard]] static float delayForLfo(const Settings& settings, int voice, float value) noexcept;

    /** The next value of a voice's deterministic generator, in -1..1. */
    [[nodiscard]] static float nextRandom(juce::uint32& state) noexcept;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> line;
    /** The master LFO phase and the Ensemble's fast one, both 0..1; every voice reads them with its own offset. */
    float phase = 0.0f, fastPhase = 0.0f;
    std::array<float, maxVoices> driftValue {}, driftTarget {};
    std::array<juce::uint32, maxVoices> driftSeed {}, driftState {};
    std::array<SvfCore, 2> wetLowCut, wetHighCut;
    std::array<OnePoleTpt, 2> classicTone;
    float lastFeedbackSample = 0.0f;
    int samplesToNextDriftTarget = 0;
    double sampleRate = 44100.0;
    Settings last;
    /** False until the first process() after a reset, which takes its settings as `last`. */
    bool primed = false;
};
