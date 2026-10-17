/*
  ==============================================================================

    DelayCore.h
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/SvfCore.h"

#include <array>
#include <utility>

//==============================================================================
/** The delay's two lines, feedback paths, wow, width and ducking, free of any processor. Audio-thread safe after prepare(). */
class DelayCore
{
public:
    /** What the delay is set to; the fractions are 0..1. */
    struct Settings
    {
        DelayMode mode = DelayMode::Stereo;
        /** Already mapped from Time and Time 2 by DelayTimeMapping. */
        double secondsA = 0.25, secondsB = 0.25;
        float feedbackA = 0.35f, feedbackB = 0.35f, lowCutHz = 20.0f, highCutHz = 12000.0f, drive = 0.0f;
        float modRateHz = 0.5f, modDepth = 0.0f, mix = 0.3f, width = 1.0f;
        float duckAmount = 0.0f, duckReleaseMs = 250.0f, diffusion = 0.5f;
    };

    /** Allocates both lines and the diffusers. Message thread. */
    void prepare(double sampleRate, int maximumBlockSize);

    /** Zeroes the lines, filters, diffusers, wow and ducking; the next process() starts at its own times without a glide. */
    void reset() noexcept;

    /** Processes `numSamples` of `left` and `right` in place, ramping from the previous settings to `settings`. */
    void process(float* left, float* right, int numSamples, const Settings& settings) noexcept;

    /**
        Repeat n's (1-based) level on each side for `settings`, ignoring filters and drive: what the Visualizer draws.

        Signed, so Wide's right repeats are negative; Dual and Mid/Side report line A first and line B second.
    */
    [[nodiscard]] static std::pair<float, float> repeatLevels(const Settings& settings, int repeat) noexcept;

    /** Repeat n's time in seconds on each side, paired as repeatLevels() pairs them. */
    [[nodiscard]] static std::pair<double, double> repeatTimes(const Settings& settings, int repeat) noexcept;

    /** How far repeat n (1-based) smears past its time, in seconds: diffusion x n x the four diffusers' summed delays in Diffuse, 0 in every other mode; what the Visualizer draws. */
    [[nodiscard]] static double repeatSmearSeconds(const Settings& settings, int repeat) noexcept;

private:
    static constexpr std::array<double, 4> diffuserSeconds { 0.0073, 0.0111, 0.0179, 0.0233 };
    static constexpr double smearSpanSeconds = diffuserSeconds[0] + diffuserSeconds[1] + diffuserSeconds[2] + diffuserSeconds[3];

    /** Low cut, high cut and drive, then the allpasses in Diffuse, on feedback path `path` (0 = A, 1 = B). */
    [[nodiscard]] float feedbackPath(float x, int path, const Settings& settings, float driveGain, float diffuserGain) noexcept;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> lineA, lineB;
    /** Four per path. */
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>, 8> diffusers;
    std::array<int, 8> diffuserSamples {};
    std::array<SvfCore, 2> loopLowCut, loopHighCut;
    /** Gliding toward their targets. */
    double delaySamplesA = 0.0, delaySamplesB = 0.0;
    double modPhase = 0.0;
    float duckEnvelope = 0.0f;
    double sampleRate = 44100.0;
    Settings last;
    /** False until the first process() after a reset, which snaps the times and takes its settings as `last`. */
    bool primed = false;
};
