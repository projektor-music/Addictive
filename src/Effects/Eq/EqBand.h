/*
  ==============================================================================

    EqBand.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/OnePoleTpt.h"
#include "Effects/Dsp/SvfCore.h"

#include <array>
#include <vector>

//==============================================================================
/**
    One EQ band on one channel: up to four SVF stages, or a first-order pair for a 6 dB cut and the tilt.

    setup() and process() are audio-thread safe and allocate nothing; magnitudeDb() is pure.
*/
class EqBand
{
public:
    /** What one band is set to. */
    struct Settings
    {
        EqBandType type = EqBandType::Bell;
        EqSlope slope = EqSlope::Slope12;
        double frequency = 1000.0;
        /** Already multiplied by Gain Scale. */
        double gainDb = 0.0;
        double q = 0.71;
    };

    /** Zeroes every stage's state. */
    void reset() noexcept;

    /** Sets the band up, keeping the state of every stage that was already running. */
    void setup(const Settings& settings, double sampleRate) noexcept;

    /** One sample. */
    [[nodiscard]] float process(float input) noexcept;

    /** The band's exact magnitude in dB at `hz`, the product of its stages. */
    [[nodiscard]] static double magnitudeDb(const Settings& settings, double sampleRate, double hz) noexcept;

    /** The Butterworth stage Qs of order 2 x `stageTotal` (1..4), lowest first; empty out of range. */
    [[nodiscard]] static std::vector<double> butterworthQs(int stageTotal);

private:
    std::array<SvfCore, 4> stages;
    OnePoleTpt pole;
    int stageCount = 1;
    /** A 6 dB cut or the tilt, which run on the pole instead of the stages. */
    bool firstOrder = false;
    EqBandType type = EqBandType::Bell;
    float tiltLow = 1.0f, tiltHigh = 1.0f;
};
