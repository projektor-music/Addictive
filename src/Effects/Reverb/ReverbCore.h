/*
  ==============================================================================

    ReverbCore.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/GranularPitchShifter.h"
#include "Effects/Dsp/OnePoleTpt.h"
#include "Effects/Dsp/SvfCore.h"

#include <array>
#include <utility>

//==============================================================================
/** Pre-delay, early reflections, input diffusion and the two FDN groups, free of any processor. Audio-thread safe after prepare(). */
class ReverbCore
{
public:
    /** What the reverb is set to; the fractions are 0..1 and bassDecay is a ratio. */
    struct Settings
    {
        ReverbMode mode = ReverbMode::Hall;
        int tonality = 0;
        float mix = 0.3f, preDelayMs = 10.0f, size = 0.5f, width = 1.0f, balance = 0.5f;
        float erSize = 0.5f, erDiffusion = 0.6f, erLowCutHz = 20.0f, erHighCutHz = 20000.0f;
        float decayMs = 2000.0f, diffusion = 0.7f, damping = 0.4f, bassDecay = 1.0f;
        float modRateHz = 0.4f, modDepth = 0.2f, lowCutHz = 20.0f, highCutHz = 12000.0f;
        float duckAmount = 0.0f, duckReleaseMs = 250.0f, shimmer = 0.5f;
    };

    static constexpr int linesPerGroup = 4;
    static constexpr int maxErTaps = 12;
    static constexpr double maxPreDelaySeconds = 0.5;
    /** Gated's and Reverse's taps per channel. */
    static constexpr int tapCount = 48;
    static constexpr double tapBufferSeconds = 2.1;

    /** Gated's or Reverse's length in ms: Decay clamped to 50..2000. */
    [[nodiscard]] static float tapLengthMs(const Settings& settings) noexcept;

    /** Allocates every line and diffuser. Message thread. */
    void prepare(double sampleRate, int maximumBlockSize);

    /** Zeroes every line, filter, phase and envelope; the next process() starts at its own settings without a ramp. */
    void reset() noexcept;

    /** Processes `numSamples` of `left` and `right` in place, ramping from the previous settings to `settings`. */
    void process(float* left, float* right, int numSamples, const Settings& settings) noexcept;

    /** One line's per-pass gain for length `lengthMs` and decay `rtSeconds`: 10^(-3 L / RT). */
    [[nodiscard]] static double lineGain(double lengthMs, double rtSeconds) noexcept;

    /** Reflection `tap`'s time (ms) and gain on `channel` for `settings`, or a zero gain past the mode's tap count. */
    [[nodiscard]] static std::pair<float, float> erTap(const Settings& settings, int channel, int tap) noexcept;

    /** The tail's level (0..1) `seconds` after onset, from both groups' decays, or the tap envelope in Gated and Reverse: what the Visualizer draws. */
    [[nodiscard]] static float tailLevel(const Settings& settings, double seconds) noexcept;

private:
    /** One Schroeder allpass step on `line`, `delaySamples` long, at coefficient `g`. */
    [[nodiscard]] static float allpass(juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>& line,
                                       int delaySamples, float g, float x) noexcept;

    /** The short group's and the long group's decay times in seconds for `settings`. */
    [[nodiscard]] static std::pair<double, double> groupDecays(const Settings& settings) noexcept;

    /** Rebuilds Gated's or Reverse's tap times and normalised gains when the length, mode or tonality changed. No allocation. */
    void rebuildTaps(const Settings& settings) noexcept;

    /** Zeroes the FDN's lines and loop state, for a switch into a tap mode. */
    void resetFdn() noexcept;

    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd>, 2 * linesPerGroup> lines;
    std::array<float, 2 * linesPerGroup> lineOutputs {}, dampState {}, bassState {};
    std::array<double, 2 * linesPerGroup> modPhases {};
    /** Each line's current length in samples, gliding toward the one Size asks for. */
    std::array<double, 2 * linesPerGroup> lineSamples {};
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>, 4> inputDiffusers;
    /** Two per channel. */
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>, 4> erDiffusers;
    std::array<int, 4> inputDiffuserSamples {}, erDiffuserSamples {};
    /** Holds the pre-delay and every reflection behind it. */
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelay;
    std::array<OnePoleTpt, 2> erTone;
    std::array<SvfCore, 2> erLowCut, erHighCut, lateLowCut, lateHighCut;
    /** Shimmer's two shifters, fed the long group's sum. */
    std::array<GranularPitchShifter, 2> shifters;
    /** Gated's and Reverse's per-channel buffers, fed the pre-delayed input. */
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>, 2> tapBuffers;
    std::array<std::array<float, tapCount>, 2> tapSamples {}, tapGains {};
    /** The right channel's diffusers in the tap modes; the left uses inputDiffusers. */
    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>, 4> rightTapDiffusers;
    std::array<OnePoleTpt, 2> tapTone;
    float builtTapLengthMs = -1.0f;
    int builtTapMode = -1, builtTapTonality = -1, lastMode = -1;
    float duckEnvelope = 0.0f;
    double sampleRate = 44100.0;
    Settings last;
    /** False until the first process() after a reset, which takes its settings as `last`. */
    bool primed = false;
};
